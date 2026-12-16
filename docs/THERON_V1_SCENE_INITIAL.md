# Initial scene canvas

The initial canvas is prepared when the source has no previous selected
stage. At JP $6B:C7C6 the source saves X to $BB. $C7CA returns when X
matches $2E39. For a non-$FF X, $C7D1 tests the OR of $2977,X and
$297B,X and returns when both bytes are zero. $C7DE then calls $68:4927
when the old $2E39 is $FF. The US code uses $2E3A and the corresponding
$68:492D entry.

The banked call at $68:4927 targets $6B:C7F5. It selects surface 8
and issues the $70:B920 clear rectangle. The caller then switches to
the drawing bank and calls $70:BA4A with color $08 and the inline
five-record contour list. US equivalents are $6B:C803 and
$68:4939 calling $70:BACD. The geometry bytes match between the
verified JP and US tracks.

The isolated JP cold replay observed $6B:C7E5 with previous selection
$FF, X=$00 and bounds $00AF. It reached $68:4927 and $68:4933
before $6B:C7EA and $C807 committed the new stage. Frame-4300 VRAM,
VCE, SAT, surface and VDC state matched the existing reference capture.
US is source-verified here and has no corresponding live capture claim.

`theron_v1_scene_initial_read` reads the commands from a caller-verified
raw Track 02 image. `theron_v1_scene_initial_to_vdc` executes the bounded
initial clear and contour through the native VDC, using the supplied
surface table. It accepts a previous selection of $FF, a stage in the
four-slot range and nonzero bounds. The caller owns stage selection,
state mutation, subsequent scene drawing and VDC timing.

Run `tests/test_theron_v1_scene_initial_source.py` with
`FIRESTAFF_THERON_TRACK02_JP_RAW` or `FIRESTAFF_THERON_TRACK02_US_RAW`
pointing to private raw tracks. Set
`FIRESTAFF_THERON_V1_SCENE_INITIAL_TEST_BINARY` to the compiled C test
to verify native execution and VWR order. Missing media exits with 77.
Keep original media and captures outside the repository.
