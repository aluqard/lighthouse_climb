// SPDX-License-Identifier: Apache-2.0
#include "private/app_store_upgrade.h"
#include <string.h>

bool app_store_upgrade(uint16_t version, const void *old, size_t old_size, app_store_data_t *out)
{
    /* Layout 1: before the settings screen, with one difficulty. */
    struct {
        uint32_t best;
        uint32_t sound_on;
    } first;
    /* Layout 2: before the game modes. Layout 3: before the languages. Later layouts only
     * append to them. */
    enum { SECOND_SIZE = offsetof(app_store_data_t, lantern_best), THIRD_SIZE = offsetof(app_store_data_t, language) };
    const app_store_data_t defaults = APP_STORE_DEFAULTS;
    if ((version == 2 && old_size == SECOND_SIZE) || (version == 3 && old_size == THIRD_SIZE)) {
        *out = defaults;
        memcpy(out, old, old_size);
        return true;
    }
    if (version != 1 || old_size != sizeof(first)) {
        return false;
    }
    memcpy(&first, old, sizeof(first));
    *out = defaults;
    out->best[defaults.difficulty] = first.best;
    if (!first.sound_on) {
        out->volume = 0;
    }
    return true;
}
