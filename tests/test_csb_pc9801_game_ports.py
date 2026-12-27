import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from audit_csb_pc9801_game_ports import find_port_groups


class PortGroupsTest(unittest.TestCase):
    def test_ordered_ports(self):
        data = bytes((0, 0xe6, 0xa3, 0x90, 0xe6, 0xa1, 0xe6, 0xa5, 0xe4, 0xa9))
        self.assertEqual(find_port_groups(data), [1])

    def test_missing_or_reordered_ports(self):
        self.assertEqual(find_port_groups(bytes((0xe6, 0xa3, 0xe6, 0xa5, 0xe6, 0xa1, 0xe4, 0xa9))), [])
        self.assertEqual(find_port_groups(bytes((0xe6, 0xa3, 0xe6, 0xa1, 0xe6, 0xa5))), [])

    def test_window_is_bounded(self):
        data = bytes((0xe6, 0xa3)) + bytes(48) + bytes((0xe6, 0xa1, 0xe6, 0xa5, 0xe4, 0xa9))
        self.assertEqual(find_port_groups(data), [])


if __name__ == "__main__":
    unittest.main()
