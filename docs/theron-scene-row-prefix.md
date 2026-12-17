# Theron direct row prefix

The $CC9B entry maps $9F to MPR3/4, clears $9B and examines $9D.
The first mask record is read from the live ($A0),$20 stream. Shared
records temporarily remap MPR3 and $A0/$A1. $CC38 resolves an inline or
banked source, patches $CCEE/$CCEF and transfers eight bytes to
$2082–$2089. $CCED is TII $A000,$2082,$0008 after patching its source.
The bytes at $CCF1 are operands of TII; they do not form a JSR.
The next instruction at $CCF4 increments $9B. $C570 advances the cursor,
and the shared pointer is restored before yielding $CD0A.

The result's staged flag and source identify the TII when taken. NEXT
also covers a zero $9D or a mask suppressed by its control bits. EMPTY
yields $CC90, whose source $CBF9 A=1 call and $C721 continuation remain
caller-owned.

MPR6=$69, binary arithmetic, writable source operands and an immediately
updating MPR callback are required. The CPU stack, flags, timing and
subsequent $CD0A rendering remain caller-owned. This prefix stages data
in work RAM and performs no VDC writes. The source reader checks the
regional instruction bytes. Tests use authenticated JP/US BIN/ISO streams
and controlled shared, empty and skipped records.
