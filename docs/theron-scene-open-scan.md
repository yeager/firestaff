# Theron open-square scan setup

The $55B1 continuation calls $57CB. It saves $3F and $43, maps
$00+$0C into MPR3, then visits the live $B8, $B7 and $B6
predicates in order. The direction byte $3F increments between
predicates. Each nonzero predicate calls $5803 and stores its returned
A at $4E, $4F or $50 respectively. The saved $43 and $3F are restored
after the last predicate. A callback can change later predicates.

The adapter stops before each $5803 call, with its source A and X.
The caller executes that routine with the live CPU and bus, then
resumes with its returned A and updated RAM. The caller owns the
routine's bank changes and other effects, the CPU stack and flags,
and timing. The initial MPR3 mapping is applied through map_mpr.
The adapter assumes binary arithmetic and an MPR1 work RAM alias.

After $57CB, $55B6 checks the $36/$37 sentinel $FFFE. Otherwise
$510C extracts bits 2..5 of $37. Classes 0..3 continue at $55CB
with A containing the class. The sentinel and larger classes continue
at $560D. The caller owns those continuations. US addresses in this
range are two bytes later, except the $510C helper which is five
bytes later.

Source authentication checks the complete regional media through
the tile-setup reader and checks the $57CB and $510C instructions.
The real-media test interprets the authenticated regional instructions
with controlled $5803 effects to check live predicate ordering, all
reference high bytes, and source RAM writes. These controlled inputs
are branch tests. They do not establish gameplay reachability.

The optional FIRESTAFF_THERON_OPEN_SCAN_TRACE test uses a private
cold JP capture, plain.log, SHA-256
`c9ebe102285bc98d004b547bc5f084ffab1f2a9a5735dcc46806feb5e75a61de`.
Verify the hash before use. Three
observed calls have all three predicates zero. Two reach $55CB and
one reaches $560D. The test compares RAM except the CPU stack and
MPR3 at the continuation. No $5803 call was observed in this capture,
and the test does not establish US runtime behavior. The caller must
verify live $5803 behavior independently.
