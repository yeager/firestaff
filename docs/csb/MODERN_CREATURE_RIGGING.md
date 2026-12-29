# CSB Modern creature motion

Modern uses the original F31 creature aspects to choose a facing, mirror and
attack pose. ReDMCSB `DUNVIEW.C` F0115:5319–5334 gives side and rear
precedence over the frontal attack. `GROUP.C` F0179:187–308 updates
bitmap aspects and offsets independently of movement. The 3D joints and
motion curves are Modern authoring choices. The source bitmaps do not
contain a skeleton, skin weights or a continuous animation track.

## Runtime

The viewport places a bind packet before applying motion. Its vertex layout
is position XYZ, UV, then normal XYZ. Cached bind packets remain unchanged.
The simulation tick drives idle and attack motion. The locomotion tracker
observes changes in the group's map position or occupied cell, independent
of the camera. It decays the gait after six ticks and ignores changes within
the same tick. The first observation cannot establish movement. A group
unseen for more than 16 ticks starts a new observation.

The motion API lives in `include/csb_v22_creature_motion.h`. It accepts an
actor's ground anchor, source direction, state, gait strength and tick.
Weighted joint transforms preserve UVs and transform normals. Source pose
changes can change topology. The renderer must discard incompatible
history when the bind identity changes. The implementation uses bounded
CPU skinning of expanded triangles and keeps per-actor storage for large
packets. The viewport supplies a bind identity and a stable group-member key
to the renderer. The temporal pass stores previous world positions for each
expanded corner. A changed bind identity or vertex count invalidates history.
The motion-blur pass uses the resulting per-corner velocity. Indexed drawing
is disabled for deformed packets so corner correspondence stays intact.

## Authoring

- Stone Golem C09 uses the Tripo source topology with a Bob-authored
  17-joint rig. See `tools/csb_models/README-golem-rig.md`. The runtime
  matches the placed bind packet before skinning shared source vertices.
- Red Dragon C24 uses the Bob rig in `tools/csb_models/dragon_rig.pipe` and
  `export_dragon_rig.py`. The four source poses have distinct pivots.
  The neck, jaw, limbs and tail use weighted transforms.
- Grey Lord C26 uses `tools/csb_models/grey_lord.pipe`. Run
  `python3 tools/csb_models/export_grey_lord.py` to rebuild both the trim
  and joint guides. A 64-tick breathing loop moves the head, sleeves,
  hands, folds and cords while keeping the hem grounded. G670 supplies
  only a front view. Depth and motion are inferred.
- Vexirk C14 uses the editable joint and corner tables in
  `src/csb/csb_v22_vexirk_rig.inc`. The hood carries the face, eyes and seam.
  The sash follows the robe as its motion fades toward the hem. The arms
  swing independently during walking and move together with the discharge
  on the G630 mesh. The 26 Bob parts expand to 23,994 corners. G630 replaces
  the final four light parts after the first 22,938 corners with 1,320 arc corners.
  Recheck the spans against `14-vexirk.pipe` after any part reordering,
  even if the total count stays unchanged.
- Skeleton C12 uses `skeleton_rig.pipe` and `export_skeleton_rig.py`.
  The weapon and shield follow the hands. Packed and centred poses have
  separate placement constraints.
- Mummy C10, Animated Armour C18 and Lord Order C25 have editable rig definitions and
  generated tables described in `tools/csb_models/README-humanoid-rig.md`.
  The rig tables reference the existing Bob mesh order. The runtime
  validates the packet against the bind pose before applying the weights.
  Unrecognized packets use the procedural fallback.
- Other creatures use a procedural joint hierarchy and spatial weights
  fitted to their broad anatomy. These weights are approximations and
  require individual visual review. Rooted and rocky creatures keep their
  ground contacts while upper parts move.

## Creature coverage

The rig family describes the current motion implementation. A procedural
family uses spatial weights and a shared hierarchy. An authored rig uses
pose-specific pivots and weights tied to the model's vertex order.

| Creature | Rig family |
| --- | --- |
| C00 Scorpion | Procedural four-legged |
| C01 Slime Devil | Procedural soft body |
| C02 Giggler | Procedural upright |
| C03 Flying Eye | Procedural airborne |
| C04 Hellhound | Procedural four-legged |
| C05 Ruster | Procedural four-legged |
| C06 Screamer | Procedural rooted |
| C07 Rockpile | Procedural rocky |
| C08 Rive | Procedural airborne |
| C09 Stone Golem | 17-joint rig with walk-to-idle blending and procedural fallback |
| C10 Mummy | Authored humanoid |
| C11 Black Flame | Procedural soft body |
| C12 Skeleton | Authored skeleton |
| C13 Couatl | Procedural serpent |
| C14 Vexirk | Authored robe, hood and paired arms |
| C15 Magenta Worm | Procedural serpent |
| C16 Trolin | Procedural upright |
| C17 Muncher | Rigid hover and frontal bite |
| C18 Animated Armour | Authored humanoid |
| C19 Zytaz | Procedural airborne |
| C20 Water Elemental | Procedural soft body |
| C21 Oitu | Procedural four-legged |
| C22 Demon | Coil-anchored trunk deformation |
| C23 Lord Chaos | Procedural upright |
| C24 Red Dragon | Authored dragon |
| C25 Lord Order | Authored humanoid, inferred from the Bob model because G669 is transparent |
| C26 Grey Lord | Bob weighted idle |

This inventory describes animation support. It does not certify the
photorealistic quality of the underlying geometry. See
[the source inventory](MODERN_CREATURE_REFERENCES.md) for available F31
views and geometry provenance.

## Verification and limits

The focused motion tests cover valid directions, states, deterministic
output, UV preservation, normal lengths and bind behaviour. The locomotion
test covers map and cell changes, repeated ticks, expiry and tick wrap.
The F31E/J OpenGL original-media probes exercise the actual viewport with
controlled source groups, including changed and restored frames for the
Mummy and Red Dragon. The humanoid test compares the public dispatcher
against the authored rig for 144 real Bob packet and state combinations.
The wide GL test checks motion with a stationary first corner and verifies
that changing the topology identity resets history. They also check source pose selection and palette
restoration. These controlled substitutions do not establish natural
encounter timing, foot planting during real movement or visual parity for
all creatures.

A private local CPU probe at GCC `-O2` measured approximately 0.09–0.71 ms
per procedural or dragon packet on the development host, using 30 copies
of actual shared meshes. The measurement excludes rendering, texture uploads
and frame pacing. It is not a hardware performance guarantee.

Motion is a Modern interpretation. Humanoid gait, attack and idle curves
interpolate adjacent key samples at each simulation tick. Animation still
samples simulation ticks. Review the joints, contact, attack transitions and texture seams in
natural play. Original mode continues to use the original graphics.


## C22 Demon

The F31 G657 front uses the Tripo hull. G658–660 use the editable
Bob pose guides in `tools/csb_models/viper_demon.pipe`. ReDMCSB
DUNVIEW.C G0219:1649 and F0115:5321–5346 select the views. The
Bob trunk meets the coil at guide point 3, 19–24 source pixels above
the floor. The Modern rig leaves vertices below the lowest junction
fixed and blends sway and depth motion into the upper body. Its
normal adjustment uses the inverse transpose of the shear Jacobian.
It does not independently animate the rattle or simulate the coil.

The focused geometry test exercises the actual expanded G657–660
packets in all directions and motion states, including rejected
truncated packets, fixed low vertices, moved upper vertices, UVs and
normal lengths. The motion dispatch test covers rejection of an
unrecognized C22 packet. Bob strict scene evaluation succeeds for
the editable source. Both local F31E and F31J GRAPHICS.DAT files
decode G657–660 at 64×87, 62×90, 64×87 and 64×88, respectively,
with matching pixel FNV-1a values c310dd8f, 5286f6ae, b5982ebf and
27060032. This establishes source identity across those editions,
not animated visual parity. Live emulator comparison, oblique seams
and independent tail motion remain open.
