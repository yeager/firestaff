# Theron scene stage words

In JP, $6C:D52A..D549 calls $68:4661 twice and adds $05DC to each
returned byte. The resulting words are stored at $29AF,X/$29B3,X and
$29B7,X/$29BB,X. The US routine uses the same arithmetic and shifts
the destination addresses by one byte.

The $4661 routine updates the two-byte state at $28B9/$28BA. Its ASL
and ROL establish the carry consumed by ADC #$4E. EOR #$3A updates
the low byte, then EOR $28BA and ADC #$C3 update the high byte.
The returned accumulator is the new high byte. The helper requires
binary arithmetic and caller-owned seed state. It uses the shared
source RNG helper for both calls. It does not initialize
the seed, the rest of the stage arrays or the world pose.

An isolated cold JP trace at frame 4232 observed seed $2942, then
$84E8 and $621A. The two stored words were $0660 and $063E.
The preceding $68:41F0 writes $3F=01. $68:421D clears $DA,
and $6A:CC00 increments it after the first stage initialization.
Later drawing code also uses $3F as scratch, so it cannot be treated
as a persistent party-facing field.

The source test authenticates private JP and US Track 02 raw media.
Missing media exits 77. Original media and traces remain private.
