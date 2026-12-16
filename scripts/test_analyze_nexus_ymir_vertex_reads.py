import unittest

from analyze_nexus_ymir_vertex_reads import join_reads


class VertexReadTests(unittest.TestCase):
    def setUp(self):
        self.read = dict(vdp1_frame="2", pc="0x608f0c2", registers_available="1",
                         origin="cpu", width="4", sh2="master", r9="0x6001000",
                         r3="0x6002000", r0="0xc", address="0x600200c", r7="0x6001002")
        self.face = dict(cpu="master", face_wram_address="0x6001000",
                         vertex_indices="0003 0002 0001 0000",
                         staged_xy_signed="1 2 3 4 5 6 7 8", source_dgn="LEV00.DGN",
                         source_entry="1")

    def test_observed_address_and_candidate_coordinate(self):
        counts, records = join_reads([self.read], [self.face], 2)
        self.assertEqual(counts, {"joined": 1, "retail_bound": 1})
        self.assertEqual(records[0]["staged_first_xy"], [1, 2])

    def test_repeated_pointer_is_ambiguous(self):
        counts, records = join_reads([self.read, self.read], [self.face], 2)
        self.assertEqual(counts, {"ambiguous_or_missing": 1})
        self.assertFalse(records)

    def test_mismatched_address_or_cursor_rejected(self):
        for key in ("address", "r0", "r7"):
            with self.subTest(key=key), self.assertRaises(ValueError):
                join_reads([dict(self.read, **{key: "0x0"})], [self.face], 2)

    def test_other_frames_are_ignored(self):
        self.assertEqual(join_reads([self.read], [self.face], 3)[0],
                         {"ambiguous_or_missing": 1})


if __name__ == "__main__":
    unittest.main()
