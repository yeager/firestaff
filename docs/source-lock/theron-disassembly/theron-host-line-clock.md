# Host line clock

The host line clock composes the master scan accumulator with
`theron_v1_host_scan_line`. At each horizontal boundary it executes one
complete existing host scan-line batch, forwarding its events. The
line batch is a scheduling approximation. Its events are not placed
at their physical subline master ticks. CPU work, DMA, interrupt
acceptance and device changes remain caller owned.

An advance stops at a frame wrap and reports consumed master ticks.
Call `theron_v1_host_line_clock_next_frame` before advancing the
remainder. The remainder can be a fraction of a CPU cycle, so retain it
in master ticks. Budget and overflow checks occur before progress.
A failed callback can leave the display partially advanced. The owner
latches the fault and cannot be advanced again. Discard or reconstruct
the owner and display from a known state.

Callbacks may change device state through normal device operations.
They must not advance or rebind the clock or its display. Reentrant
advance through the owner is rejected. This interface cannot schedule
subline IRQs or model CPU bus stalls.
