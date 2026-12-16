# Cold JP startup wait

After the two timer reads at $68:464A..465D, the JP startup
clears $DB and $2E09, calls $4190, then tests bit 7 of $267C.
The negative branch calls $45DD and returns. The ordinary
branch copies $42B4 to $2FFC, calls $4526 and clears $28B7
at $4053. The wait saves P, enables IRQs, samples and polls
$28B7, then restores P. These boundaries are separate.

The adapter composes the existing authenticated startup source,
VBlank wait and scene clock. The caller executes $4190, supplies
the live RAM after it returns, and delivers actual IRQs between
steps. The helper does not execute $4190 or $45DD, generate
IRQ events, or choose host timing. It accepts JP only. Other
processor flags remain caller owned.

The private cold JP capture observed the first gate at frame
4232 with timer $07 and seed $2942. A separate joined RNG
capture observed no seed advances before that gate and two
advances inside the first allocation. It does not record the
two seed timer reads or establish a universal IRQ schedule.

Tests authenticate JP/US BIN and ISO source windows, reject US
for this cold-only adapter, and exercise both branches, IRQ
interleaving, wait completion and the separate timer clear.
