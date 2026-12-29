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

## Coverage

The existing creature aspect selection is not evidence that every model was
authored from four views. In particular, the Stone Golem's imported finish
was studied from its front view, while side, rear and attack use pose
adaptations. The Skeleton viewport currently selects Bob geometry despite
an available Tripo import. Lord Order has used a Grey Lord placeholder.
Some source creatures have fewer than four distinct aspects. Review each
identity against its available graphics and document inferred surfaces.
Do not treat passing geometry or palette tests as visual approval.
