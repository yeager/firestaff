# JP `$4FA7` same-page source candidate (2026-12-04)

## Authenticated reader and conditional address projection

This analysis uses authentic Japanese Rev. 1 raw Track 02 `TQJP02.bin`
(SHA-256
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`) and its
hash-verified MODE1/2048 projection. The existing `$50D2` reader window is
256 bytes at raw BIN offset `0x95ed2`, which projects to offset `0x128d2` and
occurs once in the projection. `$50D2` and `$4FA7` both lie in the HuC6280
`$4000-$5fff` MPR window. Under the conditional assumption that this reader
copy and its same-MPR callee are projected from one contiguous source window,
the corresponding `$4FA7` address is
`0x128d2 + ($4fa7 - $50d2) = 0x127a7`.

The 64-byte candidate at projection offset `0x127a7` has SHA-256
`5c63ad3cd26c72c178a9520005417c543b51960c3b9fe445ccd5405c2f4cc671`. It
occurs six times in the authenticated projection. The candidate locations are:

| Projection offset | Candidate LBA | Raw BIN offset |
|---:|---:|---:|
| `0x127a7` | 3626 | `0x95c77` |
| `0x527a7` | 3754 | `0xdf477` |
| `0x927a7` | 3882 | `0x128c77` |
| `0xd27a7` | 4010 | `0x172477` |
| `0x1127a7` | 4138 | `0x1bbc77` |
| `0x1527a7` | 4266 | `0x205477` |

The offline [verifier](../../../scripts/verify_theron_jp_4fa7_same_page_candidate.py)
authenticates the raw BIN and projection, verifies the unique `$50D2` source
window, checks the same-MPR address relation, and confirms the candidate
occurrence set and source locations. Three loops against the authentic local
raw BIN passed.

## Bounded disassembly

MAME 0.285 `unidasm -arch h6280 -basepc 0x4fa7 -skip 0x95c77 -count 64` was
run on TRV2. Three listings had the same SHA-256:
`b5d040b400e43b249675db4a8f82756ee115a5fca9635f54865906d135b68d0a`.
The opening instructions are:

```asm
4FA7: 29 FF       AND #$FF
4FA9: 10 06       BPL $4FB1
4FAB: C8          INY
4FAC: 38          SEC
4FAD: E9 20       SBC #$20
4FAF: 80 F6       BRA $4FA7
4FB1: 60          RTS
4FB2: E0 00       CPX #$00
4FB4: 30 03       BMI $4FB9
4FB6: E4 2D       CPX $2D
4FB8: 60          RTS
4FB9: 38          SEC
4FBA: 60          RTS
4FBB: C0 00       CPY #$00
4FBD: 30 FA       BMI $4FB9
4FBF: C4 2E       CPY $2E
4FC1: 60          RTS
```

This records instruction-level behavior only: a signed accumulator path
subtracts `$20` while incrementing Y until the accumulator is nonnegative,
then returns; adjacent code checks X and Y against zero and `$2D/$2E`. It does
not identify the semantics of those values or the routine's game-level role.

## Runtime and source-ownership boundary

The movement-context V5 observer allocates `$4FA7` an independent
`map_index_reader_instruction_context` quota. A later bounded state-only
capture recorded 434 ordered `$50E4` to `$4FA7` pairs. Each `$50E4` window
encodes `JSR $4FA7`; each callee's MPR1-mapped stack bytes derive `$50E7`, and
the caller and callee use the same MPR page. Both complete instruction windows
match six authentic Track 02 payload occurrences, so this source match still
does not select the loaded copy. The trace does not join CD reads to RAM writes
and does not identify an active map or party pose, prove a tile consumer or
visible response, or establish gameplay or native parity. Next, capture cold
source provenance and join the selected reader to independently verified
map/pose data and atomic VDC/VCE/VRAM state. Exact trace provenance and hashes
are recorded in the [locator analyzer report](theron-jp-map-locator-read-analyzer-20261203.md).
