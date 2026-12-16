# Theron map lookup

The JP and US Track 02 projections contain a separately linked `$DB42–$DB9E`
lookup for each dungeon. The source verifier checks the instruction operands
and loop limits in all fourteen copies against the original BIN MD5s. It does
not establish live MPR mapping or a complete pit transition.

At entry the routine adds the source map's X and Y offsets to `$32/$33` using
8-bit ADC with carry cleared. It adds the Y register to the source ordinal,
also with carry cleared. The scan starts at zero and selects the first map with
that ordinal whose offsets can be subtracted without borrow and whose local
coordinates are at most the stored X and Y dimensions. The equality branches
accept the dimension itself. A match stores local coordinates in `$32/$33`
and returns the map index in A. Exhaustion returns `$FF`.

`theron_v1_source_map_lookup` models this arithmetic over the verified loaded
map headers. Missing headers fail closed. It does not change the party, trigger
damage or choose a transition. The JP/US loader regression compares the helper
with original header arrays at edges and interior points and counts active real
pits with a destination. Of 130 JP and 132 US active real-pit cells, 106 in
each edition resolve with delta one. These counts include inaccessible cells
and do not establish that a party can fall into each cell.

The active-pit route also calls `$D352` for area damage. Its `$D1B8` producer
computes per-slot damage before adding to the pending accumulator at `$D312`.
The `$14` argument is not a fixed HP loss. Live RNG ownership, levitation,
party damage and transition ordering remain to be bound before enabling falls.

## Stair exit candidate

At `$C3FC`, a clear tile bit 2 calls `$C716`, which invokes `$DB42` with
delta one and updates the map and local coordinates. A set bit skips this
map change. The following `$DB16` reads the destination tile, probes north
when bit 3 is set and east otherwise, and adds two to the probe direction
when the neighbor is a wall or stair. `$50AF` advances one square in the
resulting direction. `$C41C–$C434` adjusts facing relative to its reverse.
The source probe returns zero outside the map. The native candidate rejects
an out-of-bounds exit and missing map data.

With bit 2 set, `$C3FC` skips `$C716` and `$DB16` probes the entered stair
on the current map. The helper models one step in either case. Native movement can publish a step
when the landing and exit are open tiles. The entered stair and landing must
have no source or live objects. The exit may contain verified source
actuators, which use the normal arrival queue. Source monsters at any of the
three squares block the route. It queues the normal
departure and arrival events and initializes the destination level through the
existing native level-entry routines for cross-level steps. Same-level steps
retain the creature pool and generators. Other stair routes remain gated pending
their consumers. The separate
`$CCEF` query supports signed deltas and does not establish an upward move in
this dispatch. The original `$C716` does not guard a `$FF` lookup result.
The native helper rejects that case.
