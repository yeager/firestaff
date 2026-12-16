# Theron type-2 damage scaling

The pure helper models the candidate $D28E–$D2AD path for attack type 2.
At $D292 the low byte of averaged armor is shifted right once. $D2A5
subtracts it from $82. $D2AA calls $5956 with Y=6. That helper calls
$59B9 for multiplication and shifts the low 16-bit result right six times.
The candidate defense routine $D410 caps its result at 100 at $D506–$D512.
US equivalents use $5958/$59BB and $D519–$D525.

The caller supplies the rolled pit damage (17–22) and the already averaged
armor (0–100). The maximum product is 22 × 130 = 2860, so no 16-bit
overflow is possible. Out-of-range inputs return zero. The helper does not
select champions, calculate equipment defense, advance RNG, roll wounds,
write pending damage or apply damage. In particular, the per-body-part
defense path may consume RNG. Do not bind this helper to the world until
those dependencies and their order are verified.

The overlay projection uses JP user-data offset 0x8EA8E and US 0x8F28E
for $D28E. The fixed helper projections are 0x83156 and 0x83958.
The candidate banked defense cap is at 0x86D06 and 0x87519. These offsets
are logical 2048-byte user-data offsets in raw Track 02 sectors, not file
offsets. The banked mapping remains a static projection pending live MPR
confirmation.

The optional disassembly verifier accepts FIRESTAFF_THERON_TRACK02_JP_RAW
and FIRESTAFF_THERON_TRACK02_RAW. It verifies edition identity, instruction
spans and selected opcodes. It exits 77 when neither original is staged.
