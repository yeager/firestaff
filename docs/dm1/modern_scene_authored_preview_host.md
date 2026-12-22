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
