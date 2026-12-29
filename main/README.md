# main: Engine composition entry

The Engine's `examples_common` component provides `app_main()` and startup order.
`game_entry.c` asks the Board for one touch point and no motion sensor, and selects `app_game_runtime_module()` through the unchanged
`raylib_lite_game_module_v1()` ABI. This getter has no arguments, never fails,
returns a borrowed immutable descriptor, and is thread-safe/nonblocking.

Private dependencies: the application runtime, Engine launcher and selected Board.
There are no exported application headers or business state here. The component
keeps the Engine's asset build helper; the game declares no asset files. Dependency versions/overrides are centralized in `idf_component.yml`.
Build/run via the workspace commands in the root README. Host uses the same entry
and components, selected explicitly by `game.sim.json`.
