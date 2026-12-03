# Theron JP D349 UP Cold Capture — Run 3 (2026-12-02)

## Capture identity

This was a cold Mednafen PCE Fast replay on authentic JP Rev. 1 Track 02 and
the canonical JP System Card, with no save state. It used the same scheduled
input route as the earlier UP capture and configured a 4,096-row D349 follow.
The run used the `run-path` System Card I/O/RAM filter and a 2 GiB output
budget. No raw game media or firmware is included in this repository.

| Input | Identity |
|---|---|
| Raw JP Track 02 BIN | MD5 `b7afb338ad31be1025b53f9aff12d73a`; SHA-256 `d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb` |
| MODE1/2048 projection | MD5 `62a39bbf43415c9739c41c2481080a49` |
| Canonical JP System Card | MD5 `ff1a674273fe3540ccef576376407d1d` |
| Capture ID | `b97a473e7d5346f19b1ec0fcb7c24c53` |
| Instrumented Mednafen SHA-256 | `c559d862681fb069ad1bb3a8f3f67db61115ceaf054ae9c8b85d69e39d351e4e` |
| D349 follow SHA-256 | `0b33a0bba1e2dc797119fd0bd75f055ba26b1471d09af695d2bbc46d8cf3852a` |

## Observed trace

The scripted-input verifier accepted all 24 scheduled events, including the
UP hold at frame 3660, with each event followed by matching controller reads.
The D349 hook triggered at logical PC `$D349`, physical PC `$0D7349`, with
A=`$10`; MPR6 was `$6B`. It emitted all 4,096 configured rows through row
4095, ending at logical PC `$C957` and physical PC `$0D2957`. The sidecar was
structurally complete under the older cap-based contract.

The D349 row's eight code bytes were `8d1229730d290f29`. Thirty-six of the
4,096 captured eight-byte code windows did not occur in the raw BIN, including
runtime-bank windows near `$C6xx`; source-byte presence therefore does not
establish provenance for every executed row. Repeated raw-BIN matches also do
not identify which identical source copy was loaded.

The main-RAM consumer trace records `$D334` reading `$2912=$00` immediately
before the D349 trigger. Its first later `$D334` read observes `$10` at shared
event sequence 1428761, eight sequence increments after the D349 window's
last recorded event 1428753. This sequence gap does not bound the missing
instruction count: after the row cap, the observer no longer increments the
shared sequence for instruction fetches. The `$D334` read, `$D337` branch,
and branch successor are not present in the 4,096-row window.

## Rejection and limits

The complete wrapper rejected the package after its 420-second timeout. Its
BIOS `$E11D` launch handoff and completed transition receipts were absent;
the input sidecar passing does not change that result. The filtered System
Card trace and input receipt passed their scoped verifiers, but the capture is
not accepted as a game handoff or gameplay result. The full consumer trace was
truncated, and the 256 authenticated CD/RAM receipts do not bind the executing
window to a unique loaded source occurrence.

Capture artifacts are retained outside Git under
`/home/trv2/.cache/firestaff-theron-d349-follow-4096-20261202/captures/up-4096-run3/`.
The status-aware 8,192-row follow-up is documented in the [run 4 report](theron-jp-d349-up-cold-run4-20261202.md);
its row ceiling was reached without the consumer branch. Neither capture is a
verified parity result. See the [tool contract](theron-jp-d349-follow-trace-tool-20261202.md),
[consumer correlation](theron-jp-d349-input-consumer-read-20261202.md), and
[current Theron TODO](../../../TODO-theron.md#2026-12-03--continue-from-d534-and-the-classifier-return).
