# Scene tile setup after the draw gate

JP $5527 and US $5529 enter the same tile setup with regional
addresses. After $5034/$5039 and $50F1/$50F6, the map byte is split
into $48 (low five bits) and $47 (high three bits). $B9 is the XOR
of tile bit 3 and facing, masked to one. The zero-family path
selects unshifted bits for $B6/$B7/$B8 according to facing, clears
$27AB and $BB, then enters the $55B1/$55B3 scan. The other
families branch through $5629/$562B. The bounded projection follows
their local branches to the next scan, finish or external lookup
boundary. It exposes the selected writes and the next source PC.

The source reader authenticates the complete Track 02 image through
the draw gate reader and checks the regional code spans. The
projection first selects the next enabled draw gate against live RAM
and the authenticated world receipt. It then uses the live map byte
and facing to project the bounded source branch. The caller must
advance the gate cursor after completing the draw.

This does not execute $5034/$5039, $50F1/$50F6, the object or ground
scans, $5678/$567A, $56D1/$56D3, the drawing entry, or IRQs. The
result records selected scratch values only. $48/$47/$B9 are
always set by the source prefix. The writes mask distinguishes
conditional $B6..$B8, $BA, $BB and $27AB changes. The caller
owns all other scratch and bank effects.

The optional C test uses authentic JP/US BIN and ISO code and
compares every byte value and facing against a small independent
instruction interpreter. It temporarily replaces a live map tile
with a format-only fixture and restores it, and checks rejection
of a mismatched world receipt. Set any of
FIRESTAFF_THERON_TRACK02_JP_RAW, FIRESTAFF_THERON_TRACK02_JP_ISO,
FIRESTAFF_THERON_TRACK02_RAW or FIRESTAFF_THERON_TRACK02_US_ISO.
With none staged it exits 77.
