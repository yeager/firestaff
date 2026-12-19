# Modern DM1 Swamp Slime

[Front](swamp-slime-front.png) · [Three-quarter](swamp-slime-three-quarter.png) · [Blender scene](swamp-slime.blend) · [GLB](swamp-slime.glb)

The [Atari ST view in DMWeb's creature guide](http://dmweb.free.fr/games/dungeon-master/solutions/creatures/#swamp-slime)
guided the wide green foot, narrow waist and curling blue filaments. The
pleated mantle, four fluted siphons and clusters of yellow-green glands are
original design choices for Modern DM1. ReDMCSB `GROUP.C` lines 1737–1742
identify the slime projectile. The model shows the creature at rest.

## Editing the study

In Blender, move **Mantle** to position the whole creature. Rotate a
**Siphon** to move its filament with it, or rotate the matching **Thread**
at the opening. In Edit Mode use Select Linked over one bead in **Dew
clusters** or **Spore clusters** to reshape it independently. The front,
profile and three-quarter cameras share one studio setup. The solid
viewport shows the base materials. Use Material Preview to see the painted
creases and press F12 to include the warm lantern and cool rim light.

Run the following command from this directory in a fresh background session
to regenerate the scene, exchange model and two 1200 × 1200 review renders.

```sh
blender -b --factory-startup -t 2 --python-exit-code 1 --python build_slime.py
```

Append `-- --draft` to write two smaller `.draft.png` previews while
leaving the scene, GLB and full-size renders in place.

[The generator](build_slime.py) builds every surface from geometry and
vertex colours. It reads no game media or external textures. Blender 5.0.1
reimported the GLB with the same 11 meshes, 13,014 triangles and four
creature materials as the source. The GLB preserves the pivots and colours.
The procedural bump detail, lights, floor and cameras stay in Blender.

This is a static study. The PNGs are studio renders. Rigging, animation,
distance variants, in-game lighting and runtime integration remain open.
