# DM1 Modern creature meshes in Bob

Astra 6.3 authored the Bob Pipe scenes for the 27 PC 3.4 creature IDs.
The models interpret the front, side, rear and attack graphics from the
original game where available. See ReDMCSB DUNVIEW.C G0219 at line 1625
and DEFS.H M618 at line 2392 as recorded in
[the PC34 compatibility layer](../../../../include/dm1_v1_creature_render_pc34_compat.h).
No original game media is embedded.

Seventeen creatures use new Pipe geometry. Giant Scorpion, Swamp Slime,
Pain Rat, Stone Golem, Mummy, Skeleton, Magenta Worm, Giant Wasp, Animated
Armour and Red Dragon adapt the project's [existing GLB studies](../README.md)
through Bob. The dragon loses the study's wings and gains a swept Pipe tail
to follow the low PC34 silhouette. These are Modern art interpretations.
Some small details are simplified or omitted at game scale.

## Skeleton G619–G622

[12-skeleton.pipe](12-skeleton.pipe) uses the [editable DM1 study](../skeleton-blender/README.md)
and its GLB. The standing views are 64×80. The 64×76 attack frame keeps
the same horizontal scale while the knees bend and the guard rises. The
Pipe poses the skull, jaw, vertebrae, ribs, upper arms, forearms, pelvis,
thighs and lower legs. The existing falchion follows the hand. Its metal
and grip keep the same reduced triangles in local coordinates.

G619's empty sockets replace the study's eye lights. The fourth material
slot supplies non-emissive oak. An inset under the original staves closes
visible gaps at game scale. The native mesh uses 3,048 vertices and
5,406 triangles. Bob reports open seams on the skull and rim, and
non-manifold edges on parts of the reduced anatomy. Thin ribs and fingers
can disappear at distance. The four graphics guide the pose and colors.
The joint angles and intermediate gait are inferred.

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
  grid before simplification. The Skeleton uses this for the skull to keep
  tiny edges near the sockets from consuming the crown's triangle budget.
  `#deduplicate` followed by group names removes oppositely wound triangle
  pairs in those groups without requiring closed study surfaces.
- The optional `#closed` directive removes doubled, oppositely wound
  triangles left by simplification. Bob then verifies closed volumes on
  imported parts in every pose. The Stone Golem uses this check. After
  editing its poses, also regenerate its [mineral finish](../../../../docs/dm1/tripo-creature-import.md#stone-golem-id-9).
- The baker checks pose topology, quantized coordinate range, table offsets
  and mesh limits. Run the mesh, catalog and CPU/GL creature rendering tests
  after changing the scenes.
