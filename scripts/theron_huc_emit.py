"""Shared static C emission for bounded HuC6280 stack instructions."""


def emit_stack(op, pc, operand, allowed_target, low="lo", high="hi"):
    """Return C statements and cycles, or None for an unsupported opcode."""
    if op in (0x48, 0xda):
        reg = "a" if op == 0x48 else "x"
        return [
            f"if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),c.{reg})) return false;",
            "--c.sp;",
        ], 3
    if op == 0x20:
        if operand != allowed_target:
            raise ValueError("unexpected external call")
        raw = pc + 2
        return [
            f"if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),0x{raw>>8:02x}u)) return false;",
            "--c.sp;",
            f"if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),0x{raw&255:02x}u)) return false;",
            "--c.sp;",
            f"c.pc=0x{operand:04x}u;",
        ], 7
    if op == 0x60:
        return [
            "++c.sp;",
            f"if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c.sp),&{low})) return false;",
            "++c.sp;",
            f"if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c.sp),&{high})) return false;",
            f"c.pc=(uint16_t)(({low}|((unsigned){high}<<8))+1u);",
        ], 7
    return None
