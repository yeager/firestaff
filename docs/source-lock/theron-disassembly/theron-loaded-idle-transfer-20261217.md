# Theron loaded idle transfer

The original JP and US Track 02 bytes select the idle stage through the
loaded $40CC dispatcher. The $445F stage writes its three-byte descriptor
and calls $4F5E. The indexed service can select $36CC through $313F.
The live return address for that call is $3141.

The $36CC path calls $37D8 at $36D2. Its $3806 helper builds the transfer
parameters using the live indirect pointer, source constants and carry
state. The caller then invokes $383E at $36F5. The latter calls the System
Card entry at $E009 from $3840. The return stack contains $3842, $36F7 and
$3141 while the CD service is active.

The native owners retain the source instruction boundaries and stack
frames. The live frontend regression exercises the selected idle path with
both original regions. The transfer unit test separately checks the
computed memory and CPU results against the original loaded bytes.

The live JP and US regressions complete the $FE CD path, return through
$36F8/$36FB to $3142, and verify that $5A is cleared. The $FE path
computes the sector count with $ED9F, calls $E900, and follows the
observed $ECCD/$F337 and status-return path. The CD error branch remains
unsupported. This path alone does not establish a playable dungeon.

The live idle regression also records the initial $3142 return through
$311A/$4F65 and the next $313F dispatch to $36CC. The $ECEB error
classifier has separate source-scoped tests. The observed startup runs
do not enter that error path.
