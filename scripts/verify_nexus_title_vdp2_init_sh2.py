#!/usr/bin/env python3
"""Execute the retail VDP2 initialization on a bounded SH-4 user emulator.

This diagnostic runs original SH-2 instructions compatible with SH-4. It does
not emulate a Saturn or establish title rendering parity. Supply private data
locally. All generated files are removed from the supplied scratch directory.
"""

import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
import tempfile

DM_HASH = "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"
RAM_HASH = "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39"
PROFILE_HASH = "b0e2f8910f5f66d90988dbe7983b83e896b89f6d3609eda8a460c2e193f8988c"
BANKS = ((0, 0x95278, 4), (0x0e, 0x95286, 0xd2),
         (0xe0, 0x96164, 0x1e), (0x100, 0x96182, 0x20))

# The original memory initializer needs a live stack. The two asset/sync
# calls are replaced by RTS/NOP, and the VBlank wait by NOP. The mapped
# hardware region is ordinary memory. No game media is embedded here.
ASSEMBLY = """
.section .text
.global _start
_start:
    mov.l stack_top,r15
    mov.l skip_sync,r1
    mov.l return_pair,r0
    mov.l r0,@r1
    mov.l skip_load,r1
    mov.l return_pair,r0
    mov.l r0,@r1
    mov.l memory_init,r1
    mov.l low_base,r4
    mov.l low_size,r5
    mov.l high_base,r6
    mov.l high_size,r7
    jsr @r1
    nop
    mov.l vblank_wait,r1
    mov #9,r0
    mov.w r0,@r1
    mov.l init_vdp2,r1
    jsr @r1
    nop
    mov.l enable_vdp2,r1
    mov #3,r4
    jsr @r1
    nop
    mov.l clear_palette,r1
    mov #0,r4
    mov #0,r5
    mov #0,r6
    jsr @r1
    nop
    mov.l clear_palette,r1
    mov #1,r4
    mov #0,r5
    mov #0,r6
    jsr @r1
    nop
    mov.l clear_palette,r1
    mov #2,r4
    mov #0,r5
    mov #0,r6
    jsr @r1
    nop
    mov.l clear_palette,r1
    mov #3,r4
    mov #0,r5
    mov #0,r6
    jsr @r1
    nop
    mov.l display_vdp2,r1
    mov #3,r4
    jsr @r1
    nop
    mov #4,r3
    mov #1,r4
    mov.l ram_base,r5
    mov.l ram_size,r6
    trapa #0x13
    mov #1,r3
    mov #0,r4
    trapa #0x11
    .align 2
stack_top: .long 0x060ff000
skip_sync: .long 0x06024084
skip_load: .long 0x060284ec
return_pair: .long 0x000b0009
memory_init: .long 0x060281c2
low_base: .long 0x00200000
low_size: .long 0x48000
high_base: .long 0x00280000
high_size: .long 0x28000
vblank_wait: .long 0x06086f64
init_vdp2: .long 0x06037bd8
enable_vdp2: .long 0x060388a0
clear_palette: .long 0x06038a24
display_vdp2: .long 0x06038848
ram_base: .long 0x06000000
ram_size: .long 0x00100000
normal_enable: .long 0x06038848
normal_disable: .long 0x060388a0
format_character: .long 0x060952a0
format_pattern: .long 0x060952a8
format_plane: .long 0x060952b2
format_config: .long 0x06080af8
format_seed: .word 0x5aa5
pattern_seed: .word 0x2afe
    .align 2
zoom_div_addr: .long 0x060873c4
zoom_patch0: .long 0xd001402b
zoom_patch1: .long 0x00090009
zoom_target: .long zoom_div_stub
zoom_entry: .long 0x06038b30
zoom_scale: .long 0x06040384
zoom_x: .long 0x060952f0
zoom_y: .long 0x060952f4
zoom_control: .long 0x06095310
zoom_div_stub:
    mov.l zoom_one,r0
    cmp/eq r0,r4
    bf zoom_invalid
    mov.l zoom_expected,r0
    cmp/eq r0,r5
    bf zoom_invalid
    mov.l zoom_quotient,r0
    rts
    nop
zoom_invalid:
    mov #0,r0
    rts
    nop
    .align 2
zoom_one: .long 0x00010000
zoom_expected: .long 0x00018200
zoom_quotient: .long @ZOOM_QUOTIENT@
.section .ram,"awx"
.space 0x10000
.incbin "dm.bin"
.space 0x100000-0x10000-555144
.section .hardware,"aw",@nobits
.space 0x400000
.section .work,"aw",@nobits
.space 0x100000
"""
LINKER = """
ENTRY(_start)
PHDRS { code PT_LOAD FLAGS(5); work PT_LOAD FLAGS(6);
        ram PT_LOAD FLAGS(7); hw PT_LOAD FLAGS(6); }
SECTIONS {
 . = 0x00200000; .work (NOLOAD) : { *(.work) } :work
 . = 0x00400000; .text : { *(.text) } :code
 . = 0x06000000; .ram : { *(.ram) } :ram
 . = 0x25c00000; .hardware (NOLOAD) : { *(.hardware) } :hw
 /DISCARD/ : { *(.note*) *(.comment*) }
}
"""


def digest(data):
    return hashlib.sha256(data).hexdigest()


def profile(ram):
    if len(ram) != 0x100000:
        raise ValueError("Expected exactly 1 MiB of work RAM")
    result = bytearray(0x120)
    for register, offset, size in BANKS:
        result[register:register + size] = ram[offset:offset + size]
    return bytes(result)


def display_control_harness(scale, unit_zoom=False):
    """Capture each original display-control call after initial setup."""
    write = """    mov #4,r3
    mov #1,r4
    mov.l ram_base,r5
    mov.l ram_size,r6
    trapa #0x13
"""
    calls = ""
    for operation in ("normal_disable", "normal_enable"):
        for layer in range(4):
            calls += f"    mov.l {operation},r1\n    mov #{layer},r4\n    jsr @r1\n    nop\n"
            calls += write
    # Force the three target words away from their initialized values so
    # the original formatter's writes can be observed independently.
    for field in ("format_character", "format_pattern", "format_plane"):
        calls += f"    mov.l {field},r1\n    mov.w format_seed,r0\n    mov.w r0,@r1\n"
    calls += "    mov.l normal_enable,r1\n    mov #0,r4\n    jsr @r1\n    nop\n" + write
    # Exercise nonzero format fields in the original routine. These inputs
    # are diagnostic mutations of the real initialized configuration.
    calls += "    mov.l format_config,r1\n"
    for offset, value in ((1, 0), (2, 1), (3, 3), (4, 3), (5, 7), (6, 0), (8, 1)):
        calls += f"    mov #{value},r0\n    mov.b r0,@({offset},r1)\n"
    calls += "    mov.w pattern_seed,r0\n    mov.w r0,@(10,r1)\n"
    for field in ("format_character", "format_pattern", "format_plane"):
        calls += f"    mov.l {field},r1\n    mov.w format_seed,r0\n    mov.w r0,@r1\n"
    calls += "    mov.l normal_enable,r1\n    mov #0,r4\n    jsr @r1\n    nop\n" + write
    # Saturn's on-chip division unit is unavailable in Linux user mode.
    # Replace its helper with a checked implementation of this one quotient.
    calls += """    mov.l zoom_div_addr,r1
    mov.l zoom_patch0,r0
    mov.l r0,@r1
    add #4,r1
    mov.l zoom_patch1,r0
    mov.l r0,@r1
    add #4,r1
    mov.l zoom_target,r0
    mov.l r0,@r1
"""
    for field in ("zoom_x", "zoom_y", "zoom_control"):
        calls += f"    mov.l {field},r1\n    mov.w format_seed,r0\n    mov.w r0,@r1\n"
        if field != "zoom_control":
            calls += "    add #2,r1\n    mov.w r0,@r1\n"
    calls += """    mov.l zoom_entry,r1
    mov #0,r4
    mov.l zoom_scale,r5
    mov.l @r5,r5
    mov r5,r6
    jsr @r1
    nop
""" + write
    assembly = ASSEMBLY.replace(write, write + calls, 1)
    if unit_zoom:
        assembly = assembly.replace("    mov.l @r5,r5\n    mov r5,r6",
                                    "    mov.l zoom_unit,r5\n    mov r5,r6")
        assembly = assembly.replace("zoom_expected: .long 0x00018200",
                                    "zoom_expected: .long 0x00010000\nzoom_unit: .long 0x00010000")
    return assembly.replace("@ZOOM_QUOTIENT@", hex((1 << 32) // scale))


def verify_display_controls(output, zoom_scale=0x18200):
    """Check BGON and priority effects against executed retail instructions."""
    size = 0x100000
    if len(output) != size * 12:
        raise ValueError("Unexpected SH execution output size")
    previous = profile(output[:size])
    if digest(previous) != PROFILE_HASH:
        raise ValueError("Original initialization register profile differs")
    for step in range(8):
        layer = step % 4
        enabled = step >= 4
        ram = output[step * size:(step + 1) * size]
        priority_offset = 0x4b94c + layer * 4
        priority = int.from_bytes(ram[priority_offset:priority_offset + 4], "big")
        if priority > 7:
            raise ValueError("Invalid retail normal-background priority")
        expected = bytearray(previous)
        if enabled:
            expected[0x21] |= 1 << layer
        else:
            expected[0x21] &= ~(1 << layer)
        offset = 0xf8 + (layer ^ 1)
        expected[offset] = (expected[offset] & 0xf0) | (priority if enabled else 0)
        current = profile(output[(step + 1) * size:(step + 2) * size])
        if current != expected:
            raise ValueError(f"Original display-control projection differs at step {step}")
        previous = current
    for index in (9, 10):
        verify_nbg0_format(output[index * size:(index + 1) * size])
    expected = bytearray(profile(output[10 * size:11 * size]))
    inverse = (1 << 32) // zoom_scale
    expected[0x78:0x80] = inverse.to_bytes(4, "big") * 2
    expected[0x98:0x9a] = bytes.fromhex("5aa4")
    if profile(output[11 * size:12 * size]) != expected:
        raise ValueError("Original title NBG0 zoom projection differs")
    return profile(output[:size])


def verify_nbg0_format(ram):
    """Compare the original formatter with its projected fields."""
    current = profile(ram)
    config = ram[0x80af8:0x80b04]
    character = ((0x5aa5 & 0xff80) | (config[1] & 1) |
                 ((config[6] & 1) << 1) | ((config[4] & 3) << 2) |
                 ((config[5] & 7) << 4))
    pattern = ((int.from_bytes(config[10:12], "big") & 0x3fff) |
               ((config[2] & 1) << 15) | ((config[8] & 1) << 14))
    plane = (0x5aa5 & 0xfffc) | (config[3] & 3)
    for offset, expected in ((0x28, character), (0x30, pattern), (0x3a, plane)):
        if int.from_bytes(current[offset:offset + 2], "big") != expected:
            raise ValueError(f"Original NBG0 format differs at {offset:02x}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-sh4eb")
    parser.add_argument("--assembler", default="sh4-linux-gnu-as")
    parser.add_argument("--linker", default="sh4-linux-gnu-ld")
    parser.add_argument("--compare-ram", type=Path)
    parser.add_argument("--unit-zoom", action="store_true", help="Exercise the state-three unit zoom call")
    args = parser.parse_args()
    dm = args.dm.resolve(strict=True)
    dm_bytes = dm.read_bytes()
    if len(dm_bytes) != 555144 or digest(dm_bytes) != DM_HASH:
        raise ValueError("Retail DM.BIN identity mismatch")
    scale = int.from_bytes(dm_bytes[0x30384:0x30388], "big")
    if scale != 0x18200:
        raise ValueError("Unexpected title zoom scale")
    comparison = None
    if args.compare_ram:
        ram = args.compare_ram.read_bytes()
        if digest(ram) != RAM_HASH:
            raise ValueError("Title work RAM identity mismatch")
        comparison = profile(ram)
    tools = []
    for command in (args.qemu, args.assembler, args.linker):
        executable = shutil.which(command)
        if not executable:
            raise FileNotFoundError(command)
        tools.append(str(Path(executable).resolve()))
    with tempfile.TemporaryDirectory(prefix="nexus-vdp2-", dir=args.scratch) as directory:
        work = Path(directory)
        (work / "dm.bin").symlink_to(dm)
        (work / "harness.s").write_text(display_control_harness(0x10000 if args.unit_zoom else scale, args.unit_zoom))
        (work / "link.ld").write_text(LINKER)
        subprocess.run([tools[1], "-big", "-o", "harness.o", "harness.s"],
                       cwd=work, check=True, timeout=30)
        subprocess.run([tools[2], "-EB", "-T", "link.ld", "-o", "harness", "harness.o"],
                       cwd=work, check=True, timeout=30)
        run = subprocess.run([tools[0], "./harness"], cwd=work, capture_output=True,
                             check=True, timeout=15)
    actual = verify_display_controls(run.stdout, 0x10000 if args.unit_zoom else scale)
    print("PASS: original VDP2 initialization profile", digest(actual))
    print("PASS: eight original normal-background display-control transitions")
    print("PASS: original NBG0 format restores CHCTLA, PNCN0 and PLSZ fields")
    print("PASS: original title zoom stores the reciprocal in both NBG0 axes")
    if comparison is not None:
        differences = [(offset, actual[offset:offset + 2], comparison[offset:offset + 2])
                       for register, _, size in BANKS
                       for offset in range(register, register + size, 2)
                       if actual[offset:offset + 2] != comparison[offset:offset + 2]]
        for offset, initial, captured in differences:
            print(f"{offset:03x}: init={initial.hex()} title={captured.hex()}")
        print(f"{len(differences)} differing transferred words; later title setup remains required")
    print("Hardware timing, title resource loading and historical execution are unverified.")


if __name__ == "__main__":
    main()
