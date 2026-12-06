# DM1 PC34 Hall of Champions pose captures

The real-media inscription transition test can save Firestaff renders for every
corridor position and direction on PC34 map 0. This helps identify the source
pose behind a screenshot before changing wall, inscription, alcove, door, or
floor-object rendering. Filenames contain the map coordinates, facing, and
visible inscription text index (`-01` means no inscription receipt).

Keep the generated BMPs outside the repository. They contain original game
artwork and are diagnostic output, not source assets or parity evidence by
themselves.

```sh
export FIRESTAFF_DM1_DATA_DIR="$HOME/.firestaff/data/dm1/Dungeon-Master_DOS_EN_Version-34.zip"
export FIRESTAFF_DM1_HOC_POSE_CAPTURE_DIR="$HOME/.firestaff/debug/dm1-hoc-pc34"
export FIRESTAFF_DM1_HOC_CAPTURE_ALL_CORRIDORS=1
export FIRESTAFF_DM1_HOC_PRINT_ROUTE=8,4,2
cmake --build build --target test_m11_dm1_hoc_inscription_palette_transition_pc34
ctest --test-dir build -R '^m11_dm1_hoc_inscription_palette_transition_pc34$' --output-on-failure -V
```

The test captures 320x200 BMP frames using the authentic PC34 palette. The
viewport occupies `(0,33)` through `(223,168)` in each frame. Pair a candidate
with an original DOSBox capture at the same map position and facing, then
compare the complete 224x136 viewport, including transparent inscription pixels
and wall background. The original-game pose and Firestaff's render receipt must
be recorded independently; a close visual match alone is not proof of parity.

`FIRESTAFF_DM1_HOC_PRINT_ROUTE=x,y,d` prints the shortest map-0 route from the
PC34 test's initialized party position to the requested facing. Its actions are
source movement actions (`forward`, `turn_right`, `backward`, `turn_left`); the
output is not an original-game input transcript and does not prove that DOSBox
reached that pose.
