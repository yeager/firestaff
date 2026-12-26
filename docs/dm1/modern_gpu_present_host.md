# Opt-in Modern GPU viewport presentation

`FIRESTAFF_DM1_MODERN_GPU_PRESENT=1` adds GPU-native bloom, motion blur, contact AO and ACES-like tone mapping to an already opt-in Modern GPU scene. It also requires `FIRESTAFF_DM1_MODERN_3D=1` and `FIRESTAFF_DM1_MODERN_GPU=1`. The flag is off by default. The existing GPU scene eligibility still excludes closed doors with unresolved side-wall depth differences. Eligible scenes can use source-primitive floor contacts and temporal resolve. Unsupported combinations use the CPU HDR postprocess and tone map. The HDR readback and CPU exposure adaptation remain unchanged. The source indexed frame is expanded before the viewport is copied into it, so the HUD compositor is unchanged.

## Original-media offscreen receipt

The isolated Release build ran original PC34 media at map 0, party `(1,3,W)`, 640×400 output and 448×272 viewport. The deterministic input used the existing selector `key:return` and one right-turn click `(610,270)`. The new binary with the GPU-present flag absent produced a byte-identical full frame to the prior published binary with the same Modern GPU scene. With the new flag enabled, the viewport RGB mean absolute differences from the existing GPU scene/postprocess were `0.032/0.022/0.035` levels; every HUD pixel was identical. The existing CPU scene versus new GPU presentation differed by `1.807/1.904/2.273` levels in the viewport, reflecting the already measured CPU/GPU geometry and lighting gap, with exact HUD pixels.

With opt-in CPU eye adaptation enabled, the GPU-present viewport differed from CPU presentation of the same GPU scene by `0.071/0.054/0.056` levels; HUD pixels remained identical. At the time of this receipt, Modern TAA used the CPU presenter. The admitted synthetic PBR/HDRI bundle was also compared at this pose: viewport RGB mean absolute differences were `0.027/0.032/0.023` levels and HUD pixels were identical.

In two 18-second offscreen runs, the second five-second active-game window was warm: average `frame-compose-present-call` was 9.03 ms for GPU scene plus CPU postprocess, and 4.71 ms for GPU scene plus GPU presentation; maxima were 10.28 and 5.21 ms. These are one corridor pose on local software GL and do not establish all-scene frame rates. First-window maxima include shader/material setup. The adapter's 448×272 focused fixture measured combined bloom/blur/AO CPU/GPU LDR RGB MAE `0.031/255`; its registry and adapter tests pass in Release.

The earlier receipt predates the contact-before-temporal GPU handoff described below. The GPU presenter flag remains optional.

## Admitted PBR and HDRI warm stage profile

The same original PC34 map 0 `(1,3,W)` offscreen route was repeated with the explicitly admitted synthetic PBR and HDRI manifests. Their FNV-1a file hashes were `33c271b19c1af82b` (PBR manifest, 1,551 bytes) and `4729a75993a1fefa` (HDRI manifest, 275 bytes); the admitted PFM file hash was `f5bbd5f224080b50`. Both reproducible generators passed `--verify`, including all nine 64×64 PBR PNGs. A temporary stage trace showed the preview bundle bound on all 50 presented frames in each run. The trace was removed after measurement and the application rebuilt; it is not part of this receipt commit.

The table uses the last 22 frames of each 18-second run. Times are milliseconds. Exposure adaptation was off in this stage comparison; the separate adapted-exposure pixel comparison above remains applicable.

| Stage | GPU present off median | GPU present on median |
| --- | ---: | ---: |
| GPU scene render and HDR readback | 2.809 | 3.511 |
| Exposure bookkeeping | 0.000 | 0.000 |
| Postprocess and tone map / GPU LDR readback | 4.518 | 0.404 |
| Indexed HUD expansion and viewport copy | 0.366 | 0.378 |
| Final present call | 0.115 | 0.115 |
| Total Modern stage | 7.761 | 4.447 |

Warm total p95/max were 9.611/10.605 ms off and 5.407/6.623 ms on, below the 16.7 ms target at this pose. The application's second five-second aggregate window reported `frame-compose-present-call` average/max 8.55/11.46 ms off and 5.28/7.76 ms on. The GPU scene stage varied by roughly 0.7 ms between runs; the measured total improvement is primarily in postprocess and tone mapping. These software GL measurements cover one stable corridor, not every object or camera movement.

The final admitted-bundle viewport RGB mean absolute difference between the two paths was `0.0274/0.0315/0.0234` levels across 448×272 pixels. Every pixel outside the viewport, including the HUD, was identical. No performance or parity correction was indicated by this focused run. GPU-native TAA plus source-primitive floor contacts still needs a contact-before-temporal HDR pass and original-media validation before that combination can leave the CPU fallback.
## Temporal presentation

With both `FIRESTAFF_DM1_MODERN_GPU_PRESENT=1` and
`FIRESTAFF_DM1_MODERN_TAA=1`, eligible GPU scenes resolve contacts before
temporal history in the GPU presenter. The CPU path remains available when
presentation fails or source ownership requires CPU processing. Adaptive
exposure currently uses the CPU path. Switching back to GPU resets its
history, and camera cuts reset history on either backend.

The original PC34 wall/dynamic host probe accepts
`FIRESTAFF_DM1_WALL_DYNAMIC_GPU_PROBE=temporal` to check two consecutive
GPU frames, a forced presenter failure, and GPU resumption.

When a GPU frame disagrees with a verified source wall, floor item, creature,
or projectile ownership mask, the host retries the scene with the CPU marcher.
The same masks must pass after the retry. GPU-only live door panels retain
the original presentation on failure because the CPU cannot represent them.
The original-media wall probe supports
`FIRESTAFF_DM1_WALL_DYNAMIC_GPU_PROBE=retry` to inject a GPU ownership
disagreement and verify the CPU retry.
## Material-only GPU readback

When source-surface ownership is active and GPU presentation is available,
the native backend reads back only material IDs for source-mask validation.
HDR, depth, normals and velocity remain on the GPU. Adaptive exposure and
GPU-only door panels retain full readback. A failed GPU presentation rerenders
and revalidates the CPU scene before CPU postprocessing.

The original-PC34 probe supports
`FIRESTAFF_TEST_DM1_DEFAULT_GPU_PROBE=1` with
`FIRESTAFF_TEST_DM1_DEFAULT_GPU_BENCH=1`. It measures 12 warm host scene
presentations at a controlled map1 pose after four warm-up frames per mode.
Mode 0 uses material-only GPU readback, mode 1 full GPU readback, and mode 2
the CPU scene. One local offscreen run measured 9.474, 11.550 and 46.137 ms
per frame respectively. The measurement excludes game simulation and source
frame drawing. Timing varies with the GL driver and host load.
