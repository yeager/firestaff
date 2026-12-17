# Nexus relocated scene directory

The Japanese frame 8037 WRAM capture contains the LEV00 Structure3
directory at `0x060d0564`. Its 19 entries point to mesh headers in the
relocated payload. The four pointer fields in each header resolve to the
corresponding retail offsets relative to that directory.

The scene root is at `0x06049b10` in this capture. In DM.BIN, the startup
path at `0x06012ba4` calls `0x0601690e` and stores its result at
`0x06012bb8`. The reset path returns the node array base
`0x06067634`. The construction routine uses 52-byte records and writes
the sibling and child links at `0x06016a4c` and `0x06016a52` through
`0x06016a58`. The runtime population and subsequent mutations still
require verification.

The directory binder checks the relocated directory and headers, then
compares the selected mesh vertices and source face fields. The bound
projection API extracts the corresponding retail mesh and checks its
normals before projecting. The caller must authenticate the DGN and
supply the directory for the same memory snapshot. A successful
projection grants no material or draw permission.

## Verification

Run the `nexus_bound_projection_real` CTest with the title camera evidence
variables described in [Nexus title scene camera](nexus_title_scene_camera.md).
The verifier checks the capture and retail hashes. Of 62 scene nodes,
59 bind and project to 532 faces, two reference external meshes and one
is meshless. Corrupt directory and vertex data are rejected.

The projected face count verifies integration with the native projector.
Independent vertex and pixel parity, live directory discovery and scene
construction remain separate work.

## Captured vertex comparisons

The frame-1605 verifier binds LEV01 vertex streams through the relocated
directory and compares native fixed-point projection with SH2 table
stores. Read-register snapshots identify the source stream, matrix slot
and output table. Matrix stores provide the candidate transforms.

Entries 9, 11 and 12 reproduce 117/117, 39/39 and 24/24 vertices with
one best matrix candidate each. Other groups can be tied or partial.
The comparison uses sets of observed values per address, so temporal
ownership remains unresolved. The title frame 8037 capture lacks the
projected-table stores needed for the same independent comparison.

Run `nexus_captured_vertices_real` with
`FIRESTAFF_NEXUS_VERTEX_CAPTURE` pointing to the frame-1605 dump
directory and `FIRESTAFF_NEXUS_VERTEX_LEV01` pointing to LEV01.DGN.
The verifier pins the source and trace hashes and checks trace receipts.

## Flat source placement

The bounded flat-placement decoder follows a Structure1B grid cell to
Structure1A and its Structure3 index. The SH2 stores at
`0x06012ff8` through `0x06013032` establish the translation calculation
using the grid stride, cell-center offset and signed source offsets.
The decoder retains the source angle words and grid rotation. It accepts
Structure1A kind 0 and four flat, zero-height corners.

Twenty-five captured title nodes match the decoded source index, position
and angles. The observed grid rotations include all four values. The
remaining 34 directory-bound nodes reference procedural mesh entries
outside this direct Structure1A subset. Their construction remains open.
The decoder does not construct links or establish the complete scene root.

Run `nexus_flat_placement_real` with the title camera evidence
variables. The test checks the retail and WRAM hashes and rejects
out-of-range coordinates.
