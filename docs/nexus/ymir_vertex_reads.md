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

## Affine matrix composition

The retail SH-2 routine at `0x06088c72` composes row-major 3x4 matrices.
Its caller at `0x06089ca2` passes the parent matrix in R4, the stack
matrix in R5 and the destination in R6. The routine uses three signed
MAC.L operations and XTRCT for each coefficient. Translation includes
the parent translation. The C helper uses checked 64-bit arithmetic and
rejects results outside signed 32-bit range.

In the Japanese retail frame 1605 capture, the last call targeting
`0x06097144` has R4=`0x060969d4` and R5=`0x06096ac4`. Composing the
capture-end WRAM matrices reproduces all 12 recorded output words. The
destination in the final dump also matches those writes. Input values
come from the end of the capture, so this check does not establish that
they were unchanged throughout the call. Earlier writes cannot safely
be used as a substitute for call-time input snapshots.

Use a Ymir debug capture with read-register tracing at
`0x06088c8a`, a complete write trace covering the destination at the
chosen frame, and a WRAM dump. Run the analyzer with the dump directory.

```sh
python3 scripts/analyze_nexus_ymir_matrix_compose.py /path/to/dumps \
  --frame 1605 --destination 0x06097144 --native-library /path/to/libprojection.so
```

The analyzer checks the Python and optional native results against the
recorded stores. Runtime instance ownership and viewport admission
remain unresolved.

## Scene node mesh ownership

The SH-2 read at `0x06089b3a` exposes the scene node in R13.
The node's word at offset 2 selects the rotation path and its long
words at offsets 12, 16 and 20 supply translation. Offset 24 points
to the runtime mesh header. The analyzer compares all vertex bytes and
the first eight bytes of each 12-byte face against hash-verified
Structure3 entries. The loader changes the final four face bytes, so
those bytes are excluded from this geometry comparison.

For Japanese retail frame 1605, 15 of 18 distinct observed node
addresses match a unique retail entry, covering nine runtime mesh
headers. For example, node `0x060677d4` points to the mesh matching
`LEV01.DGN` entry 9. The node and mesh bytes come from the capture-end
WRAM dump. This establishes a candidate mesh identity and does not
establish the call-time transform or material ownership.

```sh
python3 scripts/analyze_nexus_ymir_scene_nodes.py /path/to/dumps \
  /path/to/retail-source --frame 1605
```

The dump must include the complete read trace with register snapshots
at `0x06089b3a` and the final high WRAM image.

For the traversal-to-display link, capture read registers at
`0x06089c64` and writes covering `0x060969d4` through
`0x060971d3` in the same run. Add `--bind-calls` to the analyzer.
It pairs the previous node stored at `0x06089cd8` with the next
matrix call, and checks all 12 display-copy addresses at `0x0608d60e`.
The traversal and display use opposite slots within each pair.

In frame 1605, the node matching LEV01 entry 9 is associated with
the display copy at `0x06097174`. This is a slot association for that
capture. It does not by itself establish the projected vertices or
admit the viewport.

## Projection source and matrix pointer

A read trace at `0x0608ed2c` records the first MAC.L of the
projection routine. R1 and R5 identify the source vertex and R4
points 32 bytes into the matrix. The analyzer verifies the retail
file hash and finds the complete ordered vertex span in capture-end
WRAM before joining the observed addresses.

For Japanese retail frame 1605, all 117 vertices of LEV01 entry 9
were read with matrix pointer `0x06097144` in a complete zero-drop
trace. The master read 58 and the slave read 59. This binds the
vertex stream to a matrix address during the routine. The matrix
contents and final screen coordinates still require separate
verification.

```sh
python3 scripts/analyze_nexus_ymir_projection_sources.py /path/to/dumps \
  /path/to/retail-source --level 1 --entry 9 --frame 1605
```

## Pointer-bound projection against table writes

The bound-projection analyzer compares captured matrix stores with the
retail vertex stream and independently captured projected-table writes.
It requires complete traces and verifies the matrix store instruction
order. It can also check the compiled C projection helper.

For frame 1605, the fifth of nine captured matrices at `0x06097144`
reproduces all 117 projected-table words for LEV01 entry 9 at
`0x060615a0`. The table address comes from the separate face/read join.
The other eight candidates match zero words. The matrix and source
reads share a capture, while the table writes come from an independent
run. The matching words do not establish the order of stores and reads.

```sh
python3 scripts/analyze_nexus_ymir_bound_projection.py \
  --projection-dump /path/to/projection/dumps \
  --table-dump /path/to/vertex-table/dumps \
  --retail /path/to/retail-source --level 1 --entry 9 --frame 1605 \
  --matrix 0x06097144 --table 0x060615a0 --require-all
```

The C helper also exposes `nexus_v1_fixed_project_table` for an ordered
vertex stream. It validates capacity and every signed 16-bit coordinate
before writing X-high/Y-low words. With the verified frame-1605 matrix
and LEV01 entry 9 vertices, the native batch output matches all 117
independently recorded table words. It does not perform clipping,
visibility, material selection or scene admission.
## Player position and camera state

The player-state copy at `0x06010d00` reads the entity pointer from
`0x0606455c` and writes the three position words to `0x0604be38`.
Subsequent instructions adjust the vertical component. The call at
`0x06010d44` passes that state to the camera-state routine, which copies
it to `0x06097088`. The camera position at `0x0609707c` is a separate
field. The camera matrix routine reads that field at `0x0608a0f6`.

For the Japanese retail save, frame 1605 in independent control and Up
captures gives the following 16.16 player positions.

| Input | X | Y | Z |
| --- | --- | --- | --- |
| Control | `0x0024e000` | `0x0000e666` | `0x003b6000` |
| Up for 30 frames | `0x0024e000` | `0x0000e666` | `0x003ae800` |

The player-state writes match the camera-state copies and the final
entity X/Z words. Both captures have zero dropped read and write rows.
The camera-position field is zero in both captures. These observations
identify the player-position handoff for this save. They do not prove
movement rules, collision handling, camera offsets or general input
parity.

```sh
python3 scripts/analyze_nexus_ymir_player_state.py /path/to/capture/dumps
```

The analyzer checks the retail instruction bytes, complete trace receipts,
the final frame's three state writes, the entity pointer and final WRAM
values. The final dump cannot establish earlier frame values.

## Grid placement and observed movement

The placement routine at `0x0601abc0` writes entity X/Z at
`0x0601abfc` and `0x0601ac02`. It multiplies each signed grid word by
`0x14000`, adds the signed 16.16 product of the corresponding offset
long and `0x400`, then adds `0xa000`. The offset longs are at source
offsets 8 and 12. The C helper `nexus_v1_saturn_position` reproduces
these X/Z calculations with 32-bit wrapping. Height is handled separately.

For the control capture, the placement source contains grid words 29
and 47 and zero offsets. For Up, the Z offset is `-1966080`. The
native helper reproduces both final entity positions. A separate complete
write trace records 30 successive Z changes of `-0x400`, at VDP1 frames
1307 through 1336, followed by a constant position. The capture input
schedule uses emulator capture frames, which differ from VDP1 frame
numbers after loading a state.

```sh
python3 scripts/analyze_nexus_ymir_player_state.py /path/to/camera/dumps \
  --motion-dump /path/to/position-write/dumps \
  --position-library /path/to/native-position-library
```

The optional motion trace must come from the same deterministic input
sequence. The analyzer compares final positions across captures and
reports the observed changes. It does not infer collision rules or
generalize the observed step to other directions or states.

The placement-write analyzer joins each captured source record with the
entity X/Z writes at the same VDP1 frame. For the Up sequence, all 30
records match the native C calculation. The traces come from separate
deterministic runs.

```sh
python3 scripts/analyze_nexus_ymir_placement_writes.py \
  --placement-dump /path/to/placement/dumps \
  --entity-dump /path/to/entity/dumps \
  --position-library /path/to/native-position-library
```

## Projected face gathering

The primitive builder at `0x0608f0c2..0x0608f0e2` gathers four
packed projected vertices in face-index order. The C helper
`nexus_v1_fixed_face` validates all indices before writing the four
corners. It leaves clipping and winding to the later stages.

For LEV01 entry 9 in frame 1605, the native projection and gather
reproduce all 64 joined, ordered staging records for the bound table.
The projection matrix, table writes and staging records come from
separate deterministic captures. This comparison does not establish
the live read/write ordering or authorize VDP1 submission.

```sh
python3 scripts/analyze_nexus_ymir_face_gather.py \
  --projection /path/to/projection/dumps --table-dump /path/to/table/dumps \
  --face-dump /path/to/face-read/dumps --faces /path/to/face-join.csv \
  --retail /path/to/retail-source --level 1 --entry 9 --frame 1605 \
  --matrix 0x06097144 --table 0x060615a0 --library /path/to/native-library
```

## Primitive corner ordering

The native helper `nexus_v1_fixed_face_order` reproduces the corner
selection at SH-2 addresses 0x0608f37e through 0x0608f4ca. It uses
the captured screen bounds, signed packed coordinates and the original
corner permutations. A horizontal primitive outside the bounds produces
the original sentinel.

The independent control and Up write traces contain 632 and 600 complete
faces respectively. All 1,232 ordered outputs match the native helper.
The traces do not exercise the horizontal sentinel, which has a unit test.
This comparison does not establish command submission or final rasterization.

```sh
python3 scripts/analyze_nexus_ymir_face_order.py \
  --dump /path/to/ymir/dumps --library /path/to/native-library
```

## Structure3 mesh adapter

The fixed projection module accepts a validated `Nexus_V1_DgnMesh` and
projects its vertices into caller-owned storage. It can gather and order a
face from the mesh's original corner indices. The caller must supply the
instance matrix and screen bounds. The adapter does not authorize raster
submission or infer a live instance matrix.

The face-gather analyzer can also verify the adapter against the original
retail mesh. Build a test library with the probe and pass `--verify-mesh`
alongside the existing analyzer arguments.

```sh
cc -std=c11 -shared -fPIC -Iinclude \
  tests/nexus_v1_fixed_projection_probe.c \
  src/nexus/nexus_v1_fixed_projection.c src/nexus/nexus_v1_dgn_mesh.c \
  -o /path/to/mesh-library
```

For LEV01 entry 9, all 117 projected vertices and 64 joined faces
passed the adapter comparison. The ordering check compares the adapter
against the native ordering helper using the original source indices.
The separate staging and ordering traces establish the captured
intermediate results. No live draw or scene ownership is proven here.

## Angular step

The source-state trace records the SH-2 angular step at 0x06018c04 through
0x06018c36. The native helper applies the signed rate and tick product,
limits it using the remaining angular word, and wraps the heading.

The Left and Right capture contains 60 complete steps. With the captured
rate and remaining values and a tick multiplier of one, every heading
and remaining-word store matches. Input decoding, acceleration and
collision handling remain separate and unverified by this comparison.

```sh
python3 scripts/analyze_nexus_ymir_turn_step.py \
  --dump /path/to/ymir/dumps --library /path/to/native-library \
  --initial-heading 0x8000 --ticks 1
```

## Scene-plan projection

The scene planner can project the selected source mesh with an explicitly
supplied instance matrix and screen bounds. The projection receipt contains
the selected face's ordered corners and the projected vertex count. It
always leaves drawing disabled. The caller must establish the matrix's
instance ownership before using this path.

The scene-plan test exercises the source-bound LEV01 mesh with a degenerate
test matrix to check the plumbing and rejection of zero depth. The matrix
is a test input and does not establish a retail camera transform.
