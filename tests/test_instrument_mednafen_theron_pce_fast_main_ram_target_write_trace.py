#!/usr/bin/env python3
"""Exercise the authentic-source target-write installer anchors."""

from pathlib import Path
import subprocess
import sys
import tempfile


ROOT = Path(__file__).resolve().parents[1]
INSTALLER = ROOT / "scripts/instrument_mednafen_theron_pce_fast_main_ram_target_write_trace.py"
PATCH = ROOT / "scripts/mednafen_1.32.1_theron_pce_fast_main_ram_target_write_trace.patch"


def main() -> None:
    with tempfile.TemporaryDirectory(
        prefix="theron-target-write-installer.", dir=ROOT / ".codex-scratch"
    ) as temporary:
        source_root = Path(temporary)
        huc = source_root / "src/pce_fast/huc6280.cpp"
        pce = source_root / "src/pce_fast/pce.cpp"
        huc.parent.mkdir(parents=True)
        huc.write_text(
            "static INLINE void WrMem(unsigned int A, uint8 V)\n"
            "{\n"
            " HuCPU.PCEWrite[wmpr](physical, V);\n"
            "}\n",
            encoding="utf-8",
        )
        pce.write_text(
            "#include <stdlib.h>\n"
            "#include <stdlib.h>\n"
            "static void TheronTraceA1B7BMTWrite(uint32 physical_destination,\n"
            "                                    size_t backing_offset,\n"
            "                                    uint8 old_value, uint8 written_value);\n"
            "void TheronTraceDirectMainRAMWrite(uint32 offset, uint8 old_value, uint8 value)\n"
            "{\n"
            " TheronTracePointerCandidateRAMWrite(offset, old_value, value);\n"
            "}\n",
            encoding="utf-8",
        )

        for _ in range(2):
            result = subprocess.run(
                [sys.executable, str(INSTALLER), str(source_root), str(PATCH)],
                check=False,
                capture_output=True,
                text=True,
            )
            if result.returncode:
                raise SystemExit(result.stderr or result.stdout)

        rewritten = pce.read_text(encoding="utf-8")
        assert rewritten.count("#include <stdlib.h>") == 2
        assert rewritten.count("#include <string.h>") == 1
        assert rewritten.count("\nvoid TheronTracePCEFastMainRAMTargetWrite(") == 1
        assert rewritten.count("TheronTracePCEFastMainRAMTargetWrite(offset & 0x1FFF,") == 1
        assert huc.read_text(encoding="utf-8").count(
            "extern void TheronTracePCEFastMainRAMTargetWrite("
        ) == 1
        print("test_instrument_mednafen_theron_pce_fast_main_ram_target_write_trace: PASS")


if __name__ == "__main__":
    main()
