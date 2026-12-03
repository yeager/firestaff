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
        "case 0xD0: JR((HU_ZNFlags & 0xFF)); break;\n"
        "case 0xB0: JR(HU_P&C_FLAG); break;\n",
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
        ("fallthrough-call", 0x00, 0xD339, "call_entry", "d4ec", 0x10),
        ("threshold-taken", 0x00, 0xD339, "threshold_taken", "d346", 0x95),
        ("bne-taken", 0x01, 0xD346, "target_successor", "d346", 0x10),
        ("unexpected", 0x00, 0xD346, "unexpected_successor", "d339", 0x10),
    ):
        trace = root / f"{name}.trace"
        env = os.environ.copy()
        env.update(
            {
                "FIRESTAFF_THERON_D334_FOLLOW_TRACE": str(trace),
                "FIRESTAFF_THERON_D334_FOLLOW_LIMIT": "32",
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
        if expected_status == "call_entry":
            assert "logical_pc=d33c" in output and "logical_pc=d341" in output, output
            assert "expected_successor=d343" in output and "logical_pc=d3bc" in output, output


def main() -> None:
    with temporary_directory("theron-d334-hook-") as temp:
        root = Path(temp)
        source = make_source(root)
        result = run_installer(root)
        assert result.returncode == 0, result.stderr
        installed = source.read_text(encoding="utf-8")
        assert installed.count("FIRESTAFF_THERON_PCE_FAST_D334_FOLLOW_TRACE_V2") == 1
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
        assert "status=call_entry" in installed
        assert "d334_follow_branch_fetch" in installed
        assert "FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=open" in installed
        assert "FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write" in installed
        before_repeat = source.read_bytes()
        repeated = run_installer(root)
        assert repeated.returncode == 0, repeated.stderr
        assert source.read_bytes() == before_repeat

    prelude = r'''#include <cstdint>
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
 code_memory[0xD4EC] = 0xEA;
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
   run_one(0xD4EC, 0xEA, 0x10, 0);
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
        assert "FIRESTAFF_THERON_PCE_FAST_D334_FOLLOW_TRACE_V2" not in source.read_text()

    with temporary_directory("theron-d334-missing-") as temp:
        root = Path(temp)
        source = root / "src/pce_fast/huc6280.cpp"
        source.parent.mkdir(parents=True)
        source.write_text("void empty() {}\n", encoding="utf-8")
        (source.parent / "huc6280_ops.inc").write_text(
            "case 0xD0: JR((HU_ZNFlags & 0xFF)); break;\n"
            "case 0xB0: JR(HU_P&C_FLAG); break;\n",
            encoding="utf-8",
        )
        result = run_installer(root)
        assert result.returncode != 0
        assert "unique PCE Fast opcode-fetch and dispatch anchors" in result.stderr

    build = BUILD.read_text(encoding="utf-8")
    capture = CAPTURE.read_text(encoding="utf-8")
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
    assert "FIRESTAFF_THERON_PCE_FAST_D334_FOLLOW_TRACE_V2" in capture
    assert '"$d349_follow_trace" "$d334_follow_trace"' in capture
    print("test_instrument_mednafen_theron_pce_fast_d334_follow_trace: PASS")


if __name__ == "__main__":
    main()
