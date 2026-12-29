// SPDX-License-Identifier: Apache-2.0
/* PC stand-ins for the parts that need the board. Keys: Left/A = left button,
 * Right/D = right button, Up/W/Space = home button, S = unplug or plug in the module. Sound, vibration, LEDs,
 * storage, brightness and panel rotation do nothing here; the battery stays at 82 %. */
#include "../components/app_battery/include/app_battery.h"
#include "../components/app_buttons/include/app_buttons.h"
#include "../components/app_feedback/include/app_feedback.h"
#include "../components/app_screen/include/app_screen.h"
#include "../components/app_store/include/app_store.h"

enum { ACTION_LEFT = 0, ACTION_RIGHT = 1, ACTION_HOME = 2, ACTION_MODULE = 5, ACTION_COUNT = 6, QUEUE_SIZE = 16 };

static struct {
    bool down[ACTION_COUNT];
    bool missing;
    app_button_t queue[QUEUE_SIZE];
    unsigned head;
    unsigned count;
} s_host;

bool app_buttons_start(void)
{
    s_host.missing = false;
    s_host.count = 0;
    for (int i = 0; i < ACTION_COUNT; ++i) {
        s_host.down[i] = false;
    }
    return true;
}

void app_buttons_stop(void) {}

app_buttons_status_t app_buttons_status(void)
{
    return s_host.missing ? APP_BUTTONS_MISSING : APP_BUTTONS_READY;
}

void app_buttons_host_action(int32_t code, bool pressed)
{
    if (code < 0 || code >= ACTION_COUNT || s_host.down[code] == pressed) {
        return; /* the Host repeats held keys every tick */
    }
    s_host.down[code] = pressed;
    if (!pressed) {
        return;
    }
    if (code == ACTION_MODULE) {
        s_host.missing = !s_host.missing;
        s_host.count = 0;
    } else if (code <= ACTION_HOME && (code == ACTION_HOME || !s_host.missing) && s_host.count < QUEUE_SIZE) {
        s_host.queue[(s_host.head + s_host.count++) % QUEUE_SIZE] =
            code == ACTION_LEFT ? APP_BUTTON_LEFT : code == ACTION_RIGHT ? APP_BUTTON_RIGHT : APP_BUTTON_HOME;
    }
}

bool app_buttons_take(app_button_t *out_button)
{
    if (!s_host.count) {
        return false;
    }
    *out_button = s_host.queue[s_host.head];
    s_host.head = (s_host.head + 1) % QUEUE_SIZE;
    --s_host.count;
    return true;
}

void app_buttons_show_hint(app_button_t button)
{
    (void)button;
}

void app_buttons_clear_hint(void) {}

void app_feedback_start(float volume)
{
    (void)volume;
}

void app_feedback_stop(void) {}

void app_feedback_set_volume(float volume)
{
    (void)volume;
}

void app_feedback_play(app_feedback_cue_t cue)
{
    (void)cue;
}

void app_store_load(app_store_data_t *out_data)
{
    *out_data = (app_store_data_t) APP_STORE_DEFAULTS;
}

bool app_store_save(const app_store_data_t *data)
{
    (void)data;
    return true;
}

uint32_t app_store_load_run(uint32_t target, uint16_t *out_step_ticks, uint32_t capacity)
{
    (void)target;
    (void)out_step_ticks;
    (void)capacity;
    return 0;
}

bool app_store_save_run(uint32_t target, const uint16_t *step_ticks, uint32_t steps)
{
    (void)target;
    (void)step_ticks;
    (void)steps;
    return true;
}

uint32_t app_store_seed(void)
{
    return 1;
}

bool app_screen_turn_right_edge_down(void)
{
    return true;
}

void app_screen_turn_point(int32_t *x, int32_t *y)
{
    (void)x;
    (void)y;
}

bool app_screen_set_brightness(uint8_t percent)
{
    (void)percent;
    return true;
}

bool app_battery_start(void)
{
    return true;
}

app_battery_t app_battery_read(void)
{
    return (app_battery_t) {
        .known = true, .charging = false, .percent = 82
    };
}
