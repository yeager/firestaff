import importlib.util
import unittest
from pathlib import Path

spec = importlib.util.spec_from_file_location(
    "bob_creature", Path(__file__).resolve().parents[1] / "tools/bob/creature_from_mask.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class ContourTests(unittest.TestCase):
    def test_hole_and_outer_boundary(self):
        loops = module.contours([1, 1, 1, 1, 0, 1, 1, 1, 1], 3, 3)
        self.assertEqual(sorted(module.area(loop) for loop in loops), [-1, 9])

    def test_diagonal_contacts_remain_separate(self):
        loops = module.contours([1, 0, 0, 1], 2, 2)
        self.assertEqual(sorted(module.area(loop) for loop in loops), [1, 1])


if __name__ == "__main__":
    unittest.main()
