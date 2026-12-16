# Theron ground plain cold trace comparison

The optional verifier checks a private JP Track 02 cold-start instruction trace
with SHA-256
`2680998e66c0ecc8fd19da5761da2ed38d548105765bc1857614663bce0e726b`.
The trace and game media are not distributed. Set
`FIRESTAFF_THERON_TRACK02_JP_RAW` to the authenticated JP BIN and compile
`tests/test_theron_v1_scene_ground_plain_trace.c` with the native Theron
library and the ground plain source. Run the wrapper with `--trace` pointing
to the capture and `--test` pointing to the compiled test.

The capture used Mednafen 1.32.1 PCE Fast with private, opt-in instruction
instrumentation. The hook sampled the live CPU registers, zero page, MPR5
and the first 256 bytes of its mapped window before instructions at
$C6EC, $C956, $C95C, $C964, $C972, $C97A and $C71A in bank $69.
It retained the active $C6EC interval when $9B bit 0 was clear and stopped
at $C71A. The 8192 rows include two leading rows that do not establish an
unmasked transaction. The remaining 8190 rows contain 234 complete
transactions, each with 32 observed port-store instructions. The capture
was made with a cold JP CUE, system card 3, and a scripted menu-start input
sequence. The complete transactions occur at frames 4236–4241.

The native comparison authenticates the JP BIN, checks each sampled mapped
window against the corresponding source bank, checks the ordered source store
bytes against native VWR commits, and compares the $C71A return registers
and $99/$9A. It uses a cleared native VDC with increment one. The native
addresses are checked against the source address calculation, and the trace
does not independently record hardware VDC addresses or control-register
increments. The test does not establish a connection to the current native
ground dispatcher or execute the masked branch, IRQs, or $C71A continuation.
