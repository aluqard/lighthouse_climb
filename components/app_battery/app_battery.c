// SPDX-License-Identifier: Apache-2.0
#include "app_battery.h"
#include <stdatomic.h>
#include "bsp/battery.h"
#include "bsp/power.h"
#include "esp_board_manager_includes.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

enum {
    TASK_STACK = 3072,
    TASK_PRIORITY = 2,
    POLL_MS = 10000,
    LOG_EVERY_POLLS = 6,
    CHARGING_MIN_MA = 5,  /* the gauge is noisy around zero */
    PERCENT_MAX = 100,
};

static const char *const TAG = "app_battery";
/* One word, so a reader always sees one sample: bit 0 known, bit 1 charging,
 * bits 8..15 percent. */
static atomic_uint_least32_t s_reading;
static bool s_started;

static void poll_task(void *arg)
{
    (void)arg;
    for (unsigned poll = 0;; ++poll) {
        bsp_battery_status_t status;
        const esp_err_t error = bsp_battery_read(&status);
        if (error == ESP_OK) {
            const uint32_t percent = status.state_of_charge > PERCENT_MAX ? PERCENT_MAX : status.state_of_charge;
            const bool charging = status.current_ma > CHARGING_MIN_MA;
            atomic_store(&s_reading, 1U | (charging ? 2U : 0U) | percent << 8);
        }
        if (error != ESP_OK) {
            ESP_LOGW(TAG, "read failed: %s", esp_err_to_name(error));
        } else if (poll % LOG_EVERY_POLLS == 0) {
            ESP_LOGI(TAG, "%u%% %d mV %d mA", status.state_of_charge, status.voltage_mv, status.current_ma);
        }
        vTaskDelay(pdMS_TO_TICKS(POLL_MS));
    }
}

bool app_battery_start(void)
{
    if (s_started) {
        return true;
    }
    /* The Engine's Board Manager owns the bus; the BSP only borrows it. */
    const int64_t begin = esp_timer_get_time();
    i2c_master_bus_handle_t bus = NULL;
    esp_err_t error = esp_board_manager_get_periph_handle("i2c_master", (void **)&bus);
    if (error == ESP_OK) {
        error = bsp_i2c_attach(bus);
    }
    if (error == ESP_OK) {
        error = bsp_battery_init();
    }
    if (error == ESP_OK && xTaskCreate(poll_task, "battery", TASK_STACK, NULL, TASK_PRIORITY, NULL) != pdPASS) {
        error = ESP_ERR_NO_MEM;
    }
    s_started = error == ESP_OK;
    if (s_started) {
        ESP_LOGI(TAG, "gauge ready after %lld ms", (long long)((esp_timer_get_time() - begin) / 1000));
    } else {
        ESP_LOGW(TAG, "battery level stays hidden: %s", esp_err_to_name(error));
    }
    return s_started;
}

app_battery_t app_battery_read(void)
{
    const uint32_t reading = atomic_load(&s_reading);
    return (app_battery_t) {
        .known = reading & 1U, .charging = (reading & 2U) != 0, .percent = (uint8_t)(reading >> 8),
    };
}
