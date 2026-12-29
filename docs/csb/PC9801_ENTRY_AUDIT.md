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

## NEC16 video initialization

The HDM also contains a separate `NEC16` driver. ReDMCSB
`COMPILE.H` lines 534–537 identify it as `C21_NEC16`. Its packed SHA-256
is `05ad75081685844bd8628972ccae74a5fdce09078b4a90749fa7cd4e00c87a8b`.
Its decoded module is 13,698 bytes, SHA-256
`c6c1059b26860218e0e77b0f747bcfb851cc6da547f212a094462742888e309a`.
The local pcrecomp unpacker independently reconstructed 70 relocations.

```sh
python3 tools/audit_csb_pc9801_video_init.py --driver /path/to/NEC16
```

With Capstone, the diagnostic finds the source-defined sequence at module
offset 0x2e83. Its bounded direct-transfer walk reaches the sequence from
the driver entry, including a far call from 0000:00e7 to 0031:2b41.
The relative segment values assume the load base is zero. Calls and interrupts
are assumed to return, conditional branches are explored both ways, and
indirect transfers are not resolved. This is a candidate path, not execution.

The sequence matches ReDMCSB `NEC816.C` lines 2972–2981. It requests
graphics display through INT 18h with AH=40h, graphics mode with AH=42h
and CH=C0h, hides the cursor with AH=12h, then writes 1 to port 6Ah to
enable 16-color mode. The same source installs the video driver vector at
interrupt FFh at line 3016, and `NECIO.C` retrieves it at line 3590.
The vector installation and subsequent game calls still need an emulator
trace. The static path does not prove that the BIOS accepted the requests.

Five unrelocated instructions in this sequence at offsets 0x2e83, 0x2e87,
0x2e89, 0x2e8d and 0x2e91 passed 80 isolated pcrecomp/Unicorn vector
pairs using the temporary harness corrections described above. The
interrupts and port write were excluded from those differential tests.
Three synthetic diagnostic tests passed. No PC-98 framebuffer or matched
Firestaff frame was captured.

### Video vector installation candidate

The same diagnostic follows the NEC16 direct-transfer path to a far call
at module offset 0x2f0e. Its preceding instructions push the data segment,
offset 0x4ee and vector number FFh. The relocated call targets 02fa:0017,
whose helper loads AH=25h, AL from the vector argument and DS:DX from the
pointer argument before INT 21h at module offset 0x2fc3. This agrees with
the source `setvect(C255_DM_VIDEO_INTERRUPT, &G8141_apc_VideoDriverVector)`
at `NEC816.C:3016` and the FFh definition in `DEFS.H:4336`.

The startup data segment plus that pointer identifies module offset 0x34be.
All 21 vector slots have relocated far pointers into the module; the final
four share a target, as in the source vector at `NEC816.C:2917–2947`.
The source identifies the table as the video driver interface. The game
retrieves it using `getvect` in `NECIO.C:3590`. The diagnostic checks
the table shape and candidate path, not DOS vector state or a game call.

Four unrelocated instructions at offsets 0x2f06, 0x2f0a, 0x2fba and
0x2fbc passed 64 isolated pcrecomp/Unicorn vector pairs. The DOS interrupt
and far call were excluded. Four focused tests passed with Capstone.
An emulator trace must still establish vector installation, retrieval and
dispatch during a real game launch.

## Additional isolated CSB load-module windows

The window checker accepts repeatable `--offset` arguments and an existing
private `--work-dir` for temporary original bytes. Without offsets it retains
the original four windows. Each selected 0x400-byte window must fit in the
authenticated load module.

```sh
python3 tools/verify_csb_pcrecomp.py --pcrecomp /private/pcrecomp \
  --exe /private/CSB.EXE --work-dir /private/build \
  --offset 0x1400 --offset 0x1800
```

The two additional local windows compared 2,016 and 1,808 instruction/vector
pairs respectively, with no differences. These are isolated pcrecomp
instruction checks, with the documented harness adjustments. They do not
establish execution of the full program or video parity.

## Additional vector check at 0x1400

The reachable-candidate wrapper was run again against the local original
CSB.EXE with `--start-offset 0x1400 --limit 8 --vectors 4`, using pcrecomp,
Capstone 5.0.9 and Unicorn 2.1.4. The selected offsets were 0x1408, 0x140b,
0x140e, 0x1410, 0x1417, 0x1419, 0x141f and 0x1424. All 32 isolated
instruction/vector pairs agreed. This adds synthetic instruction coverage
only. It does not establish that the launcher executes those paths or that
the PC-9801 framebuffer matches Firestaff.
