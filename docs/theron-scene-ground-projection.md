# Theron scene ground projection

The $5678 (US $567A) branch maps $00+$0C and reads the live-$29-indexed
$6931/$6905 byte. It calls $5764/$5766 with X=$1E, stores the result
at $4D, sets $BA=1 and continues at $568D/$568F. The following
ground scan remains a separate step.

$5764 forms $B8/$B9 from $42*32+$43+$07D0 and $B6/$B7 from
$29*64+$2D+$2E+$0BB8. $570D/$570F multiplies the first word by
$7AB9, shifts the low word right once, adds the low word of the
second word times 11, adds 8 and shifts right twice. The $5A74/$5A76
divide by $1E writes its remainder to $0B. The caller returns
remainder+1 when it is below live $BB, and zero otherwise. For this entry the table
byte survives the $453A/$4540 scratch trampoline and is stored in $BB
at $5768/$576A. The trampoline restores the original $B6..$BB on
the outer return. The arithmetic path does not write $BB. The generic
projection accepts the live comparison threshold separately so it can
also represent callers of $5764 with a different incoming A. The
$5678/$567A-specific bridge derives it from the table byte.

The bounded adapter takes live $29/$2D/$2E and the comparison $BB, the tile setup's target,
and a live read-only view of the selected table bank. $4F77 stores
the source index at $29 and loads $2D/$2E from the bank's dimension
tables. The dimensions must match the authenticated world. $29
indexes the sample table and differs from the party facing. The
caller must establish the live index, dimensions, target and $BB. For
the $5678/$567A route the scratch trampoline preserves the $1E in X. It returns the projected $4D and $BA values, MPR3 and
the ground-scan setup. The caller owns remaining scratch, live $36/$37,
and execution of the subsequent scan and drawing. Binary arithmetic
is required. This branch does not write VDC ports. The later selected
draw entry owns rasterization.

The optional media-gated test authenticates regional instruction spans
and checks every byte pair of $42/$43 at several $29 values against a
shift/add multiplication and register-level divide model. It also
checks the setup-to-scan handoff using a controlled tile fixture,
source rejection, unavailable banks and world identity. These fixtures
do not establish that the original game reaches every input combination.
Use the four FIRESTAFF_THERON_TRACK02_JP_RAW,
FIRESTAFF_THERON_TRACK02_JP_ISO, FIRESTAFF_THERON_TRACK02_RAW and
FIRESTAFF_THERON_TRACK02_US_ISO variables. The test returns 77 when
no image is configured.

The $29 multiplier in $5793..$57BE is six shifts, giving 64.
The earlier projection used 32 times the party facing. The live
cold JP capture at $5527 has $29=0 and $3F=1, with $2D=5 and
$2E=7. It does not execute $5678, so it establishes the distinct
inputs and dimensions, not the live projection output.
