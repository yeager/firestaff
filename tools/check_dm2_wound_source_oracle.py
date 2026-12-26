"""Compare the C wound resolver to the locally supplied SKProject DOS function."""
import argparse
import os
from pathlib import Path
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--skproject", required=True, type=Path)
    parser.add_argument("--build-dir", required=True, type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    source = (args.skproject / "SKWINDOS/dm2byf.cpp").read_text()
    start = source.index("x16 SKW_WOUND_PLAYER(")
    end = source.index("// was SKW_2c1d_210a", start)
    build = args.build_dir.resolve()
    build.mkdir(parents=True, exist_ok=True)
    (build / "skproject_wound_oracle.inc").write_text(source[start:end])
    subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-I", str(root / "include"),
                    "-c", str(root / "src/dm2/dm2_v1_wound_source.c"),
                    "-o", str(build / "wound.o")], check=True)
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17",
                    "-I", str(root / "include"), "-I", str(build),
                    str(root / "tests/dm2_wound_source_oracle.cpp"),
                    str(build / "wound.o"), "-o", str(build / "oracle")], check=True)
    subprocess.run([str(build / "oracle")], check=True)


if __name__ == "__main__":
    main()
