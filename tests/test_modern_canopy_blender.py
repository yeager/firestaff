"""Run with Blender --background --python-exit-code 1 --python this_file."""
import importlib.util
from pathlib import Path

import bpy

path = Path(__file__).resolve().parents[1] / "tools/bake_modern_canopy_blender.py"
spec = importlib.util.spec_from_file_location("canopy_bake", path)
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)

mesh = bpy.data.meshes.new("canopy-test")
mesh.from_pydata([(0, 0, 2), (1, 0, 2), (1, 1, 2), (0, 1, 2)],
                 [], [(0, 1, 2, 3)])
mesh.update()
obj = bpy.data.objects.new("canopy-test", mesh)
bpy.context.collection.objects.link(obj)
bpy.context.view_layer.update()
rows = module.bake_canopy([obj], 0, 0, 1, 2)
assert rows[0][0] == 0
assert rows[0][1] == 255 and rows[1][0] == 255
assert len(rows) == 32 and all(len(row) == 32 for row in rows)
obj.location.x = 0.5
bpy.context.view_layer.update()
rows = module.bake_canopy([obj], 0, 0, 1, 2)
assert rows[0][0] == 128 and rows[0][1] == 128
header = module.format_initializer(rows, 0, 0, 1, 2)
assert ".height = 2.000000000e+00f" in header and ".transmission" in header
try:
    module.bake_canopy([obj], 0, 0, 0, 2)
except ValueError:
    pass
else:
    raise AssertionError("Invalid cell size accepted")
print("PASS: canopy bake geometry, transforms, coverage and validation")
