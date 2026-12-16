# Theron render slot scan

The JP $6A:CC9A branch checks $2EFB. A nonzero value calls
$CD3F with A=$A0. The entry sets $BA to $DA-1 and takes $CD8C
for this argument. $CD8C clears $2DF9, calls $68:50AF with the
party pose, and clears $B9. The begin helper reports the adjacent
square, direction, cursor and busy value for that bounded path.

$CD9A uses $68:5B8D to index $2C0B/$2C83 by
4*cursor+direction. Only $FFFF is empty. A nonempty entry calls
$68:5D8B with the saved coordinate state, then $CDC0 advances
the cursor. At $1E the source calls $5034. The scan helper stops
before each handler so the caller can process it and supply fresh
RAM before resuming. END identifies the $5034 boundary.

The cold JP trace at frame 4233 observed $CD9A/$CDB5 at stages
3, 4 and 5, direction 0, with handles $D808/$D807/$D806.
$CDF4 followed with $CC02 and coordinates (1,0). The test replays
the observed slot values in controlled RAM and authenticates the
source code and camera vectors from JP BIN or ISO.

This projection does not execute $5D8B, $5034, the map-chain loop,
or any VDC operations. It does not derive $DA or $2EFB from game state.
Only the alternate branch and counts 1 through 4 are admitted.
Run the standalone test with `bin <JP raw track>` or
`iso <JP normalized ISO>`.
