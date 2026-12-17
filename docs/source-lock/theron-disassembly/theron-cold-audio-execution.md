# Cold audio execution

The composite previews the next bounded cold CPU instruction and checks
both line-clock budget and ADPCM schedule capacity before execution.
The cold bridge's pending master ticks and last CPU result survive frame
wraps. The host audio clock bridge advances the line clock exactly once
and schedules audio for the master ticks actually consumed, including
partial progress on failure. Call next_frame and drain before executing
another instruction. Backpressure before execution leaves the CPU and
both clocks unchanged.

The caller owns audio mixing, BIOS service execution, IRQ arbitration and
subline scheduling. Callbacks must not mutate or advance the borrowed
owners. The composite must exclusively own stepping and draining while
bound. A failure after CPU commit latches the composite and cold owner;
reconstruct from a known state.
