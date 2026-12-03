#!/usr/bin/env python3
"""Trace direct HuC6280 zero-page reads through the main-RAM consumer hook."""

from __future__ import annotations

import re
import sys
from pathlib import Path


MARKER = "TheronTraceDirectPageRead(unsigned int offset, uint8 value)"
HELPER = """static INLINE uint8 TheronTraceDirectPageRead(unsigned int offset, uint8 value)
{
 const uint8 page_offset = (uint8)offset;
 const uint8 mpr = HuCPU.MPR[1];
 if(mpr >= 0xF8 && mpr <= 0xFB)
 {
  const uint32 physical_address = ((uint32)mpr << 13) | page_offset;
  TheronTraceMainRAMConsumerRead(0x2000u | page_offset, physical_address, value);
 }
 return value;
}

"""


def transform(source: str) -> str:
    if MARKER in source:
        return source

    anchor = "static INLINE uint16 RdMem16(unsigned int A)"
    if source.count(anchor) != 1:
        raise ValueError("expected one RdMem16 anchor after the consumer hook")
    source = source.replace(anchor, HELPER + anchor, 1)

    macro_ranges = ("GetIND", "GetIX", "GetIY", "RMW_ZP", "RMW_ZPX",
                    "LD_ZP", "LD_ZPX", "LD_ZPY")
    for name in macro_ranges:
        start = source.find(f"#define {name}(")
        if start < 0:
            raise ValueError(f"missing direct-page macro {name}")
        next_macro = source.find("\n#define ", start + 1)
        end = len(source) if next_macro < 0 else next_macro
        block = source[start:end]
        updated, count = re.subn(
            r"HU_Page1\[([A-Za-z_][A-Za-z0-9_]*)\](?!\s*=(?!=))",
            r"TheronTraceDirectPageRead(\1, HU_Page1[\1])",
            block,
        )
        if count == 0:
            raise ValueError(f"direct-page macro {name} has no byte reads")
        source = source[:start] + updated + source[end:]

    return source


def transform_ops(source: str) -> str:
    traced_read = "HU_A = TheronTraceDirectPageRead(HU_X, HU_Page1[HU_X]); //PAGE1_R[HU_X];"
    if traced_read in source:
        return source
    anchor = "HU_A = HU_Page1[HU_X]; //PAGE1_R[HU_X];"
    if source.count(anchor) != 1:
        raise ValueError("expected one direct SET-opcode page-one read")
    return source.replace(anchor, traced_read, 1)


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit(
            "usage: instrument_mednafen_theron_pce_fast_main_ram_consumer_direct_page.py SOURCE"
        )
    source_path = Path(sys.argv[1]) / "src/pce_fast/huc6280.cpp"
    ops_path = Path(sys.argv[1]) / "src/pce_fast/huc6280_ops.inc"
    if not source_path.is_file():
        raise SystemExit("FAIL: isolated Mednafen PCE Fast source is unavailable")
    if not ops_path.is_file():
        raise SystemExit("FAIL: isolated Mednafen PCE Fast opcode source is unavailable")
    try:
        original = source_path.read_text(encoding="utf-8")
        transformed = transform(original)
        original_ops = ops_path.read_text(encoding="utf-8")
        transformed_ops = transform_ops(original_ops)
    except (OSError, ValueError) as exc:
        raise SystemExit(f"FAIL: could not instrument direct-page consumer reads: {exc}") from exc
    if transformed != original:
        source_path.write_text(transformed, encoding="utf-8")
    if transformed_ops != original_ops:
        ops_path.write_text(transformed_ops, encoding="utf-8")


if __name__ == "__main__":
    main()
