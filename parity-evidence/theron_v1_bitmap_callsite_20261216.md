# Theron bitmap call sites

## Supported boundary

The adapter enters the observed $B920 calls after the caller has prepared
$07 and mapped MPR5=$70. It verifies the caller's live JSR and inline bytes,
then runs the bitmap chain and one tile per step against the caller's
mapped memory and native VDC. On the final tile it restores the source
scratch and returns the continuation PC and A. A changed MPR mapping or
unsupported site is rejected. Earlier completed tiles remain committed
if a later step fails.

| Caller bank | JP raw JSR return | US raw JSR return | JP width × height | US width × height |
| --- | --- | --- | --- | --- |
| $6B | $C800 | $C80E | 96 × 40 | 96 × 40 |
| $6B | $C871 | $C87F | 69 × 9 | 69 × 9 |
| $6D | $DA3A | $DB83 | 160 × 16 | 160 × 6 |
| $6D | $DA42 | $DB8B | 160 × 16 | 160 × 6 |
| $6A | $DAC7 | $DADA | 43 × 7 | 43 × 7 |

The addresses are raw JSR return addresses. $44FB/$4501 maps MPR5
using A plus the live $00 byte. Four JP sites and the corresponding
US sites use A=$08 before the call. The US $DB83/$DB8B pair shares an
earlier mapping call. $07 is checked where the source fixes its value.
The last site's mode remains caller-owned.

These sites have fixed inline rectangles. The adapter does not establish
the scene selector that invokes them, the timing of those calls, or the
first-person world drawing path. It must be invoked at the matching
source boundary with the live VDC state. CPU stack and IRQ timing remain
external.

## Verification

Run `python3 tests/test_theron_v1_bitmap_callsite_source.py` with
`FIRESTAFF_THERON_TRACK02_JP_RAW`, `FIRESTAFF_THERON_TRACK02_US_RAW`,
`FIRESTAFF_THERON_TRACK02_JP_ISO` or
`FIRESTAFF_THERON_TRACK02_US_ISO` set. Exit 77 means no media was
provided. The legacy RAW variable names are also accepted. This
checks the regional call instructions, records and bank-mapping helper.

The native unit test exercises all ten regional sites with isolated
test memory, checks mapping rejection and verifies tile counts and
continuations. The optional trace test accepts a Mednafen callsite TSV
and its adjacent .initial and .final files. Each initial record contains
the 8192-byte MPR1, MPR2 and caller pages followed by 65536 VRAM bytes.
Each final record contains the 8192-byte MPR1 page and 65536 VRAM
bytes. The private x86-64 probe stores VRAM words in little-endian
order. It logs every VWR commit during the call.

The cold JP capture covers $C800 and $C871, with 1,248 matching VWR
commits, matching final VRAM, and matching pointer, scratch and backup
bytes. SHA-256 values for TSV, initial and final are respectively
`c36c91b62e55386a34b6704c03366c0183b8a88dc5219f1732323337c11f7cd8`,
`c3227a93ff239fa3152a6c05bb577f761c97f001569fd90097aaff058f3afe61` and
`65b5e0ba86a7a9c8154621cfdbeb1ebe5f253dbcbb1339057b2c4bf1fba3eecd`.
The capture is not distributed. Other sites and US runtime behavior
remain unverified by this trace.
