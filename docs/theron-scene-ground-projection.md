# Theron scene ground projection

The $5678 (US $567A) branch maps $00+$0C and reads the facing-indexed
$6931/$6905 byte. It calls $5764/$5766 with X=$1E, stores the result
at $4D, sets $BA=1 and continues at $568D/$568F. The following
ground scan remains a separate step.

$5764 forms $B8/$B9 from $42*32+$43+$07D0 and $B6/$B7 from
$29*32+$2D+$2E+$0BB8. $570D/$570F multiplies the first word by
$7AB9, shifts the low word right once, adds the low word of the
second word times 11, adds 8 and shifts right twice. The $5A74/$5A76
divide by $1E writes its remainder to $0B. The caller returns
remainder+1 when it is below the sampled table byte, and zero otherwise.

The bounded adapter uses the matching world's facing and dimensions,
the tile setup's target, and a live read-only view of the selected
table bank. It returns the projected $4D and $BA values, MPR3 and
the ground-scan setup. The caller owns remaining scratch, live $36/$37,
and execution of the subsequent scan and drawing. Binary arithmetic
is required. This branch does not write VDC ports. The later selected
draw entry owns rasterization.

The optional media-gated test authenticates regional instruction spans
and checks every byte pair of $42/$43 at each facing against a
shift/add multiplication and register-level divide model. It also
checks the setup-to-scan handoff using a controlled tile fixture,
source rejection, unavailable banks and world identity. These fixtures
do not establish that the original game reaches every input combination.
Use the four FIRESTAFF_THERON_TRACK02_JP_RAW,
FIRESTAFF_THERON_TRACK02_JP_ISO, FIRESTAFF_THERON_TRACK02_RAW and
FIRESTAFF_THERON_TRACK02_US_ISO variables. The test returns 77 when
no image is configured.
