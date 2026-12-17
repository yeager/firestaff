# World-bound scene selector prefix

At $68:4F6E JP / 4F73 US, CPX $29 branches to RTS on equality.
On change, $44E7/$44ED adds $00 to $0C and TAM #$08 maps the
result into MPR3. $4F77/$4F7C stores X at $29, then the code
loads $2D/$2E from $691D/$6921 JP or $68F1/$68F5 US.
For the cold base $68 this maps bank $74, whose user-data offset
is $99800 JP or $9A000 US. The live window is supplied by the
caller, allowing mutable source state.

The three direct bank-$68 callers are $412C, $47E5 and $4837
(JP), or $412C, $47EB and $483D (US). The first uses the X
stored to $3E at $4126, the second loads X from $2937, and the
third loads X from $3E. The cold trace establishes initial X=0
and $3F=1. The source does not establish that these values agree
on later calls. The adapter therefore takes actual caller X,
not world party facing.

This bounded world adapter additionally requires the resulting
extents to match the currently loaded authenticated world header.
It rejects mismatches instead of inventing a world-to-X mapping.
On equality it preserves the prior MPR3 and extents without a bank
read. The caller owns the source registers, subsequent instructions,
and any mapping changes outside this prefix.

The optional C test uses FIRESTAFF_THERON_TRACK02_JP_RAW,
FIRESTAFF_THERON_TRACK02_JP_ISO, FIRESTAFF_THERON_TRACK02_RAW
and FIRESTAFF_THERON_TRACK02_US_ISO. It returns 77 with no media.
Its initial bank bytes are authentic, and changed-index mismatch,
wrong-bank and wrong-world cases are rejected.
