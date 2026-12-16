# Theron initial scene record payload

The $6A:CB9A path returns when $2DF7 is zero, $2DF9 is nonzero
or $DA equals four. At $CBC4 it passes $40/$41 to $68:5034.
The resulting $36/$37 handle is examined at $CBCB. $5179 follows
the record's first two bytes until $510C identifies type 2, or the
chain ends. $CBE4 selects the text-copy path. The selected descriptor
supplies the packed text address used by $6D:DA6D. The three bounds
and subsequent stage fields come from that copied text.

The retained JP adapter uses the initial world ground directory and
the existing authenticated record snapshot. It also retains the 32
source bytes consumed after the bounds by $6C:D5DD..D6A9. It accepts
complete plain-text records with zero packed flags and bounds digits
A through P. The caller supplies the live coordinates, gate bytes and
$BB stage index and must bind the world and snapshot to the same JP
media. Runtime changes to the ground chain and other text modes remain
outside the adapter.

At cold frame 4232, $3F/$40/$41 were 01/00/00 and the gate was
$2DF7=01, $2DF9=00, $DA=00. $5034 returned $0400, $5179 followed
$0800, and type 2 selected descriptor $74:774F. The text at $75:71D8
provided bounds $00AF/$05DC/$0032 and the subsequent stage input.
The later $CC02 map handle belongs to a different lookup after the
teleport and cannot substitute for the initial $0400 handle.

The C test loads authenticated JP BIN or ISO media, checks the cold
selection and bounds, compares the retained tail to the private
stage trace when supplied, and checks other initial map squares.
The source test uses FIRESTAFF_THERON_TRACK02_JP_RAW. An optional
FIRESTAFF_THERON_V1_MAP_TEXT_TRACE selects the private trace with
SHA-256 882eaeb62b38110da1e622ed74060dc8a3baab270e136bf0440c8730f6f174a4.
Keep original media and traces private.
