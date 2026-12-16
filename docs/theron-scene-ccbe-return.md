# Theron in-range queue projection

At $CCBE the source saves X, transfers A to X, clears Y, and calls
$5A74 (US $5A76) with divisor 9. On this path the dividend is
$C7 shifted right twice, from 0 through 35. The quotient low byte
is transferred to A and increased by 7. The caller restores X and
the previously saved Y, then branches to the common queue writes.
The resulting queue value is 7 through 10.

The adapter composes the prior selector continuation, projects the
queue value, coordinates and write index, and completes the IRQ.
It requires binary arithmetic and the in-range selector path.
The divide helper's zero-page scratch writes and CPU registers
remain outside this projection and must be owned by the caller.
It does not establish that the live game selects any particular
coordinate or queue slot.

The media-gated test authenticates the regional caller and divide
instructions and exercises every in-range coordinate pair for
selectors 4 and 8 using JP and US BIN and ISO. It checks queue
wraparound and rejection of nonbinary arithmetic.
