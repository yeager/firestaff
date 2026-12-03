#!/usr/bin/env python3
"""Check the source-anchored, D349-armed D334 consumer observer."""

from pathlib import Path
import os
import shutil
import subprocess
import sys
import tempfile


ROOT = Path(__file__).resolve().parents[1]
INSTALLER = ROOT / "scripts/instrument_mednafen_theron_pce_fast_d334_follow_trace.py"
BUILD = ROOT / "scripts/build_mednafen_theron_irq2_trace.sh"
CAPTURE = ROOT / "scripts/capture_theron_mednafen_live_trace.sh"
SCRATCH = ROOT / ".codex-scratch"


def run_installer(root: Path) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [sys.executable, str(INSTALLER), str(root)],
        check=False,
        capture_output=True,
        text=True,
    )


def temporary_directory(prefix: str) -> tempfile.TemporaryDirectory[str]:
    SCRATCH.mkdir(parents=True, exist_ok=True)
    return tempfile.TemporaryDirectory(prefix=prefix, dir=SCRATCH)


def make_source(
    root: Path,
    *,
    duplicate_dispatch: bool = False,
    prelude: str = "",
    suffix: str = "",
) -> Path:
    source = root / "src/pce_fast/huc6280.cpp"
    source.parent.mkdir(parents=True)
    dispatch = "\t  ADDCYC(CycTable[b1]);\n"
    source.write_text(
        prelude
        + "extern uint32 TheronTraceCDSharedEventSequence;\n"
        "void interpreter() {\n"
        "  TheronTraceInstructionPC = GetRealPC();\n"
        "\t  b1 = RdAtPC();\n"
        + dispatch
        + (dispatch if duplicate_dispatch else "")
        + "}\n"
        + suffix,
        encoding="utf-8",
    )
    (root / "src/pce_fast/huc6280_ops.inc").write_text(
        "case 0xF0: JR(!(HU_ZNFlags & 0xFF)); break;\n"
        "case 0xD0: JR((HU_ZNFlags & 0xFF)); break;\n"
        "case 0x90: JR(!(HU_P&C_FLAG)); break;\n"
        "case 0xB0: JR(HU_P&C_FLAG); break;\n"
        "case 0x10: JR(!(HU_ZNFlags & 0x80000000)); break;\n",
        encoding="utf-8",
    )
    return source


def check_branch_behavior(root: Path, source: Path) -> None:
    compiler = shutil.which("c++") or shutil.which("g++") or shutil.which("clang++")
    assert compiler, "a C++17 compiler is required for the D334 branch behavior check"
    executable = root / "d334-trace-harness"
    built = subprocess.run(
        [compiler, "-std=c++17", str(source), "-o", str(executable)],
        check=False,
        capture_output=True,
        text=True,
    )
    assert built.returncode == 0, built.stderr

    for name, lazy_zn_flags, next_pc, expected_status, expected_pc, threshold_p in (
        ("fallthrough-call", 0x00, 0xD339, "d4ec_branch_d4fe", "d4fe", 0x10),
        ("d4ec-bcc-taken", 0x00, 0xD339, "d4ec_branch_d515", "d515", 0x10),
        ("d4ec-bne-taken", 0x00, 0xD339, "d4ec_branch_d515", "d515", 0x10),
        ("d4ec-clear-route", 0x00, 0xD339, "d4ec_branch_d4fe", "d4fe", 0x10),
        ("threshold-taken", 0x00, 0xD339, "threshold_taken", "d346", 0x95),
        ("bne-taken", 0x01, 0xD346, "target_successor", "d346", 0x10),
        ("unexpected", 0x00, 0xD346, "unexpected_successor", "d339", 0x10),
    ):
        trace = root / f"{name}.trace"
        env = os.environ.copy()
        env.update(
            {
                "FIRESTAFF_THERON_D334_FOLLOW_TRACE": str(trace),
                "FIRESTAFF_THERON_D334_FOLLOW_LIMIT": "128",
                "FIRESTAFF_THERON_CAPTURE_ID": name,
                "D334_HARNESS_THRESHOLD_P": str(threshold_p),
            }
        )
        ran = subprocess.run(
            [str(executable), str(lazy_zn_flags), str(next_pc)],
            check=False,
            capture_output=True,
            text=True,
            env=env,
        )
        assert ran.returncode == 0, ran.stderr
        output = trace.read_text(encoding="utf-8")
        assert f"status={expected_status}" in output, output
        assert "d334_follow_branch_fetch" in output, output
        if expected_status == "unexpected_successor":
            assert f"expected_pc={expected_pc} actual_pc=d346" in output, output
        else:
            assert f"logical_pc={expected_pc}" in output, output
        if expected_status.startswith("d4ec_branch"):
            route_record = next(line for line in output.splitlines()
                                if line.startswith("d334_follow_d4ec_route "))
            assert "x_at_successor=" in route_record and "x_loaded_from_db=" not in route_record, output
            if name == "d4ec-bcc-taken":
                assert "d334_follow_d4ec_db_state" not in output, output
                assert "step=branch_bne_d534" in output and "route=bcc_direct" in output, output
            elif name == "d4ec-bne-taken":
                assert "d334_follow_d4ec_db_state" in output, output
                assert "step=branch_bne_d534" in output and "step=bsr_d588" in output, output
                assert "step=rts_to_d532" in output and "route=bne_classifier_return" in output, output
            if expected_status.endswith("d515"):
                assert "status=d4ec_descriptor_d534_store_dispatched" in output, output
                assert "d334_follow_descriptor_store_dispatch" in output, output
                assert "logical_pc=d536" in output and "code_bytes=ae0e29" in output, output
            assert "logical_pc=d33c" in output and "logical_pc=d341" in output, output
            assert "expected_successor=d343" in output and "logical_pc=d3bc" in output, output
            assert "logical_pc=d4ec" in output and "logical_pc=d4ef" in output, output
            assert f"logical_pc={expected_pc}" in output, output


def main() -> None:
    with temporary_directory("theron-d334-hook-") as temp:
        root = Path(temp)
        source = make_source(root)
        result = run_installer(root)
        assert result.returncode == 0, result.stderr
        installed = source.read_text(encoding="utf-8")
        assert installed.count("FIRESTAFF_THERON_PCE_FAST_D334_FOLLOW_TRACE_V5") == 1
        assert "TheronTraceInstructionPC == 0xD349 &&" in installed
        assert "HuCPU.A == 0x10 && b1 == 0x8D" in installed
        assert "code[0] == 0x8D" in installed
        assert "code[1] == 0x12 && code[2] == 0x29" in installed
        assert "parsed <= 1000000" in installed
        assert "TheronTraceInstructionPC == 0xD334 && b1 == 0xCD" in installed
        assert "code[0] == 0xCD && code[1] == 0x12 && code[2] == 0x29" in installed
        assert "code[3] == 0xD0 && code[4] == 0x0D" in installed
        assert "code[3] == 0xD0 && code[4] == 0x0D && code[5] == 0xEE" in installed
        assert "code[6] == 0x20 && code[7] == 0x29" in installed
        assert "TheronTraceInstructionPC == 0xD337" in installed
        assert "code[0] == 0xD0 && code[1] == 0x0D" in installed
        assert "expected_successor = (HuCPU.ZNFlags & 0xFF) ? 0xD346 : 0xD339" in installed
        assert "zn_flags=%08x" in installed
        assert "TheronTraceInstructionPC == expected_successor" in installed
        assert "status=target_successor" in installed
        assert "status=instruction_limit" in installed
        assert "status=unexpected_successor" in installed
        assert "status=continuation_mismatch" in installed
        assert "status=threshold_taken" in installed
        assert "status=d4ec_branch_%s" in installed
        assert "d334_follow_d4ec_db_state" in installed
        assert "expected_next_pc = (HuCPU.ZNFlags & 0xFF) == 0 ? 0xD4FE : 0xD4F1" in installed
        assert "expected_next_pc = (P_local & 0x01) == 0 ? 0xD515 : 0xD4F5" in installed
        ops_source = (root / "src/pce_fast/huc6280_ops.inc").read_text(encoding="utf-8")
        assert "case 0xF0: JR(!(HU_ZNFlags & 0xFF)); break;" in ops_source
        assert "case 0x90: JR(!(HU_P&C_FLAG)); break;" in ops_source
        assert "case 0x10: JR(!(HU_ZNFlags & 0x80000000)); break;" in ops_source
        assert "code[3] == 0xF0 && code[4] == 0x0D" in installed
        assert "code[5] == 0xC9 && code[6] == 0x0D && code[7] == 0x90" in installed
        assert "d334_follow_branch_fetch" in installed
        assert "FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=open" in installed
        assert "FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write" in installed
        before_repeat = source.read_bytes()
        repeated = run_installer(root)
        assert repeated.returncode == 0, repeated.stderr
        assert source.read_bytes() == before_repeat

    prelude = r'''#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
using uint8 = std::uint8_t;
using uint16 = std::uint16_t;
using uint32 = std::uint32_t;
struct FakeHuCPU {
 int A = 0;
 uint32_t ZNFlags = 0;
 uint8 MPR[8] = {};
 const uint8 *FastPageR[8] = {};
} HuCPU;
uint8 code_memory[65536] = {};
uint32 TheronTraceInstructionPC = 0;
uint32 TheronTraceInstructionPhysicalPC = 0;
uint32 TheronTraceCDSharedEventSequence = 0;
uint8 next_opcode = 0;
uint8 b1 = 0;
int X_local = 0, Y_local = 0, P_local = 0;
int CycTable[256] = {};
uint32 GetRealPC() { return TheronTraceInstructionPC; }
uint8 RdAtPC() { return next_opcode; }
void ADDCYC(int) {}
void interpreter();
void run_one(uint32 pc, uint8 opcode, int a, int flags, int status = 0x95) {
 TheronTraceInstructionPC = pc;
 TheronTraceInstructionPhysicalPC = pc;
 HuCPU.A = a;
 P_local = status;
 HuCPU.ZNFlags = static_cast<uint32>(flags);
 next_opcode = opcode;
 interpreter();
}
'''
    suffix = r'''
int main(int argc, char **argv) {
 if(argc != 3) return 2;
 for(unsigned i = 0; i < 8; ++i) HuCPU.FastPageR[i] = code_memory;
 const uint8 reader[8] = {0xCD,0x12,0x29,0xD0,0x0D,0xEE,0x20,0x29};
 for(unsigned i = 0; i < 8; ++i) code_memory[0xD334 + i] = reader[i];
 code_memory[0xD349] = 0x8D;
 code_memory[0xD34A] = 0x12;
 code_memory[0xD34B] = 0x29;
 code_memory[0xD337] = 0xD0;
 code_memory[0xD338] = 0x0D;
 code_memory[0xD339] = 0xEE;
 code_memory[0xD33A] = 0x20;
 code_memory[0xD33B] = 0x29;
 code_memory[0xD33C] = 0xAE;
 code_memory[0xD33D] = 0x20;
 code_memory[0xD33E] = 0x29;
 code_memory[0xD33F] = 0xE0;
 code_memory[0xD340] = 0x0C;
 code_memory[0xD341] = 0xB0;
 code_memory[0xD342] = 0x03;
 code_memory[0xD343] = 0x4C;
 code_memory[0xD344] = 0xBC;
 code_memory[0xD345] = 0xD3;
 code_memory[0xD346] = 0x9C;
 code_memory[0xD347] = 0x20;
 code_memory[0xD348] = 0x29;
 code_memory[0xD3BC] = 0x20;
 code_memory[0xD3BD] = 0xEC;
 code_memory[0xD3BE] = 0xD4;
 const uint8 d4ec_bytes[8] = {0xAD,0x0D,0x29,0xF0,0x0D,0xC9,0x0D,0x90};
 for(unsigned i = 0; i < 8; ++i) code_memory[0xD4EC + i] = d4ec_bytes[i];
 code_memory[0xD4F1] = 0xC9; code_memory[0xD4F2] = 0x0D;
 code_memory[0xD4F3] = 0x90; code_memory[0xD4F4] = 0x20;
 code_memory[0xD4F5] = 0xA6; code_memory[0xD4F6] = 0xDB;
 code_memory[0xD4F7] = 0xD0; code_memory[0xD4F8] = 0x1C;
 code_memory[0xD4F9] = 0xA9; code_memory[0xD4FA] = 0x00;
 code_memory[0xD4FB] = 0x8D; code_memory[0xD4FC] = 0x0D; code_memory[0xD4FD] = 0x29;
 code_memory[0xD4FE] = 0xA9; code_memory[0xD4FF] = 0x02;
 const uint8 d515_bytes[] = {
  0x0A,0xAA,0xBD,0xCE,0x77,0x85,0xC5,0xBD,0xCF,0x77,0x85,0xC6,
  0xA0,0x01,0xB1,0xC5,0x85,0xC7,0xC8,0xB1,0xC5,0xC9,0xFE,0xD0,
  0x06,0xA2,0x0C,0x44,0x56,0xA0,0x02,0x85,0xC8
 };
 for(unsigned i = 0; i < sizeof(d515_bytes); ++i) code_memory[0xD515 + i] = d515_bytes[i];
 code_memory[0xD536] = 0xAE; code_memory[0xD537] = 0x0E; code_memory[0xD538] = 0x29;
 const uint8 helper_bytes[] = {
  0xAD,0x7A,0x2E,0xC9,0xFF,0xF0,0x17,0xDD,0xA8,0xD5,0x90,0x04,
  0xCA,0xCA,0x80,0xF7,0xBD,0xA7,0xD5,0x10,0x09,0x29,0x7F,0xAC,
  0x1C,0x2E,0xD0,0x02,0xA9,0x06,0x60
 };
 for(unsigned i = 0; i < sizeof(helper_bytes); ++i) code_memory[0xD588 + i] = helper_bytes[i];
 run_one(0xD349, 0x8D, 0x10, 0);
 run_one(0xD334, 0xCD, 0x10, 0);
 run_one(0xD337, 0xD0, 0x10, std::atoi(argv[1]));
 const uint32 next_pc = static_cast<uint32>(std::strtoul(argv[2], nullptr, 0));
 run_one(next_pc, next_pc == 0xD339 ? 0xEE : 0x9C, 0x10, 0);
 if(next_pc == 0xD339) {
  run_one(0xD33C, 0xAE, 0x10, 0);
  run_one(0xD33F, 0xE0, 0x10, 0);
  const int branch_p = std::atoi(std::getenv("D334_HARNESS_THRESHOLD_P"));
  run_one(0xD341, 0xB0, 0x10, 0, branch_p);
  if((branch_p & 0x01) == 0) {
   run_one(0xD343, 0x4C, 0x10, 0);
   run_one(0xD3BC, 0x20, 0x10, 0);
   run_one(0xD4EC, 0xAD, 0x10, 1);
   const char *route = std::getenv("FIRESTAFF_THERON_CAPTURE_ID");
   if(route && std::strcmp(route, "d4ec-bcc-taken") == 0) {
    run_one(0xD4EF, 0xF0, 0x05, 1);
    run_one(0xD4F1, 0xC9, 0x05, 1, 0x10);
    run_one(0xD4F3, 0x90, 0x05, 0x10, 0x10);
    run_one(0xD515, 0x0A, 0x05, 0x10);
    run_one(0xD516, 0xAA, 0x0A, 0x10);
    run_one(0xD517, 0xBD, 0x0A, 0x10);
    run_one(0xD51A, 0x85, 0x08, 0x10);
    run_one(0xD51C, 0xBD, 0x08, 0x10);
    run_one(0xD51F, 0x85, 0x10, 0x10);
    run_one(0xD521, 0xA0, 0x10, 0x10);
    run_one(0xD523, 0xB1, 0x10, 0x10);
    run_one(0xD525, 0x85, 0x10, 0x10);
    run_one(0xD527, 0xC8, 0x10, 0x10);
    run_one(0xD528, 0xB1, 0x10, 0x10);
    run_one(0xD52A, 0xC9, 0x10, 0x10);
    run_one(0xD52C, 0xD0, 0x10, 1);
    run_one(0xD534, 0x85, 0x10, 0x10);
    run_one(0xD536, 0xAE, 0xFF, 0x10);
   } else if(route && std::strcmp(route, "d4ec-bne-taken") == 0) {
    run_one(0xD4EF, 0xF0, 0x0D, 1);
    run_one(0xD4F1, 0xC9, 0x0D, 1, 0x11);
    run_one(0xD4F3, 0x90, 0x0D, 0x11, 0x11);
    run_one(0xD4F5, 0xA6, 0x0D, 0x11);
    X_local = 1;
    run_one(0xD4F7, 0xD0, 0x0D, 1);
    run_one(0xD515, 0x0A, 0x0D, 1);
    run_one(0xD516, 0xAA, 0x0A, 1);
    run_one(0xD517, 0xBD, 0x0A, 1);
    run_one(0xD51A, 0x85, 0x08, 1);
    run_one(0xD51C, 0xBD, 0x08, 1);
    run_one(0xD51F, 0x85, 0x10, 1);
    run_one(0xD521, 0xA0, 0x10, 1);
    run_one(0xD523, 0xB1, 0x10, 1);
    run_one(0xD525, 0x85, 0x10, 1);
    run_one(0xD527, 0xC8, 0x10, 1);
    run_one(0xD528, 0xB1, 0x10, 1);
    run_one(0xD52A, 0xC9, 0x10, 1);
    run_one(0xD52C, 0xD0, 0x10, 0);
    run_one(0xD52E, 0xA2, 0x10, 0);
    run_one(0xD530, 0x44, 0x10, 0);
    run_one(0xD588, 0xAD, 0x40, 0);
    run_one(0xD58B, 0xC9, 0x40, 0);
    run_one(0xD58D, 0xF0, 0x40, 1);
    run_one(0xD58F, 0xDD, 0x40, 1);
    run_one(0xD592, 0x90, 0x40, 0, 0x10);
    run_one(0xD598, 0xBD, 0x40, 0);
    run_one(0xD59B, 0x10, 0x40, static_cast<int>(0x80000000u));
    run_one(0xD59D, 0x29, 0x80, 0);
    run_one(0xD59F, 0xAC, 0x00, 0);
    run_one(0xD5A2, 0xD0, 0x00, 1);
    run_one(0xD5A6, 0x60, 0x00, 1);
    run_one(0xD532, 0xA0, 0x00, 1);
    run_one(0xD534, 0x85, 0x00, 1);
    run_one(0xD536, 0xAE, 0xFF, 1);
   } else if(route && std::strcmp(route, "d4ec-clear-route") == 0) {
    run_one(0xD4EF, 0xF0, 0x0D, 1);
    run_one(0xD4F1, 0xC9, 0x0D, 1, 0x11);
    run_one(0xD4F3, 0x90, 0x0D, 0x11, 0x11);
    run_one(0xD4F5, 0xA6, 0x0D, 0x11);
    X_local = 0;
    run_one(0xD4F7, 0xD0, 0x0D, 0);
    run_one(0xD4F9, 0xA9, 0x0D, 0);
    run_one(0xD4FB, 0x8D, 0x00, 0);
    run_one(0xD4FE, 0xA9, 0x00, 0);
   } else {
    run_one(0xD4EF, 0xF0, 0x00, 0);
    run_one(0xD4FE, 0xA9, 0x00, 0);
   }
  } else {
   run_one(0xD346, 0x9C, 0x10, 0);
  }
 }
 return 0;
}
'''
    with temporary_directory("theron-d334-branch-") as temp:
        root = Path(temp)
        source = make_source(root, prelude=prelude, suffix=suffix)
        result = run_installer(root)
        assert result.returncode == 0, result.stderr
        check_branch_behavior(root, source)

    with temporary_directory("theron-d334-ambiguous-") as temp:
        root = Path(temp)
        source = make_source(root, duplicate_dispatch=True)
        result = run_installer(root)
        assert result.returncode != 0
        assert "unique PCE Fast opcode-fetch and dispatch anchors" in result.stderr
        assert "FIRESTAFF_THERON_PCE_FAST_D334_FOLLOW_TRACE_V4" not in source.read_text()

    with temporary_directory("theron-d334-missing-") as temp:
        root = Path(temp)
        source = root / "src/pce_fast/huc6280.cpp"
        source.parent.mkdir(parents=True)
        source.write_text("void empty() {}\n", encoding="utf-8")
        (source.parent / "huc6280_ops.inc").write_text(
            "case 0xF0: JR(!(HU_ZNFlags & 0xFF)); break;\n"
            "case 0xD0: JR((HU_ZNFlags & 0xFF)); break;\n"
            "case 0x90: JR(!(HU_P&C_FLAG)); break;\n"
            "case 0xB0: JR(HU_P&C_FLAG); break;\n"
            "case 0x10: JR(!(HU_ZNFlags & 0x80000000)); break;\n",
            encoding="utf-8",
        )
        result = run_installer(root)
        assert result.returncode != 0
        assert "unique PCE Fast opcode-fetch and dispatch anchors" in result.stderr

    build = BUILD.read_text(encoding="utf-8")
    capture = CAPTURE.read_text(encoding="utf-8")
    target_write_installer = (
        ROOT / "scripts/instrument_mednafen_theron_pce_fast_main_ram_target_write_trace.py"
    ).read_text(encoding="utf-8")
    assert build.index("instrument_mednafen_theron_pce_fast_d349_follow_trace.py") < build.index(
        "instrument_mednafen_theron_pce_fast_d334_follow_trace.py"
    )
    assert "THERON_CAPTURE_PCE_FAST_D334_FOLLOW_LIMIT" in capture
    assert "pce_fast_d334_follow_limit > 1000000" in capture
    assert "FIRESTAFF_THERON_D334_FOLLOW_TRACE=\"$d334_follow_trace\"" in capture
    assert "d334_follow_trace_sha256=%s" in capture
    assert 'd334_follow_stop_reason" == target_successor' in capture
    assert 'd334_follow_stop_reason" == threshold_taken' in capture
    assert 'd334_follow_stop_reason" == call_entry' in capture
    assert 'd334_follow_status=observer_error' in capture
    assert "FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=open" in capture
    assert "FIRESTAFF_THERON_PCE_FAST_D334_FOLLOW_TRACE_V5" in capture
    assert "d4ec_descriptor_d534_store_dispatched" in capture
    assert "direct BaseRAM target-write dispatch" in target_write_installer
    assert "0x1F0000 + (offset & 0x1FFF)" in target_write_installer
    assert 'd334_follow_stop_reason" == d4ec_branch_d4fe' in capture
    assert 'd334_follow_stop_reason" == d4ec_branch_d515' in capture
    assert '"$d349_follow_trace" "$d334_follow_trace"' in capture
    print("test_instrument_mednafen_theron_pce_fast_d334_follow_trace: PASS")


if __name__ == "__main__":
    main()
