import importlib.util
from pathlib import Path
import unittest
from unittest.mock import patch

SCRIPT = Path(__file__).resolve().parents[1] / "scripts/verify_theron_pce_fast_vram_rmw.py"
SPEC = importlib.util.spec_from_file_location("theron_rmw", SCRIPT)
rmw = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(rmw)


def fixture(plane, control):
    """Format-only rows exercise the verifier, not game data."""
    events = {}

    def row(event, tag, pc, code, address=0, value=0, prior=None):
        r = dict(event_sequence=str(event), pc=f"{pc:04x}",
                 physical_pc=f"{0x0e0000 + (pc & 0x1fff):06x}",
                 code=code, code_valid="f", address=f"{address:06x}",
                 value=f"{value:02x}", x="00")
        if prior is not None:
            p = events[prior][1]
            r.update(writer_valid="1", writer_event=str(prior),
                     writer_pc=p["pc"], writer_value=p["value"])
        events[event] = tag, r
        return r

    address = 0x1f0062 + (plane // 2) * 16 + plane % 2
    row(10, "write", 0xb9c5, "f3020062", address, 0x3c)
    row(12, "write", 0xb92a, "86b784bb", 0x1f00b7, control)
    row(17, "instruction", 0xb9cf, "bd91b985")
    row(18, "read", 0xb9cf, "bd91b985", 0x0e1991, 0xa5)
    row(20, "write", 0xb9d2, "85a949ff", 0x1f00a9, 0xa5)
    row(23, "write", 0xb9d6, "85a8a5b1", 0x1f00a8, 0x5a)
    pc = rmw.READS[plane]
    opcode = ("b562", "b563", "b572", "b573")[plane]
    row(94, "read", pc, opcode + "25a8", address, 0x3c, 10)
    row(96, "read", pc + 2, "25a80fb7", 0x1f00a8, 0x5a, 23)
    row(98, "read", pc + 4, f"{0x0f + 16 * plane:02x}b70205",
        0x1f00b7, control, 12)
    value = (0x3c & 0x5a) | (0xa5 if control & (1 << plane) else 0)
    writer = row(100, "write", rmw.STORES[plane],
                 ("9562", "9563", "9572", "9573")[plane], address, value)
    return writer, events


class TransformTest(unittest.TestCase):
    def test_each_control_bit(self):
        for plane in range(4):
            for control in (0, 1 << plane, 255 ^ (1 << plane)):
                with self.subTest(plane=plane, control=control):
                    writer, events = fixture(plane, control)
                    rmw.verify_transform(writer, events)
                    writer["value"] = "ff"
                    with self.assertRaises(ValueError):
                        rmw.verify_transform(writer, events)

    def test_missing_and_mismatched_provenance(self):
        writer, events = fixture(0, 1)
        del events[18]
        with self.assertRaises(KeyError):
            rmw.verify_transform(writer, events)
        writer, events = fixture(0, 1)
        events[96][1]["writer_event"] = "100"
        with self.assertRaises(ValueError):
            rmw.verify_transform(writer, events)
        writer, events = fixture(0, 1)
        events[20][1]["value"] = "00"
        with self.assertRaises(ValueError):
            rmw.verify_transform(writer, events)
        writer, events = fixture(0, 1)
        events[98][1]["code"] = "1fb70205"
        with self.assertRaises(ValueError):
            rmw.verify_transform(writer, events)

    def test_reject_bad_stream_structure(self):
        valid = rmw.VRR_HEADER + "\n" + "vdc_read row=0 event_sequence=7\n"
        with patch.object(Path, "read_text", return_value=valid):
            self.assertEqual(len(rmw.load("unused", (rmw.VRR_HEADER,),
                                          {"vdc_read"}, "row")), 1)
        for bad in (valid.replace("row=0", "row=1"),
                    valid + "vdc_read row=1 event_sequence=7\n",
                    valid + "vdc_read_cap=4096\n",
                    valid.replace("row=0", "row=0 row=0"),
                    valid.replace(rmw.VRR_HEADER, "wrong")):
            with self.subTest(bad=bad), patch.object(Path, "read_text", return_value=bad):
                with self.assertRaises(ValueError):
                    rmw.load("unused", (rmw.VRR_HEADER,), {"vdc_read"}, "row")


if __name__ == "__main__":
    unittest.main()
