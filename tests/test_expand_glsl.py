import importlib.util
from pathlib import Path
import tempfile
import unittest

SPEC = importlib.util.spec_from_file_location(
    "expand_glsl", Path(__file__).resolve().parents[1] / "tools/expand_glsl.py"
)
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class ExpandGlslTest(unittest.TestCase):
    def test_nested_relative_includes_and_line_numbers(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "library").mkdir()
            (root / "shader.frag").write_text(
                '#version 330 core\n#include "library/a.glsl"\nvoid main() {}\n'
            )
            (root / "library/a.glsl").write_text('#include "b.glsl"\nfloat a;\n')
            (root / "library/b.glsl").write_text("float b;\n")
            expanded, names = MODULE.expand(root / "shader.frag", [])
            self.assertTrue(expanded.startswith("#version 330 core\n#line 1 1\n"))
            self.assertIn("#line 1 2\nfloat b;\n#line 2 1\nfloat a;", expanded)
            self.assertIn("#line 3 0\nvoid main()", expanded)
            self.assertEqual(names["2"], "0:library/b.glsl")

    def test_rejects_cycles_and_paths_outside_roots(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "a.glsl").write_text('#include "b.glsl"\n')
            (root / "b.glsl").write_text('#include "a.glsl"\n')
            with self.assertRaisesRegex(ValueError, "Recursive"):
                MODULE.expand(root / "a.glsl", [])
            (root / "a.glsl").write_text('#include "../outside.glsl"\n')
            with self.assertRaisesRegex(ValueError, "not found"):
                MODULE.expand(root / "a.glsl", [])

    def test_explicit_include_root(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "app").mkdir()
            (root / "library").mkdir()
            (root / "app/shader.frag").write_text('#include "library/math.glsl"\n')
            (root / "library/math.glsl").write_text("float f;\n")
            expanded, _ = MODULE.expand(root / "app/shader.frag", [root])
            self.assertIn("float f;", expanded)

    def test_commented_includes_are_preserved(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = '/*\n#include "missing.glsl"\n*/\n// #include "also-missing"\n'
            (root / "shader.frag").write_text(source)
            expanded, names = MODULE.expand(root / "shader.frag", [])
            self.assertEqual(expanded, source)
            self.assertEqual(len(names), 1)


if __name__ == "__main__":
    unittest.main()
