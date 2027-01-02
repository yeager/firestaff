# Jointed creature bodies

The OpenGL renderers of DM1 Modern and CSB Modern give detailed creatures a
body of their own from `assets-v2/creatures/skins`: about 20,000 triangles,
a skeleton, looping walk and strike clips, and 2048 × 2048 maps. Creatures
without a body and the CPU renderer keep the shared mesh.

| File | Content |
| --- | --- |
| `NN_body.mesh` | Triangles, joints, weights and clips |
| `NN_surface.jpg` | sRGB colour |
| `NN_slope.jpg` | Tangent slope along u, then along v below it |
| `NN_masks.jpg` | Roughness, ambient occlusion and glow stacked at half size |

`NN` is the PC34 creature type, or 40 plus the type for the
[creatures only CSB has](#chaos-strikes-back), or 100 and up for
[DM2](#dungeon-master-ii). The [map loader](../../src/engine/dm1_modern_creature_skin.c)
looks below `share/firestaff/creatures/skins`, then in the source tree. The
[body loader](../../src/engine/dm1_modern_creature_sculpt.c) rejects damaged
files, and the renderer then uses the shared mesh. Set
`FIRESTAFF_CREATURE_SKINS` to another directory to try new files, or to an
empty value to turn the bodies off. The JPEG files are decoded with the
public-domain [stb_image](../../third_party/stb/stb_image.h) 2.34.

The renderer keeps four creatures' maps in one texture array and replaces
the least recently used.

## Source models

Each body starts as a Tripo model made from a written description. No
original graphic, tracing or render of one was sent to Tripo. The models
are modern interpretations and do not match the original outlines. The
source files stay outside Git. Their SHA-256 values are in the rig lists
([shared start](../../tools/dm1_creature_rigs.py),
[beasts](../../tools/dm1_creature_rigs_beasts.py),
[humanoids](../../tools/dm1_creature_rigs_robed.py),
[CSB creatures](../../tools/dm1_creature_rigs_csb.py),
[DM2 creatures](../../tools/dm1_creature_rigs_dm2.py),
[their Amiga and FM Towns forms](../../tools/dm1_creature_rigs_dm2_old.py) and
[DM2 items](../../tools/dm1_creature_rigs_dm2_items.py)), with joints,
proportions, colour grading and motion. Claude wrote the descriptions,
rigs and motion.

Fifteen bodies come from a second Tripo model with a stricter description,
bought on 2026-12-31 and 2027-01-01 at 50 credits each: Giant Scorpion, Swamp Slime,
Giggler, Pain Rat, Ruster, Trolin, Giant Wasp, Demon,
Lord Chaos, Mummy, Stone Golem, Red Dragon, Hellhound, Oitu and Screamer. A second Magenta Worm was bought too,
but the first one is redder and has finer rings, so it stays.

Three models were edited after Tripo. The scorpion's fourth pair of legs and four
legs and a wing of the wasp are copies of their own parts, and the Lord Order file kept one of two figures. The Water
Elemental is recoloured from brown to blue on export.

## Rebuild

Use Python 3.13 with `bpy` 5.3.1, NumPy, SciPy and Pillow. No game files are
read.

```bash
python3 tools/prepare_dm1_creature.py "$glb" "$prepared" --turn -90 --triangles 23000
python3 tools/export_dm1_creature.py 10 "$prepared" assets-v2/creatures/skins
```

The Hellhound stood askew in its source file and needs `--turn -82`.

[Prepare](../../tools/prepare_dm1_creature.py) welds and reduces the model.
[Export](../../tools/export_dm1_creature.py) binds the
[joints](../../tools/dm1_joints.py), poses the clips and writes the maps.

## Size and place

PC34 draws the back row of a square as large as the front row and lifts it.
In rooms with [carved stone](modern_carved_stone.md) a body instead stands
on the stone floor, at the height of its original front graphic for that
distance. The strike follows the live group, so every view of a creature
strikes, not only those with an attack graphic. The Wizard Eye, Ghost,
Couatl and Giant Wasp fly, so their row sets the distance instead of their
lowest point. A body covers the wall fittings and floor marks behind it.

The Red Dragon and the Magenta Worm are longer than a square. From the side
they slide away from the walls and are drawn a little shorter. Two worms in
one square then lie at different depths.

## Thin cloth and wings

The Ghost and the wings of the Giant Wasp let the dungeon through. Their
faces come last in the mesh file, and the renderer blends them over the
finished scene. They are clearest where they face the camera and denser
toward the edges. The Ghost also dissolves toward its hem. Thin surfaces
cast no shadow. The Water Elemental is thin all over and keeps its full
height. It is the only one of the three in Chaos Strikes Back, whose
renderer blends thin faces the same way.

The surface of the Water Elemental, the Swamp Slime, the Slime Devil and the Screamer swells:
two waves run up the resting body along its normals and close with the walk
loop. `swell` in the rigs gives the height, the waves for each unit of
height and the beats in one loop. `hem` gives the height below which a body
dissolves.

## Colors closer to the original

Seventeen Tripo models were paler than the PC 3.4 graphics: a pink worm, a beige
demon, an orange dragon. [dm1_creature_dyes.py](../../tools/dm1_creature_dyes.py)
moves their surface to the hue that Original draws and keeps its light and
shade, and eyes, teeth, claws, wounds and the Skeleton's shield where the colors tell
them apart. The torch is warm and the tone curve lifts dark tones, so the hues
in the file are darker and purer than what the view shows. The export applies them
after `grade`. The Trolin and the Giggler have several colors by body part and get
them in `edit_dm1_creature.py`.

CSB draws some of them otherwise, so it has skins of its own for the bodies 14 and
15: 54 is the Vexirk in gray with a yellow cord, and 55 the worm in ochre. F0093 gives a level the
replacement colors of the last creatures on its list, and CSB's only level with
worms lists the Scorpion last. The same rule makes its Ant Man dark blue. Compare a
CSB creature on a level where it lives, with those replacements applied.

To compare, `face0` to `face3` in
`dm1_modern_dungeon_capture` turn every creature in both presentations.

## Corrected anatomy

Some source models missed a part that identifies the creature. Claude
corrected their prepared meshes with
[edit_dm1_creature.py](../../tools/edit_dm1_creature.py), run between
preparation and export:

```bash
python3 tools/edit_dm1_creature.py 0 "$prepared" "$edited"
python3 tools/export_dm1_creature.py 0 "$edited" assets-v2/creatures/skins
```

- The Rock Pile has a sixth arm, copied from its middle one, and a larger
  amber eye that stands clear of the stones.
- The Giant Scorpion walks on eight legs instead of the six it was given.

The same tool gives the Water Elemental a smooth surface, spreads the Swamp Slime's
ragged hem over the floor and gives
the Giant Wasp six matching legs and even wings, copied from its own best ones.

It also combs short fur into the colour and slope maps of the
Hellhound, and sets its eyes alight: noise in space is smeared along the lie of the
coat, so that strands cross the seams of the map. The same step without a
direction gives the Ant Man's shell pits and stains, and the Stone Golem the
grain and dull face of hewn stone. Lord Order's cloak has a weave and a dirty
hem. The Mummy's bandages have threads and patches of dust, and the Oitu looks like
old bone.

## Closer to Original

Claude compared the outlines and poses with the original front, side, back and
attack graphics. The differences that mattered were corrected in the prepared
mesh and the rig:

- The Swamp Slime has a stout trunk that widens into a flat crown, with dark
  mouths around it. Blue tentacles hang from the mouths and reach out in the strike.
- The Rock Pile is a plain heap of stones and planks until it strikes. Four loose
  stones, copied from one in its side, close the opening. Now and then two arms
  feel their way out. In the strike the stones fly aside, and the eye, the fangs
  and six arms burst out.
- The Water Elemental lies as a restless pool and rises to its full height in the
  strike. Column and jets slide into themselves, so nothing passes the floor.
- The Wizard Eye has two grey inner eyelids. They leave a slit at rest and open in
  the strike.
- The Vexirk raises both hands beside its hood when it casts. It wears an orange-brown
  habit, as on map 8, and only two blue eyes show in its dark face. The hood stands
  upright, a third larger than in the source file, and the hands are olive.
- The Muncher is red with dark blotches and has larger mouths on its arms. It throws them
  up, facing the party, in the strike.
- The Trolin is dark blue with green patches from the hips down, and its club is wood.
- The Giggler has blue arms, green legs and a rust-brown body.
- The Red Dragon, the Pain Rat, the Couatl and the Hellhound have a lower jaw that
  opens in the bite (`add_jaw`). The Couatl has new fangs, since the old ones were
  one piece with its lower lip.
- The Demon, the Giggler and the Viper Demon open their mouths in the strike too.
  The Demon curls its tentacles up beside its head, clear of its neighbour.
- The Screamer is a high, pitted dome with a yellow fringe on a straight trunk, half as
  wide as the cap. Its lime green is toned down to moss.
- The Hellhound is coal black, with burning eyes and a mouth full of teeth.
- The Oitu is a wide, flat shell slung between four stilt legs, with two hooks and two
  small arms below its eyes.
- The Stone Golem walks with its club upright at its shoulder and both forearms before
  the chest.
- The Mummy strikes with raised arms that leave its face free. The Oitu reaches
  out with a claw, and the Ruster lifts its open beak and spreads its feelers. Its tail
  curls over the shell and ends in a three-pronged fork.
- The Mummy is wrapped from crown to toe, and the Stone Golem is a smooth, carved statue.
- The Red Dragon has a large, smooth head without horns and opens its mouth wide in the
  bite.
- The Magenta Worm crawls along the floor and rears up only before it strikes.
- Lord Chaos has a horned beast's head with glowing eyes over a closed cloak, which
  lifts with the arms in the strike. Lord Order's cloak swings more in the walk.

## Fire and plasma

The Black Flame and the Materializer have no solid surface. In stone rooms
the renderer [marches through them](../../src/engine/dm1_modern_creature_volume_gl.inc)
as glowing volumes after the opaque scene. Elsewhere they use the shared
mesh.

## Chaos Strikes Back

The FM Towns Modern scene has its own renderer, which draws the same bodies
through [csb_v22_gl_sculpt.c](../../src/csb_gpu/csb_v22_gl_sculpt.c). It
places them by the C3200 cell of each member, on a scale where the 82-pixel
Mummy graphic is 0.9 squares high. A body never passes the ceiling, its head
stays on its own side of the wall it faces, and four in one square stand
closer. The brightness follows white in the live palette, since G8151 keeps
the dungeon's light level there.

Eighteen creatures are the same in both games and share one body. CSB
replaced nine others in DUNGEON.C G0243. Six of them read their files under
40 plus their type: 41 Slime Devil, 43 Flying Eye, 44 Hellhound, 56 Ant Man,
57 Muncher and 62 Viper Demon. Without the file the older mesh is drawn.
The Flying Eye and the Muncher hang in the air.

Black Flame, Zytaz and Rive have no solid body. They are
[drawn in light](../../src/csb_gpu/csb_v22_gl_volume.c) over the opaque
scene: the fire of DM1, a cloak of dust about a burning eye, and a flicker
over the floor that tears open when it strikes. The Hellhound breathes fire
the same way in its strike. They cast no shadow, light
no walls and are missing from floor reflections.

## Dungeon Master II

[DM2 Modern](../dm2/dm2_modern_view.md) draws the bodies through
[dm2_modern_bodies.c](../../src/engine/dm2_modern_bodies.c). Its own creatures
are 100 plus the GDAT CREATURES type. The three merchants share the mesh of 134;
167 and 168 are maps only. `tall()` in the rigs takes the height of the original
front picture one square ahead. `stretch` makes a body stouter or flatter, since
DM2 paints broad people, and `grade` lifts dark colors.

Files 201 to 206 are items: one stiff joint, 7,000 triangles and maps of half
the size (`--triangles 7000 --size 1024`). `unit` makes them one pixel wide.
Files 210 to 221 are still figures of walls, forests and stone gates, sized the
same way. Each leg of a gate is two copies of one sculpted stone.
Ten skins stay on the graphics card at a time.

The merchant, the Tree Gorgon, the axe warrior, the barbarian, the oak and the
entwined tree are second models and the cave crawler is a third, made to come
closer to the posture and build in Original. A second Thorn Demon was
tried and not used, because its thorns stood in one row across the shoulders.
Flat crowns are turned about the trunk by `spread_crown` in
`edit_dm1_creature.py`.

The Amiga and FM Towns editions draw eight creatures in another way: the
one-eyed stone giant 12, the snake warrior 29, the gray brute 14, the banded cave crawler 15, Lord Dragoth 23 in mail, the ape-faced
merchants 34, 67 and 68, the ape fighter 44 and the round-headed tusk plant 56.
Their files are 400 plus the type. 467 and 468 are maps for the mesh of 434;
`ape_merchant` in the edit tool dyes the robe, and the head of 68 gets its blue
hood. `banded_crawler` straightens a body that was made curling sideways, and
`gray_brute` makes the loincloth red. The merchant came as two figures side by
side: prepare it with `--half -1`, which keeps the one on the creature's right.
Files 300 to 366 are other bodies in those editions' colors (`old_color`), and
310, 313, 329, 330 and 332 the PC edition's slime, plant, archer and two mages.
344 and 345 are the wolf, a gray Hellhound.
File 412 is the one-eyed stone giant and 429 the snake warrior of Amiga and FM
Towns. `snake_warrior` turns its head ahead, adds two horns and the markings of
the back, and `add_bow` puts a bow in its left hand.
File 482 is the gray lion man of Amiga and FM Towns. File 165 is DM1's skeleton
with a sword in each hand, as every edition of DM2 draws it: `two_swords` puts a
mirrored copy of the sword arm in place of the shield. Prepare it from the
skeleton's GLB with `--triangles 23000`.

The DM2 bodies are not scored. They were compared with Original in the dungeon,
in software OpenGL. The beaked plant, the archer larva and the axe warrior 66 are
not placed at the start of the game and were checked in another creature's place.

The edit tool also corrects eleven of them. The horse-headed fighter holds a larger head
higher, with a lighter face, and has larger horns and a larger knot of hair. Its hair is
black all round. The axe warrior shows the broad side of larger axes. The archer
larva has yellow eyes and a visible mouth. The mage with tridents has worn cloth, a red
lining, yellow metal and a hem that shines. The slime is wet, purple above and
muddy gray below, the bat has
veins in its wings, the lion man has yellow skin with short fur under a red-brown mane,
the barbarian has pores and dirt, and the beaked plant has a lighter rind. Green light
shines from the eyes and the mouth of the Tree Gorgon. The tusk plant has thick white
tusks with joints of their own, built by `tusk_plant`, over gold mouths on orange stalks with
moss. Its mouths point at the sky until they strike; prepare it with `--triangles
18800`, since the tusks add more.

## Scores

Claude scored the bodies on 2026-12-30, and twenty-one of them again on 2026-12-31
after corrections, from turnaround sheets and game
captures at 1920 × 1200, rendered in software. The reviewer also made the
rigs, and nobody has played with the bodies on a real graphics card. Each
column gives up to 25 points. The [older review](modern-creature-quality.md)
covers the shared meshes and uses another scale.

- **Form**: anatomy and silhouette from every side.
- **Surface**: believable material in torchlight, close and far.
- **Motion**: walk and strike without tearing, sliding or stretching.
- **Character**: recognisable as the Dungeon Master creature, with menace.

| Creature | Form | Surface | Motion | Character | Total | Main weakness |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Giant Scorpion | 21 | 22 | 17 | 22 | 82 | The claws nearly touch the floor in the strike |
| Swamp Slime | 21 | 21 | 18 | 21 | 81 | The mouths do not open or close |
| Giggler | 21 | 22 | 18 | 21 | 82 | Small and dark at a distance |
| Wizard Eye | 22 | 21 | 17 | 23 | 83 | One loop on the back has no eye |
| Pain Rat | 21 | 22 | 18 | 21 | 82 | Whiskers are as thick as straw |
| Ruster | 22 | 22 | 18 | 22 | 84 | The feelers are wider apart than in Original |
| Screamer | 22 | 21 | 17 | 20 | 80 | The roots never move |
| Rock Pile | 20 | 19 | 19 | 23 | 81 | Red roots of the arms show between the resting stones |
| Ghost | 21 | 21 | 17 | 21 | 80 | Faint in front of dark halls |
| Stone Golem | 22 | 22 | 18 | 21 | 83 | Club and hand form one stiff piece |
| Mummy | 22 | 22 | 18 | 21 | 83 | The hands look bare from a distance |
| Skeleton | 21 | 21 | 18 | 21 | 81 | Shield arm moves stiffly |
| Couatl | 22 | 21 | 18 | 22 | 83 | Feathers do not fold |
| Vexirk | 21 | 21 | 17 | 22 | 81 | The robe hides every step |
| Magenta Worm | 22 | 21 | 18 | 22 | 83 | The front legs never touch the floor |
| Trolin | 22 | 22 | 18 | 21 | 83 | Club and hand form one stiff piece |
| Giant Wasp | 22 | 21 | 17 | 21 | 81 | Small in the view, as in Original |
| Animated Armour | 22 | 22 | 18 | 21 | 83 | Plates bend slightly at the joints |
| Water Elemental | 20 | 22 | 19 | 21 | 82 | The scene behind is not refracted |
| Oitu | 22 | 21 | 18 | 21 | 82 | Front and hind legs overlap from the front |
| Demon | 22 | 21 | 20 | 22 | 85 | Tentacles of two demons in one square cross |
| Lord Chaos | 21 | 21 | 17 | 24 | 83 | The cloak hides every step |
| Red Dragon | 22 | 21 | 19 | 23 | 85 | Hind feet slide slightly in the walk |
| Lord Order | 20 | 22 | 16 | 21 | 79 | Helmet and shoulder pieces are smaller than in Original |
| Grey Lord | 21 | 22 | 16 | 22 | 81 | The braid follows the collar only, not the hem and cuffs |
| Slime Devil (CSB) | 22 | 21 | 17 | 21 | 81 | The foot ripples but does not creep |
| Flying Eye (CSB) | 21 | 20 | 16 | 21 | 78 | Four claws on each hand |
| Hellhound (CSB) | 22 | 21 | 18 | 22 | 83 | Dark against dark halls |
| Ant Man (CSB) | 20 | 22 | 17 | 21 | 80 | Club and hand form one stiff piece |
| Muncher (CSB) | 22 | 21 | 18 | 21 | 82 | The middle mouth stays half closed |
| Viper Demon (CSB) | 22 | 21 | 18 | 21 | 82 | The coil does not slither |

The [Black Flame and Materializer](#fire-and-plasma) are not scored. They
have no body, and still images say little about them.
