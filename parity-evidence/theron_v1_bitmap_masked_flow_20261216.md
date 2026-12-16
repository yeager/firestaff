# Theron masked bitmap flow

## Source boundary

The helper executes the source path entered at $C6EC with bit zero of $9B
set, through $C5A5, the patched $C715 dispatch, $C71A, optional $CA98 and
$C721. It assumes the caller has installed the $C4xx self-modifying jump
patches for $92 (0..7), and that decimal mode is clear. CPU flags, IRQs,
bank selection, preparation of the zero-page inputs and the larger scene
iterator remain the caller's responsibility. The bus must provide stable,
non-aliasing ordinary memory and the lookup table at $A000.

$C5A5 conditionally maps the eight mask bytes through $A000 when $27 bit
zero is set. The first and second halves use the $62/$6A and $72/$7A
index groups respectively. Each byte reads VRR, ANDs the corresponding
mask, ORs the lookup byte and writes VWR. $C799 invokes the loop for
$92=0; the other supported values select unrolled code through the
patched jump table. $CA98 handles the remaining rows through the
existing partial-VDC helper. The destination low-byte additions wrap
without carrying where the source uses byte arithmetic.

## Verification

The source check verifies the regional Track 02 identity and instruction
bytes in JP and US RAW or normalized ISO files. It checks the mask
mapping, entry, loop, dispatch tables and continuation. Run
`python3 tests/test_theron_v1_bitmap_masked_flow_source.py` with
`FIRESTAFF_THERON_TRACK02_JP_RAW`, `FIRESTAFF_THERON_TRACK02_US_RAW`,
`FIRESTAFF_THERON_TRACK02_JP_ISO` or
`FIRESTAFF_THERON_TRACK02_US_ISO` pointing to the corresponding private
media. Exit 77 indicates no media was supplied. The established legacy
RAW variable names are also accepted.

The unit test exercises rows 0..7, both $27 modes and all four VDC
increments against an independent buffered VRR/VWR reference. The
optional trace test accepts a Mednafen masked-flow TSV and its matching
VRAM snapshot file as two arguments. It verifies source phase ordering,
store PCs, all 16 VWR address/word pairs, final state and masks. The
snapshot consists of 32768 host little-endian 16-bit words per flow,
recorded before the first write on x86-64. The private probe records
lookup inputs and outputs, initial VRAM and VWR commits.

A cold authentic JP run at frame 4231 produced five complete flows,
all with $92=6 and $27=0. All 80 commits matched. The private TSV
SHA-256 is `c2f6fcfe2d9e0dbe00444fed2fe4d78884efa1fdb4ad8c9a3a4e8ce6a7086b7e`
and its VRAM file SHA-256 is
`33b01c0e60369e3e3e198c6f2e1421ad7b7d1209167932810355a1750f4854ec`.
The capture is not distributed with the project. This is a bounded
transaction replay. It does not establish a live scene producer,
startup timing, other regional runtime traces or full visual parity.
