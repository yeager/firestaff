# Theron scene object draw boundaries

The $C1DF entry calls the regional $5981/$5983 helper. It saves the
previous $01/$02 pointer, installs the caller's JSR return address in
$01/$02, and loads the first two inline bytes into X and Y. The indirect
jump resumes at $C1E2. The caller owns the stack and executes $C39E.

The actual accumulator returned by $C39E selects the branch at $C1E5.
A nonzero value copies four bytes from $2090 to $2897 and calls $C515
with MPR5 saved. The caller owns $C515. Both paths finish through the
regional $5917/$5919 and $59A3/$59A5 routines, clearing the clipping
shadows, advancing the inline pointer by live $272B, and restoring
the saved pointer. CPU flags and stack timing remain caller-owned.

The source reader checks the entry and both helper regions against
authenticated JP/US BIN or ISO media. The test exercises branch and
pointer boundaries with controlled RAM. It does not execute $C39E,
$C515 or the game IRQ scheduler.
