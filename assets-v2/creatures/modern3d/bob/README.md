# DM1 Modern creature meshes in Bob

Astra 6.3 authored the Bob Pipe scenes for the 27 PC 3.4 creature IDs.
The models interpret the front, side, rear and attack graphics from the
original game where available. See ReDMCSB DUNVIEW.C G0219 at line 1625
and DEFS.H M618 at line 2392 as recorded in
[the PC34 compatibility layer](../../../../include/dm1_v1_creature_render_pc34_compat.h).
No original game media is embedded.
See the [PC34 view and mesh audit](../../../../docs/dm1/modern-creature-views.md).

Seventeen creatures use new Pipe geometry. Giant Scorpion, Swamp Slime,
Pain Rat, Stone Golem, Mummy, Skeleton, Magenta Worm, Giant Wasp, Animated
Armour and Red Dragon adapt the project's [existing GLB studies](../README.md)
through Bob. The dragon loses the study's wings and gains a swept Pipe tail
to follow the low PC34 silhouette. These are Modern art interpretations.
Some small details are simplified or omitted at game scale.

## Giant Scorpion G584–G587

[00-giant-scorpion.pipe](00-giant-scorpion.pipe) reposes the [DM1 study](../giant-scorpion-blender/README.md).
The six tail plates turn around the study's joint centers. The bulb and
sting follow the final segment. The front guard holds its pincers up and
inward. On attack the wrists drop, the opposing fingers turn towards the
viewer and the tail reaches over the head. Alternating leg pairs follow
the [stalking study](../giant-scorpion-blender/build_scorpion_animation.py).

The four 112×84 views share a horizontal scale derived from G585.
The colors interpret the yellow and brown highlights as amber shell,
with dark sockets, gold pupils and pale lower fangs. The native mesh
has 2,860 vertices, 5,444 triangles and 69 closed components across
both gait extremes, rest and attack. Fine barbs and the small sickle
teeth are omitted. The timing and reach are inferred, and the rear
silhouette retains a taller, straighter tail than G586.

The Modern renderers share the Oitu's chitin relief. The Scorpion
uses its own resting coordinates for the shell and a mirrored
projection for the fluted pincers at vertices 1,873 through 2,328.
Keep the shield, plates and brow first, then the smooth eyes and mouth.
The legs through the venom bulb form the second shell group. The sting
stays smooth. The fine pits and ridges are inferred.

G585 and its derivatives G765 and G764 look right before mirroring.
In G587 each palm drops as the two fingers turn inward together.
The roll and bend about the knuckle are inferred. Both fingers keep
their forward reach and the resting model stays unchanged.

G584 and G587 show blue (14) and cyan (4) at both pincer joints.
Keep the two 75-vertex opposing fingers at offsets 2179 and 2254.
Their mirrored texture coordinates start at different positions.
The renderer aligns the bands on the resting fingers and widens
them during the strike. The band width and transition are inferred.

## Screamer G603–G604

[06-screamer.pipe](06-screamer.pipe) reworks the existing DM1 Bob study.
Both 64×60 source images show a mottled green crown above a narrow
yellow collar. G604 changes the root fan while keeping the crown nearly
stationary. The ten main roots alternate during the gait. During a
strike the two sets pivot by 18 and 22 degrees, with their smaller
branches trailing each by four degrees. The stalks have a matte yellow
finish. Bob verifies 140 closed components in the 2,987-vertex,
5,414-triangle mesh at rest, strike and both gait extremes.

In G603 the leading root curves from columns 28–29 on row 56
to column 26 on row 59. G604 ends the same root at columns 32–34
on row 58. Coordinates start at zero. The fourth root of the second
fan carries this motion in the frontal pose. Its penultimate ring
forms the hook. The angular sweep and the other roots in the second
fan are inferred from the two views.

The [Tripo transfer](../../../../docs/dm1/tripo-creature-import.md#screamer-id-6)
adds a sampled finish and shifts each of the 77 rosettes in the rest
frame. Each rosette retains its shape and all four poses use the same
offset. The strike, root contacts and the yellow stalks retain their
Bob coordinates.

The CPU and OpenGL renderers use the same staggered leaf pattern and
longitudinal bark grain. The main leaf folds and trunk ridges tilt the
surface normals in the posed UV frame. The 64 cyan pixels in G603 and
68 in G604 guide the scattered highlights on the folds. Their positions
are inferred. Relief, color and roughness vary with the creature detail
setting and fade with distance. Rest-pose coordinates keep the surface
pattern attached as the roots turn. The projection stretches
over some edges of the crown. The radial layout and motion between
poses are inferred because PC34 supplies only the two views.

The first 24 rows of G603 contain 22 black pixels. G604 expands
the same clusters to 83 pixels. At close range the renderer darkens
spots in the crown's existing UV coordinates and suppresses cyan
highlights inside them. Their radius nearly doubles on attack and
their placement on the curved cap is inferred. The bark and collar
use separate materials.

G603 and G604 retain 38 and 41 grey pixels (12) respectively.
Most lie along the trunk. Both renderers stagger short marks in the
resting bark coordinates and fade them toward the root tips and
collar. Their positions around the trunk are inferred.

## Stone Golem G609–G612

[09-stone-golem.pipe](09-stone-golem.pipe) retains the
[DM1 study’s](../stone-golem-blender/README.md) stone shoulders, spine,
limbs and fists. One loft joins the hips to the shoulders and neck.
The head uses a rounded crown, sloping temples and a projecting jaw.
A split runs through the stone over the brow. The eyes sit beneath
the orbital rims. The darker hollows on the club follow three chipped
areas along its striking end.

ReDMCSB DUNVIEW.C G0219:1636 gives all four views a 64×101 frame.
The G610 profile faces right before the F0115:5321–5331 reflection.
Use `s=-1` for the lowered profile grip and `s=1` for G611's raised
heel. G609 and G612 use `s=0` with `hit=0` and `hit=1` respectively.
The G609 crown and the G612 lunge project toward the viewer. The D1
fit allows seven rows for this perspective in G609 and G610, nine
in G612. At D2 the crown reaches toward the camera by about five
source columns at rest and seven during the strike. Both renderers
compensate above the feet. G612 braces both shins inward under the
hips and swings the club above the left fist. The shadow beneath the
clasp follows its height. Limb depth and motion between poses are
inferred.

The first 467 vertices carry the torso and raised details. The next
306 carry the study's shoulders, upper arms and elbows. The lowest
two sections set the shear origin. Vertices 2827–3098 form seventeen
rings of the club and 3099 caps the striking end. Regenerate the
[mineral finish](../../../../docs/dm1/tripo-creature-import.md#stone-golem-id-9)
after editing the geometry.

## Skeleton G619–G622

[12-skeleton.pipe](12-skeleton.pipe) keeps the jaw, teeth, vertebrae
and pelvis of the [editable DM1 study](../skeleton-blender/README.md).
Bob builds the skull around two recessed orbits, a nasal cavity and
the upper incisors. Six pairs of ribs run around the flanks to the
sternum. Each hand closes around its own grip. The bound oak shield
has six stave seams and eight iron pins. The falchion has a tapered
edge and a curved tip.

ReDMCSB DUNVIEW.C G0219:1639 and F0115:5321–5331 select the
64×80 guard, profile and rear before the 64×76 frontal attack.
Use `s=0` for G619, `s=-1` for G620, `s=1` for G621 and
`s=0;hit=1` for G622 in the assembled scene. G620 looks right.
Its mirrored form reverses the stance and the contact shadows.
The attack keeps the same horizontal scale while the guard rises.
Intermediate steps and the depth of the sword swing are inferred.

The shoulder lift keeps the inner clavicles and lower shoulder blades
anchored. The rear pose turns the shield and moves the elbows and wrist.
The blade follows the front, profile and rear outlines independently.
See the [six D1 comparisons](../../../../docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-skeleton-projection).

The 4,018 native vertices form 7,476 triangles across 82 closed parts.
The baker guards the dark eye and nose vertices at indices 145–276
and the rounded ends of the femurs at 1825–1996. G619 rows 56 and 59
and G621 rows 57 and 58 show grey below the white kneecaps. The
renderers shade these joints towards darker grey underneath and
sample bone grain in rest coordinates. The iron is cooler and more
reflective than the non-emissive oak. The roughness and iron finish
are artistic choices. Thin fingers and toes can disappear at distance.

## Couatl G623–G626

[13-couatl.pipe](13-couatl.pipe) follows the four PC34 poses on
map 4. ReDMCSB DUNVIEW.C G0219:1640 and F0115:5321–5331 select the
profile and rear before an attack. STARTUP2.C F0460:907–926 allocates
each D3/D2 pair in order. The projected graphic selects the matching
wing and coil pose even when the group has no ACTIVE entry.

| PC34 | Bob setting | Gesture |
| --- | --- | --- |
| G623 | `s=0;hit=0` | Bank left above the nine rows of shadow |
| G624, G840–841 | `s=-1;hit=0` | Sweep the wings back over the neck |
| G625, G842–843 | `s=1;hit=0` | Raise both tips and drop the tail vane |
| G626, G844–845 | `s=0;hit=1` | Open the jaw, lift the belly and bend both wings down |

The banked front also covers G838–839. The two samples usually used
for gait store the profile and rear. The native phase adds a small
wingbeat around the corresponding shoulder. The D1 bite allows six
rows above the muzzle for perspective. G624 looks right before
reflection. Its mirrored pose reflects the full coil.

Each wing carries five flight feathers and seven shorter overlapping
coverts. The keel is lighter and smoother than the surrounding vane.
The serpent has 65 sections of 16 points. The scales wrap once around
each section with 12 cells per turn after unwrapping the seam.
G626 uses 343 cyan and 47 blue source pixels. The wing tips and
feather fringes stay cobalt. Index 3 guides the recessed brown mouth.
The depth of the gape and individual feather shapes are inferred.

The mesh has 3,258 vertices and 6,292 triangles. Bob checked all 34
parts for closed volume in four poses. The baker guards the boundaries
used for the belly, ivory teeth, throat, wings and tail. The studio
export approximates the native materials without the runtime scale
relief, feather shading or wingbeat.

## Vexirk G627–G630

[14-vexirk.pipe](14-vexirk.pipe) revises the existing DM1 Bob study.
G627 and G629 each occupy 30 columns in a 64×49 frame. G628 occupies
29 columns in 32×49. G630 adds seven rows and reaches 60 columns with
the blue arcs. All views use the frame height for horizontal scale.
Both palms rise from the cuffs and the fingers spread as the arcs
emerge from inside the robe. Keep the two 42-point eyes first so only
they change from blue to white during the cast.

G627 uses dark brown (3) for the fold below the hood and lighter
brown (5) for the cloth. G630 changes these to ochre (5) and red
(8) in the raw graphic. Two map 8 LIGHT0 casts instead project
indices 3 and 5. The renderers identify the pair of browns in the
projected 64×56 cutout and keep the streaks blue in those casts.
Other palettes retain the raw red finish until verified separately.

Nine 26-point sections shape the hood from the forehead down to the
nape. The turned edge uses 25 seven-point sections along the opening.
The fabric folds back underneath the crown at both temples and over
the brow. Keep the crown at [1176,1412) and the edge at [1447,1622).
The fold depth and the way the cloth gathers at the neck are inferred
from the G628 profile.

The head has a continuous bridge, cheek, jaw and lip surface inside
the hood. The outer corners follow the curve of the orbit. G627
shades the upper iris and places a small fixed catchlight over each
pupil. Each 26-point iris retreats behind the eye during the cast.
G630 uses the five elliptical rings of each eye to fade the white
flash towards the lids.

The G630 face receives light from the forward-facing eye triangles.
The Bob baker estimates their projected area at each face vertex
in the casting pose and tapers the contribution over roughly one
eye width. It stores one byte per vertex at offsets 84 through 1175.
Both renderers apply this light only during the flash. Its intensity,
the warm reflection and the scattering at the eyelid edges are inferred.
The effect uses the fitted surface normals without ray tracing.

During G630 the wool reflects light from the raised spell. The Bob
baker integrates the projected solid angle of the casting ribbons
against the lifted folds. It stores two independent fields so a
projected blue inner trail can replace the red reflection as well.
Each field has 3,863 bytes in model vertex order up to the arcs,
with zero contribution on skin, eyes and other non-wool parts.
Existing pose visibility attenuates the reflected light. This
approximates local scattering without tracing individual shadows.
The hue and falloff on the cloth are inferred.

The sleeves at [2335,2575) each have ten sections of twelve points.
The shoulder sections spread the turn around the armpit. The diagonal
creases narrow towards the wrist. The last ring follows the ellipse
and angle of the rolled cuff at [2575,2695). The elbow seam turns
as the hands lift, so the two wrist rings keep nearly the same order
through the interpolated cast. The shape of the folds is inferred.

The curled and extended hands use the same 343 vertices per hand.
The wrists pass into gathered inner sleeves. Each hand uses the vertex
order in the open and curled OBJ files. Comparing the fitted mesh
against both sides of the CC0 hand texture identified the nail beds,
knuckles and finger creases. The shared material function shades these
landmarks relative to vertex 2779 on one hand and 3122 on the other.
Check them against both poses after any change to the simplification.
The upward-facing fingers catch warm light below the blue arcs. The grey smile, the
two bright eyes and the ochre folds follow the PC34 graphics. The
anatomy and motion between source frames are interpretations.

G627 has a small notch at the foot of the robe. In G630 it reaches
higher between the front panels. Points 37 and 38 of the first
50-point ring (starting at 1694) turn up and back between the flared
edges. The 40-point sash at 2295 forms the overlap and tapers into
this crease. The depth of the fold and its motion are inferred.

At 3863 the two outer spell arcs
each use twelve diamond sections. At 3959 the two inner trails each
use six. Each section follows the local tangent in the front view.
The fourth point faces the viewer and carries the luminous core.
Keep the first four sections of each inner trail for the red streaks
in the raw palette. The existing bloom settings control any halo.
The skin detail reads the face at [84,1176) and hands at [2779,3465).
Both renderers blend the two contact shading tables for the 3,863
vertices before the spell starts. The tables approximate how much
ambient light reaches each surface from nearby triangles.

Bob verified 26 closed parts with positive volume at rest, strike and
both gait extremes. The mesh contains 4,055 vertices and 7,998 triangles.
Types 13, 14, 24, 25 and 26 can use 24,000 indices. The Vexirk’s 23,994 corners fit
the 24,300-vertex CSB actor packet. The shared fixed array grew by 9,088
bytes per mesh from the previous 19,456-index allocation. Other
creature and item limits remain 16,384.

### CC0 anatomical sources and reproduction

[14-vexirk-face.obj](14-vexirk-face.obj),
[14-vexirk-hand.obj](14-vexirk-hand.obj) and
[14-vexirk-curl.obj](14-vexirk-curl.obj) adapt the MakeHuman Community
hm08 [base mesh](https://github.com/makehumancommunity/makehuman/blob/a8bc2d54ff0ac92e78ff71431b1023eda42bf482/makehuman/data/3dobjs/base.obj)
and [age target](https://github.com/makehumancommunity/makehuman/blob/a8bc2d54ff0ac92e78ff71431b1023eda42bf482/makehuman/data/targets/macrodetails/caucasian-male-old.target).
Both upstream files explicitly carry the September 2020
[CC0 1.0 release](https://github.com/makehumancommunity/makehuman/blob/a8bc2d54ff0ac92e78ff71431b1023eda42bf482/LICENSE.ASSETS.md).
The upstream notices identify Data Collection AB, Joel Palmius and
Jonas Hauquier (2020) and credit Manuel Bastioni (2014) for the original
target. The three derived OBJ parts are also released under CC0 1.0.
No MakeHuman program code or Tripo export is used for these parts.

Place both pinned files in a local directory with their original names.
From the repository root, with NumPy 2.4.6 and fast-simplification 0.2.0,
regenerate the three OBJ files in an existing output directory.

```sh
python3 tools/bob/fit_dm1_vexirk.py "$INPUT" "$OUTPUT"
```

The [fitter](../../../../tools/bob/fit_dm1_vexirk.py) checks the source
hashes, applies the age target at 84%, cuts and caps the head and left
hand, then reduces their triangles. It fits the brow, smile and crown
to the hood, rotates the hand into the local wrist frame and bends the
fingers for the resting pose. Bob mirrors the hands and applies the
arm transforms. The checked-in OBJ files remain directly editable.
Only the optional fitter reads the upstream assets.

### Vexirk face and palm detail

The [MakeHuman system assets](https://static.makehumancommunity.org/assets/assetpacks/makehuman_system_assets.html)
list the `old_caucasian_male` skin by `makehuman_system` as CC0.
The material in the [system pack](https://files.makehumancommunity.org/asset_packs/makehuman_system_assets/makehuman_system_assets_cc0.zip)
also carries the September 2020 CC0 notice from Data Collection AB,
Joel Palmius and Jonas Hauquier and identifies its 2048×2048 diffuse
texture. The [skin baker](../../../../tools/bob/bake_dm1_vexirk_skin.py)
checks both files against their SHA-256 hashes. Put the files
`old_caucasian_male.mhmat` and `old_lightskinned_male_diffuse.png`
from `skins/old_caucasian_male/` beside the two pinned geometry inputs.
Using the fitter's dependencies plus SciPy 1.17.1 and Pillow 12.3.0, run

```sh
python3 -B tools/bob/bake_dm1_vexirk_skin.py "$INPUT" src/engine/dm1_modern_vexirk_skin.inc
```

The baker samples the original per-corner UVs on the unreduced head
and open palm, then projects the visible surface to two 128×128
contrast maps. The maps preserve the game palette, the grey lip
highlight and the separate irises. Both hands use the same open-hand
coordinates throughout the curl. Detail on hidden surfaces is approximate.
Only the two derived maps ship with the game. CPU bilinear sampling
matches the level-zero GL samples in the red and green channels of
the final albedo layer. The source visibility masks are unchanged.

## Magenta Worm G631–G634

[15-magenta-worm.pipe](15-magenta-worm.pipe) adapts the [DM1 study](../magenta-worm-blender/README.md).
Bob uses its annular lip, paired sickles and both tooth rows. The
18-segment hide follows a low S curve, based on the original graphics
and the ring profile in [build_worm.py](../magenta-worm-blender/build_worm.py).
The mouth opens and rises in G634 while the tip curls inward. The side
view G632 shows the full length at 112×43. The front and rear views
are 64×59, and the attack is 64×67.

G632 faces right. Its distance variants G857 and G856 use the same
orientation. A mirrored profile reflects the whole coil and its floor
contacts so the tooth ring stays visible from either side. The lip,
throat and both tooth rows bend about the last neck ring. The amount
of bend is inferred from the exposed teeth in G632 and falls to zero
at the G634 strike. The two hooks keep their own roots.

Keep the hide first in the scene. The native material uses its 73 rings
of 16 points to shade each crease and leading edge. The texture wraps
once around each ring and advances one unit per four rings. The fine
wrinkles inside the folds are inferred and fade toward the narrow tip.
The lip shares the hide material but keeps its own surface. The russet belly
and magenta hide follow the study's palette. Bob verifies 49 closed
components in the 2,814-vertex, 5,432-triangle mesh. The depth of the
coil and motion between the four views are inferred. Some inner teeth
are concealed by the outer row at game scale.

G631–G634 show warm bands (9) along the folds and a red tip (8).
The map 3 D1 front and strike views draw both with brown (5). The
renderer gives the raised ring after each crease a warm upper edge,
keeping the belly dark. Keep the 32 tail vertices immediately after
the hide. The exact tint and width of each band are inferred.

## Trolin G635–G638

[16-trolin.pipe](16-trolin.pipe) uses four poses from map 2.
ReDMCSB DUNVIEW.C G0219:1643 identifies the 64×83 front and rear
frames and 64×74 profile and strike. F0115:5321–5331 chooses the
side or back before the attack. STARTUP2.C F0460:907–926 allocates
the corresponding D3 and D2 pairs.

| PC34 | Bob setting | Gesture |
| --- | --- | --- |
| G635, G862–863 | `s=0;hit=0` | Raise the club above the double crest |
| G636, G864–865 | `s=-1;hit=0` | Draw the free elbow back and extend the club forward |
| G637, G866–867 | `s=1;hit=0` | Lower the grip and lift the trailing heel |
| G638, G868–869 | `s=0;hit=1` | Reach forward as the club swings down |

The native renderer mirrors the whole G636 stance and adds a small
stride in all four poses. The D1 strike compensates for the closer
club and toes. Motion between frames and the profile depth are inferred.

The chest, abdomen, shoulder blades and spine groove share a continuous
surface. Each leg runs from the hip to the ankle. At the folded elbow
the forearm and upper arm overlap as separate solids. Bob 1.3.1 verifies
35 closed parts with 3,811 vertices and 7,458 triangles in each pose.
The baker checks the vertex ranges of the red mouth, head, legs and club.

The studio export uses solid colors. In game, both renderers combine
navy, violet and cobalt skin with green knees, shins and toes. Keep
the planar skin coordinates unwrapped. The fine surface relief and
the position of each green streak interpret the original mottling.
The roughness of the hide is 0.71 before local variation.

## Giant Wasp G639–G642

[17-giant-wasp.pipe](17-giant-wasp.pipe) uses the [editable DM1 study](../giant-wasp-blender/README.md).
The original 48×49 front and rear views show paired pale wing outlines.
The profile and strike are 48×53. Bob follows the study's forewing
curvature and vein paths in [build_wasp.py](../giant-wasp-blender/build_wasp.py).
The pale tubes frame open space so that the dungeon shows through. The
transparent film and separate hindwings of the study are omitted. Fine
veins and feet can disappear at distance.

G639 spans 45 columns across the pale wings (2–46) and 44 across
the white toes (4–47), counting from zero. The wings recede behind
the thorax, so their unprojected span must exceed the leg span.
The forewings rotate together with their veins about the thorax
pivots. The resting angle is ten degrees on the Y axis, with four
degrees of travel on either side. G642 raises the forelegs as the
wings draw back by six degrees. These angles approximate the source
silhouette under perspective. The fit varies with the wingbeat.

The native material follows the first 29 rings of 16 points with black
and gold bands. Keep the 40-point sting, two 60-point mandibles and two
47-point antennae next in the scene for their red and green finishes.
The studio export shows the abdomen in plain gold. In G642 the abdomen
swings down and forward, the jaws open and the front legs lift towards
the wings. The motion between poses and the wingbeat are inferred.
Bob verifies 76 closed components in the 2,872-vertex, 5,440-triangle
mesh at rest, attack and both wingbeat extremes.

The two dark eyes occupy vertices 1,061 through 1,228 after the head.
The Modern renderers wrap small convex lenses around each eye's rest
centre. Their highlights move with the lighting. Facet spacing is
inferred. The eyes keep their PC34 dark pigment through the strike.

All four PC34 views show yellow (11) on the legs. Keep the three
pairs of legs at offsets 1464, 1706 and 1934 before the pale feet
at offset 2176. The renderer measures each pair from foot to knee in
the resting pose. The exact widths of the brown and yellow bands are
inferred.

Each pale foot uses three four-point rings. The middle ring dips
below the joint before the claw turns inward and upward to the bone
tip in the Blender study. The bend is inferred. All six claws share
their tibia transforms and occupy vertices 2176 through 2247.

## Animated Armour G643–G646

[18-animated-armour.pipe](18-animated-armour.pipe) articulates the
[DM1 study](../animated-armour-blender/README.md). ReDMCSB DUNVIEW.C
G0219:1645 gives all four views a 64×89 frame. F0115:5321–5331
selects a profile or the rear before the attack and F0115:5529–5533
reflects the side image. STARTUP2.C F0460:907–926 allocates the
D3 and D2 pairs in order.

| PC34 | Bob setting | Gesture |
| --- | --- | --- |
| G643, G878–879 | `s=0;hit=0` | Guard with one blade upright and one raised beside the helmet |
| G644, G880–881 | `s=-1;hit=0` | Extend both blades and lift the rear heel |
| G645, G882–883 | `s=1;hit=0` | Lower one blade behind the waist plates |
| G646, G884–885 | `s=0;hit=1` | Sweep one sword across the shoulders and lift the other across the chest |

G644 faces right before reflection. The native renderer mirrors the
entire stance and adds a small step to each pose. At D1, the guard
and strike allow for the perspective of the nearest toe and blade.
The sword depths, wrist angles and step between frames are inferred.

The chest, three rolled waist plates, winged lozenge and rivets follow
the study. A rounded armet carries the narrow visor, curved lip and
eight diagonal vents. The two diamond blades turn with their gold
guards and gauntlets. The PC34 images use yellow (11) on 21, 36, 15
and 25 pixels respectively. The blades use brighter steel than the
plate. The gold is reflective and has no emission.

The [map 11 measurements](../../../../docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#animated-armour-fit-across-g643646)
cover all four native poses and their distance derivatives.
The profile pulls the helmet and elbow back and lowers both grips.
The strike lifts the high wrist with the horizontal sword.

Each leg retains the study's separate cuisse, greave and sabaton.
The cuisse has a narrower section than the greave scaling would give
it, so that its inner rim stays on its own side of the centre line.
Their local shear origins are offset to keep them attached at the
hip, knee and ankle. The renderer measures the rest depth along that
leg to place the G645 grey backing and brown straps. Keep the 436
breastplate, 141 waist and 278 helmet points first for the flute
coordinates. The baker checks these boundaries and the starts of
the blade, grip and leg groups.

Bob 1.3.1 verifies 45 closed groups with 3,935 vertices and 7,374
triangles in each pose. The individual plate assemblies overlap
as in the study. The studio export uses solid material swatches.

## Materializer G647–G650

[19-materializer.pipe](19-materializer.pipe) adapts the depth spiral
from the [CSB Zytaz study](../../../../tools/csb_models/materializer.pipe).
Five unequal coils follow the upper loops and trailing forks of G647.
Three raised ridges carry a pulse along the broadest coils. G650 thickens
the strands and unwinds two dark offshoots. The path depths, current and
motion between poses are inferred. Bob checks the 2,972 vertices and
5,452 triangles at rest, both gait extremes and full attack.

ReDMCSB DUNVIEW.C G0219:1646 and F0115:5321–5344 select the
64×84 frames. On map 11 the Materializer and Oitu use replacement
ordinals 9 and 10 (0xA9). DUNVIEW.C:2810–2814 converts those to sets
8 and 9 before F0093:2017. VIDEODRV.C G8175:840,847 and F8160:3558–3560
supply amber VGA values (56,40,0) and (56,32,0) in full light.
The core has cyan (4) above deep blue (14) with a white spot (15)
in G647 and G650. Modern uses a solid orb with a shaded highlight.

G648 retains the core and 112 sparks along the coil paths. Each
step in the five lists moves a spark by an eighth of the local
segment along its tangent before the lateral drift. The two endpoints
of each path and the top bend stay anchored. The steps follow the
[map 11 profiles](../../../../docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-materializer-projection).
The same sparks remain on the full coils in G647 and G650.

G649 has 58 opaque samples, all in the core. Both renderers hide
the lost strands and their floor shadow. The 320 triangles of the
G649 core fit columns 24–38 and rows 3–15. The derived profiles
and cores use their own verified bounds at D2 and D3. Mismatched
receipts keep the full model.

## Water Elemental G651–G652

[20-water-elemental.pipe](20-water-elemental.pipe) revises the existing DM1
study. The 112×27 pool pulls its rim inward as the central swell and twelve
ridges rise into the 112×80 splash. The highest jet sits left of center.
In G652 the middle of the column fills the space between the ridges.
The five jets taper over their last three rings. The central fork
ends below both neighbors and the outer jet bends to the right.
The [map 10 masks](../../../../docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-water-elemental-projection)
measure the combined outline in both reflections.
On map 10 the two deep blues at indices 9 and 10 have blue channel
values of 162 and 130 with no red or green. Cobalt ridges and white
spray follow indices 14 and 15. The native renderers vary the gloss
and color of the rising water together. Studio exports use fixed swatches.

The rim spans 95 source columns at rest and 85 on attack. At rest
the fan is 54% as deep as it is wide. Ten lobes spread along the
floor. The raised lip projects about 42% of a radius closer to the
camera than the centre. Both presenters account for this difference
when fitting the height. The surge returns to the round base.

Bob verified 62 closed components in the 2,809-vertex, 5,370-triangle
mesh at rest, strike and both gait extremes. The water is opaque.
Its depth and motion between the two frames are inferred.

Two crossing ripples move through the posed water. Their directions
and spacing are inferred. One travels one wavelength per animation
cycle and the other travels two. Their slopes turn the highlights
without moving the surface. The white spray retains its own finish.

G651 and G652 retain 61 and 113 white pixels (15) in the map 10
front views. The renderer follows the final ring of each of the
twelve crests and five jets before the nine larger drops. Keep
these groups at offsets 649, 1513 and 1813. The glint on each
drop fades as its surface turns downward. Highlight sizes are
inferred from the two source frames.

## Oitu G653–G656

[21-oitu.pipe](21-oitu.pipe) revises the existing DM1 study. All four
graphics are 112 pixels wide. The side view is 81 pixels high and
the others are 77. The unmirrored G654 looks right. The long legs have
thorny edges and green forks. Two shorter pairs sit behind the claws.
G656 lifts the shell, spreads the claws and extends the central needle.
The movement between frames and the leg depths are inferred.

The renderer varies the orange and red shell color using rest coordinates.
The same coordinates carry shallow ridges and scattered pits along
the orange streaks. These fine details are inferred and fade with
distance. Only the body material receives the shell relief.
The studio export uses solid colors. The front and rear projections
compensate for the depth of the nearer knee and foot. Some spines
overlap in profile.

One shell now connects the two raised brows to the abdomen. The
depth of the central groove and the lip above the needle are inferred.
Its 26 rings of 28 vertices and two poles occupy the first 730 slots.
The 2,710-vertex, 5,200-triangle mesh has 55 connected components.
Bob verified all 51 named parts as closed volumes at rest, at both
gait extremes and on contact.

G653 and G656 have white points (15) along the claws. The last ring
of each five-ring hook and four-ring fang carries this finish. Keep
the hooks at offset 1900, the fangs at 1980 and the needle at 2158.
G656 adds seven yellow pixels (11) over the eyes and a grey needle
tip (12 and 1). The renderer places yellow on the four upper spines
starting at offset 998. The highlight sizes and timing are inferred.

## Demon G657–G660

[22-demon.pipe](22-demon.pipe) revises the existing DM1 Bob study.
The 64×87 front and rear and 64×89 profile and attack guide the
arched back, horned brow, gold eyes, coiled arms and split toes.
G660 uncurls the arms, opens the jaw and tips the torso forward.
One surface now joins the pectorals, shoulders and neck. The cobalt
waist narrows between the rib cage and hips. The muscle contours,
gait and reach are inferred. The coils are thicker than the narrow
tips in the original. The cobalt accent differs from the warm
map 12 reference at D1. The [native proportion fit](../../../../docs/dm1/tripo-creature-import.md#native-demon-proportion-fit)
advances both knees without moving either foot. The leading hook rises
beside the brow and extends towards the viewer on attack.

The waist uses the first 122 vertices. The skull follows it to
keep the red mantle at its original offset. The torso starts at
316 and has 26 rings of 20 vertices between its two poles. Bob
verified all 36 named parts as closed volumes at rest, on contact
and at both gait extremes. The mesh contains 41 connected components,
2,787 vertices and 5,410 triangles.

The Modern renderers add shallow striations to the ochre body.
These fine lines are inferred. Keep both 42-point biceps starting
at vertex 1,349 and the two arm tubes immediately after them.
Each tube has 19 rings of nine vertices. Its texture wraps once
around each ring and follows the curl through the strike.

G659 marks the spine in red (8). Map 12 at D1 maps those 164
red pixels, including the shoulder edges, to palette entry 5. Modern
uses the brighter source red along the raised spine and brown in
the adjoining folds. Bob's mantle has four eight-point rings starting
at vertex 284. The first point on each ring traces the crest.
The gradient and its width are inferred.

G657 and G660 retain white (15) at the tips of the four toes.
Keep the three eight-point rings of each toe together from offset
2115. The renderer shades their roots cobalt and the last ring ivory.
G660 adds two white pixels inside the open mouth. The two fangs at
offset 1072 brighten as the jaw opens. The timing is inferred.

The unmirrored G658 profile faces screen right. Its two derived images
G909 and G908 retain this orientation. Both Modern presenters check the
depth, graphic and F0115 mirror flag against the F0147 group direction
before orienting a side view. Conflicting receipts keep the original
presentation. The correction affects only the rendered profile and
leaves group directions and attack decisions unchanged.

## Lord Chaos G661–G664

[23-lord-chaos.pipe](23-lord-chaos.pipe) builds a separate mantle,
fluted robe, bell sleeves and horned visor. G661 and G664 have two eyes, each with
three dark red samples (9) around a center (8). Map 12 D1 draws
the G661 centers at (28,16) and (34,16) in palette entry 5. G662
exposes one eye on the right before mirroring. G663 uses black for
all 5,031 opaque samples. G664 adds four white samples at the hand.
The lifted cuff exposes four pale claws across the front of the robe.

ReDMCSB DUNVIEW.C G0219:1650 and F0115:5321–5344 select the
64×94 side or the 64×96 back ahead of the attack. STARTUP2.C
F0460:907–926 allocates the derived pairs. The D2/D3 profiles
are 917/916 and the raised hand appears only for 664, 921 and 920.
Bob 1.3.1 checks 2,782 vertices and 5,300 triangles in four poses.
The depth of the folds, the motion of the torn edges and the
reflection on the back of the cloak are Modern interpretations.

## Red Dragon G665–G668

The [neck and jaw controls](../../../../docs/dm1/modern-creature-motion.md#dragon-joint-controls)
export two parented pitch joints. The other tracks remain baked.

[24-red-dragon.pipe](24-red-dragon.pipe) adapts the [DM1 Red Dragon study](../red-dragon-blender/README.md).
The 128×94 front and rear views show the shoulders braced low, with
a narrow tail loop above them. The 144×94 profile guides the forearm
reach and depth. The Pipe omits the study's wings, long horns and crest.
G668 turns the head forward, lifts the upper fangs and opens the jaw
around a dark throat. Keep the 90-point tongue first for its separate
finish. Bob verifies 122 closed components in the 4,038-vertex,
7,588-triangle mesh at rest, attack and both gait extremes. The Dragon
uses the existing 24,000-index allocation for detailed actors. The
importer checks the vertex ranges of the six throat plates, the brow,
the nostril rims and the two pairs of arm guards. The softer throat
and harder scales have different roughness.

Map 13 allows only creature 24. ReDMCSB DUNVIEW.C G0219:1651 gives its
replacement ordinals as 0xCB. DEFS.H:2018–2019 reads 11 for color 9 and
12 for color 10. DUNVIEW.C:2805–2814 subtracts one (COMPILE.H:1039)
before F0093:2017 installs the sets. C25 VIDEODRV.C G8175:854–867 and
F8160:3543–3560 give RGB6 (32,0,0) and (24,0,0) at LIGHT0. Index 8
adds (63,0,0). The native G665 bitmap contains 3,481 pixels of index
9, 1,990 of index 10 and 386 of index 8. The Modern vermilion hide
and copper highlights interpret those reds under room lighting.

The current host D1 draw uses the shrink table and substitutes indices
1 and 14 for 9 and 10. This produces grey and blue in the indexed
capture. The palette comparison uses decoded G665–G668 with the C25
replacement colors. The mesh checks use the actual host writer masks.

The [map 13 comparison](../../../../docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#red-dragon-anatomy-and-palette)
covers the four native poses, the reflected profile and both distant
profiles. Keep the 23 twelve-point tail sections at vertices 3762–4037.
The two rear-facing points 5 and 6 on each central section carry a
bright red stripe with softer margins. The pigment stays with these
scales as the tail uncurls. Its sheen is inferred.

The G665–G668 eyes use the posed normals of the two convex Bob lenses.
A warmer outer edge shades into the yellow centre. The upper reflection
is inferred. The separate dark slits, sockets and silhouette are unchanged.

In PC34 G668, rows 48–56 show a pair of light grey bands (index 2)
converging around a groove (indices 12 and 1). The tongue uses its
open-jaw Bob X and Y coordinates for the whole motion. The distance
to each band controls grey shading and roughness. The sheen and
interpolation between the source bands are inferred.

The native bake translates the [study's Voronoi scale pattern](../red-dragon-blender/build_dragon.py)
into a repeating 64×64 tile. Its neutral value is 128. Both renderers
use the same tile to modulate hide color and roughness, fading it with
distance and the creature detail setting. OpenGL uses the free alpha
channel of the existing mesh detail texture. The oblique projection
stays fixed in the rest pose and stretches on some side surfaces.
The jaw arc, throat depth and tail motion are inferred. The profile
retains a higher tail loop and a more turned head than G666.

## Lord Order G669 and Grey Lord G670

The two 64×93 PC34 fronts share brown skin (index 5). G669 has black
eyes and 38 blue shoulder pixels. G670 uses blue only at (28,13) and
(34,13). Yellow trim follows the cuffs and hem. Both robes use neutral
greys, with more white in G669. The Grey Lord's beard is white.

[Lord Order](25-lord-order.pipe) and [the Grey Lord](26-grey-lord.pipe)
reuse the CC0 head and hand from the [Vexirk study](#cc0-anatomical-sources-and-reproduction).
The CSB Lord Order holds his arms apart. G669 folds them across his
chest. One hand slips under the opposite cuff. The five raised ribs
on the peaked headdress, three gold stripes on each blue shoulder and
scarlet clasps follow the front. The dark area below the red lining is
interpreted as boots. G670 has a beard, knotted belt and gold trim.
Both renderers apply the existing wool weave to the robe and sleeves.
The cloth folds, hand angles and depth are inferred from the single
front. Neither Lord has a separate source profile or attack.

The G669 mesh has 4,045 vertices and 7,962 triangles. The full 93-row
height sets the horizontal scale, leaving the six empty columns either
side of the hem in the source frame. Its 23 parts have closed volume
at rest, both gait extremes and the alternate animation pose.
The G670 mesh has 3,931 vertices and 7,758 triangles. The baker checks
the vertex ranges for exposed skin, lips and gold. Keep the two
14-vexirk OBJ files beside the assembled Pipe. The combined roster
now exceeds 65,535 vertices and uses 32-bit base offsets. Triangle
indices within a mesh and motion indices remain 16-bit.

ReDMCSB DUNVIEW.C G0219:1652–1653 defines both 64×93 fronts.
ENDGAME.C F0446:829–831 centers the active group and faces it toward
the party. Line 894 selects Lord Order and line 903 alternates the
group between Lord Chaos and Lord Order. The final type change at
line 910 selects the Grey Lord. The controlled map 12 test isolates
the two fronts from the preceding explosions and fluxcages.

## Rebuild or inspect

Normal builds compile the checked-in C tables. To reproduce them from the
repository root, install [Bob 1.3.1](https://github.com/Bndrwe/bob) on PATH.
The tested Python environment uses CPython 3.14 on Linux x86-64.

```sh
python3 -m venv .codex-scratch/bob-env
. .codex-scratch/bob-env/bin/activate
python3 -m pip install numpy==2.4.6 fast-simplification==0.2.0
python3 tools/bake_dm1_bob_creatures.py --check
```

Omit `--check` to rewrite `src/engine/dm1_modern_creature_bob.inc`.
For a standalone studio inspection, export assembled Pipe files and the
OBJ inputs to a scratch directory. Bob resolves paths from the current
working directory.

```sh
python3 tools/bake_dm1_bob_creatures.py --check --export .codex-scratch/bob-review
cd .codex-scratch/bob-review
bob eval --strict --scene --out armour.glb --render armour.png 18-animated-armour.pipe
bob eval --strict --out armour-strike.obj 18-animated-armour.strike.pipe
```

Studio lighting and material previews differ from the game's lighting,
native occlusion and sampling. The strike script contains both the contact
mesh and its final lunge. A single-part export selects the latter.

## Editing the scenes

- The baker prepends `common.pipe` and expands each `#include` fragment.
  Coordinates are in metres, with +Z up and −Y forward. The native mesh
  uses +Y up, +Z forward and a normalized height of 1.8.
- Names starting with `body_`, `accent_`, `dark_` and `light_` select the
  four native material slots. The runtime owns the palette. The studio
  export approximates those swatches for review.
- A `#lod` rule gives a part name, target triangle count and case-insensitive
  regular expression. The first matching rule groups named Bob imports.
  `omit` excludes details. The offline simplifier budgets triangles by
  connected surface area and uses quadric edge collapse with a grid fallback.
  Bob loads the results through `load("@group.obj")`. Imported surfaces
  can contain open seams, so only newly constructed solids must be watertight.
- `s` is sampled at −1, 0 and 1. `hit=1` at rest supplies the creature's
  contact pose. The `#strike` operation applies the final forward lunge in
  Bob about the model's lowest point. Keep part names, vertex order and
  faces unchanged in all samples.
- The C builder interpolates gait and adds the clamped strike displacement,
  recomputes normals, and keeps the model grounded. Source gameplay still
  supplies the phase and attack inputs. These poses do not establish original
  animation timing or exact visual parity.
- `#snap` followed by group names rounds those inputs to the native 1/8192
  grid before simplification.
  `#deduplicate` followed by group names removes oppositely wound triangle
  pairs in those groups without requiring closed study surfaces.
- The optional `#closed` directive removes doubled, oppositely wound
  triangles left by simplification. Bob then verifies closed volumes on
  imported parts in every pose. The Stone Golem uses this check. After
  editing its poses, also regenerate its [mineral finish](../../../../docs/dm1/tripo-creature-import.md#stone-golem-id-9).
- The baker checks pose topology, quantized coordinate range, table offsets
  and mesh limits. Run the mesh, catalog and CPU/GL creature rendering tests
  after changing the scenes.
