# PC34 D1–D3 panel mask fixture

The optional hidden-GL fixture now projects authenticated PC34 C696/F0635
panel blits at twice the source viewport size (448×272). It reads G248,
G247, and G246 from the local original PC34 `GRAPHICS.DAT`, builds an
expected opaque mask from each clipped source rectangle and palette index
10 transparency, and compares every pixel with GL material ID 15. The
fixture uses one door in an otherwise sparse scene. The live host never
sets `panelPreviewMaterialId`, so none of this changes its door gate.

At one-cell D1 distance, all split and vertical states 1–4 match exactly,
including the closed state. The original DOSBox-X D1 vertical state-3
receipt separately confirms the source panel and classic viewport. At
two-cell D2 distance, all eight tested split and vertical masks also match
exactly. These are source bitmap and C696 destination receipts, not
emulator captures for the D2 states.

| Depth and motion | State 1 source / missing | State 2 | State 3 | Closed state 4 |
| --- | ---: | ---: | ---: | ---: |
| D1 split | 8,700 / 0 | 17,052 / 0 | 25,404 / 0 | 33,024 / 0 |
| D1 vertical | 4,060 / 0 | 8,708 / 0 | 13,356 / 0 | 17,816 / 0 |
| D2 split | 4,012 / 0 | 7,788 / 0 | 11,564 / 0 | 15,104 / 0 |
| D2 vertical | 2,104 / 0 | 4,128 / 0 | 6,152 / 0 | 7,840 / 0 |
| D3 split | 1,360 / 306 | 3,184 / 714 | 5,008 / 1,122 | 6,680 / 1,320 |
| D3 vertical | 1,096 / 792 | 1,928 / 728 | 2,728 / 728 | 3,608 / 904 |

No state has a false-positive panel pixel. Every missing D3 pixel is above
row 75, where the physically modeled ceiling occludes the source's D3
panel projection. The focused test asserts that classification and fails
if D3 begins losing pixels below the ceiling. Drawing the panel through
the ceiling merely to match the 2D C696 overlay would break 3D depth, so
the live GPU door gate remains closed for D3 and other unverified states.

The source panel's left-to-right orientation depends on the viewing axis:
west-facing X slabs and south-facing Z slabs reverse the geometric U axis.
The native source-resolution panel texture keeps index-10 transparency
exact. A 0.001-cell fixture-only depth advance lets source panel blits
appear over the stone lintel at D2, matching the source draw order without
changing the default live door geometry. The projection constants are
calibrated for this fixture's FOV and depth cells; lighting, surround art,
door buttons, neighboring walls, and actual D2/D3 emulator poses remain
outside this receipt. No original media or rendered frames are committed.
