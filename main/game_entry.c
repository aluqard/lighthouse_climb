// SPDX-License-Identifier: Apache-2.0
/* The Engine supplies app_main and startup order. This file only selects our
 * application adapter. Use its public header for the Host source-list runner. */
#include "../components/app_game_runtime/include/app_game_runtime.h"

#ifdef ESP_PLATFORM
#include "raylib_lite_example_board.h"

/* Replaces the launcher's weak default: two thumbs for playing by touch, no motion sensor. */
void raylib_lite_example_game_board_config(raylib_lite_example_board_config_t *config);
void raylib_lite_example_game_board_config(raylib_lite_example_board_config_t *config)
{
    config->touch_points = 2;
    config->enable_imu = false;
    config->drawbuf_lines = 34;
    config->drawbuf_count = 2;
}
#endif

const raylib_lite_game_module_v1_t *raylib_lite_game_module_v1(void)
{
    return app_game_runtime_module();
}
