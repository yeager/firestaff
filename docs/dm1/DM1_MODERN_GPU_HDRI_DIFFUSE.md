# Modern GPU HDRI diffuse lighting

The opt-in GPU shader previously used a constant ambient color for diffuse PBR lighting even when an admitted HDRI was present. Its specular term sampled the HDRI, so wall and floor diffuse lighting did not respond to the environment's direction.

The GPU material upload now computes a 16×8 RGB16F diffuse environment map from 32 cosine-weighted hemisphere samples per texel. The fragment shader samples this map using the surface normal. Upload occurs with material revision changes; there is no per-frame asset I/O. Without an HDRI, the map contains the existing constant environment color. Classic rendering, source-art guards, and the default Modern CPU path are unchanged.

## Verification

- The hidden GL fixture uses a red upper hemisphere and blue lower hemisphere, with direct and point lights disabled. The GPU floor averages red/blue **0.255/0.027**; the ceiling averages **0.029/0.332**. `dm1_modern_hdri_gl` passes in Release.
- Original PC34 media, map 0 party **(1,16,W)** at game tick **205**, with explicit Modern GPU, authored PBR, and HDRI preview flags: the [new frame](../../.codex-scratch/live-hdri-diffuse-gpu/preview.png) and [baseline frame](../../.codex-scratch/live-hdri-diffuse-gpu-baseline/preview.png) have identical pose and HUD pixels. Across the 448×272 viewport, RGB mean absolute change is **14.21/9.26/3.57** on 8-bit output. Walls become warmer under the admitted HDRI. These screenshots are local receipts, not an admission of source-art parity.
- Same Release build and test scene, three runs each: baseline material upload **31.26–31.75 ms**, frame plus readback **1.739–1.803 ms**; new upload **32.70–32.76 ms**, frame plus readback **1.747–1.816 ms**. Upload is a cold/material-revision operation. These timings do not represent full app presentation time.

The 16×8 map is intentionally low frequency; it is a bounded diffuse approximation. Existing specular prefiltering and BRDF lookup are unchanged.
