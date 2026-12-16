# Theron pending input queue dispatch

The dispatcher composes the authenticated $CC4D, $CC80, $CC88, $CC9E
and in-range $CCBE projections at the IRQ's pending-input call.
Nonzero pending returns through $CC4D. Zero pending compares the queue
indices at $CC80. Unequal indices select the $CD table path when $CD
is nonzero, or the $CB selector path when $CD is zero.

The caller supplies live pending, IRQ and queue shadows, including
$2911. Binary mode is required for the bank mapper and divide path.
An in-range $CCBE path with binary mode unavailable yields the
register and saved-stack description for caller continuation. A
nonzero-$CD mapper path without binary mode is rejected.

The projections cover queue and IRQ state. Divide scratch and CPU
registers remain caller-owned. No live queue producer, host input
sampling or scene scheduling is implied.

The media-gated test exercises pending, equal and unequal indices,
$CD, selector, bounds, write slot and arithmetic-mode branches on
JP and US BIN and ISO.
