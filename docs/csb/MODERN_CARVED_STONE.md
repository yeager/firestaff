# Carved stone in CSB Modern

CSB Modern draws walls, floors, ceilings, pit shafts, stairs and door frames
with the carved stone and the warm party light of DM1 Modern. See
[the DM1 page](../dm1/modern_carved_stone.md) for the stone itself. Both games
bake the same tiles (`src/engine/dm1_modern_stone_gl.inc`) and trace the same
relief (`src/engine/dm1_modern_stone_relief_gl.inc`). Original mode does not
change. `FIRESTAFF_CSB_MODERN_STONE=0` restores the earlier materials.

## Shader

`src/csb_gpu/csb_v22_carved_stone_glsl.inc` is compiled only when the viewport
asks for stone with `csb_v22_gl_renderer_set_carved_stone`. CSB has real 3D
geometry, so the relief works in map coordinates and needs no stone camera.
The light row of ReDMCSB PANEL.C F0337 still sets the brightness.

- **Stairs and alcoves.** The shader follows the view ray behind the wall, into
  [the same niches and stairs as in DM1 Modern](../dm1/modern_carved_stone.md#stairs-and-alcoves-with-real-depth).
  The viewport passes the wall faces that have one (G0192 for alcoves, F0172
  for stairs). It then leaves out the alcove decal, and the mesh shows a closed
  wall in place of a stair square. Things on a shelf stay in the plane of the
  wall, at their C2548 place. While the party stands on stairs, the mesh
  has rails that are level at the end of the flight and climb or drop behind
  the party, in place of G114 and G121. Without the stone, the older stair mesh remains.
- **Doors beside the view.** The source draws no jambs or button for D1L/R and
  D2L/R (F0110, F0119 to F0123), and nothing further out. The panorama shows
  these doors whole, so they get the jambs, the lintel and the button of the
  nearest door (C726, C727, C733 and C1953) at the plane of the panel. D3L and
  D3R keep their own zones. Buttons are metal and never stone.
- **Hidden pits.** F0124 draws an invisible pit with its own bitmap. That
  bitmap used to cover the whole square in one flat color. It is now a stone
  lid with a broken line around it.
- **Door fittings.** The ornaments of doors (F0111) are given a material by
  their set: gold (G443), timber (G444), black panels (G448) and iron (the
  others). Relief comes from the cutout and shading of the source picture.
  Locks and plates on walls keep their color, and gray masks take the grain of
  the stone. The barred windows G441 and G445 are openings in the door panel,
  set with `csb_v22_gl_renderer_set_door_windows`, so the room behind shows.
- **Locks and plates on side walls.** F0107 has a second, narrow graphic of each
  ornament for side walls, with only a few pixels. The carved stone hangs the
  front graphic there instead, turned with the wall (`turn_front_ornament`).
- **Moss.** The green of floor marks and wall ornament 33 has cushions and an
  uneven edge, with the numbers of DM1 Modern. Moss and slime do not get the
  extra light that keeps distant locks visible.
- **Teleporters beside the party.** C703 and C705 cover the edge of the view.
  The field stands on the side and on the front of its square.
- **Ra doors.** The rays of G257 are lightning with a white middle and a halo.
  The solid pass leaves the door out. `draw_energy_doors` adds its light after
  the creatures, over the scene behind it. The filter is the one of DM1 Modern
  (`dm1_modern_soft_pixels.c`).
- **Wood.** Doors and stair rails keep the grain of G251 with the hue of oak.
- Creatures, items and wall fittings stand in the same warm light.

The ceiling has gentler relief than walls and floors, because the carried light
almost grazes it. See "Ceiling" in `docs/dm1/modern_carved_stone.md`.

Pressure plates, grates and fire pits are modelled in the floor by the function
that DM1 Modern uses, `dm1_modern_floor_set_gl.inc`. `list_floor_sets` finds
their squares.

## Original bitmaps

Wall and floor ornaments use the smooth shapes of DM1 Modern
(`dm1_modern_soft_bitmap`), four texels for each source pixel. Teleporter and
flux cage tiles become soft points of light.

## Carried objects and panels

The game writes the carried object (IO.C F0702), and on Atari ST the arrow or
hand, into the source page. `M11_GameView_CsbModernCursor` lifts it off, and
`m11_csb_modern_cursor.c` draws it smooth above the 3D view and the HUD.
Before this, the dungeon returned to the original pixels while an object was
carried. A panel or menu suspends the GPU scene and does not close it, because
opening compiles shaders and bakes stone.

## Wall texts

ReDMCSB `DUNVIEW.C` F0107 shows a readable text only on the wall ahead and a
scribble on every other face. The carved stone shows the text itself on all of
them. `csb_v22_inscription_face_build` draws it as the party would see it from
the square in front of that face, and places it on the wall. The renderer
multiplies the light of the stone below with the depth of the cut and the
light on its edges, as DM1 Modern does. Japanese texts keep the scribble,
because their letters come from an external provider. So does the view without
carved stone.

## Checks

`csb_v22_carved_stone_gl` and `dm1_modern_soft_pixels` need no game files.
`m11_csb_modern_hud_real_en` carries a sword over the world and the HUD on the
original FM Towns files. For pictures, build `csb_modern_dungeon_capture`:

    SDL_VIDEODRIVER=offscreen ./csb_modern_dungeon_capture \
        FMTOWNS_ISO_DIR OUTPUT_DIR 1280 720 door:2:13:12:1:0

The case is `NAME:LEVEL:X:Y:DIRECTION:PALETTE`, and `map` prints the levels.
The output holds original graphics. Keep it out of Git. Software OpenGL (Mesa)
draws a thin line on the floor in some views because of its anisotropic
filter.

## Spells and explosions

Spells in flight and explosions are fire, lightning, magic, slime and clouds,
with the looks of DM1 Modern. Both games share the original bitmaps (DUNVIEW.C
F0115), which still give the color of each spell. They are drawn as volumes in
`src/csb_gpu/csb_v22_gl_volume.c`, sized by the kinetic energy or attack as in
F0115.

- Fire, lightning, magic and spell explosions light the stone around them,
  up to 1.5 squares away. Slime, poison and smoke give no light.
- An explosion on the party's own square surrounds the eye. The original fills
  the whole view with a pattern there (F0115:6025-6054). The middle stays open
  so that the dungeon can be seen.
- These views used to fall back to the original pixels: an explosion on the
  party's own square, a lightning bolt in flight, and spells over stairs, pits
  and doors.
- `FIRESTAFF_CREATURE_SKINS=` (empty) turns off all volumes, also these.

`csb_modern_dungeon_capture` can add one to a view: `NAME:LEVEL:X:Y:DIR:PALETTE:s80:1`
is a fireball one step ahead and `e0:0` is a fire explosion around the party.

A rebirth at the altar is lightning between its two contacts (type 100) and then a
burst of fire (type 101). F0115 draws them only in an alcove ahead, on the cell
that faces the party. Their height follows zones C3006 and C3013, and their
size follows scales 32 and 24. Until 2026-12-31 the whole view went back to
the original pixels meanwhile. `5:3:2:0:0:b64:1` and `5:3:2:0:0:b65:1` show
them.

## Thrown objects and crowded halls

An object without a flight model of its own (armour, potions, chests and some
weapons) is drawn in flight with its floor model, lifted and tipped toward the
viewer. It used to turn the whole view back to the original pixels.

The scene has room for 32 creatures and objects. In a hall with more, such as
level 8 at 20,18, the farthest ones are left out. Those that
stand behind walls go first (`drop_hidden_things`), so the farthest visible
ones are only left out when the hall itself is that full.

## Beyond three squares

The original draws walls up to the third row (`DUNVIEW.C` F0128), and the wide
mesh keeps that. With carved stone, `find_far` in `csb_v22_wide_scene.c`
collects the squares from there to the eighth row that can be reached without
passing a wall or a staircase, and `draw_far` adds their floor, ceiling, walls
and closed doors as plain quads after the near packet. They cast no shadows and
carry no ornaments, things or teleporter fields, and pits there are floor.
`stone_night` fades everything between 4.6 and 9 squares from the eye, as in
DM1. The geometry cache compares the far squares too, so a distant door that
opens rebuilds the packet. Test: `test_csb_v22_wide_scene`.

## Known gaps

- The stone has only been checked with software OpenGL, not on a graphics card.
- Rebirth effects (explosion types 100 and 101) on an open square are not
  drawn. The game only makes them in an altar.
- A niche or barred cell window on a side wall three squares ahead is faint.
  Colored locks, levers and plates get extra light there.

## Iron doors

G254 is smooth, rolled steel in the carved dungeon: `riveted_material` keeps a
fifth of its relief and gets a cool tone and a faint grain along the plates,
like the iron doors of DM1 Modern. The last row of the graphic, a broken line of
black pixels, is left out.

The cutout of a lock, window or beam on a door is a soft mean over the
neighbouring source pixels, as for wall fittings, so its edge does not follow
the pixel steps. Timber beams take a wider mean and also soften their painted
shadow; their gray nails stay sharp.

The hole of a destroyed door, G439, takes a soft mean of its mask with the grain
of the door on top: long splinters in timber, short jags in iron. A broken grate
has worn ends. The frame of the door the party stands in, G86, takes the light
of the wall behind it, and its slot is black, as in DM1 Modern.
