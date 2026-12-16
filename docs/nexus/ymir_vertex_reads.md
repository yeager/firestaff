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
