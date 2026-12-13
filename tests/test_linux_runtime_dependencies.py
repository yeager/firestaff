#!/usr/bin/env python3
"""Exercise fail-closed package analysis on real code ELF files; never execute them."""
import argparse
import os
import pathlib
import re
import shutil
import sys
import subprocess
import tempfile

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / 'scripts'))
from linux_runtime_dependencies import check_architecture, check_bundled_versions, run


def rejected(call, message):
    try:
        call()
    except ValueError as error:
        if message not in str(error):
            raise AssertionError(str(error)) from error
    else:
        raise AssertionError(f'Expected rejection: {message}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--executable', required=True, type=pathlib.Path)
    parser.add_argument('--libc', required=True, type=pathlib.Path)
    parser.add_argument('--work-dir', required=True, type=pathlib.Path)
    parser.add_argument('--deb-arch', required=True)
    parser.add_argument('--rpm-arch', required=True)
    args = parser.parse_args()
    args.work_dir.mkdir(parents=True, exist_ok=True)
    binary = args.executable.resolve()
    check_architecture(binary, args.deb_arch, args.rpm_arch)
    other = ('arm64', 'aarch64') if args.deb_arch == 'amd64' else ('amd64', 'x86_64')
    rejected(lambda: check_architecture(binary, *other), 'ELF architecture')
    with tempfile.TemporaryDirectory(dir=args.work_dir.resolve()) as temporary:
        root = pathlib.Path(temporary)
        library = root / 'libc.so.6'
        shutil.copyfile(args.libc, library)
        # The real provider passes before any deliberate negative mutation.
        check_bundled_versions([binary, library], [library], root)
        original = library.read_bytes()
        libc_needs = run('readelf', '--version-info', str(binary)).split('File: libc.so.6', 1)[1].split('File:', 1)[0]
        versions = re.findall(r'Name: (GLIBC_[0-9.]+)', libc_needs)
        version = next(value for value in versions if value.encode() + b'\0' in original)
        # Same-length dynstr corruption removes a genuinely required version.
        library.write_bytes(original.replace(version.encode() + b'\0',
                                            version.replace('GLIBC', 'FAILC').encode() + b'\0'))
        rejected(lambda: check_bundled_versions([binary, library], [library], root),
                 'Incompatible bundled provider')
        library.write_bytes(original)
        hidden = root / 'private' / library.name
        hidden.parent.mkdir()
        library.rename(hidden)
        rejected(lambda: check_bundled_versions([binary, hidden], [hidden], root),
                 'not loader-visible')
    # A provider inside a one-file payload cannot satisfy its outer startup ELF.
    from PyInstaller.archive.writers import CArchiveWriter
    with tempfile.TemporaryDirectory(dir=args.work_dir.resolve()) as temporary:
        root = pathlib.Path(temporary)
        library = root / 'libfirestaff_package_probe.so.1'
        provider_c, outer_c = root / 'provider.c', root / 'outer.c'
        provider_c.write_text('int firestaff_package_probe(void) { return 1; }\n')
        outer_c.write_text('extern int firestaff_package_probe(void);\n'
                           'int main(void) { return firestaff_package_probe(); }\n')
        run('cc', '-shared', '-fPIC', '-Wl,-soname,' + library.name,
            str(provider_c), '-o', str(library))
        outer = root / 'outer'
        run('cc', str(outer_c), '-L' + str(root), '-l:' + library.name, '-o', str(outer))
        archive = root / 'payload.pkg'
        CArchiveWriter(str(archive), [(library.name, str(library), True, 'b')], 'libpython3.so')
        outer.write_bytes(outer.read_bytes() + archive.read_bytes())
        command = [sys.executable, str(pathlib.Path(__file__).resolve().parents[1] /
                                       'scripts/linux_runtime_dependencies.py'),
                   '--executable', str(binary), '--bundle', str(outer),
                   '--output-dir', str(root / 'analysis'), '--sdl-version', '3.2.14',
                   '--ttf-version', '3.2.2', '--deb-arch', args.deb_arch,
                   '--rpm-arch', args.rpm_arch]
        result = subprocess.run(command, capture_output=True, text=True,
                                env={**os.environ, 'TMPDIR': str(root)})
        if result.returncode == 0 or 'cannot find library ' + library.name not in result.stderr:
            raise AssertionError('Outer startup dependency was hidden by its payload: ' + result.stderr)
    print('PASS: architecture, provider ABI/visibility, and outer startup dependency rejection')


if __name__ == '__main__':
    main()
