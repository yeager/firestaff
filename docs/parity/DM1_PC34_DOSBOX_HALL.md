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
one left click. Coordinates are zero-based in the
320×200 game image. Directions and coordinates are checked separately
from RGB because several walls look identical.

| Steps | Action and click point | Result |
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
| 24–26 | Turn right, forward twice | (6,2,E) |
| 27–29 | Strafe right, forward twice | (8,3,E) |
| 30–31 | Turn right, forward | (8,4,S) facing the Hall of Champions inscription |
| 32–35 | Turn left, forward twice, turn left | (10,4,N) facing Iaido's mirror |
| 36 | Mirror (112,83) | Candidate 14, Iaido in the provisional slot |
| 37 | Resurrect (130,115) | Empty mirror and resurrection message |
| 38 | Turn right | (10,4,E) with Iaido and the message still visible |

DOSBox-X ran on a private 1280×800 Xvfb screen. The 640×400 game
image began at (320,217), below the emulator menu. Each click used
the doubled coordinates relative to that origin. The left button went
down 220 ms after moving and stayed down for 120 ms. After another
160 ms the pointer moved to the last pixel of the game image, clear
of the visible scene. Captures followed 650 ms later. No cursor pixels
were removed. Each 2×2 block contained four equal RGB triples. Taking
one per block produced 320×200 frames without filtering or recoloring.

The [regression test](../../tests/test_m11_dm1_pc34_dosbox_hall_real.c)
replays all 38 button presses and releases, draining pending source
commands. It also checks the first four turns through the native turn
commands in an independent session. The private comparison matched all
192,000 RGB bytes including the HUD and borders in each of 39 frames.
The route stores the 30 distinct capture MD5 values at their
corresponding steps. No game data or screenshots are needed in Git.

At step 31, 90 pixels differed before correcting the wall behind the
inscription. ReDMCSB I34E DUNVIEW.C F0107 (line 3682) calls F0104 with
M712 and C735. COORD.C G2002 gives a 4×26 crop at (90,28) from the
unflipped D1C wall bound in STARTUP2.C (line 656). F0635 resolves zone
735 of English PC34 GRAPHICS.DAT record 696 to viewport (110,65).
F0104 preserves colour 10 transparency. The
[inscription test](../../tests/test_m11_dm1_hoc_inscription_palette_transition_pc34.c)
checks this placement against the archive independently.

The [earlier door study](DM1_PC34_HALL_DOOR_FRAME_FLIP_2026-12-22.md)
documents the D1C right frame in ReDMCSB DUNVIEW.C F0124:7887–7892.
The new check uses the native PC34 map palette and the indexed renderer's
RGB expansion for the entire screen. It discards alpha only.

## Scope and reproduction

The comparison begins at the first playable frame. It checks ordered
input and settled output. It does not cover the launcher, the entrance
animation, tick synchronization, cursor rendering, other champions,
Modern rendering or other editions.

Two further forward clicks to (11,4,E) and (12,4,E) each differed by
four pixels in Iaido's stamina bar at x=53–56, y=2. DOS showed green
where Firestaff showed grey. The native follow-up used three idle
updates between the steps for movement recovery. The elapsed game
ticks in DOS are unknown. Both frames remain outside the regression.

With the English Version-34 ZIP in `FIRESTAFF_DM1_WORKSPACE_DATA_DIR`
as configured in CMake, run the focused target in a configured build.

```sh
cmake --build build --target test_m11_dm1_pc34_dosbox_hall_real -j1
ctest --test-dir build -R '^m11_dm1_pc34_dosbox_hall_real$' --output-on-failure
```

The test needs no emulator or private screenshots. It skips missing media
with exit 77. An unreadable or invalid archive, initialization failure or
different frame fails the test. Only checksums are stored in the repository.
