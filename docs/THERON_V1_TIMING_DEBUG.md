# Theron timing diagnostics

The M11 idle handler advances the compatibility world once per host idle
call. Its receipt reports the world tick. Rendering can occur independently
and must not advance that tick or the source clocks.

With movement debugging enabled, the host idle handler emits a receipt at
tick 1 and every 300 host ticks. The interval limits log volume. It does
not represent a hardware frame or timer period. The current host passes
no source clock objects, so the receipt explicitly reports both as unbound.

The formatter accepts optional caller-owned source clock observations. It
does not deliver IRQs, advance clocks, or establish that a scene was drawn.
A future owner must provide authentic source event ordering and device state
before passing bound clocks.
