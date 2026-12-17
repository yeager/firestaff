# Theron scene visibility boundaries

The $6E:C761 routine receives a candidate X/Y and copies the live
$45/$46 view coordinates to $B6/$B7. It initializes $BA/$B8 from the
candidate, clears $BB/$B9 and $AA, and copies the two bytes at $68:411D
alternately into $AE..$B1. Both editions contain two zero bytes there.

When $36/$37 is $FFFF, $C789 sets $AD=$FE and visits directions 0..3.
The JP $68:5B40 and US $68:5B42 search the live $DA slots backwards
for a matching direction in $2947,X (US $2948,X) with nonzero
$2977,X OR $297B,X (US $2978,X OR $297C,X). On a match the caller
stores direction+1 in the corresponding $AE slot. The helper accepts
at most four slots, matching the existing native stage owner.

At $C7D4, bit 7 of $B6 skips directly to $C852 without changing $AC.
Otherwise the source subtracts $B6 from $BA and $B7 from $B8 as bytes,
negating each result when its sign bit is set. $AC receives the first
magnitude. The byte sum selects $C7F4 only when it equals one. Other
values go to $C852. At $C8CC, $AA=0 returns A=0. A nonzero $AA
copies $B6/$B7 to the next scratch coordinates, copies $B2..$B5 to
$AE..$B1, clears $AA and resumes at $C85A.

The private JP cold trace at frame 4647 reaches $C761 with X/Y=(2,3),
then $C7D4 with BA/B8/B6/B7=(2,3,2,3). The live count is one,
stage 0 direction is 1 and its bounds are $00AF. The observed $AE..$B1
become $00,$02,$00,$00. It takes $C852 and later
returns zero via $C8E9 with $AA=0. That result allows $C16B to
continue toward the tile and descriptor gates. The private initialization
trace SHA-256 is
`9713690ec69290d6ddcf09ed0e467d4bddb338f9675bc60d956c633f1cc5c498`.
The original source
also has a non-$FFFF handle path at $C79F.

The helper covers only the $FFFF initialization, the distance branch,
and the $C8CC tail given its live inputs. It does not execute the
neighbor clipping branch, $C852/$5034 sampling, draw handlers, or
the non-$FFFF path. It cannot determine the overall $C761 return
from a party pose alone. The caller must own the live scratch state
and source stage slots. No automatic teleport or draw is implied.

Run the standalone test with the existing
`FIRESTAFF_THERON_TRACK02_{JP,US}_{RAW,ISO}` environment paths.
It authenticates complete images and instruction spans. With no
paths it returns 77. Register the source with firestaff_theron and
use the scene pose loop test linkage and CTest skip code 77.
