# Theron pending damage

The candidate $D30A–$D32E path treats a negative signed 16-bit damage
word as zero. $D312–$D322 adds the word to the slot's pending damage
with carry between bytes and discards carry beyond 16 bits. The return
value at $D325–$D331 tests the incoming clamped word, not the sum.

The $D5CD loop stops when slot X reaches the count at zero-page $DA.
The arrays are split by byte. In JP the low/high pending bytes are at
$29CB+X/$29CF+X, HP at $2977+X/$297B+X, and pending wounds at
$29D3+X. US addresses are one byte higher. The split arrays imply
four byte positions per word component. The caller must provide a valid
slot and respect the current party count.

$D5D6 merges pending wounds into existing wounds and clears pending
wounds before examining pending damage. $D5E5–$D5F7 loads and clears
nonzero pending damage. If HP is already zero it skips subtraction.
$D608–$D619 subtracts with borrow. A borrow or zero result calls $D420
at $D61B. A strictly positive result is stored at $D621–$D628.
The death handler has further effects and must be dispatched separately.
The helper preserves the original HP on a death decision.

These helpers model arithmetic and the consumption decision only.
The world owns slot validation, pending clearing, wound merging, death
dispatch, UI/sound effects and timing. Do not equate this isolated
projection with an integrated pit or combat implementation.

The optional verifier checks original JP/US Track 02 identity and
instruction spans in the candidate overlay projection. The logical
2048-byte user-data offsets for $D30A are 0x8EB0A/0x8F30A and for
$D5C7 are 0x8EDC7/0x8F5C7. The verifier accepts
FIRESTAFF_THERON_TRACK02_JP_RAW and FIRESTAFF_THERON_TRACK02_RAW
and exits 77 when neither is staged. Runtime MPR mapping remains
subject to live confirmation.
