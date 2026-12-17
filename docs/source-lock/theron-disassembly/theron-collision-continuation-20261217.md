# Theron collision continuation

$CE4E adds $3F+2 to $B8 in binary mode. $CEE6 masks its
accumulator to two bits, loads X/Y from $BA/$B9 and calls the
banked JP $591F (US $5932). Its returned A is stored in $B3.
$CEF2 sets $8A=1, $8B=0, X=$18, Y=$02 and calls banked $D1B8 in both regions. Its returned A is stored in $B6. The second $CEE6
uses $B8+1. If its result differs from live $B3, $CEF2 runs
again and its result is ORed with live $B6.

At $CE72 a zero $B6 branches to $CE9A. A nonzero $B6 clears
$8A and calls $5D62 (US $5D64) with A=$12 and X/Y from $40/$41,
then branches to $CE9A. The separate $CE83 entry from the initial
gate calls $5D5C (US $5D5E) with X/Y from $BA/$B9. A nonzero
return increments $B6, clears $27CC and calls $5DA3 (US $5DA5)
with A=$FF and X/Y from $BA/$B9. The next $CE9A tests live $B6.

$CE9E calls $CC3A, which clears $2904..$2907 and $2908 and
sets $2909=1. The following RMB0 $3D clears bit zero. Other
queue bytes remain unchanged.

The split-phase adapter requires live caller-owned RAM, normal
binary ALU mode and real source-equivalent call results and side
effects. It stops before $CEA4 or $CE9E. Bank switching, the
called routines, CPU flags and timing remain owned by the caller.
The reader checks the full JP/US BIN or ISO identity and instruction
spans. No collision acceptance or world write is implied.
