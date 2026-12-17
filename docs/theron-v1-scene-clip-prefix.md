# Theron scene object clipping prefix

The source-selected object entries call $C1DF. That routine obtains the inline
pointer and calls $C39E. The latter starts with a 32-byte TAI from the live
operand at $C39F to $2062, followed by JSR $C200. The preparation helper
performs the transfer in bus order and stops before $C200.

After $C200 returns, $C3A8 reads ($A0),Y, records the descriptor and advances
Y. The five BBR instructions count the low five descriptor bits with a
two-byte increment, followed by two decrements. $C2BF reverses the endpoints
when bit zero of $27 is set. The first clipping decision uses $2722/$2723,
$271E and $90. It either returns A=0 through $C3F3 or stores $90 and
continues at JSR $C2D2. The helper requires binary arithmetic, live mapped
memory and the actual Y at $C3A8. Bus callbacks must provide ordered,
non-failing accesses. The source loader authenticates JP and US BIN and ISO
and checks the corresponding instruction bytes.

The optional FIRESTAFF_THERON_CLIP_PREFIX_TRACE test replays the bounded
cold JP observations from a private instrumented PCE Fast capture. Its SHA-256
is c487985bd6835469e6d6ccb9a9d8de145f2620cf30528bc6817a56d92d4f44ae.
The 12 complete observations cover $C3A8, $C3D1, $C3F6 and $C1E5.
The test compares the resulting scratch bytes and A/X/Y at the first clipping
boundary. All observed samples take the non-reversed, non-rejected path.
Other branches are tested with synthetic state against the instructions.

The caller still owns $C200 descriptor decoding, $C2D2 and subsequent clipping,
the $C39E result, and $C1DF's $C515 draw and return. This prefix alone cannot
draw an object. CPU flags, stack, IRQ timing and bank mapping remain
caller-owned. No emulator or capture is used by the runtime helper.
