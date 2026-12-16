# Direction return to the input IRQ

The nonzero-mode $D26B/$D279 branch calls $D2F9/$D307 at
$D27C/$D28A. When that call returns, $D27E/$D28C branches to
$D2EA/$D2F8, which increments $2927 and returns. The IRQ's
$471D/$4723 call then reaches the branch into the existing joypad
post-processing at $4728/$472E.

The adapter requires the caller to establish that exact return
stack. It updates the live sprite and pad shadows, increments the
partial-sprite byte, and resumes the existing IRQ continuation.
The live pad retains ownership of $28B8. A CALL_CC4D result still
requires the caller to map the bank and execute that subroutine.

Other $D26B branches and calls from other owners are outside this
adapter. Invalid input leaves all objects unchanged. The source
reader authenticates the call, return and IRQ branch instructions
against the complete regional media identity.
