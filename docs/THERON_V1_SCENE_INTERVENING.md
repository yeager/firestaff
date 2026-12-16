# Scene calls between initial bands and stage dispatch

After $C710, $C807 calls $C81E with X=stage and A=$2957,X, then
$C85D with X=stage. Both use the $5E3A drawing routine. The JP
addresses below identify the source instructions, while US relocates
the routines and their mutable operands.

$C81E writes $BB=A and computes $BA=$60+6*A for A in 0..3.
It sets $07=$08 and $09=$80 via $5DE1. Six calls to $5E3A
use four inline bytes each. The first is $0F, $0C, and the
little-endian address $C85B. The opcode byte increases by $0E
per call and the byte at $C85B is set to successive values of $BA.
US uses $C869 as the pointer and $5E60 as the drawing entry.

$C85D stores the stage in $BB, sets $07/$09, maps the drawing
bank and calls $B920 with inline bytes 00 0A 16 45 09.
US calls $B9A3. The next loop reads $2CFB at stage+4*row.
The first zero ends the loop. Each preceding nonzero value is
stored at $C8A6 and used by $5E3A with inline opcode $0F+9*row,
control $18 and the address $C8A6. US uses $C8B4.

The helper describes the ordered source calls and their inline
arguments, including the values at the mutable pointer targets.
It does not execute $5E3A or $B920, perform VDC writes, or derive
the live $2957/$2CFB values. Its bounded direction input is 0..3.
The caller must supply the live table after the preceding drawing
operations and implement the drawing routines before publishing a frame.

A private cold JP capture observed frame 4234 $C81E with A=0,
six calls with pointed values $60..$65, and frame 4235 $C85D
with no nonzero row entries. Its SHA-256 is
5e39c26be69a5d8a481d81866579f83b02cbad691d30d7d52e5c3bf90ed4e3e6.
Keep original media and captures private. The source verifier accepts
authenticated JP/US BIN or ISO; set
FIRESTAFF_THERON_V1_INTERVENING_TRACE to verify the private capture.
Missing media returns 77. The C test covers all bounded stages,
directions and row termination patterns.
