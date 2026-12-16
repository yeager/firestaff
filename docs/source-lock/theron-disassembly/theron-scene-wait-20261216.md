# Theron scene wait and main-loop boundaries

JP $4526 and US $452C save P, enable interrupts, read $28B7 into A,
then compare that same A against $28B7 until it differs. The loop
does not reload A. PLP restores the saved P before returning. The
separate sample and compare boundaries permit an IRQ between the two
reads. A timer that wraps to the sampled value is indistinguishable
from an unchanged timer at the comparison.

JP $4532 and US $4538 first test the incoming Z flag. With Z clear
they call the single wait, execute DEX and repeat while X is nonzero.
X initially zero with Z clear therefore takes 256 waits. The original
caller at JP $4D6B / US $4D6A uses LDX #$0A, which clears Z.
The caller owns IRQ delivery, including the saved CPU state and
the physical pad and gameplay work. No elapsed time is inferred.

The IRQ tail at JP $4346 / US $4349 calls the physical pad routine,
increments $28B7 and then calls the gameplay consumer. Main-loop
$4050 calls the single wait and $4053 clears $28B7. It tests $44:
when nonnegative it calls $411F/$4210, writes $FF to $44 and calls
$47D3. A nonnegative $44 after that call loops back to initialization
without another wait. Otherwise $DB and $2DFA determine whether
$4222 is called before $4DBD. The projection stops at that call.

The verifier uses private original Track 02 BINs via
`FIRESTAFF_THERON_TRACK02_JP_RAW` and
`FIRESTAFF_THERON_TRACK02_RAW`. It validates identities and the
instruction spans. Missing media skips verification.
