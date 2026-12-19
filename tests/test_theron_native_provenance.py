"""Exercise provenance generation and stale-executable rejection without media."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
from theron_native_provenance import source_digest
from verify_theron_native_replay import verify_build_provenance


@unittest.skipUnless(shutil.which("cmake") and shutil.which("cc"), "CMake and C compiler required")
class ProvenanceTest(unittest.TestCase):
    def test_build_and_stale_source(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "source"
            build = Path(temporary) / "build"
            for name in ("scripts/theron_native_provenance.py",
                         "cmake/TheronNativeProvenance.cmake"):
                dest = root / name
                dest.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(ROOT / name, dest)
            for name, content in {
                "CMakeLists.txt": """cmake_minimum_required(VERSION 3.16)
project(provenance C)
find_package(Python3 COMPONENTS Interpreter REQUIRED)
add_library(firestaff_theron STATIC src/theron/native.c)
add_executable(probe tests/test_theron_v1_native_frontend.c)
target_link_libraries(probe PRIVATE firestaff_theron)
include(cmake/TheronNativeProvenance.cmake)
theron_bind_replay_provenance(probe)
""",
                "src/theron/native.c": "int native(void) { return 1; }\n",
                "include/theron_test.h": "/* native header */\n",
                "tests/test_theron_v1_native_frontend.c": """#include <stdio.h>
extern const char *theron_native_build_sha256(void);
extern unsigned theron_native_build_schema(void);
int main(void) {
    printf("{\\"schema\\":%u,\\"sha256\\":\\"%s\\"}\\n",
           theron_native_build_schema(), theron_native_build_sha256());
    return 0;
}
""",
            }.items():
                path = root / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(content)
            def run(*args):
                subprocess.run(args, check=True, stdout=subprocess.PIPE,
                               stderr=subprocess.PIPE, text=True)
            run("cmake", "-S", str(root), "-B", str(build))
            run("cmake", "--build", str(build))
            name = "probe.exe" if os.name == "nt" else "probe"
            exe = build / name
            if not exe.exists():
                exe = build / "Debug" / name
            first = verify_build_provenance(exe, root)
            self.assertEqual(first, source_digest(root))
            (root / "src/theron/native.c").write_text("int native(void) { return 2; }\n")
            with self.assertRaises(ValueError):
                verify_build_provenance(exe, root)
            run("cmake", "--build", str(build))
            second = verify_build_provenance(exe, root)
            self.assertNotEqual(first, second)
            # CONFIGURE_DEPENDS must also pick up newly added source files.
            (root / "src/theron/extra.c").write_text("int extra(void) { return 3; }\n")
            with self.assertRaises(ValueError):
                verify_build_provenance(exe, root)
            run("cmake", "--build", str(build))
            self.assertNotEqual(second, verify_build_provenance(exe, root))

    def test_malformed_receipt_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "src/theron").mkdir(parents=True)
            (root / "include").mkdir()
            for name in ("CMakeLists.txt", "cmake/TheronNativeProvenance.cmake",
                         "scripts/theron_native_provenance.py",
                         "tests/test_theron_v1_native_frontend.c"):
                path = root / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text("test")
            for output in ("not json", '{"schema":2,"sha256":"wrong"}'):
                result = subprocess.CompletedProcess(["probe"], 0, stdout=output)
                with patch("verify_theron_native_replay.subprocess.run", return_value=result):
                    with self.assertRaises(ValueError):
                        verify_build_provenance(Path(sys.executable), root)


if __name__ == "__main__":
    unittest.main()
