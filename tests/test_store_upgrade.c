// SPDX-License-Identifier: Apache-2.0
#include <string.h>
#include "app_store_upgrade.h"
#include "check.h"

static void first_layout_keeps_score_and_sound(void)
{
    /* Layout 1 held the best score and sound on/off; its game was today's normal. */
    static const uint32_t SILENT[] = {6, 0}, LOUD[] = {312, 1};
    app_store_data_t data = APP_STORE_DEFAULTS;
    CHECK(app_store_upgrade(1, SILENT, sizeof(SILENT), &data));
    CHECK(data.best[0] == 0 && data.best[1] == 6 && data.best[2] == 0);
    CHECK(data.difficulty == 1 && data.volume == 0 && data.brightness == 5);
    CHECK(app_store_upgrade(1, LOUD, sizeof(LOUD), &data));
    CHECK(data.best[1] == 312 && data.volume == 5);
}

static void second_layout_keeps_everything(void)
{
    /* Best scores, difficulty, volume, brightness; before the game had modes. */
    static const uint32_t OLD[] = {41, 133, 54, 2, 3, 4};
    app_store_data_t data = {.lantern_best = 9, .mode = 9, .target = 9};
    CHECK(app_store_upgrade(2, OLD, sizeof(OLD), &data));
    CHECK(data.best[0] == 41 && data.best[1] == 133 && data.best[2] == 54);
    CHECK(data.difficulty == 2 && data.volume == 3 && data.brightness == 4);
    CHECK(data.lantern_best == 0 && data.mode == 0 && data.target == 0);
}

static void third_layout_keeps_everything(void)
{
    /* Then came the modes: lantern best, mode, target; before the choice of a language. */
    static const uint32_t OLD[] = {41, 133, 54, 2, 3, 4, 212, 1, 3};
    app_store_data_t data = {.language = 9};
    CHECK(app_store_upgrade(3, OLD, sizeof(OLD), &data));
    CHECK(data.best[0] == 41 && data.best[1] == 133 && data.best[2] == 54);
    CHECK(data.difficulty == 2 && data.volume == 3 && data.brightness == 4);
    CHECK(data.lantern_best == 212 && data.mode == 1 && data.target == 3 && data.language == 0);
}

static void unknown_layouts_are_refused(void)
{
    const uint32_t old[8] = {1, 1};
    app_store_data_t data = APP_STORE_DEFAULTS;
    const app_store_data_t before = data;
    CHECK(!app_store_upgrade(1, old, 4, &data));
    CHECK(!app_store_upgrade(0, old, 8, &data));
    CHECK(!app_store_upgrade(2, old, 20, &data));
    CHECK(!app_store_upgrade(3, old, 32, &data));
    CHECK(!app_store_upgrade(APP_STORE_VERSION + 1, old, sizeof(old), &data));
    CHECK(memcmp(&before, &data, sizeof(data)) == 0);
}

int main(void)
{
    first_layout_keeps_score_and_sound();
    second_layout_keeps_everything();
    third_layout_keeps_everything();
    unknown_layouts_are_refused();
    return check_report("stored data upgrade");
}
