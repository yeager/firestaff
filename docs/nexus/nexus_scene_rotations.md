# Nexus scene node rotations

The scene traversal at `0x06089a80` reads a 36-byte big-endian node.
The word at offset 2 selects the order of the three angle words at
offsets 4, 6 and 8. The translation words begin at offset 12. The
addresses at offsets 24, 28 and 32 are retained as Saturn addresses for
the mesh, sibling and child.

`nexus_v1_scene_node_decode` decodes this record without dereferencing
Saturn addresses. The rotation operations retain the values 4, 5 and 6
written by the traversal to the SCU DSP input port. Kinds 0 through 5
follow the six branches at `0x06089b50`. Other kinds skip the rotation
calls in that branch. The operation values do not establish the resulting
matrix or visibility.

`nexus_v1_scene_node_dsp_inputs` combines the decoded node and the
retail `DM.BIN` table into sixteen node-local words. Translation and
operation 3 come first. Each rotation contributes cosine, sine, sine
and the operation code. The function leaves its
output untouched when the input is invalid. The resulting words match
the recorded port writes for all 18 observed nodes.

Japanese retail frame 1605 contains 18 observed nodes and 54 rotations.
All 18 nodes have kind 0. The native decoder matches the captured angles
and port writes for those nodes. The other five orders come from the
disassembled branches and are covered by decoder unit tests.

With a complete Ymir capture of the DSP input trace, run

```sh
python3 scripts/analyze_nexus_ymir_scene_rotations.py CAPTURE_DUMPS DM.BIN --frame 1605
```

Pass `--native-library PATH` for a library containing both the scene-node
and SH-2 trigonometry helpers. Node fields are read from capture-end WRAM,
so captures with modified nodes can fail the comparison.

## Scene traversal order

The traversal recurses into the child at `0x06089ce0` and then follows
the sibling loaded at `0x06089cec`. `nexus_v1_scene_node_walk` walks an
immutable Saturn memory view in that order. It rejects invalid pointers,
repeated addresses and trees larger than 4096 nodes. The count can be
queried before allocating the output buffer.

For Japanese retail frame 1605, starting at `0x06049b10` produces the
same 18 rotating nodes in the same order as the SH-2 trace. Verify the
order with `--root 0x06049b10` and `--native-library PATH` on the command
above. This comparison uses capture-end node links and does not establish
that the links were unchanged during traversal.

## Matrix composition and DMA evidence

`nexus_v1_scene_node_transform` applies the node translation and then each
rotation to the parent matrix. Each operation stores its signed 16.16 result
before the next operation. `nexus_v1_scene_node_transforms` walks the hierarchy
and carries each computed matrix to its children. The caller supplies the
initial parent matrix, the immutable memory view and the original `DM.BIN`.
The output includes each node's Saturn address, mesh address and parent address.

The Ymir fork's `--trace-scu-dsp-dma-frame-range BEGIN:END` option records DMA
starts and transferred words with zero-drop receipts. Capture the SH-2 reads
at `0x060426d2` and writes to `0x05fe008c..0x05fe0090` in the same frame.
Then run

```sh
python3 scripts/analyze_nexus_ymir_scene_dma.py CAPTURE_DUMPS DM.BIN \
  --frame 1605 --root 0x06049b10 --native-library PATH
```

The library must contain the scene-node, SH-2 trigonometry and fixed-projection
sources. Japanese retail frame 1605 has 19 DMA pairs and 456 transferred words.
The 18 scene nodes account for 432 matrix words. Their native hierarchy results
match all 216 output coefficients, and 17 child inputs match the preceding
parent outputs. The initial parent matrix is taken from the first scene DMA
read. Observed nonzero rotations cover operation 5. Operations 4 and 6 follow
the DSP instruction interpretation and still need nonzero retail captures.
The capture does not establish visibility or rendering admission.

## Source mesh matching

`nexus_v1_scene_mesh_match` compares a captured mesh against a single
Structure3 payload. The caller must verify the DGN source identity. The
comparison uses all vertex bytes and the first eight bytes of each face.
The loader changes the remaining four face bytes. A match identifies
geometry only. Multiple matches are reported as ambiguous, and material,
visibility and instance ownership remain unproven.

Build a shared library from `src/nexus/nexus_v1_scene_mesh_bind.c` with
`include` on the include path. Pass `--native-library PATH` to
`scripts/analyze_nexus_ymir_scene_nodes.py` to compare native results
against the independently indexed and hash-verified retail files.
Japanese retail frame 1605 has 15 matching meshes among 18 nodes.
The remaining three do not match the retail index.

## Camera matrix

The camera routine at `0x0608a09c` reads the camera state at
`0x0609707c`. It changes the Z basis, applies the first translation,
rotates in the selected order, and applies the negated origin translation.
The first two source angles are negated before the trigonometric lookup.
The third is passed unchanged.

`nexus_v1_scene_camera_decode` reads the 36-byte state block.
`nexus_v1_scene_camera_transform` accepts the initial DMA matrix and
returns the resulting signed 16.16 matrix. It rejects arithmetic overflow.

Pass `--verify-camera` with `--native-library PATH` to
`scripts/analyze_nexus_ymir_scene_dma.py` to compare the camera matrix with
the recorded DMA output. The state is read from capture-end WRAM, so the
comparison requires a capture in which that state remains unchanged.
Japanese retail frame 1605 matches all 12 camera coefficients.
The six rotation orders were also checked using generated inputs with
Ymir's SCU DSP. Those inputs support arithmetic verification only.

## Camera-space scene transforms

`nexus_v1_scene_view_transforms` composes the camera matrix with each
scene-node matrix. It retains the node, parent and mesh addresses and
leaves visibility and drawing undecided.

The scene-chain analyzer compares these matrices and projected vertices
with SH-2 writes. Build a shared library from the scene-view, camera,
scene-node, fixed-projection and SH-2 trigonometry sources, then run

```sh
python3 scripts/analyze_nexus_ymir_scene_chain.py \
  --scene SCENE_DMA_DUMPS --projection PROJECTION_DUMPS \
  --dm-bin DM.BIN --retail RETAIL_DIRECTORY --repo REPOSITORY \
  --library NATIVE_LIBRARY --frame 1605 --root 0x06049b10 \
  --require-node 0x060677d4
```

For Japanese retail frame 1605, the camera and 18 scene matrices match
the DSP capture. The camera-space matrix for node `0x060677d4` matches
the SH-2 matrix stores, and all 117 projected vertices match the
recorded table for LEV01 entry 9. The DMA and projection captures are
separate runs. The comparison does not establish temporal ownership,
visibility, VDP1 submission or final VDP composition.

Add `--verify-commands --require-command-faces 64` to compare ordered
corners with the VDP1 command trace in the scene capture. The trace must
have a complete receipt with zero dropped rows. For the same LEV01 entry 9
node, 64 of its 84 faces have unique matching command corners. The remaining
20 have no exact command-corner match. Corner equality alone does not
establish command ownership, texture state, visibility or final composition.
