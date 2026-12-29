// SPDX-License-Identifier: Apache-2.0
#include "app_store.h"
#include "esp_log.h"
#include "esp_random.h"
#include "private/app_store_upgrade.h"
#include "raylib_lite_save.h"

static const char *const TAG = "app_store";
static raylib_lite_save_t s_save;
static bool s_ready;

static raylib_lite_result_t upgrade(uint16_t old_version, const void *old_data, size_t old_size,
                                    void *new_data, size_t new_size)
{
    return new_size == sizeof(app_store_data_t) && app_store_upgrade(old_version, old_data, old_size, new_data)
           ? RAYLIB_LITE_OK : RAYLIB_LITE_INVALID_VERSION;
}

static void log_data(const char *action, const app_store_data_t *data)
{
    ESP_LOGI(TAG, "%s best=%lu/%lu/%lu lantern=%lu mode=%lu target=%lu difficulty=%lu volume=%lu brightness=%lu language=%lu", action,
             (unsigned long)data->best[0], (unsigned long)data->best[1], (unsigned long)data->best[2],
             (unsigned long)data->lantern_best, (unsigned long)data->mode, (unsigned long)data->target,
             (unsigned long)data->difficulty, (unsigned long)data->volume, (unsigned long)data->brightness,
             (unsigned long)data->language);
}

static bool prepare(void)
{
    if (!s_ready) {
        const raylib_lite_save_config_t config = {
            .storage = raylib_lite_save_nvs_storage(),
            .storage_namespace = "tidewick",
            .key = "progress",
            .version = APP_STORE_VERSION,
            .payload_size = sizeof(app_store_data_t),
            .migrate = upgrade,
        };
        s_ready = raylib_lite_save_init(&s_save, &config) == RAYLIB_LITE_OK;
    }
    return s_ready;
}

void app_store_load(app_store_data_t *out_data)
{
    const app_store_data_t defaults = APP_STORE_DEFAULTS;
    *out_data = defaults;
    const raylib_lite_result_t result = prepare() ? raylib_lite_save_load(&s_save, out_data, &defaults)
                                        : RAYLIB_LITE_INVALID_STATE;
    if (result != RAYLIB_LITE_OK) {
        *out_data = defaults;
        ESP_LOGW(TAG, "stored progress is unreadable (%d); starting from zero", (int)result);
        return;
    }
    log_data("loaded", out_data);
}

bool app_store_save(const app_store_data_t *data)
{
    const bool saved = prepare() && raylib_lite_save_request(&s_save, data, 0) == RAYLIB_LITE_OK &&
                       raylib_lite_save_flush(&s_save, 0, true) == RAYLIB_LITE_OK;
    if (saved) {
        log_data("saved", data);
    } else {
        ESP_LOGE(TAG, "saving progress failed");
    }
    return saved;
}

uint32_t app_store_seed(void)
{
    return esp_random();
}
