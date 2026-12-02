#!/usr/bin/env python3
"""Check selected System Card branch hooks and compile their helper fixture."""

from __future__ import annotations

import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tempfile


REPO = Path(__file__).resolve().parents[1]
INSTRUMENTER = REPO / "scripts/instrument_mednafen_theron_syscard_branch_successor.py"
ANCHOR = "#define BMT_PREHONK(pork) HuCPU.in_block_move = IBM_##pork;\n"
OPS = """case 0x90: JR(!(HU_P&C_FLAG)); break;
case 0xB0: JR(HU_P&C_FLAG); break;
#ifdef HUC6280_LAZY_FLAGS
case 0xD0: JR((HU_ZNFlags & 0xFF)); break;
#else
case 0xD0: JR(!(HU_P&Z_FLAG)); break;
#endif
"""


def main() -> None:
    build = REPO / "build"
    build.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="theron-branch-successor-", dir=build) as name:
        root = Path(name)
        source = root / "src/pce_fast/huc6280.cpp"
        ops = root / "src/pce_fast/huc6280_ops.inc"
        source.parent.mkdir(parents=True)
        source.write_text(ANCHOR, encoding="utf-8")
        ops.write_text(OPS, encoding="utf-8")
        result = subprocess.run(
            [sys.executable, str(INSTRUMENTER), name], capture_output=True, text=True
        )
        assert result.returncode == 0, result.stderr
        source_text = source.read_text(encoding="utf-8")
        ops_text = ops.read_text(encoding="utf-8")
        assert source_text.count("FIRESTAFF_THERON_SYSTEM_CARD_BRANCH_SUCCESSOR_TRACE") == 1
        assert ops_text.count("TheronTraceSystemCardBranchSuccessor(branch_pc") == 4
        assert "targets=e11d,e166,e16b,e1c4,e1ea" in source_text
        assert "TheronSystemCardBranchSuccessorTraceRows >= 8192" in source_text

        compiler = shlex.split(os.environ.get("CXX", "c++"))
        if compiler and shutil.which(compiler[0]):
            helper = source_text[:source_text.index(ANCHOR)]
            harness = r'''#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
using uint8 = unsigned char;
using uint16 = unsigned short;
using uint32 = unsigned int;
struct FakeCPU { uint8 MPR[8]; } HuCPU = {};
uint16 TheronTraceInstructionPC = 0xE11D;
uint32 TheronTraceInstructionPhysicalPC = 0x00011D;
uint32 TheronTraceCDSharedEventSequence = 0;
uint32 HU_P = 0;
uint32 HU_ZNFlags = 0;
int FakePC = 0xE11D;
#define C_FLAG 1
#define Z_FLAG 2
#define ADDCYC(x) ((void)(x))
#define RdAtPC() 0
#define IncPC() (++FakePC)
#define GetRealPC() FakePC
#define JR(cond) { if(cond) { int32_t disp = 1 + (int8_t)RdAtPC(); ADDCYC(2); FakePC += disp; } else IncPC(); }
''' + helper + r'''
void branch(bool lazy) {
 switch(lazy ? 0x90 : 0xD0) {
''' + ops_text + r'''
 }
}
int main() { branch(false); return 0; }
'''
            path = root / "harness.cpp"
            path.write_text(harness, encoding="utf-8")
            result = subprocess.run(
                [*compiler, "-std=c++11", "-Werror", "-fsyntax-only", str(path)],
                capture_output=True,
                text=True,
            )
            assert result.returncode == 0, result.stderr
        result = subprocess.run(
            [sys.executable, str(INSTRUMENTER), name], capture_output=True, text=True
        )
        assert result.returncode != 0 and "already instrumented" in result.stderr
    print("test_instrument_mednafen_theron_syscard_branch_successor: PASS")


if __name__ == "__main__":
    main()
