#!/usr/bin/env python3
"""Derive preview dependencies, including ELF libraries inside one-file editors.

Run with the bundle-building Python (PyInstaller is a build dependency only).
Never execute an input application. Unknown library mappings fail packaging.
"""
import argparse
import hashlib
import json
import os
import pathlib
import re
import subprocess
import tempfile

from PyInstaller.archive.readers import CArchiveReader


def run(*args, **kwargs):
    return subprocess.check_output(args, text=True, env={**os.environ, 'LC_ALL': 'C'}, **kwargs)


def soname(path):
    match = re.search(r'\(SONAME\).*\[(.*?)\]', run('readelf', '-d', str(path)))
    return match.group(1) if match else None


def check_architecture(path, deb_arch, rpm_arch):
    expected = {('amd64', 'x86_64'): 62, ('arm64', 'aarch64'): 183}
    machine = expected.get((deb_arch, rpm_arch))
    if machine is None:
        raise ValueError(f'Unsupported architecture pair: {deb_arch}/{rpm_arch}')
    with path.open('rb') as stream:
        header = stream.read(20)
    if (header[:4] != b'\x7fELF' or header[4:6] != b'\x02\x01'
            or int.from_bytes(header[18:20], 'little') != machine):
        raise ValueError(f'ELF architecture does not match {deb_arch}/{rpm_arch}: {path}')


def check_bundled_versions(files, internal, directory):
    """Check real bundle loader visibility and versioned provider ABI before exclusion."""
    providers, facts = {}, {}
    for path in files:
        defined, needed, current, mode = set(), {}, None, None
        for line in run('readelf', '--version-info', str(path)).splitlines():
            if line.startswith('Version definition section'):
                mode = 'defined'
            elif line.startswith('Version needs section'):
                mode = 'needed'
            match = re.search(r'File: (\S+)', line)
            if mode == 'needed' and match:
                current = match[1]
                needed[current] = {}
            match = re.search(r'Name: (\S+)', line)
            if match and mode == 'defined':
                defined.add(match[1])
            elif match and mode == 'needed' and current:
                index = re.search(r'Version: (\d+)', line)
                if not index:
                    raise ValueError(f'Missing version index: {path}: {line}')
                needed[current][int(index[1])] = match[1]
        exported, undefined = set(), {}
        for line in run('readelf', '--wide', '--dyn-syms', str(path)).splitlines():
            columns = line.split()
            if len(columns) < 8 or not columns[0].endswith(':'):
                continue
            symbol = columns[7].replace('@@', '@')
            if '@' not in symbol:
                continue
            if columns[6] == 'UND':
                index = re.search(r'\((\d+)\)\s*$', line)
                if not index:
                    raise ValueError(f'Missing undefined symbol version index: {line}')
                undefined.setdefault(int(index[1]), set()).add(symbol)
            else:
                exported.add(symbol)
        facts[path] = (defined, needed, exported, undefined)
        if path in internal:
            name = soname(path)
            if name:
                providers.setdefault(name, []).append(path)
    for path, (_, needed, _, undefined) in facts.items():
        dynamic = run('readelf', '-d', str(path))
        dependencies = re.findall(r'\(NEEDED\).*\[(.*?)\]', dynamic)
        rpath = re.search(r'\(RPATH\).*\[(.*?)\]', dynamic)
        runpath = re.search(r'\(RUNPATH\).*\[(.*?)\]', dynamic)
        def paths(value):
            return [pathlib.Path(value.replace('${ORIGIN}', str(path.parent)).replace('$ORIGIN', str(path.parent)))
                    for value in value.split(':') if value]
        # The one-file bootloader sets LD_LIBRARY_PATH to its extraction root.
        search = (paths(rpath[1]) if rpath and not runpath else []) + [directory]
        if runpath:
            search += paths(runpath[1])
        for name in dependencies:
            if name not in providers:
                continue
            visible = next(((parent / name).resolve() for parent in search
                            if (parent / name).is_file()), None)
            if visible not in providers[name]:
                raise ValueError(f'Bundled {name} is not loader-visible for {path}')
            defined, _, exported, _ = facts[visible]
            indices = needed.get(name, {})
            missing = set(indices.values()) - defined
            symbols = set().union(*(undefined.get(index, set()) for index in indices))
            missing_symbols = symbols - exported
            if missing or missing_symbols:
                raise ValueError(f'Incompatible bundled provider {visible} for {path}: '
                                 f'versions={sorted(missing)}, symbols={sorted(missing_symbols)}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--executable', required=True, type=pathlib.Path)
    parser.add_argument('--bundle', action='append', default=[], type=pathlib.Path)
    parser.add_argument('--output-dir', required=True, type=pathlib.Path)
    parser.add_argument('--rpmdeps', default='/usr/lib/rpm/rpmdeps')
    parser.add_argument('--deb-arch', required=True)
    parser.add_argument('--rpm-arch', required=True)
    parser.add_argument('--sdl-version', required=True)
    parser.add_argument('--ttf-version', required=True)
    args = parser.parse_args()
    args.output_dir.mkdir(parents=True, exist_ok=True)
    # These must come from the artifact's build, never the packaging host's SDK.
    # The release workflow supplies its exact stable source pins.
    sdl, ttf = args.sdl_version, args.ttf_version
    if not all(re.fullmatch(r'[0-9]+(?:\.[0-9]+)+', version) for version in (sdl, ttf)):
        parser.error('SDK versions must be explicit numeric release versions')
    sdk_shlibs = (f'libSDL3 0 libsdl3-0 (>= {sdl}) | libsdl3-0-0 (>= {sdl})\n'
                  f'libSDL3_ttf 0 libsdl3-ttf0 (>= {ttf})\n')
    deb, rpm = set(), set()
    inventory = []
    with tempfile.TemporaryDirectory(prefix='firestaff-runtime-', dir=args.output_dir.resolve()) as temporary:
        root = pathlib.Path(temporary)
        # Bootloader dependencies must be available BEFORE payload extraction.
        jobs = [(args.executable, False)]
        jobs += [(binary, embedded) for binary in args.bundle for embedded in (False, True)]
        for number, (binary, embedded) in enumerate(jobs):
            directory = root / str(number)
            directory.mkdir()
            files = [] if embedded else [binary.resolve()]
            internal = []
            if embedded:
                archive = CArchiveReader(str(binary))
                for name, entry in archive.toc.items():
                    # Only ELF payloads are needed; data/Python are already bundled.
                    if entry[-1] not in ('b', 'x', 'n'):
                        continue
                    data = archive.extract(name)
                    relative = pathlib.PurePosixPath(name)
                    if relative.is_absolute() or '..' in relative.parts:
                        raise ValueError(f'Unsafe archive name: {name}')
                    target = directory / relative
                    target.parent.mkdir(parents=True, exist_ok=True)
                    if entry[-1] == 'n':
                        link = data.rstrip(b'\0').decode('utf-8')
                        if pathlib.Path(link).is_absolute() or not (target.parent / link).resolve().is_relative_to(directory):
                            raise ValueError(f'Unsafe archive symlink: {name}')
                        target.symlink_to(link)
                        continue
                    if not data.startswith(b'\x7fELF'):
                        continue
                    target.write_bytes(data)
                    files.append(target)
                    internal.append(target)
                if not internal:
                    raise ValueError(f'No embedded ELF libraries in {binary}')
            for path in files:
                check_architecture(path, args.deb_arch, args.rpm_arch)
            check_bundled_versions(files, internal, directory)
            debian = directory / 'debian'
            debian.mkdir()
            (debian / 'control').write_text('Source: firestaff\n\nPackage: firestaff\nArchitecture: any\n')
            shlibs = ''
            symbols = ''
            for path in internal:
                name = soname(path)
                if name:
                    match = re.fullmatch(r'(.+)\.so\.(.+)', name)
                    if not match:
                        match = re.fullmatch(r'(.+)-(\d.*)\.so', name)
                    # dpkg-shlibdeps itself ignores unversioned private SONAMEs.
                    if match:
                        shlibs += f'{match[1]} {match[2]} firestaff\n'
                    else:
                        # Tcl/Tk use unversioned SONAMEs, outside shlibs syntax.
                        # Describe their real exports as private package symbols.
                        symbols += f'{name} firestaff #MINVER#\n'
                        for line in run('readelf', '--wide', '--dyn-syms', str(path)).splitlines():
                            columns = line.split()
                            if (len(columns) >= 8 and columns[0].endswith(':')
                                    and columns[4] in ('GLOBAL', 'WEAK') and columns[6] != 'UND'):
                                symbol = columns[7].replace('@@', '@')
                                symbols += f' {symbol if "@" in symbol else symbol + "@Base"} 0\n'
            local = debian / 'shlibs.local'
            local.write_text(shlibs + sdk_shlibs)
            private_control = directory / 'DEBIAN'
            private_control.mkdir()
            (private_control / 'control').write_text('Package: firestaff\nVersion: 0\nArchitecture: any\n')
            (private_control / 'symbols').write_text(symbols)
            command = ['dpkg-shlibdeps', '-O', '-xfirestaff', '-S' + str(directory), '-L' + str(local)]
            command += ['-l' + str(parent) for parent in sorted({p.parent for p in internal})]
            command += ['-e' + str(path) for path in files]
            output = subprocess.check_output(command, cwd=directory, text=True)
            depends = next(line.split('=', 1)[1] for line in output.splitlines()
                           if line.startswith('shlibs:Depends='))
            deb.update(part.strip() for part in depends.split(',') if part.strip())
            # RPM auto-generation cannot see inside a one-file archive. Subtract
            # only this archive's own symbol/SONAME provides, not other editors'.
            required = set(run(args.rpmdeps, '--requires', *map(str, files)).splitlines())
            provided = set(run(args.rpmdeps, '--provides', *map(str, internal)).splitlines()) if internal else set()
            rpm.update(required - provided)
            with binary.open('rb') as stream:
                digest = hashlib.file_digest(stream, 'sha256').hexdigest()
            inventory.append({'input': str(binary), 'sha256': digest,
                              'part': 'payload' if embedded else 'startup',
                              'embedded_elf_count': len(internal),
                              'debian_depends': depends,
                              'rpm_external_requires': sorted(required - provided),
                              'rpm_bundled_provides': sorted(provided)})
    # Preserve the codec runtime policy even when the optional build omits Vorbis.
    deb.add('libvorbisfile3')
    # Keep the strongest lower bound when several independent ELF groups need libc.
    strongest, other = {}, set()
    for dependency in deb:
        match = re.fullmatch(r'([a-z0-9+.-]+) \(>= ([^)]+)\)', dependency)
        if not match:
            other.add(dependency)
            continue
        package, version = match.groups()
        if package not in strongest or subprocess.call(
                ['dpkg', '--compare-versions', version, 'gt', strongest[package]]) == 0:
            strongest[package] = version
    other.update(f'{package} (>= {version})' for package, version in strongest.items())
    (args.output_dir / 'debian.depends').write_text(', '.join(sorted(other)) + '\n')
    (args.output_dir / 'rpm.requires').write_text('\n'.join(sorted(rpm)) + '\n')
    (args.output_dir / 'analysis.json').write_text(json.dumps(inventory, indent=2) + '\n')
    (args.output_dir / 'sdl.version').write_text(sdl + '\n')
    (args.output_dir / 'ttf.version').write_text(ttf + '\n')


if __name__ == '__main__':
    main()
