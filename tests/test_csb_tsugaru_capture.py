import sys
import unittest
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tools.csb_tsugaru_capture import normalize, validate_game_controls


class TsugaruCaptureTest(unittest.TestCase):
    def test_exact_crop_and_scale(self):
        image = Image.new("RGB", (2, 2), (10, 20, 30))
        image.putpixel((1, 0), (40, 50, 60))
        canvas = Image.new("RGB", (8, 8))
        canvas.paste(image.resize((4, 4), Image.Resampling.NEAREST), (2, 2))
        result = normalize(canvas, (2, 2, 4, 4), 2)
        self.assertEqual(result.tobytes(), image.tobytes())

    def test_rejects_nonuniform_and_invalid_geometry(self):
        image = Image.new("RGB", (4, 4))
        image.putpixel((1, 1), (255, 0, 0))
        for crop, scale in (((0, 0, 4, 4), 2), ((0, 0, 5, 4), 1),
                            ((0, 0, 3, 4), 2), ((0, 0, 4, 4), 0)):
            with self.assertRaises(ValueError):
                normalize(image, crop, scale)


    def test_edition_controls_reject_wrong_or_ambiguous_layout(self):
        image = Image.new("RGB", (640, 480))
        image.paste((0, 204, 204), (470, 300, 630, 330))
        validate_game_controls(image, "f31e")
        with self.assertRaises(ValueError):
            validate_game_controls(image, "f31j")
        image.paste((0, 204, 204), (470, 395, 630, 425))
        for edition in ("f31e", "f31j"):
            with self.assertRaises(ValueError):
                validate_game_controls(image, edition)
        image.paste((0, 0, 0), (466, 290, 640, 345))
        validate_game_controls(image, "f31j")
        with self.assertRaises(ValueError):
            validate_game_controls(image.resize((320, 240)), "f31j")


if __name__ == "__main__":
    unittest.main()
