# Theron first collision flag

JP and US bank $6D share the $CE15..$CE4D bytes. The preceding
$CDEF..$CDF7 stores the target tile in $B5 and its upper three bits
in $B4. Class $60 branches before $CE15 and is outside this helper.

$CE15 clears $B6. Class $00 increments it. Class $80 increments it
unless the low three bits are 0, 1 or 5. Class $C0 increments it
when the tile AND $05 is zero. Other classes leave it clear.
$CE46 reads live $DA. With zero, $CE9A tests $B6 and reaches
$CE9E (the $CC3A call) or $CEA4. With nonzero $DA, the next
instruction is $CE4E when flagged or $CE83 when clear.

The returned flag is provisional. The $CE4E path can replace $B6
using live direction state. $CE83 calls $5D5C/$5D5E and can write
$27CC and call $5DA3/$5DA5. The caller owns those effects and the
later collision decision. No world position is published here.

The reader checks the full JP/US BIN or ISO identity and instruction
spans. The caller supplies $B5 from the live target read and $DA
from the current source state. The helper does not infer either.
