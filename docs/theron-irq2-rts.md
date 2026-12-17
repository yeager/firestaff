# IRQ2 clear-path return

System Card $E866 contains RTS. The $E73C BSR pushes $E73D, so
the matching return resumes at $E73E (PLY, PLX, PLA, RTI).
The bounded helper validates the stacked return address and projects
only RTS. The stack page and subsequent restore/interrupt return remain
caller-owned. It does not assert that a particular live IRQ takes this
branch. The source test requires the original System Card ROM through
FIRESTAFF_THERON_TEST_SYSCARD_PATH.
