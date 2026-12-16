# Bitmap lookup banks and buffer producers

The $C957/$C96D upload reads $2062–$2081 through a table at CPU
$A000–$A0FF. In the bounded cold JP capture, MPR5 was $69 or $71
for the sampled lookup reads. The $69 table is the identity mapping
and $71 reverses each byte's bits. All sampled reads matched the
corresponding original payload byte. The original JP and US tables
are checked by the optional media verifier.

The banked helper uses the original retained tables and accepts MPR5 explicitly. It rejects other banks.
The observed banks do not establish that other banks cannot be used.
The caller still owns the live MPR state and source bytes. The helper
does not reconstruct tile placement or schedule VDC writes.

The $C672/$C685/$C698/$C6AB instructions are TII transfers of eight
bytes each to $2062/$206A/$2072/$207A. Their source operands are
modified before execution and must be obtained from live state.
Other observed writers include $B9C5, which transfers 32 bytes
from the alternating VDC read ports into $2062, followed by the
masked plane stores at $BA21/$BA2C/$BA37/$BA42. The cold trace
also contains other writers, so the four TII transfers and VRR path
do not establish exclusive buffer ownership.

The isolated JP probe logged CPU reads at $C959/$C961/$C96F/$C977
with logical and physical addresses, values and all eight MPRs.
The bounded log reached its 65,536-row cap, including 20 $B9C5
rows. The other 65,516 reads matched the original physical bytes
using the JP projection physical minus $4E800. This establishes
the sampled mapping only. The independent writer log reached its
1,048,576-row cap and is incomplete. Raw captures remain private.

Run the optional source verifier with
`FIRESTAFF_THERON_TRACK02_JP_RAW` and/or
`FIRESTAFF_THERON_TRACK02_RAW` pointing at private original BINs.
Without either file it exits with status 77.

The native VDC bridge emits the decoded words through the CPU port
transport. The direct path sets MAWR and selects VWR. The banked
path requires an existing VWR selection and destination. CR controls
the address increment. Live source-buffer ownership and call timing
remain unbound.

The live lookup-half adapter reads each index and its mapped $A000
byte in source order, then writes the corresponding VDC port. It
requires VWR already selected and leaves address and timing ownership
to the caller. The retained-table adapter uses the original bank bytes.
