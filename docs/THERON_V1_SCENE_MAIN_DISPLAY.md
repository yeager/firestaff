# Theron main display continuation

JP $4222 and US $4225 map MPR5 to $00+8 through $44FB/$4501,
then call $A097 with A=$08. The caller executes that routine using
the live mapping. $43C5/$43C8 disables IRQs, increments $05 and
$06 with byte wrap, then enables IRQs.

The next boundary samples live RAM. $27A0 is ORed into $2926 and
cleared. If $2DFE (US $2DFF) is nonzero, the source calls
$4398/$439B to set up the palette queue, then clears the pending
byte. The existing IRQ palette helper projects that queue setup.
An IRQ can run between these boundaries, so the caller supplies
the current RAM again on each continuation.

The helper does not execute $A097, schedule IRQs or publish a frame.
The test checks the source windows on available authenticated JP/US
media and exercises the byte arithmetic and continuation order.
