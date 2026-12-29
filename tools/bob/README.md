# Bob modeling sources

Use Tripo Studio for monster and object generation, and Bob locally for
geometry editing and validation. Keep original game art and generated
studies outside Git. GPT-6.3 Astra is the requested modeling review agent.

## DM1 creature view and palette review

Use the original front, side, rear and attack graphics wherever the selected
edition supplies them. The attack is a different pose, not a fourth camera
angle. Some creatures have no native side or rear graphic, and Lord Order and
Grey Lord have only a front graphic. A mirrored image or a scaled derivative
does not provide an independent reference. Record inferred geometry and review
it separately. The [PC34 reference](../../docs/dm1/greatstone_graphics_reference.md)
describes the source ranges and platform comparisons.
The [27-creature inventory](../../docs/dm1-creature-reference-inventory.md)
lists each native graphic ID and explicitly marks reused front views.

Decode each original using its own edition and active palette, including
transparency, distance remapping and any creature-specific replacements.
Matching source indices do not guarantee matching displayed colors. Record
the edition, graphics IDs, palette source and lighting state with each review.
Render the same pose and projection into transparent PNGs with identical frame
dimensions and alignment. The local comparison tool reports silhouette IoU,
missing pixels and extra pixels for each view. Mark genuinely absent views
explicitly. It never downloads or embeds original media.

```sh
python3 -B tools/bob/compare_creature_views.py \
  --view front /local/front.png /local/front-render.png \
  --view side /local/side.png /local/side-render.png \
  --view rear /local/rear.png /local/rear-render.png \
  --view attack /local/attack.png /local/attack-render.png
```

For a creature without a native side or rear, replace that pair with
`--unavailable side` or `--unavailable rear`. Use `--min-iou` to set a
review-specific silhouette gate. For aligned, unlit color renders, `--color`
also reports mean absolute error in linear RGB over overlapping pixels.
An indexed source PNG uses its embedded palette. To apply a different
edition palette, add `--palette front /local/edition-palette.png` with
`--color`. The palette PNG must be indexed, and the original source must
retain its transparency index. Supply a separate override for each affected
view. RGB error depends on lighting and color management and cannot establish
photorealism. Review PBR materials, anatomy, animation and live D1–D3 views
in the game as well.

`creature_from_mask.py` creates an editable, source-shaped Bob relief study
from a locally supplied RGBA PNG. The PNG must have the verified source palette
and transparent background. This tool does not infer a color key. It retains
holes and disconnected details and creates colored front surfaces. The study
is a relief, with no inferred anatomy or animation. It is not a production
creature mesh and is not loaded by the game.

```sh
python3 tools/bob/creature_from_mask.py /local/source.png /local/study.pipe
bob eval /local/study.pipe --out /local/study.glb
```

The script requires Pillow. Check Bob's solid diagnostics and compare the
result with the source in multiple views before authoring an animated model.
Bob uses Z-up coordinates. Convert to Firestaff's Y-up convention before
integrating any production mesh.

## PC34 G562 and G578 magical boxes

DUNGEON.C G0237:250–251 pairs junk rows 42 and 43 with icons 132 and
133. DUNVIEW.C G0209:1486,1502 and F0115:4923–4933 select G578 and G562.
Both 15 × 13 floor views show a raised handle and a dark lid joint.
The two rightmost columns contain shadow. G46 confirms the white
cross on the blue case and gold stem on the green one.

The [floor assembly](dm1_floor_box.pipe) adapts the CSB Bob case from
`tools/csb_models/magical_box.pipe` at revision `b0ac88eb0c`. DM1 adds
two stepped handle sockets and rear hinge barrels. Both clasps occupy
the same position for export. Hide one to inspect the other. The DM1
import selects one clasp and turns the case 20 degrees before mirroring.
The renderer applies the individual enamel and hardware finishes.
The [green inventory box](dm1_magic_box.pipe) keeps its original crystal.

```sh
work=$(mktemp -d /dev/shm/dm1-box.XXXXXX)
bob eval --strict --scene --json --out "$work/box.glb" tools/bob/dm1_floor_box.pipe
python3 -B tools/bob/export_dm1_magic_box.py --floor --work-dir "$work" --output "$work/floor.inc"
cmp "$work/floor.inc" src/engine/dm1_modern_floor_box_mesh.inc
python3 -B tools/bob/export_dm1_magic_box.py --work-dir "$work" --output "$work/icon.inc"
cmp "$work/icon.inc" src/engine/dm1_modern_box_mesh.inc
```

## PC34 G572 Rabbit Foot

DUNGEON.C G0237:254 links junk subtype 46 to icon 137 and aspect 73.
DUNVIEW.C G0209:1496 selects the 16 × 7 image. The [paw](dm1_rabbit_foot.pipe)
follows the pale taper at lower left and yellow tip at upper right. G46
icon 137 shows the ring and cap in reverse orientation. Four individual
toes and the fluted binding are inferred. The toes and the lip of the cap
touch the floor. The CSB Corbum model also refers to G572 in its own
catalogue and represents a faceted solid.

```sh
python3 -B tools/bob/export_dm1_rabbit_foot.py --work-dir .codex-scratch/rabbit-foot --output src/engine/dm1_modern_rabbit_foot_mesh.inc
```

## PC34 G577 Magnifier

DUNGEON.C G0237:258 assigns icon 193 and aspect 78 to junk subtype 50.
DUNVIEW.C G0209:1501 selects the 17 × 9 image. The [Magnifier](dm1_magnifier.pipe)
has a fluted silver handle, an inclined rolled bezel and biconvex glass.
The angle and hidden side of the mount are inferred. Its lower rim and
the rounded end of the handle rest on the ground. Only the metal touches
the floor. The engine tints the three-pixel cyan reflection on the blue
glass. The lens remains opaque.

```sh
python3 -B tools/bob/export_dm1_magnifier.py --work-dir .codex-scratch/magnifier --output src/engine/dm1_modern_magnifier_mesh.inc
```

## PC34 G571 floor rope

DUNGEON.C G0237:253 links junk subtype 45 to icon 136 and aspect 72.
DUNVIEW.C G0209:1495 selects the 32 × 15 floor image. The [floor
coil](dm1_floor_rope.pipe) follows the open loop and loose end at lower
right. Three closed strands twist around a spline, with a second turn
over the first. The lay, height and return path are inferred. Adjacent
strands intersect slightly along their contact surfaces. The two brown
finishes follow PC34 slots 3 and 5, with darker grooves and a matte
surface. The [compact coil](dm1_rope.pipe) remains the inventory model.

```sh
python3 -B tools/bob/export_dm1_rope.py --floor --work-dir .codex-scratch/floor-rope --output src/engine/dm1_modern_floor_rope_mesh.inc
```

Omit `--floor` and use `src/engine/dm1_modern_rope_mesh.inc` for icon 136.

## PC34 G521 leg plates

The 55 × 26 floor image for armour subtypes 40, 45 and 50 shows crossed
plates with a brown loop at lower left and overlapping bands at upper right.
The shared CSB G521 study has finger and thumb geometry. The PC34 names and
icons identify these objects as leg armour. The [DM1 model](dm1_leg_plate.pipe)
uses tapered sleeves with articulated knee guards. The ribs, rivets, wing,
hollow interiors and attachment of the loop are inferred. The runtime
varies steel roughness across the raised surfaces and shades the crossing.

```sh
python3 -B tools/bob/export_dm1_leg_plate.py \
    --work-dir .codex-scratch/leg-plate \
    --output src/engine/dm1_modern_leg_plate_mesh.inc
```

Bob 1.3.1 produces 2,756 vertices and 5,436 triangles. The wing supports
the upper knee and the two stud heads support the lower knee. Each sleeve
lip reaches the floor within 0.00002 Bob units. Both thin-shell centroids
project inside their respective support polygons. The two assemblies
clear each other by about 0.000075 units. If the profile or rotations
change, recompute the XZ center, diameter, steel span and height in the
floor import and fit functions. Check projected floor contact on both
sides of the corridor with the greaves render tests.

## PC34 G555 greave fastenings

[The leather pieces](dm1_greave_strap.pipe) use the
[supported floor pose](../../docs/parity/DM1_PC34_G555_SUPPORT_2026-12-27.md#supported-v-arrangement).
The four brown runs in the 42 × 16 image guide their placement. Their
thickness, folds and attachment points are inferred. Positive X points
right, negative Y towards the viewer and positive Z up from the floor.

```sh
python3 -B tools/bob/export_dm1_leg_plate.py --greave-strap \
    --work-dir .codex-scratch/greave-strap \
    --output src/engine/dm1_modern_greave_strap.inc
```

All four pieces meet the steel and stay above its support plane. If
either steel matrix changes, check the attachments and both centroids
again. Only the DM1 floor import adds this leather to the shared plate.

## PC34 leather and suede boots

ReDMCSB `DUNGEON.C` G0237 lines 154 and 168 select icons 114 and
113 respectively. [The tall boot profile](dm1_tall_boots.pipe) follows
the turned cuffs, narrow ankles and outward toes. The linings, back
seams and welt thickness are inferred. Both finishes share a mesh,
with darker leather and rougher brown suede. The other footwear
families retain their geometry.

The CPU and OpenGL leather tests cover the inventory proportions
and the 74 × 24 G507 and G528 floor proportions, including the
mirrored floor view. The runtime keeps the same model for both
views. It captures the spread of the toes but leaves both boots
upright in the floor view where the source shows a tipped pair.

```sh
python3 -B tools/bob/export_dm1_tall_boots.py \
    --work-dir .codex-scratch/tall-boots \
    --output src/engine/dm1_modern_tall_boots_mesh.inc
```

## PC34 G554 and icon 112 sandals

DUNGEON.C G0237 line 153 assigns armour subtype 3 and icon 112 to
the sandals. The 44 × 16 bitmap shows the toes pointing apart with
ties between the heels. The DM1 floor model uses the three straps
and heel loop of the shared CSB design. It adds rounded footbeds,
raised toes, separate soles and loose ties. The arch heights, lacing
and 18 degree display angle are inferred. The second export places the
heels closer together for icon 112, with separate side cords and
thinner leather bands. The inventory renderer keeps its 55 degree
pitch. The two poses share a Bob source and separate indexed meshes.

```sh
python3 -B tools/bob/export_dm1_floor_sandals.py \
    --work-dir .codex-scratch/floor-sandals \
    --output src/engine/dm1_modern_floor_sandals_mesh.inc
```

## PC34 G522 Leather Pants

DUNGEON.C G0237 lines 151–152 and 167 map the Cloak of Night,
Barbarian Hide and Leather Pants to icons 81, 82 and 88. In a
controlled Hall view, all three garments produced byte-identical
64 × 16 G522 floor images. The shared CSB jerkin remains the model
for subtype 16. The plain Cape (subtype 0) has no verified drop.

The DM1 model lifts the left edge, gathers the central fold and
exposes the lining inside the opening at the right. The grey marks
suggest stitching and a clasp. Fold depths and the roughness of
the leather are inferred.

```sh
python3 -B tools/bob/export_dm1_leather_pants.py \
    --work-dir .codex-scratch/leather-pants \
    --output src/engine/dm1_modern_leather_pants_mesh.inc
```

## PC34 G568 blue garments

DUNGEON.C G0237 lines 159, 162 and 169–170 map four separate icons
to aspect 69. The 61 × 18 floor image has a raised fold at the
right and a roll with a dark opening near the front. The CSB woven
robe uses a different outline and the pale G523 aspect. The DM1
model adapts the G523 skirt loft to this wider roll and the cyan
bands on both sides. The three grey fastenings, fold heights and
underside are interpretations of the PC34 image.

```sh
python3 -B tools/bob/export_dm1_blue_garment.py \
    --work-dir .codex-scratch/blue-garment \
    --output src/engine/dm1_modern_blue_garment_mesh.inc
```

All ten components are watertight. Each fastening touches the folded
cloth or its binding. The blue cloth and cyan binding share a diagonal
weave. The fastenings use a separate finish without weave relief.

## PC34 G523 robe skirts

DUNGEON.C G0237 lines 156, 158, 161 and 171–172 identify the Robe
and Fine Robe skirts, Tabard, Ghi and Ghi Trousers. Their inventory
icons are 83, 84, 85, 74 and 90. Only the Ghi occupies the torso
among these five garments. The floor images for IAIDO’s two garments
and the Tabards of SYRA and WU TSE matched ELIJA’s skirt byte for
byte in a controlled Hall view. All five use this DM1 floor model.
The sleeved CSB robe still represents the Robe and Fine Robe bodies.

This adaptation of the Silk Shirt profile raises the left fold,
narrows the right tip and turns the central hem toward the viewer
to follow the pale 64 × 16 silhouette. The depth of the folds and
the weave direction are inferred. All three cyan bindings meet the
cloth.

```sh
python3 -B tools/bob/export_dm1_robe_skirt.py \
    --work-dir .codex-scratch/robe-skirt \
    --output src/engine/dm1_modern_robe_skirt_mesh.inc
```

The two materials use the existing woven surface shader. The
30-degree rotation gives the weave a diagonal grain across the folds.
The projected hem reaches the last row of G523 on both sides of D0C.

## PC34 G523 Silk Shirt

The PC34 torso row at DUNGEON.C G0237 line 160 identifies armour
subtype 10 and icon 70. Its folded 64 × 16 image is also used for two
robe bodies. The shirt has a separate Bob import so its pale silk and
cyan trim can respond to light independently of the shared CSB robe.
The open sleeve, cuff, seams and fold depths interpret the keyed
floor image. Icon 70 shows an upright garment and remains indexed.

```sh
python3 -B tools/bob/export_dm1_silk_shirt.py \
    --work-dir .codex-scratch/silk-shirt \
    --output src/engine/dm1_modern_silk_shirt_mesh.inc
```

The silk weave uses one quarter of the robe relief. CPU and GL share
the same two-sided diffuse response for direct and point lights.
The front and back cosine weights and a grazing term integrate to
the same diffuse energy as Lambert under uniform illumination.
These weights are inferred. Neither material emits light.

## PC34 G506 elven clothing

The Elven Doublet and Elven Huke share the 64 × 16 green floor graphic
selected by DUNGEON.C G0237 lines 163–164. Its brown left edge, grey
binding, four red marks and five yellow dashes distinguish it from the
shared CSB G523 robe. The [editable model](dm1_elven_garment.pipe)
interprets the marks as studs and stitches. The fold heights and seams
are inferred. Only the green fabric uses the bias weave.

Bob 1.3.1 validated four closed material groups. Two folded cloth
surfaces carry four runs of binding and the fastenings. The 3,544
vertices and 5,444 triangles include separate corners for the studs.
The D0C and D1C fits account for the flap projecting towards the
viewer. Check both near cells when changing the profile or its height.

```sh
python3 -B tools/bob/export_dm1_elven_garment.py \
    --work-dir .codex-scratch/elven-garment \
    --output src/engine/dm1_modern_elven_garment_mesh.inc
```

## PC34 G523 and G518 torso garments

[The garment source](dm1_garment.pipe) uses native icons 67 and 68
for the grey robe and its gold-trimmed variant, and 75 and 76 for
the checked sleeves of the two Aketons. See ReDMCSB `DUNGEON.C`
G0237 lines 155, 157, 182 and 184. Sleeve returns, the depth of the
neck, and the folds over the leather band are inferred. Both exports
use box projection for the CPU and GL weave and ring shaders. The
leather band and collar use independent finishes.

```sh
python3 -B tools/bob/export_dm1_garments.py \
    --work-dir .codex-scratch/garments \
    --output-dir src/engine
```

## PC34 G518 mail

The DM1 mail Aketon is a torso garment with sleeves. It also
fits Flamebain, which has the same 0x0408 equipment mask. The 0x0410
leg slot and 0x0420 foot slot use separate folded leggings and paired
stockings. Their shapes and the dark edge binding interpret the common
59 × 21 floor image. The two leg variants share geometry and use the
iron and mithral finishes of the Aketons.

```sh
python3 -B tools/bob/export_dm1_mail.py \
    --work-dir .codex-scratch/mail \
    --output-dir src/engine
```

ReDMCSB `DUNGEON.C` G0237 lines 183 and 185 map Leg Mail and
Mithral Mail to aspect 19 with distinct icons 91 and 92. The folded
trousers in [dm1_leg_mail.pipe](dm1_leg_mail.pipe) follow G518's
bright central ridge, dark front opening and raised tip on the right.
The cuff depth, six links on the rolled binding and the interior
are inferred. The contact patch under the knee supports the central
fold. The renderer fits the bounding circle of the mesh to the width
of a source rectangle. The 1.104 width factor compensates for the
depth of the cuffs. The 1.02 height factor preserves the floor anchor.
The [stockings](dm1_hosen.pipe) retain their floor anchor and
height ratio. G0237 line 187 selects icon 115. Its outward toes
guide the mirrored profiles, while the rolled cuffs, gathered ankles
and toe seams are inferred from the construction of the garment.

The optional box projection in the shared exporter chooses each face's
widest plane for the ring pattern. It splits UV seams after calculating
the smooth normals and omits collinear triangles from the OBJ fan.
The mesh test checks that each remaining UV triangle has nonzero area.

## PC34 G575 boulder

ReDMCSB `DUNGEON.C` G0237 line 233 links junk subtype 25 to icon 128.
The [Bob source](dm1_boulder.pipe) follows the low left shoulder and
higher crown of G575. The depth, fissures and back are inferred. Its
14-unit height maps to the full 1.8-unit local range. The earlier CSB
import left a height of 0.158 in the same range.

In the 448 × 272 CPU boulder test the visible material-13 bounds changed
from 193 × 24 to 194 × 127 pixels. Cropping each mask to its bounds and
scaling both it and the PC34 G575 alpha mask to 230 × 140 with nearest
neighbour sampling gave 88.0% intersection over union before and 93.0%
after. The normalized masks compare outlines only. The test scene does
not verify live floor placement.

```sh
python3 -B tools/bob/export_dm1_boulder.py \
    --work-dir .codex-scratch/boulder \
    --output src/engine/dm1_modern_boulder_mesh.inc
```
