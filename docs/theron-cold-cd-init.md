# Cold CD_READ initialization

The source step runs $E009/$EC05 through the JSR at $EC13.
It saves the live $F8–$FF bytes through $F309, clears the command
workspace through $F0EE, sets command $08 and leaves the CPU at
$F104 with the source call frame. Both direct and nested CD_EXEC
caller frames are supported. The same initialization can restart
at $EC0B after the recovery path restores the saved arguments.

The caller owns clocks, interrupt arbitration and bus progression.
The test checks the direct and nested frames, saved arguments and
cleared workspace. The firmware source windows are verified by
`scripts/verify_theron_syscard_cd_init.py` using an explicit path
or `FIRESTAFF_THERON_SYSCARD3_RAW`.
