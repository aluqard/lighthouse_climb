# app_store

Keeps the best scores and the settings in NVS (namespace `tidewick`) through the
Engine's checksummed save helper, and the best run of each challenge (namespace
`tidewick_runs`, up to 2 KB each) directly, because the helper is limited to 256 bytes.

```c
app_store_data_t data;
app_store_load(&data);      /* defaults when nothing valid is stored */
data.best[data.difficulty] = 42;
(void)app_store_save(&data);
```

- Game loop only, after the Board has initialized NVS. `save` writes immediately and
  blocks for one flash write, so save at the end of a game or in the settings, not
  while playing.
- `app_store_upgrade.c` converts saves of older versions: change `APP_STORE_VERSION`
  and extend it whenever `app_store_data_t` changes. Covered by
  `tests/test_store_upgrade.c`.
- Bump `RUN_VERSION` in `app_store_runs.c` when the stairs of the challenges change.
- Unreadable data is logged and replaced by defaults; NVS is never erased here.
