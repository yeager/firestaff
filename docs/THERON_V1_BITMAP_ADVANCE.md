# Bitmap continuation

The $69:C71A continuation first tests $92. A nonzero value calls
$CA98 before the pointer updates. The caller must complete that call
and supply its resulting state. With $92 clear, execution falls
through to the updates directly.

At $C721, a cursor at least $C8 is added to $A0/$A1 and cleared.
At $C732, the signed byte $96 is added to $21/$22 with wrapping.
The projection requires decimal mode clear. It does not execute
$CA98, update other CPU state, or schedule another upload.

The source verifier checks the regional instruction span in
authenticated JP and US BIN or ISO images. The native test checks
the byte arithmetic and call boundary.
