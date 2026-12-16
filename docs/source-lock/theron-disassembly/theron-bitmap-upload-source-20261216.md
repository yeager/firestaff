# Bitmap upload source projection

The $B9FC TIA transfers 32 consecutive bytes from $2062 to alternating
VDC ports $0002/$0003. Its preceding instructions select MAWR, copy the
destination address from $20B4, and select VWR. The direct helper returns
the resulting 16 little-endian words in port order.

The $C957 and $C96D loops each index two groups of eight bytes at $62.
Each byte indexes the table at CPU $A000, and the resulting bytes are
written to VDC ports $0002/$0003. The lookup helper takes the table from
its caller and returns the 16 words in write order. The caller must
establish the active MPR mapping, VDC register, address and increment.

The source verifier checks the complete instruction spans against
authenticated JP and US Track 02 identities. Offsets in the MODE1 user
payload are $931F0/$93A73 for the direct routine and $84157/$84957 for
the first lookup loop, respectively. A bit-reversal table occurs at JP
payload $93800, but the live $A000 mapping at the lookup loop has not
been established. The helper therefore makes no assumption about the
table contents. These functions do not establish pixel layout, the
source buffer's ownership, viewport placement, or frame timing.

Run the optional verifier with
`FIRESTAFF_THERON_TRACK02_JP_RAW` and/or
`FIRESTAFF_THERON_TRACK02_RAW` pointing at private original BINs.
Without either file it exits with status 77.
