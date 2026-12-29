# Modern creature references

Modern should present volumetric, physically shaded creatures while preserving
the identity of the original designs. Original mode continues to draw the
indexed game graphics. Use the original front, profile, rear and attack
graphics together wherever the source provides them. A missing view requires
an inferred design and must be recorded as such. Four rendered views of a
single generated mesh do not establish that four source references were used.

## Red Dragon

The catalogue entries 0527–0530 correspond to F31 G665–G668 in front,
profile, rear and attack order. ReDMCSB `DUNVIEW.C` G0219, creature 24,
selects the four aspects and transparent ink 4. The packed replacement
`0xCB` maps viewport inks 9 and 10 to the red entries of F0093. F0093
resolves them according to the current light and the map's ordered list of
allowed creature types. The executable's base palette alone displays the
same indexed body in ochre. The catalogue's cyan background is transparent.

For F31 map 3 and map 9 the final owner is C24. At light row 0, the
replacement values are RGB6 (32,0,0) and (24,0,0). The bright red ink 8
is separate from these replacements. At light row 4, G8155 still supplies
dim red for ink 8 while the two replaced inks are black. Do not force red
for every map or light row.

The Modern shell uses a continuous Bob scale field and procedural flecks
informed by the source ink distribution. The source graphics contain no
normal or roughness maps. The material and 3D shape are interpretations.
The shell finish uses restrained normal relief and a rougher surface to
reduce the broad plastic-looking highlights in the controlled scene.
These physical parameters are artistic choices and have no source PBR values.
The viewport retains the two most recent exact Dragon palette materials.
Returning to a retained palette reuses its CPU material and texture identity.
The GPU may still evict its copy under texture-cache pressure.
Check the head direction, silhouette, limb placement, tail and attack mouth
against all four views, then inspect the lit scene and moving turns.

## Validation and limits

The original-media `csb_v22_fmtowns_material_original_E` and
`csb_v22_fmtowns_material_original_J` tests decode all four source views,
verify transparency and palette output at light rows 0 and 4, and count
inks 8, 9 and 10. The shared-creature test checks material relief and the
bright flecks, including dim-light behaviour. The controlled Modern GL
and Tsugaru comparison covers a specific pose. It does not prove natural
encounter timing, all camera angles or photographic realism.

The local source graphics are not committed. Keep reference sheets and
emulator captures in the private build directory. Record the edition,
graphic IDs, pose, palette ownership, light row and renderer when comparing
images. See [Tsugaru capture](TSUGARU_CAPTURE.md) for controlled captures.

## Animated Armour

F31 G643–G646 supply the front, side, rear and attack images selected by
ReDMCSB `DUNVIEW.C` G0219 and F0115. Both editions use grey steel
shading, bright blade pixels and sparse red and brown weapon details.
Modern now projects the selected image onto view-facing polygons of the
existing fitted mesh. Hidden faces retain box projection with F31 steel
inks. Plate relief follows the projected image conservatively, with
brushed iron detail on the remaining faces.

The original-media material test checks all four aspects and mirrors at
light rows 0 and 4, including source color interpolation, relief direction
and unchanged geometry. Bright pixels in the original also encode lighting.
The estimated normal and roughness are interpretations and the test does
not prove visual parity during motion.

## Mummy

F31 G613–G616 supply the front, side, rear and attack images selected by
ReDMCSB `DUNVIEW.C` G0219 and F0115. Both editions use black, dark grey,
grey and white in the shroud. The fitted mesh projects each selected
image onto its visible faces. Its relief now follows the same projected
wrap edges, and the remaining box-projected cloth uses the F31 grey
inks. The former independent band pattern could cross the source wraps.
No source geometry changes. Black trailing ribbons remain excluded from
the color projection so they do not appear on the limbs.

The original-media material test checks all four aspects, both mirrors
and light rows 0 and 4 for source color alignment and relief direction.
The relief is inferred from bitmap brightness. It is not a measured
cloth normal map, and this test does not establish visual parity at
every angle.

## Skeleton

F31 G619–G622 provide the front, side, rear and attack references. ReDMCSB
`DUNVIEW.C` G0219 and F0115 select the aspect and mirroring. The viewport
retains the fitted four-view geometry from the shared Skeleton study. Its
UV bands now receive a CSB-specific surface using the Tripo study's color
tendencies, the active F31 DAC and the editable Skeleton study's ivory,
hide and steel roughness and procedural noise settings. Steel is metallic.
The noise is a two-dimensional approximation of the Blender nodes, not a
baked texture from the Tripo export. The source graphics do not supply PBR
maps. The original-media material test checks G619's ink distribution in
both editions, and the wide creature GL test checks dispatch. These checks
do not establish photographic realism or validate every angle in motion.

## Coverage

The existing creature aspect selection is not evidence that every model was
authored from four views. In particular, the Stone Golem's imported finish
was studied from its front view, while side, rear and attack use pose
adaptations. The Skeleton retains the fitted shared geometry and uses
the surface adaptation described above. Lord Order uses authored
materials because its native graphic is transparent. Grey Lord is a
separate identity.
Some source creatures have fewer than four distinct aspects. Review each
identity against its available graphics and document inferred surfaces.
Do not treat passing geometry or palette tests as visual approval.

## Review procedure

1. Decode each available native graphic and preserve its transparent index.
   Resolve the palette from the selected map and light row before comparing.
2. Compare the same direction and attack state in Modern. Account for the
   source mirror bit. Inspect silhouette, head direction, eyes, feet and tail
   across views. Check the rear and profile for disconnected surfaces.
3. Use Bob's editable model sources for geometry changes. Keep source-specific
   poses and document which surfaces are inferred. Check normals, winding,
   UVs and material response in the local tests.
4. Run the F31E/J original-media tests and inspect a controlled Modern scene.
   Compare with a matching Tsugaru pose where available. Review movement,
   occlusion and light changes separately at the intended resolution.

For G668, the fitted attack projection overlaps 6,160 of 7,738 samples in
the union with the original silhouette. The tail covers 111 source samples
in the upper-right region with 29 extra samples. The eye check covers 20
of 42 yellow source samples. These measurements do not prove a realistic
surface or natural animation. The tongue, profile snout and rear eye still
need visual review.

## F31 source inventory

The ranges below follow ReDMCSB `DUNVIEW.C` G0219 and the F31
graphic container. A front, side, rear and attack sequence has four
native images. Without a side image, the back may use a derived view.
The runtime may mirror or derive an aspect according to F0115.

| Creature | F31 graphics | Available source views | Current geometry path |
| --- | --- | --- | --- |
| C00 Scorpion | 584–587 | Front, side, rear, attack | Shared mesh |
| C01 Slime Devil | 588–589 | Front, attack | Shared mesh |
| C02 Giggler | 590–592 | Front, side, rear | Shared mesh |
| C03 Flying Eye | 594–595 | Front, attack | Shared mesh |
| C04 Hellhound | 596–599 | Front, side, rear, attack | Shared mesh |
| C05 Ruster | 600–602 | Empty 3×3 placeholders in F31E/J | Bob, inferred from shared DM1 design |
| C06 Screamer | 603–604 | Front, attack | Shared mesh |
| C07 Rockpile | 605–606 | Front, attack | Shared mesh |
| C08 Rive | 607–608 | Rest, burst | Shared mesh |
| C09 Stone Golem | 609–612 | Front, side, rear, attack | Fitted Tripo |
| C10 Mummy | 613–616 | Front, side, rear, attack | Bob |
| C11 Black Flame | 617–618 | Front, attack | Shared mesh |
| C12 Skeleton | 619–622 | Front, side, rear, attack | Fitted shared study |
| C13 Couatl | 623–626 | Front, side, rear, attack | Shared mesh |
| C14 Vexirk | 627–630 | Front, side, rear, attack | Shared mesh |
| C15 Magenta Worm | 631–634 | Front, side, rear, attack | Shared mesh |
| C16 Trolin | 635–638 | Front, side, rear, attack | Shared mesh |
| C17 Giant Wasp | 639–642 | Front, side, rear, attack | Shared mesh |
| C18 Animated Armour | 643–646 | Front, side, rear, attack | Bob |
| C19 Zytaz | 647–650 | Front, side, attack; G649 is an empty placeholder | Bob |
| C20 Water Elemental | 651–652 | Rest, attack | Shared mesh |
| C21 Oitu | 653–656 | Front, side, rear, attack | Shared mesh |
| C22 Demon | 657–660 | Front, side, rear, attack | Shared mesh |
| C23 Lord Chaos | 661–664 | Front, side, rear, attack | Shared mesh |
| C24 Red Dragon | 665–668 | Front, side, rear, attack | Shared mesh |
| C25 Lord Order | 669 | Transparent placeholder | Bob |
| C26 Grey Lord | 670 | Front | Shared body with CSB Bob trim and weighted idle |

This is an inventory of source references, not a claim that every
Modern mesh was modeled from all listed views. C25 has no visible native
F31 graphic and requires an explicitly documented interpretation. The geometry
path names describe runtime dispatch and do not certify visual quality.
The shared path includes source-specific models and, for C22, a separate
front study. Review the actual surface and pose for each creature.

## Private F31 reference sheets

Build the optional `dump_csb_f31_creature_view` target and run
`tools/csb_models/f31_creature_reference_sheet.py` with its `--decoder`,
`--graphics`, `--executable` and `--output` paths. The script requires
Pillow. Use the local F31E or F31J GRAPHICS.DAT and corresponding CHTW
executable. Keep the output directory outside the repository. It contains
original game graphics.

The sheets use the executable's base DAC at light row zero. They do not
apply the current map's F0093 replacements. Compare the runtime palette
separately before judging color. The JSON manifest records graphic IDs,
absent views and empty records. In both local F31 editions G600–602 and
G649 decode to transparent 3×3 records. They cannot establish a silhouette
for the Ruster or the Zytaz rear. G669 is also transparent. Consult the
other original views or mark the missing evidence explicitly.

## Controlled map palettes

The reference exporter defaults to the base DAC. For the controlled review,
pass `--review-f0093` to `f31_creature_reference_sheet.py`. It applies
the verified row 0 replacements for C20 on map 6 (sets 4/5) and C24 on
maps 3/9 (sets 10/11). The sheet records each choice. Other creatures
retain the base DAC. These choices do not describe every map or light row.

The single-view decoder also accepts `--f0093 LIGHT SET9 SET10` after
the output path. Use the actual map owner and light row when selecting
these values. F31E source exports confirmed that only the replaced
indices changed, with transparency retained. C20 now appears blue in the
controlled capture and source sheet. The original bitmap and Original
mode are unchanged.
