# Theron open-scan step

At $5803 the source computes the multiplier ($3F & 3) + 1 and calls
$5B0D with the live X from $57CB. The 16-bit multiply uses $14/$15
and $C4 as scratch. It stores the low product byte at $43, reads
the indexed MPR3 table at $6935 (US $6909) using $29, and tail
jumps to $5764 (US $5766). The returned projection contains the
A/X/Y values at that jump.

The caller supplies the current $5803 call from open_scan and the
live bus mapping. The adapter does not change MPRs. The caller must
execute $5764 with the projected registers and preserve its actual
effects, including its bank and scratch changes. Resume open_scan
with the A returned by that routine. The caller owns CPU flags,
stack, interrupts and timing. Decimal mode is excluded.

The source reader checks the complete regional media and the
$5803/$5B0D instructions. The real-media test independently executes
those source instructions for every X, direction and table index
on JP/US BIN/ISO, comparing all RAM and the output registers.
The table is read from the authenticated regional bank. The test
does not establish the live bank selection or $5764 behavior.

A bounded cold JP replay through frame 5000 did not reach $5803.
The earlier cold $55B1 capture had all three predicates zero.
No authentic live $5803 trace is claimed.
