"""Join a textured face's five command fields and corners to a Ymir trace."""
import collections
import csv


def load_vdp1_faces(directory, frame):
    receipt = dict(line.split("=", 1) for line in
                   (directory / "vdp1-capture-bundle.txt").read_text().splitlines() if "=" in line)
    if (receipt.get("format") != "ymir-vdp1-capture-bundle-v1" or
            receipt.get("trace_file_complete") != "1" or
            receipt.get("trace_dropped_total") != "0"):
        raise ValueError("Incomplete VDP1 capture")
    faces, indices, rows = collections.defaultdict(list), set(), 0
    with (directory / "vdp1-command-trace.csv").open(newline="") as stream:
        for record in csv.DictReader(stream):
            rows += 1
            if int(record["frame"]) != frame:
                continue
            index = int(record["index"])
            if index in indices:
                raise ValueError("Duplicate VDP1 command index")
            indices.add(index)
            words = [int(record[f"word{i}"], 0) for i in range(14)]
            if any(not 0 <= word <= 0xffff for word in words):
                raise ValueError("Invalid VDP1 word")
            faces[tuple(words[:1] + words[2:14])].append(int(record["address"], 0))
    if rows != int(receipt["trace_rows"]) or not indices:
        raise ValueError("VDP1 trace rows do not match the receipt")
    return faces


def match_vdp1_face(faces, words, corners):
    xy = [word for packed in corners for word in (packed >> 16, packed & 0xffff)]
    matches = faces.get(tuple(words + xy), ())
    return "unique" if len(matches) == 1 else "ambiguous" if matches else "missing"
