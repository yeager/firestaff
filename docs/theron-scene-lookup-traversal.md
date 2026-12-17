# Scene lookup traversal

The $A61D lookup initializes through $A282/$A2D3, then loops at
$A63F. This bounded projection accepts $57 below eight and nonzero
$57/$58, with a non-sentinel $4B/$4C. It applies the relevant
initialization stores and stops at $A63F.

Each step classifies the live $36/$37, applies the type 4, 14 or 15
stores, and resolves the successor through $5179/$5142 using live
bank views. Ordinary types that would call $A979 are rejected.
An $FFFE successor yields the $A686 continuation. The caller owns
that continuation, CPU state, timing and $5142/$59B9 scratch
$14..$1D. The mapping callback must take effect immediately.
Binary arithmetic mode is required. The caller must bound repeated steps
and provide stable views.

The optional test checks JP/US BIN/ISO source instructions and
source-selected table pointers for types 0, 4, 14 and 15. It
supplies a controlled terminal word in each selected live record
and checks mapping order and projected stores. It does not prove
live reachability or implement $A979. Set the standard four
FIRESTAFF_THERON_TRACK02 media environment variables to private
images. The test returns 77 without configured media.
