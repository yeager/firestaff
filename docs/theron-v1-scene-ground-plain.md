# Theron ground plain VDC writes

The Track 02 JP and US instruction bytes at bank $69:$C6EC and
$69:$C956 are identical. The source reader authenticates the complete BIN or
ISO and verifies both spans before publishing the executor.

At $C6EC, the game writes the low byte of $21 + $92 and the high byte
of $22 to MARR and MAWR, selects VWR, and stores the low byte plus eight
in $99 and $22 in $9A. The high byte does not receive the low-byte carry.
When $92 is zero and $9B bit 0 is clear, $C956 writes sixteen words using indices in
$62..$81 and the current $A000 mapping, then jumps to $C71A. The two
eight-word loops use the low and high index planes separately.

The zero-$92 executor shares the existing bitmap lookup flow. The caller must
have installed the $C4xx jump patches for the current $92. Nonzero rows use
the separate partial-transfer path. The executor requires the actual zero page, the first 256 bytes of the
current $A000 mapping, and the live VDC device. It preserves device address
increments and unmapped writes through the existing port transport. Its
caller owns the entry condition and memory mapping. Decimal arithmetic,
the masked branch, CPU flags, interrupts, and the continuation at $C71A are
outside this helper.

The source test uses authentic JP/US BIN/ISO bytes. Its conditional test
register values exercise address wrap and all four VDC increments; they do
not represent a captured gameplay state. A separate cold JP instruction
capture observed 234 complete unmasked executions at frames 4236–4241.
The sampled $A000 mappings were banks $69 and $71. This establishes that
the drawing family executes in the cold scene. It does not establish that
the current ground dispatcher called it.
