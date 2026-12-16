# Theron main presentation continuation

At JP $4DBD / US $4DBC, the source reads $2E08 / $2E09. A nonzero
value is cleared. The mapper at $44FB / $4501 writes MPR5 from
$00 + 8. The caller stores $0A to $07, then calls $BA4A / $BACD
with A=$08. Its inline record at $4DD3 / $4DD2 ends at $FF.
The $B8C3 / $B946 helper indexes the $4842 / $4848 surface table
with $07 times eight, selecting entry 10. The outline returns to
the RTS following the inline list. The bounded implementation uses
the existing VDC outline writer and an authenticated surface table.

With a zero flag the source saves zero on the stack, maps MPR6 using
$00 + 1 and calls $4B7F / $4B85. After its balanced return, PLA
restores zero, so the branch is not taken and $C1DF is called.
The retained four bytes at $4DE8 / $4DE7 are only the inline prefix.
The banked routine uses stack-based input and can consume further
bytes. Its execution and continuation remain caller-owned.

The reader verifies the complete original Track 02 identity.
The focused C test requires private JP/US media through
`FIRESTAFF_THERON_TRACK02_JP_RAW` and
`FIRESTAFF_THERON_TRACK02_RAW`. The optional disassembly verifier
checks the caller, mapper, outline and surface helper spans.
No cold runtime trace establishes which flag branch occurs in
live gameplay. The caller owns live mapper shadows, the source
surface table, external calls and subsequent main-loop work.
