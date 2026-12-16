# Cold JP ground lookup capture

Run `python3 scripts/verify_theron_cold_ground_lookup.py TRACE` to verify
the external capture. Add `--media PATH --format bin` or
`--media PATH --format iso` to verify the authenticated JP image and source
instruction signatures as well.

The trace SHA256 is
`2fe36c7bae16c0ceb6ab604092b1e9ed1f232e5f88905cdcbace57992962ed9a`.
It identifies the private Mednafen PCE Fast cold JP frame-4233 capture.
The observed $5034 input is (1,0). At $504B the ordinal is 3, the
ground table pointer becomes $7063, and $503A returns $CC02.
The verifier checks event order, coordinate, pointer arithmetic and the
returned word. The private capture is not distributed with the project.

This observation covers one lookup. It does not establish subsequent object
dispatch or scene selection, and does not verify live RAM for other frames.
