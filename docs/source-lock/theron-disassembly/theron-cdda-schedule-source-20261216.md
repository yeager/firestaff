# CDDA scheduling gates

The JP IRQ path at $42BF–$42DF (US +3) reads VDC status at $0000.
If bit 2 is set, it restores the saved registers and returns.
Otherwise it saves two MPRs and decrements each nonzero CDDA delay.
The later $08 check occurs after these decrements.

The JP and US main-loop branch at $4114 tests bit 0 of zero-page $3D.
A clear bit branches away from the adjacent CDDA poll call. The
scheduler wrapper exposes these two gates and delegates the actual
poll to the existing sequence model. It does not choose frame rates,
read VDC status, emulate interrupt nesting or establish when game code
sets $3D. The caller owns the status read and the live flag.

The native CDDA runtime adapter combines the source sequence, these gates
and the SDL transport. It applies emitted commands in source order and
reports how many completed if transport fails. The sequence is committed
after a successful batch. Earlier transport effects can remain after a
failed batch. The caller supplies verified media and schedules pumping,
interrupts, game events and fade gain updates.

The optional verifier checks both original Track 02 identities and
the IRQ and poll instructions. Set FIRESTAFF_THERON_TRACK02_JP_RAW
and/or FIRESTAFF_THERON_TRACK02_RAW to private BIN paths. With neither
file staged it exits 77.
