# Cold CD command selection

The System Card 3 windows at $E913–$E943 and $E944–$E989 are
verified by `scripts/verify_theron_syscard_cd_select.py` against the
original firmware. Supply the firmware path explicitly or set
`FIRESTAFF_THERON_SYSCARD3_RAW`. The runtime requires no firmware.

The selection step executes the source delay loops, register operations
and status tests one instruction at a time. It uses the live mapped bus
for CD port accesses and preserves the cold caller frames. The caller
owns clock advancement, interrupt arbitration and device progression.
The $E908 boundary returns to the preceding hardware prefix. The
$E933 and $E985 boundaries precede the JSR to $EA27. The $E98A
boundary precedes further status-dependent processing.

The tests use scripted port values to exercise branch and IO ordering.
They do not establish a completed CD transaction. The caller must handle
the remaining hardware paths and service returns.
