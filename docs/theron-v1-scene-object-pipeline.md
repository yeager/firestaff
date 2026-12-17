# Theron scene object pipeline

The object pipeline connects the $C1DF entry, $C39E pattern preparation,
$C200 descriptor decoding and clipping through $C1E5. The source-qualified
reader checks the JP and US media before exposing the pipeline.

A draw route yields $C515 with the saved MPR5 held in the draw state. The
caller executes $C515 and completes the return with
`theron_v1_scene_object_draw_after_draw`. Rejected objects return directly
through the common continuation. The caller supplies live memory mappings,
writable source operands and the original JSR return address.

The integration test exercises the call and return using an instruction-derived
memory fixture with authenticated regional media. The separate descriptor and
clipping tests compare against hash-verified cold JP traces. Frame scheduling
and display ownership remain with the caller.

The optional joined trace test matches 12 cold JP frames across $C200,
$C3A8 and $C3F8 captures. All three input traces are SHA-256 checked. The
initial high zero-page bytes are taken from the $C3F8 capture, since the
descriptor capture contains only $00..$A3. The test compares the full
zero page and bounds at $C1E5 and the selected MPR3/MPR4 banks.
