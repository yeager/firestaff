# IRQ2 register restore and return

The System Card 3.0 clear path returns to $E73E, whose bytes
$7A $FA $68 $40 execute PLY, PLX, PLA and RTI. The mapped stack
above SP contains Y, X, A, P, PC low and PC high in that order.
RTI restores P and loads PC without an increment. The intermediate
N/Z effects of the pulls are superseded by the restored P.

The helper requires a live caller-owned stack frame and a clear T flag
at entry, matching the prefix's supported CPU state. It does not create
an IRQ frame, validate its provenance, schedule interrupts or execute
the resumed PC. It does not imply the hardware-work paths return through
this fragment. The optional source check requires the original ROM via
FIRESTAFF_THERON_TEST_SYSCARD_PATH.
