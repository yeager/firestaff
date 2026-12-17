# Host pad handoff to the scene IRQ

When the scene IRQ is waiting at PAD and the CPU has entered the
authenticated pad subroutine, use `theron_v1_scene_live_irq_host_pad`
with the live CPU and bus. Bind the bus through the host pad port to
supply the held input. The source adapters must identify the same region.
The caller owns the preceding JSR and its stack frame.

The bridge runs the physical pad routine once, copies its latch into the
scene shadow, and executes the timer/JSR/first gate tail once. A reset
leaves the IRQ abandoned with the timer unchanged. A gate return completes
the logical gameplay continuation. Other routes use the existing logical
joypad continuation, with the CPU stopped at the next source boundary.
The caller owns remaining source execution, stack and IRQ restoration.
Logical joypad projections require the caller to keep live RAM and shadows
coherent before resuming CPU execution.

Do not also call the sample-only scene pad continuation for this IRQ.
A failure after physical pad execution blocks the invocation to prevent
replaying the port operations. A preflight failure has no bus effects.

Tests use authenticated JP/US BIN/ISO and explicit synthetic live state,
with the host pad port bound. They cover gate return, joypad continuation,
reset, rejection after a bad tail, region mismatch and repeated calls.
