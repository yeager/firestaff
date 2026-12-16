# Partial bitmap VDC upload

The JP and US $69:CA98–CB55 instruction spans are identical.
The optional source test authenticates both original Track 02 BINs
and checks the complete span and key instructions.

$CA98 adds zero-page $21/$22 and $94/$95 with binary carry, sets
MARR and MAWR, and selects VWR. $99/$9A retain the second destination.
Its low byte is the first low byte plus eight without a carry into
the high byte. $92 determines the starting X as 8 minus $92.
The bounded adapter accepts $92 values 1–8.

Bit 0 of $9B selects the masked path. Its first pass reads VRR,
ANDs the byte with $82,X and ORs the lookup at $A000,Y. The
indices come from $62,X and $6A,X. The second pass uses $72,X
and $7A,X and restores the starting X. The masked path reloads
both MARR and MAWR for the second pass. The unmasked path sets
only MAWR for that pass and omits the VRR reads and masks.
The VDC increment remains caller-owned.

A private cold JP VDC I/O trace contains 829 complete calls.
The unmasked path has 632 four-row and one six-row calls.
The masked path has 163 four-row and 33 six-row calls. The
trace verifier checks the ordered VDC write PCs for both passes.
It does not establish the live zero-page inputs or authenticate
the trace producer.

The adapter uses the caller bus for zero-page and lookup reads,
and writes $99/$9A through that bus. It requires decimal mode
clear and a mapped initial MARR on the masked path. The source
can execute other loop counts, which this bounded adapter rejects.
The CPU continuation and timing remain caller-owned.

Run the C test with the VDC device sources and the bitmap partial
adapter. The test covers both paths, all accepted row counts, all
four VDC increments, low-byte wrap and mapped VRAM boundaries.
Set `FIRESTAFF_THERON_TRACK02_JP_RAW` and/or
`FIRESTAFF_THERON_TRACK02_RAW` for the source test. Set
`FIRESTAFF_THERON_V1_BITMAP_PARTIAL_TRACE` to the private VDC I/O trace to
also verify the observed write sequences. The test returns 77 when
no original BIN is supplied.
