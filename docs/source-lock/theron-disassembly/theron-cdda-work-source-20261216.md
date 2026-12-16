# CDDA poll work-byte transitions

At JP $4053, STZ clears the byte at $28B7. The eligible IRQ path
increments it at $4349 (US $434C). At $410A, the main loop loads that
byte and compares it with $2FFC (US $2FFD). If it is at least the
limit, SMB0 sets bit 0 of zero-page $3D. BBR0 at $4114 branches away
from the CDDA poll when the bit is clear. A previously set bit remains
set even when the comparison is below the limit.

At $40DC, STZ clears the entire $3D byte. The preceding $45DD (US
$45E3) inline-call mechanism adjusts the return address by two bytes,
so execution resumes after its inline word at $40DC. The helper
applies these transitions to caller-owned storage at the corresponding
execution points. It does not own the shared zero-page byte.

A bounded cold JP writer trace observed $4112 writing 00→01 221
times and $40DC writing 01→00 220 times, plus one initial 00→00
at $40DC. It also observed other mapped code writing $3D, including
$5194 writing 00→00 3,260 times. The trace is one replay and does
not establish exclusive ownership or all possible writers.

The optional verifier checks the JP/US Track 02 identity and the
clear, counter, inline-call and compare instructions. Set
FIRESTAFF_THERON_TRACK02_JP_RAW and/or FIRESTAFF_THERON_TRACK02_RAW
to private original BINs. It exits 77 when neither is staged.
