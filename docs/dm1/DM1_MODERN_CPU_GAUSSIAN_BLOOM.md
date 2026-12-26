# Optional Modern CPU Gaussian bloom

The existing CPU bright-pass adds a highlight only to its four cardinal neighbors. A one-pixel highlight therefore produces a detached plus-shaped halo: the source and diagonal pixels receive no bloom. The new `Dm1ModernPostFx.gaussianBloom` mode uses a normalized 3×3 `[1,2,1] × [1,2,1] / 16` kernel. It includes the source pixel and diagonals while preserving total bright-pass energy. The existing threshold, bloom strength, contact AO, motion blur, and tone mapping remain the same.

Ordinary V2.2 Modern selection uses Gaussian bloom by default. Set
`FIRESTAFF_DM1_MODERN_BLOOM_GAUSSIAN=0` to retain the four-neighbor kernel.
Explicit scene diagnostics retain the previous opt-in behavior. CPU and GPU
presentation use the same setting. Source ownership, HUD and gameplay remain
unchanged.

The 7×7 HDR impulse test checks the legacy cardinal output and the new footprint. With source HDR 4 and strength 0.12, the new center receives 4.12, each cardinal neighbor 0.06, and each diagonal 0.03; total added radiance is 0.48. A local 448×272, 60-pass CPU benchmark with one bright pixel per 97 pixels, contact AO 0.15, and motion blur 0.20 measured 1.273 ms/frame for the legacy postprocess and 1.971 ms/frame for Gaussian mode. This ~0.70 ms optional cost is a reason to keep the new mode gated until live frame budget and GPU parity are assessed. The benchmark excludes scene render and presentation.

The hidden GL test uploads the same 7×7 HDR impulse to the optional presenter. CPU and GPU LDR output is pixel-identical (0.000/255 mean absolute channel error); the GPU cardinal and diagonal output rise by 70 and 43 LDR levels versus no bloom. The 448×272 synthetic HDRI frame produces 0.038/255 CPU/GPU mean absolute error with 380 pixels changing from the legacy kernel at threshold 0.1. Thirty warm passes measured 10.27 ms for CPU postprocess plus tone mapping and 0.315 ms for GPU present plus readback on the local machine. These figures exclude scene rendering, HUD composition, and SDL presentation; a live original-media frame-time measurement remains required before enabling the mode by default.

## Original-media host check

An original PC34 `GRAPHICS.DAT` run used the public Hall right-arrow click to map 0, party `(1,3,W)`, in 640×400 V2.2 presentation. The 448×272 Modern viewport used explicit GPU rendering and GPU presentation, with the exact admitted synthetic PBR and HDRI manifest pair. A temporary read-only probe showed `gpu=1` and `gpu-present=1` on ten successive Gaussian frames; the probe was removed and the app rebuilt before the final timing run. Source party pose was identical to the legacy run. The full presented Gaussian and legacy screenshots were byte-identical, including the 448×272 viewport and every HUD pixel. At this dim corridor pose, no source pixel exceeded the host bloom threshold of 1.0, so the live screenshot checks host routing and HUD preservation; the separate impulse test checks visible bloom response.

With `--debug-full-redraw`, the clean warm five-second Gaussian window presented 313 frames and averaged 5.29 ms for frame composition through SDL present return (7.93 ms maximum). A corresponding legacy window presented 313 frames and averaged 5.33 ms (6.65 ms maximum). Earlier Gaussian cold windows varied widely, including a 100.72 ms maximum during initialization; one first-run window also averaged 24–65 ms before the clean repeat. These offscreen software/driver measurements do not establish physical display scanout or a stable cold-start budget. Gaussian and GPU presentation remain separately opt-in.

## Cold-frame attribution

A temporary timing probe in the same 448×272 hidden GL test measured 11.56 ms to create the SDL GL context, 28.61 ms to initialize the Modern backend (including shader link and targets), and 33.63 ms for the first material/HDRI upload. The first Gaussian presenter call took 0.65 ms versus 0.26 ms for 30 warm calls. The three setup stages account for about 74 ms before first render, consistent with the earlier ~81 ms legacy cold frame. The Gaussian presenter adds less than 1 ms in this isolated test; the live 100.72 ms maximum is an outlier of the broader cold initialization path, not evidence of a persistent Gaussian cost. Moving context and upload into the first preview's startup path would shift the same work earlier without removing it, so no prewarm behavior was added. The timing probe was removed after measurement.
