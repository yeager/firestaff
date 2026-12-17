# Cold JP post-ground display path

At $CDF4, $DA=1 copies $292B..$292D to $292E..$2930. $CE02
calls $6D:CF02 with X=0. When $2DF3 is zero, $CF02 returns at $CF19.
$CE07 then calls $6B:C7C6 with X=0. With $2E39=$FF and nonzero
$2977/$297B bounds, this enters $C7DE and the initial canvas path.
The helper projects only the copy and the guarded path to that boundary.
The caller owns the actual canvas, stage commit and subsequent drawing.

Cold JP run28 observed these branches at frame 4233 with bounds $00AF.
$C7EA/$C807/$C710 followed at frame 4234 and $C81E/$C85D at frames
4234/4235. $CE0C branches to $CE16 after the initial draw. The
$DA!=1 path and other $CF02/$C7C6 branches are unsupported here.
The source reader authenticates the complete JP BIN or ISO and checks
the relevant instructions. No VDC writes or other scratch RAM are modeled.

## US source

The US reader authenticates five regional bank windows through $C7EC.
The bounded initial copy requires $DA=1, X=$00, previous=$FF and nonzero
stage bounds. Subsequent drawing remains outside this projection.

The bounded US initial draw now composes $C7EC through $C86B for stage
zero with one active slot. It commits the previous stage and increments
$2923/$2925 after drawing. Live scene ownership and other branches remain open.

The corresponding JP $C7DE branch composes the initial draw through $C85D
with the same stage-zero and single-slot restrictions. Both regional paths
remain standalone until supplied with live scene state.

Both regions now have a bounded repeat draw for stage zero with one slot.
It skips the initial canvas and redraws bands, text, neighbors and intervening
objects. Other stage transitions and the live scene handoff remain open.
