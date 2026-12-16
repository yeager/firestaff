# Theron defense tail

The candidate banked $D48A–$D512 path (US $D49D–$D525) adds
the slot's split word, a global word and a slot byte to $B5/$B6.
The optional shield addition at $D4CF adds another byte. Carry beyond
the high byte is discarded. The caller supplies the already resolved
initial accumulator and shield contribution.

$D4D8 tests the part bit from $5BBE against $2973+slot. If set,
$D4E2 calls $4661 and stores (random & 3)+8 in $8A. The following
instructions literally subtract $B5 from itself. The low byte becomes
zero, carry is set, and the high byte is unchanged. The RNG call
still matters to subsequent draws. $D4FD conditionally shifts the word
right if $2DFA is nonzero, and $D506 caps the result at 100.

The helper models this tail only. The caller must compute earlier
equipment and stat contributions, check whether a wound draw is
required, and advance the source RNG in the original order. The
wound random byte is ignored when the draw is not required. The helper
returns the $8A scratch value only for a required draw and does not
mutate RNG or world state. The self-subtraction follows the projected
original instructions and remains subject to live code and bank
mapping confirmation.

The optional verifier checks original JP/US Track 02 identity, the
candidate tail span and the bit table. It accepts
FIRESTAFF_THERON_TRACK02_JP_RAW and FIRESTAFF_THERON_TRACK02_RAW
and exits 77 when neither is staged. The logical user-data offsets
for the tail are 0x86C8A/0x8749D, and for the table 0x833BE/0x83BC0.
