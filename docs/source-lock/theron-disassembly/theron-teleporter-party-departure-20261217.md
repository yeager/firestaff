# Theron teleporter-square party departure

In the private JP cold trace the party leaves Akutuba M0 (2,3) at frame
4408. At $6D:C000 the caller supplies A=$00, X=$02, Y=$03 and
$3A points to $74:77BB. The eight bytes there are
`FE FF 03 00 A4 07 80 18`, the linked floor-party actuator
$0C05. At $C044 the type is already cleared for the once-only record.
The $C000 path selects tile family 5 from the source square using the
$C062 table and extracts delay $0F from the record. At $C05E the
caller enters $4F4D with event type $08. $6D:CBCC writes
`1A 00 00 00 08 00 02 03 00 00` to queue slot $76:60FF
at frame 4409. At frame 4647 $6D:CC0B reads that slot, $6C:DD75
sets the tile from $B4 to $BC, and $6E:C2AF copies the destination.

The JP descriptor trace SHA-256 is
`337a3fe348700c709de4e7b554dda547f8bd617161dc88addd1d7b280de36aab`.
The matching queue-write trace SHA-256 is
`46cea5bcdf60fd3374d565607c7496392edc01f83e961026a801b0d4b24283e1`.
The instrumented executable SHA-256 is
`5c11c63ad20e812b844535cbf9464cc83ff598fb1609d97269d7aa16148957ee`.
These private captures and firmware remain outside Git.

The source $C4A7..$C4B1 caller and $C062 family table agree in US
and JP. The US path has static source agreement and authentic data
regression coverage. The cold runtime trace is JP only.

The native movement handoff previously supplied the old occupied
square to the party-event gate even after departure. On this source
teleporter family, it now supplies an empty departure square when the
party changes position. Turns and other families retain their existing
arguments. The authentic regression verifies once-only delayed SET,
immutable source B4, mutable BC, scene input and subsequent movement
through the opened pad. It does not model automatic teleportation of
a stationary party during scene evaluation or establish a general
frame-to-world-tick conversion.
