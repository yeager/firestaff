# Theron JP cold draw shadows

At $68:4195..419A the startup writes $FF to $2E39. At
$6E:D4AE..D4B4 the allocator loads X from $BB and clears
$2957,X and $2CFB,X. It does not clear the remaining entries
at this point. $6B:C807 commits $BB to $2E39, then calls
$C710 and $C81E/$C85D. The $C87E loop reads the $2CFB entry
at index $BB+4*row and stops at zero.

An isolated authentic JP cold replay recorded $C807 at frame 4234,
with $BB=0 and $2E39=$FF. The $2957 and $2CFB entries were zero.
At $C814 the previous stage was zero. At $C87E on frame 4235
the row array was still zero. This supports projecting the earlier
stage-0 clear for this cold path. The replay does not establish
later stage behavior or arbitrary startup memory contents.

The caller applies the stage clear at $D4B0, then supplies the live mode
and selected stage at $C807. It supplies other shadow bytes and neighbor flags, and owns
the gate, VDC and frame timing. The bridge invokes the existing
$C807 draw. It does not publish a frame. The standalone test verifies
source bytes using the exact JP BIN or ISO and substitutes a draw
callback to check dispatch. The separate draw test covers real VDC work.
