# Theron JP scene ground chain

The authenticated JP Track 02 code at $6A:CDCF tests $36/$37 for
$FFFE. Otherwise $510C extracts bits 10–13. Types below 3 call
$68:5179 to read the next word and repeat. Type 3 calls $68:5142,
then clears all but bit 7 of the byte at offset 2 and proceeds to
$CDF4. $FFFF is not the terminator in this branch.

The implementation takes live bank views and the caller's $00 and
$5034 result. The table bank is $00+$0C and may alias the target.
It records the final MPR3 mapping. The caller owns the subsequent
$CDF4 display continuation and the lifetime of the views. The 64-record
limit and cycle rejection are host bounds. Unsupported types and
inaccessible banks fail without changing memory or output. The view
callback must not mutate memory. Output objects must not alias bank
storage. Only binary CPU arithmetic is supported.

The optional test authenticates JP BIN or ISO before reading source.
It checks the observed $CC02 attribute address, a controlled live
two-link chain, the $FFFE exit, and a cycle. The test does not claim
that the controlled chain occurs in gameplay.
