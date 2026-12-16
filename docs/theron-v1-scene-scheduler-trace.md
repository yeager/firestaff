# Cold scene scheduler trace

The private JP cold replay uses Track 02 MD5
`b7afb338ad31be1025b53f9aff12d73a` and System Card SHA-256
`df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1`.
The instrumented Mednafen pce_fast CPU records interrupt vector selection
before interrupt entry. Frames 4230–4242 each record vector $FFF8,
IRQ bits $0002 and MPR2=$68. This establishes IRQ1 acceptance for this
replay, with no claim about other sessions or interrupt sources.

The origin capture is pinned to SHA-256
`e481c567f9432f44eb2f69c85af590f98ea543e89b8a4706a07bb5b8bc17ac28`.
Set `THERON_SCHEDULER_ORIGIN_TRACE` to the private capture and run
`python3 tests/test_theron_v1_scene_scheduler_trace.py`.
Absent captures return 77. A supplied capture with a different digest
fails. The capture is intentionally excluded from the repository.

The companion instruction trace records the JP source handler at $42BF
(status read), $42C4 (after AND #$04), $42E0 (busy test), $4349
(timer increment), and the main wait and clear boundaries. The status
at $42C4 is already masked. CPU sampling, source execution and status
acknowledgment occur at separate boundaries. The native host handoff
covers modeled VDC status only and leaves other interrupt sources and CPU
timing to its caller.

The separate raw-status capture is pinned to SHA-256
`44c313ea899ac2422529e2e841b3d4a8ff4fde0422a0ff91d73fe688adcf2078`.
Set `THERON_SCHEDULER_RAW_STATUS_TRACE` to verify it. At $42C2,
after the VDC read and before the AND, A=$20 in all 13 sampled IRQs.
At $42C4, A=$00 after the mask. The timer is unchanged through $4349
and advances on return. Frame 4239 reaches $4053 with timer $0E and
$4222 with timer $00. The trace's `busy` column is the raw $20A0 byte
from the probe and is unused by this verifier.

The probes sample the instruction boundary before execution and record
the CPU interrupt vector at acceptance. The replay uses the Run button
for frames 120–359, the I button for frames 600–839 and 960–1199,
then 60-frame I presses starting at 1320, 1440, 1560, 1680, 1800,
1920, 2040, 2160, 2280, 2400, 2520 and 2640. The private instrumented
Mednafen build and traces are not distributed. The pinned digests identify
these captures, and a fresh run may differ in its capture boundary.
