# Theron direct display dispatch

The $C188 display path reaches $C19C after clipping accepts. The direct
renderer first maps the live $C1 bank and its successor, reads the descriptor
at ($BE),5 and derives $C3 from its low five bits. $CB5A copies the
three-byte descriptor frame, maps $9F and its successor, and runs the
existing $C4AB preparation. Its live $27A2 selects the count from $CB56.
The adapter yields each $CBF9 plane call, then $CC9B for the row phase.

Execute the yielded source routines on the live bus. After each $CBF9
returns to $CB81, call plane_return. The ROWS result requires execution
of $CC9B and the rest of $CB5A through its return to $C1D3. Call finish
then to restore MPR5, execute the $C1D6 cleanup and resolve $59A3 using the
saved pointer from display_begin. Stack frames, flags, interrupts and
timing remain caller-owned. The first PLANE result reports X from the
table lookup. Subsequent PLANE calls leave X unspecified because $CBF9
immediately replaces it with A.

The existing $C515 tile renderer has a different calling convention.
This adapter does not implement $CBF9/$CC9B VDC writes. Tests authenticate
JP/US source instructions and check the composed clip, dispatch count,
mapping, and return effects with caller-owned plane and row execution.

The direct plane runner composes the entry and $CBF9 execution on one
live bus and yields the $CC9B row call. Both source receipts must match
the region. A failure during execution can leave source state advanced.
