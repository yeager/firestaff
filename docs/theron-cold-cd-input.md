# Cold CD input transfer

The source projection continues at $EC51 after $E900 returns.
When the returned status is $C8, it calls $EA79 and polls the
live CD status. The data-in path reads $1808 and stores through
($FA),Y, decrementing $F8/$F9 and advancing $FB on page wrap.
The caller owns clock advancement, IRQ arbitration and device
progression. The helper stops before $EC5C (data-out) or $EC5F
(status handling). It does not supply bytes or complete the service.

The private System Card 3 windows are checked by
`scripts/verify_theron_syscard_cd_input.py`. Supply the original
image explicitly or through `FIRESTAFF_THERON_SYSCARD3_RAW`.
The native runtime requires no firmware.

The test uses scripted port reads to verify ordering, byte count,
page behavior and the alternate status branch. Real device
progression remains the caller's responsibility.
