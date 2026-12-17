# Theron live scene square scan

The gate calls $5527 (US $5529). Its $453A/$4540 trampoline
saves $B6..$BB using the inline count $06. $552B clears $4D,
then $552D..$5531 clear $4E/$4F/$50 before the $5034 call.
The $503B path calls $4FC2, whose inline count $03 saves
$B9..$BB. Following its coordinate bounds checks, $4FCE tests
the square's $10 bit. If set, it loads the per-column reference base
from ($34), then scans the preceding squares in that column and
increments the 16-bit reference for each $10 bit. $50C7 obtains the
column pointer from ($2A), adds the row, and $4FA7 normalizes its
high byte by $20 while incrementing the bank offset. The scan handles
the same $8000 boundary and maps the next bank through MPR3.

After the caller completes the $4FC2 scratch restore, $503E converts the reference
index to an entry in the source table and returns the two-byte value
at $5036/$5038. JP uses $705D and US $7031. A $FFFF reference
returns $FFFE without a table read. $5536 then looks up $42/$43
through $50F1. $553D..$5551 write $48, $B9 and $47 from the tile
and $3F. The returned next_pc selects $555A or $5629 (US $555C or
$562B). The result's x and y at this boundary are the source X/Y
registers, with X holding the tile.

The caller supplies live RAM, bus and MPR mapping. The adapter owns
the specified RAM writes and ordered MPR3 changes. It assumes decimal
mode clear, valid bus accesses and an MPR1 work RAM alias. The caller
owns the far trampolines, their self-modifying operands and bank
shadow copies, bounds prologues, stack, CPU flags, interrupts and
subsequent rendering. Coordinates rejected by $4FC2's bounds
prologue must be handled by the caller before entering $4FCE.
The finish adapter also supports the $50F1 out-of-bounds return.

Source checks authenticate the complete JP/US BIN or ISO and verify
the relevant regional instruction ranges. The optional
FIRESTAFF_THERON_SQUARE_SCAN_TRACE test reads the private JP cold
capture plain.log, SHA-256
a92eda6f0370c77734e9bfb5591fbf436d0680f3c3d80328261bcc8140445926.
Verify the hash before use. Three cold calls cover two populated
columns and an empty square. The test compares captured RAM except
the CPU stack and the mapped banks at the source boundaries.
The trace does not establish US runtime behavior or bank-crossing
coverage. Private media and traces are not distributed.
