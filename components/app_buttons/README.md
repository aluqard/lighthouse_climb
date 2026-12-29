# app_buttons

Owns the Interaction module in the right slot: discovery, the two mechanical
buttons and the LEDs beneath them. Also reads the board's AI button (GPIO7) as `HOME`. Uses the BSP's `mosaico_module_interact` driver.

```c
if (app_buttons_start()) {
    app_button_t button;
    while (app_buttons_take(&button)) { /* one press */ }
    app_buttons_stop();
}
```

- One FreeRTOS task (priority 6, 4 KiB stack) owns the driver handle, samples every
  5 ms and hands presses over in a queue of 16. All public calls belong to the game
  loop and do not block, except `stop` (up to 2 s).
- A press counts after two equal samples, a release after four
  (`private/app_button_filter.h`). A button held while plugging in is not a press.
- `SEARCHING` lasts at most about 2 s after start. The driver notices an unplugged
  module after about 0.75 s (`MISSING`); the task keeps trying to open it again.
- The LED beneath each button shows the color of the drawn button while it is held
  (`private/app_button_light.h`). `app_buttons_show_hint()` replaces this with a steady
  light beneath one button until `app_buttons_clear_hint()`. The four LEDs at the top of
  the module stay dark.
- Buttons are read as plain GPIO levels; no interrupt handler is installed. The BSP's own
  driver for the AI button installs one, so it is not used here.
- `HOME` is sampled by an `esp_timer` every 5 ms, so it also works without the module.
- `KEY_L_IS_LEFT` in `app_buttons.c` decides which key is the left one when the
  board is held with the module below the screen.
