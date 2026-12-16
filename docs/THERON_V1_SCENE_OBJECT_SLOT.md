# Theron initial object slot stores

The bounded JP helper composes the existing ordinary type-6 descriptor
resolver and slot selector with the first two stores in $6A:D7D7.
$6A:CC40 checks the object type and orientation before calling $68:53EF
and $68:5434. It reads descriptor bytes 3 and 4 into $B3/$B4.
$6A:CCB7 and $6A:CC82 choose a slot using the live $BA direction,
$B9 cursor, and overlapping occupancy windows. The caller must establish
those inputs and the preceding orientation match.

At $D7D7 the source copies $36/$37 to $B5/$B6. For a non-$FF low
byte and a stage below $1E, $D80A calls $68:5B8D and stores the
handle at $2C0B+Y and $2C83+Y. The helper operates on one contiguous
RAM window starting at $2C0B, preserving the overlap. It rejects the
separate $1E-and-above destination and the $FF low-byte path.

The cold JP trace at frame 4232–4233 returned selectors $35/$2A/$1F
for handles $D806/$D807/$D808. The descriptor masks select stages 5/4/3.
The trace showed $BA=0 and $B9=$0D at these calls. The standalone
test reads the corresponding source records from authenticated JP BIN
or ISO and checks the resulting slot stores. A separate occupancy
case exercises the cursor fallback using controlled RAM.

The helper stops before $D663, $5BE4, $CF91 and the rest of $D7D7.
It does not establish a full scene, draw pixels, or update stage
geometry. It does not derive the live object chain or orientation,
handle special selectors, or support US object records. The caller
must supply a current record byte and live slot RAM. No output is
published on failure.

The test accepts `bin <JP raw track>` or `iso <JP normalized ISO>`.
It requires private authentic media. The source reader checks the full
image identity and the $D7D7 instruction window.

Set `FIRESTAFF_THERON_V1_SCENE_OBJECT_SLOT_TRACE` to replay the three
private cold JP slot receipts against authenticated BIN descriptor bytes.
The trace records selected slots, and the replay initializes the unobserved
RAM window as empty. The private trace SHA-256 is
`d65fd7ed790ac36c45bb07f2d656b0f8e06cc5212e68898639981935a76c5bba`.
