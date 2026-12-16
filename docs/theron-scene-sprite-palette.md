# Theron sprite palette scheduling

The authenticated JP $6D:D610 and US $6D:D610 routines copy 32 bytes from
mapped $6BF7 to $28BC, clear $28BE/$28BF and queue 32 colors at $100.
The upper 32 scratch bytes remain live and are included in the first
32-color IRQ transfer. The routine waits at $4526 (US $452C), then $D637
uses TAI $411D,$28BC,$0020 to repeat the live pair from $411D/$411E.
It changes the destination low byte to $20 and the count to 16. After
the second wait it increments $2926.

Call begin at the source entry with the caller-owned live bank and scratch.
The boot profile retains the authenticated routine receipt for the active
regional media. Its presence does not establish that the scene called it.
Use the existing IRQ palette flush when the source IRQ actually runs.
Resume after each observed wait return, supplying the current MPR2 pair
for the first continuation. A busy or skipped IRQ need not flush the queue.
The caller owns wait timing, IRQ dispatch, bank mapping and scratch lifetime.
The helper preserves the queue fields which the continuation leaves untouched.
It does not emulate CPU cycles or establish that a scene reached this routine.

The optional JP capture recorded the first scratch transfer in frame 4227,
the second in 4228, and VCE data writes at $4372 in 4228 and 4229.
Background transfers follow at 4230 and 4231. The trace verifier checks
the two 16-word scratch transfers against the corresponding VCE writes and
reconstructs the full 512-word palette through frame 4232, matching the
cold snapshot. It does not establish the provenance of the untouched scratch
tail or model earlier BIOS palette fades.

Build the C test with the existing Theron library and this source file.
Set the appropriate Track 02 BIN or ISO environment variables to test
authenticated regional code. The optional capture verifier runs with
`FIRESTAFF_THERON_SPRITE_PALETTE_CAPTURE` pointing to a private directory
containing `palette-ram`, `vce-schedule` and `vdc.before.palette`.
No game data or capture is distributed. Missing fixtures exit 77.
