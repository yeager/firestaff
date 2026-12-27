# PC-9801 entry control-flow audit

The original PC-9801 CSB 3.1 `CSB.EXE` launcher contains a load module with
both code and data. A linear disassembly of fixed-size windows can start
inside an instruction or decode data as code. The entry audit starts at
the MZ header's CS:IP and follows direct near transfers within that initial
code segment. It reports candidate boundaries for subsequent pcrecomp work.

Extract CSB.EXE locally from the authorized original HDM. With Capstone
installed, run

```sh
python3 tools/audit_csb_pc9801_entry.py --exe /path/to/CSB.EXE
python3 tools/audit_csb_pc9801_entry.py --exe /path/to/CSB.EXE --list-boundaries
```

These commands audit the launcher only. ReDMCSB `COMPILE.H` lines 519-526
identify `CSB.EXE` as `C02_LAUNCHER` and `CSBGAME` as `C03_GAME`.
The optional list gives load-module offsets and instruction sizes. The tool
validates the original load-module SHA-256, MZ image bounds and relocation
table. Relocations in ordinary immediate or displacement operands preserve
instruction boundaries. Relocations affecting control transfers or encoding
bytes stop that path. Use `--max-instructions N` to bound discovery.

This is static candidate discovery. Conditional branches are explored in both
directions, calls and interrupts are assumed to return, and indirect transfers
and returns terminate their paths. It does not resolve other code segments,
self-modifying code, runtime data, DOS services or PC-9801 hardware. A candidate
boundary is not proof of execution. Use an emulator trace to establish actual
execution before interpreting pcrecomp comparisons as runtime evidence.

The local original 3.1 executable produced entry 0000:0000, 2,856 candidate
boundaries, 13 unresolved indirect transfers, 33 assumed-return interrupts
and 71 returns/stops with Capstone 5.0.9. The instruction limit was not reached.
No original bytes or captured media are stored in the repository. The existing
`verify_csb_pcrecomp.py` remains a separate differential instruction check.

## Compare selected candidates

The bounded differential wrapper selects distinct, unrelocated candidate
instructions that the local pcrecomp harness accepts individually. It
rechecks the selected instruction and vector counts because the upstream
harness can exit successfully with no comparisons.

```sh
python3 tools/verify_csb_pcrecomp_reachable.py \
  --pcrecomp /path/to/pcrecomp --exe /path/to/CSB.EXE \
  --work-dir /path/to/private/build --limit 8 --vectors 2
```

The local checkout, Capstone, Unicorn and a C compiler are required. The
work directory must already exist and is used for temporary files containing
original bytes. `--scan-limit` bounds the candidate search. The wrapper uses
the same temporary checksum and CS-override adjustments as the window check.
It preserves the standalone window checker.

With the original 3.1 load module, eight instructions at offsets 0x8, 0xc,
0x10, 0x16, 0x19, 0x1d, 0x21 and 0x25 produced 16 agreeing vector pairs.
These are isolated instruction tests with synthetic register and memory
values. The harness excludes control transfers and other unsupported
instructions. It does not execute the program or validate video output.

## Packed game and character-generator evidence

The original 3.1 HDM also contains `CSBGAME`, the packed game. The earlier
launcher comparisons do not cover it. The game is an LZ91 MZ, 96,994 bytes,
SHA-256 `3c7c1cbe86af08dd23d628ac2e23c956369f96c357055949ace75b58de57889b`.
The bounded module decoder yields 169,308 bytes, SHA-256
`f153caaa94b6ac8db4e7c76b8d9e2c8b9335d529281af66c26f2e70b1464bec3`.
The local pcrecomp LZEXE unpacker independently produced a matching module
with 2,629 relocations and entry 0000:0000. Its first eight selected
unrelocated entry candidates passed 16 synthetic Unicorn/C vector pairs.
This is isolated instruction agreement, with the same temporary harness
adjustments described above.

Run the bounded static port diagnostic on the locally extracted game

```sh
python3 tools/audit_csb_pc9801_game_ports.py --game /path/to/CSBGAME
```

It finds one ordered port-operation byte candidate at module offset 0x25551.
Disassembly around that offset shows writes to A3h and A1h, followed by
writes to A5h and reads from A9h. ReDMCSB `NEC816.C` lines 2730-2737
documents those ports as the PC-98 character generator, and lines 2773-2797
show a related character-pattern read loop. The original candidate also
writes two bytes per loop iteration, so it is not established as the exact
same routine. The source video driver vector at `NEC816.C` lines 2915 onward
and calls through `G2156_VideoDriver` in `NECIO.C` identify the dispatch
boundary to investigate. Neither the byte pattern nor a static entry walk
proves an interrupt fired or a frame was rendered.

The diagnostic pins the original edition and uses the existing bounded
in-memory LZ91 reader. It writes no decoded media. A PC-98 emulator trace
through driver initialization, interrupt installation and video writes,
followed by a matched Firestaff frame, remains necessary. The current CSB
runtime does not admit PC-98 as a supported architecture.
