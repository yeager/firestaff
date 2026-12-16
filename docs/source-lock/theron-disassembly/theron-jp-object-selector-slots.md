# JP object descriptor slot selection

The authenticated JP source at $6A:CC40 checks the chain end, type
and facing before $CC52 calls $68:53EF and $68:5434. The latter
computes $75:7B70 + 5 * table[$68:7ABC + type-derived index].
For a type-6 record, $68:53EF returns ($3A)[2] & $7F plus $45.
The five bytes at the resulting descriptor address are retained.

$CC58–CC61 reads descriptor bytes 3 and 4 into $B3/$B4.
The type-6 dispatch through $CCAD selects $CCB7. Its loop tests
the little-endian masks at $6B:777A + 2 * slot for slots 2–5 in
order. It then tests slot 10 when $CB8A reports the current
stage slot empty. $CC82 checks that same stage slot before
calling $D7D7. $CB8A uses index 4 + $BA to inspect the split
handle arrays at $2C0B and $2C83. Both bytes must be $FF for
the slot to be empty.

The helper returns a candidate for the ordinary resolved
descriptor and a caller-supplied empty-slot observation. The
caller owns the $CC40 type/facing gates and live stage state.
It does not perform the subsequent $D7D7 operation or mutate
the stage arrays. The initial-chain test uses the observed
Akutuba square (1,0) and source handles $D806–D808. Their
descriptors are 35 06 00 20 04, 2A 12 00 10 04, and
1F 11 00 08 04, selecting slots 5, 4 and 3 respectively.
