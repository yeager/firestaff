#!/usr/bin/env python3
"""Check the source-anchored, D349-armed D334 consumer observer."""

from pathlib import Path
import subprocess
import sys
import tempfile


ROOT = Path(__file__).resolve().parents[1]
INSTALLER = ROOT / "scripts/instrument_mednafen_theron_pce_fast_d334_follow_trace.py"
BUILD = ROOT / "scripts/build_mednafen_theron_irq2_trace.sh"
CAPTURE = ROOT / "scripts/capture_theron_mednafen_live_trace.sh"


def run_installer(root: Path) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [sys.executable, str(INSTALLER), str(root)],
        check=False,
        capture_output=True,
        text=True,
    )


def make_source(root: Path, *, duplicate_dispatch: bool = False) -> Path:
    source = root / "src/pce_fast/huc6280.cpp"
    source.parent.mkdir(parents=True)
    dispatch = "\t  ADDCYC(CycTable[b1]);\n"
    source.write_text(
        "extern uint32 TheronTraceCDSharedEventSequence;\n"
        "void interpreter() {\n"
        "  TheronTraceInstructionPC = GetRealPC();\n"
        "\t  b1 = RdAtPC();\n"
        + dispatch
        + (dispatch if duplicate_dispatch else "")
        + "}\n",
        encoding="utf-8",
    )
    return source


def main() -> None:
    with tempfile.TemporaryDirectory(prefix="theron-d334-hook-") as temp:
        root = Path(temp)
        source = make_source(root)
        result = run_installer(root)
        assert result.returncode == 0, result.stderr
        installed = source.read_text(encoding="utf-8")
        assert installed.count("FIRESTAFF_THERON_PCE_FAST_D334_FOLLOW_TRACE_V1") == 1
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
        assert "expected_successor = (P_local & 0x02) ? 0xD339 : 0xD346" in installed
        assert "TheronTraceInstructionPC == expected_successor" in installed
        assert "status=target_successor" in installed
        assert "status=instruction_limit" in installed
        assert "status=unexpected_successor" in installed
        assert "d334_follow_branch_fetch" in installed
        assert "FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=open" in installed
        assert "FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write" in installed
        before_repeat = source.read_bytes()
        repeated = run_installer(root)
        assert repeated.returncode == 0, repeated.stderr
        assert source.read_bytes() == before_repeat

    with tempfile.TemporaryDirectory(prefix="theron-d334-ambiguous-") as temp:
        root = Path(temp)
        source = make_source(root, duplicate_dispatch=True)
        result = run_installer(root)
        assert result.returncode != 0
        assert "unique PCE Fast opcode-fetch and dispatch anchors" in result.stderr
        assert "FIRESTAFF_THERON_PCE_FAST_D334_FOLLOW_TRACE_V1" not in source.read_text()

    with tempfile.TemporaryDirectory(prefix="theron-d334-missing-") as temp:
        root = Path(temp)
        source = root / "src/pce_fast/huc6280.cpp"
        source.parent.mkdir(parents=True)
        source.write_text("void empty() {}\n", encoding="utf-8")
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
    assert 'd334_follow_status=observer_error' in capture
    assert "FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=open" in capture
    assert "FIRESTAFF_THERON_PCE_FAST_D334_FOLLOW_TRACE_V1" in capture
    assert '"$d349_follow_trace" "$d334_follow_trace"' in capture
    print("test_instrument_mednafen_theron_pce_fast_d334_follow_trace: PASS")


if __name__ == "__main__":
    main()
