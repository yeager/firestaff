# Stage-two System Card poll

The bounded $40CC call path maps MPR3 through the verified System Card 3
$4AF7 routine and projects the $E063 five-slot pad poll. The caller supplies
the ordered port reads and live work RAM. The projection stops at $40D2 or
the indirect callback, preserving the callback target and source write.
It requires binary arithmetic. Stack, timing and callback execution remain
caller-owned. Runtime execution has no System Card dependency.

The test checks the original stage-two call site and the authenticated System
Card instruction spans. Controlled samples cover rising edges, held buttons,
masked slots and callback selection. The private ROM is supplied to the test
through FIRESTAFF_THERON_TEST_SYSCARD_PATH.

The normal return also projects the $40D2 input gate to $40DC, including
the branch or three NOPs. Callback returns retain their original target.
The source test checks both regional gate instruction windows.
