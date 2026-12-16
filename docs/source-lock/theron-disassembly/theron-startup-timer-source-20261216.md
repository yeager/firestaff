# Theron startup timer

At $4031 the startup path enables interrupts before calling the seed
routine at $4035. The seed routine ($464A JP, $4650 US) reads $28B7
twice. An interrupt can occur between the reads. ASL and ADC #$42
produce $28B9, and the carry from that ADC feeds ADC #$64 on the
second sample. The result XOR $4D is stored in both $28BA and $28BB.

The interrupt entry ($42BC JP, $42BF US) reads VDC status at $0000
and returns early when bit $04 is set. The common path reaches
INC $28B7 at $4349 JP or $434C US. The byte wraps. This identifies
the incrementing code path, not a host wall-clock frequency or a
complete hardware interrupt schedule.

$4526 JP / $452C US saves processor flags, enables interrupts,
reads and compares $28B7 until two reads differ, and restores the
flags. Startup calls it at $4050 and clears $28B7 at $4053 afterward.
The seed is taken before this wait and clear. A host must preserve
this ordering and supply the actual timer samples. The helper does
not synthesize interrupts or infer elapsed frames.

The optional verifier checks the original JP/US Track 02 identity,
startup, interrupt, wait and seed instructions. It accepts
FIRESTAFF_THERON_TRACK02_JP_RAW and FIRESTAFF_THERON_TRACK02_RAW
and exits 77 when neither is staged.
