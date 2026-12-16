import unittest
from unittest.mock import Mock, patch

from analyze_nexus_ymir_projected_writes import (compare, projected_writes, read_receipt, retail_projections)


class ProjectedWriteTests(unittest.TestCase):
    def setUp(self):
        self.receipt = dict(address_begin="0x1000", address_end_exclusive="0x2000", trace_rows="2")
        self.x = dict(sh2="master", vdp1_frame="5", pc="0x608edd2",
                      address="0x1000", width="2", value="0xffff")
        self.y = dict(self.x, pc="0x608ee3e", address="0x1002", value="0x2")

    def test_pair_and_match_signed_coordinates(self):
        writes = projected_writes([self.x, self.y], self.receipt, 5)
        face = dict(cpu="slave", face_wram_address="0x3000", vertex_indices="0000 0000 0000 0000",
                    staged_xy_signed="-1 2 -1 2 -1 2 -1 2")
        record = dict(cpu="slave", face_address="0x3000", table_address="0x1000")
        counts, results = compare([record], [face], writes)
        self.assertEqual(counts, {"matching_vertices": 4, "fully_matching_faces": 1})
        self.assertEqual(results[0]["writer_cpus"], [["master"]] * 4)

    def test_incomplete_or_reordered_writes_rejected(self):
        for rows in ([self.x], [self.y, self.x], [self.x, dict(self.y, address="0x1006")]):
            with self.subTest(rows=rows), self.assertRaises(ValueError):
                projected_writes(rows, self.receipt, 5)

    def test_other_frames_are_excluded(self):
        self.assertFalse(projected_writes([self.x, self.y], self.receipt, 6))


    def test_incomplete_receipt_rejected(self):
        path = Mock()
        path.read_text.return_value = ("format=ymir-sh2-memory-write-trace-bundle-v1\n"
                                       "trace_file_complete=1\nbundle_complete=0\n")
        with self.assertRaises(ValueError):
            read_receipt(path)

    def test_retail_hash_mismatch_rejected(self):
        face = dict(cpu="master", face_wram_address="0x3000", source_dgn="LEV00.DGN")
        record = dict(cpu="master", face_address="0x3000", writer_cpus=[["master"]] * 4)
        directory = Mock()
        directory.__truediv__ = Mock(return_value=Mock(read_bytes=Mock(return_value=b"wrong")))
        with patch("analyze_nexus_ymir_projected_writes.load_hashes", return_value={"LEV00.DGN": "bad"}):
            with self.assertRaisesRegex(ValueError, "hash mismatch"):
                retail_projections([record], [face], directory, None)


if __name__ == "__main__":
    unittest.main()
