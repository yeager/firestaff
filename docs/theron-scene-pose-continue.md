# Theron scene pose continuation

After the successful $C2AF coordinate copy, $C2B6 restores the selected
record mapping. The optional $C70C call remains external. $C2C4 clears
$A9, then $53A9 tests bit 4 of record byte 3 and $53B0 extracts bits 2–3.
The saved zero flag selects whether the current $3F is added modulo four.
The $45DD inline descriptor selects $6A:D8EC in JP and $6A:D8FF in US.
That routine updates $3F and the active $2947/$2943 arrays in JP
($2948/$2944 in US) when the facing changes. $8A holds the delta.
The second addition retains the carry from the first. The $DBFA/$DC0D
call is external even when the facing is unchanged.

After the caller completes that call and the far return, $C2DA branches
to $C328. Nonzero $A6 exits at $C446. Otherwise $C435 decrements the
16-bit $B8/$B9 counter, wrapping at zero, and branches to $C23B when
the result is nonzero. The caller owns the next tile lookup and exit
path. This projection does not establish that the copy succeeded, the
draw returned, or that any particular next descriptor exists.

The reader checks the regional instruction spans against authenticated
Track 02 BIN or ISO media. The cold initial record in both regions has
byte 3 equal to $74, selecting absolute facing 1. Tests use the authentic
record and exercise arithmetic boundaries independently. Live record
and shadow values after external calls remain caller-owned. Binary CPU
arithmetic, base bank $68 and at most four active stage slots are supported.
