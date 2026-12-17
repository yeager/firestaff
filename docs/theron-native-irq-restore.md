# Native normal IRQ restoration

The authenticated JP $434F / US $4352 source sequence is
`PLA; TAM #$40; PLA; TAM #$08; PLX; PLY; PLA; RTI`. It restores
MPR6 and MPR3 from the live stack, followed by X, Y, A, P and PC.
The native fragment uses the existing live mapped bus and advances audio and
line clocks by the source instruction cycles. It returns the final RTI
interrupt sample to the caller. It does not decide whether to enter an IRQ.

The source reader authenticates the complete supported BIN or ISO before
checking the nine instruction bytes. The runtime checks the mapped code before
execution. Call only when the normal IRQ epilogue is actually reached, with
the interrupt frame and saved MPRs already on the stack. The joypad continuation
and any alternative IRQ paths remain caller-owned. No instruction execution or
clock advance occurs on preflight rejection or backpressure. A callback failure
can leave device or mapping effects and faults the clock owners.
