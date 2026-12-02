#!/usr/bin/env python3
"""Check installation boundaries for the BIOS exchange operand hook."""

from __future__ import annotations

import importlib.util
import os
import shlex
import shutil
import subprocess
import tempfile
from pathlib import Path


SCRIPT = Path(__file__).parents[1] / "scripts/instrument_mednafen_theron_syscard_exchange_operands.py"
SPEC = importlib.util.spec_from_file_location("exchange_operands", SCRIPT)
if SPEC is None or SPEC.loader is None:
    raise SystemExit("FAIL: could not import exchange operand instrumenter")
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)
HARNESS = """#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
using uint8 = unsigned char;
using uint16 = unsigned short;
using uint32 = unsigned int;
struct FakeCPU { uintptr_t FastPageR[8]; uint8 MPR[8]; uint8 S; } HuCPU = {};
uint16 TheronTraceInstructionPC = 0xE1C2;
uint32 TheronTraceCDSharedEventSequence = 0;
uint8 A = 0;
uint8 Y = 0xFF;
uint8 page1[8192] = {};
#define HU_A A
#define HU_Y Y
#define HU_Page1 page1
void TheronPCEFastDratorMenuRouteStep(uint16) {}
void step() {
""" + MODULE.TRACE_BLOCK + """
 TheronPCEFastDratorMenuRouteStep(TheronTraceInstructionPC);
}
int main() { step(); return 0; }
"""


def main() -> None:
    with tempfile.TemporaryDirectory(prefix="theron-syscard-exchange-") as temporary:
        root = Path(temporary)
        source = root / "src/pce_fast/huc6280.cpp"
        source.parent.mkdir(parents=True)
        source.write_text(
            "void Run() {\n"
            " TheronPCEFastDratorMenuRouteStep(TheronTraceInstructionPC);\n"
            "}\n",
            encoding="utf-8",
        )
        MODULE.main.__globals__["sys"].argv = [str(SCRIPT), str(root)]
        MODULE.main()
        changed = source.read_text(encoding="utf-8")
        for token in (
            "FIRESTAFF_THERON_SYSTEM_CARD_EXCHANGE_OPERAND_TRACE",
            "TheronTraceInstructionPC == 0xE1C2",
            "TheronTraceInstructionPC == 0xE1E8",
            "left_pointer_bytes",
            "right_pointer_bytes",
            "source=mednafen-pce-fast-theron-syscard-exchange-operands-v2",
            "logical = pointer;",
            "remaining=%04x",
            "HuCPU.FastPageR[slot]",
            "exchange_operand_truncated cap=8192",
        ):
            if token not in changed:
                raise SystemExit(f"FAIL: installed hook is missing {token}")
        if "logical = (uint16)(pointer + scan_y);" in changed:
            raise SystemExit("FAIL: $E1E8 operand address must not add Y to its zero-page pointer")
        if changed.count("FIRESTAFF_THERON_SYSTEM_CARD_EXCHANGE_OPERAND_TRACE") != 1:
            raise SystemExit("FAIL: hook installed more than once")
        compiler = shlex.split(os.environ.get("CXX", "c++"))
        if compiler and shutil.which(compiler[0]):
            harness = root / "instrumenter-harness.cpp"
            harness.write_text(HARNESS, encoding="utf-8")
            result = subprocess.run(
                [*compiler, "-std=c++11", "-Werror", "-fsyntax-only", str(harness)],
                capture_output=True, text=True,
            )
            if result.returncode:
                raise SystemExit(f"FAIL: injected C++ did not compile: {result.stderr}")
        print("PASS: bounded E1C2/E1E8 exchange operand hook installs once")


if __name__ == "__main__":
    main()
