# Theron scene stage candidates

The authenticated JP $6A:CCB7 routine starts at stage 2, tests
$B3 and $B4 against the two bytes at $777A + 2 * stage,
and advances until stage 6. The first nonzero intersection
branches to $CC82. The source table at $6B:777A gives stages
2 through 5 masks $0002, $0008, $0010 and $0020.

The $6A:CC40 path obtains the descriptor bytes at offsets 3 and
4 into $B3/$B4. The helper accepts that descriptor in source
order. It returns the first matching stage candidate. It does
not resolve the destination slot. $CC82 calls $CB8A to test
the live slot for occupancy, and branches to $CD1B if occupied.
When no stage 2 through 5 matches, $CCB7 tests stage 10 with
additional occupancy handling. Those paths remain unimplemented.
A false result therefore means no candidate was found or the
input was invalid. It does not mean the source rejects the object.

The cold JP trace's $D806/$D807/$D808 descriptors have bytes
$20,$04 / $10,$04 / $08,$04 at offsets 3 and 4, yielding
candidates 5 / 4 / 3. This agrees with the observed slot writes.
The capture does not establish a general live traversal order,
occupancy resolution, or US behavior.

The reader authenticates the complete JP BIN or ISO and checks
the scan, candidate branch, occupancy routine and mask table.
The standalone test checks the observed descriptors, all 65536
mask combinations, invalid inputs and corrupted media. The
caller owns the descriptor and must provide the current bytes.

The US $6A:CCCA scan at $7788 uses the same masks and selection
arithmetic. The reader checks the regional instructions and occupancy
routine independently. Both BIN and ISO identities are supported.
This establishes the bounded candidate scan for US, with slot resolution
remaining JP-only.
