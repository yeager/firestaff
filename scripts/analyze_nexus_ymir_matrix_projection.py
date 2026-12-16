#!/usr/bin/env python3
"""Compare Nexus projected vertices against captured fixed-point renderer matrices."""
from collections import defaultdict


def signed32(value):
    if not 0 <= value <= 0xffffffff:
        raise ValueError("matrix word outside 32 bits")
    return value if value < 0x80000000 else value - 0x100000000


def project(xyz, matrix):
    """Evaluate the observed 16.16 transform and SH-2 division/multiply projection."""
    if len(xyz) != 3 or len(matrix) != 12:
        raise ValueError("invalid vector or matrix")
    transformed = [(sum(matrix[4 * row + k] * xyz[k] for k in range(3)) >> 16)
                   + matrix[4 * row + 3] for row in range(3)]
    depth = transformed[2]
    if not depth or any(not -(1 << 31) <= v < (1 << 31) for v in transformed):
        return None
    quotient = (abs(256 << 32) // abs(depth)) * (1 if depth > 0 else -1)
    if not -(1 << 31) <= quotient < (1 << 31):
        return None
    return tuple((v * quotient) >> 32 for v in transformed[:2])


def matrices(rows, receipt, frame):
    """Reconstruct complete 12-word writes in each CPU's trace order."""
    base, end = int(receipt["address_begin"], 16), int(receipt["address_end_exclusive"], 16)
    if base != 0x6097144 or end != base + 48:
        raise ValueError("unexpected renderer matrix span")
    pending, result, count = {}, [], 0
    for row in rows:
        count += 1
        cpu = row["sh2"]
        addr, value = int(row["address"], 16), int(row["value"], 16)
        if (cpu not in ("master", "slave") or row["width"] != "4"
                or int(row["caller_target"], 16) != 0x6088c72 or not base <= addr < end
                or (addr - base) % 4):
            raise ValueError("unexpected renderer matrix write")
        if int(row["vdp1_frame"]) != frame:
            if cpu in pending:
                raise ValueError("interrupted matrix")
            continue
        if addr == base:
            if cpu in pending:
                raise ValueError("incomplete matrix")
            pending[cpu] = {}
        if cpu not in pending or addr in pending[cpu]:
            raise ValueError("unpaired matrix word")
        pending[cpu][addr] = signed32(value)
        if len(pending[cpu]) == 12:
            result.append({"cpu": cpu, "words": [pending[cpu][base + 4 * i] for i in range(12)]})
            del pending[cpu]
    if pending or count != int(receipt["trace_rows"]):
        raise ValueError("incomplete matrix trace")
    return result



def native_projector(path):
    """Check the compiled Firestaff helper against the reference on real samples."""
    import ctypes
    library = ctypes.CDLL(str(path.resolve()))
    function = library.nexus_v1_fixed_project
    word = ctypes.c_int32
    function.argtypes = [ctypes.POINTER(word), ctypes.POINTER(word), ctypes.POINTER(word)]
    function.restype = ctypes.c_int

    def checked(xyz, matrix):
        out = (word * 2)()
        ok = function((word * 3)(*xyz), (word * 12)(*matrix), out)
        native = tuple(out) if ok else None
        reference = project(xyz, matrix)
        if native != reference:
            raise ValueError(f"native projection differs from reference: {native} != {reference}")
        return native

    return checked

def compare_matrices(groups, captured, projector=project):
    """Report all equally best matrices, without assigning runtime ownership."""
    results = []
    for group in groups:
        ranked = []
        for index, matrix in enumerate(captured):
            errors, exact = [], 0
            for sample in group["samples"]:
                predicted = projector(sample["xyz"], matrix["words"])
                if predicted is None:
                    errors = []
                    break
                error = sum((a - b) ** 2 for a, b in zip(predicted, sample["xy"]))
                errors.append(error)
                exact += error == 0
            if errors:
                ranked.append((sum(errors), -exact, index, max(errors)))
        ranked.sort()
        best = [] if not ranked else [r for r in ranked if r[:2] == ranked[0][:2]]
        results.append({"cpu": group["cpu"], "dgn": group["dgn"], "entry": group["entry"],
                        "vertices": len(group["samples"]),
                        "best": [{"matrix_index": i, "writer_cpu": captured[i]["cpu"],
                                  "squared_error": error, "exact_vertices": -exact,
                                  "max_squared_error": maximum}
                                 for error, exact, i, maximum in best]})
    return results


def compare_projected_writes(groups, captured, written, projector=project):
    """Test a second run using source indices and table bases from the first run."""
    results = []
    for group in groups:
        base = int(group["table_address"], 16)
        ranked = []
        for index, matrix in enumerate(captured):
            matches = 0
            for sample in group["samples"]:
                xy = projector(sample["xyz"], matrix["words"])
                if xy is None or any(not -32768 <= v <= 32767 for v in xy):
                    continue
                packed = ((xy[0] & 65535) << 16) | (xy[1] & 65535)
                if (base + 4 * sample["index"], packed) in written:
                    matches += 1
            ranked.append((matches, index))
        maximum = max((n for n, _ in ranked), default=0)
        results.append({"cpu": group["cpu"], "dgn": group["dgn"], "entry": group["entry"],
                        "vertices": len(group["samples"]), "matching_vertices": maximum,
                        "matrix_indices": [i for n, i in ranked if n == maximum] if maximum else []})
    return results
