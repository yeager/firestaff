# Theron scene descriptor decoding

The $C200 routine is called by $C39E after its initial transfer. It saves
the live X/Y descriptor pointer and reads the caller's inline data through
$01/$02. Depending on the flag and $28 comparison it can replace the
descriptor pointer. It selects MPR3 and MPR4 through the regional bank
mapping routines, reads optional fields and builds the clipping bounds.
It then reads five bytes from the selected descriptor into $25 and
$90..$93 and returns with Y=$05. These bytes are live inputs to the
continuation at $C3A8.

The loader authenticates the JP and US Track 02 BIN and ISO and checks the
regional $C200 instructions and bank mapper. The US instruction operands
select $44ED/$44F7 and $4848,X, while JP uses $44E7/$44F1 and $4842,X.
The caller supplies the live $01/$02 pointer, X/Y, binary arithmetic and
ordinary non-failing bus memory. The mapping callback must immediately
apply each MPR change to subsequent bus reads. The helper does not model
CPU flags, stack, IRQ timing or subsequent clipping.

The optional FIRESTAFF_THERON_C200_TRACE test compares 12 complete cold JP
$C200/$C3A8 pairs from an instrumented PCE Fast run. The private trace
SHA-256 is 007287c1e7f37b68c193ebc899a57068fff2f1059f115a98d30a5a1cd79f61e7.
The test compares A/X/Y, MPR3/4 and the captured zero-page and bound bytes.
The test reconstructs the mapped input bytes at the mapping boundary.
Synthetic tests cover additional source branches, including pointer
replacement, signed bounds and the regional table selection. The captured
route does not establish all possible descriptor combinations.
