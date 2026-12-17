# Ground handler lookup bridge

This adapter connects $B104/$B13E (US $B187/$B1C1) to the bounded
$A61D lookup, $A686 finish and existing object renderer. It requires a
non-$FFFE $4B/$4C, live X below eight and nonzero X/Y combined.
The caller supplies the mapped bus, its aliasing work page, live bank
views and an immediate MPR callback. Binary mode and MPR5=$70 are
required. The caller owns CPU flags, stack and timing.

Each SCAN step executes a bounded lookup iteration. At $A686 the
bridge uses the existing early return when possible. For the source's
early $A48F return with nonzero $57/$58, zero $27BC and zero
$27B1..$27B3, it also projects the $A63C/$A2D3 repeat preparation.
The caller must bound repeated steps. An unsupported $A63F or
$A686 path yields EXTERNAL with the source PC before that continuation.

$B104 enters the existing $C1DF renderer. DRAW yields its state at
$C522. Execute its tile and row APIs, then call draw_return with the
actual return PC. CONTINUE yields $B111/$B194. Supply live Y to
continue; only $51=0 and the bounded lookup initialization are
supported. $B13E and the final $B104 lookup increment $271C and
yield the handler RTS. The caller owns its stack execution.

The optional test uses authenticated JP/US BIN/ISO source and a
controlled live type-5 record. It checks ordered mappings, both
handler continuations, repeated lookup preparation, an actual VDC
tile and the unsupported $A979 selection. It does not establish
live reachability or implement arbitrary $A61D traversal.
Set the standard private Track 02 media environment variables.
The test returns 77 without configured media.
