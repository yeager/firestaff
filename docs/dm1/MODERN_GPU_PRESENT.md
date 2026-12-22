# Optional Modern GPU presentation prototype

`dm1_modern_gl_present_rgba8` reads the existing HDR color target after `dm1_modern_gl_render`, applies the caller's exposure, a four-neighbor restrained bright pass, and the same ACES-like curve and 2.2 display gamma as the CPU reference. It renders to a GPU RGBA8 target and reads LDR rows into a caller buffer for HUD composition. Bloom strength is clamped to 0–1; zero disables it. The API does not change exposure adaptation or the default host path.

The 448×272 hidden GL fixture compares GPU presentation against CPU postprocess and tone mapping of the *same GPU HDR frame*. Its RGB MAE was 0.036/255 with bloom off and 0.036/255 with bloom strength 0.12. Thirty warm runs measured GPU presentation plus LDR readback at about 0.20 ms versus CPU postprocess plus tone map at 2.65 ms on local software GL. Those timings omit scene rendering and one-time shader compilation.

This path currently omits GPU temporal resolve, velocity motion blur, contact AO, and the optional CPU readback floor contact overlay. It should only be selected when those features are disabled or handled separately. It also does not replace HDR readback for exposure estimation; the caller retains the existing adaptation state. These are bounded screen-space bloom samples, not a wide multiscale cinematic bloom chain.
