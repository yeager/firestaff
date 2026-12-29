# Importing a Tripo creature into DM1 Modern

The offline tool reads one static GLB 2.0 and generates a C include for
`DM1ModernCreatureMesh`. It never connects to Tripo. The input must be an
authorized export. Keep the GLB and any source-media references private.
Each generated file records the input SHA-256, PC34 creature ID, original
triangle count, requested reduction, smoothing and seam options. A hash identifies the
input for regeneration and does not establish its author or reference source.

## Preparing a full-resolution or meshopt export

`tools/dm1-tripo-lod/prepare.mjs` uses glTF Transform and meshoptimizer
offline. Install the pinned packages once. The conversion and tests then
use local files only. Tested with Node.js 24.24 and pnpm 11.25.

```sh
pnpm --dir tools/dm1-tripo-lod install --frozen-lockfile --ignore-scripts
node --test tools/dm1-tripo-lod/test.mjs
mkdir -p .codex-scratch
node tools/dm1-tripo-lod/prepare.mjs "$FULL_GLB" .codex-scratch/reduced.glb 5000
```

Choose an unused output path. The command prints both file hashes, triangle
counts, welded positions and material/texture counts. Pass the resulting
GLB to the Python importer with `--weld-seams`. No Node dependencies are
needed to build or run the game.

The default preparation uses meshoptimizer's
GPU-oriented triangle order and remaps every vertex attribute. Pass
`--no-gpu-order` to disable this pass. The report
includes a 16-entry LRU cache simulation before and after ordering. This is
an offline diagnostic, and does not establish a frame-time improvement.
Use `--no-gpu-order` for reviewed DM1 imports with index-sensitive
corrections. The current native Modern renderer expands triangles into
draw arrays, so this option does not accelerate its existing draw path.
The [meshoptimizer JavaScript API](https://github.com/zeux/meshoptimizer/blob/master/js/README.md)
and [MIT license](https://github.com/zeux/meshoptimizer/blob/master/LICENSE.md)
describe the remapping and licensing terms.

This pass accepts a single static indexed triangle primitive with
embedded resources, including `EXT_meshopt_compression` and
`KHR_mesh_quantization`. It decodes and dequantizes the data, welds exact
duplicates and fits a budget of 1–5,461 triangles (default 5,000).
The simplifier considers normals, UVs and vertex colors while allowing
collapses across atlas seams and pruning small components. It retains
material bindings and original texture images. Review the result for
texture distortion or missing geometry. Lower the target when the result
exceeds 4,096 welded positions. Geometry-only exports have no PBR maps or
colors to recover. The downstream native shading limitations still apply.

Static 4K Tripo exports can include two unused optional declarations,
`KHR_materials_volume` and `FB_ngon_encoding`. The loader accepts these
only when the file contains no corresponding payload or requirement.
glTF Transform may log the missing optional extensions in this case.
The prepass discards a malformed VEC3 tangent placeholder only if every
component is zero or NaN. Nonempty malformed tangent streams are rejected.
Input limits are 256 MiB, four million vertices and six million triangles.

## Swamp Slime (ID 1)

The private realistic Tripo export contains a squat 4,830,664-triangle
slime with SHA-256
`710bca67be10a7792deeafdf0ad3f6132350ace29e62e1ee2d4a7f0472ee7522`.
The [PC34 reference](greatstone_graphics_reference.md) identifies the
64×66 G588 front and 64×69 G589 attack. Five cyan siphons hang beneath a
green hood. During the attack, both outer tips curl upward and the middle
strand reaches forward. The right tip extends into the three extra rows.
The renderer fits both poses to the rest width, keeping the flared amber
foot and hood at the same scale.

Set `FULL_GLB` to the realistic study. Rebuild the import after changes to
the mantle bake in `assets-v2/creatures/modern3d/bob/01-swamp-slime.pipe` or
the articulated parts in `assets-v2/creatures/modern3d/bob/details/01-swamp-slime.pipe`.
The importer evaluates the latter directly in Bob 1.3.1.

```sh
node tools/dm1-tripo-lod/prepare.mjs "$FULL_GLB" .codex-scratch/slime.glb 3000
python3 tools/import_dm1_tripo_glb.py .codex-scratch/slime.glb \
  src/engine/dm1_modern_tripo_swamp_slime.inc --creature 1 --weld-seams \
  --swamp-slime --bake-normal-maps --check
```

The reduced GLB has SHA-256
`b6ac2ca44cae88461f5c75f2f1875e581a28f0891a374177e82401416a127148`.
The hash-guarded fit drops an opposing pair of duplicate faces, relaxes the
closed hull four times, and matches Bob's mantle in overlapping height bands.
The importer transforms the sampled Tripo normals and seats red spores on
the foot and hood. Five Bob spline tubes carry separate attack positions
and normals. Blue recesses, reflective drops and a scalloped lip join the
siphons to the Tripo mantle. Bob measured 5,446 faces, 2,793 vertices and
35 closed components at rest, on attack and at both gait extremes. The
profile and rear are interpretations of the front and attack images. The
material approximates wet opaque gel.

On map 4 the D1 renderer maps G588 index 10 to deep blue (14).
Modern uses the cool grooves in the Tripo mantle and the undersides of
the five Bob siphons for the darker blue. The rest normals keep the
markings attached when the tips curl upward in G589.

## Realistic Giggler (ID 2)

The DM1 Giggler uses a textured, text-guided Tripo export with 4K maps,
4,876,418 original triangles and SHA-256
`0a8bbe513af127ae19a628f931182429bfdf37cb42b0ff53dc90384b201f6a12`.
Set `FULL_GLB` to that private export. Use the Node dependencies above and
the Python dependencies below. Run once with a fresh intermediate path.

```sh
node tools/dm1-tripo-lod/prepare.mjs "$FULL_GLB" .codex-scratch/giggler.glb 5400
python3 tools/import_dm1_tripo_glb.py .codex-scratch/giggler.glb \
  src/engine/dm1_modern_tripo_giggler.inc --creature 2 --weld-seams \
  --realistic-giggler --bake-normal-maps --check
```

The intermediate GLB has 5,388 triangles and SHA-256
`5515f1f8f23db09e1fb8aac97c3c9796a9a424bcefe2c9fa165b5c56b98488e4`.
The reduced study contains 5,388 triangles and 2,677 welded positions.
The importer removes 13 pairs of reversed duplicate faces and collapses
four pinched edges. The resulting mesh has 5,346 triangles and 2,667
positions. Bob 1.3.1 found it watertight at rest, at both stride limits
and on attack.

The [Greatstone PC 3.4 comparison](greatstone_graphics_reference.md)
identifies the front as G590. Locally decoded G590–G592 show a raised
blue hand, opposite high elbow, green running legs and a brown body.
Bob 1.3.1 on PATH is required to evaluate
`assets-v2/creatures/modern3d/bob/details/02-giggler.pipe` during import.
The shoulder guides place the high elbow in front of the ear in
profile and the other hand ahead of the brow. The knee and ankle guides
alternate with the existing gait. The trailing ankle follows part of
the shin rotation as the heel lifts. The rest profile spans 1.00 units
in front of the body and the rear heel reaches 0.99 behind it. The
three 48×48 views share a horizontal scale of 48 / 2.03 pixels per
model unit before perspective. G590 repeats on attack, with a reduced
forward motion in Modern.
The detailed face, ears and clothing remain features of the Tripo
interpretation. The arms hold their asymmetrical pose during the stride.
The eye whites use a narrower roughness range than the surrounding
skin and retain their contrast across atlas seams.

The 256×256 contrast map uses the original Tripo atlas. It occupies the
green channel of the same GL layer as the Mummy's linen. Long UV edges
cross unrelated atlas islands after simplification. Both renderers retain
the baked corner colors alone on those faces. The roughness, metallic and
limb color samples remain independent of this multiplier.

On map 9, G590 uses 171 cyan samples (4) and 150 blue samples (14).
G591 and G592 retain both tones. Modern shades the blue skin beyond
Bob’s shoulder guides using the angle between the camera ray and the
posed surface normal. The smooth boundary between the two colors is an
interpretation of the original pixels.

The earlier four-view and single-view Giggler studies are not registered.
The earlier four-view conversion option is retained for reproducing that
study against its original reduced GLB.

## Realistic Wizard Eye (ID 3)

The private Tripo export contains a textured central globe with 4,999,090
triangles and SHA-256
`129113351692816ce89c5e561c49ef343ad5df0df7b139d82cce74380d94ac15`.
Set `FULL_GLB` to that file and use a fresh intermediate path.

```sh
node tools/dm1-tripo-lod/prepare.mjs "$FULL_GLB" .codex-scratch/wizard-eye.glb 3300
python3 tools/import_dm1_tripo_glb.py .codex-scratch/wizard-eye.glb \
  src/engine/dm1_modern_tripo_wizard_eye.inc --creature 3 --weld-seams \
  --wizard-eye --bake-normal-maps --check
```

The intermediate GLB has SHA-256
`e04ada73fb7fd414729368323192ddb0dc7e964f3e1c748f1406d6ac823e0e8a`.
The reducer leaves a closed 3,300-triangle globe. The importer rotates
the sculpt to +Z, softens the sharp scales and fits a convex cornea.
The [PC34 reference](greatstone_graphics_reference.md) identifies only a
front (G594) and attack (G595). Both show an asymmetric crown of ten small
eyes, cream and gold highlights, a turquoise hide and a central eye.
The depth and rear are interpretations of those views and the Tripo study.

At row 39 of G594 the body spans 53 of the 64 columns. The outer
stalks set the width of the whole model. Fitting the globe separately
increased its projected width on that row from 44.1 to 52.9 columns
on map 5 at (1,7) looking north. The scale normals blend toward the
rounded surface and roughness falls from 0.49 on the hide to 0.20 on
the cornea. The attack pose keeps a quarter of the generic lunge so
the moving crown stays inside the G595 height.

Bob 1.3.1 evaluates `assets-v2/creatures/modern3d/bob/details/03-wizard-eye.pipe`
at import time. It contributes 2,140 triangles of curved stalks, sockets,
pupils and a glint. The pupils look sideways with the gait. G595 draws
the crown inward, rounds the central pupil and changes its gray iris to
red. The native table includes attack deltas for position and normal.
The original seven-stalk Bob study is retained as a fallback.

G595 mixes brown (5) with red (8) around the round black pupil.
Rows 36–41 show brown beside the pupil and more red farther out.
The Modern blend follows the elliptical radius of the cornea in
rest coordinates. The width of this inner ring is inferred. The
pupil and white reflection remain separate Bob parts.

G594 and G595 have 360 and 347 gold samples (11) respectively. The
renderers place gold along the raised sides of the Bob stalks and on
bright scales around the iris. A height correction accounts for the
brighter brow in the Tripo texture. The pattern remains attached to
the surface as the stalks curl inward.

Both renderers sample a 256×256 radial iris pattern on the cornea. This
map occupies the alpha channel of the existing GL contrast layer. The
rear projects to its neutral margin and triangles crossing the rear pole
use their baked corner colors. Source visibility still uses the separate
sprite layer. Bob verified all 33 components of the 2,786-vertex,
5,440-triangle mesh as closed at rest, on attack and at both gait extremes.

## Ruster (ID 5)

The private G600-guided Tripo export has SHA-256
`7cdc16529ad1a5f2c891860cb93de1b2b133b75ba40f1a09723da58a249a3cf7`.
Its 4,490 triangles include a fused ground shadow and 18 open edges.
The G601 profile shows a much longer body than the single-view study.
The importer transfers relief and surface variation from 403 raised
carapace samples onto Bob's nine staggered rows of ten closed plates.
Each plate has an ochre crown with a pale rim. The shell, legs and tail
share the Scorpion and Oitu chitin shader. An oblique projection in the
rest pose keeps the pits and ridges on their own plates during a stride.
The importer and runtime recalculate normals on the moving surface.

```sh
python3 tools/import_dm1_tripo_glb.py "$RUSTER_GLB" \
  src/engine/dm1_modern_tripo_ruster.inc --creature 5 --ruster \
  --weld-seams --average-seam-colors --check
```

Bob 1.3.1 evaluates `assets-v2/creatures/modern3d/bob/details/05-ruster.pipe`
at rest and at both gait extremes. Each step raises three alternating
feet, moving both hooked claws on each foot with their legs and swaying
the green feelers and blue fork. G600 repeats on attack, so the existing forward lunge remains.
ReDMCSB `DUNVIEW.C` G0219:1632 and F0115:5321–5331 select the
48 by 49 front and rear images or the 80 by 49 profile. G601 faces right
before reflection. Its D2 and D3 derivatives are 795 and 794. The fork
appears on the left in both G600 and G602, so the rear pose reflects
the whole asymmetrical stance. D1 placement compensates for the nearer
feet projecting below the reference frame.

Map 8 group 0x104c viewed from (23,11) facing north gives these D1 counts
under dungeon palette 0. The projected pixels use the original indices
directly. The previous cyan edging came from remapping index 9 to 4.

| PC34 image | Ochre (9, #614100) | Cyan (4, #00dbdb) |
| --- | ---: | ---: |
| G600 front | 455 | 11 |
| G601 profile | 546 | 12 |
| G602 rear | 509 | 11 |

The blue fork has cyan tips. The legs, knee plates and tail use rust
and the hooked claws use gold. The fine texture, depth of the shell
and joint positions are interpretations of the three source images.
The 35 Bob parts contain 164 closed components, 3,814 vertices and
6,972 triangles at rest and at both stride extremes. The attack lunge
is applied by the engine.

## Screamer (ID 6)

The private G603-guided Tripo export has SHA-256
`6ef3234a7532627b946b01c589796c2409dfb56be4f219b824b950bfdfe75b72`.
It has 2,613,343 positions, 4,997,884 triangles and no animation.
The green crown, cyan islands, yellow collar and brown root fan agree
with the PC34 image along the X axis. The side profile has a flat,
almost rectangular crown. Keep the rounded Bob volume and the G604
root sweep. Use this model's own sampling path with the pinned Node
dependencies from the preparation section.

```sh
python3 tools/import_dm1_tripo_glb.py "$FULL_GLB" \
  src/engine/dm1_modern_tripo_screamer.inc --creature 6 --screamer --check
```

Omit `--check` to regenerate the table. The importer and meshopt sampler
check the reviewed hash before decoding. The sampler reads every 29th
position and UV without expanding the index buffer. The importer
matches four nearby samples at each Bob vertex, separating the yellow
stalks from the bark and green foliage. Each of the 77 crown rosettes
moves as a unit toward the sampled surface, by at most 0.0181 units
along either horizontal axis. Depth restoration is inferred from the
Bob volume. The table stores the adjusted linear RGB, roughness,
metallic response and crown offsets. The shader keeps its existing
animated flecks and bark relief. The Tripo normal texture is unused.

## Rockpile (ID 7)

The existing PC34-guided Tripo export of G605 has 4,500 triangles and
SHA-256 `1df2fad58d4d6c01d55d9b5afba3e017255216e2209c8d171688832703536ae5`.
Use the original private GLB directly. This fit also requires Bob 1.3.1 on
`PATH` to evaluate `assets-v2/creatures/modern3d/bob/details/07-rockpile.pipe`
at rest and on attack.

```sh
python3 tools/import_dm1_tripo_glb.py "$ROCKPILE_GLB" \
  src/engine/dm1_modern_tripo_rockpile.inc --creature 7 --rockpile \
  --weld-seams --average-seam-colors --smooth 10 --keep-largest \
  --bake-normal-maps --check
```

The importer welds and smooths the 4,486-triangle connected hull, reduces
it to a target of 2,250 triangles and removes paired faces and pinches.
This leaves a closed 2,224-triangle core. Install the pinned reduction
dependencies below even though this preset takes no `--triangles` argument.

Bob adds 29 individually shaped stones, a splintered timber, an eye under
the wood and eight red arcs. The stones sample gray regions of the original
Tripo surface for color, roughness and metallic values. Each stone has
baked contact shading and its own grain orientation. When mesh detail is
enabled, both renderers reuse the built-in wall material's mineral grain.
They skip this step for a custom wall texture.

For the 29 Bob stones, both renderers blend the normal of the posed
triangle with the original vertex normal. This keeps the broad planes
visible while softening the bevels. The blend is inferred from G605
and G606. The core, timber, eye and lightning retain their own normals.

During G606 the front stones part and darken, the timber turns to the
opposite diagonal and the eye and bolts emerge. The position and normal
deltas for the Bob parts use units of 1/8192. G606 grows to 64 rows from
G605's 43. The rubble scales by 43/64 vertically and keeps the resting
horizontal scale so the longer bolts have room above it.

Bob reports 52 closed components for the combined 2,704-vertex,
5,200-triangle model in both poses. The original resting views repeat
G605, so side and rear anatomy are inferred. Some stone edges and bark
splinters remain angular in close-up.

## Ghost (ID 8)

The private G607-guided Tripo export has SHA-256
`3cbc8ba36f25ce0a24283dca771de10130f6f052c1b3243d6f40452d4f78b9da`.
The original sprite leaves the torso open between a dotted green outline
and red eyes. The long Tripo trails overlapped the Bob shroud and
made the arms and tail too thick. The importer keeps both complete
eye shells from the 4,496-triangle study. It rejects a mesh that
joins either eye to the surrounding trails. The eyes use averaged
atlas color and one PBR sample per welded vertex. The open geometry
leaves the torso transparent.

```sh
python3 tools/import_dm1_tripo_glb.py "$GHOST_GLB" \
  src/engine/dm1_modern_tripo_ghost.inc --creature 8 --ghost \
  --weld-seams --average-seam-colors --smooth 5 --bake-normal-maps --check
```

Bob 1.3.1 evaluates `assets-v2/creatures/modern3d/bob/details/08-ghost.pipe`
at rest and on attack. Its hood, wisps, arms, eight hooked fingers and
tapered mouth add 2,548 triangles. Each control point in `p` gives the
rest position followed by the strike position in Bob coordinates.
The eight hooks use a shared radius profile with wider roots on the
two outer fingers. The middle pair on the right curves farther inward
than its counterpart on the left. The [map 3 comparison](../parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-ghost-projection)
covers both reflections and all three depths.
G608 raises the hands above the hood and opens the green mouth. The
eyes stay level on screen in the taller frame. The tail curls right.
The runtime applies signed offsets in Bob units and recalculates
geometric normals during the strike. Both renderers fit the 64-column
frame to 1.312 units. The lower wisps drift as the creature moves.
The displacement and its slope go to zero at the waist so the hood
and eyes remain unaffected.

G607 and G608 each use index 11 for one yellow pixel per red eye.
The 20 Tripo eye highlight vertices and the Bob mouth share material
slot 3. Only the highlights among the first 193 vertices emit yellow.
The remaining 1,316 vertices come from Bob and retain their green shading.
If the import order changes, update the boundary in
`dm1_creature_vertex_material` and check both poses in darkness.

Bob reports 24 closed components across 1,509 vertices and 2,926
triangles at rest, midway through the strike, at full extension and
at both gait extremes. G607 repeats for all resting views. Side and back depth are interpretations, and the fine
disconnected wisps can break into dots at a distance.

## Stone Golem (ID 9)

The original [Stone Golem study](../../assets-v2/creatures/modern3d/stone-golem-blender/README.md)
provides the spine, shoulders, limbs and fists. The [Bob scene](../../assets-v2/creatures/modern3d/bob/09-stone-golem.pipe)
joins the hips, chest and neck with one shell and builds the head,
facial features and chipped club. G609 holds the
club in both hands across the chest. The forearms drop together in
G612. The left fist and the club share a pivot through the strike.
Bob poses the sculpt's thighs, shins and feet separately. The Golem
shifts its weight onto a bent knee and turns the trailing foot outward.
G610 lowers the grip to the waist and exposes one recessed white eye.
Both rasterizers use the Golem's lateral extent to keep the shoulders
at a consistent scale as the club swings forward.

The private G609-guided Tripo export has SHA-256
`becbbd5e1f612971d1f2bd18bc66f40868827743194c476d2d6f9e9ae4f2ec44`.
The study includes a fused floor shadow. The importer samples the visible
stone above that shadow and stores three bytes of brightness, roughness
and metallic data per Bob vertex. The sockets and white eyes retain their
own material slots. The sides and back reuse the frontal stone texture.
Both renderers overlay mineral grain from the built-in wall on the body
and club. Rest coordinates keep the detail attached through the strike.

G609 and G612 show a dark area beneath the forearms. Modern approximates
this local shadow on the torso from the height of the clasped hands in
two front poses. The low G610 grip shades the waist. The inner thighs
and shins darken toward the narrow gap seen in G611. Three recessed
patches on the club have separate occlusion that moves with the striking
end. The crest, sockets and eyes keep their own materials.

```sh
python3 tools/bake_dm1_bob_creatures.py --check
python3 tools/import_dm1_tripo_glb.py "$STONE_GOLEM_GLB" \
  src/engine/dm1_modern_tripo_stone_golem.inc --creature 9 --stone-golem \
  --weld-seams --average-seam-colors --check
```

Regenerate in this order after changing the Pipe scene. The finish records
a hash of the Golem rest coordinates because sample order follows the Bob
bake. The 28 Bob parts contain 3,583 vertices and 6,746 triangles. Bob
verified closed geometry at rest, half strike, full strike, profile and
rear. G609–G612 constrain the silhouette. Joint depth, fractures and
intermediate poses are inferred.

Eight tapered ledges follow the chest and back as the upper body turns.
The importer integrates nearby triangle patches in the four Bob poses.
Only the least occluded sample at each vertex affects the stone finish,
so a passing hand cannot bake its full shadow onto the chest. The clasp
shadow remains dynamic. The built-in Rock 01 pigment and slope vary
fine fractures and roughness in rest coordinates on CPU and OpenGL.
The shin projection crosses the broad side facets. Extra contrast fades
between 1.6 and 3.8 world units. The eyes and sockets are excluded.

## Mummy (ID 10) and Python setup

The Mummy adds 916 triangles of rolled linen and 60 facial triangles
to the 4,484 triangles of the realistic Tripo study. The combined
mesh uses 2,738 positions and 5,460 triangles. The local GLB has SHA-256
`78cf5c5026cfebba7349cca8b5ef0abf8ef29ee529309b54c443c295c77fbec2`.
The original G613–G616 views guide its pale linen, dark sockets, forward
reach, split stance and raised hands. The importer blends three relaxation
passes with the original surface to soften the angular folds. A 256×256
single-channel contrast map derived from the Tripo atlas follows the
original corner UVs. CPU and GL apply it over the sampled vertex colors.

Bob 1.3.1 evaluates `assets-v2/creatures/modern3d/bob/details/10-mummy.pipe`
to position the shoulders, elbows, wrists and knees. G614 shows one wrist
above the other. The forearms rotate separately and the two hands rise
together for the strike. Eleven closed Bob lofts form the brow, cheek, collar,
crossed chest, waist, hip, thigh and calf turns. The inset rims darken the
folds and the linen uses zero metallic weight across the UV seams.

The native checks cover the Mummy trio, both sidesteps, torch combat,
the doorstep and the grate on the original PC34 data. Bob reported
watertight geometry for rest, two gait extremes and the strike.

### Mummy face and linen

The original PC34 G613 has 1,634 white and pale grey samples (palette
15 and 13) among 1,880 opaque pixels. G616 has 1,859 among 2,076.
In G613 the black eye openings occupy columns 31–32 and 36–37 on
row 9. G616 moves them to row 8. The black mouth at columns 33–34
on row 14 also occupies row 13 in G616. Coordinates are zero based.
See ReDMCSB DUNVIEW.C F0115:5319–5394 for aspect selection.

The Bob scene fits separate dark inserts to the two sockets and
stretches the mouth insert vertically during the strike. The upper
skull broadens into the existing angled brow wrap. The shoulder
guides, asymmetrical reach and foot contacts are unchanged. Four
lofts use two fewer samples per ring to keep the extra face geometry
within the native triangle limit. Bob checked closed geometry at
rest, both sway extremes, half strike and full strike.

Narrower, shallower procedural creases leave the modeled folds visible
without a thick black stripe on every turn. Both renderers increase
diffuse room response for the linen from 0.55 to 0.92. The normal
lighting falloff still applies. Under the default cellar lighting at
tick 446, the mean red levels of three 6×6 patches across the face
were 29, 90, 27 on CPU and 30, 89, 28 on OpenGL. The central patch
measures the cloth separating the sockets. The torso patch rose from
88 to 107, then measured 10 with the torch out at tick 460. The
brightness windows in the native regression reflect this change.

These are Modern render measurements. Face depth, cloth reflectance
and the transition between the two original mouth shapes are inferred.
The original-media replay checks floor and door ownership separately
from shading. It does not compare the 3D frame pixel for pixel to DOS.

The cheek wrap follows the pale strip below the eye openings in G613
rows 10–12. A closed, four-ring loft descends from the high cheek over
the bridge and tucks into the opposite cheek above the opening jaw.
This diagonal and its projection are inferred. Reducing the collar and
calf rings from ten to eight samples each recovers 48 of the 60 added
triangles. The cheek remains fixed to the skull through the strike.

### Mummy torso wraps

The circular turns cut through the broad front of the Tripo torso.
The Bob lofts now flatten over the chest, ribs, waist and hips. The
front correction tapers to zero at the sides. The chest and rib turns
also widen slightly. The four lofts retain their original ring counts,
pitch, materials and strike motion. This is inferred cloth geometry.

A front depth check on the resting runtime mesh counted 63,982 visible
samples on those four turns before the edit and 88,895 after it. To
repeat, project along −Z onto 440×640 sample centres at 0.001 spacing
from the lower left corner (−0.220, 0.842). Keep the highest Z at each
sample across all triangles and count those owned by vertices 2346–2561
(zero based). This measures exposed geometry, not game pixels.

The original PC34 replay at ticks 446 and 464 showed more continuous
diagonal folds on CPU and offscreen OpenGL. The shoulders and feet retain
their earlier geometry. Bob reported 15 closed components
at rest, both gait extremes, half strike and full strike. Separate
turns still overlap the underlying cloth.

### Mummy foot placement

The PC34 loader decodes G613 at 64×82 and G616 at 64×83. In zero-based
coordinates, columns 0–31 on rows 64–81 are identical. The left sole
ends at x=23–28 on row 81 in both images. The right sole ends at x=38–42
on row 76 at rest and x=40–44 on row 81 during the strike. G614 and G615
are the profile and rear views. ReDMCSB DUNGEON.C G0243:694 sets
GraphicInfo to 0x11B8. GROUP.C F0179:265 and DUNVIEW.C F0115:5321–5371
show why there is no alternating non-attack frame for this creature.

The Bob far_step guide brings the trailing toe forward by the resting
toe separation of 0.167 model units. The sole stays flat. The calf and
thigh rolls use the same deformation as the underlying leg. The depth
and interpolation are inferred. Bob checked the exported mesh at rest,
half strike and full strike.

PC34 DUNVIEW.C F0115:5522–5533 reflects the D2 front when both
0x0080 and 0x0100 are set. Only G819 receives that reflection here.
In the first native torch encounter, the 1280×800 readback shows
the bottom row of each dark sole strip in full canvas coordinates.

| Tick | Indexed draw | CPU left / right | OpenGL left / right |
|---|---|---|---|
| 427 | G819 mirrored | 470 / 473 | 471 / 473 |
| 446 | G613 | 583 / 574 | 583 / 575 |
| 464 | G616 | 583 / 584 | 583 / 584 |

The floor tests sample the contact below each new sole position.
At tick 464 the indexed receipt selects G616 and the Modern pose
advances the trailing sole. This replay does not establish emulator
timing parity.

G613 has two black pixels at columns 33–34 on row 14 below the eye
sockets. G616 extends the opening to row 13. The renderer shades the
lower wrap using resting coordinates on both sides of UV seams. The
shape in profile and the shading between poses are inferred. This
changes the linen color without adding a hole to the mesh.

The tested environment uses Python 3.14 on Linux. SciPy and fast-simplification
are needed for triangle reduction, including the Rockpile preset.

```sh
python3 -m venv .codex-scratch/import-env
. .codex-scratch/import-env/bin/activate
python3 -m pip install numpy==2.4.6 Pillow==12.3.0
python3 -m pip install scipy==1.17.1 fast-simplification==0.2.0
python3 tools/import_dm1_tripo_glb.py "$GLB" src/engine/dm1_modern_tripo_mummy.inc \
  --creature 10 --weld-seams --bake-normal-maps --realistic-mummy --check
python3 tests/test_import_dm1_tripo_glb.py
```

Omit `--check` to regenerate the file. A plain conversion preserves indexed
geometry. `--weld-seams` merges only identical positions in each primitive.
A second index stream preserves the corner normals, UVs and surface samples,
including discontinuities. Try this before requesting any reduction.

The earlier PC34-guided Mummy study used two optional adjustments, disabled by default.

- `--smooth 2` relaxes coincident vertices together, moving 40% toward
  the mean of their neighbors per pass, recomputing area-weighted normals.
  Every edge must belong to two faces. Displacement is capped at 3% of the
  original primitive height before normalization. Local backtracking keeps
  projected face area above 10% of the original and prevents winding flips.
  Two passes reduce the blocky ridges while retaining more arm width than
  five or nine passes. Private orthographic clay comparisons, normalized
  to 256 px silhouette height, gave front intersection-over-union of 0.921
  after two passes and 0.871 after five. Some sharp bandage edges remain,
  and the side pose still diverges visibly from the source.
- `--average-seam-colors` averages linear RGB samples at welded positions
  to reduce black patches between adjacent atlas fragments. The original UVs,
  roughness and metallic samples remain independent. This can blur intended
  color boundaries on other assets.

Two additional switches support evaluating problematic static exports.

- `--keep-largest` keeps the connected group with the most triangles per
  primitive before reduction. Exact positions connect across atlas seams.
  The earliest source face breaks ties. Separate props, eyes and other
  intentional details can disappear. A cast shadow attached to the main
  body remains connected and requires a different source export.
- `--fit-bob-depth` reads `src/engine/dm1_modern_creature_bob.inc` for the
  matching rest-pose depth-to-height ratio. It rescales only the Z coordinate,
  adjusting vertex and corner normals by the inverse transpose. The front
  orthographic silhouette is unchanged. Check side and back views carefully.
  Scaling cannot reconstruct missing anatomy or recover a flat extrusion.

Neither switch is used in the registered Mummy. On the earlier study, the filter removed 16
detached triangles from that sample with little visible change. A separate
single-view Giggler study still had a solid shadow attached to the leg and a poor side
profile after both operations, so it remains outside the catalog.

For larger sources, use a smaller retopologized Tripo export or explicitly
request a lossy triangle target,
for example `--triangles 4000`. Reduction operates per primitive, regenerates
normals and transfers UVs and colors from the nearest original vertex.
Check the silhouette and texture seams after reduction. Lower the budget if
it cannot satisfy the 4,096 vertex and 16,384 index limits.

Before enabling a reviewed model, include the generated table in
`src/engine/dm1_modern_creature_mesh.c` and add its address to the matching
PC34 slot in `imports`, for example `[10]=&dm1_tripo_10_import`. Verify
`test_dm1_modern_creature_mesh`, `test_dm1_modern_creature_catalog` and
the CPU and GL variants of `test_dm1_modern_creature_render`. Review the
actual in-engine result at several orientations. A successful import alone
does not establish PC34 visual fidelity.

## Black Flame (ID 11)

The private PC34-guided Tripo export of G617 has SHA-256
`1d61f32973e8dc01058054579fc3c22f485f0354785149cf65991543e2b51229`.
The 4,488-triangle source has one connected shell and two detached tips.
The importer keeps the tips intact and passes the shell to Bob as a
temporary Z-up OBJ. The `core()` function in
`assets-v2/creatures/modern3d/bob/details/11-black-flame.pipe`
reduces that shell from 4,348 to 2,520 triangles. Nine curling flames,
eighteen side branches, fifteen coals and six sparks use the remaining
space. Rebuild directly from the original GLB with Bob 1.3.1 on `PATH`.

```sh
python3 tools/import_dm1_tripo_glb.py "$BLACK_FLAME_GLB" \
  src/engine/dm1_modern_tripo_black_flame.inc --creature 11 --black-flame \
  --weld-seams --average-seam-colors --smooth 10 --bake-normal-maps --check
```

The reduced shell takes color, UV and PBR values from the nearest
welded sample on the connected body. It blends geometric and sampled
normals. In G618 the taller attack frame lifts the central plume while
signed vertex offsets spread the branches and send the sparks upward.
Both renderers apply the same rising ripple to the upper forks, with a
moving red peak along each amber seam. The exposed edges beneath the
charred coals glow at a slower rate throughout both poses.

Index 12 traces grey seams over the black branches in G617 (387
of 2,023 visible pixels) and G618 (293 of 3,743). After the 1,310
Tripo vertices, each of Bob's nine sheets has eleven six-point rings.
The eighteen branches have six rings each. One edge per ring carries
the ash streak on unlit soot. The intensity and falloff are inferred.
Changing the ring order requires checking the vertex range in
`dm1_creature_vertex_material` against the generated mesh.

Bob reports 51 closed components, 2,804 vertices and 5,456 triangles at
rest, during the strike and at both gait extremes. The original resting
views repeat G617, so the profile and
back are inferred. This is an opaque emissive mesh with visible facets
at close range. It does not cast light onto nearby walls.

## Scope and limitations

The optional `--bake-normal-maps` samples the embedded tangent-space normal
texture into the imported vertex and split-corner normals. The texture's scale
is applied in a UV-derived tangent frame, including mirrored UVs. Vertices
without a usable UV frame retain their geometric normals. This is a coarse
approximation at the mesh resolution, and does not provide per-pixel normal
sampling. Compare runtime lighting before enabling it for a model.

- The active glTF scene supplies hierarchy, transforms and instances.
  Coordinates are Y-up, +Z forward. The importer centers horizontal bounds,
  grounds the lowest vertex and uniformly normalizes height to 1.8.
- For the generic importer use uncompressed triangle meshes with embedded geometry and PNG or JPEG
  base color and metallic-roughness textures. The importer rejects external
  resources, required extensions including meshopt and Draco, sparse
  accessors, morph targets, animation, skinning, transparency and more than
  four active materials. Input size is capped at 256 MiB. The triangle and
  vertex limits still apply even with `--triangles`.
- At each UV the importer samples the base color texture in sRGB, converts
  to linear RGB and multiplies by the vertex and material colors. It reads
  roughness from green and metallic from blue as linear data. Nearest texels
  and interpolation across triangle corners approximate the original maps.
  The source texture images are not shipped. Normal maps are sampled only
  with `--bake-normal-maps`. Emissive and occlusion maps are not imported.
  Vertex normals, constant emissive
  factors and the engine's detail shading remain available.
- Both renderers share the same sampled surface and geometry. Registered
  models use a ground-anchored affine fit to the existing Bob gait and
  strike displacements. This transfers sway and lunge to a different
  topology. It does not reproduce joint articulation or create a rig.
  Unregistered models continue to use their full Bob poses.

### Pain Rat reference (ID 4)

The [Greatstone PC 3.4 graphics index](http://greatstone.free.fr/dm/db_data/dm_pc_34/graphics.dat/graphics.dat.html)
identifies G596 front, G597 profile, G598 back and G599 attack. The original
views guided the muzzle, claws, red shoulder and flank marks and the raised,
sideways bite. The 112×64 profile spans a longer body than the three 64×64
frames. Both renderers use their common height to keep the body scale stable.

Set `FULL_GLB` to the private 4,926,774-triangle realistic Tripo study with
SHA-256 `7ea2e59b64d46e6c1ceab79763bc46a487593c3475034a32da88bb0b5a23f9c1`.
Use the pinned Node and Python dependencies and Bob 1.3.1.

```sh
node tools/dm1-tripo-lod/prepare.mjs "$FULL_GLB" .codex-scratch/pain-rat.glb 5000
python3 tools/import_dm1_tripo_glb.py .codex-scratch/pain-rat.glb \
  src/engine/dm1_modern_tripo_pain_rat.inc --creature 4 --weld-seams \
  --pain-rat --bake-normal-maps --check
```

The importer verifies the reduced GLB hash, removes paired faces, collapses
three pinched edges and turns the 4,930 remaining triangles from −X to +Z.
Two partial smoothing passes soften the fur. The coat combines baked
normal samples, cool underfur, warm hackles and a 256×256 contrast map.
The GL path uses the spare blue channel of the existing atlas layer.
Triangles spanning distant UV islands retain their sampled corner colors.

`assets-v2/creatures/modern3d/bob/details/04-pain-rat.pipe` defines the
eyes, whiskers, nose, claws and moving jaws. Four Bob markers carry the
same turn into the Tripo skull and blend it through the neck. Bob verified
24 closed components and 5,454 triangles in the 2,776-vertex native mesh
at rest, on attack and at both gait extremes. The coat remains a modeled
surface with baked detail. The legs retain the ground-anchored body sway.

G597 and G598 show dark bands around the pale tail. Both renderers
estimate their spacing from the curl of the tail in the rest pose.
The bands cross fur atlas seams and fade at a distance. Their exact
number and spacing follow the modeled curve.

## Mummy multiview fit

The additional Tripo study used G613, G614 and G615 as front, profile
and rear cues. G616 supplied a separate attack comparison. The private
study had 1,926,006 triangles, with 4K base colour, normal and surface
response maps. The 5,000-triangle review mesh reproduced dark floor
shadows as projections behind the hips. Local Blender cleanup, remeshing
and a 16-joint trial retained fused fingers and an unwanted calf bridge.
The trial attack's relative skin-only RMS error was 27.95%.

The integrated fit retains the previous Tripo import, its separate
fingers, original linen detail and Bob contact guides. The new study
informed body proportions only. The offline importer broadens the
shoulders and calves, separates the knees in depth and spreads the
raised wrists. It maps the cloth and body together and transforms the
normals with the inverse transpose. The planted sole and 0.167-unit
trailing step remain under the original Bob controls.

| [CPU mask check](modern-creature-quality.md#what-was-measured) | G613 | G614 | G615 | G616 | Mean |
| --- | ---: | ---: | ---: | ---: | ---: |
| Previous | 64.9% | 44.9% | 66.4% | 57.2% | 58.4% |
| Fitted | 67.5% | 45.2% | 70.3% | 60.6% | 60.9% |

The weakest pose is still the profile. The revised 16-node rig reduced
the attack's skin-only RMS error from 17.94% to 14.59%. Idle and Walk
rose from 4.87% to 5.22%. With corrections, 19 sampled keys agreed with
the native poses within 0.000000478 model units. These checks cover
isolated geometry and sampled motion. They do not revalidate the
earlier torch replay measurements or establish photorealism.

## Demon multiview trial declined

The private Tripo source (SHA-256
`b61621fe288d7ab6288c2f096c605c3d5bb6776e013122f52640de249d351215`)
contains 1,991,244 triangles, one material and no skin or animation.
Its Y-up bounds span 0.745 × 1.000 × 0.689 model units. The offline
`tools/dm1-tripo-lod/prepare.mjs` trial with a 5,000-face budget yielded
4,998 triangles and 2,489 welded vertices.

| Orthographic mask IoU | G657 front | G658 profile | G659 rear | Mean |
| --- | ---: | ---: | ---: | ---: |
| Native Bob rest mesh | 68.9% | 56.4% | 65.2% | 63.5% |
| Reduced Tripo mesh | 71.7% | 70.7% | 76.4% | 72.9% |

The PC34 references use map 12, light 0, D1. A separate diagnostic
projected each mesh at 290 × 290 from +Z, −X and −Z for Bob and −X,
−Z and +X for Tripo. Each cropped mask was scaled by nearest neighbour
to a 215-pixel longest edge and centred on a 216-pixel square. This
normalization ignores absolute size and ground contact. The attack
G660 requires two raised hooks. The candidate has no attack pose, so
the comparison excludes it. The [four-view CPU review](modern-creature-quality.md)
uses a different projection and remains the basis for the native score.

The silhouette gain includes dark projections behind the hips and
between the legs that reproduce parts of the sprite shadow. One arm
loses its open loop and the other rises into the face. A depth-sorted
projection of the original 1,031,118 vertices with base colour confirmed
these defects before reduction. The reduced preview showed fragmented
red patches and obscured one yellow eye. It sampled the 4K base colour
under simple lighting, without the normal or metallic-roughness maps.
The native preview used material slots, without the game's per-vertex
corrections. Neither preview establishes in-game surface quality.
Retain the native 16-node rig, its animated hooks and attack fangs.

## Native Demon proportion fit

The preceding comparison used the Bob model before the stance revision.
At 16–24% of standing height, the trial's frontmost vertex was 15.1%
of height ahead of the depth bounding box centre. The previous Bob
stance reached 3.6%. The shadow geometry biases the trial's centre,
so the updated stance stops at 8.8%. It advances the knees, thickens
the thighs and calves and centres both knee controls on their rest
geometry. The 180 toe and foot vertices kept their exact rest positions.
The lower arm loops retain an open centre. One tapered hook rises beside
the brow in G657 and G658 and extends forward for G660.

| [CPU mask check](modern-creature-quality.md#what-was-measured) | G657 | G658 | G659 | G660 | Mean |
| --- | ---: | ---: | ---: | ---: | ---: |
| Previous | 66.6% | 55.1% | 67.7% | 64.3% | 63.4% |
| Fitted | 69.9% | 60.1% | 67.9% | 65.1% | 65.8% |

The rear gain is only 0.2 percentage points. G658 still has a larger
arch at the wrist and G660's hooks remain too low. The blue secondary
material in the isolated preview differs from the warm map 12 reference.
No trial mesh, texture or sprite data was incorporated.
