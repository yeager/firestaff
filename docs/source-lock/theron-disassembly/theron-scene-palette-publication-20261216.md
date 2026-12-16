# Theron base palette publication

The source-authenticated base copy at JP $6D:D9FF and US $6D:DA3A
copies 32 bytes to $28BC and increments $2DFE (US $2DFF).
The main display path at JP $68:4222 and US $68:4225 calls $A097
and $43C5/$43C8, merges the pending redraw flags, then tests that
counter. A nonzero value calls $4398/$439B. That routine sets
$CF/$D0 to $28BC, $D1/$D2 to zero and $D3 to $10. The caller
clears the counter after return.

The publication adapter composes the existing main-display merge and
queue initialization. It leaves the counter set until the explicit
finish boundary. An intervening IRQ may flush the queue. Finishing
does not restore the queue or write VCE. The caller owns scheduling,
the live scratch contents, and IRQ execution. A zero counter leaves
the existing queue untouched. The byte counter wraps, so zero after
256 unconsumed increments suppresses publication as in the source.

The focused test authenticates regional media and composes a base
copy, publication and IRQ flush. The supplied source bank in this
test is a controlled projection and does not establish a US live
mapping or the time at which gameplay invokes the base copy.
