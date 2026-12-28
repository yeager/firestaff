# PC34 Hall full-screen RGB regression

The English DOS 3.4 game ran in DOSBox-X 2026.08.02 (e522642)
with `machine=svga_paradise`, `core=normal`, `cycles=fixed 12000`,
surface output and `DM -vv -sn -pm`. After a fresh launch, a left
click on the green ENTER diamond opened the Hall of Champions. Firestaff
Original started with the same English PC34 archive through
`M11_GameView_StartDm1`. Both games entered map 0 at (1,3,S) without
champions. Only the controlled inventory run sets the random state before recruitment.
The test never assigns the party position or facing.

## Mouse route

The first capture precedes movement. Each capture through step 50 then follows
one left click. The last capture follows an additional nine-second wait.
Coordinates are zero-based in the 320×200 game image. Directions and
coordinates are checked separately from RGB because several walls
look identical.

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
| 39–40 | Forward twice | (11,4,E), then (12,4,E) |
| 41–44 | Wait through the next recovery, backward four times | (8,4,E) |
| 45–50 | Backward six times against the wall | Still (8,4,E), one damage per click |
| 51 | Wait without input | Iaido's name visible again |

DOSBox-X ran on a private 1280×800 Xvfb screen. The 640×400 game
image began at (320,217), below the emulator menu. Each click used
the doubled coordinates relative to that origin. The left button went
down 220 ms after moving and stayed down for 120 ms. After another
160 ms the pointer moved to the last pixel of the game image, clear
of the visible scene. Captures followed 650 ms later. No cursor pixels
were removed. Each 2×2 block contained four equal RGB triples. Taking
one per block produced 320×200 frames without filtering or recoloring.

The [regression test](../../tests/test_m11_dm1_pc34_dosbox_hall_real.c)
replays all 50 button presses and releases, draining pending source
commands. It also checks the first four turns through the native turn
commands in an independent session. The private comparison matched all
192,000 RGB bytes including the HUD and borders in each of 52 frames.
The route stores the 40 distinct capture MD5 values at their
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

## Movement stamina and screen updates

A fresh run sampled the private emulator's game state about every 191 ms.
The monotonically increasing G0313 counter tracked the observed changes
in G0308 direction and G0306 map X. The champion record was identified by
Iaido's name, title and the DEFS.H health, stamina and mana fields.
Consecutive samples surrounding the screenshots bound the capture time.
The replay advances the game with idle updates from the final mirror
approach. It uses the earlier tick of each pair except at step 47,
where recovery is visible on the later tick.
Click timing is approximate within a sampling interval.

| Step | Native tick before click | DOS capture ticks | Current stamina out of 650 |
| --- | --- | --- | --- |
| 36 | 217 | 221–222 | 650 |
| 37 | 222 | 227 | 650 |
| 38 | 228 | 233 | 650 |
| 39 | 233 | 239–240 | 649 |
| 40 | 240 | 244–245 | 648 |
| 41 | 280 | 284–285 | 649 |
| 42 | 285 | 291–292 | 648 |
| 43 | 292 | 296–297 | 647 |
| 44 | 297 | 303–304 | 646 |
| 45 | 304 | 308–309 | 645 |
| 46 | 310 | 313–314 | 644 |
| 47 | 315 | 319–320 | 650 |
| 48 | 321 | 324–325 | 649 |
| 49 | 326 | 330–331 | 648 |
| 50 | 332 | 336 | 647 |
| 51 | Wait | 377–378 | 647 |

CLIKMENU.C:248 spends stamina immediately. CHAMPION.C F0325:2048
marks load and statistics dirty. At steps 39 and 40, Iaido's flags
were 0x0310 and the four top pixels of his stamina bar (x=53–56, y=2)
remained green. Redrawing from live stamina every frame had turned
them grey. GAMELOOP.C:135–148 runs F0331 every 64 ticks while awake.
At tick 256 stamina returned to 650 and the flags returned to 0x0010
after F0293. The next four steps left the same green bar visible.

The English PC34 renderer retains the previous movement bar for each
champion until a statistics refresh. It checks the champion identity,
load and current stats before reusing the display value. Gameplay and
saves continue to use live stamina. F0287 still uses integer division.

## Wall damage

Iaido lost one health point at each collision, falling from 48 to 42.
CHAMDRAW.C F0623 draws C015 through BASE.C F0660 and centers the
number through TEXT.C F0650. The English PC34 layout in GRAPHICS.DAT
record 696 anchors C167 at the center of C159 within C155. COORD.C
F0635 clips the 45×7 bitmap to 43×7 starting at source column 1.
For the first champion this places it at (0,0) over the name. The
previous placement at (11,11) obscured the hands and stamina bar.
The PC34 and CSB F31 renderers now use the same zone calculation
with each edition's own layout data. The separate
[source gate](../../tests/test_m11_dm1_damage_indicator_source_gate.c)
uses an original C026 portrait and controlled stats. It checks both
C015 and the larger inventory C016 outside the number cells against
GRAPHICS.DAT. The first DOSBox-X route covers C015.

CHAMPION.C F0320 schedules C12 for T+5. GAMELOOP.C runs F0261
before F0320 and then increments G0313. A hit at T=315 therefore
remains visible during input at 320. The next update hides it before
input at 321. The ordinary Hall session uses a compatibility countdown.
It ages an existing icon before publishing new damage. Previously
it counted the publication frame itself and hid the icon a tick early.
The separate native C12 event path still owns its own expiration.

## Inventory damage

A second fresh run followed the same clicks through the east turn at
(10,4,E). Two forward and four backward clicks at six-tick intervals
starting at 234 returned Iaido to (8,4,E) at tick 269. This time there
was no recovery wait at (12,4,E). Two pairs of quick left clicks used
backward (277,157) and the champion bars (55,14). The first button
stayed down for 40 ms, with a 35 ms pause after release before pressing
the second for 110 ms. The two presses were about 83 and 86 ms apart
in the two trials, including input overhead. We sampled G0313 and
Iaido's health, stamina and attributes about every 5 ms to identify the
order in which DOS processed the two commands.

| Source ticks | Observation |
| --- | --- |
| 270–271 | Both presses began at 270. Health fell to 47 before inventory redraw at 271. |
| 273, 279 | Iaido's portrait was visible in both captures. |
| 295, 300 | Close inventory at (214,40), then capture the Hall. |
| 301 | Immediately after a tick change, click backward and then the bars again. Inventory redraw began before health fell to 46. |
| 303, 310 | C016 covered the portrait at 303. The portrait returned by 310. |

PANEL.C F0355:2316–2321 and 2425–2433 redraws the old and new
status boxes through F0292. F0320 chooses the small or large damage
indicator when it applies damage. Redrawing a status box clears an
earlier hit. Pending damage still reaches F0320 and C12 still expires
on the source timeline. Replaying a previous C015 as C016 had changed
638 portrait pixels at tick 273.

The second run matched the complete 320×200 frames at 269 and 300
and the entire 320×33 champion row at 273, 279, 303 and 310.
The four inventory screens each differed by 80 pixels in the food
and water bars at x=192–199, y=102–132. REVIVE.C F0280:184–185
uses separate random draws for food and water. That session did not record the random state,
so its exact starting values are unknown.
The inventory checks compare every RGB byte of the champion row.
All 52 full-screen comparisons in the first run remain unchanged.

## Controlled F0280 inventory replay

A separate fresh run recorded G0349, G0313 and Iaido's food and water
by read-only sampling in DOSBox-X. IBMIO.C F8132 reads DOS INT 21h,
AH=2Ch. IO.C F0718 returns DX, with seconds in the high byte and
hundredths in the low byte. STARTUP1.C multiplies this by 31459.
The observed initial G0349 of 186174362 implies DX 0x171e (23.30 s).
BASE.C F0027 advances the unsigned 32-bit state by multiplying by
0xbb40e62d and adding 11. The tick-zero sample 1907147044 is two
advances later. Each of the 24 successful steps through step 35
advanced the state once. Turns and the blocked step 23 left it alone.

The third test branch reconstructs the measured state 524288380
and installs it only before the mirror click at tick 217. No champion
fields are assigned. REVIVE.C F0280 adds 1500 to bits 8–15 of each
successive state, first food and then water. Both games reached
G0349 3733729750 with food 1670 and water 1549. After tick 256 the
amounts were 1666 and 1547. PANEL.C F0344 and F0637 scale these to
83 and 79 pixels in the PC34 zones. Removing the synchronization
failed the F0280 check while the first two branches still passed.

The route follows the second run through tick 279. Close at 280,
then click backward and the bars about 83 ms apart at 286. The
first inventory redraw at 271 followed damage. The second preceded
damage within tick 286. All 320×200 RGB pixels matched at 269 and
285 in the Hall and 273, 279, 288 and 295 in inventory, including
the large damage indicator at 288.

This isolates the two F0280 draws and their visible result. Native
startup still uses 0xf1a5. In DOS the six successful steps after
recruitment advanced G0349 six more times, while native play retained
the post-mirror value until collision. These comparisons do not
establish startup clock synchronization, identical consumption of
random numbers across movement, or exact sub-tick input timing.

## Scope and reproduction

The comparison begins at the first playable frame. It checks ordered
input and settled output. It does not cover the launcher, the entrance
animation, exact input timing, cursor rendering, other champions,
Modern rendering or other editions.

With the English Version-34 ZIP in `FIRESTAFF_DM1_WORKSPACE_DATA_DIR`
as configured in CMake, run the focused target in a configured build.

```sh
cmake --build build --target test_m11_dm1_pc34_dosbox_hall_real -j1
ctest --test-dir build -R '^m11_dm1_pc34_dosbox_hall_real$' --output-on-failure
```

The test needs no emulator or private screenshots. It skips missing media
with exit 77. An unreadable or invalid archive, initialization failure or
different frame fails the test. Only checksums are stored in the repository.
