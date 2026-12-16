# Theron scene input dispatch

The bounded projection enters after the direction gate at JP $D353 / US
$D361. Input bit $40 selects $CA before bit $10 selects $C9. Without
those bits, $80 decrements $290E before $20 can increment it. The
direction branch copies $290E to $CB and either requests the turn check
or selects $C7/$C8 by the sign of $CB. With neither direction bit set,
the source calls the current-direction check.

$FF requests the current-direction check, zero enters the idle branch,
and other values store $290D. Mode 5 also clears the regional sprite Y
byte before entering search. The source reader checks the complete
regional instruction span through the search call. The caller owns
the preceding gate, subsequent current/turn checks, and live RAM.

The projection stops at the indicated calls. It does not establish that
an arbitrary input reaches the gate, that the selected mode is supported
by the banked direction reader, or that movement succeeds.
