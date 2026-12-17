# Theron ground draw dispatch

After $5527/$5529 returns through the tile setup, the $AFE8 trampoline
calls the draw address patched into $B025. For the $B09E (US $B121)
entry with nonzero $47, the source sets X=0 and calls $AC24 (US $AC32),
then $B02D (US $B0B0) with an inline list of six tagged handlers.

$AC24 returns immediately when $4D is zero. Otherwise it maps
$00+$0C, doubles the live $29 index, loads the pointer from $6A2B
(US $69FF), and reads
the byte at offset $4D-1. Three times that byte, reduced to eight
bits, indexes the source tables after adding the first index-table
byte. The four results are written to the inline slots after the
call to $C1DF. The caller retains the live memory mapping and owns
the $C1DF continuation.

$B02D accepts an $E0-family tag only on an exact $47 match. Other
tags compare their upper three bits to $47 and accept a zero low
mask or an intersection with $48. The result lists matching
handler addresses in source order. The caller supplies $47/$48
as observed after $C1DF, since intervening calls may change scratch.
The source entry check uses the tile setup's earlier $47.

This adapter prepares source-authored draw calls. It does not execute
the handlers, perform VDC writes, or establish that a given live
scene takes this entry. A zero $4D leaves the descriptor unwritten;
mpr3_at_lookup is meaningful only when descriptor_written is true.
The caller supplies stable bank views, owns the inline slots and
applies the ordered calls. Unavailable or out-of-page data is rejected.

The optional test checks JP/US BIN and ISO instruction spans, all
$4D values, independent $29 indices and party facings, family values
and low masks using a controlled
authentic bank view. It checks ordered handler selection, rejected
source data and unavailable bank behavior. These combinations are
format tests and do not establish live gameplay reachability. Set
FIRESTAFF_THERON_TRACK02_JP_RAW, FIRESTAFF_THERON_TRACK02_JP_ISO,
FIRESTAFF_THERON_TRACK02_RAW and FIRESTAFF_THERON_TRACK02_US_ISO
to private images. The test returns 77 with no configured image.
