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
`FIRESTAFF_DM1_MODERN_WALL_INSCRIPTIONS=1` opt-in. The native G202 wall
patch and M648 glyph writes are captured with the ornament page. Translated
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
