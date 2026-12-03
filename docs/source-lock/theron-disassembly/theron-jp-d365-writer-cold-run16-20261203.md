# Theron JP `$20C9` writer trace (cold run 16)

## Scope and capture boundary

This experimental cold replay used the authentic Japanese Rev. 1 Track 02
media and the same instrumented Mednafen binary as the preceding D365 work.
The Track 02 raw BIN MD5 was `b7afb338ad31be1025b53f9aff12d73a`; the
instrumented Mednafen binary SHA-256 was
`ee909b9c99ef2cc8187c88ac9d548442c4c1ab260324d65573e7b67c0d3ff2af`. Its
capture ID was `1f5a2f1c7a554227b8ee5989ec905826`. The configured capture
duration was 300 seconds. The wrapper stopped the
process group when aggregate capture output exceeded its 1 GiB limit:
`1,075,913,524` bytes were observed. The run did not complete and produced no
transition receipt. Treat every sidecar below as partial reference evidence.

The output-budget marker is stored in the retained external-disk scratch
bundle at
`.codex-scratch/theron-run16-c9-writer-20261203/theron.trace.output-budget-exceeded`.
The original temporary capture directory was
`/dev/shm/firestaff-theron-c9-writer-run16-20261203` on TRV2. Raw captures and
game media are excluded from Git.

## `$20C9` writer observations

The physical-address-filtered writer sidecar retained two writes to logical
`$20C9`, physical BaseRAM `$1F00C9`; both stored `$00`.

| Event | Writer PC / physical PC | Eight-byte runtime window | MPR context |
| --- | --- | --- | --- |
| `201` | `$CB11` / `$002B11` | `73 00 20 01 20 FF 00 9C` | MPR6=`$01` |
| `2635449` | `$3809` / `$1F1809` | `F3 85 39 00 20 DC 00 F3` | MPR1=`$F8` |

At `$3809`, the physical writer PC is inside BaseRAM. The authentic local JP
Track 02 BIN has one exact occurrence of the second eight-byte window at raw
offset `0x81C79`. This is a static candidate only: the trace does not show
that this BIN occurrence was copied to physical `$1F1809`, nor provide the
source LBA, copy range, or a code-loading receipt. The first writer window
was not found in the local authentic BIN. Neither writer is bound to the
executing `$D365` source copy or to gameplay semantics.

The `$D365` follow sidecar contains only its instrumentation header. The
filtered code-RAM writer sidecar also contains only its header. Thus run 16
does not repeat the run 14 `$20C9`/`$D365` comparison join and adds no source
identity, branch, handoff, or parity result.

Cold run 18 later source-bound this exact eight-byte window to the unique
authentic raw BIN occurrence at `0x81C79`, by joining LBA 3740 user offsets
9–16 to same-run BaseRAM writes at `$1F1809–$1F1810`. That later copy receipt
does not make run 16 complete and does not bind the separate `$D365` code
window. See the [run 18 source-window report](theron-jp-ram-code-source-window-run18-20261203.md).

## Trace identities

| Artifact | SHA-256 |
| --- | --- |
| Authentic JP Track 02 `TQJP02.bin` | `d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb` |
| Instrumented Mednafen binary | `ee909b9c99ef2cc8187c88ac9d548442c4c1ab260324d65573e7b67c0d3ff2af` |
| `$20C9` writer sidecar | `604d5be41048ee924f1bd2a6ba1a25373533f7a123285ee75d680b129b8e78d8` |
| `$D365` follow sidecar (header only) | `42c91fa11a070846e632215b22c745f919e63870145adf1f121cc4366dc83149` |
| Output-budget marker | `05b744ba41033d9fb69bae38861ecb947016608531dd0eeea615f377fb09602b` |

The durable raw sidecars remain in the ignored `.codex-scratch` directory
named above, outside the source repository. See the [completed run 14 D365
join](theron-jp-d365-follow-cold-run14-20261203.md), [D365 observer
contract](theron-jp-d365-follow-trace-tool-20261203.md), and [run 11 source
copy boundary](theron-jp-pce-fast-frame3800-consumer-run11-20261203.md).
