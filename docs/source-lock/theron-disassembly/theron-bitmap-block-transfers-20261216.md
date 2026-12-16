# Bitmap block transfers

The $69:C64B dispatch tests bit 4 of $9D, then bits 0 through 3.
Each set bit calls $C5E1 once and executes an eight-byte TII. Bit 4
writes $2082–$2089 before the four buffer blocks at $2062, $206A,
$2072 and $207A. Unselected blocks retain their previous bytes.

The native adapter composes the block resolver with ordered bus reads
and writes. It preserves the MPR5 change for packed blocks and supports
overlapping TII data copies. The caller supplies the live $A0/$A1, Y,
$9E, $9D and zero-page $00 values and owns the bus mapping. The adapter
does not emulate the CPU stack, scratch writes, patched instruction
operands or the continuation. Sources aliasing those locations are
outside its contract. It does not schedule $C957/$C96D or select the
later VDC destination or lookup mapping.

The focused test reads original JP bytes at $69:7E0C and $72:A058
from authenticated BIN or ISO media under the observed cold mappings. It composes the resulting buffer
with the existing bitmap upload decoder. The test selects all five
dispatch branches as a bounded exercise. It does not claim that the
captured live dispatch used those combined flags. The separate source
verifier checks the original JP and US dispatch and resolver code.
