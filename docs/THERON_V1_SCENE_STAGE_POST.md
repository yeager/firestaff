# Theron scene stage post-processing

The bounded helper models $6C:D5DD..D6A9 after the three scene bounds
have been decoded. The caller supplies the next 32 source bytes in
wrapping $27F3,X order, the current $BB stage and the existing destination
bytes. Binary arithmetic is required. The source skips two separators,
decodes seven pairs with $D4BA, and writes the low bytes to $2A0F and
$29F3. It writes timers 0A then 1E to $29D7 at four-byte intervals.

The next 16 bytes control shifts of the four byte planes at
$2ACB/$2B1B/$2B6B/$2BBB. A byte equal to A leaves its slot alone.
Otherwise the low byte becomes $7D and the existing four-byte value
is shifted left by the byte minus $41, using eight-bit subtraction.
The final loop sums four values spaced four bytes apart in each
group, storing the result at the corresponding stage column. The
last sum is the source $B6..$B9 value. US uses the same logical
layout with these destination addresses increased by one.

The private cold JP capture at frame 4232 records the state before
$D5DD and after $D6A9. The optional
FIRESTAFF_THERON_V1_STAGE_POST_TRACE test replays the input and compares
all timer, value and plane bytes and the final sum. The capture has
SHA-256 974531b814be0060554d57a3b8c52ced1440d7f2ce008009d55559779333d025.
The source test authenticates private JP and US Track 02 raw media.
Missing media exits 77. Original media and traces remain private.

This helper does not establish how the text record is selected from
the world map or initialize the remaining scene state.
