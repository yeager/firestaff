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

The current path admits a wall sensor only when its source draw receipt
matches. Frames with visible floor items, creatures or projectiles retain
the original presentation until their overlap ownership is integrated.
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
