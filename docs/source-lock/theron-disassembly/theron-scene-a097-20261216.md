# Theron display prelude at $A097

The JP and US $A097 code in bank $70 computes $28 from the low bit of
$40 + $41 + $3F. TAI alternates the two bytes at $411D into
$270F..$2714. It then writes $DF to $2715..$271A, clears $27BE and
maps MPR5 from $00 + 8. The next call is $A000 at $A0C6.

$A000 uses the stack-based $5981/$5983 helper to read two inline
arguments at $A0C9. These bytes are data, even though they also decode
as ST0 #$FE. It calls $506A/$50F1 (US $506F/$50F6) using the live
$40/$41/$3F values. The caller owns that computation and its returned X.
On return, $A0CB stores X to $2702, then $A0CE calls $A000 again
with inline arguments at $A0D1. Later calls remain outside this
projection.

The source reader authenticates the complete Track 02 image and retains
the original fill pair and inline arguments. The prelude requires
binary arithmetic and caller-owned live RAM. IRQ delivery and timing
remain external. A caller must account for any intervening changes to
the source shadows. The optional verifier checks the original JP/US
instruction spans. The C test and verifier use private BINs through
`FIRESTAFF_THERON_TRACK02_JP_RAW` and
`FIRESTAFF_THERON_TRACK02_RAW`, and skip if neither is staged.
