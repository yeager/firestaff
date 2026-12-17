# Theron bitmap loop

The cold JP stack at $C6C3 and $C721 contains $C524, the saved
row destination and $C1F3. This identifies the $C522 call to $C618
inside $C515, with $C1F1 as the caller. $C618 falls through from
$C6C1 into $C6C3. The $CC9B/$CD0A path is a separate entry.

The loop adapter runs $C515 setup once and executes one tile per step.
When $C525 exhausts the column count it invokes the existing $C529
trampoline and resumes at $C52E. The $C721 return leaves A equal to
the new $21. For a nonempty tile, the final high-byte lookup loads
Y from $7A,X at X=7, hence $81. For an empty tile, $C612 advances
Y and stores it in $20 before jumping to $C721. $C525/$C527
preserve A and Y. These values feed the existing callback owner.

The source reader authenticates regional media through the bitmap and
row callback readers. The live loop checks $C515..$C546, including
the regional trampoline address. The caller supplies live memory,
MPR callbacks and VDC state. IRQ timing and CPU flags remain caller-owned.
Unsupported downstream callback targets may fail after tile effects.

Controlled JP/US BIN/ISO tests exercise empty and nonempty tiles through
the callback and row completion. The existing scene bitmap trace test
separately compares source RAM and mappings against a cold JP capture.
The separate bitmap loop trace verification documents the corrected
CPU-local $C529 capture and its limits.
