# Theron JP initial stage ownership

The bounded owner projects the successful $6A:CB9A path through $CC00.
The caller supplies the live $2DF7 enable byte, $2DF9 busy byte, $DA
stage count, $3F direction, $28B9/$28BA random state and $267C..$2682
override bytes. The coordinate arguments represent $40/$41 at $CBC4.
The world and retained text snapshot must come from the same
authenticated JP media. The current count selects the new $BB slot.

$D3D7 clears every fourth byte from $293F plus the stage index.
The adapter clears the corresponding columns of its modeled arrays.
$D4E4 selects the direction and writes flag 04, then calls $4661
twice for the stage words. The selected text supplies the three
bounds and the subsequent stage fields. $CBF7 calls $4245, which
overwrites the first stage's bounds when $267C is nonzero and
($267C & $7F) is below seven. $CBFD writes the new count to $2DF9
and $CC00 increments $DA.

The cold trace at frame 4232 begins with count zero and direction
one. The random state changes from $2942 to $621A, the override is
zero, and $CC02 observes count one and busy one. The complete modeled
post-processing arrays and bounds are compared with private captures.

The party adapter obtains the current square from the verified native
world and checks the JP identity label. The source $3F direction remains
caller-owned because drawing code can reuse that byte.

The adapter stops before the later scene dispatch. It does not own
the source that sets or clears the enable, busy, direction, random
seed or override fields. It also omits other source arrays reset or
initialized by the original. Failed preflight leaves the adapter
unchanged even though the original can modify scratch state before
a failed lookup. Only binary arithmetic and the retained initial
ground chain are supported.

The source test uses FIRESTAFF_THERON_TRACK02_JP_RAW. The optional
FIRESTAFF_THERON_V1_STAGE_OWNER_TRACE checks the private capture with
SHA-256 f26130553381f974afcdcf5d2a25fe7a9aa56e0bc3cdf12460a6fd9287bd4933.
The C test optionally compares the private stage post trace through
FIRESTAFF_THERON_V1_STAGE_POST_TRACE. Keep original media and traces private.
