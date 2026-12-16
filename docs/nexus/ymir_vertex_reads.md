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
