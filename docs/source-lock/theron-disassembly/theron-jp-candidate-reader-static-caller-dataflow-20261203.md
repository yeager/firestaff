# JP candidate reader static caller dataflow (2026-12-03)

## Input and method

This note records static instruction/dataflow observations from authentic
Japanese Rev. 1 Track 02. The raw BIN is 8,102,640 bytes, MD5
`b7afb338ad31be1025b53f9aff12d73a`, SHA-256
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`.
The MODE1/2048 projection is 6,596,608 bytes with MD5
`62a39bbf43415c9739c41c2481080a49`. The code windows below were independently
searched in that projection and checked with HuC6280 disassembly. Their
recurrence means an offset is a static candidate occurrence, not proof of the
loaded/runtime copy.

| Logical window | Projection matches | Observed caller-level dataflow |
|---|---:|---|
| `$C5AE` | 6 (`0x1DDAE`, then 64 KiB-spaced copies) | Loads `$40` into X and `$41` into Y, calls `$5D5C`, then branches on Z to `$C5CB`. |
| `$C5DC` | 7 (`0x1DDDC`, then recurring copies) | Loads `$40/$41` into X/Y, calls `$C160`, then unconditionally branches to `$C5EC`. |
| `$A007` | 6 (`0x21807`, then 64 KiB-spaced copies) | Passes `$40/$41` in X/Y and `$3F` in A to `$506A`; calls `$50F1`; masks A by `$E0`, transfers it to X, sets A to 3, and jumps to `$59A3`. |
| `$A097` | 7 (`0x21897`, then recurring copies) | Computes `($40 + $41 + $3F) & 1` and stores the result at `$28`. |

These are instruction and register-flow facts only. They do not identify the
meaning of `$40`, `$41`, `$3F`, `$28`, or helper results, and do not prove a
party pose, map selection, tile lookup, or gameplay role. In particular, the
existing `$2040/$2041` read traces do not choose which repeated code copy is
loaded.

## Mapping boundary

`$C5AE` and `$C160` are in the same logical `$C000-$DFFF` CPU window, so the
projection candidate for `$C160` at `0x1D960` produces a coherent adjacent
static routine. However, the runtime MPR/page and unique source occurrence
have not been joined to either call. The other targets (`$5D5C`, `$506A`, and
`$50F1`) occupy different logical 8 KiB windows. Applying the `$C000` linear
projection offset to those addresses yields no reliable callee mapping; MPR
state and a runtime fetch/source join are required. US listings at those
logical addresses cannot substitute for that missing JP runtime mapping.

The two cold consumer traces in the [candidate-reader report](theron-jp-candidate-2040-2041-readers-run18-20261203.md)
also contain an unresolved global `$0241` truncation marker. Their repeated
reader-context matches remain source correlations, not a complete movement
or gameplay trace. The native start-pose fallback therefore remains
unchanged and gated as described by the [start-pose audit](theron-runtime-start-pose-source-audit-20261203.md).

## Next evidence

A useful capture must join each candidate reader event to MPRs and bounded
instruction fetch windows at its helper target, and identify the loaded
Track 02 source occurrence. Pose semantics still require a same-route join of
active map, party coordinates and heading, and the tile consumer. No runtime
code changed in this analysis.
