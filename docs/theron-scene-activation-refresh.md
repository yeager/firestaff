# Theron activation scene refresh

The source SET path writes the tile and calls the refresh gate even when
the open bit was already set. The CLEAR path writes the bit and returns
without this call. In JP the call is $6C:DD7D to $DC09. US uses
$6C:DD77 to $DC03. The JP gate at $DC14 stores X/Y in $BB/$BA, loads
$29 and calls $68:5817. US uses $DC0E and $68:5819. That routine
returns one exactly when A equals $3E, X equals $40 and Y equals $41.
The matching branch saves X/Y in $45/$46 and calls $5D7B in JP or
$5D7D in US. The wrapper sets $36/$37 to $FFFF and calls $C141.

The private JP cold capture at frame 4647 records the $29/$3E match
and X/Y = $40/$41 = (2,3). The stack at $6E:C16F includes the
$C14D, $5D89 and $DC25 return addresses. $C16B calls $C761 and
continues through $C1D6 and $C1FC after its zero result. The subsequent
$C23B tile and descriptor checks reach $C2AF, which copies (6,0)
to $40/$41. The scene visibility trace records $C8E9 returning zero
with $AA=0. The private trace SHA-256 values are
`d5d0093f8fec30c59f13c1f3aeaac6e9ccf2015cb3fe380c2a2b79cc81542bbd`
for the gate and
`33ec568ff81eed035cee07a7c1cc14093b06093a3e9d6c411c60f792993708de`
for the visibility trace. The capture is JP only. US has static
instruction verification.

The helper authenticates the complete regional image and checks the
SET call, comparison, and wrapper instructions. Its predicate answers
only whether the $DC09/$DC03 current-scene gate requests refresh.
The caller must establish the SET branch and live $29, $3E and
coordinates. Do not equate $29 with a host dungeon identifier without
a verified map-selector binding. The predicate does not execute
$C761, establish the scene pose-loop gates, schedule a refresh or
authorize a teleport. The native event dispatcher must not teleport
solely because this predicate is true.

The standalone test accepts the existing FIRESTAFF_THERON_TRACK02_JP_RAW,
FIRESTAFF_THERON_TRACK02_JP_ISO, FIRESTAFF_THERON_TRACK02_US_RAW and
FIRESTAFF_THERON_TRACK02_US_ISO environment paths. It skips with
status 77 when none is set. Register the source with firestaff_theron
and the test with the same linkage as the scene pose loop test.
Set CTest SKIP_RETURN_CODE to 77. Original media and private traces
remain outside Git.
