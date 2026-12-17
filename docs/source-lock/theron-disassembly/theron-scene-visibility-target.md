# Theron adjacent visibility target

The $C7FF call in bank $6E uses the trampoline with logical target
$8C2B, mapped to bank $6C at $CC2B. The bounded projection covers
$CC2B through its return, including the $CBD6 coordinate probe,
$4661/$4667 random-state advance and $463E/$4644 low-bit consumer.
The source reader authenticates the complete JP/US BIN or ISO and
checks the four instruction spans by FNV-1a.

The two axis-aligned paths each advance the source RNG once and write
$2877. The diagonal path probes directions using $45/$46 and incoming
X/Y, writes $32/$33, and can write $C4. The result exposes A and
$2877 for the subsequent $C804 mask projection. The caller supplies
the live coordinates, previous scratch bytes and RNG state. This helper
does not run the trampoline, modify host display state, or establish
that this path ran in a live frame.

Decimal mode is unsupported. If none of the four directions passes
the probe, the original search can continue indefinitely. The helper
returns failure without changing the RNG or output in that case.
The register and status effects beyond the exposed values are outside
this projection.

The standalone test requires the four FIRESTAFF_THERON_TRACK02
JP/US RAW/ISO environment paths used by the existing visibility
tests. It returns 77 if any are absent. Its fixed vectors were checked
against separate execution of the authenticated JP opcodes using a
65C02 interpreter extended for HuC6280 TII and SXY. Additional
isolated comparisons covered 12,000 small-coordinate and 12,000
full-byte-coordinate cases. These comparisons are instruction-level
checks, not a cold gameplay trace.
