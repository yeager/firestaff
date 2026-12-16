# Theron input queue selector

At $CC9E, both regional sources distinguish $CB values 4 and 8.
They save $53 or $54 on the stack, then compare $C9 shifted right
three times with 4 and $C7 shifted right twice with $24. If either
comparison reaches its limit, $CCCE restores the saved value and the
source writes the queue value and coordinates before wrapping the
write index. The in-range path reaches $CCBE with the saved byte still
on the stack. The caller owns the subsequent $5A74 call.

Other $CB values use bit 0. A clear bit returns directly at $CCEE.
A set bit copies $2911 as the queue value and follows the coordinate
and index writes. The IRQ caller samples $28B8 after return.

The adapter composes the prior zero-$CD continuation. It supports
write slots 0 through 3 and returns explicit register and stack
information at $CCBE without changing the queue or IRQ. The caller
owns the live $2911 byte and the subsequent CPU continuation.

The media-gated test verifies regional source bytes and exercises
all coordinate pairs for selectors 4 and 8, plus every other selector,
on JP and US BIN and ISO. It does not claim that all combinations
occur during gameplay.
