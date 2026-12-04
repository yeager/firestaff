#!/usr/bin/env python3
"""Check that the movement-context instrumenter emits the locator read site."""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory


ROOT = Path(__file__).resolve().parents[1]
INSTRUMENTER = ROOT / "scripts/instrument_mednafen_theron_pce_fast_movement_context_trace.py"

FIXTURE = r'''static INLINE uint16 RdMem16(unsigned int A);
static INLINE uint8 RdMem(unsigned int A)
{
 uint8 value = 0;
 unsigned int physical_address = 0;
 TheronTraceMainRAMConsumerRead(A, physical_address, value);
 return value;
}
static INLINE void WrMem(unsigned int A, uint8 V)
{
 unsigned int physical = 0;
 HuCPU.PCEWrite[wmpr](physical, V);
}
#define RMW_ZP(op) op; if(HuCPU.MPR[1] == 0xF8) TheronTraceDirectMainRAMWrite(EA, old, x);
#define RMW_ZPX(op) op; if(HuCPU.MPR[1] == 0xF8) TheronTraceDirectMainRAMWrite(EA, old, x);
#define ST_ZP(r) if(HuCPU.MPR[1] == 0xF8) TheronTraceDirectMainRAMWrite(EA, HU_Page1[EA], r);
#define ST_ZPX(r) if(HuCPU.MPR[1] == 0xF8) TheronTraceDirectMainRAMWrite(EA, HU_Page1[EA], r);
#define ST_ZPY(r) if(HuCPU.MPR[1] == 0xF8) TheronTraceDirectMainRAMWrite(EA, HU_Page1[EA], r);
\t  b1 = RdAtPC();
'''


def instrumented_source() -> str:
    with TemporaryDirectory(prefix="theron-locator-instrumenter-") as temp:
        root = Path(temp)
        pce_fast = root / "src/pce_fast"
        pce_fast.mkdir(parents=True)
        huc = pce_fast / "huc6280.cpp"
        huc.write_text(FIXTURE.replace("\\t  b1", "\t  b1"), encoding="utf-8")
        subprocess.run([sys.executable, str(INSTRUMENTER), str(root)], check=True)
        first = huc.read_text(encoding="utf-8")
        subprocess.run([sys.executable, str(INSTRUMENTER), str(root)], check=True)
        second = huc.read_text(encoding="utf-8")
        if first != second:
            raise AssertionError("instrumenter is not idempotent on its source anchors")
        return second


def main() -> int:
    source = instrumented_source()
    required = (
        "source=mednafen-pce-fast-theron-movement-context-v5",
        "static unsigned TheronPCEFastMapLocatorListReadCount;",
        "%s_truncated=sample_limit count=%u limit=%u",
        "%s sequence=%u event_sequence=%u frame=%u logical_address=%04x physical_address=%06x value=%02x pc=%04x pc_mpr=%02x physical_pc=%06x",
        "count = &TheronPCEFastMapLocatorListReadCount;",
        "TheronTraceInstructionPC == 0x50D2 || TheronTraceInstructionPC == 0x50D6",
        "A >= 0x6A91 && A <= 0x6B02 && HuCPU.MPR[3] == 0x74",
        "physical_address == ((0x74u << 13) | (A & 0x1FFFu))",
        "TheronPCEFastMovementContext(\"map_locator_list_read\", A, physical_address, value);",
        "const bool pose_candidate_pc = pc == 0xC5AE || pc == 0xC5DC",
        "pc == 0xA007 || pc == 0xA097",
        "pc == 0x5D5C || pc == 0x5D5F",
        "pc == 0xC160 || pc == 0x506A",
        "pc == 0x50F1 || pc == 0x59A3",
        "static unsigned pose_candidate_count[10];",
        "pose_candidate_instruction_context",
        "stack_return_candidate_pc=%04x",
        "stack_low_physical=%06x",
        "TheronPCEFastMovementInstructionContext(GetRealPC(), b1)",
    )
    missing = [needle for needle in required if needle not in source]
    if missing:
        raise AssertionError(f"instrumented source is missing required locator hook data: {missing}")
    if source.count("stack_return_candidate_pc=%04x") != 1:
        raise AssertionError("candidate return PC must be emitted once per context row")
    if source.count("pose_candidate_pc || pc == 0x4FA7") != 2:
        raise AssertionError("$4FA7 callee entry must retain bounded stack bytes and return context")
    forbidden = ("map_locator_instruction_context", "map_locator_pc", "pc == 0x6A99")
    present = [needle for needle in forbidden if needle in source]
    if present:
        raise AssertionError(f"obsolete instruction-PC observer remains: {present}")
    if source.count("TheronPCEFastMovementContext(\"map_locator_list_read\"") != 1:
        raise AssertionError("locator data-read hook must be inserted exactly once")
    print("PASS: locator read hook filter, independent quota, trace schema, and idempotence")

    with TemporaryDirectory(prefix="theron-v5-legacy-instrumenter-") as temp:
        root = Path(temp)
        pce_fast = root / "src/pce_fast"
        pce_fast.mkdir(parents=True)
        huc = pce_fast / "huc6280.cpp"
        huc.write_text(FIXTURE.replace("\\t  b1", "\t  b1"), encoding="utf-8")
        subprocess.run([sys.executable, str(INSTRUMENTER), str(root)], check=True)
        legacy = huc.read_text(encoding="utf-8")
        legacy = legacy.replace(
            "if(pose_candidate_pc || pc == 0x4FA7)", "if(pose_candidate_pc)"
        )
        legacy = legacy.replace(
            'stack_high_physical=%06x stack_high=%02x\",',
            'stack_high_physical=%06x stack_high=%02x stack_return_candidate_pc=%04x\",',
            1,
        ).replace(
            "stack_high_physical,\n          stack_return_high);",
            "stack_high_physical,\n          stack_return_high, stack_return_candidate_pc);",
            1,
        )
        huc.write_text(legacy, encoding="utf-8")
        subprocess.run([sys.executable, str(INSTRUMENTER), str(root)], check=True)
        repaired = huc.read_text(encoding="utf-8")
        if repaired.count("pose_candidate_pc || pc == 0x4FA7") != 2:
            raise AssertionError("legacy V5 hook was not upgraded to capture the $4FA7 stack")
        if "stack_return_candidate_pc=%04x" not in repaired:
            raise AssertionError("legacy V5 repair removed the sole return-candidate field")
        if "stack_high=%02x stack_return_candidate_pc=%04x" in repaired:
            raise AssertionError("legacy V5 repair left the duplicated return-candidate field")
    print("PASS: legacy V5 duplicate return-candidate field is repaired")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
