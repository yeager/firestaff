# Theron pending input return

The authenticated IRQ caller at JP $4768 / US $476E maps the bank,
calls $CC4D, and on return reads $28B8, masks it with $0D and stores
$291D. The reader checks the caller and the existing input-action
reader checks the regional $CC4D body.

The adapter requires the pending input shadows to agree with the live
IRQ pad and first sprite. For nonzero pending it applies the existing
source-backed pending operation and completes the existing IRQ return.
For zero pending, execution continues at $CC80 with A=0, N=0, Z=1.
The IRQ and shadows remain unchanged until the caller owns that
continuation. Bank mapping and work at $CC80 remain caller-owned.
Invalid inputs do not change state.

The media-gated test exercises all pending byte values, both queue
selection bits and the relevant zero-page gate combinations against the
existing pending operation on JP and US BIN and ISO. It does not assert
that the live game selects any particular pending value or that the
$CC80 continuation has executed.
