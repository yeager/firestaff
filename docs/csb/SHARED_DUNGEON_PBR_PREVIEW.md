# CSB shared dungeon PBR materials

The Linux OpenGL V2.2 viewport loads the shared DM1/CSB dungeon study
from assets-v2/environment/shared-dungeon-pbr-v1/maps in developer builds.
Installed builds look under share/firestaff/csb relative to the executable.
Original presentation is unaffected.

Set FIRESTAFF_CSB_PBR_DIR to an absolute directory to override the bundled
maps. An empty value selects source materials. Missing or incomplete maps
retain the source material path.

The renderer loads base color as sRGB and normal and ORM as linear data.
The mipmapped arrays use the exported floor and door maps and a generated
rock surface for walls and ceilings. Wall grain is rotated to avoid a
visible match with the ceiling. The original artwork supplies the masonry
joints. Source alpha still controls holes and cutouts.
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

## Modern scene resolution

Modern defaults to native scene resolution. Set `FIRESTAFF_CSB_RENDER_SCALE`
to a value from `0.5` through `1.0` before starting Firestaff to render the
HDR scene at a lower resolution. For example, `0.75` renders each scene
dimension at 75 percent. The display pass still writes the requested output
dimensions. Invalid values use native resolution. Original mode is unaffected.

The scaled scene uses linear filtering. Fine geometry and depth effects can
lose detail at lower scales. The setting is read when the CSB viewport opens.

The original-media GL probe supports `--check-live-scale` and
`--bench-readback`. For the latter, set `FIRESTAFF_CSB_BENCH_SCENE_SCALE`
to compare scene scales at 3840x2160 and 3840x1080.

## Normal filtering

Shared normal maps retain their filtered vector length before
normalization. A shorter vector indicates variation within the sampled
footprint. The shader adds bounded variance to GGX alpha squared and
converts the result back to perceptual roughness. This reduces narrow
specular highlights where normal detail is unresolved. Source atlas and
unmipped actor materials keep their existing roughness response. Mipmapped
actor details use the same normal-length filtering as shared materials.

A one-pixel OpenGL test exercises the production GLSL with unit,
shortened and bounded normals. The original F31E/J viewport probes also
run with the bundled maps. These checks cover shader arithmetic and
rendering, with interactive highlight stability still requiring review.

## Texture resolution

Modern requests 2048-pixel shared PBR layers when either the output width
reaches 3840 or the height reaches 2160. Smaller outputs use 1024-pixel
layers. Set `FIRESTAFF_CSB_PBR_RESOLUTION` to `1024` or `2048` to
override this choice when the viewport opens. A failed large upload
retries at 1024. Resampling the exported maps cannot add detail absent
from that artwork.

The 2048-pixel generated rock surface blends finer diagonal grain into
the height field. Its color, normal and occlusion maps share this detail.
The ceiling filter accounts for the higher frequency at grazing angles.
Wall parallax travels at most a quarter of a source texel across both
axes combined to avoid splitting narrow mortar joints.

With a visible focus subject the viewport uses a virtual f/3.2 aperture
at its default strength of 0.65. This keeps more of the nearby masonry
in focus and gives less background separation at the same strength.
The aperture and relief are Modern presentation choices.

Three four-layer mipmapped RGBA arrays require approximately 256 MiB at
2048 and 64 MiB at 1024, excluding other render targets and temporary
CPU allocations. The focused GL test loads both resolutions and verifies
unloading. On the local default driver, a five-frame 4K corridor benchmark
measured 71.89 ms at 1024 and 72.26 ms at 2048 at native scene scale.
This short static sample does not establish sustained frame rates.
