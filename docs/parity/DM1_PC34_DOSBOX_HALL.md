# PC34 Hall full-screen RGB regression

The English DOS 3.4 game ran in DOSBox-X 2026.08.02 (e522642)
with `machine=svga_paradise`, `core=normal`, `cycles=fixed 12000`,
surface output and `DM -vv -sn -pm`. Three private captures show the
Hall before recruitment. Every 2×2 block of each 640×400 capture
contained four equal RGB triples. Taking one triple per block produced
320×200 frames without filtering, cropping or recoloring.

The reference checksums below come from the captures. Each normalized
frame was also compared byte for byte with the corresponding Firestaff
Original rendering, including the movement arrows and black borders.
All 64,000 pixels matched in each pair.

| Map 0 pose | View | MD5 of 192,000 row-major RGB bytes |
| --- | --- | --- |
| (1,3,S) | Corridor | `809e98741a7182297ae7607427dea461` |
| (1,3,W) | Wall | `d3b06e660cc11a829bf8d3819f303f66` |
| (1,3,N) | Door | `60d5cdafe8ecd270b535c4adbdb5724f` |

The [earlier door study](DM1_PC34_HALL_DOOR_FRAME_FLIP_2026-12-22.md)
documents the D1C right frame in ReDMCSB DUNVIEW.C F0124:7887–7892.
The new check uses the native PC34 map palette and the indexed renderer's
RGB expansion for the entire screen. It discards alpha only.

## Scope and reproduction

The camera coordinates and directions were selected by matching rendered
candidates to the captures. The test sets the initial pose directly, then
uses native right and left turn inputs to visit the three views and return.
It does not replay the original approach to this position or establish
forward movement, timing, cursor overlay, Modern rendering or other editions' parity.

With the English Version-34 ZIP in `FIRESTAFF_DM1_WORKSPACE_DATA_DIR`
as configured in CMake, run the focused target in a configured build.

```sh
cmake --build build --target test_m11_dm1_pc34_dosbox_hall_real -j1
ctest --test-dir build -R '^m11_dm1_pc34_dosbox_hall_real$' --output-on-failure
```

The test needs no emulator or private screenshots. It skips missing media
with exit 77. An unreadable or invalid archive, initialization failure or
different frame fails the test. Only checksums are stored in the repository.
