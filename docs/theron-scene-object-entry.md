# Theron scene object entry

This adapter connects the selected scene draw gate to the existing object
renderer. Gate indices 5, 6 and 7 select the three source-authenticated
object entries. It executes their coordinate stores and $47 branch, then
passes the raw JSR return address to the $C1DF renderer. The renderer reads
the inline descriptor through the live bus and owns the resulting MPR3/4
changes. A tile result has completed $C515 setup and resumes at $C522.
A skip or clipped return supplies the corresponding source continuation.

The caller supplies the live gate, world receipt, $47 and coordinate
scratch, MPR5=$70, MPR6=$69, and a bus whose MPR1 aliases the supplied
$2000–$3FFF work RAM. The caller owns the stack, flags, IRQ timing and
subsequent tile/row execution. The selector at $5BE4/$CC82 populates
object slots through a separate source path. Its descriptor is not
substituted for the inline data at these draw entries. A failed operation
after execution starts may have changed scratch or mappings.

The optional `FIRESTAFF_THERON_OBJECT_ENTRY_TRACE` test reads a private
cold JP instrumented Mednafen trace. The verified `plain.log` SHA-256 is
`5e26a1ecb301ba263af92fc8407f0786d04a002acbc672d8faf8d8d8c0a1fae4`.
Check its hash before use. Six calls cover all three entries twice.
The test compares captured RAM at $C1DF, $C200 and $C515, excluding the
CPU-owned stack, plus MPRs and the $C39F operand. It also checks the
composed bitmap setup against an independent replay from the captured
$C515 state. JP/US BIN/ISO source authentication is tested separately.
The live trace covers JP only and does not establish a general mapping
from object slots to draw gates. The private media and trace are not
included in the repository.
