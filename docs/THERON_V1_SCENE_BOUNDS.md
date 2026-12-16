# Theron scene bounds decoding

The bounded $D4BA routine in JP bank $6C reads four bytes from $27F3,X
when Y starts at four. It subtracts $41 in eight-bit arithmetic, adds the
result to a 16-bit accumulator and shifts the accumulator left four bits
between bytes. Bytes outside A through P retain their wrapping behavior.
The helper accepts exactly four caller-supplied bytes.

The separate store helper projects the three words written after successive
$D4BA calls at $D59F onward. Its buffer begins at source address $2977.
For each word the low byte is written at offsets 0 and 8, then the high byte
at offsets 4 and 12. Each following word advances the base by 16 bytes.
The caller supplies the original Y index as stage_offset. No stage selection
or source string parsing is performed here.

The source test checks JP Track 02 raw SHA-256
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`
and the relevant routine, store and buffer-copy instruction bytes.
Set FIRESTAFF_THERON_TRACK02_JP_RAW to the private raw track. Missing media
returns 77. The optional FIRESTAFF_THERON_V1_BOUNDS_FLOW points to the
private trace with SHA-256
`abb16b566679e08b6e48d0873c2cf58ae09f16196a9a8311eb4900253e8187f3`.

At frame 4232 the source bytes AAKP, AFNM and AADC produced $00AF,
$05DC and $0032. The first value was subsequently observed at $2977
during case 1 dispatch. The buffer was filled by the $6D:$DAD5 string
copy path. A subsequent trace identifies a type-2 text handle for this
resource and a distinct type-3 map handle at the later dispatch. The bounds
persisted across those events. Their relationship to the live map is unproven. See [the text-record
analysis](THERON_V1_TEXT_RECORD.md) for the observed pointer chain. The helper does
not infer a scene from these values or establish that a copied resource
is the correct source for every scene. Keep original media and traces private.
