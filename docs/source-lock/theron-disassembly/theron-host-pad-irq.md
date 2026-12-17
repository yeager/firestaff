# Theron game IRQ pad subroutine

The authenticated JP Track 02 bytes at logical $44B0–$44E6 and US
$44B6–$44EC match. The caller at JP $4346 / US $4349 uses JSR.
The subroutine writes 1, 3, 1 to $1000, performs PHA/PLA,
reads the first nibble, shifts it into $28B8, writes 0 to $1000,
performs PHA/PLA, reads the second nibble, combines and inverts
the byte, and stores it at $28B8. A result of $0F branches to
JMP $E000; otherwise RTS returns to JP $4349 / US $434C.
The routine does not restore the IRQ frame. The caller still owns
the following INC $28B7 and JSR $4701 / $4707 and later RTI.

The source reader authenticates full BIN or ISO media and checks the
regional JSR and routine. Execution requires the mapped routine and
live JSR return bytes to match, an IRQ-masked CPU with T clear,
and caller-owned stable stack mapping. Bus callbacks own actual port
values, writes and elapsed CPU cycles. Instruction totals are
projected; individual memory bus subcycles and interrupt acceptance
inside the handler are outside this helper's contract. The reset
route stops at the jump target with the JSR frame still present.

Tests exercise all 256 combinations of the two low nibbles on each
region and media format, including stack wrap, reset and rejection.

For the raster branch, JP $42C6 / US $42C9 is PLX, PLY, PLA, RTI.
The separate restore helper checks those bytes, pulls the three game
registers from caller-owned stack RAM and delegates RTI to the existing
CPU boundary. The caller must establish the actual IRQ frame and
branch provenance. Tests use an explicit synthetic stack frame, including
wraparound. No live IRQ scheduling or pad-to-RTI path is implied.

The host pad port supplies a single standard CD-machine gamepad on mapped
$1000. Selector writes control the active-low direction and button nibbles.
The host can update the held byte before each read. Other addresses delegate
to the underlying bus. Multitap and six-button pads are outside this adapter.
