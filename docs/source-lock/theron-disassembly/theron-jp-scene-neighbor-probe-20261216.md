# JP scene neighbor projection

The cold JP trace at frame 4232 enters $6A:CC1D with direction
$3F and coordinates $40/$41. The caller computes $B8 as
($3F + 2) & 3 and calls $68:50AF using the original direction.
The routine adds the byte offsets at $5084/$5088 to the coordinates
with byte wrapping. $5034 then resolves the initial ground reference.

The bounded projection accepts caller-supplied coordinates and direction.
It preserves the source wrap and reports the initial reference and
ordinal. It does not choose the live scene stage or track changes to
object chains. Callers must associate the world with authenticated JP
media. The source verifier checks the instruction and offset tables.
The ground-reference test checks every JP map coordinate and direction.
