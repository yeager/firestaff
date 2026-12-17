# Source ground handlers

The regional source reader checks the original Track 02 bytes for the
straight, conditional and clear handlers. The handler adapter enters the
existing object renderer for each selected call and resumes at its expected
source continuation. The clear handler writes zero to $2047. Conditional
calls preserve the order of the source instructions.

The caller supplies the live bus, MPR mapping and binary arithmetic mode,
executes tile and row continuations, and owns the CPU stack and timing.
Other ground handlers remain unsupported. The focused test exercises JP and
US BIN/ISO source bytes and observes VDC writes using controlled bounds.

The extended entry admits $B104/$B13E (US $B187/$B1C1) when the
live $4B/$4C handle is $FFFE. It projects the immediate $A61D
return, including $57/$58, $52 and $03/$04. $B13E increments
$271C and returns. $B104 enters the existing $C1DF renderer;
after its return, CONTINUE identifies the $B111/$B194 boundary.
The caller supplies live Y to continue_b104. Only $51=0 and the
second $FFFE lookup are admitted. The $5917 cleanup and the JP
$AD47 store are applied, followed by the second lookup and counter
increment. US $AD58 returns without the JP $271F store.

Non-sentinel list traversal and nonzero $51 are unsupported. The
caller owns CPU registers on return, stack, timing, and any
intervening execution. Tests check authenticated regional code,
controlled sentinel and rejection paths, scratch and counter
effects. They do not establish that the sentinel route is live
for every selected handler.
