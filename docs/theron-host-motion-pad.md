# Theron desktop directional input

The desktop movement keys and mouse control panel produce M12 input tokens.
`theron_v1_host_motion_pad_bit` maps forward, backward and the two turns to
physical PCE directional bits. The existing pad adapter converts those bits
to the active-low port reads. The source direction selector still requires
live caller-owned state.

The optional media test checks the binding, latch and selector against the
authenticated regional source. It supplies the selector's zero-page inputs
explicitly. Strafing and other tokens are rejected without changing the
output. The test does not establish movement, live IRQ sampling or SDL held
state ownership. The host must still handle releases, focus and simultaneous
controls before this binding can drive the live scene.

The SDL loop now observes all held directional keyboard bindings and the
primary button over the visible movement panel. The view clears the
observation when focus or gameplay is inactive. The observation remains
separate from compatibility input dispatch. The host IRQ adapter can sample
a held byte at the source's POLL_PAD continuation. The scan/IRQ test covers
held directions and release at successive accepted interrupts. The live
desktop scene does not yet invoke that continuation.

The explicit `M11_GameView_TheronPollHostPad` bridge consumes the latest
valid observation only when the caller reaches the source IRQ's
`POLL_PAD` continuation. An inactive view or invalid observation leaves
the pending IRQ untouched. The caller must handle that failure and own
IRQ acceptance, timing and subsequent source work. The bridge does not
advance the host clock or schedule an IRQ. The SDL observer must refresh
focus and held state before a poll.

The M11 `M11_GameView_TheronPollHostQueue` bridge also feeds the valid
observation into the bounded source queue continuation. It rejects inactive
views and leaves IRQ scheduling and later source calls to the caller.
