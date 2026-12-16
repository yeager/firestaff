# Initial ground references

JP $4FC2–503B and US $4FC7–5040 bound-check the coordinates and
test bit $10 of the source tile. A missing tile returns $FFFE.
For a flagged tile, the source loads the column's little-endian prefix
from the table addressed by $34/$35 and counts flagged rows before
the selected row. $503B reads the resulting word from bank $0C
at JP $705D or US $7031. $5034 stores the word in $36/$37.

The Track 02 directory's map entry contains the byte offset into
the column-prefix table. The loader retains both the exact prefix
words and ground-reference words after checking every column,
map offset, source tile and total flagged count. Authentic JP and
US data contain 1,338 flagged squares each across seven dungeons.

This cache describes the initial source directory. Runtime object
movement and linked-list mutations are outside its scope. It is
invalidated when the dungeon directory is replaced and is not part
of the save format or world hash. A world without a bound media
directory fails closed. The caller must authenticate Track 02.

The C test checks every coordinate against the raw ground table for
both regions and exercises invalid prefixes and truncated counts.
