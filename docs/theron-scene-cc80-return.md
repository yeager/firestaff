# Theron empty input queue return

At $CC80, JP and US execute LDX $2909, CPX $2908 and BEQ $CCEE.
The branch target contains RTS. The zero-pending $CC4D path supplies
A=0. The comparison sets C and Z and clears N on the equal path.
The IRQ caller then samples $28B8 and writes $291D.

The adapter requires the same live IRQ and pending shadows as the
$CC4D adapter, with pending zero. The caller supplies the current
queue indices. Equal indices complete the IRQ return. Unequal indices
leave the invocation active at $CC88, with A=0 and X equal to $2909.
The caller owns that continuation and the live queue state.

The media-gated test checks all index pairs against the authenticated
entry and return instructions on JP and US BIN and ISO. It does not
establish which queue values occur during live gameplay.
