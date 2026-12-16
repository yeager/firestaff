# Theron scene pose post-copy boundary

The regional Track 02 source reader authenticates the $C27A–$C2B5
copy path. The post-copy reader additionally checks $C2B6–$C2C5 and
the $44E7 (JP) / $44ED (US) MPR3 mapping helper. Code addresses here
are logical CPU addresses. The copy path resides in source bank $6E
under the verified mapping. The mapping helper resides in bank $68.

After the caller completes $C72F/$539D, $C2A3 tests $BA/$BB. Both must
be $FF for $C2AF to copy the live $B4/$B5 to $2040/$2041. A failed
gate branches to $C2DC. The copied path invokes $44E7 with $AE,
which maps MPR3 to $AE+$00. The bounded projection supports $00=$68
and binary arithmetic. It then tests live $A5. A nonzero value requests
$C70C with A=$11. Zero branches to $C2C4. The call's effects remain
caller-owned. No meaning is assigned to the external call here.

The result projects the copy and mapping without mutating live memory.
The caller must apply the stores and mapping in source order and execute
any requested call before continuing. The values supplied must be live
at the stated boundary, including changes made by the external calls.
The helper does not establish that the descriptor path was reached,
execute those calls, or perform the subsequent $C2C4 work.

The test authenticates JP and US BIN and ISO media. It exercises both
copy gates, the two dispatch paths, byte wrapping in the mapping,
and rejection of unsupported arithmetic and base values. Boundary
register values are explicit test inputs, not recorded gameplay.
