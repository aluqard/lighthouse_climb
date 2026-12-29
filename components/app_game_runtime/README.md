# app_game_runtime

The Engine game module of Lighthouse Climb. Without the button module it turns touches into
presses with `app_game_view_touch()`; otherwise a touch only pauses. Each tick it takes button presses from
`app_buttons`, advances `app_game`, hands the events to `app_game_view` and
`app_feedback`, saves through `app_store`, applies volume and brightness,
passes the battery level to the view and the hint of gentle games to the LEDs. Rendering
gives the Engine's framebuffer to `app_game_view`. The same file runs on Host and
device; `host/host_platform.c` replaces the board-only components on the PC.
It depends publicly on `examples_common` for the Engine ABI type, privately on
the other app components and Raylib Lite.

```c
const raylib_lite_game_module_v1_t *module = app_game_runtime_module();
/* The Engine allocates module->state_size and drives the documented lifecycle. */
```

The getter returns an immutable borrowed descriptor without errors or timeouts.
The Engine allocates zeroed `state_size` bytes per instance and retains them through
shutdown. That storage holds the model and view handles. Shutdown stops the button
task and sound and releases both, including after partial initialization. Callbacks run serially on the owning
loop, never from an ISR or after shutdown. State/input remain valid for each call.

`initialize` ignores `asset_root` (there are no asset files) and returns 0, or -1 when
memory or the button task is unavailable. A panel that cannot turn or a missing battery
gauge is only logged. It must run before touch polling starts (see `app_battery`). `render`
returns 0 on a submitted frame, -1 if unavailable. `state_json` borrows output;
capacity counts bytes including NUL, while its result excludes NUL. It returns -1
for NULL output, zero capacity or truncation. Other results follow Engine ABI v1.

Callbacks do not wait on worker tasks, except shutdown (up to 2 s) and the short
flash write when a best score, a ghost or a setting is saved. A new brightness also waits for the
frame in flight, up to 0.2 s. Initialization and rendering use Engine
scheduling with no additional deadline. Its single drawing context permits one
active renderer; model instances remain isolated.

Project identity, viewport pixels and tick frequency (Hz) live in
`private/game_config.h`; this directory is never exported to another component.
Keep rules in `app_game` and drawing in `app_game_view`.

The current Engine Host runner accepts source lists but cannot declare component
include directories. Source files therefore reference application **public**
headers by relative path, while firmware also declares explicit CMake dependencies.
No private headers cross component boundaries and no third-party runner is patched.
