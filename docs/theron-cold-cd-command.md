# Cold CD command resolution

System Card 3 source windows are pinned by
`scripts/verify_theron_syscard_cd_command.py`. Supply the original
ROM explicitly to verify them. The native runtime does not need it.

At $EC13, JSR $F104 resolves the live three-byte $FC..$FE value.
$F104 reads $2273, calculates the eight-bit index (3 * value),
then adds the three bytes at $2276,Y through $2274,Y with carry.
The updated $FE, $FD and $FC hold the low, middle and high bytes.
The source table belongs to live System Card state. A fixed disc
offset cannot replace it.

At $EC16–$EC1C the caller sets X=4 and Y=1, then calls $F327.
The routine copies $FC..$FE to $224D..$224F. The preceding
$EC0E–$EC10 stores command opcode $08 at $224C. For the captured
JP cold call, $0003E3 plus $000E9A gives $00127D, and the observed
command bytes are $08,$00,$12,$7D. This is the capture's physical
address, with Track 02 INDEX 01 at 3738. Other TOCs can differ.

The mode-1 $EC1D prefix copies the sector count to $2280, converts
the count into the $F8/$F9 byte count, stores $2250, and calls
$E900 at $EC4E. It stops before the hardware routine. Only counts
1–31 are accepted by this bounded projection. It excludes other
modes, zero counts, the $EC05 initialization path, and the live
table producer. The caller must supply those live states and own
instruction timing, IRQs, CD hardware, and eventual returns.

The test authenticates JP and US Track 02, takes the game arguments
from the actual stage-two table, and checks both supported outer
call frames. It supplies explicit table values and tests carry and
index wrapping. It also checks the $E900 return frame and byte count.
These are source-control-flow tests and do not simulate CD readiness.
