# pcrecomp assessment for DOS reference analysis

Reference revision:
[`a23ba8b9f765946714590b475222050608df9bfa`](https://github.com/sp00nznet/pcrecomp/tree/a23ba8b9f765946714590b475222050608df9bfa).
This is an optional analysis tool, not a Firestaff runtime dependency.

## Verified tool boundary

A local synthetic 45-byte MZ program passed the pinned `Decoder` and
`Analyzer` checks:32-byte header,13-byte resident image,7 instructions and
one function spanning file offsets32–45. Decoded raw bytes exactly matched
the authored instructions. A short header, invalid signature and truncated
declared image were rejected. Both actual command-line entry points also
passed. This did not read an original executable or execute the instructions.

Only Python3 and these two public files were needed:

| File | SHA-256 |
| --- | --- |
| `tools/disasm/decode16.py` | `32e768f0c2d4ee691260670569b3108ac03c21cb1d319bdd6c0e9a50a25b3cac` |
| `tools/disasm/analyze.py` | `b44e56f15971e0a8a452b43686aff0910548563e5978ff67bd0479b27dea8f5e` |

To reproduce the fixture in task scratch, using the pinned tool checkout:

```python
import struct
from pathlib import Path
code = bytes.fromhex("55 89 E5 B8 FF 7F 05 01 00 89 EC 5D C3")
header = struct.pack("<14H", 0x5A4D, 45, 1, 0, 2, 0, 0xFFFF,
                     0, 0xFFFE, 0, 0, 0, 0x1C, 0) + bytes(4)
Path("synthetic.mz").write_bytes(header + code)
```

```bash
python3 /path/to/pcrecomp/tools/disasm/decode16.py synthetic.mz --resident
python3 /path/to/pcrecomp/tools/disasm/analyze.py synthetic.mz -v
```

Expected instructions are `push bp; mov bp,sp; mov ax,7FFF; add ax,1;
mov sp,bp; pop bp; ret`. The `--resident` option matters: the default decoder
starts at file offset0 and would interpret the MZ header as instructions.

## Remaining original-program work

The [pipeline](https://github.com/sp00nznet/pcrecomp/blob/a23ba8b9f765946714590b475222050608df9bfa/docs/PIPELINE.md)
offers a 16-bit decoder, function analysis and a lifter. This makes bounded
DOS PC34 function analysis a candidate for resolving specific source/binary
questions. First authenticate the exact consumed program and its format,
segments, relocations and overlays. Keep original program bytes and generated
reference output private; never transfer game media or BIOS to another host.
The synthetic check does not establish a DM1 function mapping or binary parity.

The supplied [16-bit startup](https://github.com/sp00nznet/pcrecomp/blob/a23ba8b9f765946714590b475222050608df9bfa/runtime/recomp16/startup.c)
contains Civilization-specific startup/segment assumptions. The
[lifter](https://github.com/sp00nznet/pcrecomp/blob/a23ba8b9f765946714590b475222050608df9bfa/tools/lift/lift16.py)
has explicit unsupported-instruction cases. Neither may silently stand in for
an admitted DM1 runtime. The optional
[instruction differential test](https://github.com/sp00nznet/pcrecomp/blob/a23ba8b9f765946714590b475222050608df9bfa/tools/lift/difftest16.py)
requires additional dependencies and has not been run here.

This x86/MZ check does not apply to Atari/Amiga CSB. Identify DM2's actual
edition and executable format before selecting any pcrecomp frontend; retain
the matching SKProject source contract independently.
