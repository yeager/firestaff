# Theron JP D349 Neutral Cold Capture — Run 1 (2026-12-02)

## Capture identity

This matched neutral-control run used the same cold Mednafen PCE Fast route,
authentic JP Rev. 1 Track 02, canonical JP System Card, 300-second limit, and
startup/20-event Button I schedule as the UP run. It omitted only the final
`up@3660:120` event. No save state was loaded.

| Input | Receipt identity |
|---|---|
| JP Rev. 1 raw Track 02 BIN | MD5 `b7afb338ad31be1025b53f9aff12d73a` |
| Verified MODE1/2048 projection | MD5 `62a39bbf43415c9739c41c2481080a49`; raw/ISO binding passed |
| Canonical JP System Card image | raw MD5 `ff1a674273fe3540ccef576376407d1d`; runtime body MD5 `38179df8f4ac870017db21ebcbf53114` |
| Instrumented Mednafen binary | MD5 `f4214c713d8303a47cbcddbb25fc8de5`; SHA-256 `8a9654b3653a51688352a4fd82c34f64a1783e17ed96994aeaa1b3c00f011f99` |
| Capture ID | `4fdc662f4b14451fbfc53bcb7247d7f9` |

## Control result

Three verifier loops confirmed that all 23 scheduled RUN/Button I events were
applied and followed by matching controller reads: 19 System Card polls and
four non-System-Card polls in each loop. The cold run reached frame 4240. Its
D349 sidecar contains only the two trace
provenance header lines, and the receipt reports `d349_follow_status=not_observed`.
The sidecar SHA-256 is
`2426ee51c76f1a6f968a221ec925c6cdb753741c749340e9204778949e6314c3`.

Compared with the matched [UP run](theron-jp-d349-up-cold-run2-20261202.md),
the D349 trigger and 2,048-row follow were
observed only in the capture that included UP. This supports an input-conditioned
execution difference within the scripted cold replay. It does not establish a
movement result, explain what A=`$10` means, or bind the executing code to one
of its seven byte-identical loaded-source candidates.

## Rejection and limits

The capture wrapper reached its 300-second limit with
`transition=missing`; the BIOS `$E11D` handoff and completed dynamic receipts
remain absent. Both captures are therefore reference traces with rejected
full-route packages. The matched result does not prove a game handoff,
coordinates, rendered response, or native Firestaff parity.

Raw files are retained outside Git under
`/home/trv2/.cache/firestaff-theron-d349-hook-20261202/captures/d349-neutral-01/`.
See the [UP run 2 report](theron-jp-d349-up-cold-run2-20261202.md),
[trace-tool contract](theron-jp-d349-follow-trace-tool-20261202.md), and
[current Theron TODO](../../../TODO-theron.md#2026-12-03--continue-from-d534-and-the-classifier-return).
