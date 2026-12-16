# CDDA IRQ work and frame transitions

The IRQ checks VDC status bit 2 at JP $42BF (US $42C2). When clear,
the existing CDDA IRQ gate decrements the nonzero delays. At $42E0
(US $42E3), a nonzero $08 jumps to $4346 (US $4349), bypassing
display work. A zero value enters display work. Both paths reach the
joypad call and then increment $28B7 at $4349 (US $434C).

The split helper represents these source boundaries. The caller performs
the selected work and joypad call between route and finish. The frame
byte wraps at 256. Each active IRQ needs its own context. The caller owns
VDC reads, interrupts, display work and all other source state.

In one bounded cold JP replay, 3,574 sampled status reads had bit 2
clear. Each was followed by the expected delay decrements and one frame
increment. The $08 check was zero 1,568 times and nonzero 2,006 times.
The fade delay was zero throughout this sample. Raster suppression and
nonzero fade behavior are covered by source decoding and unit tests.
The private probe did not capture the old $28B7 byte directly; the
increment sequence was checked between writes and resets.

Set FIRESTAFF_THERON_TRACK02_JP_RAW and/or FIRESTAFF_THERON_TRACK02_RAW
to private original BINs to verify the instruction paths. The verifier
returns 77 when neither is staged.
