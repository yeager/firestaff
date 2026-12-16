# Theron input queue insertion

With unequal $2909 and $2908, $CC80 falls through to $CC88.
Both regional sources load $CD and branch to $CC9E when it is zero.
The nonzero path shifts it right four times, maps bank 3 relative to
$00 through $44E7 (US $44ED), and loads the indexed byte at JP $7A10
or US $7A1E. It stores that byte at $2904,X, then branches to the
common $CCE5 tail. The tail increments X, clears it when it reaches
four, and stores it at $2909. The branch skips the coordinate stores
at $CCDB and $CCE0, leaving the coordinate arrays unchanged.
The IRQ caller subsequently samples $28B8.

The adapter supports the authenticated $00=$68 mapping and write slots
0 through 3. Queue contents, indices, and MPR3 are caller-owned live
shadows. A nonzero $CD updates the selected slot and MPR3, then finishes
the IRQ. Zero $CD yields $CC9E with the queue and IRQ unchanged.
Unsupported inputs leave state unchanged.

The media-gated test checks the source instructions, regional table,
all $CD values and all four write slots against JP and US BIN and ISO.
It does not establish which queue entries the live game produces.
