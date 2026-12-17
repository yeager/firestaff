# Cold CD handshake

The source projection covers the $E933/$E985 calls to $EA27 and the
$E98A status handling through the return from $E900. The firmware
windows are verified by `scripts/verify_theron_syscard_cd_handshake.py`.
Supply the original System Card 3 image explicitly or through
`FIRESTAFF_THERON_SYSCARD3_RAW`. The runtime requires no firmware.

The helper executes one instruction per step on the live mapped bus.
It validates the cold caller frames, pushes and restores source return
addresses, and reads or writes the CD ports through the bus. The
caller owns elapsed clocks, interrupt arbitration and device progression.

A boundary at $E936 or $E95E resumes the selection helper. The helper
executes the $E988 branch before yielding $E95E. A boundary at $EC51
leaves the next instruction of the caller unexecuted. The caller must
handle that continuation and the eventual CD data transfer.

The tests use scripted port values to exercise branch and IO ordering.
They do not establish a completed CD transaction.
