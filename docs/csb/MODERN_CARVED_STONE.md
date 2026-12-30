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

- **Stairs.** Each riser is one row of blocks. It is dark at its foot and worn
  bright at its nose. The renderer passes the place on a step in the length of
  the normal, 2 at the lower edge and 3 at the upper one.
- **Hidden pits.** F0124 draws an invisible pit with its own bitmap. That
  bitmap used to cover the whole square in one flat color. It is now a stone
  lid with a broken line around it.
- **Ra doors.** The rays of G257 are strokes of light with a white middle.
- **Wood.** Doors and stair rails keep the grain of G251 with the hue of oak.
- Creatures, items and wall fittings stand in the same warm light.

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

## Known gaps

- Spells and explosions still use their original bitmaps.
- One view of 100 is refused and shows the original pixels: level 8, square
  20,18.
