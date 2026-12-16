# Display prelude camera probes

The first five $A097 calls to $A000 carry distinct inline camera arguments.
Their returned X values are stored at $2702, $2703, $2704, $2706 and $2705
in that order. The bounded adapter authenticates the instructions and
preserves the ordering. It stops before the $A0EE continuation.

The caller supplies the live RAM and performs each camera probe against the
currently mapped tile data. It owns IRQ timing and any intervening changes
to the source state. The adapter does not infer a live map or execute the
later probes.

The next bounded continuation handles the conditional stores at $A0EE,
$A103 and $A11E. It exposes the sixth, seventh and eighth camera calls
in order. The caller owns the eighth return and subsequent branch.
