# Theron source timer wait

JP $68:4526 / US $68:452C saves P, enables IRQs, reads
$28B7 and loops while the byte equals the first read. PLP restores
the saved status before returning. The accepted IRQ increments
$28B7 at JP $68:4349 / US $68:434C. A skipped IRQ does not tick.

The split-phase adapter exposes the interval between CLI and
the first read, as well as the polling interval. The caller
delivers IRQs through the existing scene clock and completes
their other source work. Poll between completed IRQs. The
adapter restores the caller's prior IRQ-enable state when the
timer differs. Other P flags remain caller-owned. A complete
256-tick wrap between polls is indistinguishable from no change.

The completed first/last samples can drive the existing startup
BAT wait. Re-enter for the next source wait. Host pacing, VDC
status, actual IRQ delivery and display work remain caller-owned.
The helper supplies no wall-clock frequency or IRQ schedule.

Tests authenticate regional BIN/ISO source windows and exercise
all timer values, wrap, skipped IRQ, active IRQ, initial IRQ
enable state and an IRQ between CLI and the initial timer read.
The test uses the clock's busy route to isolate timer behavior.
