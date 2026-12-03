#!/usr/bin/env python3
"""Stream-validate bounded System Card I/O/RAM events against the authentic BIOS."""

from __future__ import annotations

import hashlib
import re
import sys
from pathlib import Path


CAP = 8388608
SYSTEM_CARD_MD5 = "ff1a674273fe3540ccef576376407d1d"
PCE_HEADER_BYTES = 512
BIOS_LOGICAL_BASE = 0xC000
RANGES = ((0x1800, 0x1803), (0x224C, 0x2255), (0x2259, 0x2259),
          (0x2273, 0x2280), (0x22A4, 0x22A4))
ADDRESSES = {address for start, end in RANGES for address in range(start, end + 1)}
BOOT_RANGES = ((0x1800, 0x1803), (0x2241, 0x2241), (0x2248, 0x2248),
               (0x224C, 0x2255), (0x2259, 0x2259), (0x2273, 0x2280),
               (0x22A4, 0x22A4))
BOOT_ADDRESSES = {
    address for start, end in BOOT_RANGES for address in range(start, end + 1)
}
HEADER_PREFIX = (
    "source=mednafen-pce-fast-system-card-io-ram-v2 "
    "event_sequence_source=TheronTraceCDSharedEventSequence limit=8388608 "
)
HEADER_SUFFIX = " logical_ranges=1800-1803,224c-2255,2259,2273-2280,22a4"
FILTERED_PCS = {0xEA4D, 0xEA50, 0xE162}
BOOT_EXCHANGE_PCS = {
    0xE900, 0xE90A, 0xE90D, 0xE915, 0xE918, 0xE92A, 0xE92D,
    0xE936, 0xE93C, 0xE944, 0xE948, 0xE95E, 0xE963, 0xE97A,
    0xE97E, 0xE98A, 0xE98D, 0xE992, 0xE999, 0xE9A4, 0xE9A7, 0xE9AC,
    0xEA4D, 0xEA50, 0xE162,
}
HEADER = HEADER_PREFIX + "pc_filter=none" + HEADER_SUFFIX
FILTERED_HEADER = HEADER_PREFIX + "pc_filter=run-path" + HEADER_SUFFIX
BOOT_EXCHANGE_HEADER = (
    "source=mednafen-pce-fast-system-card-io-ram-v4 "
    "event_sequence_source=TheronTraceCDSharedEventSequence limit=8388608 "
    "pc_filter=boot-exchange "
    "logical_ranges=1800-1803,2241,2248,224c-2255,2259,2273-2280,22a4 "
    "register_context=instruction-x"
)
FIELDS = (
    "access", "index", "event_sequence", "logical_address", "physical_address",
    "access_mpr", "value", "logical_pc", "physical_pc", "code_bytes",
    "code_physical_bytes", "code_valid_mask", "pc_mpr",
    *(f"mpr{i}" for i in range(8)),
)
BOOT_FIELDS = FIELDS[:7] + ("x_register",) + FIELDS[7:]
HEX_WIDTHS = {
    "logical_address": 4, "physical_address": 6, "access_mpr": 2,
    "value": 2, "logical_pc": 4, "physical_pc": 6, "code_bytes": 8,
    "code_valid_mask": 1, "pc_mpr": 2,
    "code_physical_bytes": None,
    **{f"mpr{i}": 2 for i in range(8)},
}
BOOT_HEX_WIDTHS = {**HEX_WIDTHS, "x_register": 2}


def verify_lines(lines, system_card_image: bytes) -> dict[str, int]:
    iterator = iter(lines)
    try:
        header = next(iterator)
    except StopIteration:
        raise ValueError("unexpected System Card I/O/RAM trace header") from None
    header = header.rstrip("\r\n")
    if header == HEADER:
        allowed_pcs = None
        allowed_addresses = ADDRESSES
        expected_fields = FIELDS
        field_widths = HEX_WIDTHS
        boot_exchange = False
    elif header == FILTERED_HEADER:
        allowed_pcs = FILTERED_PCS
        allowed_addresses = ADDRESSES
        expected_fields = FIELDS
        field_widths = HEX_WIDTHS
        boot_exchange = False
    elif header == BOOT_EXCHANGE_HEADER:
        allowed_pcs = BOOT_EXCHANGE_PCS
        allowed_addresses = BOOT_ADDRESSES
        expected_fields = BOOT_FIELDS
        field_widths = BOOT_HEX_WIDTHS
        boot_exchange = True
    else:
        raise ValueError("unexpected System Card I/O/RAM trace header")
    if len(system_card_image) <= PCE_HEADER_BYTES:
        raise ValueError("System Card image is shorter than its PCE header")
    rows = reads = writes = 0
    previous_event = -1
    truncated = False
    observed_addresses: set[int] = set()
    pending_queue_read: tuple[int, int, int] | None = None
    completed_queue_writes = 0
    for line_number, raw_line in enumerate(iterator, start=2):
        line = raw_line.rstrip("\r\n")
        if line == f"io_ram_truncated cap={CAP}":
            if truncated or rows != CAP:
                raise ValueError("I/O/RAM truncation marker disagrees with row count")
            truncated = True
            continue
        if truncated or not line.startswith("io_ram "):
            raise ValueError(f"malformed or out-of-order I/O/RAM row at line {line_number}")
        values: dict[str, str] = {}
        for token in line.removeprefix("io_ram ").split():
            key, separator, value = token.partition("=")
            if not separator or key in values:
                raise ValueError(f"malformed I/O/RAM field at line {line_number}")
            values[key] = value
        if tuple(values) != expected_fields:
            raise ValueError(f"unexpected I/O/RAM fields at line {line_number}")
        if values["access"] not in ("read", "write"):
            raise ValueError(f"invalid access kind at line {line_number}")
        for key, width in field_widths.items():
            if key == "code_physical_bytes":
                if not re.fullmatch(r"[0-9a-f]{6}(?:,[0-9a-f]{6}){3}", values[key]):
                    raise ValueError(f"invalid {key} encoding at line {line_number}")
            elif not re.fullmatch(rf"[0-9a-f]{{{width}}}", values[key]):
                raise ValueError(f"invalid {key} encoding at line {line_number}")
        for key in ("index", "event_sequence"):
            if not re.fullmatch(r"(?:0|[1-9][0-9]*)", values[key]):
                raise ValueError(f"invalid {key} at line {line_number}")
        if int(values["index"]) != rows:
            raise ValueError(f"non-contiguous row index at line {line_number}")
        event = int(values["event_sequence"])
        if event <= previous_event:
            raise ValueError(f"non-increasing shared event sequence at line {line_number}")
        previous_event = event

        address = int(values["logical_address"], 16)
        if address not in allowed_addresses:
            raise ValueError(f"out-of-scope logical address at line {line_number}")
        mprs = [int(values[f"mpr{i}"], 16) for i in range(8)]
        access_mpr = int(values["access_mpr"], 16)
        if access_mpr != mprs[address >> 13]:
            raise ValueError(f"data MPR disagrees with logical address at line {line_number}")
        expected_address = (access_mpr << 13) | (address & 0x1FFF)
        if int(values["physical_address"], 16) != expected_address:
            raise ValueError(f"logical/physical data mapping mismatch at line {line_number}")

        pc = int(values["logical_pc"], 16)
        if allowed_pcs is not None and pc not in allowed_pcs:
            raise ValueError("logical PC is outside the declared source-locked filter")
        # System Card code can execute through either half of the HuC6280's
        # top 16 KiB window. In particular, callbacks at $C000-$DFFF are
        # backed by the physical bank selected in MPR6 (commonly bank $01),
        # while $E000-$FFFF is backed by MPR7. Validate source bytes through
        # the captured physical mapping below instead of assuming all BIOS
        # instructions live at logical $E000+.
        if not BIOS_LOGICAL_BASE <= pc <= 0xFFFF or mprs[7] != 0:
            raise ValueError(f"event is not mapped to the System Card BIOS at line {line_number}")
        pc_slot = pc >> 13
        if int(values["pc_mpr"], 16) != mprs[pc_slot]:
            raise ValueError(f"PC MPR disagrees with logical PC at line {line_number}")
        expected_pc = (mprs[pc_slot] << 13) | (pc & 0x1FFF)
        if int(values["physical_pc"], 16) != expected_pc:
            raise ValueError(f"logical/physical PC mapping mismatch at line {line_number}")

        code_bytes = bytes.fromhex(values["code_bytes"])
        code_physical = [
            int(item, 16) for item in values["code_physical_bytes"].split(",")
        ]
        valid_mask = int(values["code_valid_mask"], 16)
        if not valid_mask & 1:
            raise ValueError(f"opcode byte is not mapped at line {line_number}")
        for offset, physical in enumerate(code_physical):
            code_logical = (pc + offset) & 0xFFFF
            slot = code_logical >> 13
            expected = (mprs[slot] << 13) | (code_logical & 0x1FFF)
            if valid_mask & (1 << offset):
                if physical != expected:
                    raise ValueError(f"instruction-byte mapping mismatch at line {line_number}")
                if BIOS_LOGICAL_BASE <= code_logical <= 0xFFFF:
                    image_offset = PCE_HEADER_BYTES + physical
                    if image_offset >= len(system_card_image):
                        raise ValueError("System Card image does not cover the BIOS PC")
                    if code_bytes[offset] != system_card_image[image_offset]:
                        raise ValueError(f"instruction byte disagrees with authentic BIOS at line {line_number}")
            elif physical != 0:
                raise ValueError(f"unmapped instruction byte has a physical address at line {line_number}")

        if boot_exchange:
            x_register = int(values["x_register"], 16)
            value = int(values["value"], 16)
            if pc == 0xE97A:
                expected_queue_address = 0x224C + x_register
                if values["access"] != "read" or address != expected_queue_address:
                    raise ValueError(f"indexed queue address disagrees with X at line {line_number}")
                if pending_queue_read is not None:
                    raise ValueError(f"queue read has no matching $1801 write before line {line_number}")
                pending_queue_read = (event, address, value)
            elif pc == 0xE97E:
                if values["access"] != "write" or address != 0x1801:
                    raise ValueError(f"$E97E is not a write to $1801 at line {line_number}")
                if pending_queue_read is None:
                    raise ValueError(f"$E97E write has no preceding $E97A queue read at line {line_number}")
                if event <= pending_queue_read[0] or value != pending_queue_read[2]:
                    raise ValueError(f"$E97E byte disagrees with the preceding queue read at line {line_number}")
                pending_queue_read = None
                completed_queue_writes += 1

        observed_addresses.add(address)
        if values["access"] == "read":
            reads += 1
        else:
            writes += 1
        rows += 1
        if rows > CAP:
            raise ValueError("I/O/RAM trace exceeds its configured cap")
    if rows == 0:
        raise ValueError("I/O/RAM trace contains no scoped System Card accesses")
    if truncated:
        raise ValueError("I/O/RAM trace reached its configured row cap")
    if boot_exchange and pending_queue_read is not None:
        raise ValueError("boot-exchange trace ends with an unmatched queue read")
    if boot_exchange and completed_queue_writes == 0:
        raise ValueError("boot-exchange trace contains no verified $E97A/$E97E byte pair")
    return {
        "rows": rows,
        "reads": reads,
        "writes": writes,
        "addresses": len(observed_addresses),
        "address_count": len(allowed_addresses),
        "missing_addresses": len(allowed_addresses - observed_addresses),
        **({"queue_write_pairs": completed_queue_writes} if boot_exchange else {}),
    }


def main() -> int:
    if len(sys.argv) != 3:
        print("usage: verify_theron_syscard_io_ram_trace.py TRACE SYSTEM_CARD_PCE", file=sys.stderr)
        return 2
    try:
        trace_path = Path(sys.argv[1])
        image_path = Path(sys.argv[2])
        system_card_image = image_path.read_bytes()
        digest = hashlib.md5(system_card_image).hexdigest()
        if digest != SYSTEM_CARD_MD5:
            raise ValueError("System Card image does not match the authenticated BIOS MD5")
        with trace_path.open("r", encoding="ascii", newline="") as trace_file:
            result = verify_lines(trace_file, system_card_image)
    except (OSError, UnicodeError, ValueError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    print(
        "PASS: System Card I/O/RAM "
        f"rows={result['rows']} reads={result['reads']} writes={result['writes']} "
        f"addresses={result['addresses']}/{result['address_count']} "
        f"missing_addresses={result['missing_addresses']}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
