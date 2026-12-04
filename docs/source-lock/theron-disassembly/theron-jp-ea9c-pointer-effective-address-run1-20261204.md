# Theron JP `$EA9C` pointer and effective-address capture — run 1 — 2026-12-04

## Scope

This focused 120-second authentic JP Rev. 1 reference-emulator capture checks
the System Card instruction at `$EA9C` against its data-port read, direct-page
pointer reads, actual CPU logical write address, MPR mapping, and CD-RAM write
callback. It corrects an apparent `Y` mismatch in the earlier observer: the
observer's `y` field is not the instruction-local `Y_local` consumed by
Mednafen's `GetIY` macro.

The capture used the authentic `TQJP02.bin` (MD5
`b7afb338ad31be1025b53f9aff12d73a`, SHA-256
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`),
MODE1/2048 projection (MD5 `62a39bbf43415c9739c41c2481080a49`), and System
Card runtime (MD5 `38179df8f4ac870017db21ebcbf53114`). The transition receipt
binds the source media with `track02_source_binding=passed`; its capture ID is
`8104ffc04b5041bf9a9a31b7d0513071`.

## Five-event joins

The instruction bytes recorded at the writer are `91faa5f8d002c6f9`, matching
`STA ($FA),Y` at `$EA9C`. For an accepted row with shared event sequence `e`,
the trace records:

1. At `e-3`, `$EA99` reads a byte from `$1808`, with the source LBA and user
   offset bound to the authentic Track 02 projection and raw BIN.
2. At `e-2` and `e-1`, the `$EA9C` direct-page observer records reads from
   `$20FA` and `$20FB`.
3. At `e`, the generic PCE Fast write observer records the actual logical and
   physical write addresses, value, instruction bytes, and all eight MPRs.
4. At `e+1`, the CD-RAM callback records the same physical address and value.

The callback hook runs inside `HuCRAMWrite` before `ROMSpace[A]=V`; it is a
write-dispatch witness, not a post-store readback. The verifier also requires
the receipt's writer-trace hash and row count to match, then checks every
available five-event chain against the raw media and MPR mapping.

Across the captured portions, 72 rows satisfy the complete chain and the
authentic raw-byte comparison. For each, the logical address minus the
little-endian pointer value, modulo 65536, is in the instruction's valid
0–255 Y-index range. The physical address also equals the logical address
mapped through the MPR slot selected by `logical_address >> 13`. This makes
the generic writer's logical address the strongest captured effective-address
evidence; `Y_local` itself is inferred from that address and pointer, not
directly recorded.

One example is event 167891: source read event 167888 returns `$64` from LBA
4669, user offset 0; pointer reads at 167889/167890 return `$00/$40`; the
generic writer reports logical `$4000`, physical `$100000`, value `$64`, and
MPR2 `$80`; the callback at 167892 reports the same physical byte and value.
The pointer yields `$4000`, so the captured effective address implies
`Y_local=0`. The callback-side register snapshot logs `Y=$01`, which is stale
for this calculation and must not be used to derive the store address.

The independent source verification used the authenticated raw image, whose
SHA-256 is listed above, and checked each matched LBA/user offset against the
MODE1/2048-to-raw-sector projection. This is a byte-level source-to-store
chain for the observed rows; it does not establish what the buffer contains
or identify a game-owned consumer.

## Capture limits and result

This is partial evidence. The source-read trace reached its 65,536-row cap,
the direct-page consumer trace reached its 65,536 target-range-row cap, the
generic target-write trace reached its 65,536-row cap, and the callback trace
contains only 654 rows. The 72 joins therefore do not describe all `$EA9C`
writes or all bytes in the selected RAM range. Trace sidecars also do not each
carry the capture ID in their headers; they were analyzed from the same
isolated capture directory and share the common event-sequence instrumentation.

The wrapper remained blocked: only 7 of 23 scripted actions were observed in
the 120-second run. There were no CD IRQ callbacks, non-System-Card PCE-CD
reads, game `$E009` dispatches, loader TII transfers, or accepted gameplay
handoff. No native parity claim follows from this firmware trace.

## Trace digests

| Trace | SHA-256 |
| --- | --- |
| CD data-port reads | `810e9b29f9aab8e627e29134a2f6ea4128935c82edbf14701f2dfabd701e6cf3` |
| Main-RAM direct-page consumer reads | `1e1dd0f7e475f7c3c6aafd0ecb205b730f572dcb8a4b17f8c6f1d6bf58887de6` |
| PCE Fast logical/physical target writes | `d1eac3256c4f07d77a83f66e588f92c6f5d3e909983c96aa8cad7ac028091c43` |
| CD-RAM target-write callbacks | `57a5bdcb41b154c83a33634462bac25de7d05b674aae37726b0a98c91ced5256` |
| Transition receipt | `f2d19e6ba81706cba4a94a26cc776a5038f680dae3d2d8f30c0043d206e541ae` |

The full archived run is retained on TRV2 at
`/home/trv2/.cache/firestaff-theron-capture-src-20261204/.codex-scratch/ea9c-address-run1`.
The reusable partial-chain verifier is
[`scripts/verify_theron_ea9c_pointer_source_join.py`](../../../scripts/verify_theron_ea9c_pointer_source_join.py).
