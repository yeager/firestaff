# Theron collision flag prefix

$5D62/$5D64 dispatches banked $7121/$712F. With base $68,
this is bank $6B mapped at $D121/$D12F. After the $459F/$45A5
trampoline, the source stores X/Y/A in $8C/$8D/$8B and computes
an index through two ASL/ADC pairs. Carry participates in each ADC.

The live $8A and $29/$3E determine whether the routine returns
or proceeds. Mode values of at least two yield $479C/$47A2 with
A=mode-1 and X=$29. The remaining path computes byte-wrapped
Manhattan distance to $40/$41, stores the X difference in $C4,
and compares against the live $D035/$D043 indexed byte. A smaller
distance calls $D18B/$D199 with A=$8B. Otherwise it returns.

The projection stops before either external call. The caller owns
the preceding trampoline, live bank mapping, CPU flags, stack and
subsequent effects. RETURN denotes the bank-local RTS boundary;
the caller still owns the trampoline return. Binary arithmetic with transfer mode clear is
required. The full JP/US BIN or ISO identity and instruction spans
are checked. Tests use authentic regional threshold bytes with
controlled register inputs to exercise arithmetic and branches.
