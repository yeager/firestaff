"""Real-data regression for the bounded title VDP1 diagnostic."""
import os
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from analyze_nexus_title_dgn_frame_replay import build_stepper, replay


class TitleDgnFrameReplayTest(unittest.TestCase):
    @unittest.skipUnless(
        all(os.environ.get(key) for key in (
            "FIRESTAFF_NEXUS_TITLE_REPLAY_CAPTURE",
            "FIRESTAFF_NEXUS_DATA_DIR",
            "FIRESTAFF_NEXUS_TITLE_REPLAY_BUILD_DIR")),
        "requires authenticated capture, retail data and external build directory",
    )
    def test_frame_8037_source_owned_subset(self):
        library = build_stepper(Path(os.environ["FIRESTAFF_NEXUS_TITLE_REPLAY_BUILD_DIR"]))
        result = replay(Path(os.environ["FIRESTAFF_NEXUS_TITLE_REPLAY_CAPTURE"]),
                        Path(os.environ["FIRESTAFF_NEXUS_DATA_DIR"]), library)
        self.assertEqual(result["frame"], 8037)
        self.assertEqual(result["commands"], {
            "replayed": 105, "unowned": 16, "transparent": 11,
            "unmatched": 0, "unsupported": 0,
        })
        self.assertEqual(result["owned_pixels"], 69089)
        self.assertEqual(result["matching_pixels"], 67537)
        self.assertEqual(result["different_pixels"], 1552)
        self.assertFalse(result["presentation_permitted"])

    @unittest.skipUnless(
        os.environ.get("FIRESTAFF_NEXUS_TITLE_BIN"),
        "requires authenticated Japanese TITLE.BIN",
    )
    @unittest.skipUnless(
        all(os.environ.get(key) for key in (
            "FIRESTAFF_NEXUS_TITLE_REPLAY_CAPTURE",
            "FIRESTAFF_NEXUS_DATA_DIR",
            "FIRESTAFF_NEXUS_TITLE_REPLAY_BUILD_DIR")),
        "requires authenticated capture, retail data and external build directory",
    )
    def test_frame_8037_later_overwrites(self):
        library = build_stepper(Path(os.environ["FIRESTAFF_NEXUS_TITLE_REPLAY_BUILD_DIR"]))
        result = replay(Path(os.environ["FIRESTAFF_NEXUS_TITLE_REPLAY_CAPTURE"]),
                        Path(os.environ["FIRESTAFF_NEXUS_DATA_DIR"]), library,
                        Path(os.environ["FIRESTAFF_NEXUS_TITLE_BIN"]))
        self.assertEqual(result["later_overwrites"], {
            "polygons_replayed": 29, "menu_exact_later": 1056,
            "polygon_exact_later": 496, "unexplained": 0,
        })
        self.assertEqual(result["different_pixels"], 1552)
        self.assertFalse(result["presentation_permitted"])


if __name__ == "__main__":
    required = ("FIRESTAFF_NEXUS_TITLE_REPLAY_CAPTURE", "FIRESTAFF_NEXUS_DATA_DIR",
                "FIRESTAFF_NEXUS_TITLE_REPLAY_BUILD_DIR")
    if not all(os.environ.get(key) for key in required):
        print("SKIP: authenticated capture, retail data and external build directory required")
        sys.exit(77)
    unittest.main()
