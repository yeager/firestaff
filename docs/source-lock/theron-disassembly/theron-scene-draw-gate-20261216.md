# Theron scene draw gate

The cold startup writes zero to $40/$41 and increments $2EFB at
JP $41FC (US $41FF, $2EFC). The far call immediately following it
enters the regional stage allocator at $6A:CB9A / $6A:CBAD.
JP $4205 / US $4208 clears the mode after the call returns. The
increment wraps as a byte. The callback projection exposes this
temporary state to the allocator and clears it on every return.

The JP $6A:CC9A entry reads $2EFB. Zero loads X from $BA and calls
$C002. Nonzero calls $CD3F with A=$A0. The US equivalents are
$6A:CCAD, $2EFC and $CD52. The $03 bank wrapper preserves A and Y.
The dispatch stores $BB=$A0 and $BA=$DA−1 in binary mode. The comparison
against $A2 branches to JP $CD8C / US $CD9F, which clears $2DF9 /
$2DFA. The next call is JP $50AF / US $50B4 with X=$40, Y=$41,
A=$3F. The $A2 path calls $C000 before its own clear and is outside
this projection.

The source projection requires an actual entry into this dispatch.
It does not establish when the mode byte is set, schedule a frame, or
execute either called routine. The cold JP trace observed the busy
clear on the next captured frame. That observation does not establish
a universal one-frame delay.

The optional verifier checks original JP and US BIN identities and
instruction spans. Set FIRESTAFF_THERON_TRACK02_JP_RAW and/or
FIRESTAFF_THERON_TRACK02_RAW to private original BINs. It returns 77
when neither is present.
