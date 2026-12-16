#!/usr/bin/env python3
import importlib.util
import pathlib
import unittest

path = pathlib.Path(__file__).resolve().parents[1] / "scripts" / "verify_theron_v1_cold_rng_jp.py"
spec = importlib.util.spec_from_file_location("cold_rng", path)
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class ColdRngMath(unittest.TestCase):
    def test_observed_seed_and_advances(self):
        state = module.seed(0, 0)
        self.assertEqual(state, (0x42, 0x29))
        state = module.advance(*state)
        self.assertEqual(state, (0xE8, 0x84))
        self.assertEqual(module.advance(*state), (0x1A, 0x62))


if __name__ == "__main__":
    unittest.main()
