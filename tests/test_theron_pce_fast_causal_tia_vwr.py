import io
import unittest
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))

from verify_theron_pce_fast_causal_tia_vwr import CAUSAL_HEADER, VWR_HEADER, MOVEMENT_HEADER, verify_streams


def traces():
    causal = (CAUSAL_HEADER + "\n"
        "causal_tia frame=3796 row=0 event_sequence=3 pc=b9fc physical_pc=0e19fc "
        "source=1f0062 destination=1fe002 value=12 writer_valid=1 "
        "writer_event=1 writer_pc=ba21 writer_value=12\n"
        "causal_tia frame=3796 row=1 event_sequence=4 pc=b9fc physical_pc=0e19fc "
        "source=1f0063 destination=1fe003 value=34 writer_valid=1 "
        "writer_event=2 writer_pc=ba2c writer_value=34\n")
    vwr = ("\n".join(VWR_HEADER) + "\n"
        "vram_commit sequence=0 chip=0 display_counter=0 logical_pc=b9fc "
        "physical_pc=0e19fc mpr_slot=5 mpr_bank=70 code_mpr_banks=7070707070707070 "
        "code_bytes=e362200200200058 address=6040 value=3412 low=12 high=34 "
        "event_sequence=5\n")
    return causal, vwr, MOVEMENT_HEADER + "\n"


def verify(rows):
    return verify_streams(*(io.StringIO(s) for s in rows), 3790, 3800)


class VerifyTests(unittest.TestCase):
    def test_valid(self):
        result = verify(traces())
        self.assertEqual(result["counts"]["matched_vwr_words"], 1)
        self.assertEqual(result["counts"]["matching_writer_bytes"], 2)

    def test_bad_headers(self):
        for index in range(3):
            rows = list(traces())
            rows[index] = "invalid\n" + rows[index]
            with self.subTest(index=index), self.assertRaises(ValueError):
                verify(rows)

    def test_missing_writer(self):
        c, v, m = traces()
        with self.assertRaisesRegex(ValueError, "writer"):
            verify((c.replace("writer_valid=1", "writer_valid=0", 1), v, m))

    def test_wrong_opcode(self):
        c, v, m = traces()
        with self.assertRaisesRegex(ValueError, "VWR"):
            verify((c, v.replace("e362", "a562"), m))

    def test_partial_pair(self):
        c, v, m = traces()
        with self.assertRaisesRegex(ValueError, "incomplete"):
            verify(("\n".join(c.splitlines()[:-1]) + "\n", v, m))

    def test_missing_commit(self):
        c, v, m = traces()
        with self.assertRaisesRegex(ValueError, "VWR"):
            verify((c, "\n".join(VWR_HEADER) + "\n", m))

    def test_duplicate_event(self):
        c, v, m = traces()
        with self.assertRaisesRegex(ValueError, "order"):
            verify((c.replace("event_sequence=4", "event_sequence=3"), v, m))

    def test_capped_stream(self):
        c, v, m = traces()
        with self.assertRaisesRegex(ValueError, "capped"):
            verify((c + "causal_tia_limit_reached=8192\n", v, m))


if __name__ == "__main__":
    unittest.main()
