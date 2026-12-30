# Modern dungeon stone grain

The live DM1 view now uses [carved stone](modern_carved_stone.md) instead.
This page describes the shared materials of the CPU renderer and of
`FIRESTAFF_DM1_MODERN_STONE=0`.

The dungeon uses the [Rock 01 scan](https://polyhaven.com/a/rock_01) from
Poly Haven under [CC0](https://polyhaven.com/license). The original
palette, masonry joints and source-owned boundaries remain intact.
The scan contributes surface normals, centered pigment variation and
roughness variation at a larger scale than individual mineral grains.

The packed 128 × 128 tile is bilinearly expanded into the existing
stone material maps. The normal map alpha stores the scan roughness.
The renderer applies this detail to procedural stone materials and
fades it between two and six world units. Custom material maps retain
their own finish. CPU and OpenGL use the same tile and coordinate scale.
The scan does not reconstruct missing geometry or replace source joints.
Modern uses smooth cubic interpolation for source-owned stone luminance and
floor relief. The four source taps remain restricted to the same surface
owner, preserving the visible boundaries while giving joints a softer bevel.
The older presentation and ornament sampling retain their existing behavior.

## Close stone surfaces

Modern samples the same rock scan in two perpendicular directions. Each
normal rotates back to the original tangent basis. The fine detail uses
world coordinates before the height trace, which keeps the scan from
stretching into streaks across an oblique wall. The two samples share the
same material texture and add no texture uploads. The new layer can change
local pigment by at most half its previous value. It leaves the original
source luminance, joint pattern, roughness and ownership masks intact.

On built-in masonry the fine layer repeats four times per cell. It fades
between 1 and 2.25 cells from the camera. G78 uses 2.5 repeats per cell,
or 320 scan rows. The PC34 floor can cover a nearer wall, so both renderers
use the floor projection to measure the visible detail. At camera height
0.5 the projected row spacing in pixels is approximately
`2 × focal × verticalRaySlope² / 320`. The detail fades in between 0.05 and
0.37 pixels. Supersampled OpenGL colour uses the final frame width.
CPU bilinear sampling approximates the contrast reduction of OpenGL
minification by scaling with the square root of the spacing below one
pixel. Small differences in grain are expected.

A synthetic four-direction test measures horizontal and vertical normal
variation on the same stone wall. The ratio was 1.16 on CPU and 1.13 in
OpenGL for all four faces. A deliberately incorrect supersampling width
tripled contrast on a sloping floor and failed the test.

The original English PC 3.4 archive and offscreen 1280 × 800 presenter
gave the following checks with default lighting and depth of field.

- In the first Mummy fight on map 1, CHANI held a lit torch at tick 446.
  At screen x=36–186, y=155–166 there were 37 stone samples whose entire
  5 × 5 neighbourhood was palette colour 13. Across the 444 pairs of
  vertically adjacent output pixels inside those samples, the mean
  absolute red difference rose from 0.75 to 2.88 on CPU and 0.82 to
  2.72 on OpenGL. The mean RGB level across output x=144–751, y=616–675
  changed by less than 1.4 in either renderer. Depth of field still
  softens the floor near the Mummy's feet.
- For the map 8 Vexirk 0x103b in profile, the apparent dark rectangle
  between walls belongs to the original floor. ReDMCSB `STARTUP2.C`
  and `DUNVIEW.C` F0098 set up the 224 × 136 viewport. The PC34 G79
  ceiling covers 39 rows and G78 fills the remaining 97. All 330 samples
  at viewport x=44–58, y=39–60 had floor ownership and original colour
  zero. The interior stayed black in both presenters.
- In the controlled map 11 LIGHT0 view at (26,13,W), the original G78
  face, sides and crack measured 161, 163 and 145 in mean red on CPU
  and 160, 162 and 143 in OpenGL. Neither renderer produced an isolated
  highlight in the 7,332 floor samples under the Oitu.

These comparisons use the engine's original indexed frames and live
Modern presentation. They do not establish emulator parity for lighting.

## Sloping wall edges

PC34 draws walls over the floor and ceiling on a 224 × 136 grid. At
1280 × 800, each step in a diagonal outline became a four-pixel stair.
Modern now uses the original wall and adjacent floor or ceiling owners
to estimate how much of each output pixel the edge covers. This applies
to built-in stone at even scene scales from 4× through 12×.

The estimate follows the same pair of source surfaces up to two columns
in either direction. A missing owner or a jump of more than one row ends
the search. The final color blend reaches at most half a native cell.
Both ends of each tap must still have the expected material. Foreground
materials stop the blend. The indexed image, ownership, depth, hit areas
and temporal history stay unchanged.

OpenGL carries material IDs in the alpha channel of its private color
transfer, then writes opaque alpha while reversing rows for the caller.
The CPU uses its material buffer directly. Both paths use the same
integer coverage calculation after tone mapping.

In the original-media CHANI torch encounter on map 1 at (6,0,S), tick
446, the wall meets G78 one row higher per column at x=34–42. Over
36 output columns the summed absolute error in this slope fell from 51
to 11 pixels on both CPU and OpenGL. The check requires a contrasting
edge, the original source owners and opaque output. A separate test
covers mirrored slopes, ceiling contact, flat edges and foreground
materials at either end of the blend. Larger discontinuities in the
source outline remain visible.

## Reproducing the tile

To reproduce the tile, download the 1K [diffuse](https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/rock_01/rock_01_diff_1k.jpg),
[normal](https://dl.polyhaven.org/file/ph-assets/Textures/png/1k/rock_01/rock_01_nor_gl_1k.png)
and [roughness](https://dl.polyhaven.org/file/ph-assets/Textures/png/1k/rock_01/rock_01_rough_1k.png)
files into a directory as `Diffuse.jpg`, `nor_gl.png` and `Rough.png`.
With Pillow 12.3.0, run

```sh
python3 tools/bake_dm1_rock_grain.py "$INPUT" include/dm1_modern_rock_grain.inc
```

The baker checks the source SHA-256 digests. The original files are
unnecessary for normal builds.
