# JP `$AE66` Map 3 lookup correlation — state-only r20 — 2026-12-02

## Source identity and disassembly

This analysis uses authentic Japanese Rev. 1 Track 02 (`TQJP02.bin`, MD5
`b7afb338ad31be1025b53f9aff12d73a`) and the retained r20 PCE Fast
movement-context trace. The 64-byte source window at the runtime `$AE66`
entry has SHA-256
`277b5c0b064d5a53ec52539394ee02e4f4f3b976f9c6d2147bd8b94e83da6771` and
occurs once in the MODE1/2048 user-data projection, at offset `0x92666`.
Only this source-matched window is used for the disassembly below.

```asm
AE66: 7D F6 6D    ADC $6DF6,X
AE69: AA          TAX
AE6A: BD 1D 6E    LDA $6E1D,X
AE6D: 8D C0 AE    STA $AEC0
AE70: BD 4F 6E    LDA $6E4F,X
AE73: 8D C1 AE    STA $AEC1
AE76: BD 81 6E    LDA $6E81,X
AE79: 8D C2 AE    STA $AEC2
```

The first instruction reads the Map 3 address `$6DF6 + X`. The following
instructions add that byte to A, move the sum to X, perform three indexed
table reads, and store their results to `$AEC0-$AEC2`. This describes the
source-matched instruction sequence; it does not assign a gameplay meaning
to the input byte or the three output values.

## Runtime-to-source byte correlation

The original retained r20 trace used for this report has SHA-256
`3f61a17c9a3fa899c05bb4a7fdb95dfae60f980be995d7ef6a8b408da9f84310`. A
separate r20 trace package captured for the stack-candidate investigation has
SHA-256
`60dc167808e033ee92b5ea7240a9342563fbce5b0743e50b1262cf40dc69af5b`. The
source-join analyzer initially failed on the latter because its runtime-prefix
check expected the obsolete `code_window_peek` field; v4 traces emit
`code_window`. After correcting the field check, three invocations against the
authenticated JP Rev. 1 BIN and this second trace each matched all 99 `$AE66`
contexts and 297 table writes (99 at each table). The first trace’s 30-row
results below remain a separate capture. These joins verify matching bytes only.

In the original trace, all 30 contexts report A=`$1E`, X=`$07` or `$09`, and
carry clear (`p_raw` `$10` or `$50`). The subsequent reads are `$6DFD` or `$6DFF`; both
addresses fall inside the source-derived Map 3 span and each source byte is
`$01`. Thus the observed addition yields `$1F`, which becomes the table index
in X.

For index `$1F`, the authentic Track 02 projection contains:

| Table base | Indexed address | Source projection offset | Source byte | Matching runtime output |
| --- | --- | ---: | ---: | ---: |
| `$6E1D` | `$6E3C` | `0x9a63c` | `$3C` | `$AEC0 = $3C` |
| `$6E4F` | `$6E6E` | `0x9a66e` | `$63` | `$AEC1 = $63` |
| `$6E81` | `$6EA0` | `0x9a6a0` | `$18` | `$AEC2 = $18` |

The new analyzer joins all 30 `$AE66` contexts, following Map 3 reads, and
three subsequent scratch writes per context against authenticated Track 02.
Three independent invocations returned the same result: 30 rows matched for
each table. The existing scratch-flow verifier also passed three invocations
on this trace: all 90 writes and 90 later reads matched the latest write to
the same byte. With the corrected decimal parsing of the instrumenter's `%u`
event sequence, the write-to-read distance is 3–5 events; two retained rows
intervene in every pair.

## Native source decoder

`theron_v1_track02_jp_map3_lookup_raw` now exposes this bounded byte flow from
the complete 2048-byte-per-sector Track 02 user-data projection. It performs
the observed binary-mode addition from the `$6DF6,X` byte and returns the
three raw bytes read at `$6E1D/$6E4F/$6E81`. It rejects non-JP variants,
decimal-mode calls, X indexes outside the 39-byte preceding lookup window,
computed indexes outside the first 50 output bytes, and truncated projections.
The 50-byte range is the API's verified prefix; it does not claim full table
length. An authentic-media regression on JP Rev. 1 BIN verifies both observed
X values `$07/$09` produce lookup index `$1F` and raw outputs `$3C/$63/$18`,
and checks the failure boundaries. The decoder does not feed map selection,
movement, collision, or rendering. It does not resolve source-load ownership,
active-map/pose binding, or the meaning of the bytes.

Reproduce the scoped joins with:

```sh
python3 scripts/analyze_theron_jp_ae66_map3_lookup.py TQJP02.bin "$R20_CONTEXT_TRACE"
python3 scripts/analyze_theron_jp_map_reader_scratch.py "$R20_CONTEXT_TRACE"
```

## Evidence boundary

This is a state-only emulator trace, not a cold loader capture or accepted
Firestaff save. The wrapper rejected the full r20 package because indexed
`$40E1` dispatch evidence was absent. The byte correlation does not prove that
the candidate table occurrence was loaded from this source location, which
map is active, whether the indexed Map 3 reads are tied to the party pose, what
the three scratch outputs mean, or whether any output selects a tile. It does
not establish movement, rendering, or native parity. Keep the viewport
fail-closed until active-map and pose-bound consumers are joined to an atomic
VDC/VCE/VRAM frame. See the [r20 caller/scratch report](theron-jp-map-reader-caller-scratch-observer-20261202.md),
[capture readiness](../../theron/THERON_CAPTURE_READINESS.md), and
[Theron TODO](../../../TODO-theron.md).
