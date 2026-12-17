# Theron scene visibility descriptor gate

The bounded projection covers the type-$0E path beginning at $6E:C87B.
It ends at the $45DD/$45E3 trampoline or the branch to $C8C0.
The existing visibility sample source reader authenticates the complete
JP/US BIN or ISO before the additional instruction checks.

| Operation | JP | US |
| --- | --- | --- |
| Read current record byte 6 | $68:532C → $51C5 | $68:5331 → $51CA |
| Select descriptor | $68:5D91 | $68:5D93 |
| Descriptor address code | $6D:C9C5 | $6D:C9C5 |
| Map MPR3 | $68:44E7 | $68:44ED |
| Direction from $37 | $68:5104 | $68:5109 |
| Descriptor gate | $6E:C87B | $6E:C87B |

The $5D91/$5D93 trampoline selects logical $A9C5, mapped to bank $6D
at $C9C5. With Y equal to the $532C/$5331 result, the routine computes
$BC/$BD = $6000 + 10*Y - 1 and maps MPR3 to $00+$0E.
For the supported base $68 this is bank $76. The byte tested at
($BC),Y with Y=4 is bank offset 3+10*record_byte6, including the
index-zero case where the pointer itself is $5FFF.

The first branch selects $C8C0 when that byte equals $0E. Otherwise
$5104 selects the top two bits of $37, and $AE indexed by that direction
selects $C8C0 when zero. For a nonzero mask the code stores mask-1 to
$8A, $BB to $8C, and $B9 to $8D, then loads A=$AD, X=$BA, Y=$B8
before the trampoline. The caller must supply the live $532C result,
masks and registers, and a live bank view. The projection does not
execute the trampoline or the subsequent drawing, and does not mutate
the caller's state.

The cold media bank is not a substitute for live RAM. The sampled
descriptor byte in all 256 positions of the initial bank is zero for
both regions. The available cold visibility trace followed $C8C0 for
non-type-$0E handles and did not demonstrate this branch executing.
No claim of a live type-$0E draw is made.

The standalone test checks each available JP/US raw track or ISO.
It returns 77 when no path is provided. It checks all descriptor indexes and directions against
authenticated media and exercises the $0E and missing-view cases with
a deliberately modified live bank.

The resolved adapter also projects the live $51C5/$51CA record lookup
using the authenticated $5142/$5147 tables. It exposes the record
pointer, bank and byte 6 before the descriptor result. It rejects
records crossing the mapped bank window. Tests cover all type-$0E
handles and directions against the regional source tables.
