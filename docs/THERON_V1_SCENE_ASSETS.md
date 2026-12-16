# Theron scene source assets

During verified party initialization, the boot profile copies the initial
canvas commands, stage bands, draw records, neighbor descriptors and surface
table from the original Track 02 BIN before releasing the temporary media
buffer. The profile owns these bounded values for its lifetime. Dungeon
resets do not invalidate them.

The reader checks the full image identity and supports the JP and US
MODE1/2352 layouts accepted by the underlying scene readers. Other layouts
leave the scene assets unavailable. A failed read leaves the output unchanged.

These assets establish source availability only. The live scene selector,
its source flags, device state and display timing remain separate inputs.
No scene is drawn or selected by the asset reader.

Set `FIRESTAFF_THERON_TRACK02_JP_RAW` or
`FIRESTAFF_THERON_TRACK02_RAW` to a private original BIN and
`FIRESTAFF_THERON_V1_SCENE_ASSETS_TEST_BINARY` to the compiled
`test_theron_v1_scene_assets` executable. Run
`tests/test_theron_v1_scene_assets_source.py`. Missing inputs return 77.
