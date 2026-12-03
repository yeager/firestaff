# JP map-reader stack-candidate System Card projection — 2026-12-03

## Result

The r20 state-only map-reader trace records 99 `$AE66` instruction contexts.
All 99 have `MPR0=$FF`, `MPR1=$F8`, and `caller_return_pc=$FFFF`. The separate
`stack_return_candidate_pc` field contains `$0D08` in 50 rows and `$0D0A` in 49
rows. These values are not verified callers.

The authentic System Card 3.0 image at
`/home/trv2/firestaff-theron-evidence/firmware/syscard3.pce` has SHA-256
`df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1` and
length 262,656 bytes. Mednafen's PCE loader removes its 512-byte copier header;
the remaining 262,144-byte ROM is 32 banks of 8,192 bytes. Its ordinary ROM
mapping uses `bank = MPR % bank_count`, so `MPR0=$FF` selects bank 31. The
logical candidate maps to raw-image offset
`512 + 31*8192 + candidate`:

| Logical candidate | Raw image offset | Source bytes |
|---|---:|---|
| `$0D08` | `$03EF08` | `20 7F C4 44 7F C4 44 7F` |
| `$0D0A` | `$03EF0A` | `C4 44 7F C4 44 7F C9 12` |

Under a sequential decode beginning at `$0D08`, the first bytes are `JSR
$C47F`; `$0D0A` lies in that instruction's operand. This is only a byte-level
observation. The trace has no executed System Card PC at either candidate and
does not establish the instruction boundary, a call site, or a stack return.
These candidates must not be matched against JP Track 02 code or treated as
the `$AE66` caller. `caller_return_pc=$FFFF` remains unresolved.

## Evidence and limits

The examined trace is
`/home/trv2/.cache/firestaff-theron-context64-capture-20261202/output/map-reader-consumer.trace.pce-fast-movement-context`,
SHA-256
`60dc167808e033ee92b5ea7240a9342563fbce5b0743e50b1262cf40dc69af5b`. It is
an emulator-generated state-only movement trace; its source file and the
System Card image remain outside Git. The projection explains which ROM image
the logical addresses can address under the recorded MPR value, but it does
not authenticate a runtime BIOS fetch or caller attribution.

The next useful capture must retain the actual stack bytes and stack pointer,
their writes, the mapped page and source-matched instruction PCs that establish
the active call/interrupt path. Continue joining `$AE66`'s Map 3 reads through
the active-map selector, party pose, tile consumer and atomic VDC/VCE/VRAM
frame. This result does not establish active-map, pose, tile, rendering, or
gameplay semantics.
