# Theron direction selection

The direction gate continues at JP $D353 / US $D361. The first
test selects $CA when bit 6 of $28B8 is set. Otherwise bit 4 selects
$C9. The shared comparison returns to $D3BC / $D3CA for $FF,
jumps to $D41A / $D428 for zero, and otherwise continues at
$D3AB / $D3B9. The helper stops before the latter branch's
mode-specific work.

When neither bit is set, bit 7 decrements $290E. Otherwise bit 5
increments it. If neither bit is set the code branches to
$D3BC / $D3CA. The turn path copies $290E into zero-page $CB
and continues at $D388 / $D396. Subsequent validation and
possible restoration remain caller-owned. Arithmetic wraps as
eight-bit source arithmetic does.

The helper requires the preceding source-equivalent reader to
supply $C9/$CA. The authenticated JP UP capture stops at $D35E,
so this continuation is statically verified and lacks a live
movement receipt. Tests check JP and US BIN and ISO instruction
windows and exercise selection priority and byte wrapping. No
party position is changed.
