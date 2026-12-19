#!/usr/bin/env python3
"""Verify the bounded Ymir title-camera write witness and optional work RAM."""

import argparse
import csv
import hashlib
import io
from pathlib import Path

TRACE_HASH = "4e7071f0a0ea715fd5d6b8b1e160fb7d2cff00525f68166f308b347b9a22f94b"
RAM_HASH = "a4babded82f6118458c7c6bfb66e8f8c2c9fbfe3572aba4106f557923e46c4e9"
POSE_RAM_HASH = "8e4c342f7935741d975961142c2459592d12f062b5160d29a394c4f3bd96d9b1"
POSE_READ_HASH = "c3701edac22a58c205068a68746e6b6f8dc3f89b1d592d32371e93b4142b64b3"
POINTER_TRACE_HASH = "b5f803364d6b35d3e217ff38fb7a06b45e5c394b1050a795083f7d86709eb4bc"
POINTER_RAM_HASH = "523f222550b1f25d079147a36b93c4077645b05231fd8b67a53d0ccadcb798d8"
ANGLE_RAM_HASH = "36df500744412359105c65262da362fd37fa7f7fa053e924a720fcc5ae17bbd4"
ANGLE_WRITE_HASH = "403bb3a05306c4689e1fcae256600007caa5dc677f67ba34aeaaeef9e148b9e3"
ANGLE_READ_HASH = "97e5426710ccea4b860d37b1b8674aefbfe0a0aa2023d434cc4b0bb36002c9bc"
ANGLE_MODE_HASH = "d0b2b4cb7b19642406c331f529659359aea6d95448fc4813d4c8cb8847276360"
ANGLE_MODE_RAM_HASH = "e457ac2f08d2769e4887a0712036a3368693248c085acd3de8fd1f5e4ea6ae49"
WRITES = (
    (0x060892e2, 0x0609709c, 4), (0x06089324, 0x06097088, 4),
    (0x06089328, 0x0609708c, 4), (0x0608932e, 0x06097090, 4),
    (0x0608938a, 0x06097094, 2), (0x0608938e, 0x06097096, 2),
    (0x06089392, 0x06097098, 2), (0x06089398, 0x0609709a, 2),
)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--evidence", type=Path, default=Path(__file__).resolve().parents[1] /
                        "parity-evidence/verification/nexus_title_camera_pose_ymir_20261219")
    parser.add_argument("--work-ram", type=Path)
    parser.add_argument("--pose-work-ram", type=Path)
    parser.add_argument("--pointer-work-ram", type=Path)
    parser.add_argument("--angle-work-ram", type=Path)
    parser.add_argument("--mode-work-ram", type=Path)
    parser.add_argument("--entry-work-ram", type=Path)
    parser.add_argument("--writer-work-ram", type=Path)
    args = parser.parse_args()
    receipt = dict(line.split("=", 1) for line in
                   (args.evidence / "sh2-memory-write-trace-bundle.txt").read_text().splitlines())
    require(receipt["format"] == "ymir-sh2-memory-write-trace-bundle-v2" and
            receipt["trace_file_complete"] == receipt["bundle_complete"] == "1" and
            receipt["master_dropped"] == receipt["slave_dropped"] == "0" and
            receipt["address_begin"] == "0x609707c" and
            receipt["address_end_exclusive"] == "0x60970a0" and
            receipt["sh2_ram_write_frame_begin"] == "8030" and
            receipt["sh2_ram_write_frame_end_exclusive"] == "8045", "Invalid receipt")
    data = (args.evidence / "sh2-memory-write-trace.csv").read_bytes()
    require(hashlib.sha256(data).hexdigest() == TRACE_HASH, "Trace identity mismatch")
    rows = list(csv.DictReader(io.StringIO(data.decode("ascii"))))
    require(len(rows) == int(receipt["trace_rows"]) == int(receipt["cpu_rows"]) == 64,
            "Unexpected row count")
    ram = None
    if args.work_ram:
        ram = args.work_ram.read_bytes()
        require(len(ram) == 0x100000 and hashlib.sha256(ram).hexdigest() == RAM_HASH,
                "Work RAM identity mismatch")
    for frame in range(8030, 8038):
        for row, (pc, address, width) in zip(rows[(frame-8030)*8:(frame-8029)*8], WRITES):
            require(row["sh2"] == "master" and row["origin"] == "cpu" and
                    int(row["vdp1_frame"]) == frame and
                    int(row["instruction_pc"], 0) == pc and
                    int(row["caller_target"], 0) == 0x060892ce and
                    int(row["caller_return_address"], 0) == 0x06010d48 and
                    int(row["address"], 0) == address and int(row["width"]) == width,
                    "Unexpected camera write")
            value = int(row["value"], 0)
            if ram is not None:
                offset = address - 0x06000000
                require(value == int.from_bytes(ram[offset:offset+width], "big"),
                        "Camera write differs from captured RAM")
    read_receipt = dict(line.split("=", 1) for line in
                        (args.evidence / "sh2-pose-read-source-bundle.txt").read_text().splitlines())
    require(read_receipt["bundle_complete"] == read_receipt["register_snapshot_file_complete"] ==
            read_receipt["trace_file_complete"] == "1" and
            read_receipt["master_dropped"] == read_receipt["slave_dropped"] == "0" and
            read_receipt["instruction_pc"] == "0x6010d20" and
            read_receipt["register_snapshot_rows"] == "1145", "Invalid read receipt")
    excerpt = (args.evidence / "sh2-pose-read-registers-excerpt.csv").read_bytes()
    require(hashlib.sha256(excerpt).hexdigest() == POSE_READ_HASH, "Read excerpt identity mismatch")
    reads = list(csv.DictReader(io.StringIO(excerpt.decode("ascii"))))
    require(len(reads) == 8, "Unexpected read excerpt size")
    pose_ram = None
    if args.pose_work_ram:
        pose_ram = args.pose_work_ram.read_bytes()
        require(len(pose_ram) == 0x100000 and hashlib.sha256(pose_ram).hexdigest() == POSE_RAM_HASH,
                "Pose work RAM identity mismatch")
    def ram_word(address, width):
        offset = address - 0x06000000
        require(0 <= offset <= len(pose_ram)-width, "Invalid RAM address")
        return int.from_bytes(pose_ram[offset:offset+width], "big")
    for frame, read in enumerate(reads, 8030):
        source, pose = int(read["r8"], 0), int(read["r3"], 0)
        require(read["sh2"] == "master" and read["origin"] == "cpu" and
                read["registers_available"] == "1" and int(read["vdp1_frame"]) == frame and
                int(read["pc"], 0) == 0x06010d20 and int(read["width"]) == 2 and
                int(read["address"], 0) == source + 6, "Unexpected pose source read")
        if pose_ram is not None:
            require(ram_word(0x06064568, 4) == source and ram_word(0x0606455c, 4) ==
                    ram_word(0x06064560, 4) == pose, "Pose pointers differ from capture")
            writes = rows[(frame-8030)*8:(frame-8029)*8]
            require(int(writes[4]["value"], 0) == ram_word(source+6, 2) and
                    int(writes[5]["value"], 0) == ram_word(source+16, 2) and
                    int(writes[6]["value"], 0) == ram_word(pose+16, 2),
                    "Camera angles differ from pose sources")
    pointer_receipt = dict(line.split("=", 1) for line in
                           (args.evidence / "sh2-pose-pointer-write-bundle.txt").read_text().splitlines())
    require(pointer_receipt["bundle_complete"] == pointer_receipt["trace_file_complete"] == "1" and
            pointer_receipt["master_dropped"] == pointer_receipt["slave_dropped"] == "0" and
            pointer_receipt["address_begin"] == "0x6064568" and
            pointer_receipt["address_end_exclusive"] == "0x606456c", "Invalid pointer receipt")
    pointer_data = (args.evidence / "sh2-pose-pointer-write-trace.csv").read_bytes()
    require(hashlib.sha256(pointer_data).hexdigest() == POINTER_TRACE_HASH, "Pointer trace identity mismatch")
    pointer_rows = list(csv.DictReader(io.StringIO(pointer_data.decode("ascii"))))
    require(len(pointer_rows) == int(pointer_receipt["trace_rows"]) == 18, "Unexpected pointer row count")
    setup = [row for row in pointer_rows if int(row["instruction_pc"], 0) == 0x0601f5a0]
    require(len(setup) == 1 and setup[0]["sh2"] == "master" and setup[0]["origin"] == "cpu" and
            int(setup[0]["vdp1_frame"]) == 6884 and int(setup[0]["address"], 0) == 0x06064568 and
            int(setup[0]["width"]) == 4 and int(setup[0]["value"], 0) == 0x060746c0 and
            int(setup[0]["caller_target"], 0) == 0x0601f584, "Unexpected title pointer setup")
    if args.pointer_work_ram:
        pointer_ram = args.pointer_work_ram.read_bytes()
        require(len(pointer_ram) == 0x100000 and hashlib.sha256(pointer_ram).hexdigest() == POINTER_RAM_HASH,
                "Pointer work RAM identity mismatch")
        require(int.from_bytes(pointer_ram[0x64568:0x6456c], "big") == 0x060746c0,
                "Pointer differs from captured RAM")
    for name in ("sh2-angle-slot-write-bundle.txt", "sh2-angle-source-read-bundle.txt"):
        receipt = dict(line.split("=", 1) for line in (args.evidence / name).read_text().splitlines())
        require(receipt["bundle_complete"] == receipt["trace_file_complete"] == "1" and
                receipt["master_dropped"] == receipt["slave_dropped"] == "0" and
                receipt["trace_rows"] == "1", "Invalid angle receipt")
    def angle_row(name, digest):
        data = (args.evidence / name).read_bytes()
        require(hashlib.sha256(data).hexdigest() == digest, "Angle trace identity mismatch")
        records = list(csv.DictReader(io.StringIO(data.decode("ascii"))))
        require(len(records) == 1, "Unexpected angle row count")
        return records[0]
    write = angle_row("sh2-angle-slot-write.csv", ANGLE_WRITE_HASH)
    read = angle_row("sh2-angle-source-read.csv", ANGLE_READ_HASH)
    require(write["sh2"] == read["sh2"] == "master" and write["origin"] == read["origin"] == "cpu" and
            write["vdp1_frame"] == read["vdp1_frame"] == "6884" and
            int(write["instruction_pc"], 0) == 0x06018952 and
            int(write["address"], 0) == 0x060746d0 and int(write["width"]) == 2 and
            int(write["value"], 0) == 0x8000 and int(read["pc"], 0) == 0x06021092 and
            int(read["r14"], 0) == 0x06064544 and int(read["address"], 0) == 0x06064546,
            "Unexpected angle source or slot write")
    mode_data = (args.evidence / "sh2-angle-mode-write.csv").read_bytes()
    require(hashlib.sha256(mode_data).hexdigest() == ANGLE_MODE_HASH, "Mode trace identity mismatch")
    mode_rows = list(csv.DictReader(io.StringIO(mode_data.decode("ascii"))))
    mode_receipt = dict(line.split("=", 1) for line in
                        (args.evidence / "sh2-angle-mode-write-bundle.txt").read_text().splitlines())
    require(mode_receipt["bundle_complete"] == mode_receipt["trace_file_complete"] == "1" and
            mode_receipt["master_dropped"] == mode_receipt["slave_dropped"] == "0" and
            mode_receipt["trace_rows"] == str(len(mode_rows)) == "7", "Invalid mode receipt")
    literal = [row for row in mode_rows if int(row["instruction_pc"], 0) == 0x060110fc]
    require(len(literal) == 1 and literal[0]["sh2"] == "master" and
            literal[0]["origin"] == "cpu" and literal[0]["vdp1_frame"] == "6884" and
            int(literal[0]["address"], 0) == 0x06064546 and int(literal[0]["width"]) == 2 and
            int(literal[0]["value"], 0) == 0x8000, "Unexpected mode literal store")
    if args.angle_work_ram:
        require(hashlib.sha256(angle_ram).hexdigest() == ANGLE_RAM_HASH, "Angle RAM mismatch")
    if args.angle_work_ram:
        angle_ram = args.angle_work_ram.read_bytes()
        require(len(angle_ram) == 0x100000 and hashlib.sha256(angle_ram).hexdigest() == ANGLE_RAM_HASH and
                angle_ram[0x64546:0x64548] == angle_ram[0x746d0:0x746d2] == b"\x80\x00",
                "Angle work RAM identity or value mismatch")
    if args.mode_work_ram:
        mode_ram = args.mode_work_ram.read_bytes()
        require(len(mode_ram) == 0x100000 and hashlib.sha256(mode_ram).hexdigest() == ANGLE_MODE_RAM_HASH and
                int.from_bytes(mode_ram[0x64546:0x64548], "big") == 0x8000, "Mode work RAM mismatch")
    entry_data = (args.evidence / "sh2-mode-state-read.csv").read_bytes()
    registers_data = (args.evidence / "sh2-mode-state-registers.csv").read_bytes()
    require(hashlib.sha256(entry_data).hexdigest() ==
            "c9b97eda42a6d49cd3dda0a9d3da6a1f50d9c25efb449029b56040d5b3977057" and
            hashlib.sha256(registers_data).hexdigest() ==
            "aab99eb0357cc42a0119b3c0e0d582ecf06414b50aa47264b51074b3a8ee9e83",
            "Entry trace identity mismatch")
    entry = list(csv.DictReader(io.StringIO(entry_data.decode("ascii"))))
    registers = list(csv.DictReader(io.StringIO(registers_data.decode("ascii"))))
    entry_receipt = dict(line.split("=", 1) for line in
                         (args.evidence / "sh2-mode-state-read-bundle.txt").read_text().splitlines())
    require(entry_receipt["bundle_complete"] == entry_receipt["trace_file_complete"] ==
            entry_receipt["register_snapshot_file_complete"] == "1" and
            entry_receipt["master_dropped"] == entry_receipt["slave_dropped"] == "0" and
            entry_receipt["trace_rows"] == entry_receipt["register_snapshot_rows"] == "1" and
            len(entry) == len(registers) == 1, "Invalid entry receipt")
    for row in (entry[0], registers[0]):
        require(row["sh2"] == "master" and row["vdp1_frame"] == "6884" and row["origin"] == "cpu" and
                int(row["instruction_pc"], 0) == 0x0601100e and
                int(row["address"], 0) == 0x0604be2c and int(row["width"]) == 4,
                "Unexpected entry read")
    require(int(registers[0]["r2"], 0) == 0x0604be2c, "Unexpected entry register")
    writer_data = (args.evidence / "sh2-entry-state-write.csv").read_bytes()
    require(hashlib.sha256(writer_data).hexdigest() ==
            "6e02cb90ba6bb2afc0948a83345a1c4f0f2a3c243349433136b428bc9899a6ba",
            "Entry writer identity mismatch")
    writers = list(csv.DictReader(io.StringIO(writer_data.decode("ascii"))))
    writer_receipt = dict(line.split("=", 1) for line in
                          (args.evidence / "sh2-entry-state-write-bundle.txt").read_text().splitlines())
    require(writer_receipt["bundle_complete"] == writer_receipt["trace_file_complete"] == "1" and
            writer_receipt["master_dropped"] == writer_receipt["slave_dropped"] == "0" and
            writer_receipt["trace_rows"] == str(len(writers)) == "28" and
            writer_receipt["sh2_ram_write_frame_end_exclusive"] == "6890", "Invalid writer receipt")
    last = writers[-1]
    require(last["sh2"] == "master" and last["origin"] == "cpu" and
            last["vdp1_frame"] == "6826" and int(last["instruction_pc"], 0) == 0x0601160a and
            int(last["address"], 0) == 0x0604be2c and int(last["width"]) == 4 and
            int(last["value"], 0) == 1, "Unexpected final entry-state writer")
    for row in writers[:-1]:
        require(int(row["vdp1_frame"]) <= 6826 and 0x0604be2c <= int(row["address"], 0) <
                0x0604be30, "Unexpected entry writer ordering or address")
    if args.writer_work_ram:
        writer_ram = args.writer_work_ram.read_bytes()
        require(len(writer_ram) == 0x100000 and hashlib.sha256(writer_ram).hexdigest() ==
                "84f75085d95d00c241b5f7b3c749cf5e261443a7a6474e29241d82c79845d82a" and
                int.from_bytes(writer_ram[0x4be2c:0x4be30], "big") == 1, "Writer RAM mismatch")
    if args.entry_work_ram:
        entry_ram = args.entry_work_ram.read_bytes()
        require(len(entry_ram) == 0x100000 and hashlib.sha256(entry_ram).hexdigest() ==
                "bd54f62e57055e59794a4f6772edf47398aba72d04800a910c220ebaa8b52d52" and
                int.from_bytes(entry_ram[0x4be2c:0x4be30], "big") == 1, "Entry work RAM mismatch")
    print("PASS: 64 title camera writes, eight frames, no dropped rows")


if __name__ == "__main__":
    main()
