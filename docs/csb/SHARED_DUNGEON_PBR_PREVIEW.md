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

The focused original-media GL probe can exercise loading and restoration
with `FIRESTAFF_CSB_PBR_TEST_DIR` set to the same directory. It checks
that the preview changes the rendered frame, a failed load preserves the
active preview, and unloading restores the source frame. Set
`FIRESTAFF_CSB_PBR_CAPTURE` to a private PPM path to inspect the preview.
