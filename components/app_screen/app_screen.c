// SPDX-License-Identifier: Apache-2.0
#include "app_screen.h"
#include "esp_board_manager_includes.h"
#include "esp_lcd_co5300.h"
#include "esp_lcd_panel_ops.h"
#include "esp_log.h"
#include "raylib_lite_raylib_port.h"

enum { FLUSH_TIMEOUT_MS = 200, LAST_PIXEL = 479 };

static const char *const TAG = "app_screen";
static bool s_turned;  /* game loop only */

static esp_err_t get_panel(esp_lcd_panel_handle_t *out_panel)
{
    dev_display_lcd_handles_t *lcd = NULL;
    esp_err_t error = esp_board_manager_get_device_handle("display_lcd", (void **)&lcd);
    if (error == ESP_OK && (!lcd || !lcd->panel_handle)) {
        error = ESP_ERR_INVALID_STATE;
    }
    *out_panel = error == ESP_OK ? lcd->panel_handle : NULL;
    return error;
}

bool app_screen_turn_right_edge_down(void)
{
    esp_lcd_panel_handle_t panel;
    esp_err_t error = get_panel(&panel);
    /* Held clockwise by 90 degrees, screen x runs against the panel's rows and
     * screen y along its columns. The controller does this without extra work. */
    if (error == ESP_OK) {
        error = esp_lcd_panel_swap_xy(panel, true);
    }
    if (error == ESP_OK) {
        error = esp_lcd_panel_mirror(panel, false, true);
    }
    if (error != ESP_OK) {
        ESP_LOGE(TAG, "turning the panel failed: %s", esp_err_to_name(error));
        return false;
    }
    s_turned = true;
    ESP_LOGI(TAG, "picture is upright with the board's right edge down");
    return true;
}

void app_screen_turn_point(int32_t *x, int32_t *y)
{
    /* The touch sensor turned with the board, only the picture was turned back. */
    if (s_turned) {
        const int32_t panel_x = *x;
        *x = LAST_PIXEL - *y;
        *y = panel_x;
    }
}

bool app_screen_set_brightness(uint8_t percent)
{
    /* Frames leave from another task and share the panel's bus with commands.
     * INVALID_STATE means that no window exists yet, so nothing can be in flight. */
    const raylib_lite_result_t flushed = raylib_lite_raylib_port_flush(FLUSH_TIMEOUT_MS);
    if (flushed != RAYLIB_LITE_OK && flushed != RAYLIB_LITE_INVALID_STATE) {
        ESP_LOGW(TAG, "brightness unchanged: the screen is busy (%d)", (int)flushed);
        return false;
    }
    esp_lcd_panel_handle_t panel;
    esp_err_t error = get_panel(&panel);
    if (error == ESP_OK) {
        error = esp_lcd_panel_co5300_set_brightness(panel, percent);
    }
    if (error != ESP_OK) {
        ESP_LOGE(TAG, "setting the brightness failed: %s", esp_err_to_name(error));
    }
    return error == ESP_OK;
}
