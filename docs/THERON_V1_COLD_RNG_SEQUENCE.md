# Cold JP scene RNG sequence

The private cold JP replay joined the $28B9..$28BB write stream and
$6A:CB9A gate with the same event counter. Events 15–17 wrote
$42/$29/$29 at $68:4650/$465A/$465D. Event 18 observed the
gate with seed $2942 and timer $07. No intervening writes to
these three bytes were recorded. Events 19–20 wrote $E8/$84
at $68:466D/$4675, followed by $1A/$62 at events 21–22.
These two advances agree with the existing stage-word helper.

The seed is consistent with timer samples $00/$00. The replay
recorded the resulting writes, not the two timer reads.
The clock's source wait and IRQ delivery must still be advanced
at their actual boundaries. The gate's timer value does not
establish a host frame rate or the number of IRQs since reset.

The existing cold entry checks the seeded clock against the
gate seed. This captured route supports its unchanged-seed
precondition. Other routes may consume RNG before the gate
and need their own source-owned transitions. No live US
sequence is claimed.

The optional verifier checks the full hashes of the private
write and gate captures, their shared event order and the
source arithmetic. Its arithmetic test runs without media.
Keep the captures and original media private.
