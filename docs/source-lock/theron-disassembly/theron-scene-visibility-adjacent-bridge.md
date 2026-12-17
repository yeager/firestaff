# Theron adjacent visibility composition

The $C7D4 neighbor gate can reach $C7F4. Its trampoline at $C7FF
calls logical $8C2B, mapped to $6C:CC2B. On return $C804 stores A
and continues through the mask operations ending at $C852.

The source-scoped bridge composes the existing adjacent call, target
and mask projections. $CC2B and its $CBD6/$4661/$463E dependencies
write $32/$33, $C4, $2877 and the RNG state on their respective
paths. They leave $AA and $AE..$B1 unchanged, so the bridge passes
the caller's live values to the mask continuation. The result
exposes the call arguments, target effects and final masks.

The caller supplies live coordinates, scratch and RNG. The bridge
accepts only the adjacent gate and binary arithmetic. Failure leaves
the output and RNG unchanged. It stops before $C852 and does not
publish a rendered frame or establish a live caller.

The standalone test authenticates JP/US BIN and ISO through the
existing readers. It checks a fixed source-derived result, rejection
and atomicity, then compares the composition with the three individual
projections for cardinal neighbors and every mask occupancy pattern.
It returns 77 if the four media environment paths are absent.
