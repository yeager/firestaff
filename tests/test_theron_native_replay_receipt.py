#!/usr/bin/env python3
"""Check validation of native replay receipts without game data."""
import importlib.util
import json
import os
from pathlib import Path
import subprocess
import shutil
import tempfile
import sys
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
spec = importlib.util.spec_from_file_location(
    "theron_native_replay", ROOT / "scripts/verify_theron_native_replay.py"
)
replay = importlib.util.module_from_spec(spec)
spec.loader.exec_module(replay)
import theron_native_provenance as provenance


class ReceiptTests(unittest.TestCase):
    def test_trace_environment_is_explicit(self):
        with patch.dict(os.environ, {
            "FIRESTAFF_THERON_WORLD_TRACE_POSE_CHAIN": "1",
            "FIRESTAFF_THERON_WORLD_PROBE_FRAME": "2",
        }):
            normal = replay.replay_environment("us", "replay")
            traced = replay.replay_environment("jp", "control", True)
        self.assertNotIn("FIRESTAFF_THERON_WORLD_TRACE_POSE_CHAIN", normal)
        self.assertEqual(normal["FIRESTAFF_THERON_WORLD_PROBE_FRAME"], "4399")
        self.assertEqual(traced["FIRESTAFF_THERON_WORLD_TRACE_POSE_CHAIN"], "1")
        self.assertEqual(traced["FIRESTAFF_THERON_WORLD_TRACE_POSE_GATE"], "1")
        self.assertEqual(traced["FIRESTAFF_THERON_WORLD_VERIFY_MOTION"], "control")

    def test_source_digest_covers_shared_zip_and_headers(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for name in provenance.REQUIRED:
                path = root / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(b"original")
            (root / "src/theron").mkdir(parents=True)
            source = root / "src/theron/example.c"
            source.write_bytes(b"native")
            initial = provenance.source_digest(root)
            for name in ("src/shared/firestaff_zip_extract.c",
                         "include/firestaff_zip_extract.h",
                         "include/menu_input_m12.h", "src/theron/example.c"):
                path = root / name
                original = path.read_bytes()
                path.write_bytes(original + b" changed")
                self.assertNotEqual(provenance.source_digest(root), initial)
                path.write_bytes(original)
            self.assertEqual(provenance.source_digest(root), initial)
            source.with_name("new.c").write_bytes(b"new")
            self.assertNotEqual(provenance.source_digest(root), initial)

    @unittest.skipUnless(shutil.which("cmake") and
                         (shutil.which("cc") or shutil.which("gcc") or shutil.which("cl")),
                         "CMake and a C compiler are required")
    def test_build_receipt_tracks_added_and_removed_sources(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory) / "source"
            build = Path(directory) / "build"
            for name in provenance.REQUIRED:
                path = root / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(b"fixture")
            for name in ("cmake/TheronNativeProvenance.cmake",
                         "scripts/theron_native_provenance.py"):
                shutil.copyfile(ROOT / name, root / name)
            (root / "src/theron").mkdir(parents=True)
            (root / "main.c").write_text("int main(void) { return 0; }\n")
            (root / "CMakeLists.txt").write_text(
                "cmake_minimum_required(VERSION 3.20)\n"
                "project(receipt C)\n"
                "find_package(Python3 REQUIRED COMPONENTS Interpreter)\n"
                "add_custom_target(firestaff_theron)\n"
                "add_custom_target(firestaff_zip_extract)\n"
                "add_executable(probe main.c)\n"
                "include(cmake/TheronNativeProvenance.cmake)\n"
                "theron_bind_replay_provenance(probe)\n")
            subprocess.run(["cmake", "-S", str(root), "-B", str(build)],
                           check=True, capture_output=True)
            generated = build / "generated/theron_native_provenance.c"
            def check_receipt():
                subprocess.run(["cmake", "--build", str(build), "--target", "probe"],
                               check=True, capture_output=True)
                self.assertIn(provenance.source_digest(root)["sha256"], generated.read_text())
            check_receipt()
            source = root / "src/theron/extra.c"
            source.write_text("int extra;\n")
            check_receipt()
            source.unlink()
            check_receipt()

    def test_source_digest_inputs_trigger_cmake_regeneration(self):
        cmake = (ROOT / "cmake/TheronNativeProvenance.cmake").read_text(encoding="utf-8")
        for name in provenance.REQUIRED:
            with self.subTest(name=name):
                self.assertIn(f"${{CMAKE_CURRENT_SOURCE_DIR}}/{name}", cmake)

    def test_executable_digest(self):
        with tempfile.TemporaryDirectory() as directory:
            binary = Path(directory) / "binary"
            binary.write_bytes(b"abc")
            self.assertEqual(replay.executable_digest(binary),
                             "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad")

    def test_source_change_invalidates_replay_provenance(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for name in provenance.REQUIRED:
                path = root / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(b"fixture")
            source = root / "src/theron/example.c"
            source.parent.mkdir(parents=True)
            source.write_bytes(b"initial")
            expected = provenance.source_digest(root)
            self.assertTrue(replay.source_unchanged(root, expected))
            source.write_bytes(b"changed")
            self.assertFalse(replay.source_unchanged(root, expected))
            source.unlink()
            (root / provenance.REQUIRED[0]).unlink()
            self.assertFalse(replay.source_unchanged(root, expected))

    def test_replay_stops_if_source_changes_during_execution(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for name in provenance.REQUIRED:
                path = root / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(b"fixture")
            source = root / "src/theron/example.c"
            source.parent.mkdir(parents=True)
            source.write_bytes(b"initial")
            expected = provenance.source_digest(root)
            executable = root / "replay"
            executable.write_text(
                f"#!{sys.executable}\n"
                "import json, sys\nfrom pathlib import Path\n"
                f"if '--build-provenance' in sys.argv: print({json.dumps(expected)!r})\n"
                f"else: Path({str(source)!r}).write_bytes(b'changed')\n",
                encoding="utf-8",
            )
            executable.chmod(0o700)
            media = root / "media"
            media.write_bytes(b"fixture")
            env = dict(os.environ, FIRESTAFF_THERON_SYSCARD3_RAW=str(media),
                       FIRESTAFF_THERON_JP_ZIP=str(media),
                       FIRESTAFF_THERON_US_ZIP=str(media))
            output = root / "receipts"
            result = subprocess.run(
                [sys.executable, str(ROOT / "scripts/verify_theron_native_replay.py"),
                 "--executable", str(executable), "--source-root", str(root),
                 "--output-dir", str(output)],
                env=env, capture_output=True, text=True,
            )
            self.assertEqual(result.returncode, 1, result.stderr)
            receipts = json.loads((output / "summary.json").read_text(encoding="utf-8"))
            self.assertEqual(len(receipts), 1)
            self.assertEqual(receipts[0]["error"], "native source changed during replay")

    def test_stop_diagnostics_keep_last_eight_pcs(self):
        with tempfile.TemporaryDirectory() as directory:
            log = Path(directory) / "probe.log"
            log.write_text(
                "WORLD stopped frame=3160 result=3 pc=4029 sp=fb p=01 mpr3=81 mpr6=6b stack=2a,43\n"
                + "".join(f"WORLD loaded trace {i} pc={0x4000+i:04x} sp=ff\n" for i in range(10)),
                encoding="utf-8",
            )
            receipt = replay.replay_receipt(log)
        self.assertEqual(receipt["stop"], {"frame": 3160, "result": 3, "pc": "4029",
                                          "sp": "FB", "p": "01", "mpr3": "81", "mpr6": "6B",
                                          "stack": ["2A", "43"]})
        self.assertEqual(receipt["recent_pcs"], [f"{0x4000+i:04X}" for i in range(2, 10)])
        self.assertFalse(replay.valid_receipt(receipt, "control"))

    def test_stop_preserves_interrupt_vector(self):
        with tempfile.TemporaryDirectory() as directory:
            log = Path(directory) / "probe.log"
            log.write_text("WORLD stopped frame=3177 result=3 pc=e96c sp=f9 p=c0 "
                           "mpr3=81 mpr6=6b vector=fff6 stack=ca,f3\n", encoding="utf-8")
            receipt = replay.replay_receipt(log)
        self.assertEqual(receipt["stop"]["vector"], "FFF6")

    def test_stop_preserves_registers_and_mapping(self):
        with tempfile.TemporaryDirectory() as directory:
            log = Path(directory) / "probe.log"
            log.write_text("WORLD stopped frame=20 result=3 pc=da48 sp=de p=01 "
                           "mpr3=6b mpr6=6a stack=21,46\n"
                           "WORLD stopped registers a=42 x=58 y=06\n"
                           "WORLD code pc=da48 a=42 x=58 y=06 "
                           "mpr=ff,f8,68,6b,69,71,6a,00 bytes=??\n",
                           encoding="utf-8")
            stop = replay.replay_receipt(log)["stop"]
        self.assertEqual(stop["stack"], ["21", "46"])
        self.assertEqual(stop["registers"], {"a": "42", "x": "58", "y": "06"})
        self.assertEqual(stop["mpr"], ["FF", "F8", "68", "6B", "69", "71", "6A", "00"])

    def test_bridge_boundary_preserves_live_pointer_and_owners(self):
        with tempfile.TemporaryDirectory() as directory:
            log = Path(directory) / "probe.log"
            log.write_text(
                "WORLD bridge boundary phase=6 startup=0 pc=ba56 sp=e7 p=10 "
                "mpr3=6b mpr6=69 irq=0 ram-graphics=0 vector=0000\n"
                "WORLD bridge boundary-site line=1234 clip-phase=27 scene-phase=6\n"
                "WORLD bridge registers a=14 x=02 y=14 mpr=ff f8 68 6b 69 70 69 00\n"
                "WORLD bridge zero-page 01..04=59 4e 56 ba sprite-far=0 "
                "c7-sprite=0 scene=0 low-jp=0\n"
                "WORLD bridge continuation ba-dispatch=1 target=4e5f "
                "transfer=1 src=2f2c dst=20a7 index=3 len=21\n", encoding="utf-8")
            bridge = replay.replay_receipt(log)["bridge"]
        self.assertEqual(bridge["pc"], "BA56")
        self.assertEqual(bridge["site"], {"line": 1234, "clip_phase": 27, "scene_phase": 6})
        self.assertEqual(bridge["registers"], {"a": "14", "x": "02", "y": "14"})
        self.assertEqual(bridge["mpr"], ["FF", "F8", "68", "6B", "69", "70", "69", "00"])
        self.assertEqual(bridge["zero_page_01_04"], ["59", "4E", "56", "BA"])
        self.assertFalse(any(bridge["owners"].values()))
        self.assertEqual(bridge["continuation"], {
            "ba_dispatch": True, "target": "4E5F", "transfer": True,
            "src": "2F2C", "dst": "20A7", "index": 3, "len": 21,
        })
        self.assertFalse(replay.valid_receipt({"bridge": bridge}, "control"))

    def test_cd_irq_preserves_status_and_service_counter(self):
        with tempfile.TemporaryDirectory() as directory:
            log = Path(directory) / "probe.log"
            log.write_text("WORLD cd-irq mask=2b status=24 latch=22 service=00,0a,ff\n",
                           encoding="utf-8")
            receipt = replay.replay_receipt(log)
        self.assertEqual(receipt["cd_irq"], {"mask": "2B", "status": "24",
                                             "latch": "22", "service": ["00", "0A", "FF"]})
        self.assertFalse(replay.valid_receipt(receipt, "control"))

    def test_cd_state_preserves_timing_and_command(self):
        with tempfile.TemporaryDirectory() as directory:
            log = Path(directory) / "probe.log"
            log.write_text(
                "WORLD cd-state now=123 phase=3 command=08 bus=ab req=1 ack=0 "
                "sector=12/2048 left=1 next-lba=42 sector-pending=1 ack-pending=0 "
                "sector-due=500 ack-due=0 flags=40 dma=02 write-pending=1 "
                "write-due=140 data=fe read-pending=0 read-due=0 dma-ack-pending=1\n",
                encoding="utf-8")
            state = replay.replay_receipt(log)["cd_state"]
        self.assertEqual(state["command"], "08")
        self.assertEqual(state["bus"], "AB")
        self.assertEqual(state["sector_pos"], 12)
        self.assertEqual(state["sector_len"], 2048)
        self.assertEqual(state["write_due"], 140)
        self.assertEqual(state["dma_ack_pending"], 1)

    def test_irq_counters_preserve_vdc_state(self):
        with tempfile.TemporaryDirectory() as directory:
            log = Path(directory) / "probe.log"
            log.write_text("WORLD irq-counters vblank-count=7f irq-control=02 "
                           "irq-status=20 vdc-cr=00c8 vdc-status=20 vdc-irq=1 "
                           "vblank-phase=0\n", encoding="utf-8")
            state = replay.replay_receipt(log)["irq_counters"]
        self.assertEqual(state, {"vblank_count": "7F", "irq_control": "02",
                                 "irq_status": "20", "vdc_control": "00C8",
                                 "vdc_status": "20", "vdc_irq": 1, "vblank_phase": 0})

    def test_probe_preserves_game_boundaries(self):
        with tempfile.TemporaryDirectory() as directory:
            log = Path(directory) / "probe.log"
            log.write_text("WORLD probe=script frames=4500 result=1 pc=f3d4 "
                           "bank-qualified-boundaries=000000 position-changes=0\n",
                           encoding="utf-8")
            probe = replay.replay_receipt(log)["probe"]
        self.assertEqual(probe["bank_qualified_boundaries"], "000000")
        self.assertEqual(probe["position_changes"], 0)

    def test_failed_probe_preserves_boundary(self):
        with tempfile.TemporaryDirectory() as directory:
            log = Path(directory) / "probe.log"
            log.write_text("WORLD probe=script frames=3373 result=-1 pc=45dd "
                           "bank-qualified-boundaries=000000 position-changes=0\n",
                           encoding="utf-8")
            receipt = replay.replay_receipt(log)
        self.assertEqual(receipt["probe"]["result"], -1)
        self.assertEqual(receipt["probe"]["pc"], "45DD")
        self.assertFalse(replay.valid_receipt(receipt, "control"))

    def receipt(self, mode):
        return {
            "probe": {"frames": 4490 if mode == "replay" else 4500, "result": 1,
                      "position_changes": 1 if mode in ("move", "replay") else 0,
                      "bank_qualified_boundaries": "111111"},
            "replay": {"reads": 8, "mismatches": 0, "observed": "00180000",
                       "required": "00080000" if mode == "control" else "00180000"},
            "motion": {"mode": mode, "matched": True},
            "us_motion": {"copies": 1, "bad": False, "matched": True},
        }

    def test_complete_receipts(self):
        for mode in ("control", "move"):
            self.assertTrue(replay.valid_receipt(self.receipt(mode), mode))

    def test_us_copy_is_not_directional_motion_proof(self):
        # Even a successful copy and matching physical reads do not show
        # that UP caused a move. US paired evidence is not yet available.
        receipt = self.receipt("replay")
        self.assertFalse(replay.valid_receipt(receipt, "replay"))
        receipt["us_motion"]["copies"] = 2
        receipt["probe"]["position_changes"] = 2
        self.assertFalse(replay.valid_receipt(receipt, "replay"))

    def test_incomplete_receipts(self):
        for field, value in (("frames", 4399), ("result", 3)):
            receipt = self.receipt("move")
            receipt["probe"][field] = value
            self.assertFalse(replay.valid_receipt(receipt, "move"))
        for field, value in (("reads", 0), ("mismatches", 1), ("observed", "01"),
                             ("required", "invalid"), ("required", "0")):
            receipt = self.receipt("move")
            receipt["replay"][field] = value
            self.assertFalse(replay.valid_receipt(receipt, "move"))
        receipt = self.receipt("move")
        receipt["motion"]["matched"] = False
        self.assertFalse(replay.valid_receipt(receipt, "move"))

    def test_receipt_cannot_reduce_the_fixed_plan_mask(self):
        for mode in ("control", "move", "replay"):
            receipt = self.receipt(mode)
            receipt["replay"].update(required="00000001", observed="00000001")
            self.assertFalse(replay.valid_receipt(receipt, mode))
            receipt = self.receipt(mode)
            receipt["probe"]["frames"] += 1
            self.assertFalse(replay.valid_receipt(receipt, mode))
        receipt = self.receipt("move")
        receipt["replay"].update(required="00080000", observed="00080000")
        self.assertFalse(replay.valid_receipt(receipt, "move"))

    def test_motion_requires_all_bank_qualified_boundaries(self):
        for mode in ("control", "move"):
            for boundaries in (None, "000000", "111110"):
                receipt = self.receipt(mode)
                receipt["probe"]["bank_qualified_boundaries"] = boundaries
                self.assertFalse(replay.valid_receipt(receipt, mode))

    def test_motion_requires_position_evidence(self):
        for mode, changes in (("move", 0), ("control", 1), ("move", None)):
            receipt = self.receipt(mode)
            receipt["probe"]["position_changes"] = changes
            self.assertFalse(replay.valid_receipt(receipt, mode))

    def test_us_replay_requires_source_qualified_position_copy(self):
        for field, value in (("copies", 0), ("copies", 2), ("bad", True),
                             ("matched", False)):
            receipt = self.receipt("replay")
            receipt["probe"]["position_changes"] = 1
            receipt["us_motion"][field] = value
            self.assertFalse(replay.valid_receipt(receipt, "replay"))
        receipt = self.receipt("replay")
        del receipt["us_motion"]
        self.assertFalse(replay.valid_receipt(receipt, "replay"))

    def test_us_motion_receipt_is_parsed(self):
        with tempfile.TemporaryDirectory() as directory:
            log = Path(directory) / "probe.log"
            log.write_text("WORLD us-motion copies=2 bad=0 matched=1\n",
                           encoding="utf-8")
            receipt = replay.replay_receipt(log)
        self.assertEqual(receipt["us_motion"],
                         {"copies": 2, "bad": False, "matched": True})


class NativeDebugMediaTests(unittest.TestCase):
    def test_configured_missing_media_fails_instead_of_skipping(self):
        script = ROOT / "tests/test_theron_v1_native_debug_runtime.py"
        missing = ROOT / "tests/__missing_theron_original__.zip"
        self.assertFalse(missing.exists())
        env = {key: value for key, value in os.environ.items()
               if not key.startswith("FIRESTAFF_THERON_")}
        for region in ("JP", "US"):
            with self.subTest(region=region):
                selected = dict(env, **{f"FIRESTAFF_THERON_{region}_ZIP": str(missing)})
                result = subprocess.run([sys.executable, str(script), "unused"],
                                        env=selected, capture_output=True, text=True)
                self.assertEqual(result.returncode, 1)
                self.assertIn(f"configured {region.lower()} native media is unavailable",
                              result.stderr)


if __name__ == "__main__":
    unittest.main()
