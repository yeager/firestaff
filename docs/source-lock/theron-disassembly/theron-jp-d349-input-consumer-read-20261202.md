# Theron JP D349 to D334 RAM-Read Correlation — 2026-12-02

## Source and capture identity

The analysis re-read the retained cold UP and matched neutral TRV2 sidecars
against the local authentic JP Rev. 1 raw Track 02 image, MD5
`b7afb338ad31be1025b53f9aff12d73a`. The existing capture reports bind the UP
route to capture ID `e3a3aa2120034512934d35d6cb57624a`; no save state was
autoloaded. The raw traces remain on TRV2 under
`/home/trv2/.cache/firestaff-theron-d349-hook-20261202/captures/`.

The eight-byte `$D349` row `8d 12 29 73 0d 29 0f 29` matches the seven known
JP Track 02 candidates at `0x9cf89`, `0xe6789`, `0x12ff89`, `0x179789`,
`0x1c2f89`, `0x20c789`, and `0x255f89`. The eight-byte `$D334` reader window
`cd 12 29 d0 0d ee 20 29` matches the corresponding seven source offsets
`0x9cf74`, `0xe6774`, `0x12ff74`, `0x179774`, `0x1c2f74`, `0x20c774`, and
`0x255f74`. Three verification loops checked these bytes against the
hash-verified raw BIN and parsed the four retained UP/neutral sidecars.

## Ordered runtime observations

In the cold UP capture, the main-RAM consumer sidecar records a read of logical
`$2912`, physical `$1f0912`, by logical PC `$D334`, physical PC `$0d7334`, at
event sequence `3122170`; the observed value is `$00`. The next shared-sequence
records are the `$D349` follow trigger at `3122171` and its first instruction
row at `3122172`. That row has A=`$10` and begins with `STA $2912`. The bounded
follow ends complete after 2,048 rows at event `3124232`.

The first later `$D334` read of the same RAM address is at event `3124240`,
eight sequence numbers after the follow window ends. It records value `$10`
and the same physical PC and reader bytes. Eleven more `$D334` reads in the
sidecar also record `$10`, through event `3124326`. This directly observes
the source-matched reader accessing `$2912` after the `$D349` instruction
window; it does not include the later instruction successor needed to verify
the comparison's branch outcome.

The matched neutral capture's D349 sidecar has no trigger or rows, and its
main-RAM consumer sidecar records no `$D334` read of `$2912`. The UP and
neutral sidecar hashes are:

| Sidecar | SHA-256 |
|---|---|
| UP `$D349` follow | `6d93b28a43e50e19ed5dd871d445135eb52351b2dba917c7cb1faab9a66ee3fc` |
| UP main-RAM consumer reads | `78ebcf75958249d4453852febf72276b803b81208240ef4e730bc15e0551eb72` |
| Neutral `$D349` follow | `2426ee51c76f1a6f968a221ec925c6cdb753741c749340e9204778949e6314c3` |
| Neutral main-RAM consumer reads | `0d0af4571c241076fde3469727a9f6578c6576b211ff99e766001ac7876a8f8f` |

## Limits

The seven copies are byte-identical candidates; the observations do not
identify which source occurrence populated the executing RAM. The capture
wrappers still report no `$E11D` handoff, no completed transition, zero CD IRQ
callbacks, and `transition=missing`. `$2912` remains an opaque field. This
correlation proves neither a causal input effect, movement, coordinates,
rendering, gameplay parity, nor native Firestaff parity. Continue by binding
the executed bytes to a unique cold CD-to-RAM load and capturing the
instruction successor after the later `$D334` read. The separate
[D334-follow observer](theron-jp-d334-follow-trace-tool-20261203.md) now
records the candidate byte window, the pre-execution branch fetch, and its
immediate successor under an independent bounded instruction budget; a
matched cold capture and exact RAM-read join remain outstanding. See the [UP run 2
report](theron-jp-d349-up-cold-run2-20261202.md), [matched neutral
control](theron-jp-d349-neutral-cold-run1-20261202.md), [trace-tool
contract](theron-jp-d349-follow-trace-tool-20261202.md), and [current Theron
TODO](../../../TODO-theron.md#2026-12-02--join-the-d349-writer-to-d334-reads).
