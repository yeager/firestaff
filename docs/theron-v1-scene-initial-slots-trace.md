# JP cold scene slot trace verification

The optional verifier correlates two private captures from the same
instrumented Mednafen pce_fast JP cold replay. The original Track 02
MD5 is `b7afb338ad31be1025b53f9aff12d73a` and the System Card SHA-256
is `df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1`.

Set both `THERON_COLD_WINDOW_TRACE` and
`THERON_COLD_SLOT_PRODUCER_TRACE` to their private files, then run
`python3 tests/test_theron_v1_scene_initial_slots_trace.py`.
With neither file specified the test returns 77. A partial input or
unexpected SHA-256 fails.

The window capture is pinned to
`671f716f5aef8ff60f966ea203123385c4d5f0cca5fb7bf1ad1ab845bcc7ab0d`.
It samples before $CD9A and before each $CDBD in frame 4233, recording
$2C0B–$2CFA and $2032, with the last observed CPU RAM writer. It
contains 180 bytes last written by a RAM-resident routine at $3810,
54 bytes cleared
by $D54D/$D552, and six handle bytes stored by $D811/$D816. The last
writer of $2032 is $50BA. The verifier checks each byte, address,
writer PC, physical PC and writer frame.

The producer capture is pinned to
`28f8d8f51526e5ce424c20e56f7a3d77112201657ba3e977d92e954988b0af86`.
It samples immediately before the $D811 store and records the last
writers of $36/$37. These are $518A/$518F in bank $68. The verifier
correlates the three source handles with the window's direction-zero
stages 5, 4 and 3. The native initial-slot test independently resolves
the same slots from authenticated media and the initial map chain.

The installer of the RAM-resident routine remains unverified. The
observations establish this cold replay only. They do not prove
that $32 or the window stays unchanged during arbitrary later handlers.
Other directions have different owners, and live list mutations require
their own state. The trace hashes identify the reviewed captures and
do not establish provenance for an arbitrary new recording. Neither
private capture is distributed.
