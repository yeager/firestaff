import unittest

from analyze_nexus_ymir_vertex_correspondence import (
    connected_faces, find_solution, fit_projection, multiframe_rows,
)


class VertexCorrespondenceTests(unittest.TestCase):
    def test_shared_faces_force_the_unshared_vertex(self):
        a, b, c, d, e = [(i, 0) for i in range(5)]
        faces = [((0, 1, 2, 3), {a, b, c, d}), ((0, 1, 2, 4), {a, b, c, e})]
        domains = {v: set.intersection(*(p for f, p in faces if v in f)) for v in range(5)}
        solution = find_solution(domains, faces)
        self.assertEqual(solution[3], d)
        self.assertEqual(solution[4], e)
        domains[3].discard(d)
        self.assertIsNone(find_solution(domains, faces))

    def test_symmetric_vertices_remain_ambiguous(self):
        points = {(0, 0), (1, 0), (1, 1), (0, 1)}
        faces = [((0, 1, 2, 3), points)]
        domains = {v: set(points) for v in range(4)}
        solution = find_solution(domains, faces)
        domains[0].discard(solution[0])
        self.assertIsNotNone(find_solution(domains, faces))

    def test_disconnected_instances_are_separate(self):
        faces = [((0, 1, 2, 3), {(0, 0), (1, 0)}, None),
                 ((0, 1, 4, 5), {(5, 0), (6, 0)}, None),
                 ((0, 1, 6, 7), {(0, 0), (1, 0)}, None)]
        self.assertEqual(sorted(map(len, connected_faces(faces))), [1, 2])

    def test_search_limit_is_explicit(self):
        with self.assertRaises(RuntimeError):
            find_solution({0: {(0, 0)}}, [], node_limit=0)

    def test_projective_fit_checks_held_out_vertices(self):
        import random
        rng = random.Random(17)
        samples = []
        for _ in range(40):
            x, y, z = [rng.uniform(-1, 1) for _ in range(3)]
            divisor = 2 + 0.2 * z
            samples.append(((x, y, z), ((3 * x + y + 1) / divisor,
                                       (x - 2 * y + z) / divisor)))
        result = fit_projection(samples)
        self.assertEqual(result["held_out_vertices"], 8)
        self.assertLess(result["held_out_max_pixel_error"], 1e-8)
        self.assertIsNone(fit_projection([((x, y, 0), uv) for (x, y, z), uv in samples]))

    def test_multiframe_requires_matching_anchor(self):
        import io

        class TextFile:
            def __init__(self, content):
                self.content = content

            def open(self, **kwargs):
                return io.StringIO(self.content)

        anchor = [{"cpu": "master", "face_wram_address": "0x20",
                   "staging_wram_address": "0x10", "vertex_indices": "0000 0001 0002 0003",
                   "source_dgn": "", "source_entry": "", "source_face_ordinal": "",
                   "mapping_basis": "unresolved", "staged_xy_signed": "-1 0 1 0 1 1 0 1"}]
        stages = TextFile("run,frame,staging_address,staged_xy\n"
                          "control,1,0x10,0000 0000 0001 0000 0001 0001 0000 0001\n"
                          "control,2,0x10,ffff 0000 0001 0000 0001 0001 0000 0001\n")
        registers = TextFile("vdp1_frame,pc,r2,r9,sh2,registers_available\n"
                             "1,0x608f364,0x10,0x20,master,1\n"
                             "2,0x608f364,0x10,0x20,master,1\n")
        frames = multiframe_rows(anchor, stages, registers, 1, 2)
        self.assertEqual(frames[1][0]["staged_xy_signed"], "0 0 1 0 1 1 0 1")
        anchor[0]["staged_xy_signed"] = "0 0 1 0 1 1 0 1"
        with self.assertRaises(ValueError):
            multiframe_rows(anchor, stages, registers, 1, 2)


if __name__ == "__main__":
    unittest.main()
