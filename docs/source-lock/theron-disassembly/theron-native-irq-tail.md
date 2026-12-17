# Native IRQ tail

After the physical pad RTS, the live CPU is at JP $4349 or US $434C.
The native tail executes the existing authenticated INC $28B7, JSR and
$4701/$4707 gate against the same runtime bus, line and audio clocks. The
caller supplies the real final-cycle sample and live timer and sprite shadows.
The gate can return to the IRQ or leave the CPU at the next joypad consumer.
The source's longer branch takes 35 cycles; the other takes 23.

The bridge preflights the longer path for clock budget, audio capacity and
frame crossing. A blocked or backpressured call has no effects. A callback
failure faults the shared clocks and requires reconstruction. Shadows commit
only after a successful fragment. The caller owns subsequent consumer work,
IRQ restoration and any future interrupt acceptance. Do not also invoke the
older scene IRQ pad continuation for this invocation.

The media-gated test uses authentic JP/US BIN/ISO source bytes and controlled
CPU/stack/clock states. It checks both gate outcomes, timer wrap, exact cycle
counts and preflight. It returns 77 when no media paths are supplied.
