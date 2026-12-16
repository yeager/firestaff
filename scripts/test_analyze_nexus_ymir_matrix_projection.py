import unittest

from analyze_nexus_ymir_matrix_projection import compare_matrices, compare_projected_writes, matrices, project, signed32


class MatrixProjectionTests(unittest.TestCase):
    def setUp(self):
        self.identity = [65536, 0, 0, 0, 0, 65536, 0, 0, 0, 0, 65536, 0]

    def test_floor_division_and_zero_depth(self):
        self.assertEqual(project([-65536, 65536, 196608], self.identity), (-86, 85))
        self.assertEqual(project([196608, 0, 196608], self.identity), (255, 0))
        self.assertIsNone(project([1, 1, 0], self.identity))
        self.assertIsNone(project([1, 1, 3], self.identity))
        self.assertEqual(signed32(0xffffffff), -1)
        with self.assertRaises(ValueError):
            signed32(0x100000000)

    def test_translation_and_tied_matrices(self):
        matrix = self.identity.copy()
        matrix[3] = 65536
        self.assertEqual(project([0, 0, 65536], matrix), (256, 0))
        groups = [dict(cpu="slave", dgn="LEV00.DGN", entry=0,
                       samples=[dict(xyz=[0, 0, 65536], xy=[256, 0])])]
        results = compare_matrices(groups, [dict(cpu="master", words=matrix)] * 2)
        self.assertEqual(len(results[0]["best"]), 2)

    def test_cross_run_uses_vertex_index_and_table(self):
        group = dict(cpu="master", dgn="LEV00.DGN", entry=0, table_address="0x1000",
                     samples=[dict(index=3, xyz=[65536, 0, 65536], xy=[0, 0])])
        captured = [dict(cpu="master", words=self.identity)]
        written = {(0x100c, 0x01000000): {"slave"}}
        result = compare_projected_writes([group], captured, written)[0]
        self.assertEqual(result["matching_vertices"], 1)
        self.assertEqual(result["matrix_indices"], [0])

    def test_incomplete_matrix_rejected(self):
        receipt = dict(address_begin="0x6097144", address_end_exclusive="0x6097174", trace_rows="1")
        row = dict(sh2="master", vdp1_frame="2", width="4", caller_target="0x6088c72",
                   address="0x6097144", value="0x0")
        with self.assertRaises(ValueError):
            matrices([row], receipt, 2)


if __name__ == "__main__":
    unittest.main()
