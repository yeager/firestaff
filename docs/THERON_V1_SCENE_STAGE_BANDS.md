# Scene stage bands

After $6B:C807 stores the selected stage to $2E39, it calls $C710.
The latter updates scratch state, then calls $68:4958 with A=0 at
$C743. If the stage is below four, $C74D calls it again with A=stage+1.
For these five values $4958 selects surface 8 and emits a rectangle with
x=$499E[A], width=$49A9[A], y=0 and height=8. Color is zero for A=0
and eight for A=1..4. The $46F9 path for A>=5 is outside this helper.

The source reader checks the corresponding JP and US code and reads the
five x and width entries from the caller-verified raw track. The native
consumer executes the two rectangles in source order. It preflights both
destinations before writing. It leaves the preceding $C710 scratch updates,
later neighbor draws, and $C81E/$C85D to the caller. It can be used after
the initial-canvas operation or on a subsequent source-authorized redraw.

An isolated JP cold replay observed $C807 with old selection $FF and
stage zero, then $C743 -> $4958 -> $4995 with command
`00 09 00 57 08`, followed by $C74D -> $4958 -> $4995 with
`08 09 00 2D 08`. The US source is checked independently. This
observation establishes command selection, not the complete scene.

Run `tests/test_theron_v1_scene_stage_bands_source.py` with
`FIRESTAFF_THERON_TRACK02_JP_RAW` or `FIRESTAFF_THERON_TRACK02_US_RAW`.
Set `FIRESTAFF_THERON_V1_SCENE_STAGE_BANDS_TEST_BINARY` to the compiled
C test to verify native VWR order for all four stages. Missing media
exits with status 77. Keep source media and captures private.
