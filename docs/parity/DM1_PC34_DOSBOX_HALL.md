# PC34 Hall full-screen RGB regression

The English DOS 3.4 game ran in DOSBox-X 2026.08.02 (e522642)
with `machine=svga_paradise`, `core=normal`, `cycles=fixed 12000`,
surface output and `DM -vv -sn -pm`. After a fresh launch, a left
click on the green ENTER diamond opened the Hall of Champions. Firestaff
Original started with the same English PC34 archive through
`M11_GameView_StartDm1`. Both games entered map 0 at (1,3,S) without
champions. Firestaff used the initial game state throughout the replay.
The test never assigns the party position or facing.

## Mouse route

The first capture precedes movement. Each subsequent capture follows
one left click in the movement panel. Coordinates are zero-based in the
320×200 game image. Directions and coordinates are checked separately
from RGB because several walls look identical.

| Steps | Arrow and click point | Result |
| --- | --- | --- |
| 0 | Entry | (1,3,S) |
| 1–2 | Turn right (306,135) twice | (1,3,W), then (1,3,N) facing the door |
| 3–4 | Turn left (248,135) twice | (1,3,S) |
| 5–6 | Forward (277,135), backward (277,157) | (1,4,S), then (1,3,S) |
| 7–10 | Forward four times | (1,7,S) |
| 11–12 | Strafe left (248,157), right (306,157) | (2,7,S), then (1,7,S) |
| 13–16 | Turn left, forward three times | (4,7,E) |
| 17–22 | Turn left, forward five times | (4,2,N) |
| 23 | Forward against the wall | Still (4,2,N) |

DOSBox-X ran on a private 1280×800 Xvfb screen. The 640×400 game
image began at (320,217), below the emulator menu. Each click used
the doubled coordinates relative to that origin. The left button went
down 220 ms after moving and stayed down for 120 ms. After another
160 ms the pointer moved to the last pixel of the game image, clear
of the visible scene. Captures followed 650 ms later. No cursor pixels
were removed. Each 2×2 block contained four equal RGB triples. Taking
one per block produced 320×200 frames without filtering or recoloring.

The [regression test](../../tests/test_m11_dm1_pc34_dosbox_hall_real.c)
replays all 23 button presses and releases, draining pending source
commands. It also checks the first four turns through the native turn
commands in an independent session. The private comparison matched all
192,000 RGB bytes including the HUD and borders in each of 24 frames.
The route stores the 15 distinct capture MD5 values at their
corresponding steps. No game data or screenshots are needed in Git.

The [earlier door study](DM1_PC34_HALL_DOOR_FRAME_FLIP_2026-12-22.md)
documents the D1C right frame in ReDMCSB DUNVIEW.C F0124:7887–7892.
The new check uses the native PC34 map palette and the indexed renderer's
RGB expansion for the entire screen. It discards alpha only.

## Scope and reproduction

The comparison begins at the first playable frame. It checks ordered
input and settled output. It does not cover the launcher, the entrance
animation, tick synchronization, cursor rendering, recruitment, Modern
rendering or other editions.

With the English Version-34 ZIP in `FIRESTAFF_DM1_WORKSPACE_DATA_DIR`
as configured in CMake, run the focused target in a configured build.

```sh
cmake --build build --target test_m11_dm1_pc34_dosbox_hall_real -j1
ctest --test-dir build -R '^m11_dm1_pc34_dosbox_hall_real$' --output-on-failure
```

The test needs no emulator or private screenshots. It skips missing media
with exit 77. An unreadable or invalid archive, initialization failure or
different frame fails the test. Only checksums are stored in the repository.
