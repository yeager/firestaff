# Theron visibility record continuation

At $6E:C8C0 the source copies $A6/$A7 to $36/$37 and calls
$68:5179 in JP or $68:517E in US. The routine skips pointer
resolution for $FFFE. Otherwise $5142/$5147 resolves the handle.
$510C/$5111 extracts the four-bit type. The source selects the
table at $69E3 in JP or $69B7 in US after mapping base+$0C.
The tables contain the stride, pointer low byte, pointer high
byte and relative bank at offsets $00, $10, $20 and $30.
The low ten handle bits select the record within its type.
$5179/$517E reads the first two record bytes into $36/$37.
Execution returns through $C8CA to $C861.

The private JP cold trace at frame 4647 records $0401 → $0C05 →
$FFFE. The corresponding source records are $74:75BD and
$74:77BB. US static records for these handles are $74:7591 and
$74:778F. The JP trace SHA-256 is
`33ec568ff81eed035cee07a7c1cc14093b06093a3e9d6c411c60f792993708de`.

The helper authenticates the regional instructions through the
existing ground-scan reader and the $C8C0 call. It accepts a
caller-owned live bank view and $00 base of $68. Both bytes must
fit in one $6000..$7FFF bank window. Missing or short views and
unsupported pointers leave output unchanged. It projects the
restored handle, $3A/$3C pointer and bank, mapped bank and next
handle. Other CPU scratch and draw state remain caller-owned.

Call only after the visibility sample selected $C8C0. Pass the
returned next handle to the $C861 sample-handle helper to select
the next branch. The helper does not execute $C87B descriptor
checks or establish the overall $C761 result.

The standalone test accepts the existing JP and US raw track and ISO paths. It checks
the cold chain against authenticated media and compares the
existing ground-scan projection for types 0..3. With no paths
it returns 77. The test also joins the sample and follow helpers through
the observed handle chain.

The step adapter joins the $C861 handle decision to $C8C0 when selected.
It returns the next handle for re-entry, the descriptor boundary, or the
finish boundary. The caller controls repetition and owns live bank views.
