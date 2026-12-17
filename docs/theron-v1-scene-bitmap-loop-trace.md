# Theron bitmap loop trace verification

The optional private JP capture records the first 64 $C522-to-$C529
windows that reach the row callback. Each $C522 resets the window;
$C6C3 marks the nonempty path, and $C721 increments the advance count.
At $C529 the probe records the CPU-local Y and P, accumulator, and
$20/$21/$80/$81. The probe requires MPR6=$69 and MPR1=$F8.
It uses Mednafen PCE Fast with the authentic JP Track 02 and cold input
replay. The trace is private and is not included in the repository.

Set FIRESTAFF_THERON_BITMAP_LOOP_TRACE to the captured file and run
`python3 tests/test_theron_v1_scene_bitmap_loop_trace.py`.
The test exits 77 when the path is absent, rejects a different SHA256,
and checks all 64 records. The expected SHA256 is
`d687a4573a74b767d140acb9e62394e9a65470eb5bc50455a538688b51b6a329`.
The capture has 61 nonempty and 3 empty windows. All 64 have one $C721
advance and A=$21. Y=$81 for the nonempty windows and Y=$20 for the
empty windows. This verifies the callback input projection for these
windows, including the empty path. It does not establish other scene
routes, interrupt timing or full CPU emulation.

A second private cold JP capture records the initial $C618 source byte.
Its SHA-256 is `8385a1aeca8da0d305dd69c61b6e4ed0a886e9d338e0c33d8f769baeabb0cf23`.
Across 64 callbacks, the initial byte was nonzero exactly when $C6C3
was reached. The 61 nonempty and 3 empty cases also matched A/Y and
the single $C721 advance. This supports the loop branch for the captured
window only.
