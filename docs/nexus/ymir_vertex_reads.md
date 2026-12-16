# Nexus projected-vertex table reads

The retail SH-2 routine at `0x0608f0c2` reads a long from the projected
vertex table at `r3 + r0`. The preceding instructions load the first face
index and multiply it by four. The face cursor `r7` has advanced two bytes.
The corresponding staging record is written before the later read at
`0x0608f364`.

The read analyzer joins two deterministic Ymir runs by CPU and face pointer
for one VDP1 frame. It accepts only pointers appearing once in both inputs,
and checks the observed address, index and cursor. The face input is the
output of the existing retail face-to-command join. For frame 1605, 100 of
138 staging records have a unique matching read, including 77 with a retail
source binding. The other 38 are missing or ambiguous.

The read trace does not record the value returned by the memory access.
The staged first coordinate is therefore a candidate correspondence. This
analysis does not prove a live table value, a camera transform, or renderer
admission. The table can be reused between objects, so an end-of-run RAM dump
cannot establish the value at the earlier read.

```sh
python3 scripts/analyze_nexus_ymir_vertex_reads.py \
  --reads /path/to/dumps/sh2-memory-read-register-snapshots.csv \
  --faces /path/to/face-to-command-final.csv \
  --frame 1605 --output /path/to/vertex-read-join.json
```

The input captures and retail data remain outside the repository. The
read trace is from the `0x0608f0c2` run and the face join uses the
`0x0608f364` run described in the Ymir capture receipt.

## Projected-table write comparison

The paired movement capture includes the retail projection routine's X and Y
stores at `0x0608edd2` and `0x0608ee3e`. The write analyzer requires a complete
zero-drop receipt and pairs the two word stores in each CPU's trace order.
It compares each staged corner against writes to the corresponding table
address in the same VDP1 frame.

For the neutral control at frame 1605, all 400 corners of the 100 uniquely
joined faces match a written value. For 351 corners the writer and reader
have the same CPU label. The other 49 have a matching write from the other
CPU. The captures do not establish ordering between reads and writes, so
these matches do not establish the value returned at read time.

The optional retail comparison verifies DGN hashes and face indices, then
fits projective hypotheses to connected, internally consistent vertices.
For `LEV01.DGN` entry 9, the two CPU groups contain 51 and 42 vertices. Their
held-out maximum errors are approximately 0.69 and 0.74 pixels. These fits
do not establish the runtime matrix or authorize rendering.

```sh
python3 scripts/analyze_nexus_ymir_projected_writes.py \
  --reads /path/to/reads/sh2-memory-read-register-snapshots.csv \
  --faces /path/to/face-to-command-final.csv \
  --writes /path/to/control/dumps/sh2-memory-write-trace.csv \
  --receipt /path/to/control/dumps/sh2-memory-write-trace-bundle.txt \
  --frame 1605 --retail-data /path/to/retail-source \
  --firestaff-repo . --output /path/to/report.json
```

## Captured matrix projection

The optional matrix comparison reconstructs the twelve words written to
`0x06097144` by the retail matrix routine. The Firestaff helper evaluates
three 16.16 dot products plus translation. It follows the observed SH-2
division and multiply sequence by dividing `256 << 32` by depth with signed
truncation, then taking the high 32 bits of each signed product. It rejects
arithmetic overflow and zero depth. It does not implement clipping or select the active instance.

For the neutral frame 1605, the unique best captured matrix gives zero error
on 51 master-labelled and 42 slave-labelled source vertices of `LEV01.DGN`
entry 9. Both groups select matrix index 4 in trace reconstruction order.
Using the same source indices and table base with the independent Up capture,
the corresponding Up matrix produces all 93 observed table values. This
cross-run check inherits the neutral source bindings and does not establish
read/write ordering or prove arbitrary scene ownership.

Build the C helper as a shared library and pass it with `--native-library`
to compare it against the reference for every candidate vertex. For example
on Linux the following command builds the helper outside the repository.

```sh
cc -std=c99 -shared -fPIC -Iinclude src/nexus/nexus_v1_fixed_projection.c \
  -o /path/to/libprojection.so
```

Add the following options to the projected-table comparison above. The matrix
and validation receipts must each describe a complete zero-drop trace.

```sh
  --matrix-writes /path/to/control-matrix/dumps/sh2-memory-write-trace.csv \
  --matrix-receipt /path/to/control-matrix/dumps/sh2-memory-write-trace-bundle.txt \
  --validation-writes /path/to/up-vertices/dumps/sh2-memory-write-trace.csv \
  --validation-receipt /path/to/up-vertices/dumps/sh2-memory-write-trace-bundle.txt \
  --validation-matrix-writes /path/to/up-matrix/dumps/sh2-memory-write-trace.csv \
  --validation-matrix-receipt /path/to/up-matrix/dumps/sh2-memory-write-trace-bundle.txt \
  --native-library /path/to/libprojection.so
```

The neutral traces are from the face-selection and movement captures. The Up
traces are from the paired movement vertex-table and matrix-writer captures.
The helper is compiled into the Nexus library, but the viewport remains gated
until the runtime matrix and source-instance ownership are established.
