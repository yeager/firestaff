# JP ordinary scene profile ownership

The $5C76 path calls $5BE4 for the selector, handles $40 separately,
and otherwise copies the indexed record to $27F3 before $5E93.
The profile retains the authenticated record table, compact font,
VDC masks and raw System Card glyph rows referenced by these records.
The complete JP Track 02 and System Card 3 are authenticated before
publication. Glyphs are extracted from the firmware at intake. The
profile contains no borrowed firmware or media pointer and can be
copied by value. Unreferenced BIOS glyphs are rejected.

Set FIRESTAFF_THERON_SYSTEM_CARD to the path of the original headered
System Card 3 image to enable this optional JP source intake during
native world initialization. Missing or invalid firmware leaves the
JP ordinary draw projection unavailable. Existing compact scene paths
remain available. No emulator is started by this intake.

The native boot entry accepts the live selector, mapped $8000 page,
$0C surface, cursor and flags. It verifies the page against the
retained record and submits the bounded JP glyph operations to the
live VDC. The caller owns dispatch timing, $5BE4 results, CPU scratch
and cursor state. The cold $C807 stage draw does not establish a
$5C76 selector, so this entry is not called automatically there.

The optional test checks JP BIN and ISO with the original System Card,
compares all 88 ordinary records against the borrowed firmware path,
then releases the input buffers and draws again from a copied profile.
It also checks missing firmware, mismatched identity and the $40 route.
