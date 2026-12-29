// SPDX-License-Identifier: Apache-2.0
#include "app_buttons.h"
#include <stdatomic.h>
#include "bsp/esp_mosaico.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "mosaico_module_interact.h"
#include "private/app_button_filter.h"
#include "private/app_button_light.h"

/* Which key of the module is on the left once the board is held with the
 * module below the screen. Change only this line if the sides are swapped. */
#define KEY_L_IS_LEFT true

enum {
    SAMPLE_MS = 5,
    PRESENCE_EVERY_SAMPLES = 20,   /* 100 ms */
    DISCOVERY_MS = 400,            /* one attempt to open the module */
    RETRY_MS = 100,
    MISSING_AFTER_MS = 1500,       /* grace period after start */
    QUEUE_LENGTH = 16,
    STOP_TIMEOUT_MS = 2000,
    TASK_STACK = 4096,
    TASK_PRIORITY = 6,
    LED_BRIGHTNESS = 24,           /* of 255 */
    LIGHTS_UNKNOWN = 0xFF,         /* nothing written since the module was opened */
};

static const char *const TAG = "app_buttons";
/* The module's LEDs 0-3 sit at its top edge and stay dark; the last two are
 * beneath the buttons, with the module below the screen as the player sees it. */
static const uint8_t LEDS[2] = {
    [APP_BUTTON_LEFT] = 5,
    [APP_BUTTON_RIGHT] = 4,
};
/* The drawn buttons' colors, MINT 0x8FE0B4 and FLAME 0xFFC247 in app_game_view.c,
 * converted from sRGB to linear light: LEDs would otherwise look washed out. */
static const mosaico_interact_rgb_t COLORS[2] = {
    [APP_BUTTON_LEFT] = {70, 190, 116},
    [APP_BUTTON_RIGHT] = {255, 138, 16},
};

/* The task owns the module handle. The game loop only uses these. */
static struct {
    QueueHandle_t presses;
    SemaphoreHandle_t stopped;
    esp_timer_handle_t home_timer;  /* game loop only */
    app_button_filter_t home;       /* timer callback only while the timer runs */
    atomic_int status;
    atomic_int hint;  /* button to light, or APP_BUTTON_NO_HINT */
    atomic_bool stop;
    bool running;  /* game loop only */
} s_buttons;

/* `lit` has one bit per button. A failed write is tried again. */
static void show_lights(mosaico_interact_handle_t module, unsigned lit, unsigned *shown)
{
    if (lit == *shown) {
        return;
    }
    mosaico_interact_rgb_t colors[MOSAICO_INTERACT_LED_COUNT] = {0};
    for (int i = 0; i < 2; ++i) {
        if (lit >> i & 1U) {
            colors[LEDS[i]] = COLORS[i];
        }
    }
    if (mosaico_interact_led_write(module, colors, MOSAICO_INTERACT_LED_COUNT) == ESP_OK) {
        *shown = lit;
    }
}

static void report(app_button_t button)
{
    (void)xQueueSend(s_buttons.presses, &button, 0);
}

static void sample_home(void *argument)
{
    (void)argument;
    if (app_button_filter_feed(&s_buttons.home, gpio_get_level(BSP_BUTTON_AI_GPIO) == BSP_BUTTON_ACTIVE_LEVEL)) {
        report(APP_BUTTON_HOME);
    }
}

/* The home button must work without the module, whose task may wait long for it, so a
 * timer samples it. No interrupt handler: that has crashed the board together with
 * flash writes before. */
static void start_home_button(void)
{
    const gpio_config_t config = {
        .pin_bit_mask = 1ULL << BSP_BUTTON_AI_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    const esp_timer_create_args_t timer = {
        .callback = sample_home, .name = "app_home", .skip_unhandled_events = true
    };
    app_button_filter_init(&s_buttons.home);
    esp_err_t error = gpio_config(&config);
    if (error == ESP_OK && !s_buttons.home_timer) {
        error = esp_timer_create(&timer, &s_buttons.home_timer);
    }
    if (error == ESP_OK) {
        error = esp_timer_start_periodic(s_buttons.home_timer, SAMPLE_MS * 1000);
    }
    if (error != ESP_OK) {
        ESP_LOGW(TAG, "home button not available: %s", esp_err_to_name(error));
    }
}

static bool plugged_in(void)
{
    mosaico_module_mgr_info_t info;
    return mosaico_module_mgr_get_info(MOSAICO_MODULE_MGR_SLOT_RIGHT, &info) != ESP_OK ||
           info.presence != MOSAICO_MODULE_PRESENCE_ABSENT;
}

/* Sample until the module disappears or the game stops. */
static void serve(mosaico_interact_handle_t module)
{
    app_button_filter_t filters[2];
    app_button_filter_init(&filters[APP_BUTTON_LEFT]);
    app_button_filter_init(&filters[APP_BUTTON_RIGHT]);
    app_button_light_t light = {0};
    unsigned shown = LIGHTS_UNKNOWN;
    TickType_t wake = xTaskGetTickCount();
    for (uint32_t sample = 1; !atomic_load(&s_buttons.stop); ++sample) {
        mosaico_interact_inputs_t inputs;
        if (mosaico_interact_read_inputs(module, &inputs) != ESP_OK ||
                (sample % PRESENCE_EVERY_SAMPLES == 0 && !plugged_in())) {
            return;
        }
        const bool levels[2] = {
            [APP_BUTTON_LEFT] = KEY_L_IS_LEFT ? inputs.left_pressed : inputs.right_pressed,
            [APP_BUTTON_RIGHT] = KEY_L_IS_LEFT ? inputs.right_pressed : inputs.left_pressed,
        };
        bool pressed[2], down[2];
        for (int i = 0; i < 2; ++i) {
            pressed[i] = app_button_filter_feed(&filters[i], levels[i]);
            down[i] = filters[i].down;
            if (pressed[i]) {
                report((app_button_t)i);
            }
        }
        show_lights(module, app_button_light_feed(&light, pressed, down, atomic_load(&s_buttons.hint)), &shown);
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(SAMPLE_MS));
    }
}

static void close_module(mosaico_interact_handle_t module)
{
    esp_err_t error;
    while ((error = mosaico_interact_close(module)) != ESP_OK) {
        ESP_LOGW(TAG, "closing the module failed: %s", esp_err_to_name(error));
        vTaskDelay(pdMS_TO_TICKS(RETRY_MS));
    }
}

static void buttons_task(void *argument)
{
    (void)argument;
    const mosaico_interact_config_t config = {
        .slot = MOSAICO_MODULE_MGR_SLOT_RIGHT,
        .discovery_timeout_ms = DISCOVERY_MS,
        .button_mode = MOSAICO_INTERACT_BUTTON_MODE_GPIO,
        .led_brightness = LED_BRIGHTNESS,
    };
    const TickType_t started = xTaskGetTickCount();
    esp_err_t reported = ESP_OK;
    while (!atomic_load(&s_buttons.stop)) {
        mosaico_interact_handle_t module = NULL;
        const esp_err_t error = mosaico_interact_open(&config, &module);
        if (error == ESP_OK) {
            reported = ESP_OK;
            ESP_LOGI(TAG, "button module ready");
            atomic_store(&s_buttons.status, APP_BUTTONS_READY);
            serve(module);
            if (!atomic_load(&s_buttons.stop)) {
                ESP_LOGW(TAG, "button module lost");
                atomic_store(&s_buttons.status, APP_BUTTONS_MISSING);
            }
        } else {
            if (error != reported) {
                ESP_LOGW(TAG, "button module not available: %s", esp_err_to_name(error));
                reported = error;
            }
            if (xTaskGetTickCount() - started >= pdMS_TO_TICKS(MISSING_AFTER_MS)) {
                atomic_store(&s_buttons.status, APP_BUTTONS_MISSING);
            }
        }
        if (module) {
            close_module(module);  /* also needed after a partly failed open */
        }
        vTaskDelay(pdMS_TO_TICKS(RETRY_MS));
    }
    xSemaphoreGive(s_buttons.stopped);
    vTaskDelete(NULL);
}

bool app_buttons_start(void)
{
    if (s_buttons.running) {
        return true;
    }
    if (!s_buttons.presses) {
        s_buttons.presses = xQueueCreate(QUEUE_LENGTH, sizeof(app_button_t));
    }
    if (!s_buttons.stopped) {
        s_buttons.stopped = xSemaphoreCreateBinary();
    }
    if (!s_buttons.presses || !s_buttons.stopped) {
        return false;  /* whatever exists is reused by the next start */
    }
    xQueueReset(s_buttons.presses);
    (void)xSemaphoreTake(s_buttons.stopped, 0);
    atomic_store(&s_buttons.stop, false);
    atomic_store(&s_buttons.status, APP_BUTTONS_SEARCHING);
    atomic_store(&s_buttons.hint, APP_BUTTON_NO_HINT);
    s_buttons.running = xTaskCreate(buttons_task, "app_buttons", TASK_STACK, NULL, TASK_PRIORITY, NULL) == pdPASS;
    if (s_buttons.running) {
        start_home_button();
    }
    return s_buttons.running;
}

void app_buttons_stop(void)
{
    if (!s_buttons.running) {
        return;
    }
    if (s_buttons.home_timer) {
        (void)esp_timer_stop(s_buttons.home_timer);  /* fails only when it never started */
    }
    atomic_store(&s_buttons.stop, true);
    if (xSemaphoreTake(s_buttons.stopped, pdMS_TO_TICKS(STOP_TIMEOUT_MS)) == pdTRUE) {
        s_buttons.running = false;
    } else {
        ESP_LOGE(TAG, "button task did not stop in time");
    }
}

app_buttons_status_t app_buttons_status(void)
{
    return (app_buttons_status_t)atomic_load(&s_buttons.status);
}

bool app_buttons_take(app_button_t *out_button)
{
    return s_buttons.presses && xQueueReceive(s_buttons.presses, out_button, 0) == pdTRUE;
}

void app_buttons_show_hint(app_button_t button)
{
    atomic_store(&s_buttons.hint, (int)button);
}

void app_buttons_clear_hint(void)
{
    atomic_store(&s_buttons.hint, APP_BUTTON_NO_HINT);
}

void app_buttons_host_action(int32_t code, bool pressed)
{
    (void)code;
    (void)pressed;
}
