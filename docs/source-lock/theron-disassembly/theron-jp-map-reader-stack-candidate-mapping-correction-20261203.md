# JP map-reader stack-candidate mapping correction — 2026-12-03

## Result

The r20 state-only map-reader trace records 99 `$AE66` instruction contexts.
All 99 have `MPR0=$FF`, `MPR1=$F8`, and `caller_return_pc=$FFFF`. The separate
`stack_return_candidate_pc` field contains `$0D08` in 50 rows and `$0D0A` in 49
rows. These values are not verified callers.

The recorded `MPR0=$FF` does **not** map to System Card ROM. Mednafen's PCE
bus setup maps MPR bank `$FF` to `IORead`/`IOWrite`; the System Card ROM mapper
only initializes ROM banks `$00-$7F`, CD RAM `$80-$87`, and System Card RAM
`$68-$7F`. The previous interpretation of `$0D08/$0D0A` as offsets in BIOS
bank 31 was incorrect and is withdrawn. Under the mapping recorded at `$AE66`,
these logical addresses resolve through I/O, not executable BIOS bytes.

This still does not prove that the candidates are invalid return addresses:
the MPR mapping could change before a return, and the trace does not show the
relevant bank writes or the call/interrupt path. `caller_return_pc=$FFFF`
remains unresolved. Do not source-map the candidate values to any ROM until a
capture establishes the mapping at the time execution would resume.

## Evidence and limits

The examined trace is
`/home/trv2/.cache/firestaff-theron-context64-capture-20261202/output/map-reader-consumer.trace.pce-fast-movement-context`,
SHA-256
`60dc167808e033ee92b5ea7240a9342563fbce5b0743e50b1262cf40dc69af5b`. It is
an emulator-generated state-only movement trace; its source file and the
System Card image remain outside Git. The recorded MPR value identifies the I/O bank for these logical addresses,
but it does not establish the mapping at the time execution would resume or
provide caller attribution.

The bounded PCE Fast movement-context instrumenter now records the candidate's
raw low/high stack bytes, logical and physical stack addresses, and up to 128
preceding instruction contexts once for each observed `$0D08/$0D0A` candidate.
This improves the next capture but does not add caller attribution. Stack-write
provenance and any MPR writes that could change the return mapping still need
an independently validated join. Then source-map and validate the active
call/interrupt path. Continue joining `$AE66`'s Map 3 reads through
the active-map selector, party pose, tile consumer and atomic VDC/VCE/VRAM
frame. This result does not establish active-map, pose, tile, rendering, or
gameplay semantics. See the [instrumenter](../../../scripts/instrument_mednafen_theron_pce_fast_movement_context_trace.py).
