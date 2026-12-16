# Theron live startup clock ownership

The accepted IRQ path increments $28B7 after the joypad call at JP
$4349 / US $434C. A VDC status with bit 2 set returns before this
increment. The split IRQ projection leaves display and joypad work to
the caller between route and finish.

The startup seed reads $28B7 at JP $464A/$4653 or US $4650/$4659.
The low RNG byte is written between the reads. The second addition
uses the carry from the first addition. The startup wait at JP
$4526 / US $452C compares the initial timer read against subsequent
reads. On return, $4053 clears the timer in both regions. Interrupts
can occur between the seed reads and between the wait return and clear.

The bounded clock composes these source events with the existing IRQ
and RNG projections. Its caller owns actual interrupt delivery, VDC
status, display and joypad work, and further RNG consumers. The
caller must supply the live initial bytes and enter at the indicated
source boundaries. No frame rate or host timer is implied. The normal
startup branch reaches the wait after the $267C sign check; the
alternate branch returns earlier.

The original instruction spans are checked by
`tests/test_theron_v1_startup_timer_disassembly.py` and
`tests/test_theron_v1_cdda_irq_disassembly.py`. The clock test exercises
all first samples and byte-sized interrupt counts, including wrap,
skipped IRQs and an IRQ between wait completion and clear.
