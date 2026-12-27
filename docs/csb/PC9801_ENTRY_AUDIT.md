# PC-9801 entry control-flow audit

The original PC-9801 CSB 3.1 MZ executable contains a load module with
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
