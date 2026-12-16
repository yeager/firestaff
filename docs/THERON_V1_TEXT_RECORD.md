# Theron packed text record source

Bank $68 $5353 tests bit 0 of byte 2 of the record at $3A.
$535A reads bytes 2 and 3, clears the low three bits and shifts the
16-bit value right by three. Bank $6D $DAA6..DAB3 adds $71D8 to that value.
The helper returns the logical address and bit 0. The caller owns record
lookup, bank mapping and string decoding. In this path the source maps
relative bank $0D before copying bytes from the logical address at $DABB.

The cold JP trace at frame 4232 enters $DA6D with handle $0800. $512A
selects type 2 using the handle index. The resulting record pointer is
$0C:$774F, mapped to physical bank $74 in this capture. Its first four
bytes are FE FF 00 00, so the selected string address is $71D8 in the
mapped source bank $75. The copied bytes begin with THERON and the
encoded fields described in THERON_V1_SCENE_BOUNDS.md.

The subsequent $D5A1 store writes $00AF. At frame 4235 $DA22 uses
handle $CC02 and the same bounds. The two handles differ. This capture
does not establish that the text record derives from the live map or
the selected champion. The helper does not establish either relationship.
The source also compares $2E1C for a later outline color. The meaning of
that byte requires separate evidence.

Set FIRESTAFF_THERON_TRACK02_JP_RAW for the private JP raw track.
Absent media returns 77. Optional FIRESTAFF_THERON_V1_TEXT_RECORD_FLOW
selects the private trace with SHA-256
`19e376868a4fe5fa4407fd370f636efd0c62a0323304af8074222730cbc3643f`.
The verifier checks source windows and the ordered, distinct-handle
observations. Keep original media and traces private.
