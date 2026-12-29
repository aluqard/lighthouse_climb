# Lighthouse Climb (등대 오르기)

The project, its firmware and its saved records keep the working name `tidewick`.

This is one project of an [ESP-Mosaico workspace](https://github.com/esp-mosaico/esp-mosaico-vibe),
not a workspace of its own: clone it into `projects/tidewick` there, because the build and
the tests look for the workspace two folders up.

An original endless stair climber for ESP-Mosaico, played with the two mechanical
buttons of the Interaction module. Wick, a hermit crab carrying a lantern, climbs
shell steps while the sea rises behind.

## Playing

Plug the Interaction module into the **right** slot and turn the board clockwise
until the module is **below** the screen.

| Button | Playing | Title | Menus | Game over |
| --- | --- | --- | --- | --- |
| Left | Turn around and climb one step | Settings | Next row | Title |
| Right | Climb one step ahead | Choose a mode | Use the row, or go back | Play again |
| AI button of the board | Pause and open the settings, again: go on | Settings | Title | Title |

### With or without the button module

The game notices by itself whether the module is plugged in. Rules, modes and records are the
same either way; hold the board the same way up.

![The buttons with and without the module](listing/controls.png)

| | With the module | Without the module |
| --- | --- | --- |
| Climb | Left or right button | Touch the left or right half of the screen; two thumbs may overlap |
| Menus | Left: next row, right: use it | Touch a row or a drawn key |
| Feedback | The LED beneath the held button | The lower part of both halves is tinted in the color of its button and lights up when touched |
| Next button in gentle basic games | The LED beneath it | The key is drawn on the screen |
| Touching the screen in a game | Pauses and resumes | Climbs |
| AI button | Pauses and opens the settings | The same |

- Unplugged during a game: the game pauses and says so. Touching the screen goes on by touch,
  plugging the module in again goes on with the buttons. Both wait for a 3 second countdown
  once the climb has begun.
- Plugged in during a touch game: the buttons take over after the same countdown.
- While the settings are open or the game was already paused, plugging in does not resume it.

### Basic mode

- A step in the wrong direction, or water at Wick's feet, ends the game.
- Every climbed step pushes the water back by one step, up to a lead of 10.
  The water speeds up with height. A big wave is announced every 60 to 90 steps.
- A beacon every 50 steps pushes the water back by 4 steps; colors change every 100.
- The stairs climb a lighthouse. Every 50 steps are one floor; the sign on the right shows
  the floor, starting at 1, and a bar for the way to the next one.

### Keep the lantern

- Three lives. A miss, the water or a dark lantern costs one; Wick blinks for a second and
  goes on from the same step. Every 100 steps heal one life, up to three.
- The lantern burns down with time, and the far steps disappear first. A candle waits about
  every 40 steps and lights it fully again. After going dark it burns on at half light.
- There are no big waves. Every 50 steps begin a new stage, shown on the sign on the right:

| Stage | Steps | Water, steps per second | Lantern burns for |
| --- | --- | --- | --- |
| 1 | 0-49 | 1.5 | 24 s |
| 2 | 50-99 | 2.1 | 17 s |
| 3 | 100-149 | 2.8 | 13 s |
| 4 | 150-199 | 3.5 | 10.5 s |
| 5 | from 200 | 4.2 | 9 s |

### Challenge

- A race to 200, 400, 600, 800 or 1000 steps, chosen before the start. The water stays away.
- The clock runs from the first press. A miss holds Wick in place for 2 seconds.
- The best run of every goal is kept with its height and time: higher is better, then faster.
  It climbs along as a ghost. Each goal always has the same stairs.
- The sign shows the lead over the ghost in steps, the bar both runners on the way to the goal.
- While paused, the left button gives up; the height reached so far still counts.

### In every mode

- The LED beneath a button lights up while it is held, in the color of that button on the
  screen: left mint, right yellow. In a gentle basic game the LED beneath the button to press
  next is lit instead.
- The AI button pauses and opens the settings: volume, brightness, language, main menu and
  resume. Difficulty is missing there, because records belong to it. A game left through
  "main menu" keeps its record; pressing the AI button again goes on.
- The title and settings screens show the battery level: green with a bolt while
  charging, red at 15 % or less.
- Settings: difficulty (basic mode only), volume (off, 20-100 %), screen brightness (20-100 %)
  and language (Korean, English, simplified Chinese, Japanese). They
  and all records and ghosts survive a power cycle.

| Difficulty | Water, steps per second at 0 / 100 / 300 steps | Big wave |
| --- | --- | --- |
| Gentle | 1.1 / 2.1 / 3.2 | x 1.2 |
| Normal | 1.5 / 2.8 / 4.2 | x 1.35 |
| Rough | 2.0 / 3.6 / 5.5 | x 1.5 |

## Commands

From the workspace root (see the workspace docs for the environment):

```sh
python mosaico.py game sim --project projects/tidewick
python mosaico.py game build --project projects/tidewick
python mosaico.py iris system-update --project projects/tidewick
```

Simulator keys: Left/A = left button, Right/D = right button, Up/W/Space = AI button, S = unplug or plug in
the module, mouse click = touch. Sound, vibration, LEDs, storage, brightness, the
battery gauge and the panel rotation exist only on the board (`host/host_platform.c` replaces them).

## Checks

```sh
python projects/tidewick/tests/run_tests.py     # rules, buttons, drawing, sound, storage
python projects/tidewick/tests/play_sim.py      # plays the real game in the Engine Host
```

`play_sim.py --shots DIR` also saves one picture of every screen. Both need a C
compiler; `play_sim.py` needs the workspace Python and a prepared Engine.

## Structure

Dependencies flow `main -> app_game_runtime -> the other app_ components`; only
`app_game_view` also depends on `app_game`. Contracts are in each component README.

- `app_game`: rules, pure C.
- `app_game_view`: drawing and animation, pure C.
- `app_buttons`: module discovery, button sampling (also the AI button), module LEDs.
- `app_feedback`: synthesized sounds and vibration.
- `app_store`: best scores, settings and ghosts.
- `app_battery`: charge level from the board's fuel gauge.
- `app_math`: fast sine; `sinf()` costs about 2920 cycles on this chip.
- `app_screen`: turns the panel for the clockwise holding position.
- `app_game_runtime`: the Engine game module that connects them.

`tools/art/bake_art.py` draws all sprites and bakes the needed glyphs of Noto Sans KR, SC
and JP (SIL Open Font License 1.1) into `components/app_game_view/art_data.c`. Run it again
after changing art or a text in `private/app_texts.h`; the script names the places to
download the fonts from. `tests/test_languages.c` reports characters without a glyph and
translations that are too wide.

The BSP is used only for the module slots and the battery gauge. `sdkconfig.application.defaults` keeps
its display support off, because the Engine's Board owns the panel.

`cmake/i2c_master_fix.cmake` compiles a corrected copy of ESP-IDF's I2C master driver. Without
it the board can panic while it looks for the button module
([esp-idf issue 19204](https://github.com/espressif/esp-idf/issues/19204)). Remove it once the
pinned ESP-IDF contains that fix; the build stops with a message when the driver has changed.

`mosaico-ideas.json` and `listing/` are the entry in the [IDEA Center](https://mosaico.ai/en/software):
`tools/art/listing_art.py` draws its pictures, `tools/art/listing_text.py` bakes the texts for the
device. `python mosaico.py project package --project projects/tidewick --output FILE.zip` packs them
with the built `.irisfw`.

Format rules and hook setup are in `tools/quality/`.

## License

[Apache License 2.0](LICENSE). The glyphs baked into `components/app_game_view/art_data.c` and
`listing/device/` come from Noto Sans KR, SC and JP and stay under the
[SIL Open Font License 1.1](https://openfontlicense.org).
