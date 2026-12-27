#!/usr/bin/env python3
"""Expand local GLSL includes for drivers without a GLSL include extension."""

import argparse
import json
from pathlib import Path
import re
import sys

INCLUDE = re.compile(r'^\s*#\s*include\s*["<]([^">]+)[">]\s*(?://.*)?$')
SYMBOL = re.compile(r'^[A-Za-z_][A-Za-z_0-9]*$')


def expand(source, include_roots):
    """Return expanded source and numeric GLSL source IDs for diagnostics."""
    source = source.resolve(strict=True)
    roots = [source.parent, *(root.resolve(strict=True) for root in include_roots)]
    ids = {}

    def allowed(path):
        return any(path.is_relative_to(root) for root in roots)

    def visit(path, stack):
        if path in stack:
            chain = " -> ".join(str(item) for item in (*stack, path))
            raise ValueError(f"Recursive GLSL include: {chain}")
        if path not in ids:
            ids[path] = len(ids)
        source_id = ids[path]
        result = []
        for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(True), 1):
            match = INCLUDE.match(line.rstrip("\r\n"))
            if not match:
                result.append(line if line.endswith("\n") else line + "\n")
                continue
            name = Path(match.group(1))
            candidates = [path.parent / name, *(root / name for root in roots)]
            target = None
            for candidate in candidates:
                resolved = candidate.resolve()
                if allowed(resolved) and resolved.is_file():
                    target = resolved
                    break
            if target is None:
                raise ValueError(f"{path}:{number}: include not found in shader roots: {name}")
            if target not in ids:
                ids[target] = len(ids)
            result.append(f"#line 1 {ids[target]}\n")
            result.append(visit(target, (*stack, path)))
            result.append(f"#line {number + 1} {source_id}\n")
        return "".join(result)

    result = visit(source, ())
    names = {}
    for path, index in ids.items():
        root_index, root = next((i, root) for i, root in enumerate(roots)
                                if path.is_relative_to(root))
        names[str(index)] = f"{root_index}:{path.relative_to(root).as_posix()}"
    return result, names


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("-I", "--include-root", action="append", type=Path, default=[])
    parser.add_argument("-o", "--output", required=True, type=Path)
    parser.add_argument("--source-map", type=Path)
    parser.add_argument("--c-symbol", help="Emit a C string declaration with this name")
    args = parser.parse_args()
    if args.c_symbol and not SYMBOL.fullmatch(args.c_symbol):
        parser.error("--c-symbol must be a C identifier")
    try:
        text, names = expand(args.source, args.include_root)
        if args.c_symbol:
            lines = (json.dumps(line, ensure_ascii=False) for line in text.splitlines(True))
            text = f"static const char {args.c_symbol}[] =\n" + "\n".join(lines) + ";\n"
        args.output.write_text(text, encoding="utf-8")
        if args.source_map:
            args.source_map.write_text(json.dumps(names, indent=2) + "\n", encoding="utf-8")
    except (OSError, ValueError) as error:
        print(error, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
