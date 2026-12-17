# Theron visibility sampling

At $6E:C852 the source copies $BA/$B8 to $A9/$A8 and calls
$68:5034 in JP or $68:5039 in US with those coordinates in X/Y.
At $C861, $36/$37=$FFFE branches to $C8CC without copying
$36/$37 to $A6/$A7. Otherwise the source saves the word and calls
$510C/$5111. That routine extracts bits 10..13 of the handle.
Type 14 reaches $C87B for further descriptor checks. Other types
reach $C8C0, which restores $A6/$A7 to $36/$37, calls $5179/$517E
and branches back to $C861.

The private JP cold trace at frame 4647 records candidate (2,3) at
$C852, followed by $C861 handles $0401, $0C05 and $FFFE. It reaches
$C8CC with $AA=0 and returns zero at $C8E9. The trace SHA-256 is
`33ec568ff81eed035cee07a7c1cc14093b06093a3e9d6c411c60f792993708de`.
The original trace remains private.

The helper authenticates both regional instruction paths. The
caller owns the $5034/$5039 lookup and its live map state. It may
use the existing JP ground lookup with a correctly bound live column,
prefix and reference table. The handle helper also accepts the
result of the $5179 continuation. The $C87B descriptor checks,
$C8C0 pointer read, $C8CC tail and draw effects remain separate
source-owned work. A successful lookup alone cannot determine
the $C761 return.

The standalone test checks all handle values, failed lookup atomicity,
and the observed JP cold candidate against a world loaded from
authentic JP BIN and ISO. It also checks the US source instructions.
The cold fixture uses initial map references. It does not establish
arbitrary live reference mutations or US cold execution.

The CTest trace test uses `FIRESTAFF_THERON_VISIBILITY_SAMPLE_TRACE`
and the authentic JP raw track. It verifies the trace hash before
comparing the three observed handle routes. Tests return 77 when
the required private data is unavailable.
