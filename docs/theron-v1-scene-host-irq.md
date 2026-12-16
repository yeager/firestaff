# Native scene VDC interrupt handoff

The game IRQ entry reads the VDC status at JP $42BF (US $42C2), tests
bit 2, and continues through the existing scene IRQ projection. The VDC
display clock owns its modeled VBlank and SAT status latches. The host
handoff connects these objects without acknowledging status when the CPU
has interrupts masked.

At an actual CPU interrupt sampling boundary call
`theron_v1_scene_host_irq_accept` with the live CPU interrupt enable
state. An accepted interrupt reserves the VDC clock but leaves its
status intact. At the source status-read instruction call
`theron_v1_scene_host_irq_read_dispatch`. This reads and acknowledges the
then-current status and invokes the existing live scene IRQ. Continue
that invocation through its pad and external-call boundaries. A failure
before the read leaves the reservation and source state unchanged.
An unsupported live display can have effects before returning its route.

The host still owns instruction scheduling, interrupt masking, other CPU
interrupt sources, and pad samples. This handoff covers only the modeled
VDC VBlank/SAT sources and requires that other VDC status sources are not
pending. It does not derive CPU timing from a host frame or automatically
run the main loop. Other interrupt sources require their own arbitration
and status handling. A status read between acceptance and dispatch is
observed at dispatch, including a zero status.

The focused test drives the existing scan clock through VBlank and SAT
completion, checks masking and delayed acknowledgment, and exercises
pad continuation, reset and invalid calls. The JP cold replay also
shows the source IRQ returning to the main wait while the timer advances.
Its observed status and vector provenance are recorded separately from
the modeled VDC test.
