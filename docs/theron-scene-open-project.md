# Theron open-scan projection

The $5803 tail jump enters $5764 (US $5766). The JSR $453A/$4540
is followed by an inline $06 scratch count. The trampoline saves
$20BB downward for six bytes, preserving incoming A via $D8 and Y
via $D9 and leaving X untouched. It resumes at $5768/$576A, which
stores A at $BB. The outer RTS passes through the matching restore
routine and restores $B6..$BB. The trampoline owns stack and
self-modifying scratch effects.
$576A stores X in $BA and computes the two source words from live
$42/$43/$29/$2D/$2E. The first is (32*$42 + $43 + $07D0)
modulo 65536. The second is (64*$29 + $2D + $2E + $0BB8)
modulo 65536. The six shifts of $29 are significant.

The adapter stops before $570D. The resolve helper composes the
bounded source arithmetic and comparison with the live RAM. The caller
owns the outer scratch restore and timing. At $57C3
the source compares its returned A with the current $BB. The source
$570D arithmetic does not write $BB; the test supplies independent
values at this boundary to exercise the comparison. It returns
A+1 if A<$BB, otherwise zero. Resume open_scan with that value.
The caller owns CPU flags, stack, timing and bank mapping.

The source reader checks the complete regional media and the
$5764..$57CA instructions. The real-media test executes the source
instructions independently over all coordinate bytes and four
dimension/index variations on JP/US BIN/ISO, comparing RAM and
registers. The test starts after the save trampoline and controls the $570D boundary.
The full trampoline save/restore and its stack effects remain caller-owned.
The cold JP trace had no $5803 calls, so live execution of this
projection remains unverified.
