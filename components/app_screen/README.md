# app_screen

Turns the panel's scan direction so that the picture is upright when the board is
held with its right edge, and the button module, pointing down. Also sets the brightness.

```c
(void)app_screen_turn_right_edge_down();
(void)app_screen_set_brightness(80);          /* percent */
```

- Turn once from the game module's `initialize`: the Board exists and no frame is in
  flight. The panel handle stays owned by the Board Manager.
- The display controller rotates by itself, so frames cost no extra time.
- Brightness may change any time between frames. It first waits for the frame in
  flight, because frames are sent by another task over the same bus.
- Touch coordinates arrive unrotated; `app_screen_turn_point()` converts them.
- Iris screenshots show the frame before rotation; check the real panel by eye.
