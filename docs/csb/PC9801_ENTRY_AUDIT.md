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
