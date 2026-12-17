# Cold CD completion

The $EC5C data-out path drains the live $1808 port through $EB5E.
The $EC5F path calls $E9C5 and the $E9DC completion handshake.
The helper follows the source polling, interrupt-mask register
operations, stack frames and RTS to the game or CD_EXEC caller.
The caller owns clock advancement, IRQ arbitration and device progression.

The helper stops before $E9CA error recovery, $EC66 error handling
or $EC73 further reading. These paths require additional BIOS
support. A successful return is reported after the source RTS.

The tests use scripted port values to exercise successful completion,
data-out draining and an error boundary. They do not establish an
end-to-end CD transaction. The original System Card 3 windows are
verified by `scripts/verify_theron_syscard_cd_finish.py` using an
explicit path or `FIRESTAFF_THERON_SYSCARD3_RAW`.
