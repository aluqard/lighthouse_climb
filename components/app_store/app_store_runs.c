// SPDX-License-Identifier: Apache-2.0
/* The Engine's save helper holds at most 256 bytes; a run needs up to 2 KB. NVS
 * checks the integrity of its entries itself. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app_store.h"
#include "esp_log.h"
#include "nvs.h"

/* Bump when the stairs of the challenges change: old ghosts would climb thin air. */
enum { RUN_VERSION = 1, KEY_SIZE = 8 };

typedef struct {
    uint16_t version;
    uint16_t steps;
    uint16_t step_ticks[];
} run_blob_t;

static const char *const TAG = "app_store";
static const char *const NAMESPACE = "tidewick_runs";

static size_t blob_size(uint32_t steps)
{
    return sizeof(run_blob_t) + steps * sizeof(uint16_t);
}

static void key_of(char key[KEY_SIZE], uint32_t target)
{
    snprintf(key, KEY_SIZE, "run%u", (unsigned)(target % 10));
}

uint32_t app_store_load_run(uint32_t target, uint16_t *out_step_ticks, uint32_t capacity)
{
    nvs_handle_t nvs;
    if (nvs_open(NAMESPACE, NVS_READONLY, &nvs) != ESP_OK) {
        return 0;  /* nothing stored yet */
    }
    char key[KEY_SIZE];
    key_of(key, target);
    size_t size = blob_size(capacity);
    run_blob_t *blob = malloc(size);
    uint32_t steps = 0;
    const esp_err_t result = blob ? nvs_get_blob(nvs, key, blob, &size) : ESP_ERR_NO_MEM;
    if (result == ESP_OK && size >= sizeof(*blob) && blob->version == RUN_VERSION && size == blob_size(blob->steps)) {
        steps = blob->steps;
        memcpy(out_step_ticks, blob->step_ticks, steps * sizeof(uint16_t));
        ESP_LOGI(TAG, "loaded %s, %lu steps", key, (unsigned long)steps);
    } else if (result != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGW(TAG, "stored %s is unreadable (%s)", key, esp_err_to_name(result));
    }
    free(blob);
    nvs_close(nvs);
    return steps;
}

bool app_store_save_run(uint32_t target, const uint16_t *step_ticks, uint32_t steps)
{
    char key[KEY_SIZE];
    key_of(key, target);
    run_blob_t *blob = malloc(blob_size(steps));
    if (!blob) {
        return false;
    }
    blob->version = RUN_VERSION;
    blob->steps = (uint16_t)steps;
    memcpy(blob->step_ticks, step_ticks, steps * sizeof(uint16_t));
    nvs_handle_t nvs;
    esp_err_t result = nvs_open(NAMESPACE, NVS_READWRITE, &nvs);
    if (result == ESP_OK) {
        result = nvs_set_blob(nvs, key, blob, blob_size(steps));
        if (result == ESP_OK) {
            result = nvs_commit(nvs);
        }
        nvs_close(nvs);
    }
    free(blob);
    if (result == ESP_OK) {
        ESP_LOGI(TAG, "saved %s, %lu steps", key, (unsigned long)steps);
    } else {
        ESP_LOGE(TAG, "saving %s failed: %s", key, esp_err_to_name(result));
    }
    return result == ESP_OK;
}
