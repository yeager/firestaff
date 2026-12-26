# PC34 source-light comparison for Modern

The original PC34 light receipt is scene dependent. The current Modern host
uses a synthetic HDRI, directional light, and atmosphere whose energy does not
follow the source palette. An illumination adjustment must be checked against
both dark and torch-lit source views before it can become a default.

| Original-media view | Source light | Palette | Modern admission | Measured source-to-Modern RGB |
| --- | ---: | ---: | --- | --- |
| Mummy T447, map 1 `(6,0,S)` | 0 | 5 | Yes | Static MAE 49.181/255; floor 68.007 |
| Mummy T448, map 1 `(5,0,S)` | 0 | 5 | Guarded opt-in | Viewport MAE 40.410/255; floor 67.116 |
| HoC stair descent with the original equipped torch, map 1 `(3,1,N)` | 100 | 0 | No | No valid Modern RGB comparison |

T448 has 91,496 wall pixels at MAE 35.928, 20,584 floor pixels at
MAE 67.116, and 9,776 ceiling pixels at MAE 26.125. CPU and GPU Modern
material and object IDs agree exactly in this view. The source palette is a
valid zero-light state, so the brightness difference is real.

A private T448-only irradiance sweep reduced viewport MAE to 4.160 by setting
all Modern light and environment energy to zero. That produced a black scene
and lost source spatial detail. Scaling static albedo alone did not close the
gap: even zero albedo left MAE 25.102 because environment, fog, and specular
terms remained. Neither result supports a production scalar calibrated to a
single dark pose. The authenticated lit HoC pose currently fails Modern host
admission, leaving the lit-side regression unmeasured. Keep the existing
illumination policy until a lit source view is admitted and compared.

Reproduce the dark-view comparison with the original PC34 archive using
`FIRESTAFF_DM1_T447_MODERN_ART_PROBE=1` plus
`FIRESTAFF_DM1_T447_LIVE_CAPTURE_DIR`, and the T448 host trial with
`FIRESTAFF_DM1_MUMMY_RETREAT_PROBE=1`, `FIRESTAFF_DM1_T448_HOST_TRIAL=1`,
`FIRESTAFF_DM1_MODERN_SOURCE_MUMMY_MESH=1`, and
`FIRESTAFF_DM1_MODERN_T448_SIDE_WALL=1`. The HoC torch receipt comes from
`test_m11_dm1_hoc_stair_torch_pc34` with `FIRESTAFF_DM1_DATA_DIR` set to the
same archive. The private sweep is diagnostic evidence, not a production
feature.
