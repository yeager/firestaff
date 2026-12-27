# Optional Infinigen experiments for CSB Modern

[Infinigen](https://github.com/princeton-vl/infinigen) is a procedural Blender
authoring system. It can provide candidate stone, rock and surface detail for
offline studies. It has no knowledge of CSB's object identities, silhouettes,
palette or animation. Keep the existing source-backed CSB models as the
reference and review each candidate against the original media. Check DM1 and
DM2 assets for a suitable match before authoring a duplicate.

## Local workflow

The inspected upstream revision is
[3a33ea7191](https://github.com/princeton-vl/infinigen/tree/3a33ea7191a9cece395eb572ee6136643b3c2a80).
Its [installation guide](https://github.com/princeton-vl/infinigen/blob/3a33ea7191a9cece395eb572ee6136643b3c2a80/docs/source/Installation.md)
describes the minimal Python and Blender installations. The Python package
requires Python 3.11 and pins bpy 4.2.0. Use a separate authoring environment
and follow that revision's installation instructions. The system Blender
version alone does not establish package compatibility. Installation requires
third-party packages and network access unless they are already available
locally. Do not install these dependencies into the game runtime.

After installing the upstream package and its required dependencies, run the
following from the upstream checkout in that environment. Keep outputs in a
private authoring directory outside the game repository.

```bash
python -m infinigen_examples.generate_individual_assets \
  --output_folder /path/to/private-study -f BlenderRockFactory -n 1 \
  --save_blend --render none --no_ground --export obj --export_texture_res 1024
```

The example is a candidate rock, not an authenticated CSB asset. The
BlenderRockFactory also requires Blender's `extra_mesh_objects` add-on.
Check add-on availability before running it. The upstream
[individual asset guide](https://github.com/princeton-vl/infinigen/blob/3a33ea7191a9cece395eb572ee6136643b3c2a80/docs/source/GeneratingIndividualAssets.md)
lists alternative factories. Keep procedural .blend sources editable. Inspect
scale, axes, winding, normals, texture maps, material values and triangle
budget in the existing CSB authoring workflow before proposing an import.
Do not replace an existing runtime asset without a verified source match and
focused rendering tests.

## Boundaries

The inspected upstream code is BSD-3-Clause. Review the licenses and notices
of any separately supplied assets and dependencies before redistribution.
The [export guide](https://github.com/princeton-vl/infinigen/blob/3a33ea7191a9cece395eb572ee6136643b3c2a80/docs/source/ExportingToExternalFileFormats.md)
describes lossy baking of albedo, roughness, normal and metallic maps.
Procedural transparency and other material channels may not survive export.
Animated exports are untested by upstream, and large instanced scenes can
expand substantially in OBJ. Prefer individual assets.

This is an optional manual study path. Firestaff does not depend on Infinigen,
download its pre-generated datasets, or use its output as evidence of CSB
parity. Generation and export have not been verified on this host. The local
Blender is 5.3.1 and the default Python is 3.14; the required Infinigen Python
environment was absent during review.
