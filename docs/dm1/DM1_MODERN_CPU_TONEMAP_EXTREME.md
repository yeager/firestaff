# Modern CPU tone-map extreme values

The Modern CPU and GPU presenters use the same ACES-like curve for ordinary HDR radiance. The GPU presenter rejects nonfinite exposure, but the CPU function accepted NaN exposure. On this host, HDR values `1e20` and positive infinity overflowed both quadratic terms, producing `Inf/Inf` and an RGB byte of zero. A very bright reflection could therefore become a black pixel.

The CPU function now rejects nonfinite exposure and saturates channel values at 8 before the quadratic. The curve has already exceeded output 1 by that point, so ordinary finite pixels retain the same 8-bit result. NaN radiance resolves to black through the existing `fmaxf` behavior; positive infinity resolves to white. The change is confined to the opt-in Modern CPU tone mapper. It does not change atmospheric density, source-art guards, the GPU shader, or classic rendering.

`dm1_modern_tonemap_extreme` checks invalid exposure, extreme HDR and ordinary values against the prior finite curve. A 448×272, 60-pass ordinary HDR benchmark produced the same `dd28efc0ae00bae2` RGBA hash before and after the change. Mean tone-map time was 1.931 versus 1.939 ms per frame in this single local run. No original-media visual difference is expected for ordinary finite frames; this receipt does not claim a full app timing result.
