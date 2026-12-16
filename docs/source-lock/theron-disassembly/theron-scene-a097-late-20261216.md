# $A097 late map calls and return branches

The JP and US bank $70 bytes at $A137..$A1A8 are identical.
After the eighth $A000 call, $A13C stores X at $270D. A zero
return writes $20 to $270F..$2711. The next calls at $A14D, $A160,
$A170, $A186 and $A199 store X at $270A, $2707, $270E, $270C
and $2709 respectively. Their zero branches write $38 to $2710..$2711,
$48 to $2711, $BF to $2718..$271A, $A7 to $2719..$271A,
and $97 to $271A respectively. Execution reaches $A1A9 after the
last branch. The bytes are checked against authenticated Track 02 media.

The late owner accepts the completed existing tail at the eighth return.
Each subsequent projection reads the current world pose and validated
runtime tile at the source-derived camera target. The caller supplies the
identity of the media used to load that world. The projection owns
neither $A000 scratch writes nor interrupt timing. The caller owns the
$A1A9 continuation and any effects beyond the listed stores.

The optional C test checks JP/US BIN and ISO media, live targets across
the loaded map and four facings, and every zero/nonzero return branch.
Set any of FIRESTAFF_THERON_TRACK02_JP_RAW,
FIRESTAFF_THERON_TRACK02_JP_ISO, FIRESTAFF_THERON_TRACK02_RAW or
FIRESTAFF_THERON_TRACK02_US_ISO. With none staged it exits 77.
