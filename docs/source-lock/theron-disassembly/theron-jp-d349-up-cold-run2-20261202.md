# Theron JP D349 UP Cold Capture — Run 2 (2026-12-02)

## Capture identity

Run 2 used authenticated JP Rev. 1 Track 02 and the canonical JP System Card
in Mednafen PCE Fast on TRV2. The launch was cold; the receipt records
`autoload_state_md5=none`. It replayed the same startup and 20 Button I
events as run 1, followed by `up@3660:120`.

| Input | Receipt identity |
|---|---|
| JP Rev. 1 raw Track 02 BIN | MD5 `b7afb338ad31be1025b53f9aff12d73a` |
| Verified MODE1/2048 projection | MD5 `62a39bbf43415c9739c41c2481080a49`; raw/ISO binding passed |
| Canonical JP System Card image | raw MD5 `ff1a674273fe3540ccef576376407d1d`; runtime body MD5 `38179df8f4ac870017db21ebcbf53114` |
| Instrumented Mednafen binary | MD5 `f4214c713d8303a47cbcddbb25fc8de5`; SHA-256 `8a9654b3653a51688352a4fd82c34f64a1783e17ed96994aeaa1b3c00f011f99` |
| Capture ID | `e3a3aa2120034512934d35d6cb57624a` |

## Input and follow result

The scripted-input sidecar recorded all 24 events as applied and followed by
matching controller reads: 19 System Card polls and five non-System-Card
polls. The UP event was scheduled at frame 3660. This verifies input polling
in this cold reference run; the full wrapper did not accept a game handoff or
transition.

The D349 hook triggered once at logical PC `$D349`, physical PC `$0D7349`,
with A=`$10` and MPR6=`$6B`. It emitted all 2,048 configured instruction
rows, with sequential row numbers, strictly increasing shared event sequence,
and valid logical-to-physical mapping. A source comparison against the
authentic raw BIN matched every row's eight code bytes at each of seven
previously identified byte-identical copies, starting at raw offsets
`0x9cf89`, `0xe6789`, `0x12ff89`, `0x179789`, `0x1c2f89`, `0x20c789`, and
`0x255f89`. Three repeat verifier invocations produced the same result. The
sidecar SHA-256 is
`6d93b28a43e50e19ed5dd871d445135eb52351b2dba917c7cb1faab9a66ee3fc`.
The seven candidate origins are detailed in the earlier [JP runtime input-poll
source-lock report](theron-jp-runtime-input-poll-bank-alias-20261009.md).

The D349 start record has shared event sequence `3122171`; the preceding
controller-read witness is at frame 3695, sequence `3122166`, while the
scheduled UP hold spans frames 3660–3779. Re-analysis of the same-session
main-RAM consumer sidecar finds a `$D334` read of `$2912=$00` at event
`3122170`, before the `$D349` row, then twelve later `$D334` reads of
`$2912=$10`; the first later read is event `3124240`, eight sequence numbers
after the follow window ends. The exact `$D334` bytes match the seven
corresponding authentic JP source candidates. See the [consumer-read
correlation](theron-jp-d349-input-consumer-read-20261202.md) for hashes and
limits. The matched [neutral control](theron-jp-d349-neutral-cold-run1-20261202.md)
reached frame 4240 with 23/23 startup and Button I events consumed but no
D349 trigger. Together, these captures show that the observed trigger falls
inside the UP replay interval and was absent from the matched neutral run.
They do not assign an effect to the input or state field.

This establishes an authentic-byte match for the executing instruction
window and subsequent `$D334` reads, but the seven candidates remain
indistinguishable and the trace does not identify which occurrence was
loaded. The later read does not prove a comparison branch outcome, a causal
input effect, or a gameplay state change.

## Rejection and limits

The capture wrapper exited at its 300-second timeout. The BIOS-to-`$4000`
`$E11D` carry branch and a completed transition receipt were absent; the
wrapper reported missing dynamic receipts (`irq=0`, `authenticated_cd_ram=256`).
The observed CD/RAM records were not joined to one of the seven D349 source
occurrences. Thus the package remains rejected even though its scoped input
and instruction-byte checks pass.

This report does not assign `$2912` or any other RAM field semantics and
does not prove movement, coordinates, a rendered response, a game handoff, or
native Firestaff parity. Raw capture files are retained outside Git under
`/home/trv2/.cache/firestaff-theron-d349-hook-20261202/captures/d349-up-02/`.
See the [trace-tool contract](theron-jp-d349-follow-trace-tool-20261202.md),
[run 1 short-capture rejection](theron-jp-d349-up-cold-run1-rejected-20261202.md),
and [current Theron TODO](../../../TODO-theron.md#2026-12-03--continue-from-d534-and-the-classifier-return).
