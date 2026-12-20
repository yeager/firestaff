"""Parser mechanics. Optional receipt mutations use a private authentic trace."""
import contextlib
import io
import os
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import verify_theron_motion_receipt as receipt

HEADER = "source=mednafen-1.32.1-pce-fast-motion-receipt-v1\n"


def parse(data, *flags):
    with patch.object(Path, "open", return_value=io.StringIO(data)), \
         patch.object(sys, "argv", ["verify_theron_motion_receipt.py", "trace", *flags]), \
         contextlib.redirect_stdout(io.StringIO()):
        receipt.main()


class MotionReceiptTests(unittest.TestCase):
    def test_bad_header(self):
        with self.assertRaisesRegex(ValueError, "unrecognized trace source"):
            parse("bad header\n")

    def test_malformed_row(self):
        with self.assertRaises(ValueError):
            parse(HEADER + "malformed\n")

    def test_truncated(self):
        with self.assertRaisesRegex(ValueError, "trace truncated"):
            parse(HEADER + "truncated=1\n")

    def test_required_evidence(self):
        with self.assertRaisesRegex(ValueError, "no changed TII"):
            parse(HEADER, "--require-move")
        with self.assertRaisesRegex(ValueError, "no BRAM hash change"):
            parse(HEADER, "--require-bram-change")
        with self.assertRaisesRegex(ValueError, "after a changed TII"):
            parse(HEADER, "--require-bram-change-after-move")

    @unittest.skipUnless(os.environ.get("FIRESTAFF_THERON_MOTION_TRACE"),
                         "private authentic trace not provided")
    def test_private_receipt_and_unpaired_events(self):
        data = Path(os.environ["FIRESTAFF_THERON_MOTION_TRACE"]).read_text(encoding="ascii")
        parse(data, "--require-move", "--require-bram-change")
        lines = data.splitlines(keepends=True)
        moved = post_move_change = False
        before_move = before_bram = None
        for line in lines[1:]:
            row = dict(part.split("=", 1) for part in line.split())
            if row["event"] == "tii_before":
                before_move = row
            elif row["event"] == "tii_after":
                old = (before_move["x"], before_move["y"])
                new = (row["x"], row["y"])
                staged = (before_move["staged_x"], before_move["staged_y"])
                moved |= new == staged and old != new
                before_move = None
            elif row["event"] == "bram_begin":
                before_bram = (row["bram_fnv"], moved)
            elif row["event"] == "bram_return":
                post_move_change |= before_bram[1] and row["bram_fnv"] != before_bram[0]
                before_bram = None
        if post_move_change:
            parse(data, "--require-bram-change-after-move")
        else:
            with self.assertRaisesRegex(ValueError, "after a changed TII"):
                parse(data, "--require-bram-change-after-move")
        for event, error in (("tii_before", "incomplete final receipt"),
                             ("tii_after", "unpaired TII completion"),
                             ("bram_begin", "incomplete final receipt"),
                             ("bram_return", "unpaired BRAM return")):
            row = next(line for line in lines[1:] if f"event={event} " in line)
            row = " ".join("seq=0" if part.startswith("seq=") else part for part in row.split()) + "\n"
            with self.subTest(event=event), self.assertRaisesRegex(ValueError, error):
                parse(HEADER + row)


if __name__ == "__main__":
    unittest.main()
