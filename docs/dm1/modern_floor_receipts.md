# PC34 Modern floor-item receipts

`FIRESTAFF_DM1_MODERN_FLOOR_RECEIPTS=1` binds visible PC34 floor-item
sprites from the same frame's F0115 draw receipts. Enable
`FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP=1` alongside it. The general static
page can be enabled with `FIRESTAFF_DM1_MODERN_GENERAL_STATIC_OWNERSHIP=1`.
The older named-pose floor trials must be disabled when using this path.

The renderer checks each receipt against its live Thing and map coordinates,
preserves the source rectangle and transparency, and rejects incomplete or
overflowing lists. The rendered material mask must also match the source
cutouts. Geometric occlusion or later source draws can make this uncertain,
so those frames retain the original presentation. The separately verified map 1 pile pose can use
`FIRESTAFF_DM1_FLOOR_WEAPONS_SOURCE_PAGE=1` for its sensor and door handling.
Other sensor-bearing or unsupported views still require source ownership.

The local English DOS PC3.4 original-media pile test compares the general
sprite ownership mask with the named-pose implementation and checks the
general static page. It also exercises ordinary item pickup and inventory
ownership. A hidden OpenGL context verifies the same floor-item mask on GPU
with zero owner mismatches. The test restores its SDL context before the
second GPU draw.

Four additional controlled camera poses on map 1 check actual source
identities and projected alpha against CPU material ownership. The masks
contain 160, 52, 160 and 4,568 pixels respectively, with zero mismatches.
Enable FIRESTAFF_DM1_FLOOR_RECEIPTS_HOST_PROBE=1 in the focused original
PC34 projectile-impact test to run these checks. This covers the tested
poses and does not establish full dungeon or emulator parity.

On map 0 the same probe admits the original item at (1,16,W), and rejects
the (1,17,W) and (2,17,W) views where the geometric renderer hides part of
the source cutout.

The map 1 floor color study also applies to the receipt path when
`FIRESTAFF_DM1_MODERN_SOURCE_SURFACE=1` and
`FIRESTAFF_DM1_MODERN_MAP1_FLOOR_CALIBRATION=1` are enabled.
