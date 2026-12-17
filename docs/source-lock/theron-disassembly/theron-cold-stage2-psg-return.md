# Stage-two PSG return

The preceding source projection reaches $C019 through $FE2A with
bank $02 in MPR6. The System Card 3 reference has MD5
ff1a674273fe3540ccef576376407d1d (headered) and
38179df8f4ac870017db21ebcbf53114 (body).

The authentic JP cold trace at frame 200 observed $E7=$80 at $C019,
$C01B, $C020, $C022, $C024, $C026 and $C029. The negative flag
branches around JSR $C221. The code reloads $E7, masks bit 0 and
writes zero to $0C01 when clear. RTS returns to $FE22. The
dispatcher restores MPR6, Y and X from the live stack, then
returns to $401B. The mapped I/O owner handles the $0C01 write.

The adapter also follows the bit-0-set branch and stops before
$C01D if $E7 is nonnegative. It does not initialize the PSG driver
or execute $C221. The caller owns clock advancement, interrupts
and device timing. The test composes the prior dispatcher and
this continuation using authentic regional game media and explicit
test-owned RAM. It covers both bit-0 outcomes, unsupported
initialization and a failed I/O write.
