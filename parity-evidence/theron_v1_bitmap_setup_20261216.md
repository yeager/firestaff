# Theron bitmap setup

## Source boundary

$B8C3 shifts $07 left three times into $B6, reads the low table byte
at JP $4842 / US $4848 plus that index, then shifts it into $B3:$B2
with four ASL/ROL pairs. $B8DF reads the origin at JP $4844 / US
$484A plus $B6, adds the delta $BA >> 3 times, copies $AA/$AB to
$B4/$B5, and adds $10 to $B4/$B5 $BB >> 3 times. When that last
count is nonzero it copies $B4/$B5 back to $AA/$AB. Both paths finish
by masking $BA and $BB to three bits.

The final $AA/$AB includes the column adjustment. This differs from
the intermediate row origin at $B8F8. The existing destination
projection exposes that intermediate origin separately.

The two routines can be called independently. $BA/$BB may be populated
by the caller between them. The composed helper is suitable when the
inputs are already present. The caller owns MPR mapping, source
selection and CPU flags. The bus must provide ordinary non-failing
memory, with the table separate from modified scratch. Binary ADC is
required. No MPR changes occur in these routines.

## Verification

Run `python3 tests/test_theron_v1_bitmap_setup_source.py` with
`FIRESTAFF_THERON_TRACK02_JP_RAW`, `FIRESTAFF_THERON_TRACK02_US_RAW`,
`FIRESTAFF_THERON_TRACK02_JP_ISO` or
`FIRESTAFF_THERON_TRACK02_US_ISO` set. Exit 77 means no media was
provided. The legacy RAW variable names are also accepted. This
checks authenticated regional source bytes, including table operands.

The native unit test covers all mode bytes, boundary offsets, carry,
both regions, live MPR mapping and invalid decimal mode. The optional
trace test replays the two routines against a compatible Mednafen
setup TSV. It uses the observed $BA/$BB at $B8DF because the caller
may change them after $B8C3. It checks ordered PCs and intermediate
addresses as well as final scratch.

The private cold JP trace contains 5 setups, 4 row additions and 7
column additions. Its SHA-256 is
`04f9c3d83eef9d457634f82278e1340339cdb611556d37f721d3993883c7071e`.
Run `test_theron_v1_bitmap_setup_trace setup.tsv` to verify a
compatible capture. The trace is not distributed. US runtime behavior,
caller record selection, interrupt timing and complete scene rendering
remain outside this test.
