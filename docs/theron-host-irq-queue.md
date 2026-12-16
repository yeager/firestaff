# Theron host input at the IRQ pad boundary

The host adapter accepts a held-control snapshot only at the live IRQ's
POLL_PAD continuation. It projects the source pad reads and joypad
post-processing, then dispatches the pending queue if the IRQ calls
$CC4D. A $D26B call, reset, or $CCBE handoff remains explicit.
Queue shadows and $2911 are supplied by the caller.

The adapter authenticates the regional pad-read and IRQ joypad entry
instructions alongside the queue source. Invalid input leaves the
provided state unchanged. A successful reset result retains the
source's reset continuation for the caller.

Host timing remains caller-owned. This adapter does not infer a CPU
interrupt boundary from SDL polling, a compatibility world tick or
a display frame. The caller must arrange VDC status acknowledgement,
interrupt arbitration and the source's pad-read timing. Direction
processing and reset execution remain caller-owned at their handoffs.
Divide scratch and CPU registers remain outside the queue projection.

The media-gated test compares the composed path with the underlying
pad and queue projections for all held bytes, pending states, queue
equality, mode and arithmetic choices on JP and US BIN and ISO.
