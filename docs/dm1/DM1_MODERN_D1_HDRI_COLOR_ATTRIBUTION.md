# PC34 D1 door color attribution (optional Modern GL fixture)

This is a read-only material probe, not a live door parity receipt. The
fixture uses original PC34 `GRAPHICS.DAT` panel G248 (96×88), a 448×272 hidden
GL viewport, D1 vertical travel state 3, exposure 1, and the optional
synthetic 128×64 HDRI with FNV-1a `f5bbd5f224080b50`. The source panel and
the HDRI are separate inputs; the HDRI is authored synthetic preview art.
No original media or generated frame is stored in Git.

The palette-index to RGBA conversion is byte exact for checked source
pixels. GL uploads the panel to a 64×64 texture with nearest source picks,
then samples linearly. Reconstructing that upload gives 14.46/255 RGB MAE
over the entire 96×88 source panel (95th percentile 72.14 at sharp edges),
but the 146-gray field's uploaded median remains 146. Resampling therefore
does not explain the field's large brightness change.

| D1 state-3 gray field, 2,147 projected samples | Median linear HDR RGB | Median ACES-like displayed RGB |
| --- | --- | --- |
| Constant environment, no HDRI | (0.0221, 0.0281, 0.0401) | (34, 41, 53) |
| Explicit synthetic HDRI, diffuse irradiance shader | (0.0641, 0.0567, 0.0513) | (74, 68, 63) |

The HDRI raises full D1 panel mean linear radiance from 0.0261 to 0.0498.
Source gray 146 corresponds to approximately 0.293 linear RGB after the
fixture's sRGB decode, and would display near 174 if sent through its tone
curve without lighting. The measured difference is dominated by the PBR
lighting and environment response. Tone mapping converts that existing
radiance difference into displayed values; no separate exposure adjustment
occurs in this fixture. The red/blue shift under HDRI confirms that the
environment affects the panel's material, not its indexed palette.

The synthetic environment, sparse scene, opposite-side fixture camera, and
incomplete source-authored material data prevent a direct comparison with
the original DOSBox-X door pixels. This measurement does not justify
calibrating the shader to the unlit palette or opening the live GPU door gate.

Reproduce with `test_dm1_modern_door_panel_gl`, setting
`FIRESTAFF_DM1_PC34_ARCHIVE` to the local original PC34 archive,
`FIRESTAFF_DM1_DOOR_PANEL_PREVIEW_DIR` to a build-local directory, and
`SDL_VIDEODRIVER=offscreen`. For the second run set
`FIRESTAFF_DM1_SYNTHETIC_HDRI` to
`assets-v2/dm1/modern-hdri-preview/synthetic_atrium.pfm` using an absolute
path. Raw HDR capture is limited to `gpu-d34.pfm` in the preview directory.
