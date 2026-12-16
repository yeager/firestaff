# Theron JP scene record chain

The bounded bridge starts with the caller's $36/$37 handle after $5034.
At $6A:CBCB, $510C extracts bits 10–13. Until type 2 is found,
$5179 follows the little-endian word at the address computed by $5142.
$5146 uses the selected type's stride, base and bank tables at
$74:$69E3/$69F3/$6A03/$6A13. $5142 multiplies the low ten bits by
the stride. $44E7 adds the $68 base bank to the selected bank.

$512A uses table type 2 with the low ten bits of the selected handle.
$535A reads the packed word at descriptor offset 2. $6D:DA6D uses
this word to select the record passed to the existing bounds bridge.

The cold trace at frame 4232 observed $3A=$75B7 before $512A,
then $3A=$774F with packed word $0000 after it. For the source
table values, handle $0400 points at $74:$75B7, whose next handle
is $0800. This resolves to $74:$774F. The test begins with that
handle. It does not claim that $5034 always returns $0400.

The bridge bounds traversal to 64 distinct handles, rejects unsupported
types and out-of-bank addresses, and leaves outputs untouched on failure.
It requires authenticated JP data and $00=$68. The caller still owns
coordinate lookup, stage selection and mutable world state. US is excluded
until its table and record mapping are verified.
