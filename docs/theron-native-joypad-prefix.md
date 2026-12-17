# Native joypad prefix

The authenticated JP $470A / US $4710 path follows the zero gate at
$4701/$4707. It reads $290D, then conditionally $28B8. A nonzero mode or
a zero low input nibble leads to A=3 and the $4505/$450B call, which maps A plus live
zero-page $00 to MPR6, preserving A and P. It then calls $D26B/$D279.
Otherwise it clears $2920 and $2921 and reaches the post routine at
$4728/$472E.

The fragment operates on the live mapped bus, source stack, audio and
line clocks. It leaves the actual JSR return frame for the external
callee. The caller owns that callee, post processing, IRQ arbitration and
subsequent restoration. The mapped bank is computed from live zero-page state.
The authenticated code windows are checked before execution. The clock
preflight conservatively reserves the longest 64-cycle path, including
the mapper. Rejection and backpressure have no effects. A callback
failure may leave effects and faults the clock owners.
