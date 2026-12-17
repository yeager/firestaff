# Theron open-scan projection

The $5803 tail jump enters $5764 (US $5766). The caller executes
the far trampoline with selector $06 and target $BB85, including
its bank mapping and self-modifying state. After the far return,
$576A stores X in $BA and computes the two source words from live
$42/$43/$29/$2D/$2E. The first is (32*$42 + $43 + $07D0)
modulo 65536. The second is (64*$29 + $2D + $2E + $0BB8)
modulo 65536. The six shifts of $29 are significant.

The adapter stops before $570D. The caller executes that routine
with the supplied registers and retains all live effects. At $57C3
the source compares its returned A with the current $BB. It returns
A+1 if A<$BB, otherwise zero. Resume open_scan with that value.
The caller owns CPU flags, stack, timing and bank mapping.

The source reader checks the complete regional media and the
$5764..$57CA instructions. The real-media test executes the source
instructions independently over all coordinate bytes and four
dimension/index variations on JP/US BIN/ISO, comparing RAM and
registers. The far return and $570D are controlled boundaries.
The cold JP trace had no $5803 calls, so live execution of this
projection remains unverified.
