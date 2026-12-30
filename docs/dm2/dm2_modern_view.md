# DM2 Modern dungeon view

DM2 Modern draws the 224x136 dungeon view in 3D and keeps the interface of
the game, enlarged with smooth outlines. Original mode is not involved. Set
`FIRESTAFF_DM2_MODERN_3D=0` for the enlarged Original view.

## Parts

| File | Task |
| --- | --- |
| `src/dm2/dm2_modern_tap.inc` | Records every picture that the V1 renderer places, with its square |
| `src/engine/m11_dm2_modern.c` | Makes a scene from the map and the recorded pictures |
| `src/engine/dm2_modern_gl.c` | Draws the scene with OpenGL 3.3 in its own hidden context |
| `src/engine/dm2_modern_fixtures.inc` | Builds pillars, furniture and trees |
| `src/engine/dm2_modern_bodies.c` | Poses DM1's and CSB's creature and item models for this view |
| `include/dm2_modern_stone_gl.inc` | Creates the stone, on top of the DM1 shader in `dm1_modern_stone_gl.inc` |
| `m11_present_dm2_modern_page` | Presents the page, in `src/engine/main_loop_m11.c` |

The recorder is armed only while a DM2 game shows Modern. When it is not
armed it stores nothing, and it never writes to a V1 frame. The launch
keeps Modern only when the host has installed the renderer. If OpenGL fails
later, the page is drawn enlarged.

## Camera

DM2's wall pictures fit the same pinhole as those of DM1: 1.3125 squares
behind the party with a focal length of 290 source pixels. The horizon is
row 38.5 of the view, the roof 0.1965 squares above it and the floor 0.518
below. A picture recorded at its place in the view therefore stands where
its square is, and depth only decides what hides what.

## What is geometry and what is a picture

- Walls, floors and ceilings are built from the map. GRAPHICSSET 2 is cave
  rock, 1 and 5 are hedges and grass, 4 is the battlements, and the rest is
  masonry. The mean color of the recorded wall, floor and ceiling pictures
  tints them, and the floor picture sets the strength of the light, so
  torches, spells and the hour of the day follow the game.
- Stairs follow bits 2 and 3 of the stair square (SKWINSPX
  `skguivwp.cpp:2660-2679`). Pits, holes in the roof and the alcoves
  WALL_GFX 1 and 38 are cut out of the stone.
- Doors and their posts are the recorded pictures with a solid edge.
- DM2 keeps pillars, tables, barrels, boulders, wells, fountains, fire bowls
  and trees in the GDAT category CREATURES. The recorder keeps the category,
  type, heading and 5x5 cell of each picture, and `dm2_modern_fixtures.inc`
  builds the types that `dm2_modern_fixture_known` lists.
- Creatures that DM1 or CSB has as well use those models, with a tint where
  DM2 paints them in another color: types 12 (Golem), 16 (Ghost), 32
  (Vexirk), 38 (Mummy), 65 (Skeleton) and 74 (Hellhound). The table is
  `creature_twin`. They stand on their 5x5 cell, turn with the map heading and
  strike while their CCM command is a blow, a throw or a spell.
- Items that DM1 has as well use those models, as wide as DM2's own picture.
  The table is `s_items`. They lie on the floor, in the alcove ahead and on
  furniture.
- Other creatures and items, missiles, wall ornaments, sky and weather are
  the recorded pictures at the depth of their square.
- Messages and the pointer are the pixels that differ between the finished
  frame and the recorded view.

## Tests and captures

`dm2_modern_gl` draws a small made-up corridor with a table, flames, an item
and a creature.
`dm2_modern_original_unchanged_real_media` compares Original frames with the
recorder off and on, and needs the DOS English archive.
`dm2_modern_dungeon_capture` saves views through the game's own presenter:

    SDL_VIDEODRIVER=offscreen dm2_modern_dungeon_capture ARCHIVE OUT 1280 800 \
        orig_a:7:21:8:3 a:7:21:8:3

Its output holds original graphics. Keep it out of Git.

## Limits

- Only the DOS English edition has been compared with Original.
- There are no side views at 21:9 or 32:9.
- About twenty creatures and the items that DM1 lacks, such as the shields and
  the quiver, are flat pictures. So is everything in flight.
- The machine in WALL_GFX 92 and the roots in 105 keep their picture.
- The coping and the brackets on the battlements are missing.
