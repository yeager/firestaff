# CSB shared dungeon PBR materials

The Linux OpenGL V2.2 viewport loads the shared DM1/CSB dungeon study
from assets-v2/environment/shared-dungeon-pbr-v1/maps in developer builds.
Installed builds look under share/firestaff/csb relative to the executable.
Original presentation is unaffected.

Set FIRESTAFF_CSB_PBR_DIR to an absolute directory to override the bundled
maps. An empty value selects source materials. Missing or incomplete maps
retain the source material path.

The renderer loads base color as sRGB and normal and ORM as linear data.
It resamples the 2048px exports to 1024px mipmapped array layers to limit
GPU memory use. Floor, ceiling, wall and door atlas regions select the
corresponding material. Source alpha still controls holes and cutouts.
Supported GPUs use up to 8× anisotropic filtering for the shared maps.
Other devices retain trilinear mip filtering.
Actors, pits and fields retain their source-derived materials.
The floor, ceiling and wall colors are tinted toward the active source
palette while retaining the shared maps' luminance detail. Iron doors
retain more of the shared material color.

The generated HDR lighting study loads from the same bundle. Set
FIRESTAFF_CSB_HDRI to an absolute PFM path to override it, or use an empty
value for source lighting. The developer copy is
assets-v2/environment/shared-dungeon-hdri-v1/dungeon-light.pfm.
The renderer averages the linear image into its 64 × 32 environment and
uses the existing diffuse and GGX prefilters. Invalid input retains
source-derived lighting. The study's bright values are artistic estimates
from generated artwork. The panorama rotates with the party's cardinal
direction so lighting remains in the same world orientation.

HDR environments also enable inverse-square attenuation for the
camera-mounted preview lantern. The denominator is limited to 0.25
scene units squared near the camera to avoid singular highlights.
Source-derived environments retain their previous direct lighting.
The lantern intensity and scene scale are artistic calibration values.

Visual review of seams, material scale and full interactive gameplay
remains open. The study has no runtime dependency on Blender.

Set FIRESTAFF_CSB_BUNDLED_TEST=1 to check automatic resource loading.
Set FIRESTAFF_CSB_BUNDLED_CAPTURE to a private PPM path to inspect the
bundled viewport.
Set FIRESTAFF_CSB_BUNDLED_BENCH=1 with the bundled test to time 60
repeated viewport draws, including readback. This measures a static
controlled pose after resource loading.
Set FIRESTAFF_CSB_HDRI_TEST to the PFM path for the focused GL probe to
verify high radiance, rejection, lighting changes and source restoration.
Set FIRESTAFF_CSB_PBR_TEST_DIR to exercise loading and restoration of the
shared maps. Set FIRESTAFF_CSB_PBR_CAPTURE to a private PPM path to inspect
the preview.
