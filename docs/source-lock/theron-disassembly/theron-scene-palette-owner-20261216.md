# Theron scene palette ownership

The regional Track 02 source spans are authenticated by the optional
`test_theron_v1_scene_palette_owner_disassembly.py` verifier. Its input
variables are `FIRESTAFF_THERON_TRACK02_JP_RAW` and
`FIRESTAFF_THERON_TRACK02_RAW`. The C test also accepts the corresponding
authenticated ISO representation. No media is distributed with this code.

## Background

JP $6D:D9B5 and US $6D:D9F0 clear $D3 and call the regional $44E7/$44ED
mapper with A=$0E. The mapper at $68 adds $00 to A and executes TAM #$08
through its common entry at $4159. MPR3 consequently selects $00+$0E
with byte arithmetic. The routine copies 32 bytes each from $6BF7 and
$6C57 to $28BC and $28DC. It replaces $28EC/$28ED with $82/$00,
schedules $28BC to VCE address $010 for $20 words and calls $4526.
After the wait it replaces $28CE/$28CF with $82/$00, changes the queue
destination low byte to $30 and count to $10, and calls $4526 again.
The first queue may have been serviced or changed by the caller's IRQ
scheduler. The continuation therefore preserves the live source and
destination high byte. The host must schedule the waits and IRQ work.
No elapsed time or successful flush is implied by a continuation.

## Base palette

JP $6A:C1D1 and US $6A:C1D1 map $00+$0C and test the byte at
$693D+X (US $6911+X), with X loaded from $29. The zero branch
clears the regional selector and calls $6D:D9FF (US $6D:DA3A).
The copy routine maps $00+$0E, indexes six 16-bit addresses and
copies 32 bytes to $28BC, incrementing the counter. The nonzero
branch at $C1E4 remains caller-owned. At $6A:C26C the separate
selection path clamps signed-negative Y to zero and Y>=9 to eight,
reads the live $C283,Y table, and stores the selector before the
same copy. The initial table contains 5,4,4,3,2,2,1,1,0.

The bank views must be supplied by the caller at the actual mapped
boundary. The JP cold CD-RAM join establishes initial source bytes
for bank $76, not the current contents of mutable RAM. The US
instruction evidence establishes code semantics, and does not
establish a live US bank assignment. The helper does not establish
the producer of $29/Y, invoke the far-call stack machinery, choose
the nonzero continuation, or deliver IRQs. The caller owns MPR6
during far calls and the actual live mapping and scratch state.
