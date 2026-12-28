# PC34 Modern wall ornaments

The opt-in `FIRESTAFF_DM1_MODERN_WALL_ORNAMENTS=1` path requires
`FIRESTAFF_DM1_MODERN_GENERAL_STATIC_OWNERSHIP=1`,
`FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP=1` and
`FIRESTAFF_DM1_MODERN_SOURCE_SURFACE=1`.

The PC34 F0107/F0791 raster records opaque source palette indices after
scaling, clipping, mirroring and palette mapping. Later wall and object
writes clear that ownership. A final indexed-frame comparison removes
pixels whose colors were subsequently changed. Equal-valued later writes
remain ambiguous. CPU and GPU shade the surviving source colors on the
scene surface and check the resulting material mask before presentation.

The path admits a wall sensor only when its source draw receipt matches.
With the general floor, creature or projectile draw bindings enabled,
co-visible cutouts can be admitted when their opaque pixels are disjoint
from the wall page. Overlapping pixels and missing draw lists retain
Classic presentation. Every admitted material mask is checked after rendering.
Readable inscriptions require the additional
`FIRESTAFF_DM1_MODERN_WALL_INSCRIPTIONS=1` opt-in. The ornament page captures
the native wall patch and M648 glyph writes. English PC34 uses
[M712 and C735](../parity/DM1_PC34_DOSBOX_HALL.md) for the patch.
The GL inscription probe renders at 896×544 and checks the 448×272
diagnostic grid. Translated
host glyphs, missing material and overflow retain the original presentation.

The focused original-media test uses
`FIRESTAFF_DM1_WALL_ORNAMENT_HOST_PROBE=1`. Two public turns and a
controlled map 0 pose verify source color and material ownership. With
`FIRESTAFF_DM1_WALL_ORNAMENT_GPU_PROBE=1`, the controlled pose also
checks the hidden GPU mask and CPU/GPU ornament color agreement.
The same test with `FIRESTAFF_DM1_WALL_INSCRIPTION_HOST_PROBE=1` checks
native text on maps 3 and 6. Adding
`FIRESTAFF_DM1_WALL_INSCRIPTION_GPU_PROBE=1` verifies both GPU masks.
This is a bounded visual test and does not establish full dungeon parity.

The static and ornament pages expire when the party pose or game tick changes.
The original-media pose probe checks stale-page rejection before another draw.

The original-media `m11_dm1_pc34_wall_dynamic_host` regression checks two
wall/floor views and one wall/creature view. Set
`FIRESTAFF_DM1_WALL_DYNAMIC_GPU_PROBE=1` for the hidden OpenGL creature
check or `floor` for the floor check. Both compare exact material masks.
Set it to `all` to check all three poses on the hidden OpenGL backend.
The GL source-surface path also supplies the virtual boundary wall when a
corridor meets the edge of the renderer grid, matching ReDMCSB DUNGEON.C
F0151. Overlapping source cutouts remain guarded.

## Front manacles

On admitted Modern PC34 views, the 92×52 G332 source image supplies
the mask for the manacles. Native colors 1, 2, 13 and 15 mark raised
metal fittings. A 3×3 Sobel gradient tilts their normals by at most
0.24 per axis. The plank uses colors 3, 5 and 12 on native rows 6–16
and a flat rough finish so wall joints cannot show through it. These
material choices are visual interpretations of the original palette.
Ambiguous dark accents keep the previous wall lighting.

The F0107 blit binds each sample after clipping and palette mapping.
Later writers and stale pages invalidate relief alongside the original
ornament mask. The source colors, depth and material ID remain unchanged.
The CPU and OpenGL paths use the same packed slopes. The side view,
progressive fallback and opt-in wall calibration paths remain unchanged.

The original-media wall probe includes a controlled fully lit view on
map 4 at (28, 10) facing east. It checks all 1,618 opaque source pixels,
414 metal samples and 721 timber samples. The GPU probe checks both
backends at the native 896×544 viewport against the expected normals.

For full-size G332, both backends finish with the same inward-only
corner filter after tone mapping. An eligible source sample must have
replaced a wall directly, remain an ornament at presentation and have
three wall neighbours on the exposed corner. The filter samples RGB
from the two adjacent wall edges only after native material checks.
It preserves the central samples and at least one eighth of each
corner sample's original color. No alpha, material, depth or source
framebuffer changes are made. A 4× source-scale probe checks 444
affected samples at 148 convex corners and rejects stale frames,
Original mode, unknown neighbours and competing native materials.

## Front hook

The 28×28 PC34 G268 hook uses the same guarded material path. Native
colors 3 and 5 mark the timber plate. The iron mask includes color 12
in the screws and hook, with the right and bottom rim of the plate
excluded. These material assignments interpret the original image.
The full-size corner pass operates only below the plate, from row 20.
The side graphic G267 and unverified views retain their prior rendering.

The fully lit original-media probe uses map 0 at (11, 6) facing east.
It checks all 490 opaque samples, including 152 metal and 285 timber
samples. Eight corners soften across 24 native samples at 4×. The
same stale-page and competing-writer controls apply to both fittings.

## Front wood-mounted ring

The 28×26 native G272 image distinguishes the black loop from its
grey shadow. The metal treatment includes the dark loop, bright
bracket and screw heads. The plate uses native colors 3, 5 and 8,
including its red mark. These material assignments interpret the
PC34 palette. Only the exposed loop below row 18 receives inward
corner filtering, with the same wall and material checks as the hook.

The fully lit map 0 probe at (9, 12) facing east checks all 522 opaque
samples, including 178 metal and 263 timber samples. At 4× the filter
touches 39 native samples on 13 corners. The side graphic G271 and
fallback rendering remain unchanged.

### Modeled G272 fitting

Ordinary Modern presentation places a Bob mesh on the solid D1C wall
after authenticating the full 28×26 G272 against the cached PC34 art,
the final indexed framebuffer and the F0107 owner page. ReDMCSB
`DUNVIEW.C` lines 3922–3924 draw the ornament and register the
clickable rectangle. The mesh leaves that rectangle and all game data
unchanged. The loop, silver collar, rivets, timber grain and red mark
are modeled surfaces. The narrow C13 strip at x12–15 above and below
the plank belongs to G272. The mesh keeps the original painted shadow
beneath it and cannot write outside the native coverage.

`wall_ring_check` in `test_m11_dm1_modern_progressive_real.c` walks
from the entrance to (9,12,E) using normal directional inputs. With the
original English PC34 media, CPU and OpenGL each changed 7,974 of
8,352 eligible samples at 1280×800 against the bevel reference.
Every other pixel, including the HUD, stayed identical. A changed
cached source sample restored the reference and turning away invalidated
the old page. Set `FIRESTAFF_DM1_MODERN_WALL_RING=0` for the bevel
comparison. Other distances, G271, mixed-primitive scenes and the
progressive fallback retain their existing ornament treatment.

Regenerate the 2,698-vertex, 5,064-triangle mesh locally with Bob.

```sh
python3 tools/bob/export_dm1_wall_ring.py --work-dir .codex-scratch/wall-ring \
  --output src/engine/dm1_modern_wall_ring_mesh.inc
```

## Front iron ring

The 20×28 G280 ring has no timber backing. The native image uses
black for both the loop and the offset shadow. The metal treatment
includes colors 1, 2, 13 and 15 and only those black samples with
four opaque axial neighbours. Grey and exposed black samples retain
their existing wall lighting. This is a conservative interpretation of
the original palette. Full-size corner filtering starts on row 9.

The map 5 probe at (28, 22) facing east checks all 280 opaque samples,
including 196 metal samples. The inward filter covers 30 convex
corners, or 90 native samples at 4×. The central transparent opening
and side graphic G279 are unchanged.

## Front lion fountain

The 96×56 G330 image has a carved face above a basin. A Sobel filter
estimates shallow stone relief from the native grey ramp before palette
reduction. CPU and GL use a rough dielectric finish for the carving.
The blue and cyan samples on rows 37–40 represent a level water surface
with lower roughness. These are shading choices based on the original
image. The wall depth, source colors and interaction logic stay intact.

The fully lit map 1 probe at (1, 22) facing east checks all 2,323
opaque samples. The main image includes 2,214 stone and 75 water
samples. A disconnected 34-sample strip in columns 90–95 retains
its original lighting and outline. The guarded corner pass covers
258 native samples at 4×. The side graphic G329 remains unchanged.

## Front ghoul head

G334 uses the same native grey ramp as the carved part of G330. Its
88×55 image supplies the relief gradient and silhouette. The horizontal
gap across the forehead is present in the original image as a complete
row of C10 at zero-based row 26. The renderer leaves the wall visible
through that gap. The side graphic G333 remains unchanged.

The map 3 probe at (24, 29) facing east checks all 2,861 opaque samples.
At 4× the inward filter covers 342 native samples on 114 convex corners.
CPU and OpenGL retain the full original mask.

## Front square alcove

G262 is a 90×56 image with a transparent first column. At full size,
the Modern renderer uses the same grey ramp as G330 and G334. It
estimates inward-facing normals for the jambs, top and sill from the
dark seams around the back of the recess. The square lip keeps its
original outline. The shading leaves depth, interactions, side art
and scaled views unchanged.

On PC34 map 4 at (28, 18) facing east, the earlier lighting projected a
wall joint across the back. A 1280×800 comparison showed 76,060 changed
pixels inside the 4,984-sample mask and none outside. CPU and GL agreed
on the entire mask.

On map 2 at (4, 17) facing east, the native F0115 alcove pass writes
G582 over G262. Five of its 28 opaque pixels share the palette index of
the stone below. The native item blit clears ornament ownership on each
opaque write, including these matches. The test checks the exact mask
against G582 and verifies that the remaining 4,956 stone samples retain
their relief. This checks source ownership without changing which views
qualify for Modern presentation.
