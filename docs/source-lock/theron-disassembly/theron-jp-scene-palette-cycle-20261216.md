# Theron JP cold palette bank mutation

An isolated instrumented PCE Fast replay used original JP Track 02
and System Card 3, with the established cold input script. Physical
bank snapshots taken at the frame boundary after VDC rendering
match the complete initial CD data for both $74 and $76 at frame
4225. Their SHA256 values are
`5e5db980ea24b7f3061d5eb64d5706ea1d68340b49b6a66597364b44fb93c6c7`
and
`a4285b952bb66df3aa39f487a47bda397fdf8e5272547b0394aeb6d8604a0861`
respectively. This boundary is not an atomic CPU gate receipt.
At frame 4300 the snapshots differ in three $74 bytes and eleven
$76 bytes. The write trace records the $76 writes at frame 4232
from $6D:DBAE/DBB6 and $74 writes at frame 4233. The first two
$74 writes are $6E:CC56/CC5B indirect stores. The final trace
reports $CDEB, which is a branch in the original code, so its
writer instruction remains unconfirmed.

The trace hook records CPU writes through the emulator's ordinary
memory-write path. It does not establish that all possible direct
page or internal device writes were observed. Full-bank snapshots
establish equality at the sampled boundary. The BIOS load writes
were observed at $EA9C, 8192 bytes per bank, at frames 4128–4139.
No general invariant across games, inputs or later frames follows.

At $6D:DB91, PHY/PHX preserve the entry registers. DEC A / BMI
returns for A=0 or A=$81..$FF. Otherwise the source computes
Y=12*(A-1) modulo 256 and X=2*X modulo 256, maps MPR3 to
base+$0E, and copies six pairs from $DAF5,Y to $6BF7,X.
Each pair advances X by $20 and Y by two. The bounded helper
supports entry X=0..15 and distinct caller-owned mapped banks.
The source bank must reflect live MPR6, and the target must be
the mutable bank actually mapped by the source. It does not
choose entry A/X, run the caller, or schedule IRQs.

The replay's two $76 runs match equivalent inputs A=9, X=11
and A=13, X=15 using the original source bytes. Because the
index calculation wraps, A=73 and A=77 give the same indices.
The write trace alone cannot distinguish these entries.
The optional `FIRESTAFF_THERON_PALETTE_CYCLE_TRACE` test input
is the private write trace in the format frame, bank, offset,
value, logical PC, physical PC. The test checks ordered writes
against the source-derived projection. The test accepts original JP
media through `FIRESTAFF_THERON_TRACK02_JP_RAW` and
`FIRESTAFF_THERON_TRACK02_JP_ISO`.
