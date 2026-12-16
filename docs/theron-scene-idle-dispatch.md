# Theron scene idle dispatch

The $D41A/$D428 branch follows the input dispatch's zero result.
When $DB is zero it clears $290D and $2920, clamps sprite X to at
least $2E and conditionally resets the packed sprite flags and Y.
When $DB is nonzero it selects a mode and unconditionally jumps to
$D479/$D487, even for a selected zero or $FF.

The nonzero path uses sprite Y and its packed bit 0 for the direct
$0D/$0E selection. Otherwise it calls $D588/$D596 with X=$18.
This entry reads 26 bytes at $D5A7/$D5B5, including adjacent source
bytes beyond the 14-byte table used by the separate $0C entry.
The lookup may consult the live visibility byte. The authenticated
reader verifies the regional instructions and all 26 lookup bytes.

The helper models the listed RAM effects and the next call boundary.
It leaves CPU register/flag results and the search itself to the caller.
It does not establish that the live game reaches this branch.
