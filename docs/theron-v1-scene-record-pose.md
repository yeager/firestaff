# Scene record pose projection

The bounded adapter projects the $6E:C27A–C2B5 path for the authenticated
JP and US Track 02 layouts. The caller supplies the six-byte live record
pointed to by $3A and the entry values of $B4/$B5/$B0/$A6. It decodes
X from byte 2 bits 0–4, Y from byte 2 bits 5–7 and byte 3 bits 0–1,
and $B0 from byte 5. If all three values match the entry state,
$A6 increments with byte wrap. The decoded fields are then stored.

The caller owns $C72F and the following $539D/$539F call. $C72F
jumps into the map-selection path at $4F6E on JP and $4F73 on US.
The adapter does not infer the result of that work or assume that $3A,
$B4/$B5, or $BA/$BB remain unchanged. After the calls, supply the live
$B4/$B5 and $BA/$BB to the copy projection. Only a $FFFF gate takes
the $C2AF two-byte TII to $40/$41. Other gates leave the destination
untouched and require the caller to handle the $C2DC continuation.

The JP cold replay records $74:75B7 at frame 4238 and decodes (2,3).
Its ordered $C295/C297 stores and $C2AF copy agree with this projection.
The US source has the same arithmetic and copy path with regional
helper addresses. A live US execution of this particular path has not
been established. This adapter does not select a record, synthesize
input, or update the party fields at $27EE/$27EF.

The C test uses authentic JP/US BIN and ISO media through the four
`FIRESTAFF_THERON_TRACK02_{JP,US}_{RAW,ISO}` environment variables.
The Python test returns 77 when any media is unavailable. Optionally set
`THERON_LIVE_POSE_TRACE` to the private hash-pinned JP live capture
from the cold-to-live pose verifier to check its ordered writes as well.
The test exercises the authentic type-one descriptor records, repeated
state and byte wrap, both gate failures, and the post-call copy.
