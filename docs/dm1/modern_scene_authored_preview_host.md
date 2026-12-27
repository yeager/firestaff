# Opt-in Modern PBR and HDRI preview

The Modern DM1 viewport can use the authored synthetic preview maps and
equirectangular HDRI when both absolute manifest paths are supplied:

```sh
FIRESTAFF_DM1_MODERN_3D=1 \
FIRESTAFF_DM1_MODERN_PBR_PREVIEW_MANIFEST=/path/to/modern-pbr-preview/pbr_preview_manifest.json \
FIRESTAFF_DM1_MODERN_HDRI_PREVIEW_MANIFEST=/path/to/modern-hdri-preview/manifest.json \
firestaff --game dm1 --platform pc --presentation-mode v22
```

The host verifies the exact checked preview manifest bytes, all nine PNG
hashes, and the PFM hash once per path pair. It binds both assets together
after admission. A missing, changed, or incomplete pair keeps the procedural
scene maps and environment. The bundle does not use or promote the V2.2
reviewed source-art gate. Classic presentation, gameplay, and HUD remain
source owned. GPU rendering still requires its separate
`FIRESTAFF_DM1_MODERN_GPU=1` flag.

## Original-media check

The offscreen SDL run used original PC34 `GRAPHICS.DAT`, map 0, party
`(1,3,W)`, a 640×400 presentation, and a 448×272 Modern viewport. The
admitted CPU bundle changed the viewport versus procedural rendering by
RGB mean absolute error 17.17/14.36/16.56. A rejected HDRI manifest path
produced a pixel-identical full frame to the procedural baseline. The HUD
pixels were identical in every captured mode. At the same pose, admitted
CPU and opt-in GPU viewport images differed by RGB mean absolute error
3.69/2.66/5.74.

The app's five-second `frame-compose-present-call` windows reported average
and maximum milliseconds of 16.28/17.76 procedural CPU, 19.33/31.63
admitted CPU, and 14.01/86.31 admitted GPU. The GPU maximum includes cold
initialization and upload; these aggregate receipts are not warm-frame
percentiles. The preview remains opt-in because admitted CPU exceeded the
16.7 ms frame target in this run.

## CPU stage profile and HDRI lookup

A bounded live profile of 22 stable Modern frames at `(1,3,W)` measured
median scene/postprocess/present times of 10.329/4.799/0.248 ms with
procedural materials and 12.617/4.860/0.258 ms with admitted PBR+HDRI.
The added time is in CPU scene shading. The manifest pair is checked only
when it changes, and admitted assets are read once; no asset disk I/O occurs
per frame.

The frame-local diffuse environment lookup cache reuses the exact sampled
HDRI color for repeated normal directions. It leaves per-pixel reflection
sampling unchanged. In a repeat 22-frame admitted run, scene median was
12.175 ms and full render/present median was 17.312 ms versus 12.617 and
17.867 ms before the cache. The full 640×400 screenshot was pixel-identical.
A deterministic 448×272 synthetic HDR frame had the same FNV-1a hash
`51bf69c895e84469` in uncached and cached builds. The admitted CPU preview
still exceeds the 16.7 ms target and stays opt-in.

## Stable TAA blur comparison

A separate original-media 22-frame stable corridor run used the zero-velocity
blur fast path with TAA enabled. TAA with motion blur strength zero measured
median scene/postprocess/present/total 10.078/6.323/0.272/16.707 ms, worst
total 17.294 ms. TAA with strength 0.20 measured
10.147/6.333/0.239/16.697 ms, worst total 18.018 ms. The two final
640×400 frames were pixel-identical because the stationary view's resolved
velocity did not move blur samples to a different pixel. The host therefore
keeps motion blur disabled under TAA; moving-camera quality needs separate
measurement.
