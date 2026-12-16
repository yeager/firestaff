# Theron JP scene ground lookup

The authenticated $5034 call resolves X/Y through $4FC2 and $504B, then
stores the returned word in $36/$37. $4FC2 checks the active map bounds and
the tile's $10 bit. If the bit is clear or the coordinate is outside the map,
$503B returns $FFFE. Otherwise $4FDF loads the column's prefix from
$34+2*X and counts $10 bits in preceding rows. $504B reads the word at
$705D+2*ordinal. The helper stops after resolving this word.

The caller supplies the current tile column, the current prefix word and the
current ground-reference table. These values must correspond to the same
authenticated JP world and active level. This matters because the source can
clear the $10 bit during object placement. Map dimensions and level binding
are taken from the verified world. The projection rejects reference addresses
that cross the mapped $6000..$7FFF window. It does not update scratch RAM,
switch banks or traverse the resulting object chain.

Tests load authentic JP map data from BIN or normalized ISO and compare all
squares in the first dungeon with the independently bound initial references.
They also cover a changed live column, a changed reference, missing input and
out-of-map coordinates. The cold JP scan reached $5034 at (1,0) and returned
$CC02. Other live states require the caller's current table and column.
