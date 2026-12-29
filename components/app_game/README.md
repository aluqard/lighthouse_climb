# app_game

The rules of Lighthouse Climb: stairs, steps, water, the three modes, pause, records and menus. Pure C with no Engine, RTOS, display or clock dependency.

```c
app_game_handle_t game = NULL;
const app_game_config_t config = {
    .seed = 1, .tick_hz = 60, .best = {0},
    .settings = {.difficulty = APP_GAME_NORMAL, .volume = 3, .brightness = 5},
};
if (app_game_create(&config, &game) == APP_GAME_OK) {
    app_game_press(game, APP_GAME_BUTTON_CLIMB);          /* title: mode menu */
    app_game_press(game, APP_GAME_BUTTON_CLIMB);          /* start the marked mode */
    app_game_press(game, APP_GAME_BUTTON_CLIMB);          /* first step */
    app_game_update(game);                                /* one tick */
    const uint32_t events = app_game_take_events(game);
    const app_game_snapshot_t state = app_game_read(game);
    (void)events, (void)state;
    app_game_destroy(&game);
}
```

- One owner calls everything from one loop; there are no locks, waits or callbacks.
  Only create and destroy use the allocator.
- `press` takes edges, never levels. Presses are ignored while the game is frozen
  (paused, countdown), while Wick is stunned and for 0.6 s after a game
  ends. The exception: TURN gives up a paused challenge.
- A missing module changes no rule: the caller then turns touches into presses, and into
  `app_game_pick()` for menu rows. Losing it during a game pauses (`unplugged`), its return
  goes on after a countdown.
- `app_game_menu()` opens and closes the settings. Over a running game (`settings_open`, phase
  PLAYING) they take buttons after 0.6 s, lack the difficulty, and have a row that leaves for
  the title (record kept, no OVER event). `app_game_settings_item()` tells which item a row is.
- The water, the lantern and the race clock stand still until the first press of a game.
- The caller stores `bests`, `lantern_best` and `settings` and applies volume and brightness; the
  events NEW_BEST and SETTING tell when they changed. `best` belongs to the current
  mode and its difficulty or goal.
- After NEW_BEST in a challenge the caller stores `app_game_best_run()`: the ticks before
  each climb. `app_game_load_run()` gives it back after create; that is the ghost.
- The difficulty never changes during a game.
- `app_game_hint()` names the correct button in a running gentle game of the basic mode.
- Speeds are defined per second, so rules do not depend on `tick_hz`.
- `app_stairs.c` generates the zigzag; equal seeds give equal stairs.
  Challenges use fixed seeds: changing the generator or `COURSE_SEED` spoils stored ghosts,
  so bump `RUN_VERSION` in `app_store_runs.c` with it.
- `app_lantern.c` holds the numbers of the lantern mode, `app_race.c` clock, records and ghost.
