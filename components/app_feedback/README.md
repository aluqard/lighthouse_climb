# app_feedback

Sound cues and vibration for game events, using the Engine's audio and feedback
helpers.

```c
app_feedback_start(.6f);          /* volume 0..1 */
app_feedback_play(APP_FEEDBACK_BEACON);
app_feedback_stop();
```

- Call from the game loop only, after the Board exists. `start` renders the cues once
  into PSRAM (about 220 KiB) and starts the codec; `play` does not wait.
- `app_feedback_set_volume(0)` silences the sound; vibration stays on.
- Rendered cues stay allocated until reboot, because the Engine keeps pointers to
  registered assets.
- Without audio or memory the game stays silent; there is no error to handle.
- `app_cues.c` synthesizes the sounds in pure C and is covered by `tests/test_cues.c`.
- Beacons, candles, lives and the end of a game vibrate; stepping does not.
- `start` installs the LEDC fade service, which the Engine's motor calls need.
