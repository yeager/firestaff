# Theron adjacent visibility path

The source-authenticated $6E:C7F4 path follows the existing $C7D4
neighbor test when its byte sum is one and $B6 has bit 7 clear.
The $C7F4 instruction copies $B6/$B7 to $45/$46. With A=1, X=$BA
and Y=$B8, $C7FF calls the $45DD trampoline in JP or $45E3 in US
with logical target $8C2B. The trampoline maps that target to bank
$6C at $CC2B. The caller owns the target execution and return value.
The projection stops before the call and takes its post-call state
separately.

At $C804 the returned A is stored in $AB and its increment modulo four
is stored in $AC. $C80B uses TAI to alternate the bytes at $411D/$411E
into $B2..$B5. $C812 and $C822 overwrite the slots preceding $AB
and following $AC with $AE[$AB] and $AE[$AC], respectively.
Each nonzero value increments $AA with byte wraparound.
$C832 and $C842 fill zero $AE[$AB] and $AE[$AC] from their respective
outer neighbors. The next boundary is $C852.

The mask projection accepts returned A in 0..3. The first indexed
$AE load uses the unmasked $AB, so larger return values require a
complete live zero-page model. The helper uses caller-owned post-call
$AA and $AE..$B1 and leaves them unchanged. It does not execute the
external target or establish that a live frame reached this branch.

The standalone test requires the four FIRESTAFF_THERON_TRACK02
JP/US RAW/ISO environment paths used by the existing visibility tests.
It returns 77 if any are absent. It authenticates each image and
checks the regional instruction sequences, call boundary, all
four return values and sixteen nonzero-mask patterns, byte overflow,
and rejected inputs.
