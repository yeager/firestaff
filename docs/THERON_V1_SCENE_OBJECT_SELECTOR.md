# Theron scene object selector

The bounded helper models the ordinary type-6 path of JP $68:53EF,
$68:5434 and $68:5BE4. $510C extracts (handle high byte & $3C) >> 2.
For type 6, $5262 calls $51C5 to read byte 2 of the current object
record and masks it with $7F. $53EF adds $45. $5434 indexes
$75:7ABC with that result, multiplies the resulting byte by five and
adds $7B70. $5BC6 reads the first byte of that descriptor. $5BE4
returns it unchanged for the admitted ordinary cases.

The complete JP image is authenticated before retaining the lookup
tables. The helper requires the current record's byte 2 from the caller.
It does not resolve a live object or assert that ROM records are still
unchanged. State-dependent selector cases, the $40 route, $FF, and
descriptors extending beyond the mapped bank are rejected.

In a private cold JP capture, frame 4232 reached $6A:D821 with handles
$D806, $D807 and $D808 and returned $35, $2A and $1F. At $68:51CE the live $51C5 field read returned $84, $96 and $90,
respectively. The corresponding initial source records at $75:69B4, $75:69B8 and $75:69BC are
07 D8 84 00, 08 D8 96 00 and FE FF 90 00. Their table indices are
$49, $5B and $55, and descriptor addresses are $7C4C, $7C97 and
$7C79. The return values flow through $6A:D82D to $6E:CF91, which
uses the selector for geometry setup. This observation does not
establish a complete live map-to-object traversal, the state-dependent
cases, or a full pixel-rendering path. The cold capture did not enter
$68:5C8C in the observed window.

Compile the standalone C test with the helper and the existing Theron
track02 implementation, then run it with `bin <JP raw track>` or
`iso <JP ISO>`. The test checks the three observed selectors, rejection
and output preservation, and whole-image authentication.
