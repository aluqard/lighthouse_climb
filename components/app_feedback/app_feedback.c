// SPDX-License-Identifier: Apache-2.0
#include "app_feedback.h"
#include <string.h>
#include "driver/ledc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_rom_crc.h"
#include "native_feedback.h"
#include "private/app_cues.h"
#include "raylib_lite_assets.h"
#include "raylib_lite_game_audio.h"

/* The Engine's .sound layout: header, then PCM16. */
typedef struct __attribute__((packed)) {
    char magic[4];
    uint32_t rate_hz;
    uint16_t channels;
    uint16_t bits;
    uint32_t samples;
    uint32_t crc;
} sound_header_t;

static const char *const TAG = "app_feedback";
static const char *const NAMES[APP_FEEDBACK_CUE_COUNT] = {
    "tw_climb.sound", "tw_turn.sound", "tw_beacon.sound", "tw_wave.sound",
    "tw_over.sound", "tw_new_best.sound", "tw_start.sound",
    "tw_candle.sound", "tw_life_lost.sound", "tw_life_up.sound",
};

/* The Engine keeps pointers to registered assets and cannot unregister them,
 * so rendered cues live as long as the program. */
static bool s_registered[APP_FEEDBACK_CUE_COUNT];
static Sound s_sounds[APP_FEEDBACK_CUE_COUNT];
static float s_volume;

static bool register_cue(app_feedback_cue_t cue)
{
    if (s_registered[cue]) {
        return true;
    }
    const size_t samples = app_cues_samples(cue);
    const size_t payload = samples * sizeof(int16_t);
    uint8_t *file = heap_caps_malloc(sizeof(sound_header_t) + payload, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!file) {
        return false;
    }
    int16_t *pcm = (int16_t *)(file + sizeof(sound_header_t));
    app_cues_render(cue, pcm);
    const sound_header_t header = {
        .magic = {'M', 'S', 'N', '1'}, .rate_hz = APP_CUES_RATE_HZ, .channels = 1, .bits = 16,
        .samples = samples, .crc = esp_rom_crc32_le(0, (const uint8_t *)pcm, payload),
    };
    memcpy(file, &header, sizeof(header));
    if (raylib_lite_asset_register_memory(NAMES[cue], file, sizeof(header) + payload) != RAYLIB_LITE_OK) {
        heap_caps_free(file);
        return false;
    }
    s_registered[cue] = true;
    return true;
}

void app_feedback_start(float volume)
{
    /* The Engine's motor calls need the LEDC fade service, which nothing on this
     * Board path installs. It is shared, so it stays installed. */
    const esp_err_t fade = ledc_fade_func_install(0);
    if (fade != ESP_OK && fade != ESP_ERR_INVALID_STATE) {
        ESP_LOGW(TAG, "no vibration: %s", esp_err_to_name(fade));
    }
    raylib_lite_native_feedback_init();
    raylib_lite_game_audio_init();
    app_feedback_set_volume(volume);
    int loaded = 0;
    for (int cue = 0; cue < APP_FEEDBACK_CUE_COUNT; ++cue) {
        if (register_cue((app_feedback_cue_t)cue)) {
            s_sounds[cue] = raylib_lite_game_audio_load_sound(NAMES[cue]);
            loaded += s_sounds[cue].frameCount > 0;
        }
    }
    ESP_LOGI(TAG, "audio %s, %d of %d cues loaded, volume %d%%",
             raylib_lite_game_audio_ready() ? "ready" : "unavailable", loaded, APP_FEEDBACK_CUE_COUNT,
             (int)(volume * 100 + .5f));
}

void app_feedback_stop(void)
{
    raylib_lite_native_feedback_stop();
    for (int cue = 0; cue < APP_FEEDBACK_CUE_COUNT; ++cue) {
        if (s_sounds[cue].frameCount > 0) {
            raylib_lite_game_audio_unload_sound(s_sounds[cue]);
        }
        s_sounds[cue] = (Sound) {
            0
        };
    }
    raylib_lite_game_audio_close();
}

void app_feedback_set_volume(float volume)
{
    s_volume = volume;
    raylib_lite_game_audio_set_master_volume(volume);
}

void app_feedback_play(app_feedback_cue_t cue)
{
    if (s_volume > 0 && s_sounds[cue].frameCount > 0) {
        raylib_lite_game_audio_play_sound(s_sounds[cue]);
    }
    /* Strength in percent, times in milliseconds. */
    if (cue == APP_FEEDBACK_LIFE_LOST) {
        raylib_lite_native_feedback_pulse(70, 160);
    } else if (cue == APP_FEEDBACK_BEACON || cue == APP_FEEDBACK_CANDLE || cue == APP_FEEDBACK_LIFE_UP) {
        raylib_lite_native_feedback_pulse(45, 60);
    } else if (cue == APP_FEEDBACK_OVER || cue == APP_FEEDBACK_NEW_BEST) {
        raylib_lite_native_feedback_pattern(65, 90, 45, 70, 140);
    }
}
