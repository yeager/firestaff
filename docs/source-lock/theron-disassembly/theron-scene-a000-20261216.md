# Theron $A000 display probe

The first eight $A097 calls at $A0C6 and $A0CE carry two inline
arguments each. $A000 uses $5981/$5983 to load these into $2F/$30.
It calls $506A/$506F with live $40/$41/$3F, then $50F1/$50F6.
The camera helper already projects the first transform for facing 0..3.
The map probe checks signed coordinates and $2D/$2E bounds. It returns
zero outside the map and otherwise reads the mapped tile byte. $A000
masks the byte with $E0 and returns it in X.

The projection accepts the live map dimensions and a caller-owned tile
reader. The caller must establish that its map is the one currently
addressed by the source's $2A/$2C mapping. A failed in-bounds read remains
unsupported. The source's bank switching and scratch writes are outside
this projection. No live map or pose is inferred from the call bytes.

The reader authenticates the complete original Track 02 image and
retains the eight call instructions and camera source. The focused C test
uses controlled tile-reader inputs to check the arithmetic and bounds.
The optional verifier checks the JP/US instruction spans. Both use
private BINs through `FIRESTAFF_THERON_TRACK02_JP_RAW` and
`FIRESTAFF_THERON_TRACK02_RAW`, and skip if neither is staged.
