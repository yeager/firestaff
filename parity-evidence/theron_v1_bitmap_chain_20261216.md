# Theron bitmap calling convention and setup

## Source boundary

$B920 saves $20A7..$20BB, calls $5981/$5983, and reads five inline
bytes following the caller's JSR. The bytes supply $B7 (flags), $BB
(column), $BA (row), $B9 (width) and $B8 (height). Zero width branches
to $B985 before storing $B9; zero height branches before storing $B8.
For nonzero dimensions the source calls $B8C3 and $B8DF, then reaches
$B948. The helper performs the first row setup and leaves the caller
at the $B959 tile boundary.

$5981/$5983 uses the JSR stack return addresses to set $03/$04 to
the internal continuation, save the previous $01/$02 on the stack,
and set $01/$02 to the outer JSR return address. The caller supplies
that raw outer return address to the helper. At $B985 the source
restores the saved scratch, loads A=$06 and jumps to $59A3/$59A5.
That routine adds six to $01/$02, writes the continuation to $03/$04,
restores the previous $01/$02 and jumps through $2003. The helper
returns the continuation PC and A. It keeps the saved pointer in
caller-owned state in place of the CPU stack.

The caller owns CPU stack execution, interrupt timing, MPR mapping,
binary arithmetic and the live bus. Record, table and scratch memory
must be ordinary, non-failing memory with separate source and scratch.
The caller must finish the chain at $B985, after an empty record or
the iterator's DONE action. This helper does not execute tile draws.

## Verification

Run `python3 tests/test_theron_v1_bitmap_chain_source.py` with
`FIRESTAFF_THERON_TRACK02_JP_RAW`, `FIRESTAFF_THERON_TRACK02_US_RAW`,
`FIRESTAFF_THERON_TRACK02_JP_ISO` or
`FIRESTAFF_THERON_TRACK02_US_ISO` set. Exit 77 means no media was
provided. The legacy RAW variable names are also accepted. This
checks the regional entry, trampoline and inline record instructions.

The native unit test covers both regions, empty dimensions, pointer
carry, scratch restore and invalid arguments. The optional trace test
takes a compatible Mednafen chain TSV and the authenticated JP Track
02 RAW file, in that order. Run the source test to authenticate the
media first. The trace checker reads the original table at the
observed MPR2=$68 projection and checks source event order, setup
outputs, stack offsets, restored scratch and continuation PC.
It leaves tile execution to the separately verified iterator.

The private cold JP capture contains 12 complete nonempty calls.
Its SHA-256 is
`1bdb7b67c98002781d8a54c968845579218cbb2adfb2f2b8d54d5d828663c3bb`.
The capture is not distributed. Empty records and US runtime execution
are covered by unit/source checks only. Caller selection and full
scene rendering remain outside this boundary.
