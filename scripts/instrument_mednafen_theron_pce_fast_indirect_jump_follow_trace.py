#!/usr/bin/env python3
"""Install the bounded indirect-jump follow trace at source-owned anchors."""

from pathlib import Path
import sys


DECLARATION = (
    "static void TheronTraceIndirectJumpFollowArm(unsigned int target, "
    "uint32 dispatch_event);\n"
)
ARM_CALL = " TheronTraceIndirectJumpFollowArm(target, event_sequence);\n"
FETCH_CALL = "\t  TheronTraceIndirectJumpFollowFetch();\n"
FETCH_ANCHOR = "\t  b1 = RdAtPC();\n"
ARM_FUNCTION = "static void TheronTraceIndirectJump(unsigned int base, unsigned int index,\n"
FUNCTION_END = " fflush(TheronIndirectJumpTraceFile);\n}\n"


def once(text: str, old: str, new: str, label: str) -> str:
    new_count = text.count(new)
    if new_count > 1:
        raise SystemExit(f"FAIL: duplicate {label} replacement, found {new_count}")
    if new_count == 1:
        return text
    if text.count(old) != 1:
        raise SystemExit(f"FAIL: expected one {label} anchor, found {text.count(old)}")
    return text.replace(old, new, 1)


def helper_block(path: Path) -> str:
    block = path.read_text(encoding="utf-8")
    if "static void TheronTraceIndirectJumpFollowFetch(void)" not in block or "TheronTraceIndirectJumpFollowFinish" not in block:
        raise SystemExit("FAIL: incomplete follow helper block")
    return block


def main() -> None:
    if len(sys.argv) != 3:
        raise SystemExit("usage: instrument_mednafen_theron_pce_fast_indirect_jump_follow_trace.py SOURCE HELPERS")
    root = Path(sys.argv[1])
    source = root / "src/pce_fast/huc6280.cpp"
    helpers = Path(sys.argv[2])
    if not source.is_file() or not helpers.is_file():
        raise SystemExit("FAIL: source or follow helper file is unavailable")
    text = source.read_text(encoding="utf-8")

    # Keep the forward declaration next to the already-installed dispatch tracer.
    text = once(text, ARM_FUNCTION, DECLARATION + ARM_FUNCTION, "indirect-jump trace function")

    # The arm belongs to the filtered trace function, after its row is flushed.
    start = text.find(ARM_FUNCTION)
    end = text.find("\n}\n", start)
    if start < 0 or end < 0:
        raise SystemExit("FAIL: cannot locate indirect-jump trace function body")
    body = text[start:end + 3]
    if ARM_CALL not in body:
        if body.count(FUNCTION_END) != 1:
            raise SystemExit("FAIL: expected one successful indirect-jump trace flush")
        body = body.replace(FUNCTION_END, " fflush(TheronIndirectJumpTraceFile);\n" + ARM_CALL + "}\n", 1)
        text = text[:start] + body + text[end + 3:]
    elif text.count(ARM_CALL) != 1:
        raise SystemExit("FAIL: duplicate follow arm call")

    # Helpers are file-scope code at a unique macro boundary, never in an opcode macro.
    macro = "#define BMT_PREHONK(pork) HuCPU.in_block_move = IBM_##pork;\n"
    text = once(text, macro, macro + helper_block(helpers), "BMT macro")

    # Instruction PC and physical mapping are set by the preceding trace hook;
    # record the selected fetch immediately before the opcode is read.
    if FETCH_CALL not in text:
        text = once(text, FETCH_ANCHOR, FETCH_CALL + FETCH_ANCHOR, "opcode fetch")
    elif text.count(FETCH_CALL) != 1:
        raise SystemExit("FAIL: duplicate follow fetch call")
    source.write_text(text, encoding="utf-8")


if __name__ == "__main__":
    main()
