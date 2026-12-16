# Theron's Quest V1 scene case 1

The bounded planner covers the original $DA22 call to bank $68 $4E2C
with A=$01. The source at bank $6A $DA01 reads the stage flag at $296F,X.
If bit 4 is set and $2977,X OR $297B,X is nonzero, $DA22 calls case 1.
The caller supplies the stage index as X, the selected champion byte at
$2E1C, and a host-side surface capacity of one through eight. The capacity
only bounds access. It does not determine the selected champion.

$4E2C sets $07 to X+3 and emits a rectangle with bytes
`01 00 00 46 1d`, followed by outlines `02 14 09 1a` and
`16 28 09 1a`. The first outline uses color 2. The second uses color 8
when X+1 equals the selected champion byte at $2E1C and color 2 otherwise. The rectangle and outline
helpers implement these commands separately.

## Evidence and limits

JP Track 02 raw SHA-256 is
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`.
The source offset convention is described in the rectangle drawing document.
The source test checks code bytes for the dispatch and command sequence.

An isolated cold JP trace, SHA-256
`f02800f4bddec3b5ab4a1311cd6484115ac67be891ae0cde3af13dd44aea04b5`,
observed $CDCF and $CDF4 with map handle $CC02, then $CE19 and
$CE55 with stage 0. $5BA3 ORed $5B into the initial stage flag $04,
producing $5F. At $DA22 the stage bounds were $00AF. The case 1
call reached $4E2C with A=1 and X=0, and $4E57 emitted the first
outline. Separate [outline evidence](THERON_V1_OUTLINE_DRAW.md) checks
the resulting VWR writes.

This trace establishes the observed dispatch and emitted commands. It
does not establish that $CC02 alone determines the stage flag, bounds,
or every case selection. Those inputs must be derived by the map and
stage processing. Other dispatch cases and the full scene remain open.

Set `FIRESTAFF_THERON_TRACK02_JP_RAW` for the private source test.
Optionally set `FIRESTAFF_THERON_V1_SCENE_FLOW` to the private trace.
Missing media exits with status 77. Keep original media and traces private.
