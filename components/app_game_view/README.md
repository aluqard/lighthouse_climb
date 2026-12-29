# app_game_view

Draws every screen into a 480 x 480 RGB565 buffer and owns the animation state
(camera, hop, water, sparks). Depends only on `app_game`; it reads snapshots and
never changes the game.

```c
app_game_view_handle_t view = NULL;
if (app_game_view_create(&view)) {
    app_game_view_update(view, game, app_game_take_events(game)); /* once per tick */
    app_game_view_draw(view, pixels, stride_in_pixels);           /* any time after */
    app_game_view_destroy(&view);
}
```

- One owner, one loop. Create allocates about 475 KiB, mostly the cached sky.
  Update and draw do not allocate. The pixel buffer belongs to the caller.
- Pass every event exactly once; a missed START or CLIMB misplaces Wick.
- `app_game_view_set_battery` supplies the battery level; it stays hidden until then.
- `app_game_view_touch` tells what lies under a finger, for playing without the button
  module (`app_view_touch.c`). In that case the screens also explain it and
  tint the places to touch; a touched one lights up. Gentle games
  draw the key to press next, because there is no LED.
- The picture is always upright; `app_screen` turns the panel.
- The water is drawn at its true distance when close. A longer lead is squeezed so
  that the water stays visible at the bottom edge.
- While climbing, the lighthouse (`private/app_tower.h`) covers the middle of the sky;
  the hidden part of the sky is not copied. One floor is `APP_GAME_BEACON_STEPS` steps.
- `app_game_view.c` owns state and animation. The screens are in `app_view_play.c` (the
  climb), `app_view_lantern.c`, `app_view_race.c` (ghost, race sign, result) and
  `app_view_screens.c` (title, menus, end); `app_view_parts.c` holds shared parts.
- The lantern mode darkens by fading steps and repainting the tower's few color rows; the
  whole picture is never darkened, which would cost too much time per frame.
- `private/app_gfx.h` holds the anti-aliased drawing functions, `art_data.c` the
  baked sprites and glyphs, `private/app_texts.h` every text in four languages.
  After changing a text run `tools/art/bake_art.py`, which bakes the characters it uses;
  `tests/test_languages.c` checks glyphs, number places and the room for each text.
