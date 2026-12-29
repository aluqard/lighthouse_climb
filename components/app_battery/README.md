# app_battery

Charge level of the board's battery, read from its BQ27220 fuel gauge.

```c
(void)app_battery_start();                     /* once, from the game's initialize */
const app_battery_t battery = app_battery_read(); /* any time, any task */
if (battery.known) { /* battery.percent, battery.charging */ }
```

- The gauge shares its I2C bus with the touch controller. The bus belongs to the
  Engine's Board Manager; this component lends it to the BSP with `bsp_i2c_attach`.
- Attaching checks the gauge's profile, which is slow and must not overlap touch
  polling. The Engine starts touch after the game's `initialize`, so start there. A
  failed attach is not retried: the level stays unknown until the next boot.
- One task reads the gauge every 10 seconds and publishes a single atomic word.
- There is no stop; the task lives as long as the program.
