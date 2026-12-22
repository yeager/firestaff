# DM1 PC 3.4 first-turn viewport capture audit

This is a diagnostic original-media comparison, not a promoted exact-pose
parity claim. The DOS archive remains local and unchanged; no screenshot or
game binary belongs in Git.

## Reproducible capture boundary

The local DOS PC 3.4 archive was extracted into a disposable
`.codex-scratch` stage. Its extensionless executable overlays were renamed
inside that stage to DOS `.EXE` names. The original `DM.EXE` reports
`Can't locate file VGA.EXE` when DOSBox-X mounts this stage read-only, even
when DOS can list `VGA.EXE`. A writable mount of the disposable stage starts
the game. The capture script now permits this only with
`DM1_DOSBOX_WRITABLE_SCRATCH_STAGE=1` and a resolved stage path inside
`.codex-scratch`; its default remains read-only. The original archive SHA256
was unchanged before and after the captures.

DOSBox-X 2026.08.02 launched `DM -vv -sn -pm` under Xvfb with software
presentation. After a stable initial frame, an X11 click at original screen
coordinate `(305,135)` targeted ReDMCSB `COMMAND.C`'s PC 3.4 turn-right
mouse zone `(291..318,125..145)`. Host drawable captures excluded the
cursor plane and normalized to 320×200. The raw screenshot health gate
accepted two distinct frames; their 224×136 viewport PPM SHA256 values are:

| Diagnostic frame | Original crop SHA256 |
| --- | --- |
| Initial | `b70d1b099efd954ca3ad475322431ec4be6c9940293f14f55ab89d7e581d8ee5` |
| After right-turn click | `7433457165aedae693d38ba3e2efe8b79fd71851dd2fb0c2e61d73fb2a38fda8` |

The same archive passed to Firestaff's wall-collision capture probe produced
the expected host tuples `(map0,1,3,S)` and `(map0,1,3,W)`. Its new optional
`--presented-palette` mode reads the active SDL indexed RGB8 palette and
indexes it with the complete framebuffer byte, matching the actual presenter.
The older default export remains unchanged for existing readiness fixtures.

| Host tuple | Presented-palette crop SHA256 |
| --- | --- |
| `(0,1,3,S)` | `701689e73fc0b3f4aa027182a9c1f5059ae90279d164dd42329c7b96092c5d4c` |
| `(0,1,3,W)` | `1e71ed8799806ff0594943c52a0a99a12c3f6f441888a750f7f6be0f7c2c6d81` |

Both 30,464-pixel crops have identical color-class geometry under one
one-to-one mapping. Original gray values `0,20,32,182,203,255` correspond
to Firestaff presented values `0,109,146,73,182,255` at every initial-frame
pixel; the right-turn frame uses the same mapping for its five present
colors. A later original capture after a longer 15-second wait had the exact
same initial crop hash, so this is not a transient startup fade in the
sampled interval. The RGB difference is real in these diagnostic frames;
its ownership remains unresolved. ReDMCSB `VIDEODRV.C:G8151_LIGHT0` and
Firestaff's active indexed palette need comparison with the original PC 3.4
runtime palette state before any production palette change.

## Remaining proof

The original command queue write/pop, `F0365` turn dispatch, party tuple,
`F0128` redraw, and `F0097`/VGA present boundary were not instrumented in
this DOSBox-X capture. The matching color-class geometry is strong visual
evidence but does not authenticate those source runtime events. Preserve the
local screenshots as diagnostic artifacts only, and obtain a source runtime
transcript before promoting pixel parity or assigning the RGB difference to
Firestaff's game renderer.

## 2026-12-22 source-path correction and new capture

The original PC 3.4 `I34E` path uses `SELECTOR.C F8360` for the Entrance
(`SELECTOR.C:621-650, 954, 1030`). `ENTRANCE.C:57-58, 519-520` excludes
I34E from `F0797`; its `F0097` post-door call at `ENTRANCE.C:366-367` is
also excluded from I34E.
An isolated Firestaff C255 helper rendered a pixel-identical raster to a
local original screenshot after Enter, but this coincidence does not show
that the original PC34 binary executed F0797. The optional paired C255
assertion was removed; the existing C255 test still checks isolation and
repeatability.

A fresh DOSBox-X 2026.08.02 emulator screenshot route used `DM -vv -sn -pm`,
wait, Enter, wait, then a right-turn click at `(305,135)`. The viewport crops
were distinct. Original initial/right PPM SHA-256 values were
`701689e73fc0b3f4aa027182a9c1f5059ae90279d164dd42329c7b96092c5d4c`
and `1e71ed8799806ff0594943c52a0a99a12c3f6f441888a750f7f6be0f7c2c6d81`.
The current same-archive Firestaff wall-collision probe reported host tuples
`(0,1,3,S)` and `(0,1,3,W)`, with presented-palette PPM SHA-256 values
`c77e85d5ba47f8041671950b2e4fd60a95e5338c6fbd8e5e48f0c5c004336f69`
and `0828155dae337245daa4fb2c6c032d9d9635871be33ae6e6b2523c7ae57de3c5`.
Direct RGB comparison found 4,931/30,464 and 4,827/30,464 differing pixels.
The original runtime party tuple and redraw phase remain uninstrumented, so
these are diagnostic paired views, not an authenticated exact-pose parity
verdict. The older host-drawable captures above also used a different capture
backend and palette result; do not combine their RGB values with these new
emulator screenshots as one palette observation. No original imagery is in Git.

## First Hall frame from the actual startup path

The opt-in `FIRESTAFF_DM1_STARTUP_CAPTURE_DIR` capture now records the first
presented Firestaff Hall frame at the PC34 boot archive and host tuple
`(map0,1,3,S)`, with zero champions. A local `--menu --game dm1 --platform pc`
run advanced through SWSH, TITLE and `SELECTOR.C F8360` with Enter. Its
`i34e-hall-first` presented frame was compared at 320×200 against the original
DOSBox-X emulator screenshot immediately after Enter from the same archive.
The 224×136 viewport had **0/30,464 differing RGB pixels**. The full frame
had 54/64,000 differences, all within `(251,53)-(259,67)`, where the original
host cursor appears. No game media or screenshots were committed.

This verifies the visible first Hall frame for this local PC34 startup route.
It does not authenticate the original internal party tuple or prove parity
at other poses. The direct wall-collision probe hashes above belong
to a separate presentation path and do not override the actual startup-frame
comparison. Continue with a paired, command-traced first turn.

## First right turn from the actual startup path

The same Firestaff menu route then issued `key:kp6`. The opt-in presented
capture recorded the first PC34 frame at host tuple `(map0,1,3,W)`, zero
champions. It was compared at 320×200 with the same-archive DOSBox-X emulator
screenshot after a click in the original turn-right zone `(305,135)`.
The complete 224×136 viewport again had **0/30,464 differing RGB pixels**.
The full frame had 61/64,000 differences, all within `(305,136)-(314,150)`,
the original host cursor area. These captures stayed in local scratch space.

This verifies the visible first right-turn frame for the tested routes. The
original binary's internal party tuple and command dispatch remain untraced;
do not extend this result to other poses or interactions. The earlier direct
probe comparison above used a different Firestaff rendering path and is not
evidence of a defect in the actual startup and turn presentation.

## First forward step from the actual startup path

A fresh DOSBox-X 2026.08.02 route used the same local PC34 archive,
`DM -vv -sn -pm`, Enter, then a click in the original forward zone
`(275,135)`. The three screenshots of selector, Hall and post-forward view
have distinct viewport hashes; the Hall-to-forward viewport changes at
13,068/30,464 pixels. The corresponding Firestaff menu route used `key:kp5`
and captured its first presented frame at host tuple `(map0,1,4,S)`, zero
champions. Both frames were normalized to 320×200. The 224×136 viewport had
**0/30,464 differing RGB pixels**. The full frame had 71/64,000 differences,
all within `(275,135)-(284,150)`, the original cursor area over the arrow.
The original media and captures remained local and uncommitted.

This verifies the visible first forward frame on this route. The original
binary's internal pose, command dispatch and presentation seam still need
instrumentation before claiming exact-state parity or extending the result
to later movement and interaction scenes.

## First visible Hall champion mirror

The existing 28-key Firestaff Hall route was replayed after Enter in the
original DOSBox-X PC34 executable, using keypad inputs separated by 500 ms.
Its terminal screenshot visibly contains a centered champion mirror and
portrait. The same key sequence in Firestaff's actual menu route reached host
tuple `(map0,14,3,N)`, zero champions, before any mirror click. An opt-in
capture recorded the presented Firestaff frame there. At 320×200, the
224×136 viewport had **0/30,464 differing RGB pixels** against the original
emulator screenshot. The full frame had 54/64,000 differences, all within
`(251,53)-(259,67)`, the original cursor area. Both local captures show the
same visible portrait; no game imagery was committed.

This verifies one preinteraction mirror view on the tested route. It does not
verify the original binary's internal pose, the mirror click, champion
recruitment, or any of the other mirror views.

## First mirror click and candidate status row

The same original DOSBox-X route clicked the visible mirror at `(112,83)`.
Its capture one second later shows a normal champion inventory. Firestaff's
menu route at that click shows the candidate command panel with one provisional
champion. Its top status row was initially absent because Firestaff appended
the first candidate without assigning a leader, and the PC34 ownership
receipt rejected that state. A temporary receipt allowance made the row
visible, but further source inspection showed it modeled the wrong state:
ReDMCSB `REVIVE.C F0280:277-283` assigns the first candidate as leader and
magic caster before `F0355:353` opens inventory. Firestaff now makes that
source transition and the ownership receipt again rejects a leaderless party.

A second DOSBox-X capture held the mouse button down on the same mirror.
The recorded frame shows the candidate inventory body without a visible C040
decision panel, whereas the Firestaff frame shows C040. Its subsequent three
frames remained byte-identical, and the multi-frame health gate rejected the
capture sequence. The capture therefore does not establish a matching C040
phase or a reliable post-release state. Against the held-button frame, the
Firestaff change reduced
full-frame RGB differences from **4,711 to 3,718 of 64,000**. The HUD
diagnostic changed from `pc34-top-row-atomic-consume-rejected` to
`pc34-top-row-presented`. The 224×136 candidate viewport still differs at
**1,818 of 30,464** pixels, principally in the inventory body; the right
controls also differ. These counts describe the two recorded images, but
cannot establish candidate-panel parity until the original C040 phase is
captured or the phase difference is explained. All captures
and original media stayed in local ignored scratch space.

## Inventory movement-arrow hatch

ReDMCSB `PANEL.C F0355:2367-2384` hatches C009 when opening inventory;
`VIDEODRV.C F8155` forces the even checker pixels to black. The original
held-button inventory frame changes 553 pixels in the arrow rectangle
`(233..319,124..168)` relative to the pre-click frame, while Firestaff had
left that rectangle unchanged. Replaying the same Firestaff menu route with
the source hatch matches **all 3,915 arrow pixels** in that rectangle against
the original inventory frame: 553 differing arrow pixels became zero. The
full-frame difference fell from **3,718 to 3,165 of 64,000**. The candidate
viewport remains at **1,818 of 30,464** differences, and the remaining
right-side controls have 448 differences. This is a bounded PC 3.4 inventory
arrow match on the tested candidate route; the panel phase remains unverified.

## First candidate leader and disabled spell menu

ReDMCSB `REVIVE.C F0280:277-283` selects the first candidate as leader and
magic caster; `STARTUP2.C F0456:376-383` then hatches C013 and C011 while
the C040 decision panel is active. Firestaff now performs that state
transition and source checker pass. The authentic PC34 mirror equipment test
and focused ownership test pass. A 320×200 comparison against the
held-button DOS frame reduces full-frame differences from **3,165 to 2,785**,
but the original frame does not visibly contain C040.
The spell-area difference falls from 395 to 15 pixels. The remaining
right-side difference is **68 pixels**: 15 in the spell area and 53 in one
action icon. The candidate viewport is unchanged at **1,818/30,464**
differing pixels. No claim is made for other mirrors or full candidate-panel
parity.

## Action-icon source palette

ReDMCSB `ACTIDRAW.C:3` defines G0498 as source color 12 to cyan 4 and
every other action-icon color to black. Firestaff previously preserved
non-12 colors. Applying the full source table on the tested Firestaff route
reduces the action-area difference from **53 to 34 pixels** and the full
frame from **2,785 to 2,766 of 64,000**. The remaining 34 pixels form a
different 16×16 action-icon silhouette; the tested Firestaff route selects
empty-hand icon 201. Its source object/icon selection needs a separate trace.
The spell area still differs at 15 pixels and the candidate viewport at
1,818 pixels in this phase-mismatched comparison. ReDMCSB `PANEL.C F0355`
and `CHAMDRAW.C F0292` require the candidate inventory body and leader-colored
name; inspect a validated original C040 frame before changing the runtime to
match this particular held-button image.
