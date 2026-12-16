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
