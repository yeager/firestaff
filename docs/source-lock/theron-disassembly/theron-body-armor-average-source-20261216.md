# Theron body armor averaging

For nonzero attack types, $D1F8 clears the count and 16-bit sum.
$D206–$D233 examines bits 0 through 5 of the body mask in ascending order.
Each selected bit increments the count and invokes a candidate banked
defense routine with the part index in A and slot in X. Y is $80 for
attack type 4 and zero otherwise. The returned unsigned byte is added
to the sum with carry. The other mask bits are ignored.

$D235 skips division if the count is zero, leaving the sum zero.
Otherwise $5A74 (US $5A76) divides the 16-bit sum by the count and
$D240 stores the quotient low byte from X. The quotient is truncated.
For six or fewer selected defenses capped at 100, the sum is at most
600 and the quotient fits in a byte. A zero mask produces zero armor.
Type zero bypasses this entire path.

The helper accepts already computed per-part defenses. It does not call
the banked routine, consume RNG or inspect equipment. A caller must
compute selected parts in source order using the correct attack type,
slot and RNG state. The candidate $D221 trampoline is $5410 in JP and
$5423 in US. Runtime bank mapping remains subject to live confirmation.

The optional verifier checks the JP/US original Track 02 identity,
loop and division spans, and instruction anchors. It accepts
FIRESTAFF_THERON_TRACK02_JP_RAW and FIRESTAFF_THERON_TRACK02_RAW
and exits 77 when neither is staged. The logical user-data offsets of
the loop are 0x8E9EF/0x8F1EF and of the division helper 0x83274/0x83A76.
