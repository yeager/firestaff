# Theron turn validation boundary

The source window at JP $D388 / US $D396 copies $290E to $CB
and checks $290D. Zero skips the check. Nonzero calls JP $D4EC /
US $D4FA. A negative return branches to $D372 / $D380, and
a nonzero nonnegative return branches to $D419 / $D427. Zero
restores $290E from $2910. The earlier $CB value remains the
selector unless the caller-owned check itself changed it.

At $D3A1 / $D3AF the sign of $CB selects $C7 or $C8. The
common comparison at $D367 / $D375 routes $FF to $D3BC /
$D3CA, zero to $D41A / $D428 and other values to $D3AB /
$D3B9. Mode-specific processing begins at the last destination
and is outside this helper.

The caller supplies the post-check state and the source check's
N/Z outcome. The helper does not run $D4EC, retry the turn, or
commit movement. The previous observed UP trace stops before
this path. Tests authenticate both regional BIN and ISO windows
and cover selector priority, check outcomes and byte boundaries.
