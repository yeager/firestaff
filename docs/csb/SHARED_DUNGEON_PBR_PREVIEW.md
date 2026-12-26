# CSB shared dungeon PBR preview

The Linux OpenGL V2.2 viewport can sample the shared DM1/CSB dungeon
study in `assets-v2/environment/shared-dungeon-pbr-v1/maps`. This is an
explicit developer preview. Set `FIRESTAFF_CSB_PBR_DIR` to the absolute
path of that directory before starting Firestaff. Original presentation
is unaffected.

The renderer loads base color as sRGB and normal and ORM as linear data.
It resamples the 2048px exports to 1024px mipmapped array layers to limit
GPU memory use. Floor, ceiling, wall and door atlas regions select the
corresponding material. Source alpha still controls holes and cutouts.
Actors, pits and fields retain their source-derived materials.

An incomplete or invalid pack leaves the source materials active. The
study has no runtime dependency on Blender or the offline map generator.
Visual review of seams, material scale and full interactive gameplay
remains open.

For the optional generated HDR lighting study, set `FIRESTAFF_CSB_HDRI`
to the absolute path of
`assets-v2/environment/shared-dungeon-hdri-v1/dungeon-light.pfm`.
The renderer averages the linear image into its 64 × 32 environment and
uses the existing diffuse and GGX prefilters. Invalid input retains
source-derived lighting. The study's bright values are artistic estimates
from generated artwork. They are not measured radiance.
The panorama rotates with the party's cardinal direction so that its
lighting remains in the same world orientation when the party turns.
HDR environments also enable inverse-square attenuation for the
camera-mounted preview lantern. The denominator is limited to 0.25
scene units squared near the camera to avoid singular highlights.
Source-derived environments retain their previous direct lighting.
The lantern intensity and scene scale are artistic calibration values.

Set `FIRESTAFF_CSB_HDRI_TEST` to the PFM path when running the focused
GL probe to verify high radiance, rejection, lighting changes and source
restoration.

The focused original-media GL probe can exercise loading and restoration
with `FIRESTAFF_CSB_PBR_TEST_DIR` set to the same directory. It checks
that the preview changes the rendered frame, a failed load preserves the
active preview, and unloading restores the source frame. Set
`FIRESTAFF_CSB_PBR_CAPTURE` to a private PPM path to inspect the preview.
