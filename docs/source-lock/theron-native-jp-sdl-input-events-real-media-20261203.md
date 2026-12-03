# Native Theron JP SDL Input Events on Authentic Media (2026-12-03)

## Build and source identity

The native Firestaff application was configured in Debug mode and built on
TRV2 for Linux x86-64 with GCC 15.3.0, SDL3 and SDL3_ttf. The source revision
was `ae4ab4158124f153e38234a33463b17d08898663`; the executable SHA-256 was
`4235d0f9dd5fabf4e90b6a79c9b734606ee16fff70086e5f6a733f49124c3e87`.

The input source was authentic Japanese Rev. 1 `TQJP02.bin`, MD5
`b7afb338ad31be1025b53f9aff12d73a`. The test launched Firestaff's native
`--theron-native jp --debug` route through its regular SDL event loop. It did
not launch a reference emulator or use an emulator-generated state.

## Routes verified

`tests/test_theron_v1_jp_sdl_input_events.sh` completed three consecutive
loops. Each loop checked the loaded Theron runtime, the authentic Track 02
identity, expected party coordinates/direction, and per-route debug action
receipts for:

- Keyboard movement and Button II turn and movement chords.
- Mouse-panel sidesteps, movement, champion selection and wait.
- Touch swipe forward and turn.
- Pickup, inventory selection and drop of the source-backed wooden shield
  from the authenticated JP Ak-Tu-Ba level-0 path.

All three loops printed the test's pass result. The test stops at these
bounded native routes; it does not establish parity with original PCE input
sampling, a source-driven dungeon viewport, combat, audio, save progression,
or complete Theron gameplay parity.

The test can be repeated with authentic Track 02 staged at the configured
media root:

```sh
FIRESTAFF_THERON_JP_RAW_BIN_ROOT=/path/to/authentic/theron \
FIRESTAFF_TEST_SCRATCH_ROOT=/path/to/scratch \
  bash tests/test_theron_v1_jp_sdl_input_events.sh /path/to/firestaff
```
