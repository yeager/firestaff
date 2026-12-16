# Scene neighbor bands

JP $6B:C772 branches on $BB after the initial $C710 setup calls.
The following lists give the $4958 arguments in execution order.
Each argument is conditional on the corresponding live byte being nonzero.

| $BB | Arguments and conditions |
| --- | --- |
| 0 | 8 if $B8, 9 if $B9, 10 if $BA |
| 1 | 5 if $B7, 9 if $B9, 10 if $BA |
| 2 | 6 if $B8, 5 if $B7, 10 if $BA |
| 3 | 6 if $B8, 5 if $B7, 7 if $B9 |

For A=5..10, $68:4958 first calls $46F9 with A=0 and X=A-5.
$46D4 walks the records at $6B:7857 on JP, clearing bit 7 of the
selected third byte while preserving its low bits. The six records have
nonzero, non-$FF first bytes and a terminating zero follows them. US uses
$6B:7865. The drawing command selects surface 8, color 8, y=0 and
height 7. Its x and width come from the corresponding $4958 tables.

The reader checks the source branch, mask routine, command construction
and record layout in both tracks. The native consumer receives live
$BB, $B7..$BA and mutable third bytes of the six records. It clears the
selected flag before each rectangle, preserving source order. The
first two record bytes must retain the verified layout. The caller
owns other scratch state, bank mapping and later scene calls.

The isolated JP cold replay reached $C772 with $BB=0 and
$B7..$BA = 01 00 00 00, so it issued no neighbor draws. The replay
does not establish a live nonempty neighbor case. Tests exercise all
stage and visibility combinations against the source branches and
authentic JP and US tables.

Run `tests/test_theron_v1_scene_neighbors_source.py` with
`FIRESTAFF_THERON_TRACK02_JP_RAW` or `FIRESTAFF_THERON_TRACK02_US_RAW`.
Set `FIRESTAFF_THERON_V1_SCENE_NEIGHBORS_TEST_BINARY` to the compiled
C test to verify VWR order and flag updates. Missing media exits with 77.
Keep original media and captures private.
