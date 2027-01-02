# Theron current priorities

Firestaff runs the US and Japanese Theron's Quest campaigns on its Dungeon
Master engine. The seven original dungeon blocks and graphics are converted
in memory. Original scene scripts drive the opening, title, files, map,
stories, results, game over and ending. See
`src/theron/theron_dm1_campaign.c`, `src/theron/theron_dm1_shell.c`
and `src/engine/m11_theron_campaign.inc`.

1. Play the whole quest by hand. All seven dungeons, the ending and the credits
   of the US edition have been played as one campaign, from a new game, but by a
   scripted player (`theron_dm1_playthrough_dungeon_*`). It uses only the
   game's own input calls, but it knows the maps and follows a fixed route.
   The same player has won a whole game of each edition in Original, and of the US
   edition in Modern, in the real window with key presses and clicks at the
   game's own speed. That too follows a fixed route.
   A random walk has since stood in 2,284 of the 2,736 squares that are not wall,
   opening doors only as the game does, but with its heroes kept healed and
   strong. Most of the rest cannot be stood in (pits, teleporters, closed-off
   monster cages). The last
   five puzzle rooms nobody had entered by the game's own means have been
   solved by script, three of them in the route of `dungeon-7.txt`. Every
   floor plate, button, lock and alcove in all seven dungeons has been tried in
   the original program and in Firestaff (see DONE-theron.md). The same scripted player also
   plays the Japanese edition (`theron_dm1_playthrough_jp_dungeon_*`).
2. Verify the Japanese letters. Their places were compared with the original
   program (see DONE-theron.md), but the letters come from a built-in public
   domain font, because the original borrows them from the console's System
   Card. Their shapes were not compared with a console's.
3. Verify Modern output on physical displays and GPU backends. Modern retains
   its selected output through scene and dungeon transitions. Ultrawide output
   preserves the original viewport proportions.
4. Finish the comparison with the original program. With the same dice in both
   programs, 280 walks of 400 ticks with hunting monsters are the same throw by
   throw (see DONE-theron.md). Left to compare that way: the heroes' own blows,
   throws, shots and spells, four heroes together, and longer games. The dungeon view has been
   compared in 7,676 views without monsters in 23 levels: 7,581 are identical
   pixel by pixel. In three of those levels 86 others show holes in the
   ceiling or open false walls that the measuring itself made, or what the
   original reads outside the level above. Known small differences: one pixel
   in seven views, most at the left edge where a distant wall text begins, and
   four pixels on the near right wall at two places in dungeon 1. Monsters
   have been compared at every distance and in every pose. Spells, thrown
   objects and explosions have been compared in dungeons 1 and 7 on every
   square of the view. What is left: the original's fire on the party's own
   square has white dots that come from reading past its own table; that is not
   copied. Sounds and music follow the
   program, also in the scenes (see DONE-theron.md); left are the short silence
   before the background track starts over, which depends on the CD drive, and
   the exact shape of the CD fade, which is the console BIOS's and here a
   straight line.
   The original also shows a hole in the ceiling of dungeon 1, level 2 at (5,0)
   and (5,1) because it reads outside the level above; that is not copied.
   All fifteen kinds of monsters, and what spells and thrown things do to them,
   and when their sounds start, were measured against the original, tick by tick
   (see DONE-theron.md).
5. The instruction-by-instruction machine remains available behind
   `FIRESTAFF_THERON_MACHINE=1` for diagnostic replay. Its strict replay
   frontiers do not establish full interactive parity. An ordinary start never
   uses it.

The dated entries below preserve earlier investigation history.

## 2026-12-20 — finish CDDA endpoint cases

Verify SAPEP while paused and when the requested endpoint has already
passed. Continue loaded startup after $804B and verify interactive dungeon play.

## 2026-12-20 — continue the second ground helper

Continue the mirrored glyph call at $A47D/$A30A and verify dungeon play. Continue the $E900 CD_GET_DIR controller handshake after $E933. Continue the post-save descriptor
loop after its verified return.
Verify native dungeon movement and interactive save and reload using
original media.

## 2026-12-20 — continue post-save initialization

Continue the source-owned post-save path after the second CD descriptor and at BM_WRITE. Verify game-driven save and reload, native dungeon movement, and
keyboard and mouse interaction through the complete startup path.

## 2026-12-20 — continue the regional tile handoff

Extend the source-owned JP and US tile handoffs from the latest strict
replay boundaries. Verify native dungeon scanout, keyboard and mouse
movement, and game-driven save and reload on original media.

## 2026-12-19 — continue the native startup path

Strict JP and US replays return from the scene initialization gate and
reach $CBE6/$CBF9 after both nested bank-$6C targets, their reverse
trampolines and the branch at $CBE4/$CBF7. Continue the next startup far call.
Original-track tests cover the
startup refresh, actor dispatch, nested trampoline and regional target.
Verify dungeon scanout, keyboard and mouse movement, and game-driven
save and reload before declaring parity.

## 2026-12-19 — finish the native cold path and play verification

Continue the source-owned selector and callback paths from the latest
strict JP and US replay boundaries. Verify dungeon scanout, movement,
keyboard and mouse controls, and save and restore through the native
frontend on original media. Inventory pointer targets cover the source
selection marker's 16x16 rectangle. General world targeting and full SDL
inventory interaction remain open.

## 2026-12-18 — continue the regional service and idle return

Continue after JP $5097 / US $5085 and the idle $4409 handoff.
Resolve device timing and verify native dungeon scanout and interactive play.

## 2026-12-18 — continue after the idle far transfer

Continue beyond $48FC and the resumed regional dispatch at JP $5895 /
US $581B. Resolve the measured VDC and CPU phase difference, then
verify dungeon scanout and interactive play.

## 2026-12-18 — continue callback reentry and verify scanout timing

Continue after the resumed JP $5630 / US $55B6 callback. Verify live
reachability of the alternate sprite path and resolve the measured
subline IRQ difference before declaring dungeon parity.

## 2026-12-18 — continue after the palette handoff

Continue the idle IRQ return after $49D2 and verify the alternate sprite
path. Resolve the measured VDC subline IRQ timing difference.

## 2026-12-18 — continue repeated callbacks and IRQ delivery

Continue after the regional callback reentry at JP $5630 / US $55B6 and
the idle IRQ return at $5785. Resolve the observed IRQ delivery difference
before verifying dungeon scanout and interactive play.

## 2026-12-18 — continue regional callbacks and sprite generation

Continue after JP $563E / US $55C4 and implement the idle $5823
service. Verify dungeon scanout and interactive play against original media.

## 2026-12-18 — continue VDC rows and idle dispatch

Continue the source-owned item path after JP $55AD / US $5533
and the idle VDC wait at $5732. Verify gameplay and controls against
original media through dungeon entry.

## 2026-12-18 — continue indexed scene and ADPCM paths

Continue the held-Run path beyond JP $5685 and US $560B and the idle
path beyond $36C3. Verify AD_TRANS error recovery and subsequent source
calls before claiming complete dungeon play.

## 2026-12-18 — continue after the regional field iteration

Extend the held-Run path after JP $5471 and US $53F7. Continue the idle
ADPCM transfer and verify native scene scanout and interactive play.

## 2026-12-18 — continue after regional iteration setup

Extend the held-Run path beyond JP $550C and US $5492, and the idle
path beyond $36A8. Verify subsequent source calls, scene scanout and
interactive gameplay with original media.

## 2026-12-17 — connect the scene main gate

The bounded $4050 to $A097 gate is verified against regional source. Connect it to the live timed owner and verify actual service returns, IRQs and scene entry from startup.

## 2026-12-17 — continue the native held-Run path

The paired live tests return from $4696 to $406D. Continue
the source-owned startup from $406D and verify dungeon scanout and
keyboard and mouse interaction against original media. The US render-slot, handler-return and
scan-resume readers remain standalone projections until the live scene owns them.

## 2026-12-17 — complete direct native startup

The direct-entry JP/US tests now reach $803F after RAM clear, display geometry and two video calls. The game IRQ path reaches the next startup service in bounded tests. The first IRQ1 and RTI now pass paired tests with explicit captured entry state. Verify interruptible system-service prefixes and subsequent game IRQ dispatch, then connect the live stage-two and scene owners to the native frontend after verifying the complete path on original JP/US media. Verify CD-DA beyond tracks 13 and 17, connect its owner during native launch, and establish analog audio filtering.

## 2026-12-17 — bind live ground projection state

Supply the live $29, $2D, $2E and post-far-call $BB to the ground
projection. The source index differs from party facing. Verify the
far-call return and remaining scratch ownership in a live scene.

## 2026-12-17 — bind adjacent visibility calls

The bounded adjacent call, target and masks now compose. Bind their inputs,
RNG and bank state to the live scene walk and drawing trampoline. Verify the
result against an authentic live scene. See [adjacent bridge](docs/source-lock/theron-disassembly/theron-scene-visibility-adjacent-bridge.md).

## 2026-12-17 — connect live gate execution

The bounded $5527 square scan, dispatch, and $55B1 open scan now have
source projections. Connect their caller-owned trampolines, live bus and
$5764 return to the scene owner. Verify the remaining live drawing state. US cold scan boundaries now
match the captured live RAM and bank state. See [square scan](docs/theron-scene-square-scan.md),
[open scan](docs/theron-scene-open-scan.md) and [US candidate](docs/theron-us-ground-candidate.md).

## 2026-12-17 — bind live scene dispatch

Connect the source-owned draw gate to object entry and establish the live
visibility descriptor and continuation state. The bounded adapters verify
cold JP observations. Native device timing and live scene ownership remain open.
See [object entry](docs/theron-scene-object-entry.md) and
[visibility sampling](docs/theron-scene-visibility-sample.md).

## 2026-12-16 — bind live scene dispatch and text resources

The bounded dispatcher and scene tail expose their source call boundaries. The text record
and copy helpers cover the observed type-2 path. Establish which live
records select each resource and connect the remaining drawing routines.
The native viewport can publish VDC/VCE frames. Bind the live scene producer
to it, including source stage and geometry selection.

## 2026-12-16 — bind live scene and palette ownership

The case 1 planner and VDC bridge accept source stage flags, bounds, surface
entries and the comparison byte at $2E1C separately. Trace their live producers
and bind the remaining scene cases before enabling native world rendering.
The bounded initial-selection, case 2 and CDDA IRQ helpers still require live callers.
Trace the resource string that supplies the scene bounds and verify its selection.
The stage-2 palette upload and VDC/VCE frame adapter are available. The frame
regressions use captured device state and do not establish native scene ownership.

## 2026-12-16 — connect map chain and audio requests to live state

Trace the final map handle to its drawing consumer. Bind the audio
state machine and disc availability before publishing CDDA requests.
See the [map analysis](docs/source-lock/theron-disassembly/theron-map-chain-step-20261216.md)
and [audio analysis](docs/source-lock/theron-disassembly/theron-syscard-audio-source-20261216.md).

## 2026-12-16 — connect the live map route to the first-person view

The cold JP trace verifies one pose commit. Its saved values have no
observed subsequent consumer on the captured route. Follow the live map
and descriptor inputs to the rendered pixels before binding a native view.
See the [trace analysis](docs/source-lock/theron-disassembly/theron-jp-cold-party-pose-trace-20261216.md).

## 2026-12-16 — resolve defense contributions

The bounded defense tail is available. Verify the equipment and stat
producers and their source RNG order before calling it from live combat.
The wound branch still requires live bank mapping confirmation.

## 2026-12-16 — connect pending slots to live state

Bind the source slot step to the verified party slot layout and preserve
the source ordering of death dispatch and surviving-hit effects. The
bounded helper does not publish those effects or run the world loop.

## 2026-12-16 — bind body armor selection to live combat

The bounded six-part average is available. Verify the per-part defense
producer, equipment mapping and source RNG order before publishing it to
the combat loop. See the [source analysis](docs/source-lock/theron-disassembly/theron-body-armor-average-source-20261216.md).

# Firestaff TODO — Theron's Quest

## 2026-12-16 — complete source-owned scene and display startup

Bind the stage selector to live slot state and source writes. Connect the
initial text payload to stage initialization and the remaining scene draw
consumers. Retain the VDC, VCE and BIOS shadows across source-owned waits
and DMA before publishing native frames. The bounded projections do not
yet establish playable native rendering.

## 2026-12-16 — connect source map lookup to verified transitions

The `$DB42` lookup resolves map ordinals and local coordinates over verified
headers. Single stair steps, including same-level stairs, with open destinations and verified exit actuators
are supported. Bind the remaining stair paths and active pits after verifying
their arrival, facing, damage and event ordering. Active pits also depend on
live RNG and per-slot damage. The pre-defense roll is modeled. Bind the
remaining slot, defense and timing consumers before enabling falls. See the
[map lookup analysis](docs/source-lock/theron-disassembly/theron-map-lookup-20261216.md).

## 2026-12-16 — bind startup randomness and pit damage

The original startup seed at `$4035` uses the interrupt timer `$28B7`.
The existing source RNG helper accepts that byte, but the native world does
not yet own the timer or the RNG state. Establish the startup timing contract
before binding it to world state and persistence. The active-pit route calls
the area-damage routine, which computes per-slot damage before adding it to
the pending damage accumulator. The `$14` argument is not a fixed HP loss.
Bind the pit destination, live party slots and RNG ownership before enabling
this route. See the [RNG source notes](docs/source-lock/theron-disassembly/theron-us-rng-helper.asm).

## 2026-12-16 — verify native movement and presentation against the original

The native loader now retains the initial door state and the coordinate
teleporter party mask and rotation. Capture original-game door interaction,
movement through door tiles without object records, and chained teleporter
arrival to establish their dynamic behavior. Native source-derived rendering
and a playable end-to-end campaign remain open. See the
[source analysis](docs/source-lock/theron-disassembly/theron-jp-coordinate-teleporter-scope-20261216.md).

## 2026-12-04 — trace CDDA commands from an authentic JP gameplay state (run 17)

A bounded state-only replay loaded the documented authentic-media first-person
JP state and verified seven scripted controls at game/non-System-Card polls.
The instrumented CD command observer recorded zero CDDA commands; the
state-only capture did not attempt a cold handoff. The state is rejected by
Firestaff's normal save inspector, so this is diagnostic input evidence only.
Additional music-track dispatch
still needs a gameplay transition with an observed CDDA command, then a
source-bound command-to-CUE-track join. Do not infer track selection from the
available 17 audio tracks. See the [run 17 report](docs/source-lock/theron-disassembly/theron-jp-state-only-cdda-command-probe-run17-20261204.md)
and [authentic-media inventory](docs/theron/THERON_REALDATA_INVENTORY.md).

## 2026-12-04 — complete bounded JP System Card replay (run 15)

Run 15 verified all 15 scripted inputs at the System Card `$E4C5` controller
poll, with 1,173,278 reads below the 1,300,000 limit. TIA transfer verification
passed (96 moves, 6,144 byte rows, 384 direct-page rows). System Card status,
callback-state, I/O/RAM, branch-successor, and return-follow receipts also
passed. The cold BIOS `$E11D` launch branch, CD IRQ, and game `$E009` dispatch
were absent; the transition receipt is `missing`. The main-RAM consumer trace
truncated at its sample cap, so its counts are bounded only. This proves input
delivery to the System Card, not game handoff or gameplay. The `$FCBF` wait
flag's writer and meaning remain unknown. See the [run 15 report](docs/source-lock/theron-disassembly/theron-jp-syscard-wait-flag-capture-run15-20261204.md)
and [run 11 report](docs/source-lock/theron-disassembly/theron-jp-syscard-wait-flag-capture-run11-20261204.md).

## 2026-12-04 — trace the System Card's `$FCBF` zero-page wait flag

Run 10's System Card target loops over bytes `AD 00 00 29 20 F0 F9`, decoded
as `LDA $0000; AND #$20; BEQ $FCBF`. Since `$AD` is absolute `LDA`, the flag
read is logical `$0000` through MPR0. Authentic JP run 11 verified 58,874
`$FCBF` reads through MPR0, including 10 reads where bit `$20` was set. It
recorded 4,532 candidate bit-setting writes through logical `$2000`, but none
through `$0000`; code-copy activity prevents attributing those writes to the
flag. The TIA sidecar passed its verifier with 96 complete moves. The overall
capture was rejected when its 512 MiB output budget expired, so full input and
handoff gates remain incomplete. The flag's writer and meaning remain
unproven. Reduce unrelated trace volume and repeat a complete cold capture
before using this observation to guide native startup. See the [run 11
report](docs/source-lock/theron-disassembly/theron-jp-syscard-wait-flag-capture-run11-20261204.md)
and [run 10 report](docs/source-lock/theron-disassembly/theron-jp-scripted-button-release-gap-capture-run10-20261204.md).

## 2026-12-04 — validate all CUE-declared WAVE audio tracks

CD-audio availability now uses the same bounded RIFF and 44.1 kHz stereo PCM
validator as Track 01 playback for each resolved `.wav` CD-DA track. The
focused Debug regression rejects a 48 kHz WAVE and passed three loops against
authentic `.firestaff/data/theron/TQJP.cue`, confirming all 17 original WAVE
tracks pass format validation. This verifies media admission; it does not
establish track-trigger timing or complete audio parity. See the [real-data
inventory](docs/theron/THERON_REALDATA_INVENTORY.md) and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-04 — move the JP cold input past the poll-free interval (run 10)

Run 10 retimed the frame-1560 Button I press to frame 1620, the first observed
controller poll after the run-9 gap, and shifted later presses by 60 frames.
All 15 holds now have matching selected-port reads below the 1,300,000-read
cap. Those reads remain in the System Card BIOS; there are still no
non-BIOS/game-owned polls, `$E11D`, CD IRQ, game `$E009`, loader TII transfer,
or accepted transition. The retiming repairs event delivery evidence only.
Next trace the BIOS decision/return path toward a game-owned poll and complete
source-to-RAM handoff. See the [run 10 report](docs/source-lock/theron-disassembly/theron-jp-scripted-button-release-gap-capture-run10-20261204.md)
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-04 — preserve the first missing poll in the JP cold input verifier (run 9)

Corrected the input verifier so later event frames cannot overwrite the first
missing-poll diagnostic. Replaying the authentic run 9 trace now identifies
Button I at frame 1560 as unconsumed; later matching reads exist at frames 2400
and 2520. All 15 events were scheduled and the 1,200,000-read ceiling was not
reached, but no transition, BIOS `$E11D`, CD IRQ, game `$E009`, or loader TII
transfer was observed. Investigate why the frame-1560 hold is not polled, then
continue toward the game-owned handoff without weakening event verification.
See the [run 9 report](docs/source-lock/theron-disassembly/theron-jp-scripted-button-release-gap-capture-run9-20261204.md)
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-04 — extend the JP release-gap cold capture beyond 900,000 reads (run 8)

The authentic filtered replay filled its 900,000-read trace near frame 2360,
before the frame-2400 event could be verified. The 240-second run recorded
only 14 of 15 planned events and no transition, `$E11D`, CD IRQ, game `$E009`,
or loader TII transfer. Increase both the bounded read capacity and runtime;
keep the real-media and per-event input gates. See the [run 8 report](docs/source-lock/theron-disassembly/theron-jp-scripted-button-release-gap-capture-run8-20261204.md)
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-04 — reject the JP release-gap cold capture at the 600,000-read ceiling (run 7)

The filtered authentic JP PCE Fast replay scheduled all 15 scripted inputs,
but its 600,000-read trace filled near frame 1964 before verifying the
frame-2400 event. The wrapper rejected controller consumption and recorded no
transition, `$E11D`, CD IRQ, game `$E009`, or loader TII transfer. Increase or
selectively bound input tracing so every active hold interval is observed,
without weakening the per-event verifier. This establishes no launch,
gameplay, map, pose, rendering, or parity. See the [run 7 report](docs/source-lock/theron-disassembly/theron-jp-scripted-button-release-gap-capture-run7-20261204.md)
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-04 — reject the JP release-gap cold capture at the input trace ceiling (run 6)

The authentic JP PCE Fast replay scheduled all 15 scripted inputs but filled
the 131,072-record controller-read trace before verifying the frame-2400
event. The wrapper rejected the input-consumption gate; the transition receipt
is missing, with no BIOS `$E11D`, CD IRQ callback, game `$E009`, or loader TII
transfer. Archive the run and revise the trace strategy so the entire input
plan can be verified without weakening the input or handoff gates. This run
does not establish launch, gameplay, map, pose, rendering, or parity. See the
[run 6 report](docs/source-lock/theron-disassembly/theron-jp-scripted-button-release-gap-capture-run6-20261204.md)
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-04 — align M11 Theron input-boundary coverage with real media

The registered M11 boundary test now checks the three-second mouse hold at
2,999 ms and exactly 3,000 ms. Its scaled mouse-panel cases now pass presented
coordinates through the same source-space mapper used by the host path before
dispatch. The authentic JP CUE branch verifies `TQJP01.wav` as the original
8,263,060-byte PCM data chunk and checks the `TQJP19.iso` hash, rather than
assuming a Vorbis transcode or raw Track 19 image. The focused boundary test
passed three loops against `.firestaff/data/theron/TQJP.cue`, with 134 checks,
zero failures, and zero skips. This repairs host/test contract coverage only;
world-space pointer behavior, start-pose provenance, and retail dungeon
rendering remain open. See [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md#native-jp-startup-and-mouse-boundary-regressions).

## 2026-12-04 — reconcile `$EA9C` effective-address trace

- The focused authentic JP run 1 trace resolves the prior pointer/Y/address
  mismatch for 72 captured byte chains: `$EA99` source read, `$20FA/$20FB`
  reads at `$EA9C`, actual logical/physical write, and matching CD-RAM
  callback. The effective Y index can be inferred from the instruction's
  pointer and the actual logical address; callback-side `y` is stale and is
  not used for that derivation.
- Every matched source byte was checked against the authenticated JP raw BIN
  and MPR mapping. The source-read, direct-page, and generic-write traces hit
  their configured caps; only 654 callback rows were captured. The 72 joins
  are partial evidence, not a complete transfer or memory-provenance proof.
- The run still observed only 7/23 scripted actions, no CD IRQ, no game
  `$E009` dispatch, no loader TII, and no gameplay handoff. Continue the
  cold-loader trace toward a game-owned consumer; do not promote these
  firmware bytes to active-map or pose semantics. See the [capture
  report](docs/source-lock/theron-disassembly/theron-jp-ea9c-pointer-effective-address-run1-20261204.md)
  and the partial-chain verifier
  (`scripts/verify_theron_ea9c_pointer_source_join.py`).

## 2026-12-04 — capture a combined JP frame and controller trace

An isolated PCE Fast run using authentic JP Rev. 1 Track 02 and the standard
builder's exact-frame hook produced a complete frame-3800 snapshot alongside
V5 movement-context, CD-source, and VRAM-commit traces. All 23 scripted input
events had corresponding controller reads. The wrapper rejected the run:
BIOS `$E11D` and CD IRQ callbacks were absent, the capture had only 256
authenticated CD-to-RAM receipts, the broader CD-read and VRAM-commit traces
hit their limits, the merged source-graphics stream is temporal-only and
truncated, and the V5 candidate-context stream hit per-PC sample caps. This
frame is not evidence of gameplay or native parity. Continue with a bounded
cold trace that reaches the BIOS handoff and records an untruncated
source-copy-to-map/pose/tile-consumer join. See the [combined capture report](docs/source-lock/theron-disassembly/theron-jp-combined-pce-fast-frame3800-cold-capture-run3-20261204.md)
and [exact-frame capture guide](docs/theron/THERON_EXACT_FRAME_SNAPSHOT.md).

## 2026-12-04 — bind JP `$5D5F` candidate bytes to cold media reads

An isolated authentic JP cold capture now joins all 64 bytes of the `$5D5F`
window at physical `$105D5F-$105D9E` to Track 02 reads at LBA 4748. This LBA
uses the matching `TQJP.cue` INDEX 01 start LBA 3738; the verifiers now accept
explicit CUE geometry while retaining their legacy default. The disassembly
is recorded as a partial byte window and does not establish routine, caller,
or pose semantics. The run did not observe the BIOS `$E11D` launch branch, a
CD IRQ, or accepted handoff, so this is not gameplay or parity evidence. Next,
trace the downstream consumer after a successful cold handoff and source-bind
active-map, pose, and tile state. See the [run 8 report](docs/source-lock/theron-disassembly/theron-jp-5d5f-cold-source-join-run8-20261204.md)
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-04 — preserve CUE sibling media through native resolution — resolved

An authentic JP CUE bundle with all 19 referenced track files was staged in
the ignored `.firestaff/data/theron` directory. A native Debug launch using
the CUE path selected `pce-jp-cue-iso` and reached the runtime, but resolved
Track 02 to a hash-named user-cache ISO. Follow-up work now retains the
authenticated CUE package context and accepts the authentic WAVE data chunk's
partial final sector. The focused Debug real-media test passed three loops for
both direct CUE and JP directory routes, verifying Track 01 CDDA streaming of
8,263,060 bytes and the Track 19 name bank/item mapping. See the [follow-up
record](docs/theron/THERON_CAPTURE_READINESS.md#jp-cue-and-native-directory-follow-up-2026-12-04),
[real-data inventory](docs/theron/THERON_REALDATA_INVENTORY.md), and
[existing native CUE boot coverage](tests/test_theron_v1_jp_cue_runtime_boot.sh).

## 2026-12-04 — source-bind the JP native start pose and viewport

With authentic JP Track 02, native `enter,enter,action` startup reaches
`theron-runtime`, loads four dungeon source headers and 455 nonzero tiles.
Authentic `TQJP19.iso` also opens the JP Track 19 name bank and the proven
Sarmon item mapping; `TQJP02End.iso` completes the verified JP ISO projection.
The resulting party coordinate/heading is still `FIRST_FLOOR_FALLBACK`, and
production dungeon square-to-tile/UI rendering remains gated. Continue with a
cold reference trace that joins authenticated source reads, active-map and pose
consumers to the VDC tile consumer and same-frame VDC/VCE/VRAM scene. Then
implement only that source-bound route and compare a native scene to the paired
retail frame. Do not promote inferred fixture mappings. See the [native probe
record](docs/theron/THERON_CAPTURE_READINESS.md#native-direct-start-debug-probe-2026-12-04),
[real-data inventory](docs/theron/THERON_REALDATA_INVENTORY.md), and
[start-pose audit](docs/source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

## 2026-12-04 — acquire a progressed authentic JP BRAM

No progressed JP BRAM has been produced. The earlier isolated TRV2
save-acquisition session remains at `Game Over`; its `.mcs` directory is
empty, and its `.sav` matches the known empty 2 KiB BRAM (MD5
`dbdedb0ec809227b289c2bc5b18b9c9d`). A separate isolated authentic-media run
reached the first-person Akutuba view after multi-second menu holds, but its
BRAM also remains empty and its autosaved `.mca` is rejected by Firestaff's
normal inspector because it has no embedded preview. The state-only source
inspection does not establish a progressed save. The original manual says
saves are written automatically only when a stage is cleared; stopping
mid-stage cannot create one. Mirror resurrection is a gameplay mechanic and
is not the save trigger. Complete Aku-Tu-Ba in an isolated run, verify the
changed BRAM and campaign state against the existing source-locked layout,
then use that authentic file for positive JP Continue coverage. Preserve the
original media and empty-BRAM baseline. See the [manual's save
instructions](https://mocagh.org/ftl/theronsquest-manual.pdf#page=3),
[independent first-person state report](docs/source-lock/theron-disassembly/theron-jp-independent-firstperson-state-only-20261204.md),
[capture readiness note](docs/theron/THERON_CAPTURE_READINESS.md#jp-progressed-bram-acquisition-2026-12-04),
and [native empty-BRAM regression](DONE-theron.md#2026-10-31--verify-the-authentic-empty-jp-bram-at-native-m11-startup).

## 2026-12-04 — resolve the state-only D334/C8 directional trace

Three UP and three DOWN-control replays from the same emulator-generated
state verify scripted polls at `$44C1`. The UP runs follow the D334 V5 path
through `$D534` and write `$C8`; the controls do not. This association does
not establish input causality, `$C8` semantics, a cold-loaded source copy, or
a rendered movement result. Continue with a source-bound cold capture that
joins input, the `$D334` route, `$C8` consumers, and an atomic retail frame
before assigning gameplay meaning. See the [directional trace report](docs/source-lock/theron-disassembly/theron-jp-d334-c8-direction-state-only-20261204.md).

## 2026-12-04 — keep the r22 state re-read diagnostic-only

Re-reading the private r22 state against authenticated JP Rev. 1 media
validated a unique descriptor/map span in HuC CD RAM bank `$74` and observed
BaseRAM bytes `$40/$41 = $02/$03`. Those values are not confirmed party
coordinates, and the zero-preview state is still rejected by Firestaff's
normal inspector. No active-map, pose, tile-consumer, cold-loader, or renderer
join was produced. Continue from an authentic cold route that joins source
identity through the guest consumer before assigning meaning to these fields.
See the [r22 diagnostic follow-up](docs/source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md#follow-up-diagnostic-state-inspection-2026-12-04).

## 2026-12-04 — source-bind the pose-candidate instruction contexts

The movement-context trace V5 now records bounded instruction/register/MPR and
stack-byte contexts at ten static reader/callee candidate PCs. The instrumented
PCE Fast source compiled on TRV2; a separate clean build produced a binary
containing the V5 observer marker. The focused parser/instrumenter tests passed
in repeated loops. That initial build/verifier entry predates the state-only
V5 replay documented below, so it does not identify a loaded copy or runtime
field meaning. Next, capture authentic JP cold
execution, join physical PC/MPR windows to exact Track 02 source bytes, then
follow the selected reader to independently verified active-map, pose and tile
consumers. The offline source-window verifier checks complete V5 code windows
against the authenticated JP raw BIN projection and reports all candidate
LBAs/raw offsets; repeated matches do not select a loaded copy. Keep the
first-floor fallback gated. See the [observer contract](docs/source-lock/theron-disassembly/theron-jp-pose-candidate-instruction-context-tool-20261204.md),
[source-window verifier](scripts/verify_theron_jp_pose_candidate_context_source.py),
[static caller dataflow](docs/source-lock/theron-disassembly/theron-jp-candidate-reader-static-caller-dataflow-20261203.md),
the [authentic-media target verifier](scripts/verify_theron_jp_static_reader_target_copies.py),
and [start-pose audit](docs/source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

The V5 source-window verifier now rejects duplicate fields and validates the
logged MPR1-backed stack addresses and derived return candidate before
matching runtime code windows to authentic JP Track 02. Focused parser checks
cover malformed rows. This hardens evidence intake only; a matching retail
source occurrence, map/pose ownership, rendering and native gameplay parity
remain unproven.

A bounded state-only V5 replay now records 884 authentic JP locator-table reads
joined to `$50D2/$50D6` instruction contexts. Source windows at `$50D2`, `$50D6`
and `$4FA7` match six repeated Track 02 occurrences each; the active copy is
therefore not identified. This capture does not establish a cold CD handoff,
game response to input, active-map/pose ownership, rendering or native parity.
See the [V5 locator analyzer report](docs/source-lock/theron-disassembly/theron-jp-map-locator-read-analyzer-20261203.md#state-only-v5-capture-2026-12-04).

A follow-up V5 state-only replay source-matches `$50E4 JSR $4FA7` and captures
the callee's MPR1-mapped stack bytes: 434 of 434 sampled caller/callee pairs
share the MPR page and derive return candidate `$50E7`. Both code windows have
six repeated authentic JP Track 02 candidates, so loaded-copy identity remains
open. This does not establish cold loading, gameplay input causality, active
map/pose semantics, or video output. Continue with a cold CD-read-to-RAM-write
source join, then follow the selected map reader to pose and tile/video
consumers. See the [caller/callee capture report](docs/source-lock/theron-disassembly/theron-jp-map-locator-read-analyzer-20261203.md).

A follow-up disassembly relates the unique `$50D2` source window to six
conditional same-page `$4FA7` callee candidates. The state-only capture below
source-matches the caller/callee windows and verifies the `$50E7` stack return,
while six repeated media copies remain. A cold CD-read-to-RAM-write join is
still needed to select the loaded candidate before joining the reader to
active-map, pose, and VDC/VCE/VRAM evidence. See the
[`$4FA7` candidate audit](docs/source-lock/theron-disassembly/theron-jp-4fa7-same-page-source-candidate-20261204.md)
and [authentic-media verifier](scripts/verify_theron_jp_4fa7_same_page_candidate.py).

## 2026-12-03 — re-run native regional gameplay routes on authentic media

Three loops of the full Track 02 loader regression passed for authentic JP
Rev. 1 and US raw media, with the verified full JP ISO projection, authentic
empty suffix, and Track 19. Three loops each of the native JP SDL
keyboard/keypad/Button II/mouse-panel/touch/interaction route and the native
US SDL keyboard-action route also passed. This verifies bounded native
regional data and input routes, not complete rendering/audio parity, physical
mouse behavior, campaign/save parity, or a source-bound JP retail start pose.
See the [regional runtime regression record](docs/source-lock/theron-native-regional-runtime-regressions-20261203.md).

## 2026-12-03 — correct the `$6A99` locator observation

`$6A99` is an authentic JP Track 02 data-table address, not an instruction
entry point. The run 1 observer incorrectly watched instruction execution at
PC `$6A99`; its zero rows therefore say nothing about reads from the locator
table. The separate cold trace retained 20 `$50D2/$50D6` instruction contexts,
but their MPR2 was `$80` and Page1 `$2A/$2B` was zero, so they do not bind those
contexts to the retail table. A different autoloaded state-only trace records
`$50D2/$50D6` reads from `$6A9D/$6A9E` through MPR3 `$74`; it is not a cold
handoff or gameplay capture. No same-run locator-list read receipt was
collected in run 1. Replace the PC watch with a bounded data-read observer at
the mapped `$6A91-$6B02` source span, joined to `$50D2/$50D6` contexts and
authenticated JP bytes. The trace instrumenter now emits bounded
`$50D2/$50D6` data-read rows for the mapped span through MPR3 `$74`; its counter
and truncation marker are separate from the map-array observer. The analyzer
and tests enforce address and source-byte joins. Run 1 predates this observer,
so retain its rejected-run and evidence-boundary report; do not infer active-
map or pose semantics. The next useful trace must pair the new reads with
context, identify the loaded source copy, and join downstream active-map/pose
consumers. See the [read analyzer contract](docs/source-lock/theron-disassembly/theron-jp-map-locator-read-analyzer-20261203.md),
[analyzer](scripts/analyze_theron_jp_map_locator_context.py), and [corrected
run 1 report](docs/source-lock/theron-disassembly/theron-jp-map-locator-cold-capture-run1-20261203.md),
[authentic table analysis](docs/source-lock/theron-disassembly/theron-jp-akutuba-map-index-reader-20261101.md),
and [static caller dataflow note](docs/source-lock/theron-disassembly/theron-jp-candidate-reader-static-caller-dataflow-20261203.md).

## 2026-12-03 — static caller dataflow does not close the start-pose gap

Authentic JP Track 02 contains recurring static candidates for the `$C5AE`,
`$C5DC`, `$A007`, and `$A097` reader windows. Their caller-level register
flows and branch behavior are now recorded, but the copies recur, the target
callees cross MPR windows, and no runtime fetch-to-source join chooses the
loaded copy. These observations do not identify the candidate RAM fields or
prove map, coordinate, heading, or tile semantics. Keep the first-floor
fallback gated. The next capture needs MPR-bound callee fetches and source
identity, followed by a same-route active-map/pose/tile-consumer join. See the
[static caller dataflow note](docs/source-lock/theron-disassembly/theron-jp-candidate-reader-static-caller-dataflow-20261203.md),
[candidate-reader report](docs/source-lock/theron-disassembly/theron-jp-candidate-2040-2041-readers-run18-20261203.md),
and [start-pose audit](docs/source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).
The follow-up static target-copy audit finds six `$C5AE` copies calling
`$5D5C` and a seventh calling `$5D5F`; the seven `$C5DC` callers all call
`$C160`, but their seventh candidate target body differs. These remain static
offset correlations. Trace the candidate fetches with physical PC and MPRs
before assigning runtime source ownership or semantics. See the [target-copy
audit](docs/source-lock/theron-disassembly/theron-jp-candidate-reader-static-target-copies-20261204.md).

## 2026-12-03 — delayed-door source integrity is covered; retail semantics remain open

The native delayed-door dispatcher now requires an exact match between the
live target and its authenticated category-door source record, including the
origin fields, record identity and complete raw bytes. The authentic US
real-media regression rejects sixteen independently altered target identity
fields and a post-queue mutation to the live actuator's raw bytes. Rejected
events remain pending; restoring authentic source data permits the existing
four-tick transition. Three TRV2 loops passed with both authenticated regional
Track 02 files supplied. The data-integrity guard is covered; retail actuator
interpretation, timing, complete door behavior and gameplay parity remain
open. See the [source-lock note](docs/source-lock/theron-delayed-door-target-provenance-20261203.md).

## 2026-12-03 — source-match candidate BaseRAM `$2040/$2041` reader windows

Runs 17 and 18 have distinct main-RAM consumer sidecars (different SHA-256 and
capture IDs), each with 32 reads of physical `$1F0040` and `$1F0041`. Three
analyzer loops on each authentic-data capture matched 18 of 20 distinct reader
contexts' exact code windows to JP Rev. 1 Track 02;
the matched windows recur at multiple static copies. Some readers load the
bytes into X/Y, while other code combines them with `$3F`. This remains a
source-byte correlation only: it does not prove party-position, map-selector,
or tile semantics, nor select the loaded source copy. Both sidecars have an
unresolved global `$0241` truncation marker. Next, statically identify the candidate
reader/caller routines and prove their source mapping before instrumenting
candidate fields in a fresh retail route. See the [candidate-reader
report](docs/source-lock/theron-disassembly/theron-jp-candidate-2040-2041-readers-run18-20261203.md),
[analyzer](scripts/analyze_theron_jp_candidate_pose_field_reads.py), and
[start-pose audit](docs/source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

## 2026-12-03 — reject the misfiltered cold code-source attempt (run 26)

Run 26 targeted LBA 3964 due to a raw-payload/ISO projection offset error; the
unique TAI byte window is at LBA 3740 user offset 9. The trace saw `$EA9C`
write the bytes to `$1F1809–$1F1810`, but retained no CD reads for its filter,
so it adds no source-to-RAM evidence. It also lacked `$E11D`, CD IRQ, and an
accepted transition. The temporary capture output was removed. Use run 18's
same-event source-copy join as the valid evidence; do not merge run 26 into the
run 25 execution claim. See the [rejection report](docs/source-lock/theron-disassembly/theron-jp-ram-code-source-window-run26-rejected-20261203.md),
[run 18](docs/source-lock/theron-disassembly/theron-jp-ram-code-source-window-run18-20261203.md),
and [run 25](docs/source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run25-20261203.md).

## 2026-12-03 — resolve the `$AE66` stack candidates to their mapped image

The 99 r20 `$AE66` contexts report `MPR0=$FF`, `MPR1=$F8` and
`caller_return_pc=$FFFF`; their separate stack-value candidates are `$0D08`
and `$0D0A`. With the recorded `MPR0=$FF`, those logical addresses resolve through the
I/O bank in Mednafen, not System Card ROM or Track 02. The earlier BIOS-bank
projection was incorrect and is withdrawn. The trace still does not establish
whether MPR0 changes before a return, and neither candidate is a verified
caller. The bounded context instrumenter now records raw stack bytes/addresses
and a 128-instruction window once for each candidate, but stack-write
provenance and mapping changes remain open. Capture the actual stack writes,
pointer, mapped page and source-matched caller/interrupt PCs before attributing the
`$AE66` reader. See the [mapping-correction report](docs/source-lock/theron-disassembly/theron-jp-map-reader-stack-candidate-mapping-correction-20261203.md)
and the [r20 lookup report](docs/source-lock/theron-disassembly/theron-jp-ae66-map3-lookup-correlation-20261202.md).

## 2026-12-03 — keep the JP cold frame capture below the gameplay boundary (run 9)

Cold run 9 moved RUN to frame 480 and captured the authentic JP Rev. 1 story
card at exact frame 2880. The frame receipt aligns with the scripted-input
frame, but the wrapper rejected handoff: `$E11D`, CD IRQ, game `$E009`, and an
accepted transition were absent. The `run-path` I/O/RAM filter retained only
2 of 30 verifier addresses, and the decision trace reached its row cap. This
is a display observation, not evidence that the scheduled input caused the
screen or that retail gameplay began. Use a filter compatible with the full
verifier contract, then capture the cold source-to-RAM handoff and join the
active map, party pose, and tile consumer. See the [run 9 report](docs/source-lock/theron-disassembly/theron-jp-title-frame-cold-capture-run9-20261203.md),
[exact-frame guide](docs/theron/THERON_EXACT_FRAME_SNAPSHOT.md), and
[native start-pose audit](docs/source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

## 2026-12-03 — join the JP cold display to retail map and pose provenance

Exact-frame cold run 6 shows a first-person dungeon-like display at frame 5400
from authentic JP Rev. 1 media. Its 15 long-hold scripted events were all
followed by matching controller and mask reads, including one non-System-Card
poll witness at `$44D2`. The wrapper still rejected handoff: BIOS `$E11D`, CD
IRQ, and game `$E009` dispatch were absent, and the complete dynamic
CD-to-RAM chain was not retained. The screenshot and input trace therefore do
not establish retail gameplay or input effect. Continue tracing one cold run
through a verified handoff, then join the active map, party coordinates and
heading, tile consumer, and authenticated source bytes. Keep native runtime
entry gated on a source-bound pose. See the [run 6 report](docs/source-lock/theron-disassembly/theron-jp-pce-fast-frame5400-cold-capture-run6-20261203.md),
[earlier title/story report](docs/source-lock/theron-disassembly/theron-jp-title-frame-followup-20261203.md),
and [start-pose audit](docs/source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

## 2026-12-03 — bind the native start pose to retail evidence

The production Track 02 loader still chooses the first cell classified as
floor and marks that candidate `FIRST_FLOOR_FALLBACK`; it does not claim that
the coordinate or north-facing direction is Theron's retail spawn. The JP
startup bitmap is authenticated, but its source lock does not bind the map to
the party's initial pose. Available cold and save-state captures also lack a
same-run join between the active map, party coordinates, and heading. Keep
runtime-entry admission gated on `RUNTIME_CAPTURE` pose provenance. Next, trace
a fresh retail start through map selection and the party pose consumer, or
establish the same contract from disassembly. See the [source-pose audit](docs/source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md)
and [active-map cold capture](docs/source-lock/theron-disassembly/theron-jp-active-map-cold-capture-20261201.md).

## 2026-12-03 — reach the JP skill display, then trace its producer

Using the authentic JP Akutuba F5 state, a bounded PCE Fast replay opened the
status screen and briefly displayed Apprentice Fighter, Ninja, Priest, and
Wizard. Probe 17 paired the rendered frame-350 view with a frame-340
instruction window and recorded the `$D4EC/$D515/$D52E/$D588/$D534` route.
The rank sidecar still has no complete `$66A7`/`$6EBA` candidate windows, the
two observed helper returns are not linked to XP fields, and executing code
is not joined to an exact same-run Track 02 source occurrence. Probe 18 added
a targeted physical BaseRAM consumer range and joined two `$D588` reads from
`$2E7A=$45` and two `$D59F` reads from `$2E1C=$00` to the corresponding
frame-340 instruction fetches. The target range stayed complete while the
broader stream hit its independent per-offset cap at `$00B4`. This state
replay also has no cold System Card handoff. Next, identify the meanings and
provenance of these fields, capture authentic XP reads and writes plus the
display consumer, and bind executing code to a same-run Track 02 occurrence
before deriving native ranks. See the [probe 18 report](docs/source-lock/theron-disassembly/theron-jp-skill-display-memory-trace-probe18-20261203.md),
[probe 17 report](docs/source-lock/theron-disassembly/theron-jp-skill-display-state-probe-20261203.md),
and [rank trace tool contract](docs/source-lock/theron-disassembly/theron-skill-rank-runtime-trace-tool-20261201.md).

### Frame-locked trace follow-up (probe 17)

The next bounded loop paired an atomic rendered-frame-350 snapshot of the
four Apprentice labels with a frame-340 instruction window. The trace records
the `$D4EC -> $D515 -> $D52E -> $D588 -> $D534` route and the five scheduled
controller events were all read. The rank sidecar still has zero complete
`$66A7`/`$6EBA` candidate windows, and the executing code is not bound to a
unique same-run Track 02 source occurrence. In both retained helper passes,
`$D588` returns A=`$06` and `$D534` stores it to `$C8`; do not infer that
`$C8` is a rank because no independent memory observer or XP link was captured.
Probe 18 closes only the independent read capture for `$2E7A` and `$2E1C`.
Writes, helper return semantics, `$D5A7..$D5C0`, `$77CE/$77CF` pointees, text/
tile fetches, authentic XP fields, and the rank display consumer remain open.
Use the [probe 18 report](docs/source-lock/theron-disassembly/theron-jp-skill-display-memory-trace-probe18-20261203.md)
and [probe 17 trace addendum](docs/source-lock/theron-disassembly/theron-jp-skill-display-state-probe-20261203.md#follow-up-same-run-frame-and-instruction-window-probe-17)
to continue the trace; do not infer semantics from the observed bytes.

## 2026-12-03 — exercise rank tracing from the JP autoloaded dungeon state

Three bounded PCE Fast loops replayed the inspector-accepted authentic JP
Akutuba F5 state with the skill-rank hook enabled. The load receipt is
verified, and guest execution reaches active mapped Theron/Stage-2 selector
code (MPR1 `$F8`, MPR2 `$68`). The trace does not bind that runtime code to a
same-run Track 02 source occurrence or identify the loaded stage-3 record.
All three rank traces contain only headers and zero complete candidate
windows. Runs 2 and 3 record scheduled input delivery at controller polls;
this does not establish a status selection or rank consumer. The captures
report no cold `$E11D` handoff, which is outside this state-only route's proof
scope. Next, reuse the immutable state with a fresh isolated output/profile,
operate the in-game status/skill display, and capture candidate execution,
helper returns and the displayed-rank consumer. Require authentic nonzero XP
and a confirmed return contract before implementing level derivation. See the
[state-only capture report](docs/source-lock/theron-disassembly/theron-jp-skill-rank-autoload-state-capture-run1-20261203.md)
and [static evaluator candidates](docs/source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md).

## 2026-12-03 — join authentic JP TAI execution to destination writes (run 25)

Cold run 25 confirmed both `$3809/$3810` TAI instructions on their exact
physical PCs and joined all 4,570 alternating-source transfer rows to
independent target writes at event delta +1. The TAI verifier passed three
loops. The scoped D365 follow check passed, and all 24 scheduled inputs were
read by the controller path; this establishes polling only. An authentic
raw/ISO projection audit found the eight-byte TAI code window exactly once at
raw user-data offset `0x71009`, ISO projection offset `0x1009`, raw BIN byte
offset `0x81C79`, corresponding to LBA 3740 user offset 9. Cold run 18 already
joined those bytes from LBA 3740 offsets 9–16 to BaseRAM writes in one event
sequence. Run 25 is a separate capture: its capped CD-port trace did not record
the code bytes, so it does not bind its executed TAI to run 18's source copy.
Transfer-buffer meaning remains open.
The wrapper rejected handoff (no BIOS `$E11D`, zero CD IRQ callbacks, 256
authenticated receipts, `transition=missing`), so gameplay and native parity
remain unproven. Next, bind the transfer source to
an authenticated same-run CD occurrence, then trace semantic consumers and
complete handoff/gameplay/render parity. See the [run 25 report](docs/source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run25-20261203.md),
[verifier](scripts/verify_theron_pce_fast_tai_source_window.py), and
[capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-03 — execute the authentic JP TAI code window (run 21)

Cold run 21 recorded execution of both `$3809/$3810` TAI instructions and all
4,570 alternating-source transfer rows from authentic JP Rev. 1 media. Three
validation loops confirmed the exact code bytes, operands, source alternation,
destination sequence, and MPR1 `$F8` mappings. The target-write sidecar was
configured for the wrong physical range and retained only its header, so these
rows are not joined to independent destination-write receipts. Run 22 corrected
the range but capped at 65,536 rows before a TAI trace was available. Next, run
a paired capture with both observers and a sufficient write budget. The buffer
meaning, exact CD source occurrence, handoff, gameplay, and native parity remain
open. See the [run 21 report](docs/source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run21-20261203.md),
[TAI observer](scripts/instrument_mednafen_theron_pce_fast_tai_source_window.py),
and [TAI verifier](scripts/verify_theron_pce_fast_tai_source_window.py).

## 2026-12-03 — audit the copied JP TAI window observer (run 20)

Cold run 20 repeats the authentic Track 02 LBA 3740 → BaseRAM
`$1F1809–$1F1810` source-copy join at events `2528023–2528038` (read-to-write
delta 1, write stride 2). A later disassembly audit corrected the copied
instructions from TII to TAI (`$F3`). The run 20 observer instrumented only
TII (`$73`), so its missing `$3809/$3810` rows provide no evidence about TAI
execution. Its broad TII candidate stream hit its 4,096-row limit. The wrapper
was also rejected because its reduced RAM-consumer quota omitted the `$20C9`
read needed by the D365 join. Next, instrument TAI's alternating source and
destination accesses, then trace the target consumer while preserving the
D365 operand. See the [run 20 report](docs/source-lock/theron-disassembly/theron-jp-ram-code-tii-window-run20-20261203.md),
[capture observer](scripts/instrument_mednafen_theron_pce_fast_tii_source_window.py),
and [run 18 source report](docs/source-lock/theron-disassembly/theron-jp-ram-code-source-window-run18-20261203.md).

## 2026-12-03 — bind the JP `$3809` bytes to authentic Track 02 (run 18)

Cold run 18 joins eight CD reads from LBA 3740 user offsets 9–16 to ordered
BaseRAM writes at `$1F1809–$1F1810`. The copied bytes begin two HuC6280 `TAI`
instructions. Run 20 repeated the source-to-byte-copy join but its TII-only
observer did not instrument these TAI instructions, so target execution
remains unverified. The broader TII candidate stream hit its cap; buffer
semantics remain unknown. The same run's D365 join was rejected because the
reduced consumer quota omitted the `$20C9` read. Continue with a TAI-aware
observer and a bounded consumer trace that preserves the D365 operand. See the [run 18 report](docs/source-lock/theron-disassembly/theron-jp-ram-code-source-window-run18-20261203.md),
[run 20 report](docs/source-lock/theron-disassembly/theron-jp-ram-code-tii-window-run20-20261203.md),
[source-window verifier](scripts/verify_theron_jp_cold_ram_source_window.py),
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-03 — capture the bounded `$D365` comparison follow

Built an opt-in PCE Fast D365 observer on TRV2 and added a verifier that joins
the operand fetch, exact `$20C9` BaseRAM read, and observed BEQ successor in
one shared event sequence. Three patch-application loops passed on isolated
Mednafen source copies; the full instrumented build completed. Authentic cold
run 14 joined the `$D365` operand to logical `$20C9` / physical `$1F00C9`
with value `$02`, verified the `CMP #$FF` flags, and observed fall-through to
`$D36B`. The wrapper and three repeated verifier loops passed the D365 join;
the 24-event input verifier also passed all controller/mask reads. Full
handoff remained rejected: BIOS `$E11D`, CD IRQ, game dispatch, and loader TII
were absent, with only 256 authenticated CD-to-RAM receipts. Run 13 exposed an
outdated helper in the capture copy; run 14 used synchronized verifiers. Run
11 found the executing bytes at physical PC `$0D7365`, outside
the former default code-write destination range, and found seven matching
copies in authentic JP Track 02. Configurable physical write filtering now
allows that region to be observed but cannot establish a unique loaded source
copy. Next, bind a unique source-to-RAM occurrence and map/pose consumer before
assigning gameplay meaning. Keep emulator instrumentation outside Firestaff's
native runtime. See the [run 14 report](docs/source-lock/theron-disassembly/theron-jp-d365-follow-cold-run14-20261203.md),
[run 13 report](docs/source-lock/theron-disassembly/theron-jp-d365-follow-cold-run13-20261203.md),
[tool contract](docs/source-lock/theron-disassembly/theron-jp-d365-follow-trace-tool-20261203.md),
[run 11 report](docs/source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-consumer-run11-20261203.md),
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-03 — extend the exact-frame consumer window (run 11)

Authentic JP cold run 11 aligns rendered/input frame 3800 at shared event
4918365. Its exact-frame surface, VRAM, SAT, VCE, and VDC-state hashes match
the earlier captures. The 300,000-byte CD data-port trace passed five source
verification loops against the authentic JP Track 02; it covers LBAs 3738–5407
and has the same observed-byte hash as the earlier runs. The input verifier
passed all 24 events with following controller and scripted-mask reads (19
System Card polls and five non-System-Card reads); this is polling evidence,
not an input-caused state change.

The expanded main-RAM consumer trace retained 1,387,859 reads and continues
past the frame event. It records 13 reads of logical `$20C9` / physical
`$1F00C9`; the last is at event 4918280, 85 events before the frame, and the
trace records no later read of that address through its end at event 4925626.
The observed `$D365` code-byte window `A5 C9 C9 FF F0 51 C9 00` matches seven
copies in authentic Track 02, but that does not identify which copy was loaded
or prove the field's gameplay meaning. The broad consumer stream separately
hit its per-offset cap at `$0241`.

The wrapper still rejected the run: no BIOS `$E11D`, no CD IRQ, only 256
authenticated dynamic CD-to-RAM receipts, and `transition=missing` at timeout.
The frame is not accepted gameplay or native-parity evidence. Continue by
joining the `$D365` branch successor and `$C9` value to a unique cold
source-to-RAM occurrence, then to an active-map/pose consumer and display
state. See the [run 11 report](docs/source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-consumer-run11-20261203.md)
and [exact-frame guide](docs/theron/THERON_EXACT_FRAME_SNAPSHOT.md).

## 2026-12-03 — align an authentic PCE Fast display frame; handoff remains open

Cold Japanese Rev. 1 PCE Fast run 1 wrote and wrapper-validated an exact
frame-3800 snapshot from authentic Track 02 media and System Card v3.0. Its
receipt joins rendered frame 3800 to scripted-input frame 3800 at shared event
3165143. The declared 341×232 PCE display rectangle shows a corridor-like
scene and Theron status/control graphics. All 24 scheduled input events were
followed by controller and scripted-mask reads, which confirms delivery and
polling but not input causality. The wrapper rejected the game handoff: no
BIOS `$E11D` carry branch or CD IRQ was observed, and only 256 authenticated
dynamic CD-to-RAM receipts were available. Do not assign retail gameplay
semantics or use the frame as native parity evidence. Continue joining the
cold transfer/source to the active map and pose consumer. See the [run 1
report](docs/source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-cold-capture-run1-20261203.md)
and [snapshot guide](docs/theron/THERON_EXACT_FRAME_SNAPSHOT.md).

## 2026-12-03 — join the `$D534` store to BaseRAM (run 8)

Authentic JP cold UP run 8 used the V5 observer and an instrumented PCE Fast direct-write path. In one shared event sequence, `$D52C BNE $D534` was taken at 1424716, `$D534 STA $C8` fetched with A=`$FF` at 1424717, the direct BaseRAM writer recorded `$FF` at logical `$00C8` / physical `$1F00C8` from PC `$D534` at 1424718, and `$D536` fetched expected bytes `AE 0E 29` at 1424719. The V5 observer ended `d4ec_descriptor_d534_store_dispatched route=bcc_direct` after 27,059 guest fetches.

All 24 scheduled replay events were followed by matching controller reads (19 System Card, five non-System Card polls); this is polling evidence, not input causality. The target-write trace retained 2,700 rows below its 4,096-row cap. The wrapper remains blocked without BIOS `$E11D`, CD IRQ, complete dynamic CD-to-RAM receipts (only 256 authenticated receipts were available), and an accepted transition. The capture does not establish `$C8` gameplay meaning, a unique loaded source copy, or native parity.

The run's general consumer sidecar uses `RdMem()`, but direct zero-page opcodes read `HU_Page1[EA]` without that hook. A capture-only instrumenter now routes those `LD_ZP*`, `RMW_ZP*`, and indirect pointer-byte reads through the bounded consumer observer with MPR1-resolved physical addresses. Authentic cold run 11 recorded `$D528` pointer-byte reads at physical `$1F00C5/$1F00C6`, confirming the hook on real runtime data. Run 12 exercised the same build with exact `$1F00C8` read/write filters and reached `$D534`, but its consumer sidecar hit the 1,048,576-read ceiling before the retained writes. Authentic run 13 ended its consumer stream before the `$D534` writes. Run 14 added the SET `$F4` read hook, ran for 600 seconds, and recorded one initial `$1F00C8` read with no later target-range reads through the final write at event 4,539,519; the exact-range sidecar did not truncate. This is bounded negative evidence for this route and capture, while the broad consumer sidecar separately capped at unrelated offset `$0241`. See the [run 14 report](docs/source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run14-20261203.md), [run 13 report](docs/source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run13-20261203.md), and [direct-page consumer trace note](docs/source-lock/theron-pce-fast-direct-page-consumer-read-20261203.md) and [run 12 report](docs/source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run12-20261203.md).

Run 14 closes the bounded post-store read check for the observed D334 route: exact-range consumer coverage remained untruncated through the final `$D534` write and recorded no later `$1F00C8` read. Continue with the `$D52E` classifier-return route and an exact Track 02 LBA-to-RAM source join before assigning `$C8` semantics. Keep reference instrumentation out of Firestaff runtime. See the [run 13 report](docs/source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run13-20261203.md), [run 8 report](docs/source-lock/theron-disassembly/theron-jp-d334-cold-up-run8-20261203.md), [V5 observer contract](docs/source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md), [D4EC disassembly](docs/source-lock/theron-disassembly/theron-jp-d4ec-cold-callee-disassembly-20261203.md), and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

### Historical run 4: follow the `$D4EC` cold callee branch

Authentic JP cold UP run 4 verified the V3 D334 continuation through `$D4EC`
and the source-matched `$D4EF BEQ` fall-through, `$D4F1 CMP #$0D`, and taken
`$D4F3 BCC $D515` route. The successor fetch at `$D515` matched opcode `$0A`;
`A=$02`, lazy `ZNFlags=$00000002` at BEQ, carry clear at BCC, and `X=$01` at
the successor were recorded. This route bypasses `$D4F5 LDX $DB`; X is not a
`$DB` read. The capture stopped after 27,045 guest instruction fetches.

All 24 scheduled inputs were applied and read during their active holds (19
System Card and five non-System-Card poll reads). This is poll evidence, not
input causality or a gameplay effect. The scoped wrapper checks passed for
System Card status, callback state, I/O/RAM, decision, and input consumption;
the complete handoff remained blocked without BIOS `$E11D`, CD IRQ, complete
dynamic CD-to-RAM receipts, and a transition receipt. The target-writer trace
retained 3,115 rows; the broader 26,664-row main-RAM consumer trace reached its
per-offset cap at `0241`, and the CD-RAM writer-PC trace reached its
131,072-row sample cap.
See the [run 4 report](docs/source-lock/theron-disassembly/theron-jp-d334-cold-up-run4-20261203.md)
for the capture ID, authentic media and trace hashes.

The planned `$D515` continuation was completed by historical runs 5 and 8;
run 8 joined the direct BaseRAM write and `$D536` successor. The `$D4FE` route
and alternate `$D4F5/$D4F7` `$DB` route remain unobserved. Exact source-copy
ownership still needs an LBA-to-RAM load join; `$290D`, `$2912`, and `$2920`
gameplay meanings, input causality, native parity, and all broader gameplay
features remain open. Keep reference instrumentation out of the Firestaff
runtime. See the [D4EC disassembly](docs/source-lock/theron-disassembly/theron-jp-d4ec-cold-callee-disassembly-20261203.md),
[V3 observer contract](docs/source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md),
[run 3 call-entry report](docs/source-lock/theron-disassembly/theron-jp-d334-cold-up-run3-20261203.md),
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

### Historical V2 call-entry capture

Run 3 verified the V2 D334 path from the source-matched `$D349` arm and
same-run `$2912=$10` write/read join through `$D337`, `$D339`, and `$D341`.
The carry was clear; execution followed `$D343 → $D3BC` to `$D4EC` call
entry. The observer ended after 27,041 instruction fetches. The 24-event plan
was read at following controller polls in every event. Its wrapper remained
blocked without BIOS `$E11D`, CD IRQ, authenticated dynamic CD-to-RAM receipts,
and a complete handoff. The main-RAM consumer trace was truncated at its
per-offset limit for offset `0241`. See the
[run 3 report](docs/source-lock/theron-disassembly/theron-jp-d334-cold-up-run3-20261203.md).

The first 2026-12-03 cold replay for this observer ended
`unexpected_successor`: the earlier P-bit predictor expected `$D346` from
P=`$95`, but the immediate next fetch was `$D339`. This does not establish a
game branch mismatch; PCE Fast's source uses lazy `HuCPU.ZNFlags` for BNE, so
the observer prediction was invalid. The main-RAM target-writer filter also
used a logical address where the observer expects a physical address, leaving
that sidecar empty. Corrected run 2 rebuilt the observer, used physical
`$1F0912` for the writer filter, and produced the scoped joined result below;
the first run itself did not observe BIOS `$E11D` or establish gameplay parity.

## 2026-12-02 — initial cold `$D349` UP-follow capture (historical)

The first bounded PCE Fast follow capture is installed at the unique instruction-fetch
and dispatch anchors. It triggers once when logical PC is `$D349` and A is
`$10`, then records a bounded instruction window with code bytes, physical
and logical PCs, registers, MPRs, and capture event sequence. The focused
instrumenter regression passed three loops and the isolated TRV2 build
contains the hook; the clean-source controller-wait patch dry-run also passes
with the PCE Fast build selected. A 300-second cold JP UP capture applied all
24 scripted events, triggered the hook and completed 2,048 rows; three source
comparison loops matched every row to seven byte-identical JP Track 02 copies.
The matched 300-second neutral control reached frame 4240; three verifier
loops confirmed all 23/23 startup/Button I events and no D349 trigger. The
observed trigger falls within the UP hold and is absent from the neutral run.
Both full wrappers remain rejected: `$E11D` and completed transition receipts
are absent, and the loaded occurrence remains unknown. The following `$D334`
reads of `$2912` are joined in the [consumer-read report](docs/source-lock/theron-disassembly/theron-jp-d349-input-consumer-read-20261202.md),
but no comparison branch outcome or gameplay state change is established.
Bind the executing bytes to a unique cold CD-to-RAM load occurrence and follow
the later consumer before assigning movement semantics. See the [UP run 2
report](docs/source-lock/theron-disassembly/theron-jp-d349-up-cold-run2-20261202.md),
[matched neutral control](docs/source-lock/theron-disassembly/theron-jp-d349-neutral-cold-run1-20261202.md),
[short run 1 rejection](docs/source-lock/theron-disassembly/theron-jp-d349-up-cold-run1-rejected-20261202.md),
[trace-tool contract](docs/source-lock/theron-disassembly/theron-jp-d349-follow-trace-tool-20261202.md)
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-02 — extend the cold `$D349` follow window (historical)

The observer maximum was raised to 4,096 rows and zero-padded decimal input
was normalized. A fresh isolated PCE Fast build completed on TRV2, and the
subsequent authentic cold UP run filled all 4,096 rows without capturing the
consumer branch. The eight-event sequence gap after the capped window does not
bound the missing instruction count. This historical capture and its rejection
are documented in the [run 3 report](docs/source-lock/theron-disassembly/theron-jp-d349-up-cold-run3-20261202.md).
Do not assign field or movement semantics from the bounded trace. See the [tool contract](docs/source-lock/theron-disassembly/theron-jp-d349-follow-trace-tool-20261202.md)
and [capture-readiness summary](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-02 — join the `$D349` writer to `$D334` reads

Three loops re-read the retained cold-UP and matched-neutral consumer sidecars
and checked their `$D334` instruction bytes against all seven corresponding
copies in authentic JP Rev. 1 Track 02. UP read `$2912=$00` at `$D334` just
before the `$D349` row, whose first instruction row has A=`$10` and
`STA $2912`; the next recorded `$D334` read came eight event-sequence numbers
after the 2,048-row window ended and saw `$10`, followed by eleven more reads
of `$10`. The neutral trace contains no D349 trigger or `$D334` read of
`$2912`. This is a byte- and sequence-bound read correlation, not evidence of
branch outcome, field semantics, causality, or movement. The seven source
copies remain indistinguishable, and both cold wrappers still lack `$E11D`
and a completed transition. Next bind the executing bytes to a unique cold
CD-to-RAM occurrence and trace the consumer successor. See the [consumer-read
report](docs/source-lock/theron-disassembly/theron-jp-d349-input-consumer-read-20261202.md).

## 2026-12-02 — keep Theron item use within its verified source boundary

The native in-dungeon Theron dispatcher sends `USE_ITEM` through the Theron
boot runtime to `THERON_CMD_USE` on the facing cell. Current mechanics only
attempt a door action, whose retail actuator remains source-gated. The
standard Theron path does not enter the shared M11 item-use routine, and that
public routine now rejects Theron state before any DM1 potion or legacy
food/water behavior. The dedicated isolation regression verifies the call
leaves Theron state unchanged in three consecutive TRV2 loops. The broader
launcher-boundary target did not pass on TRV2: it lacked staged authentic
Theron media and reported 13 failures in title-hold and input-control checks;
rerun that target on the media-equipped runtime and resolve any reproduced
failures. No authentic Theron item-use effect is ready to port:
the JP wooden-shield regression proves pickup/select/drop only. Keep item
effects fail-closed until an authentic T900 consumer and resulting state are
captured and bound. See the [routing boundary report](docs/source-lock/theron-native-use-item-routing-boundary-20261202.md),
[JP item transaction](docs/source-lock/theron-native-jp-sdl-item-transaction-20261202.md),
and [T900 proof boundary](docs/source-lock/theron_t900_proof_2026-08-08.md).

## 2026-12-02 — join cold first-person input polls to gameplay consumers

The longer-hold recapture closed the earlier input-trace-cap blocker: three
authentic JP Rev. 1 cold PCE Fast loops verified all 23 scripted events at
following controller reads, including four non-System-Card poll witnesses at
the observed `$44C1/$44D2` game-region sites. This remains poll evidence only;
the zero-preview state is still rejected by Firestaff's default inspector.
Continue by binding the actual game-owned input consumer and resulting state
change, then join the authentic CD-to-RAM writer, active-map selection,
pose/tile consumer, and video frame. Do not infer runtime semantics from MPR
mapping or treat the diagnostic-only state as an accepted save. See the [cold
input receipt](docs/source-lock/theron-disassembly/theron-jp-first-person-cold-input-poll-receipt-20261202.md),
[source-bind report](docs/source-lock/theron-disassembly/theron-jp-first-person-empty-preview-state-source-bind-20261202.md),
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

The authenticated `$AE66` JP Map 3 lookup now has a bounded native decoder
for its observed raw byte sequence. Continue by binding this decoded source
to the loaded code occurrence and actual active-map/pose consumer before
using it in movement or rendering. See the [source-correlation report](docs/source-lock/theron-disassembly/theron-jp-ae66-map3-lookup-correlation-20261202.md).

## 2026-12-02 — source-map the `$D220` pointer path under controlled movement

The optional Mednafen pointer instrumenter now includes the observed branch
successor `$D220-$D25F` and raises its bounded pointer sidecar quota from
20,000 to 100,000 rows. Three local instrumenter regression loops and the live-capture contract checks
passed. An opt-in D220-only mode now samples every 64th instruction entry in
the `$D220-$D25F` window; the PCE Fast reference emulator was rebuilt on TRV2
with this hook from an isolated Mednafen 1.32.1 source copy. A 45-second
state-only capture then completed all 41 scripted device updates and retained
2,472 pointer rows at `$D220` with no truncation. The four watched pointer-RAM
writes matched the earlier state-only runs; no controlled input effect is
established. The generated state is not cold-load
gameplay evidence, and the executing bytes are not bound to a unique loaded
Track 02 occurrence. Capture completed controlled deltas, bind the code through
the authentic loader, and join changed RAM to its consumer before assigning
pointer/action semantics. See the [sampled mouse capture report](docs/source-lock/theron-disassembly/theron-jp-state-only-d220-sampled-mouse-capture-20261202.md),
[earlier capture report](docs/source-lock/theron-disassembly/theron-jp-state-only-d220-pointer-capture-20261202.md),
and [tooling report](docs/source-lock/theron-disassembly/theron-jp-pointer-trace-window-extension-20261202.md).

## 2026-12-02 — bind payload-valid map-reader candidates to the cold loader

The map-reader context verifier now authenticates MODE1/2352 user-data
payloads and rejects header/trailer and cross-payload matches. Three TRV2
loops using the authentic JP BIN preserve the previously reported 7/7/6 static
candidates at `$5999`, `$599D`, and `$C208`. Repeated payload occurrences do
not identify the loaded code copy. Obtain a cold authenticated CD-to-RAM and
instruction-fetch join for these windows, then bind the selected consumer to
the active map, party pose, and an atomic VDC/VCE/VRAM frame. Keep the r22
save-state traces as reference only; they establish no gameplay or native
parity. See the [projection report](docs/source-lock/theron-disassembly/theron-jp-map-reader-payload-projection-verifier-20261202.md)
and [r22 report](docs/source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md).

## 2026-12-02 — trace the state-only mouse path beyond the pointer sidecar cap

Three authentic-media mouse replays and a Button I replay used an
emulator-generated state. Their pointer sidecars all reached the 20,000-event
cap. The retained `$D1BE/$D1DD` read-value streams were identical across the
different scripted inputs, and the Button I run did not reach `$D515`,
`$D530`, or `$D588`. `$D1E0` branches to `$D220`. The optional instrumenter
now covers `$D220-$D25F` and raises its pointer-sidecar cap to 100,000. Three
one-second state-only loops retained 1,342, 1,769, and 1,342 `$D220` register
rows without a sidecar truncation marker. Each loop ended during neutral input;
none applied a nonzero delta or button sample, and all three receipts lack cold
source provenance and report zero watched pointer-RAM writes. A later sampled
replay completed the controlled device sequence; see the current top-level
TODO entry and the [sampled capture report](docs/source-lock/theron-disassembly/theron-jp-state-only-d220-sampled-mouse-capture-20261202.md).
The remaining work is to bind the executing code through a cold loader and join
input-dependent RAM changes to their consumer before assigning pointer or
action semantics. State-only captures establish no world-space mouse behavior
or native parity. See the [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-02 — capture the cold game-owned map and video path after r21

The state-only r21 replay passed bounded A1A9 and A1B7 verifier checks and
read two scripted inputs at BIOS/game polls. It did not bind those observations
to an authenticated cold route: the generated save was autoloaded, the main
receipt reported `variant=unknown`, and no CD source/read or
loader-writer sidecars were present. Map-reader contexts were absent, and the
close-time VRAM/VCE snapshots had no VDC-I/O trace or paired in-game frame.
The emulator logged an attempted open for `TQJP.sbi`, but the local authentic
archive has no SBI and its CUE does not reference one; establish whether this
route needs it without fabricating data. Retain the bounded checks and, from an
authenticated cold session, join CD source bytes through
RAM and map-reader consumers to an atomic VDC/VCE frame plus screenshot. See
the [r21 rejection report](docs/source-lock/theron-disassembly/theron-jp-state-only-r21-consumer-capture-rejected-20261202.md).


## 2026-12-02 — join US consumer PCs to cold source provenance

An isolated run summary reports two authentic US state-only standard-PCE
traces with 64-byte instruction windows at `$5999`, `$599D`, and `$C208`.
Each window has seven repeated raw Track 02 candidates; the authentic media
bytes and all listed offsets were independently rechecked. The state and trace
artifacts are unavailable locally, so runtime rows and MPR mappings remain
provisional. Both wrapper packages were rejected because cold-route receipts
and authenticated CD-to-RAM provenance were absent. Restore and audit the raw
traces, then join the PCs to a cold source/load receipt and accepted gameplay
consumer before assigning semantics. This is separate from JP PCE Fast r20
state-only work and does not prove gameplay or native parity. See the
[US source-map report](docs/source-lock/theron-disassembly/theron-us-map-reader-consumer-instruction-source-map-20261202.md).


## 2026-12-02 — trace JP map-reader outputs and disassemble `$4FA7`

Three original reader-context loops passed scripted-input verification and
matched 682 of 902 bounded nearby `$50E7/$50E9` outputs to map-array read
addresses. A later per-PC quota update retained 1,005–1,013 rows at each of
six reader/store PCs in three fresh loops, without truncation. All three
matched 238 of 314 nearby output/read pairs during frames 175–301. The observed
map-array reads fell in authentic Map 0 or Map 3 ranges; these remain candidate
address joins without active-map or pose semantics. None of the loops
observed a movement-command or movement-state write. The emulator-created
save remains rejected by the inspector's zero preview dimensions. See the
[per-PC trace report](docs/source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md).

The `$4FA7` and `$44E7` routines are disassembled from state-mapped MPR2=`$68`
bytes. Three loops join `$44E7` to MPR3=`$74` and the subsequent Map 0 read;
the separate Map 3 reads occur at `$AE66`, whose source-matched entry and
runtime addresses are documented separately. The short helper entries have
repeated Track 02 projection candidates, so no unique load path is established.
Next, bind the `$6A99` locator-list reads, Map 0 addresses and `$AE66` Map 3
reads to the active-map selector, party pose, tile consumer, and atomic video
state. Keep save-state and cold-loader claims separate. See the
[`$4FA7` report](docs/source-lock/theron-disassembly/theron-jp-state-mapped-4fa7-callee-20261202.md)
and [`$44E7` MPR3 report](docs/source-lock/theron-disassembly/theron-jp-state-mapped-44e7-mpr3-helper-20261202.md),
plus the [`$AE66` Map 3 report](docs/source-lock/theron-disassembly/theron-jp-state-mapped-ae66-map3-read-20261202.md).

The next instrumentation target is the `$AE66` caller and the consumer of
scratch bytes `$AEC0-$AEC2`. A static cross-edition check found both US
`$5999/$599D` 64-byte contexts at seven repeated offsets apiece in authentic
JP Track 02, while the US `$C208` window has no exact JP match. These are
source candidates only; they do not prove which JP copy is loaded or that
these US standard-PCE contexts execute in JP PCE Fast. The address analyzer has now been run against the
authenticated JP Track 02 BIN: each r17-r19 trace has 1,327 candidate Map 0
reads and 64 Map 3 reads from `$AE66`, with no unmatched addresses. The Map 3
addresses classify as candidate cells `(12,0)` and `(12,2)`; these are not
active-map, pose, collision, or rendering semantics. The instrumenter now
records `$AE66`'s stack value as an unverified return candidate and traces
reads/writes of `$AEC0-$AEC2`. A misplaced-hook defect in the separate
indirect-jump-follow installer was repaired with a count-checked,
source-anchored installer. Three patch-only loops and the full PCE Fast TRV2
build passed. Fresh r20 input verification passed both events; its retained
trace contains 623 Map 0 and 30 Map 3 reads, plus 90 matching
`$AEC0-$AEC2` write/read pairs. The analyzer reproduced all 90 latest
write-to-read joins and mapped consumers to observed MPR/physical-PC values;
three invocations produced identical output (SHA-256
`a596c0b3c73bf55ba4af163d3e0f32ab3864c3d95d7d9e2382655a27bbf46ea5`). This
proves byte-flow ordering only, not instruction-byte authenticity or consumer
semantics. The full capture package was rejected because `$40E1` was not
observed.
`$0D08/$0D0A` remain unverified stack-value candidates. Next, obtain accepted
cold JP code-fetch receipts to select loaded source occurrences for
`$5999/$599D`, map the `$AE66` stack candidates, and join the consumers to
active-map selection, party pose, and atomic video state. The updated
instrumenter emits bounded 64-byte windows at the three consumer PCs, and
`scripts/verify_theron_map_reader_consumer_context.py` checks row format,
sequence, MPR-to-PC mapping, per-site coverage, truncation, and exact candidates
in hash-authenticated JP or US Track 02. Set
`THERON_CAPTURE_PCE_FAST_MAP_READER_CONTEXT_VERIFY=1` to require this receipt
in the capture wrapper. Three 45-second state-only replays from an
emulator-generated first-person state passed the wrapper and verifier against
authentic JP media; each retained all three PCs without per-site truncation and
reported the same repeated source candidates. The save state remains rejected
by Firestaff's inspector, and each broader trace hit its main-RAM consumer cap.
No cold CD/load receipt identifies the selected code occurrence. These are
state-only reference traces, not gameplay or native-parity evidence. See the
[r22 report](docs/source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md).
Even a matching window remains a repeated source candidate until a cold
CD/load receipt identifies the selected occurrence. See
the [address-analyzer report](docs/source-lock/theron-disassembly/theron-jp-map-reader-address-analyzer-20261202.md)
and [caller/scratch observer report](docs/source-lock/theron-disassembly/theron-jp-map-reader-caller-scratch-observer-20261202.md),
plus the [cross-edition window comparison](docs/source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md#cross-edition-static-consumer-window-comparison).

**Additional r20 disassembly and source correlation:** the exact 64-byte
`$AE66` entry is unique at JP Track 02 projection offset `0x92666`. Its
source-matched instructions add the indexed Map 3 byte to A, move the result
to X, read three indexed tables at `$6E1D/$6E4F/$6E81`, and write
`$AEC0-$AEC2`. A new analyzer joined all 30 r20 Map 3 reads and all 90
following scratch writes to authentic BIN bytes; three analyzer loops passed.
Each observed `$01` Map 3 byte with A=`$1E` and carry clear gives index `$1F`,
whose retail table bytes `$3C/$63/$18` match the runtime writes. This is a
byte correlation only: it does not prove a loaded source occurrence, active
map, pose, or tile semantics. The same r20 scratch-flow analyzer had treated
the instrumenter's decimal `%u` event sequence as hexadecimal, inflating the
reported maximum distance to 1,642. After correcting that conversion, all 90
write/read joins still pass with 3–5 event distances and two intervening
retained rows. See the [lookup report](docs/source-lock/theron-disassembly/theron-jp-ae66-map3-lookup-correlation-20261202.md)
and [analyzer](scripts/analyze_theron_jp_ae66_map3_lookup.py).

## 2026-12-02 — capture input and map-reader context from a first-person save

Two isolated authentic JP PCE Fast save-state replays passed scripted-input
verification at `$44C1`: r4 applied/read `up@61:120`, and r5 applied/read
`right@61:1,up@181:120`. Both map-index context traces reached the 4,096-row
cap. The runs recorded 2,545 and 2,602 map-array reads, respectively, and no
movement-command or movement-state write. The emulator-created state is from a
first-person dungeon session, but the project inspector rejects its zero
preview dimensions. Treat these as bounded reference traces only. Active-map
selection, pose-bound tile reads, movement semantics, video-state joins, and
native rendering remain unproven. See the [trace report](docs/source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md).

Next: expand/split map-reader capture beyond the sample cap, include the
disassembly-identified `$50E4/$50E7/$50E9` contexts, and join selector, party
pose, tile consumer, and atomic video state in one authenticated replay. Keep
the inspector fail-closed on missing preview dimensions.

## 2026-12-02 — capture the System Card callback return branches

Extended the source-checked branch trace through `$E166` BNE and `$E16B` BCS
in the `$E14C` callback. Initial focused tooling tests passed three loops,
and the isolated PCE Fast build completed on TRV2. The authentic capture then
exposed a missing callback-PC allowlist entry in the exchange decision
verifier; after correction, the captured sidecars passed their scoped
validators, but the focused tests were not rerun. Authentic JP cold capture
`6ea21ffeb70c472ab108ea1a3a8e23e2` recorded 1,314 branch rows joined to
source-checked decisions, including `$E166 → $E168`, `$E16B → $E16D`, and
`$E166 → $E176`. Operand, return-follow, bootstrap, status, callback-state,
and I/O/RAM verifiers also passed. The first wrapper validation used a stale
TRV2 copy of the decision verifier and stopped; after copying the corrected
verifier, the scoped checks passed, but the wrapper was not rerun. The full
capture remains unaccepted: the return-follow trace has no `$E209` or `$E11D`,
all 11 scripted events ended at System Card polls, and no non-System-Card poll
or game handoff was observed. A subsequent independent check matched 2,081
target-follow fetch rows in `$4000-$40E3` to authentic JP Track 02 bytes; this
does not establish that the target code is game-owned. Continue source-bound
tracing of the command and input path while retaining those handoff gates. See
the [capture report](docs/source-lock/theron-disassembly/theron-jp-syscard-callback-branches-run1-20261202.md),
[trace contract](docs/source-lock/theron-syscard-branch-successor-trace-tool-20261202.md#callback-boundary-branch-extension),
and [System Card exchange analysis](docs/source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md).

## 2026-12-02 — complete the authentic v2 `$E1E8` operand recapture

- Source bytes at `$E1E8` are `B2 EC`; HuC6280 decodes this as `LDA ($EC)`, not `LDA ($EC),Y`. The observer and verifier currently use `pointer + Y`, so the 74 scan rows reported in run 2 and callback run 1 are invalid, despite their verifier result.
- Updated the instrumenter and verifier to read the mapped byte at the pointer, versioned the sidecar as v2, and added a negative fixture for `pointer + Y`. Three focused test loops passed, the isolated Mednafen PCE Fast target built successfully on TRV2, and the corrected implementation passed CI at its code-tested revision. The authentic JP v2 operand capture is recorded in [the v2 report](docs/source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-v2-capture-20261202.md): three verifier loops passed for 1,237 compares and 74 pointer reads. The capture package remains rejected because it emitted only 8 of 11 inputs and did not reach `$E11D`; continue the separate handoff investigation below.
- The v2 source and branch joins now pass on authentic rows. Keep historical `$E1C2` comparisons separate from the corrected `$E1E8` scan. The remaining cold-capture gap is complete input delivery and a game-owned handoff.

## 2026-12-02 — capture operands for the JP System Card response branches

Run 2's authentic operand trace passed its source-decision and actual-branch
joins for 1,237 `$E1C2` comparison rows. Its 74 `$E1E8` scan rows used incorrect
Y indexing; the corrected v2 observer later recaptured 74 pointer reads and
passed three verifier loops (see [the v2 report](docs/source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-v2-capture-20261202.md)). The
separate scripted-input check verified all 10 emitted events at System Card
polls, but event 11 was not emitted before timeout. `$E209`, `$E11D`, CD IRQ,
and game-owned polling remain absent, so the complete cold capture was rejected
and no game handoff is established. The next step is to disassemble and trace
the remaining command/status route and input timing toward a game-owned poll,
retaining the source and branch joins. See the [run 2 report](docs/source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md),
[run 1 instrumentation rejection](docs/source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run1-rejected-20261202.md),
and [trace contract](docs/source-lock/theron-syscard-branch-successor-trace-tool-20261202.md).

## 2026-12-02 — trace the JP System Card game handoff after run 7

Run 7 replayed authentic JP media for 240 seconds through frame 3,101. All 11
scheduled inputs were applied and followed by a System Card controller read,
but there were zero non-System-Card polls. The 1,311-row decision/successor
join and 45-row return-follow join passed; `$E209`/`$E11D`, CD IRQ callbacks,
and game-owned handoff were absent, so the wrapper rejected the full package.
Disassemble the command/status exchange and determine what authentic control
sequence reaches a game-owned poll. Keep the BIOS input, source-join, and
handoff gates; BIOS input consumption is not evidence of game input or
gameplay. See the [run 7 report](docs/source-lock/theron-disassembly/theron-jp-bounded-return-follow-run7-20261202.md)
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-02 — investigate incomplete JP replay input and missing handoff (run 5, historical)

Run 5 exercised the narrow branch-successor decision scope against authentic
JP media. The 1,311-row decision stream completed uncapped; all 1,311
successors joined to their decision instructions, and the 45-row return-follow
trace joined `$EC05 → $2CCA → $2CD1 → $4000`. The complete capture remains
rejected: neither `$E209` nor `$E11D` was observed, and only 18 of 21 planned
input events were emitted. The guest-input verifier repeatedly blocks at
frame 2,400. Investigate event delivery and consumption while retaining both
the handoff and full input gates. This establishes no launch, gameplay, or
T900 semantics. See the [run 5 report](docs/source-lock/theron-disassembly/theron-jp-bounded-return-follow-run5-20261202.md)
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-02 — reject the bounded JP return-follow capture (run 4)

Run 4 used the authentic JP MODE1/2048 CUE after the wrapper verified all
3,221 ISO sectors against the authenticated raw Track 02 projection. The
45-row return-follow trace joined `$EC05 → $2CCA → $2CD1 → $4000` and the
same-run bootstrap target. The broad decision trace and v6 target trace still
hit their 8,192-row caps. The branch sidecar recorded 1,237 `$E1C4 → $E1C6`
and 74 `$E1EA → $E1EC` successors, but no `$E11D` successor; its paired
decision trace was capped, so the source-joined verifier did not pass. The
input gate rejected frame 2,760. This establishes neither handoff, launch,
gameplay nor T900 semantics. Next, exercise the new bounded
`branch-successor` decision scope in an authentic capture and keep the full
guest-input gate. See the [run 4 report](docs/source-lock/theron-disassembly/theron-jp-bounded-return-follow-run4-20261202.md)
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-02 — reject the bounded JP T900 consumer capture

An isolated authentic JP ISO cold run emitted all 22 scheduled input events
and recorded 1,056,942 port reads, but the independent input verifier still
rejected the frame-2,880 event because its mask was not exposed before the
next event. The 300-second run reached frame 5,557; the decision and
bootstrap-follow traces each reached their 8,192-row caps, the wrapper wrote
no accepted transition report, and BIOS `$E11D` was absent. The narrow RAM
trace observed reads and writes in logical `$2600-$27FF` (40,189 reads and
29,091 writes), but does not assign T900, map-item, or inventory semantics to
that region. Do not change runtime behavior from this capture. This earlier
result motivated the bounded follow-up documented above. See the [rejected capture report](docs/source-lock/theron-disassembly/theron-jp-t900-consumer-trace-rejected-20261202.md).

## 2026-12-02 — expose the bounded System Card return-follow trace

The compiled PCE Fast instrumentation already traces the `$E206 → $EC05`
service return through `$2CCA/$2CD1`, `$E209`, and the `$E11D` carry branch,
but the standard cold-capture wrapper did not expose that trace. The wrapper
now has an opt-in `THERON_CAPTURE_PCE_FAST_SYSCARD_RETURN_FOLLOW_TRACE=1`
route, restricted to an authentic JP raw Track 02 cold capture or its
sector-verified MODE1/2048 projection. It verifies the return trace against
the raw game BIN, System Card image, and same-run bootstrap-follow trace. The
retained authentic v2 sidecar was re-verified against those inputs in three
TRV2 loops: 45 source-mapped rows joined `$EC05 → $2CCA → $2CD1 → $4000`, with
a bootstrap target join. Run 4 exercised the wrapper through the ISO
projection but still reached neither `$E209` nor `$E11D`, and did not pass
guest-input consumption. See the [capture readiness record](docs/theron/THERON_CAPTURE_READINESS.md)
and [run 4 report](docs/source-lock/theron-disassembly/theron-jp-bounded-return-follow-run4-20261202.md).

## 2026-12-01 — extend the source-bound JP bootstrap trace

The v6 authentic JP capture raised the target-follow bound to 8,192 and reached
BIOS code at `$FCC2`, passing the `$4046` call. Of its target rows, 2,081
instruction windows with logical PCs in `$4000-$40E3` match the hash-verified
JP Track 02 bytes and MPR2 mapping; the structural and source verifiers passed
three loops. Both the 65,536-row bootstrap cap and 8,192-row target cap were
reached; the decision sidecar passed at 3,955 rows. The trace saw no `$E209`
or `$E11D`. The full wrapper rejected the run at its
launch gate before checking scripted-input consumption. The earlier 128-row
cap issue is resolved; narrow the next trace around the BIOS return/decision
leading to `$E209` and `$E11D`, and independently preserve the guest-input
acceptance gate. Do not treat this source-matched prefix as launch or gameplay.
See the [v6 capture report](docs/source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md).

## 2026-12-01 — resolve the service return and launch gates

The bounded authentic follow trace joins 505 instruction fetches from `$2B26`
through `$EC05` to a unique JP Track 02 source window. Static disassembly
shows a 74-byte comparison loop through `$3020` and `$DFB6`, followed by
metadata branches and System Card calls. The observed `$E009` vector jumps to
`$EC05`, but no `$E209` is fetched. The authentic trace now verifies 74 equal
comparison branches. The v2 MPR1-aware hook verified 74 equal operand pairs
that uniquely match the PC Engine CD-ROM identification string at authentic
JP Track 02 offset `0x81360`; the earlier MPR0 attempt is invalid. One bounded
authentic v2 run joined `$EC05` return → `$2CCA` with A=`00` → the complete
zero-result path → `$2CD1 JMP ($2007)` → `$4000` under MPR2=`$80` in 45
source-mapped rows; a same-run bootstrap trace confirms the target dispatch.
The first four target bytes join to authentic CUE LBA 4669 through CD
read/write receipts. The hardened return-follow verifier passed three loops.
The v3 target prefix was source-matched to JP Track 02 through `$4041`, but
that trace stopped before the BIOS call at `$4046`. The later v6 capture passed
`$4046` and matched 2,081 fetched instruction windows through `$40E3` to
authentic JP Track 02 bytes and MPR2 mapping. It still did not reach `$E209` or
`$E11D`, and the wrapper rejected it before checking scripted-input
consumption. Continue with a narrow trace of the BIOS return/decision path and
retain both acceptance gates; neither the signature nor a longer source-matched
prefix proves game launch or gameplay. See the [v3 capture report](docs/source-lock/theron-disassembly/theron-jp-syscard-decision-v3-cold-capture-20261201.md)
and the [v6 capture report](docs/source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md).
A separate v4
bootstrap-follow sidecar observed
`$2259=$04` selecting `$E176`, then `$E179 → $CC17 → $E17C → $E1A1 → $EC05`;
it did not reach `$E1A4`, `$E1C0`, `$E209` or `$E11D` before returning to status
polling. Join that downstream path to the comparison operands and exit state.
See the
[v3 capture report](docs/source-lock/theron-disassembly/theron-jp-syscard-decision-v3-cold-capture-20261201.md).

## 2026-12-01 — follow the System Card service return after `$E206`

The separate v2 return-follow trace joins `$EC05 → $2CCA → $2CD1 → $4000`;
the v3 decision schema also completed without truncation. Remaining work is
the continuation through `$E209` and BIOS `$E11D`, plus the missing frame-2,880
guest input read. Keep both acceptance gates. See the
[v3 capture report](docs/source-lock/theron-disassembly/theron-jp-syscard-decision-v3-cold-capture-20261201.md).

## Authenticate a gameplay sound event before wiring the audio backend

`theron_v1_play_sound()` now returns `-1` for every sound ID until an
original-game event-to-sample path is authenticated. The previous stub returned
success despite producing no output. Keep event IDs and sample selection
unmapped until an authentic gameplay capture joins one event to its ADPCM
buffer, source bytes and playback start. The existing CD-to-ADPCM FIFO/RAM
receipt proves transport only. See
[`theron_v1_combat.h`](include/theron_v1_combat.h) and the
[ADPCM trace boundary](docs/source-lock/theron-disassembly/theron-runtime-spawn-capture.md).

## 2026-12-01 — repair and rerun the JP boot-exchange input trace

The authentic JP v4 cold replay scheduled all 22 controller events and
recorded 1,058,336 `pce_input_read` rows through frame 11,624, below the
8,388,608-row input limit. The 8,192-row decision trace recorded 6,305 rows
and passed. The v5 bootstrap-follow trace recorded 65,536 bootstrap rows and
reached that cap; its target-follow trace recorded 128 rows and reached its
cap. The independent bounded bootstrap verifier passed with
`--allow-missing-launch`, and the 129-instruction C852 window passed its
source/schema/count check. The complete launch verifier still found no
`$E11D` BIOS carry-branch handoff. The input-consumption verifier rejected
the frame-2,880 event because no controller-port read exposed its mask before
the next event; the capture does not prove complete guest consumption.
Recurring `$44C1/$44D2` reads mapped to physical `$0D04C1/$0D04D2` under MPR2
`$68` exposed mask `0001` in the later polling window and returned idle `$3F`
in zero-mask rows; those reads do not fill the missing frame-2,880 read or
establish a downstream consumer. This run establishes neither
launch nor gameplay. The decision-cap failure is resolved for this bounded
route; the bootstrap window now fills its larger cap, so use source-targeted
follow-up windows rather than increasing it again. Keep the controller-read
and `$E11D` acceptance gates. See the
[source-locked replay report](docs/source-lock/theron-disassembly/theron-jp-boot-exchange-input-replay-20261201.md).

## 2026-12-02 — trace the complete System Card return decision

The v6 run passed the decision sidecar at 3,955 rows, clearing the cap seen
in the earlier attempt. The remaining work is the missing `$E209`/`$E11D`
source path and complete guest-input consumption, not a decision-trace quota
increase or hot-poll allowlist change. The recorded P field cannot resolve the
BNE outcomes at `$E1C4/$E1EA` under lazy N/Z flags. The bounded branch-successor
tool records actual PCs for those branches and `$E11D`; callback-branch run 1
also exercised the v2 `$E166`/`$E16B` extension. Its 1,314 rows joined
source-checked decision rows and included `$E166 → $E168`, `$E16B → $E16D`,
and `$E166 → $E176`. The first wrapper check stopped at a stale TRV2 verifier
copy; the corrected verifier and scoped capture validators passed individually,
though the full wrapper was not rerun. The package still lacks `$E209`/`$E11D`
and game-owned polling. Preserve those handoff and input gates. See the [run 1
capture report](docs/source-lock/theron-disassembly/theron-jp-syscard-callback-branches-run1-20261202.md)
and [branch-successor trace contract](docs/source-lock/theron-syscard-branch-successor-trace-tool-20261202.md).

The capture wrapper now delegates bootstrap-follow header validation to the
shared verifier instead of pinning the obsolete v5/128-row header. The
retained authentic v6 sidecar verifies at its 65,536/8,192-row limits, and
the focused wrapper/verifier regressions passed three loops. This restores
capture reproducibility but does not close the handoff or guest-input gates;
see the [completed tooling fix](DONE-theron.md#2026-12-02--align-the-cold-capture-wrapper-with-bootstrap-follow-v6).

The authentic v4 trace proves the immediate service selector only: BIOS
`$EA4D` reads `$1801=$04`, `$EA50` writes `$04` to `$2259`, and `$E162` reads
`$2259=$04` before execution enters `$E176`. The decision sidecar did not
record `$E166`, `$E168`, `$E16B`, the `$E174` clear-carry return, or runtime
`$E209`; the callback-state trace does contain `$226A/$226B` accesses, but
there is no instruction-level join through the return path. The source does
not establish why the device returned `$04` for the RUN-only session.

The bounded decision trace and verifier now include the source-locked
`$E166/$E168/$E16B/$E16D/$E172` branch sequence and `$E176/$E17C` through
the `$E1C0/$E1C2/$E1C4` and `$E1E8/$E1EA/$E206/$E209` service checks. Their
focused regression tests passed three consecutive loops. This is tooling
verification, not a complete handoff capture. The earlier schema-v2 cold run
hit its 8,192-row decision cap, but the later v6 capture passed the decision
sidecar at 3,955 rows. That v6 package still lacked `$E209` and `$E11D`, and
the wrapper stopped before guest-input verification. Keep the current schema
and hot-poll allowlist; do not treat the older cap as the active blocker.
Continue with a narrower trace from the v6 BIOS path toward `$E209` and the
caller's `$E11D` carry branch, while preserving boot-exchange/callback
receipts and requiring complete guest-input consumption. See the
[System Card exchange analysis](docs/source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md),
[v6 capture report](docs/source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md)
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-01 — obtain an inspector-accepted JP in-dungeon state

The r7 autosave remains on the opening landscape/story sequence and fails the
source-locked inspector's preview-dimension check; do not feed it into the
state-only rank trace. A separate cold authentic-media PCE Fast run now reaches
the first-person dungeon HUD after the initial Run/Button I holds and twenty
Button I taps. Its input trace hit the 1,048,576-read cap at frame 2752, the
rank trace contains no candidate window, and no state was saved. Reproduce the
visual route with a bounded complete guest-read trace, same-session handoff and
rank windows, and an inspector-accepted state before claiming state-bound
gameplay evidence. See the [visual checkpoint report](docs/source-lock/theron-disassembly/theron-jp-first-person-visual-checkpoint-20261201.md).

An isolated diagnostic replay on 2026-12-01 pressed Run for five seconds
starting at frame 960. The instrumented PCE Fast module emitted the scheduled
event, but the replay ended by timeout while the System Card remained in BIOS
status polling; no `$E11D` handoff, game-owned poll, or rank window was
observed. The decision trace records BIOS execution only. This is diagnostic
negative evidence, not a gameplay capture. Do not retry long traced sessions
until the BIOS return path and the point where scripted input is consumed are
understood; retain the bounded trace bundle in the external evidence store.

## Derive native skill levels from authenticated experience

The retail manual says Theron's experience and abilities carry into the next
stage, while belongings and the abilities of recruited heroes do not. The
production Track 02 stage-entry route now preserves the fields proven by the
original Backup RAM restore: Theron's maximum vitals, seven attributes and
twenty temporary/persistent skill-experience pairs. The authentic US
Akutuba-complete BRAM plus hash-verified US Track 02 integration regression
passed three consecutive TRV2 loops. Source-authenticated roster records still
own inventory, equipment and recruited-hero values across the rebuild.

The original level consumer combines persistent and temporary experience to
evaluate skills, but the host's `fighter_level`/`ninja_level` fields are not
stored in the verified Backup RAM body. A new static HuC6280 candidate in both
regions reads persistent XP, adds temporary XP, then repeatedly halves the
32-bit total against 500; it also calls unresolved class/category helpers.
The seven authentic dungeon copies per region are source-anchored, and each
listing reproduced three times. Runtime MPR/source page, caller category
selection, helper returns and the displayed rank are still not joined. An
authentic JP save-state probe now shows four Apprentice ranks on the information
screen, but the existing hook missed the execution and the loaded code is not
source-bound. Capture a bounded instruction window around that screen action,
then bind helper returns and the displayed rank. The static helper-address projection
varies by region and dungeon copy, so it does not identify the called bank or
replace a live MPR trace. Derive native levels only from the
confirmed return contract. Do not infer
thresholds from unrelated tables or apply DM1 formulas. Do not copy unverified
wound or companion fields across the reset. See the
[static candidate report](docs/source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md).

Two latest authentic US cold retries delivered RUN and Button I to
System Card BIOS polls, including four-second host holds, but neither reached
`$E11D`, a game-owned poll, or a rank window. A separate scripted replay
applied four scheduled events but failed the guest-read check for Button I
before the next event. These runs do not exercise the rank hook. Diagnose the
System Card callback/service return and obtain a complete game-owned handoff
before attempting a rank capture; sending rank actions before that boundary is
not meaningful.

The native keyboard Button II chord maps keypad 1/3 to turns alongside the
existing arrow and A/D bindings. Focused mapping assertions and authentic US
SDL event-loop routes cover the keypad bindings. On TRV2, the native
real-media SDL CTest passed three consecutive runs against hash-verified US
Track 02 (MD5 `f23601102138f87c33025877767ebf76`). The routes wait 16 loop
frames after `key:down`, allowing Theron's 200 ms gameplay cadence to apply the
move before the chord; keypad 1/3 then turn in place at the source-backed
`(1, 1)` position. Keep authentic US/JP runtime routes and original PCE
interaction semantics as parity gates; this bounded host-input verification is
not a claim of broader retail input parity.

The authenticated pointer-to-zone source relationship is now documented for
both regions: pointer records 0–4 resolve to the five regular-spawn zone
records, while 5–7 have zero offsets. The remaining task is to establish the
original runtime consumer and semantics; the static link does not authorize
native creature spawning. See the [source lock](docs/source-lock/theron-track02-spawn-record-iso-projection-20261101.md).

The native `--debug` spawn-source receipt exposes authenticated Track 02
source identity, offsets, raw pointer/zone fields, and static links once per
Theron launch. On TRV2, three native headless JP Rev. 1 loops emitted the
expected MD5 and all 14 receipt lines. An independent extraction from the
authentic BIN reproduced every line in each loop, and an authentic DM1 FM
Towns control emitted no Theron receipt. The full app also links in Linux,
macOS, and Windows CI (PR
#243, run 41284640562). The table is now runtime-verified as source metadata;
the original runtime consumer, pointer selection, spawn/RNG behavior, and
creature creation remain unproven. Do not use this receipt to authorize native
spawning. See the
[receipt contract and verification state](docs/source-lock/theron-track02-spawn-debug-receipt-20261101.md).

An authentic US standard-PCE state and hash-verified US Track 02 now bind all
four Akutuba map arrays to `HuC.SysCardRAM`; saved MPR3 maps their page into
`$6000–$7fff`. The prior viewport trace's physical reads at `$0e8ae1` and
`$0e8af7` match map-0 bytes only under the saved page mapping, and the capture
does not include MPR at each read. The next US capture must record MPR and the
active map selector alongside a pose-bound tile read before these addresses
can support gameplay semantics. See the [state-map report](docs/source-lock/theron-us-authentic-standard-pce-state-map-binding-20261101.md).

The current native regression build passed eight selected US/JP real-media,
startup, later-dungeon and input CTests in three consecutive loops (24 total
executions). This verifies those bounded paths only; full campaign, renderer,
save, combat, audio and gameplay parity remain open. A later authentic US
Drator replay emitted live `$CBC6`/`$45C3` fetch windows: `$CBC6` matched
retail candidates, but `$45C3` failed exact source verification and the wrapper
rejected the package. See the [completed regression record](DONE-theron.md#2026-11-01--repeat-native-regional-gameplay-regressions),
[ordered call-window report](docs/source-lock/theron-disassembly/theron-us-c852-runtime-call-capture-20261101.md)
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

The US Drator `$C852` source window contains a static `$C85E` `JSR $5039`,
and the static eight-byte candidate at `$5039` matches in authentic US and JP
stage-two payloads. A later authentic cold run records the ordered
`$C852`→`$C85E`→`$5039` dispatch with MPR2 `$68`; the live target bytes are
`44 05 86`, not the static candidate. Thus runtime dispatch is observed but
the target source owner and row semantics remain unresolved. A new identity-
checked scan compared 102 unique MPR2 `$68` code windows against full raw US
Track 02 and Track 19; neither contains a single contiguous 8 KiB page matching
the runtime bytes. A cross-capture comparison also found 0/102 instruction
windows in the authentic `$23AD` output from a separate US session, including
the `$5039` target. This does not rule out another decode, relocation, mixed
source segments or runtime writes. The reference wrapper already has an
all-writer `WrMem()` hook for `$0D0000–$0D1FFF`; use
`THERON_CAPTURE_PCE_FAST_MAIN_RAM_TARGET_WRITE_RANGE=0d0000-0d1fff`, a
`THERON_CAPTURE_PCE_FAST_MAIN_RAM_TARGET_WRITE_SAMPLE_LIMIT=1048576`, and
`THERON_CAPTURE_PCE_FAST_CODE_RAM_WRITE_TRACE=1`. Build with the `$23AD` hook
and set `THERON_CAPTURE_HUC6280_23AD_TRACE_OUTPUT` for its output. Check the
explicit target-write truncation marker. The C852 reference trace now uses
schema v3 with a shared `event_sequence` and wrapper-generated capture ID. The
all-writer trace carries the same ID, its configured address range and limit;
the wrapper receipt records both sidecar hashes and row/truncation counts. The
join verifier requires matching IDs and hashes, the full `$0D0000–$0D1FFF`
range and an uncapped writer trace. Its nine regression cases cover successful
joins, cross-capture IDs, partial ranges, receipt tampering, truncation,
sequence ordering, missing writes and later mismatching overwrites. The
instrumentation has not yet been built or exercised in an authentic cold
capture. Use the verifier to reconcile fetched bytes with their latest
preceding writes; trace writer source reads before assigning CD ownership. The
older code-RAM writer trace still filters to
`$1F1C00–$1F1DFF`. The same package was rejected because live
`$45C3` did not match retail Track 02 and other traces reached their caps. The instrumented PCE Fast sidecar and complete
patch-only chain passed their focused checks. An authentic JP state-only run
separately hit the shared 8,192-row cap before `$C852`, reported
`not_observed` in its independent sidecar, and executed no `$5039`. See the
[US runtime call-window report](docs/source-lock/theron-disassembly/theron-us-c852-runtime-call-capture-20261101.md),
[MPR2 page source-scan report](docs/source-lock/theron-disassembly/theron-us-mpr2-68-runtime-page-source-scan-20261101.md),
[static source-lock report](docs/source-lock/theron-disassembly/theron-us-stage2-c852-call-target-5039-20261101.md),
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

The authentic JP Akutuba source spans are now mapped to raw Track 02 sector
308 (Track 02 LBA 84, disc LBA 3674). Its descriptor and all four map arrays
fit in that one MODE1 sector; map 0 and map 2 tile `(2,3)` bytes are at raw
offsets `$B10E6` and `$B121F`. The capture wrapper now supports an exact-LBA
3674 filter on CD data-port rows and FIFO-origin RAM receipts before their
quotas. No accepted authentic cold capture has used that filter to establish
the source-byte-to-consumer join. Post-capture `source_lba` filtering does not
reduce trace volume or prevent cap truncation. Recompute the
identity-checked target with
[`plan_theron_jp_akutuba_map_trace.py`](tools/plan_theron_jp_akutuba_map_trace.py);
pass `--dump-grids` to print all four authenticated map arrays as opaque tile
bytes and descriptor values; unknown fields remain uninterpreted. This does
not identify the runtime map or tile meaning. The December 1 cold capture
enabled the exact-LBA 3674 filter but recorded no matching CD data-port row,
no authenticated CD-to-RAM receipt, and no `$E11D` handoff; the wrapper
rejected the run. Its changing authentic screen checkpoints are not joined to
game-owned execution and cannot establish gameplay or rendering. See the
[cold capture report](docs/source-lock/theron-disassembly/theron-jp-active-map-cold-capture-20261201.md)
and the [source-sector report](docs/source-lock/theron-disassembly/theron-jp-akutuba-map-source-sector-20261101.md).
The status trace's 65,536 observed rows contain recurring `$90` phases
between `$C8`/`$D0` phases, rather than one continuous `$90` interval. The
authentic BIOS listing shows `$D0` reading through `$224C,X` and writing the
byte to `$1801`; the loop's role and byte meaning remain unknown. The new
source-verified `boot-exchange` filter preserves the older `run-path` contract.
Its first authentic cold trace revealed that `HuCPU.X` was stale inside
`RdMem()` because the executing register lives in `X_local` until
`SAVE_LOCALS()`. The hook now snapshots instruction-local X immediately before
opcode fetch. A second cold authentic capture passed the full I/O/RAM verifier
with 122 `$E97A`/`$E97E` pairs; the first four reads were `$224C`/X=`$00`,
`$224D`/X=`$01`, `$224E`/X=`$02`, and `$224F`/X=`$03`, each followed by a
matching `$1801` write. The capture package still failed the boot gate because
`$E11D` and the game handoff were not observed; it reported no CD IRQ callback.
The same capture's `run@480:300` event was independently consumed at System
Card poll `$E4C5` with active-low `$37`; the input verifier observed no
game-owned poll. BIOS flow `$E11B` → `$E14C` read `$2259=$00` and later `$04`,
then took `$E166` → `$E176` → `$E179`/`$CC17` and returned to the `$E95E`
status-poll path without `$E11D`. A separate cold no-input control had no
System Card `$1800` reads and was rejected before it could test `$E174`. The
256 authenticated CD-RAM writes from the RUN capture are not joined to an exact
LBA or game-owned consumer. Continue by tracing the callback/service path to
its return condition and the `$E11D` to `$4000` handoff, then the LBA 3674
source-to-consumer trace. BIOS exchange meaning remains unknown.
See the
[System Card exchange analysis](docs/source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md).

## 2026-11-01 — define the JP active-map capture acceptance chain

The next authentic cold JP capture must join these events in one shared
sequence: exact-LBA-filtered, hash-verified Track 02 reads of the Akutuba
descriptor and map arrays; the System Card transfer and any `$23AD` decode;
the game-owned active-map selector; and a read of the tile at the captured
party pose. Use the existing exact-LBA 3674 filter on both CD data-port reads
and FIFO-origin RAM receipts, then verify each joined byte against the
authentic MODE1/2352 BIN and its sector offset. Retain logical and physical
PCs, fetched instruction bytes, MPRs, disc LBA and user-data offset, and RAM
destinations. An atomic VDC/VCE/VRAM snapshot lets each source-to-consumer
step be checked independently.

The bounded PCE Fast capture wrapper now accepts
`THERON_CAPTURE_PCE_FAST_EXACT_SOURCE_LBA=3674`. It filters CD data-port rows
and FIFO-origin RAM receipts before their trace quotas, while retaining the
full CD FIFO origin sequence so intervening sector bytes cannot shift source
attribution. The source verifier checks authenticated raw BIN and MODE1/2048
ISO layouts and can require complete coverage of the 1,260-byte descriptor/map
span at LBA 3674. Its format-only fixtures are not game-data evidence. This
does not prove that the original game read or selected the map; no accepted
authentic capture has yet used this filter. See the [exact-LBA capture tool note](docs/source-lock/theron-jp-akutuba-exact-lba-capture-tool-20261101.md).

The December 1 cold JP capture used an isolated instrumented PCE Fast binary
with authentic MODE1/2048 Track 02 and System Card 3.0. The System Card status,
callback-state, I/O/RAM, and decision validators passed, but the wrapper
rejected the run because `$E11D` was absent. It recorded zero LBA 3674 reads,
CD IRQ callbacks, and authenticated CD-to-RAM receipts; the controller reads
were not joined to a game-owned poll. This updates the earlier tool-readiness
note for this binary and route only. It adds no gameplay, active-map, or
renderer evidence. See the [capture report](docs/source-lock/theron-disassembly/theron-jp-active-map-cold-capture-20261201.md).

The `(2,3)` source bytes distinguish map 0 (`0x20`) from map 2 (`0x00`), but
use them only after the runtime pose, selected map, and tile consumer are bound.
Pair an accepted input with a no-input control. Do not change movement or
viewport behavior from static source offsets, retained RAM scans, or event
ordering alone. The planner's disc LBA 3674 is available as an exact-LBA
capture filter, but no accepted authentic capture has used it to establish
that the original read or selected the map. A filtered trace still needs the
required byte-to-consumer join.

An identity-gated static scan also lists 21 raw Track 02 candidates per
edition for the observed `$C1FC` two-byte TII shape. These offsets are only a
source shortlist: none is bound to the executing fetch, runtime CD read,
active map, or party-position semantics. Use the
[candidate report](docs/source-lock/theron-disassembly/theron-position-tii-retail-occurrences-20261101.md)
to narrow a later source-read/runtime-fetch join; do not change native
movement from this static match.

The fetched-code verifier rejects missing `$CBC6`/`$45C3` matches,
non-increasing event sequences, per-PC sequence gaps and explicit truncation.
Its regression passed three loops. A later authentic US cold replay emitted
live 512-byte windows: `$CBC6` matches retail candidates, while `$45C3` did
not match the retail Track 02 image. The strict wrapper therefore rejected
the source report. Follow the copied work buffer to its downstream reader and
resolve the live `$45C3` code mapping before using this route to assign
semantics. The verifier fixtures are not gameplay evidence.

## Next original-game analysis — capture the Drator reader source occurrences

An authentic US cold replay proves a same-session write/read match for row
bytes 6–8. At events 10,644,901, 10,644,902 and 10,644,910, the original
wrote physical `$1F093B-$1F093D` as `$02,$03,$00`; at events 10,644,912–14,
reader PC `$CBC9` read the same addresses and values. Later, PC `$45C3` executed
`TII $2935,$2400,$000A` and read the same offsets into a work buffer at events
10,647,071–73. These observations establish byte-level row consumption, not
field meanings or complete native creature behavior. Static source searches
find US Track 02 candidates for both PCs: `$CBC9` is consistent with a `LDA $2935,Y` load at `$CBC6`, and `$45C3` matches
`TII $2935,$2400,$000A`. The strict verifier accepts constructed 512-byte
windows read from the authenticated retail BIN and reports four `$CBC6` and
three `$45C3` raw offsets. This validates real source bytes and tooling, but the later live `$45C3`
window contradicts the static candidate. `$CBC6` matches multiple possible
raw offsets, so its live occurrence is ambiguous. Keep row semantics open and
do not infer creature fields or authorize native spawning from these matches.
See the [source-candidate report](docs/source-lock/theron-disassembly/theron-us-drator-row-reader-source-map-20261101.md).

The isolated cold run recorded 132 runtime `$C852` fetches at physical
`$0DC852`; the first five 512-byte windows exactly match the authenticated US Track 02 source
at raw offset `$A3AD2` (SHA-256
`c2396321541223629083719fe542d90c5ba81ad63e85af1ba9353aa339e72351`). Its
512-byte HuC6280 disassembly is recorded in
[the source-lock listing](docs/source-lock/theron-disassembly/theron-us-c852-a3ad2-20261031.asm).
The runtime trace SHA-256 is
`af0e870c3405700baf34b984bb26b9ef301d06f6ecb4f1b86d28058c7357b3d4`. Later windows vary with execution. The cold route reached `reentered-event` at level
`$03`, position `$02,$03`. This identifies the code source for the captured
window. A later cold US run captured a complete 129-dispatch instruction
window: `$C85E` executed `JSR $5039`, followed by a dispatch at `$5039`
under MPR2 `$68`. The live target bytes `44 05 86` differ from the static
stage-two candidate, so source ownership remains unknown. The wrapper rejected
this run because live `$45C3` bytes did not match retail Track 02, and other
traces reached their caps. Capture and source-bind the live row readers and
trace the downstream buffer use before assigning semantics. See the
[runtime call-window report](docs/source-lock/theron-disassembly/theron-us-c852-runtime-call-capture-20261101.md). The filtered row trace reached its 1,048,576-row
limit after the same-session byte joins. Keep row bytes opaque; do not label them as position,
direction or creature fields without source and runtime proof.

The System Card I/O/RAM trace hit its 8,388,608-row cap. The new streaming
verifier processed the full file at about 18 MB RSS and correctly rejected the
truncation marker. In the 132-fetch capture, callback-state verification
passed at 412,791 rows (87 reads and 412,704 writes). The capture wrapper
completed but rejected the capped BIOS trace, so the capture package remains
unaccepted. Use source-locked PC-specific BIOS traces or a strictly verified
handoff scope to avoid repeated polling.

The capture wrapper now offers the source-locked
`THERON_CAPTURE_SYSTEM_CARD_IO_RAM_PC_FILTER=run-path` scope. It retains data
reads at `$EA4D`, callback writes at `$EA50` and callback-result reads at
`$E162`, while verifying their instruction bytes against the authentic System
Card image. The later US Drator reader-source replay used it to avoid logging the repeated
`$1800` status-poll loop. The immediate capture
priority remains the JP active-map source-to-consumer chain above. This is an
instrumentation option only; it does not change the existing
incomplete-capture result or prove a game handoff.

The next bounded Drator row replay can set
`THERON_CAPTURE_SPAWN_CONSUMER_PC_FILTER=drator-row`. This opt-in PCE Fast
scope emits only reads from physical `$1F093B-$1F093D` at the observed US
reader PCs `$CBC9`/physical `$0DABC9` and `$45C3`/physical `$0D05C3`. The
versioned trace and verifier retain these as source-address receipts; they do
not map the bytes to coordinates, creature fields, or stats. Combine it with
`THERON_CAPTURE_SYSTEM_CARD_IO_RAM_PC_FILTER=run-path` to avoid the known BIOS
poll cap. A different bank mapping will intentionally produce no matching row
and requires a new source-bound capture before changing the filter.

The filtered observer and parser are tooling. The later original-game capture
used these filters but remained rejected because live `$45C3` failed source
verification and other traces reached their caps. Keep generated-row semantics
and complete wrapper verification open until a fresh authentic replay passes
all independent receipts.

The bounded `$C852` fetch trace records fetched instruction windows at
`$CBC6` and `$45C3`, the static code candidates corresponding to reader PCs
`$CBC9` and `$45C3`. The later isolated Drator replay used these hooks alongside
the `drator-row` data-read filter and System Card `run-path` scope. Match each
captured 512-byte code window with
`scripts/verify_theron_pce_fast_code_fetch_source.py`; it checks the exact US
Track 02 identity and MPR-to-physical-PC mapping, then records every matching
raw offset. Retain multiple matches when the retail image contains duplicate
code. The live `$CBC6` window matched retail candidates; live `$45C3` failed source
verification and caused wrapper rejection. The ordered `$C852` → `$C85E` →
`$5039` dispatch is separately observed, but the target bytes differ from the
static source candidate. These results do not assign row-field or spawn
semantics. See the [US runtime call-window report](docs/source-lock/theron-disassembly/theron-us-c852-runtime-call-capture-20261101.md).

Raw traces and user media remain outside Git. No Drator-positioned save or
state artifact is checked into the repository; reproduce the route from the
hash-verified authentic media in a fresh isolated profile. See the
[Drator source-lock capture](docs/source-lock/theron-us-drator-c852-cold-capture-20261031.md)
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-10-31 — corrected TII stack bytes still do not identify the caller

The former `guest_stack` trace read logical `$01xx` through MPR0 even though
PCE Fast stack operations use the MPR1-backed `HU_Page1`. The reference
instrumenter now snapshots the stack page through MPR1. Three repeated
authentic JP F5 state-only captures match the same trace hash and stack bytes,
but no unique source-mapped JSR return address is established. Do not use the
old `4000000040000000` value or the corrected bytes to assign gameplay purpose
to `$C1FC`. Continue with a source-mapped caller/control-flow capture; keep the
player-movement versus teleporter question open. These runs still report
`transition=missing` and provide no cold CD-to-RAM or active-map proof. See the
[caller-stack correction](docs/source-lock/theron-disassembly/theron-pce-fast-tii-control-flow-20261031.md#caller-stack-attribution-correction-2026-10-31).

## 2026-10-31 — join authentic world resources to the live VDC scene

The production viewport still has no source-derived cell-to-screen renderer.
The available native Firestaff US capture is an admitted, nonblack snapshot,
but its map/pose values only resemble candidate bytes in a separate
save-state replay; this is not a same-run world join. Other usable VRAM/VCE
captures are save-state snapshots with `transition=missing`, while the cold
loader traces either stop before the original game handoff or lack a paired
atomic VDC snapshot. Keep the production viewport fail-closed until one cold
or authenticated progressed route records, in the same execution: the exact
JP/US Track 02 identity and source-read bytes; their source-owned decompressor
and destination RAM span; the active dungeon/level descriptor and party pose;
the subsequent game-owned bitmap/tile transfer into VRAM/BAT, VCE palette and
VDC state at an atomic frame boundary; and a retail screenshot for comparison.
Then derive the square/material, perspective, HUD, text and object ownership
from those linked bytes and verify movement plus a no-input control across
repeated runs. Existing allowlisted screen captures authorize screen-space
replay only. Do not map a cell to an attractive tile by visual resemblance or
promote a save-state input trace as cold media provenance. See the
[source-to-RAM cold-loader boundary](docs/source-lock/theron-disassembly/theron-jp-cold-loader-byte-copy-capture-20261029.md),
[atomic VDC capture boundary](docs/source-lock/theron-disassembly/theron-runtime-spawn-capture.md#2026-08-13--ramvdc-replays-vdcvce-pair-is-screen-space-admitted),
[US authentic VDC comparison](docs/source-lock/theron-us-authentic-vdc-turn-pair-2026-10-25.md),
and [current capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-10-31 — documentation follow-up

The current status pages now identify the repeated `$C1FC` instruction path
and its possible teleporter-destination role. Keep all future movement claims
blocked until the caller data and active map are source-bound, then test an
authentic reachable pose and join state change to reference output. The
current documentation index is [`docs/DOCUMENTATION_INDEX.md`](docs/DOCUMENTATION_INDEX.md);
historical gap inventories must not be treated as the active queue.

## 2026-10-31 — identify the active map and candidate position semantics

Three repeated PCE Fast state-only runs from the authentic JP Akutuba F5 state
record Button II+UP guest reads followed by `$C1FC` TII transfers from
`$20B4` to candidate bytes `$2040/$2041`; three matched Button II-only
controls retain the previous values. This is repeatable input-conditioned
state transfer, not yet a confirmed coordinate update or successful movement.
The same `$C1FC` instruction is also associated with the Track 02 teleporter
destination path. A follow-up three-run trace now records an identical bounded
instruction path through `$C1D6` (`JSR $C14E`) and return, then conditional
fall-through into `$C1FC`. That path still does not source-bind the tested RAM
fields, identify an active-map object, or establish whether this is player
movement or teleporter resolution. Next bind the fields and routine to the
active map, then establish passability/collision behavior and an original
rendered response. All state-only captures lack a cold CD handoff; variable
VRAM snapshots do not establish visible response. See the [comparison evidence](parity-evidence/verification/theron_v1_jp_state_movement_input_compare_20261031/README.md),
[dynamic instruction-context capture](docs/source-lock/theron-disassembly/theron-pce-fast-tii-control-flow-20261031.md),
and [source-locked teleporter analysis](docs/source-lock/theron-disassembly/theron-runtime-spawn-capture.md#2026-08-09--authenticated-track-02-teleporter-handoff-correction).

## 2026-10-31 — input-gated PCE Fast VRAM event-order trace captured

The complete reference-only Mednafen instrumentation patch chain applied to
an isolated source copy, and the corrected instrumented PCE Fast binary built
and installed on TRV2. The authentic Japanese dungeon state records scripted
UP at guest PC `$44C1` with port `raw=0010`, while the controller device value
is `device_raw=0000`. After correcting the callback to pass
`pce_jp_data[index]`, an isolated state-only capture validated 4,096
contiguous VRAM commit rows. The first row is shared event sequence `58761`,
after the matching guest read at `58758`. The capture wrapper explicitly
reports `transition=missing`; no cold-start CD handoff is claimed. This is an
event-order receipt, not proof that UP caused a specific VRAM write, a visible
response, decoded graphics meaning, or native parity. The source-locked report
records artifact hashes and scope. Native Theron support and parity status
are unchanged. See the [capture-readiness record](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-10-31 — next JP movement capture needs a reachable authentic pose

The earlier F5 UP/neutral/DOWN replay keeps the same front wall in all three
screenshots and records no candidate-position transfer. Its `$44C1` to
`$2912` event ordering is not proof of causality or movement. A later matched
Button II+UP comparison does record repeatable TII transfers; the map, byte
semantics, collision outcome and rendered response are still unknown. Do not
infer a coordinate or passability model until those are source-bound. See the
[comparison](parity-evidence/verification/theron_v1_jp_state_movement_input_compare_20261031/README.md)
and historical [blocked-wall report](docs/source-lock/theron-disassembly/theron-jp-up-input-latch-blocked-wall-probe-20261031.md).

## 2026-10-31 — direct launch bypasses Firestaff's Run menu; dungeon proof remains separate

A native macOS Debug launch with authentic US Track 02 enters Theron's
title/startup path without showing Firestaff's Run menu or booting a System
Card. Its direct-launch boot probe reports `levelLoaded=0`, so direct entry to
a loaded dungeon is not established by this check. A prior JP New Game test reached a loaded-dungeon state, but its start pose
remains `FIRST_FLOOR_FALLBACK`; it does not meet the current source-bound
runtime-entry gate. US Continue is the admitted loaded-dungeon route. Do
not add a synthetic starting party or pose to shorten this path. See the
[source-locked launch note](docs/source-lock/theron-native-debug-direct-launch-20261031.md).

## 2026-10-31 — US saved-state scripted-input trace remains inconclusive

An existing US state file loaded successfully in an instrumented PCE Fast
reference run with the original US CUE. The run's shared trace file contains
1,354 short-format input-read rows at `$44CA/$44DB`, all with `raw=0000`, while
the separate input script log records Right/Down/Button I mask application.
The standard-PCE and PCE Fast instrumenters share the same trace path and row
label, so these rows are not a verified PCE Fast read receipt. The different
close-time RAM/VRAM/SAT snapshots are also not attributed to an action, pose,
map cell, or display consumer. Source ownership, input consumption, and a
renderer mapping remain unproven. Separate the trace streams and join a
source-backed state change to same-session VDC/VRAM writes before using this
route for parity. See the [capture report](docs/source-lock/theron-disassembly/theron-us-state-scripted-input-boundary-20261031.md).

## 2026-10-31 — cold US scripted inputs reach BIOS polls; handoff remains unjoined

The authentic US cold standard-PCE run loaded no save state and configured no
profile SRAM. Its trace records one dispatch to `$E009` from logical PC
`$2CC7` (physical `$1F0CC7`). The initial capture had a capped input trace.
The follow-up corrected the returned-value verifier and validates all three
scripted Run/Select/Button I inputs against System Card controller reads. All reads remain at BIOS PC
`$E4C8`; no non-System-Card poll, CD data-port read, or authenticated
CD-to-RAM join was observed. Treat `$E009` only as an unjoined dispatch
observation: it does not prove game ownership, title-menu action, or gameplay.
Next capture a game-owned poll and join its transition to authenticated Track 02
source data. See the [returned-mask capture report](docs/source-lock/theron-disassembly/theron-us-cold-scripted-input-returned-mask-20261031.md).

## 2026-10-31 — cold System Card RUN still has no game-owned handoff

The authentic Japanese `run@480:300` reference capture binds `$1800=$C8`,
`$1801=$04`, the callback store `$2259=$04`, and BIOS continuation
`$E166->$E176`. It records no `SELECT` event and no `$E174`, `$E11D`,
`$E130`, or `$E209` receipt. Do not infer `$2259` semantics, a title-menu
action, or game launch from this firmware path. Continue tracing until a
source-authenticated transfer reaches game-owned code and input polling; then
compare that path against native Firestaff. Evidence and bounded disassembly:
[`System Card RUN trace`](docs/source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md#2026-10-31-r5-callback-and-transfer-boundary),
[`$EA3B` listing](docs/source-lock/theron-disassembly/theron-system-card3-ea3b-20261031.asm).

## 2026-10-31 — reference trace build passes; original-game capture remains open

The hook is now anchored to the unique instruction-opcode provenance callback,
and the RAM read provenance hunk matches the opcode-fetch guard. Three fresh
TRV2 patch-only runs applied the full Mednafen 1.32.1 trace sequence; the full
instrumented PCE build and install succeeded. The controller-patch dry-run and
compiled mouse parser regression each passed three loops. No new authentic
gameplay capture has been collected. Next capture a bounded cold/reference run
that reaches game-owned input and state consumers, then join those observations
to native behavior. Do not infer launch, action semantics, or parity from a
successful instrumented build alone.

## Remaining end-to-end work, ordered by dependency

The dated entries below retain current capture results and limits. This short
plan is the canonical completion order; historical capture notes were trimmed
from this file, while their source-lock files remain in the repository.
Use authentic original media whenever available. Synthetic traces may test
parsers or help derive authentic evidence, but must not stand in for game
assets, mechanics, or parity.

2026-10-31 native startup and item lifecycle loop:
`theron_v1_m11_real_bram_continue` now verifies a fresh US campaign through
Ak-Tu-Ba, the authentic roster/Soul Room, and source-verified level 0. Its
Continue branch separately routes to dungeon 2 and exercises movement, turning,
pickup, and drop through the M11 input API. Three TRV2 loops verify complete
source-record/property preservation and release of the inventory slot; quest
progress remains unchanged. This proves real-data native host paths, not retail
parity. Quest artifact identity, retrieval messaging, dungeon exit, and
campaign completion still require the original T900 consumer. Do not map the
parallel quest-name type indices to quest bits: authentic US/JP tables contain
repeated matching types. The real-data test now lists five ground-linked
same-index records in dungeons 3, 6 and 7 across both regions, with category,
source reference, cell and raw offsets; these remain capture targets rather
than identified quest items. See the
[candidate report](docs/source-lock/theron-t900-ground-item-index-candidates-20261101.md),
`tests/test_theron_v1_track02_quest_item_names.c` and
`docs/source-lock/theron_t900_proof_2026-08-08.md`.
The pass 215/223 binary-analysis notes describe the retrieved-item strings as
text evidence only; runtime object identity and quest-state effects remain
open.

The JP counterpart, `theron_v1_m11_jp_fresh_start`, now covers the authentic
title-to-level-0 path independently. It compares all eight decoded roster
names, confirms Theron is admitted, and requires a source-verified level header
with zero quest progress. The warning-as-error build and three repeated CTest
runs passed against the hash-locked original JP BIN. This does not prove JP
Continue/save semantics, retail input parity, or full gameplay parity.

2026-10-31 save-resume follow-up: the default Continue root now uses the same
`FSP_GetUserDataDir()/saves/theron` directory as Save Game, including when
`XDG_DATA_HOME` is set. Same-path updates now require a Firestaff-written
`.firestaff-managed` sidecar bound to both the exact BRAM bytes and save path;
the writer rechecks the marker against the bytes it is about to replace.
Unmarked or stale-marker original BRAMs are rejected without replacement.
Distinct-source saves retain the alias guard and move the in-session template
to the verified managed output after a successful save.
`theron_v1_m11_real_bram_continue` passed locally against authentic US Track 02
and Ak-Tu-Ba-complete BRAM data with XDG data isolated outside the asset root.
It verifies repeated Continue/save and that an unmarked authentic BRAM at the
canonical destination remains byte-identical after a rejected update. This
validates host persistence and startup lookup, not retail hardware or PCE SRAM
parity.

2026-10-30 v11 indexed-dispatch follow trace: authentic JP Rev. 1/Track 02 and
System Card 3.0 produced 40 dispatch windows and 10,030 runtime fetch rows at
the 256-instruction cap. Twelve windows ended at the next `$40E1` dispatch
after 235-248 fetched instructions; 28 hit the cap. In the first window the
actual fetches enter System Card controller polling at `$E4A5-$E4DE`, read the
single scripted event at `$E4C5`, and return to the indexed dispatcher. The
next observed targets vary, and this does not prove game ownership. Direct-
dispatch, follow, and source-chain verifiers each passed three loops. Five
source-chain joins bind the initial dispatched table and target opcode bytes
to authentic Track 02 reads and latest observed `$EA9C` writes. Thirty-nine
dispatches remain outside the bounded `$6148` code-follow. There were no
non-System-Card polls, CD IRQ callbacks, authenticated aggregate CD-to-RAM
receipts, or game main-RAM dispatches; the 45-second capture ended with
`transition=missing`. Continue through complete guest writers and
source/consumer chains to a game-owned poll and resulting state change. v9's
independent `$EA9C` writer comparison remains historical evidence. Results and
hashes are recorded in the
[JP System Card Run source-lock note](docs/source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md).

2026-10-30 v12 RAM-loop source-candidate analysis: a fresh cold-reference
trace's all-PC target-write observer now covers every physical loop address
from `$1000D2` through `$1000E3`. The bounded fetch trace contains 165 snapshots
and covers all 18 bytes. Across 495 observed byte slots, all match the latest
address-scoped writer record. Ninety-five slots use non-`$EA9C` writes; 400 match an
`$EA9C` write and have a source-valid `$EA99` read candidate within 16 events.
Those 400 slots have 390 unique and 10 ambiguous read candidates; 165 fetch
rows match their address-scoped latest writes, and 111 rows are fully joined
to CD-read candidates. The expanded target-write verifier reports 2–6 writes
per loop address and 40/40 fetched bytes in `$1000D9-$1000DB` backed by a
matching prior write, with no mismatches or missing writes. Address `$1000E3`
had two observed writes, both from `$EA9C`; this remains a bounded observation,
not an exclusive provenance census.
In the same v11 window, code at `$6109` executes `LDA #$EA`, then stores `$EA`
to `$40D9-$40DB` from `$610B/$610E/$6111` before returning to `$432B`. All 12
executed helper bytes match earlier `$EA9C` writes and have source-valid CD-read
candidates; eight byte slots have one matching read and four have multiple
same-value candidates. The all-PC trace confirms all three stores. The `$4328`
indirect jump and return are observed, but caller ownership remains unproven.
Keep following the 18-byte loop through complete writers and its caller until
a game-owned consumer and input/state transition are demonstrated. The offline
candidate verifier repeats these exact counts in three TRV2 runs; details and
trace hashes are in the source-lock note.

2026-10-30 v13 extended cold-run trace: the same `run@480:300` input (RUN mask
`0008`, held for 300 frames) was consumed by the System Card at `$E4C5`, but a
180-second capture still recorded no non-System-Card poll, CD IRQ, authenticated
CD-to-RAM receipt, game `$E009` dispatch, or gameplay transition. Its 63,488
source-bound CD data-port reads were byte-identical to v12 despite the longer
capture. The System Card sidecar records `$C860` once and `$C8C7/$C8C9/$C8D2`
after the input, plus 207 `$E4E1` polls, but no `$C897` row or instruction-level
`$C8C4` CD-status wait witness; the dedicated wait verifier therefore remains
unsatisfied. Continue disassembling the post-poll branch and its CD status
checks; do not infer game startup from input consumption.
Details and trace hashes are in the source-lock note.

2026-10-30 bootstrap disassembly: the authentic System Card 3.0 callback
vector resolves to `$E0F3`. The bounded listing shows the `$E109` loop calls
`$C860`, then `$F0A9` and `$E14C`; `$E14C`'s carry selects the `$4000` path
after MPR6 setup or the `$CB03/$CB54` path that retries `$C860`. The bytes
alone do not identify either path's higher-level meaning, and the `$4000`
payload remains unidentified. Obtain a source-bound v14 trace for the return
value of `$C860`, the carry/result data at `$E11B`, and mapped bytes/control
flow at `$4000` before assigning a BIOS launch interpretation. See the bounded
excerpt `docs/source-lock/theron-disassembly/theron-system-card3-bootstrap-e0f3.asm`.

2026-10-30 v14 source-guided input trace: the authentic System Card 3.0
disassembly at `$E4E1-$E4FB` dispatches only when `delta=$04` and state=`$0C`.
The cold replay held RUN (`$08`) for 300 frames, then pressed SELECT (`$04`)
for one frame while RUN remained held. The trace observed state=`$0C`, delta=`$04`
at `$E4FB` and vector=`$E000`, then returned to BIOS bootstrap `$E0F3` and
re-entered `$E109/$C860`. This confirms the System Card action branch, not a
game launch: there were still no game-owned polls, CD IRQs, authenticated
CD-to-RAM receipts, `$E009` dispatches, or gameplay transition. The next
disassembly target is the `$E000` callback/vector and its bootstrap's CD launch
condition. The bounded RAM-loop verifier also passes on v14: all 234 fetched
byte slots across 78 rows match the latest writes for all 18 addresses, with
56 rows fully joined to source-read candidates. See the source-lock note for
trace hashes and limits.

2026-10-30 v15 bootstrap windows: an authentic cold Japanese Rev. 1 capture
now verifies 512 instruction rows starting at `$E11B` and 128 independently
armed rows starting at `$4000`, with every logical/physical mapping validated.
The scripted RUN/SELECT events were consumed at System Card poll `$E4C5`, but
there were still no non-System-Card polls, CD IRQs, authenticated CD-to-RAM
receipts, or gameplay transition. The `$4000` payload remains unbound to
source bytes and its ownership is unknown. Do not treat instruction execution
or a passing trace verifier as proof of a game handoff. Continue by joining
these mapped fetches to complete source-authenticated writes and a game-owned
consumer. Details and the trace hash are in the source-lock note.

2026-10-30 v16 instruction-start snapshots at `$4002/$4009`: the captured
bytes and the initial 11-byte authentic JP Track 02 span were source-correlated,
but the v16 CD sidecar headers do not identify the shared event-sequence
source. The old verifier's cross-file event join is therefore not sufficient
evidence of common counter provenance. Its hook also samples mapped bytes
before the CPU opcode read, so describe these as instruction-start snapshots,
not CPU fetches. A revised verifier now requires shared-sequence header
markers and immediate read-to-write adjacency; an authentic capture with
those markers remains to be collected. The original run had no CD IRQ,
non-System-Card poll, or gameplay transition. Continue tracing toward a
game-owned poll and visible state change.

2026-10-31 authentic v22 run-only callback trace and BIOS disassembly: the
hash-verified Japanese Rev. 1 / System Card 3.0 replay consumed its single RUN
event at `$E4C5`. Its 8,192-row bootstrap window reached `$EC05` once and
`$E900` three times, then remained in the `$E95E/$E966` status loop until the
window cap. It records no observed instruction start at `$E209` or `$E11D`; the
independent `$4000` window is not evidence of the `$E130` launch path. The bootstrap trace
hash matches v21, while this capture's status and callback-state hashes are
recorded in the source-lock note. Three repeated MAME `unidasm` listings from
the authentic System Card BIOS now cover `$EC05`, `$E900`, and `$E1C0-$E20A`.
They identify command setup, `$1800-$1802` accesses, status comparison, and
the `$E209 SEC; RTS` table-check exit without assigning undocumented device
semantics. An opt-in bounded decision-PC sidecar can record `$EC05`, `$E900`,
`$E209/$E20A`, and `$E11D` independently of the bootstrap row cap. The 2026-10-31 r5 cold capture used both expanded observers. It verified
453,615 I/O/RAM rows across all 29 configured addresses with authentic BIOS
opcode-byte mapping, 47 decision rows across six PCs, 65,536 status rows, and
251 callback-state rows. The RUN event was consumed only by the System Card;
no `$E11D` launch branch, CD IRQ, or game-owned controller poll was observed.
The expanded receipts document BIOS activity only and do not prove game launch
or parity. The retained trace hashes and exact capture inputs are recorded in
`DONE-theron.md` and the ignored `.codex-scratch/theron-syscard-io-ram-cold-20261031/`
artifacts on the external disk.
Neither the disassembly nor the independent `$4000` window proves a game
launch or parity. Evidence and limits are in the [System Card command/status
source-lock note](docs/source-lock/theron-disassembly/theron-system-card3-ec05-e209-20261031.asm).

The v22 bootstrap rows also show the `$E14C` branch sequence: with `$2259=$00`,
`$E166` falls through to the `$226A/$226B` counter comparison; later `$EA50`
writes `$04` to `$2259`, and the next `$E166` takes `$E176`. The replay had no
scheduled SELECT event, so `$2259=$04` alone must not be labeled as SELECT
evidence. The capture did not reach `$E174`, `$E11D`, `$E209`, or `$E130` before
the row cap. The branch and value provenance are documented in the [JP System
Card Run source-lock note](docs/source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md).

The r5 RUN-only trace now joins the branch byte to its preceding BIOS I/O:
`$EA3B` read `$1800=$C8` (event 10510), `$EA4D` read `$1801=$04` (event
10517), and `$EA50` copied `$04` to `$2259` (event 10519). `$E166` later
branched to `$E176`; no `$E174/$E11D` clear-carry launch was observed. Keep
following the authentic CD command/status path and carry checks until the BIOS
handoff reaches a source-bound game-owned consumer and gameplay transition.
Receipts and hashes are in the [JP System Card Run source-lock
note](docs/source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md).

The bounded `$1800-$1803` I/O and `$224C-$2255`, `$2273-$2280`, `$22A4`
memory observer has now been used in the r5 capture. Its offline verifier
requires the authenticated System Card image and checks each event's access
kind, value, PC mapping, and opcode bytes against that BIOS. Continue with
source-guided tracing around `$EA79/$EA7E` and `$E95E/$E963`, then target the
`$E209/$E11D` carry path in a replay that reaches it.

A current-source native Debug run with authentic Japanese Rev. 1 Track 02
reached the dungeon runtime and recorded a left turn followed by a forward
move. Starting-state probes also recorded blocked forward and right-strafe
actions. These are Firestaff state receipts only; bind equivalent actions to
an authentic original-game state before claiming movement parity. The run used
a dummy SDL display and produced no rendered-game frame.

1. **Bind the cold loader to game-owned consumers in both regions.** Continue
   from the authentic System Card Run path and the verified Track 02 byte
   writes through the full loader, game-owned RAM, executing consumer, source
   record, and a reproducible input/state transaction. A System Card poll,
   `$E009` dispatch, or partial byte join alone does not establish a game
   handoff or playable runtime. Current trace limits are recorded in the
   [JP System Card Run source-lock note](docs/source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md)
   and the dated trace entries below. The bounded v11 trace follows 40 indexed
   dispatches; 28 windows reach their 256-fetch cap. The first observed path
   returns from the System Card controller poll to its own dispatcher. The
   18-byte `$40D2-$40E3` RAM-loop report matches all 495 fetched byte slots to
   the latest address-scoped writes. The v12 all-PC target-write observer
   records writes across all 18 physical addresses, though `$1000E3`'s two
   captured writes both came from `$EA9C`.
   Of the 400 slots matched to `$EA9C` writes, 390 have unique and 10 have
   ambiguous source-read candidates, while 111 fetch rows are fully joined to
   CD-read candidates. The complete `$6109-$6114` helper execution and its
   three writes are now verified, but its caller and the earlier `$613A`,
   `$613F`, `$6144`, and temporary `$40D9` bytes remain unbound to a game-owned
   consumer. Continue tracing complete writers and callers until a game-owned
   poll and resulting state change are observed; there is still no game IRQ,
   aggregate authenticated CD-to-RAM receipt, or non-System-Card poll. The v22
   run-only callback reaches `$EC05/$E900`, then remains in the `$E95E/$E966`
   status loop; it still has no observed `$E209/$E11D` instruction starts or game
   handoff.
2. **Verify quest progression and original-format save transactions.** The
   authentic US `theron_v1_m11_real_bram_continue` integration test passed three
   TRV2 loops: it restores the proven Ak-Tu-Ba campaign byte and Theron
   attributes/skill experience, then exercises Continue, dungeon 2 selection,
   Soul Room champion selection, forcefield admission, and three native floor
   moves using authentic US Track 02. A no-input CLI boot-probe remains at the
   title and is not a Continue test. Extend the proven transaction to all
   regional save cases and bind later quest artifacts and their pickup, exit,
   chapter transition, and completion consumers. Keep the campaign-completion
   bit distinct from quest-item collection. The native Save Game input now
   writes the classified original-format BRAM at the between-stage boundary,
   remains blocked in a loaded dungeon, and a fresh native M11 Continue
   restores the proven campaign and champion fields from that written file.
   Continue with all regional save cases and reopen the changed save in the
   original runtime. The
   [Backup RAM layout note](docs/source-lock/theron-original-backup-ram-body-layout-2026-09-23.md)
   records the currently authenticated structure and limits.
3. **Complete source-bound presentation and event output.** Bind gameplay
   VDC/VCE/BAT state to the active map, objects, text, portraits, HUD, CDDA,
   and ADPCM/SFX consumers before implementing their production rendering or
   audio paths. Keep the screen-space capture route distinct from the live
   dungeon renderer, and do not use synthetic room fallbacks as gameplay
   evidence.
4. **Verify the complete game loop against original media.** After those
   consumers are bound, cover all seven dungeons, stairs, objects, doors and
   actuators, creatures and combat, spells, inventory, chapter progression,
   and save/resume. Compare both authentic regional editions against the
   [Theron parity definition matrix](parity-evidence/theron_v1_parity_definition_matrix.md).

## 2026-10-30 — trace all guest writes at the five fetched-code addresses

- Extended the reference-only PCE Fast target-write observer to record guest
  CPU and block-move writes at $1000D9-$1000DB and $10468D-$10468E, the five
  addresses that differed from the earlier $EA9C-only trace.
- In a second authentic JP cold run@480:300 capture, 76 writes to these
  addresses came from PCs other than $EA9C. All 228 fetched bytes at the five
  addresses had an earlier observed write with the same latest value. The new
  verifier reports zero missing writes and zero value mismatches.
- The writes at $10468D/$10468E came from STA $468D at $4684 and
  STA $468E at $4689, with accumulator values $E0/$47. The subsequent
  fetch at $468C was E3 E0 47, a TIA opcode and the start of its source
  operand. At $1000D9-$1000DB, a TII block move at $4055 had source and
  destination mappings that alias the same physical bytes; later writes
  changed the fetched bytes to $4C 48 61 and back to $EA bytes. These are
  runtime code writes, not evidence of a native gameplay handoff.
- This closes the specific writer-observer gap for the five addresses in this
  capture. The run still had no game IRQ, authenticated CD transfer receipt,
  or gameplay transition, and it does not establish loader completion or
  parity. Full remaining work is tracked in the JP source-lock note.

## 2026-10-30 — bind the JP System Card transfer to executed code

- Extended the PCE Fast reference trace with PC $EA9C CD-RAM writer records
  and instruction-byte snapshots for execution in $4000-$5FFF. The verifier
  checks the source bytes against hash-verified Japanese Rev. 1 Track 02, joins
  reads and writes by event order and value, and compares executed bytes with
  the latest traced write to each physical address.
- On a fresh cold run@480:300 capture, all 63,488 CD data-port reads were
  source-bound to authentic Track 02. All 53,248 $EA9C writes had an
  ordered/value candidate match to a recent $EA99 source read. Repeated bytes
  can make these joins ambiguous; they do not prove unique read-to-write
  causality. Of 262,144 code-fetch rows, 262,121 were fully backed by prior
  traced writes; 46 fetched bytes differed from the latest traced write.
  Those bytes span 23 fetch rows, five physical addresses in banks $80 and
  $82, and three logical PCs. Each address had a prior $EA9C write, but no
  earlier traced write matched the fetched value. A later untraced writer
  or mapping/trace semantics could explain this; the capture cannot
  distinguish them. The affected physical addresses were $1000D9 (2 bytes),
  $1000DA (1), $1000DB (1), $10468D (21), and $10468E (21); logical PCs
  were $40D7 (1), $40D9 (3), and $468C (42). Slot-2 MPR was $80 at the
  first three addresses and $82 at the last two, with no observed mapping
  change. The follow-up trace now observes guest writes at these five addresses; it does not prove a full CD-to-game transfer.
- The run remains blocked before the game-owned IRQ, authenticated CD transfer
  receipt, game input poll, and gameplay transition. Treat this as loader and
  execution provenance only; it does not establish game launch or parity.
- Capture files remain private on TRV2 under
  /home/trv2/firestaff-theron-evidence/capture/theron-jp-run-writer-opcode-cold-20261030/.
  The emulator remains reference-only.

## 2026-10-30 — trace the JP System Card Run path from authentic media

- Added an opt-in Mednafen trace for the System Card controller condition and
  its `$E000/$C860` Run path. On a hash-verified JP Rev. 1 cold start, the
  scripted Run press reached `$C8C7` with `$A=$08`, then executed the code path
  through `$E118/$E11B` and `$4000`.
- The same capture read 63,488 source-bound Track 02 bytes through the CD data
  port and wrote 85 bytes to CD RAM. The authentic-source verifier matched two
  15-byte windows from LBAs 4521 and 4589 to immediate bank `$80` writes.
- The capture has no game-owned controller poll, authenticated full loader
  receipt, or game `$E009` dispatch. It does not prove gameplay or parity.
  See [the cold System Card Run trace](docs/source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md).
- Next: follow the remaining authentic Track 02 reads through the active game
  loader, then capture a game-owned controller poll and its resulting state
  change. Keep the native parity target open.

## 2026-10-30 — follow the BIOS carry branch to `$4000`

- Extended the reference-only PCE Fast trace to retain up to 8,192 bootstrap
  instruction-start rows and independently follow up to 4,096 contiguous
  instruction-start rows beginning at `$E11D`. The launch verifier requires
  clear carry at the authentic `BCC $E12C`, the `$E12C/$E12E` MPR setup call,
  `$E130 JMP $4000`, and the immediately following `$4000` row mapped through
  MPR2=`$04` to physical `$008000`, as derived from authentic `$E13D` code.
- The v18 and v19 authentic JP cold captures did not reach `$E11D` within the
  bounded observation. Their bootstrap rows stopped at `$E966` in the System
  Card's `$E95E` status-poll loop. v19's strict launch verifier correctly
  rejected the missing branch. Its separately armed `$4000` rows cannot be
  treated as a causal BIOS jump. Authentic `$E13D` disassembly shows the
  `$E12C` route maps MPR2=`$04` and `$4000` to physical `$008000`; MPR2=`$80`/
  physical `$100000` belongs to an independent loaded-code observation. A
  later audit found that the earlier static comparison used the wrong System
  Card file offset; corrected MPR/file offset mapping and disassembly are in
  the source-lock report.
- In v19, scripted RUN/SELECT inputs were consumed only at System Card polls;
  the receipt reports zero host-key events, CD IRQ callbacks, authenticated
  CD-to-RAM receipts, game `$E009` dispatches, and non-System-Card poll reads.
  This remains a blocked reference capture and establishes no gameplay,
  native handoff, or parity. TRV2 became unreachable during follow-up, so its
  private capture files were initially inaccessible. After reconnecting by
  IP, the v19 receipt and source were inspected; the redundant inactive v9
  reference build cache (96 MiB) was removed, while v10 and captures v18/v19
  were preserved.
- The v10 reference core's `pce_fast/pcecd.cpp::PCECD_Read()` identifies
  `$1800` status bits as BSY/REQ/MSG/CD/IO (`$80/$40/$20/$10/$08`). Of the 529
  instruction-start snapshots after `$E95E LDA $1800`, 501 were `$90`
  (BSY+CD), 26 were `$D0` (BSY+REQ+CD), and two were `$C8` (BSY+REQ+IO). These
  are A-register snapshots, not direct bus-read captures or proof of
  original-hardware signal semantics.
- The previous claim that runtime bytes at `$E966-$E972` differed from the
  System Card was incorrect: the disassembly command used a file offset 512
  bytes past the proper payload offset. The corrected BIOS listing matches
  runtime snapshots and confirms `$D0` handling plus `$B8`-masked `$98/$88/$80`
  branches to `$E98A`. Runtime instruction-start snapshots still are not
  separate opcode-bus receipts.
- v20 added the opt-in direct `$1800` SCSI-status receipt. Its verifier accepted
  50,932 authentic-media reads: `$90` 50,828 times, `$D0` 92 times, `$C8` 10
  times, and `$D8` twice. Both `$D8` events preceded the bootstrap-follow
  window; none appeared in its later status reads. The bootstrap trace entered
  `$E14C`, called `$EFF1`, and repeated `$F30D-$F313` through the row cap
  without returning to `$E11D`. It still observed no game handoff or gameplay.
- v21's authentic callback-state trace recorded 255 reads/writes and observed
  the `$2259=$04` System Card action take `$E166->$E176`, store `$02` to
  `$2269`, and call `$CC17`; it returns at `$CC96`, proceeds through `$E17C`
  and `$EC05`, then the 8,192-row window ends at `$E966` while polling
  `$1800`. It did not reach `$E209` or `$E11D`. A separate target window did
  execute `$4000` under MPR2=`$80`/physical `$100000`; its first four code
  bytes match source-bound Track 02 reads and `$EA9C` stores, but this does not
  prove the causal `$E130` jump. Authentic `$E13D` makes the strict launch
  target MPR2=`$04`/physical `$008000`, and the verifier/tests now require
  that mapping. Next trace the `$EC05/$E900` command/status exchange through
  `$E209` and `$E11D`. Preserve the distinction between reference evidence and
  native parity. Full findings and trace hashes are in the
  [source-lock report](docs/source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md).

## 2026-10-29 — generalize authentic CD-read-to-RAM source joins

- Added `scripts/verify_theron_cd_ram_source_join.py`, which validates a paired
  read/write trace against hash-authenticated JP Track 02, then requires each
  selected RAM write to be the immediately following shared event, byte-equal
  to a System Card `$EA99` CD-port read, and mapped to the requested physical
  range. Mixed-track rows are excluded unless their receipt identifies this
  exact JP Track 02 layout. The bounded CD trace verifier now accepts up to
  the capture wrapper's documented 1,048,576-row maximum.
- The seven parser regressions passed in three local loops. On TRV2, the
  verifier also passed against the retained authentic JP cold capture
  `theron-jp-cold-joined-20261029-r2`: 30 exact source-read-to-RAM-write joins
  across 15 physical bank `$80` addresses, from source LBAs 4521 and 4589.
  It passed three consecutive runs. The verifier prints no media byte values
  and reads the authentic Track 02 only on TRV2.
- This validates a reusable source-provenance tool and its existing bank-$80
  capture. It does not establish the source of the 21 bank-$68 poll-code writes
  from the later poll-window run; that capture's raw traces were removed during
  the preceding disk cleanup. Next rerun a bounded authentic JP cold capture
  with the poll target enabled, apply this verifier to `$0D04D2–$0D04E6`, and
  capture a game-owned poll overlapping the scripted input before claiming
  an action or visible effect. Native Theron parity remains open.

## 2026-10-29 — authenticated Stage-2 colors are available; screen binding remains open

- `theron_v1_track02_load_stage2_vce_palette()` copies the authentic regional
  Stage-2 palette words into entries `$E0-$FF` of a native palette state after
  checking Track 02 identity, dispatch entry, routine bytes and payload bounds.
- Real JP and US BIN tests passed three loops on TRV2. The helper does not
  establish which screen or dungeon layer uses these colors. No viewport route
  is admitted by this data, and it must not clear the synthetic-rendering
  guard or set `palette_route_verified`.
- Next: capture a cold, source-bound execution of the palette loader and join
  its selected data to the game-owned VDC/BAT/tile state before using it for
  any screen rendering.

## 2026-10-29 — bound cold CD source tracing to Track 02

- The Mednafen PCE Fast CD data-port trace keeps its default 65,536-row
  all-source cap. For source joins it can now select source-valid reads inside
  Track 02 and raise the explicit cap up to 1,048,576 rows. The capture wrapper
  validates the options and records both settings in the transition receipt;
  filtering does not change emulated CD behavior or the independent RAM/VDC
  traces.
- The cold authentic JP run exercised the new filter and recorded 483,328
  source-valid reads from Track 02 (LBA 3,590–5,259). The `$D515` candidate at
  raw offset 643,413 was read by the System Card at `$EA99`; this is not proof
  of a copy into the game bank or execution.
- All 11 scheduled input events reached active-low controller reads at System
  Card PC `$E4C5`; no scheduled mask reached a non-System-Card poll during its
  hold. No complete bounded HuC6280 `$23AD` call or authenticated CD-to-game-RAM
  receipt was captured, and the VWR trace reached its cap. The Japanese SBI
  sidecar was absent, but this run does not prove that it caused the missing
  handoff. Native gameplay input and dungeon projection therefore remain open.
- Full trace counts, hashes, setup and limits are recorded in
  [the cold filtered capture note](docs/source-lock/theron-disassembly/theron-jp-cold-track02-filtered-input-20261029.md).
- Next: obtain a cold run that reaches the game-owned controller poll, then
  join loaded `$D515/$D588` code and pointer descriptors to the Button-I result
  and VDC destination before enabling native world clicks or projection.

## 2026-10-29 — C1DF CPU tracing is opt-in; pointer/action join remains open

- The PCE Fast C1DF instruction/register trace now follows
  `THERON_CAPTURE_POINTER_C1DF_TRACE`. With the flag off, a capture reports
  zero `pointer_pc`/`pointer_regs`/`pointer_c1df_*` rows; with it on, it records
  the requested bounded trace. The ordinary mouse-device and watched pointer
  RAM accesses remain available independently.
- The full Mednafen patch chain applied to an isolated TRV2 copy and a serial
  `-j1` PCE Fast build completed. Three loops of the focused capture regression
  passed. An A/B run used authentic JP Rev. 1 Track 02, System Card 3.0 and the
  preserved Ak-Tu-Ba state: zero C1DF rows with tracing off, 16,199 rows with
  it on. Both runs report `transition=missing` because save-state loading
  bypasses original loader provenance; this verifies trace gating only.
- Evidence hashes and limits are in
  [the C1DF trace-gate note](docs/source-lock/theron-disassembly/theron-pointer-c1df-opt-in-trace-20261029.md).
- Next: use the opt-in instruction trace in a cold source-bound run to join
  controlled mouse deltas with game-owned pointer coordinates and the original
  hover/click command result. Do not infer hitboxes from save-state runs.

## 2026-10-29 — qualify saved-state `$D39D` command-PC attribution

- A static disassembly of the `$D395` window in both authentic regional Track
  02 files shows a bounded indexed-record loop. It does not directly read
  `$2905` or mouse coordinates. USA and JP window offsets, hashes and the
  regional helper-call variants are recorded in
  [the `$D39D` source disassembly](docs/source-lock/theron-disassembly/theron-d39d-static-source-disassembly-20261029.md).
- Earlier saved-state instrumentation reports `$2905` accesses at `$D395` and
  `$D3A0`, but those static locations are `STZ $BA` and an operand byte if the
  matched retail bank is active. Keep the RAM observations; treat their PC
  attribution as unresolved until a live MPR/physical-PC/opcode trace is joined
  to authenticated CD-to-RAM provenance. The old traces do not identify a
  pointer routine, command consumer, hitbox or world-state effect.
- Three additional standard-PCE loops with `dx=4` plus Button I produced
  byte-identical command/consumer sidecars to zero-delta-plus-Button-I and the
  earlier large-delta control. The device logged the input, but guest pointer
  fields and `$2905` observations did not change. This saved-state/script route
  does not calibrate mouse motion; all runs remain transition/provenance
  blocked. See the [bounded matched-control report](docs/source-lock/theron-disassembly/theron-scripted-mouse-delta-replay-20261029.md).
- Next: capture the logical and physical PC, MPR, executed opcode bytes and
  effective address for a repeated authenticated mouse control; then resolve
  the caller and source LBA before changing direct native world-click behavior.

## 2026-10-29 — standard PCE mouse scripts honor bounded repeats; coordinate join remains open

- The Mednafen mouse-script instrumenter now inserts one shared parser into the
  standard PCE and PCE Fast input paths. It expands `*repeat`, rejects
  malformed samples, and caps expanded scripted updates at 20,000.
- The compiled parser regression and live-capture script passed three loops.
  The complete Theron Mednafen patch set applied to three isolated TRV2 source
  copies, and a serial `-j1` build compiled both PCE cores.
- A reference run with authentic USA Track 02, System Card 3.0 and the
  preserved Ak-Tu-Ba save state sent `1,0,0*3;0,0,1;0,0,0`. Its device trace
  records three horizontal input units across two latches and the Button I
  mask. This verifies script expansion and device delivery only. The save-state
  run has no authenticated CD-to-RAM receipt and reports `transition=missing`;
  it does not establish guest pointer coordinates, click targets, or native
  Theron parity. Evidence and hashes are in
  [the mouse repeat parser note](docs/source-lock/theron-disassembly/theron-mouse-input-repeat-parser-20261029.md).
- Next: join controlled mouse deltas to game-owned pointer state and the
  original command/result path in a source-bound session before implementing
  direct viewport clicks.

## 2026-10-29 — authentic mouse motion moves the Theron hand cursor; click semantics remain open

- A cold Mednafen PCE Fast run used authentic Japanese Rev. 1 media and the
  headerless System Card 3.0 body, then switched port 1 from gamepad to mouse
  at the dungeon. Two screenshots taken after host-mouse positions 150 screen
  pixels apart differ only in a 41×51-pixel box around the original hand
  cursor (708 changed pixels). This confirms visible cursor response to
  emulated PCE mouse motion; the [PCE Fast device reference](https://mednafen.github.io/documentation/pce_fast.html)
  documents the mouse port.
- This was a screenshot-only probe: it has no guest-input trace, source
  coordinate receipt, command-buffer write, target receipt or state-transition
  receipt. A later click was followed by a black viewport, so its effect is
  inconclusive. No hitbox or click mapping is justified yet. Evidence and
  limits are in
  [the pointer-motion capture note](docs/source-lock/theron-disassembly/theron-jp-mouse-pointer-motion-20261029.md).
- Next: reproduce cursor motion with bounded game-owned pointer coordinates,
  join the Button I action to its command consumer, and test clicks against
  source-backed controls before implementing direct Firestaff world clicks.

## 2026-10-29 — compressed mouse script reaches late cold-start polls; BIOS handoff remains open

- The live Mednafen mouse-script grammar now supports `dx,dy,button-mask*repeat`
  with per-token and total limits of 20,000 updates, matching the bounded
  device trace capacity. A single bounded capture can now wait through a long
  authentic boot interval without inflating the 8,191-byte script field. The
  instrumenter patch applied to clean Mednafen
  1.32.1 sources and its incremental `pce_fast` build passed.
- Three loops of accepted script forms and five malformed/bounds-rejected
  forms passed. A cold authentic Japanese Rev. 1 PCE Fast capture then traced
  Run as active-low `$37` and Button I as `$3E` at System Card poll `$E4C5`.
  The CPU stayed in the System Card through frame 10,384; no CD IRQ, game
  handoff, authenticated CD-to-RAM receipt or C1DF pointer call was observed.
  Mednafen also logged the Japanese SBI sidecar missing, which may affect the
  route but is not established as the cause.
  Details and capture hashes are in
  [`the cold mouse Run trace`](docs/source-lock/theron-disassembly/theron-jp-cold-mouse-run-trace-20261029.md).
- This confirms delivery of those mouse button bits, not a Theron menu action.
  The transition blocker remains open; use the visually confirmed cold route
  with source-bound handoff evidence before interpreting game behavior.

## 2026-10-29 — cold Japanese route reaches the first-person dungeon; input provenance remains open

- A fresh Mednafen 1.32.1 `pce_fast` run opened authentic Japanese Rev. 1 media
  and a canonical headerless System Card 3.0 body, with `autosave 0` and no
  loaded state. Four-second Button I holds advanced the cold route through
  new-game, file, stage and story steps; six separate 250 ms Button I presses
  advanced the story and the final screenshot shows a first-person dungeon.
- The screenshots are real emulator output, but this run produced no
  instrumented guest-input, CD-to-RAM, or gameplay-command receipt. Mednafen
  also reported the Japanese SBI sidecar missing. The full headered System
  Card image was unavailable. This establishes a visual route to the dungeon
  only, not source-bound transition semantics, mouse behavior, or Firestaff
  parity. The screenshot also shows the original hand cursor. The retail
  [TurboGrafx-16 manual, pp. 4–6](https://www.tg-16.com/contributors/bernie/Dungeon_Master/Dungeon_Master.pdf)
  documents D-pad cursor movement and Button I actions; it does not document
  physical mouse input. The private bundle, without media, firmware, save-state
  or raw RAM, is
  `/home/trv2/firestaff-theron-evidence/capture/theron-jp-story-to-dungeon-20261029-r2/`.
- Next: reproduce the route with bounded input and CD-to-RAM provenance, then
  bind original pointer deltas to guest pointer coordinates and the command
  consumer before changing direct dungeon-view mouse behavior.

## 2026-10-29 — source graphics chronology marks bounded-stream limits

- The source-graphics event merger now receives configured CD data-read, CD
  RAM-write, VWR, and VCE limits and records per-stream counts. Reaching any
  configured limit marks chronology as
  `possible_truncation_at_event_limit`; the capture receipt reports
  `merged_limit_reached`, so it no longer looks unqualifiedly
  complete. A stream below its limit is marked accordingly, while calls that
  supply no bounds say `not_checked`.
- The focused merger test passed with Python 3.9 and 3.13, including exact-cap
  metadata and clean rejection of non-ASCII/oversized sequence input. The
  live-capture script regression and `bash -n` passed as well. The Mednafen
  patch-application portion was not rerun, and no original-media capture was
  produced for this follow-up.

## 2026-10-29 — gate VWR capture at the first authentic Track 02 read

- The opt-in PCE Fast VWR trace mode now omits VRAM-commit records until the
  CD trace observes the first source-valid read inside Track 02. Its V4 header
  records the filtered-prefix scope, and the merged chronology identifies the
  VWR stream in `filtered_prefix_streams`. Default captures retain the
  unfiltered V3 behavior.
- The patch chain applied and built on TRV2. A cold capture with authentic
  Japanese Rev. 1 media opened the gate at source LBA 3590 (shared event
  24,768,120); its first VWR record has sequence 0 at event 24,779,401. The
  output metadata records the filtered prefix. This authenticates the gate's
  trace boundary, not graphics causality or world-cell meaning.
- The VWR stream later reached its 1,048,576-record cap, so the merged file is
  marked `possible_truncation_at_event_limit`. The capture verifier also
  timed out before observing two of eleven scheduled controller masks. No
  dungeon gameplay was confirmed. Continue with bounded input/capture work;
  do not treat this as native Theron parity.

## 2026-10-29 — cold replay confirms controller reads; BIOS handoff remains open

- The bounded input trace and its verifier now allow up to 2,097,152 records.
  Three focused capture-script regression loops passed. The previous one
  million-record ceiling truncated before the last scheduled cold-route input.
- A new no-save-state PCE Fast capture used authentic Japanese Rev. 1 Track 02
  and the headerless System Card 3.0 body. It followed the visually recorded
  route: a four-second Run hold, four four-second Button I holds, then six
  longer Button I presses to tolerate the BIOS poll gaps. All eleven scripted
  masks have apply and controller-read witnesses; the last witness is at
  System Card PC `$E4C5`, sequence 1,737,370. This verifies delivery to the
  BIOS poll only.
- The first source-valid Track 02 read is LBA 3590 at shared event 24,768,120;
  the first VWR commit is sequence 0 at event 24,779,401. The merged stream
  marks the VWR prefix as filtered and reports the 1,048,576-record VWR cap.
  Event order is temporal evidence only, not graphics causality.
- The run still reports zero CD IRQ callbacks, zero authenticated CD-to-RAM
  receipts, no non-System-Card controller poll, and `transition=missing`.
  It did not confirm dungeon gameplay. Next reproduce the visual route through
  the same host-key path while tracing controller reads and BIOS handoff; do
  not infer gameplay from button delivery or claim native Theron parity.

## 2026-10-29 — authenticate stage-message advancement; gameplay still not reached

- A cold Mednafen reference run used authentic Japanese Rev. 1 Track 02 and
  the canonical headerless System Card 3.0 body, with the original Japanese
  SBI sidecar and no save-state. Real runtime screenshots show the Ak-Tu-Ba
  stage card, its first story page after Button I, and a later story page after
  another short Button I press.
- The input trace records Button I at the System Card poll (`raw=0001`,
  active-low value `$3E`). The successive screenshots confirm that the short
  press advanced the displayed story page. The run stopped at the story text;
  it did not reach hero selection or first-person dungeon gameplay.
- The full headered System Card image was unavailable. The private evidence
  bundle, containing screenshots and compressed traces but no source media or
  BIOS, is `/home/trv2/firestaff-theron-evidence/capture/theron-menu-progression-20261029-r1/`.
  Its manifest pins the three screenshots and both traces. This establishes
  one original menu transition only; it does not establish page-advance
  semantics, dungeon admission, or native Theron parity.
- Next: continue from the authentic stage-message sequence through the Soul
  Room and into a first-person dungeon, retaining the original-media and
  controller receipts at each transition.

## 2026-10-29 — scripted mouse deltas still do not bind guest pointer targets

- Four isolated reference captures used the authentic USA Ak-Tu-Ba state
  (`f17f377df210b4a3ae904a13fb85a7f0`), USA Track 02 and System Card 3.0.
  The existing Mednafen mouse injector was given `(60,120)`, `(121,98)`, the
  sign-reversed `(−121,−98)`, and a split cumulative horizontal movement.
- The first three captures observed the original queue `$2905=$50` and hover
  `$2911=$50`, including the nominal right-column candidate. The device trace
  records deltas and latch values, not the guest's final pointer coordinates.
  The loaded state lacks Mednafen's serialized mouse fields, and its latch
  deltas have reversed signs, so these results cannot be treated as a valid
  reproduction of the previously captured `$79/$62 → $74` point.
- All captures report `transition=missing` and zero authenticated CD-to-RAM
  receipts because loading the state bypasses loader provenance. Raw traces and
  the wrapper snapshot are retained in the task-specific external-disk
  evidence folder; its README records the capture inputs and limits. The
  trace hashes and exact limits are recorded in [the scripted mouse replay
  report](docs/source-lock/theron-disassembly/theron-scripted-mouse-delta-replay-20261029.md).
- Next, bind device deltas to the game's guest pointer state in a controlled
  original-session trace, then reproduce the `$74` control before sweeping
  boundaries. Do not publish new hitboxes or mouse actions from these probes.

## 2026-10-29 — isolate Japanese pointer-table writes by input condition

- Four paired Japanese Rev. 1 PCE Fast reference captures reused one authentic
  Ak-Tu-Ba save state and instrumented binary. The zero-input and movement-only
  controls made no writes in the watched `$28FC..$2905` BaseRAM range. Button
  I-only input wrote candidate bytes at `$28FE/$28FF` and `$2902/$2903`; the
  mixed movement-plus-Button-I run also wrote `$28FC/$2900` and `$50` at
  `$2904/$2905`. Writer PCs include `$CCD8`, `$CCDD`, `$CCE2`, and `$D39D`.
- This isolates an input-linked write difference but does not identify the
  pointer table, cursor coordinates, hit target, or command semantics. All
  captures lack authenticated CD-to-RAM provenance because the save state
  bypasses cold startup. See the
  [candidate-address write isolation report](docs/source-lock/theron-disassembly/theron-jp-pointer-table-write-isolation-20261029.md).
- Next: disassemble the bounded writer windows, join the bytes to the original
  pointer descriptor and command consumer, and reproduce the evidence in a
  cold original-media session before changing native hit testing.

## 2026-10-29 — disassemble the runtime pointer writer

- A new PCE Fast build records bounded opcode windows through the active MPR
  mapping at changed candidate writes. Three patch-application loops passed,
  and the isolated Mednafen 1.32.1 build completed with `-j1` on TRV2.
- The Japanese `$CCD5..$CCEE` window matches seven copies in authentic
  `TQJP02.bin`. MAME disassembly shows a four-entry indexed store loop using
  `$2911`, `$C7` and `$C9`; the captured writes used X values 2 and 3. This is
  useful dataflow evidence, not a proven cursor or hitbox table. See the
  [runtime writer-window report](docs/source-lock/theron-disassembly/theron-jp-runtime-pointer-writer-window-20261029.md).
- The older mixed capture's `$2904/$2905` writes did not reproduce in two new
  runs, and all save-state captures lack CD-to-RAM provenance. Next, recover a
  reproducible command dispatch and `$D39D` opcode window, then bind the live
  code to a cold original-media load before changing input behavior.

## 2026-10-28 — map Theron panel clicks against presented pixel bounds

- The authenticated USA Track 02 SDL integration test failed at the first
  dungeon panel sequence. The debug receipt showed SDL clicks arriving at
  `(301,128)` while the runtime presentation target was 1280x960; the Theron
  panel hit-test normalized those already-mapped 320x200 source coordinates a
  second time and returned no action.
- The source-space hit-test fix made regular SDL panel routes pass, but the
  1280x960 edge case then reproduced the separate inverse-rounding loss: the
  visible pixel `(729,590)` arrived as source `(182,122)`, one row above the
  first host button. Added a Theron-only pre-inverse hit test against the
  floor-scaled presentation rectangles; the focused debug route now reports
  the expected logical cell center `(204,132)` and `TURN LEFT` action.
- The full `theron_v1_sdl_input_events` test passed on TRV2 against authentic
  USA Track 02 (`f23601102138f87c33025877767ebf76`). It exercises keyboard,
  Button II, standard mouse-panel movement/items, touch, and a 1280x960
  fractional-edge click. The fractional fixture uses its own resolution
  config so the other real-media routes retain their ordinary 320x224 window.
- This failure concerns Firestaff's host panel. Direct world-space mouse
  targets and complete Theron parity remain open.

## 2026-10-28 — disassemble the authentic System Card controller branch

- MAME `unidasm -arch h6280` disassembly of the authentic System Card 3.0
  (`ff1a674273fe3540ccef576376407d1d`) maps the live controller poll at
  `$E4B4/$E4C5`. It samples direction and button nibbles from `$1000`, updates
  `$2228/$222D`, then tests the per-pad mask at `$2227` and the values `$04`
  and `$0C` before dispatching through `($2284)`. The bounded excerpt and
  address mapping are in
  [the controller-poll disassembly](docs/source-lock/theron-disassembly/theron-system-card3-controller-poll-e4b0.asm).
- Fresh authentic JP Rev. 1 capt…140031 tokens truncated…tine
  entry. A full TRV2 rebuild and fresh original-media run are pending. No
  decoder or gameplay parity is established. See
  [the `$23AD` trace-boundary record](docs/source-lock/theron-disassembly/theron-23ad-trace-boundary-20261029.md).
- A fourth cold-start run reached the research generator's start receipt, but
  its experimental detector used `$AD` rather than the authentic `$A5` opcode
  for `LDA $30`; that run was stopped before interpreting a missing trace. The
  detector now searches the source-bound `$A5/$8D/$A5/$8D/$44` prefix and
  applies the full caller hash only at the candidate BSR.
- A correctly configured cold USA run used the original CUE, System Card 3.0
  and authenticated Ak-Tu-Ba Backup RAM. It reached the generator start and
  level-03 re-entry. The live caller matched at logical `$3B86` with MPR slot
  1=`$F8`, and the routine entry at `$3BAD` matched the 382-byte retail hash.
  The 20,000- and 250,000-event bounds ended before the caller return. At
  250,000 events the compressed input count had fallen from `$0A36` to `$076A`,
  leaving 1,898 bytes. A 2,000,000-event capture then recorded one full
  invocation: 921,436 lines, no truncation, the terminal RTS at logical
  `$3C29`, and trace SHA-256
  `3668f340372938c2a366237d11dd63158eb8c312e8372d0716f684eb968465bb`.
  This proves dynamic routine control flow and fetched retail bytes. The
  enclosing capture was still rejected with `transition=missing` and zero
  authenticated CD-to-game-RAM receipts, so loader provenance and gameplay
  handoff remain open. The raw trace was deleted after recording its hash and
  summary; see the [trace-boundary evidence](docs/source-lock/theron-disassembly/theron-23ad-trace-boundary-20261029.md).
- [x] Compare the authentic `$23AD` source and destination streams against the
  native decoder for the captured US resource. The original Track 02 resource
  at normalized LBA 1871, offset 6, supplied 2,614 bytes; its 5,064 runtime
  writes match the native output byte for byte. This exposed and fixed the
  pointer-table index arithmetic at `L2496`: the retail routine subtracts one
  from each token byte before indexing. A focused `$0105` boundary vector
  covers the arithmetic. Source and output hashes and exact decode counts are
  recorded in `DONE-theron.md` and the trace-boundary evidence document.
- [ ] Establish causal disc-to-game-RAM provenance and a gameplay handoff.
  The current trace proves a complete `$23AD` invocation and exact source and
  output parity for one authentic US resource, but the enclosing cold-run
  verifier still reports `transition=missing` and zero authenticated
  CD-to-game-RAM receipts. Full-level completion and other editions remain
  unproven.

## 2026-10-29 — authentic later-level decoder context remains unresolved

- Probed all seven hash-admitted US and JP Track 02 later-level spans with the
  current native `$23AD` lift in three loops. With an empty pointer-table seed,
  all 42 edition/level attempts stopped at `POINTER_TABLE`. As a diagnostic
  only, seeding the table by interpreting the compressed frame bytes as
  little-endian pointers still stopped at `DESTINATION` in 39 attempts and
  `POINTER_TABLE` in three. The probe used destination base `$6000`, which is
  established for the one separately captured invocation but not for these
  later-level spans; those failures do not prove the retail decoder fails.
- No guessed seed or generated game payload was retained. The spans pass their
  authentic media admission hashes, but the source-bound MPR map, destination
  base, pointer-table contents at call entry, and frame-chain relationship for
  these later-level calls are still unknown.
- Next: capture one of these exact admitted source spans in a cold retail run,
  recording the effective source and destination windows, pointer-table bytes
  before and during `$23AD`, and the downstream consumer. Then compare that
  invocation byte for byte before extending native support to more spans.
- A cold authentic US capture now records a complete `$23AD` invocation and
  the bounded post-return window while reaching the Drator generator route and
  its level-03 re-entry event. The joined chronology was generated and
  validated on TRV2. It contains 1,121,429 `$23AD` events, including one
  matched return and one post-return-window start; the post-return window
  reached its 200,000-event cap. The merged file correctly reports possible
  truncation because the VWR, VCE, and `$23AD` streams reached their bounds.
  Ordering is temporal evidence only and does not establish CD-to-RAM causality
  or gameplay parity. The merger initially rejected valid event names such as
  `page1_read`; the parser and regression fixture now accept digits in event
  kinds. Continue by tracing the relevant post-return RAM effects to a proven
  loader/gameplay consumer, then cover other authentic editions.

## 2026-10-29 — observe reads from the decoded output window

- The authentic `$23AD` trace writes physical `$0D0000–$0D13C7`. A bounded
  PCE Fast consumer hook can now select that physical range. The byte-join
  verifier confirms one decoder return and all 5,064 ordered destination bytes
  with SHA-256
  `9adf13522e818ee49de16ac1020a7697c3416877e6bc6baa918840d7e963f8ee`.
  The shared-sequence join found 29,618 post-decode output-range reads touching
  all 5,064 addresses; 6,111 reads matched the decoded byte across 3,130
  addresses. The updated verifier reports total span coverage separately from
  byte-equal candidates.
- A second verifier now joins post-write reads using the shared PCE Fast event
  sequence and reports equal-byte read candidates with physical PC and captured
  code bytes. It deliberately does not label candidates as game-owned or claim
  semantic use. Its synthetic boundary tests pass in three loops, and it parses
  the authentic decoder stream with the expected output digest. It now rejects
  legacy consumer traces without the shared-sequence header instead of treating
  an unobserved destination as an empty read result.
- The opt-in PCE Fast range
  `FIRESTAFF_THERON_PCE_FAST_MAIN_RAM_CONSUMER_RANGE=0d0000-0d13c7` was applied
  and compiled in a full isolated TRV2 build with `-j1`. It remains disabled
  by default, validates ordered hexadecimal endpoints within the 2 MiB physical
  bus, and retains the existing 65,536-event cap.
- A fresh cold capture used the authentic USA Track 02 (MD5
  `f23601102138f87c33025877767ebf76`), headered System Card 3.0 and the
  authenticated USA Backup RAM. The capture script returned `BLOCKED` because
  the final scripted Button I event at frame 13,275 had no controller poll
  during its 15-frame hold; its transition receipt correctly says
  `transition=missing`. The raw decoder and consumer traces were preserved and
  can still establish the bounded byte-level observations below.
- The capture contains exactly one `$23AD` return and 5,064 ordered writes to
  physical `$0D0000–$0D13C7`, with SHA-256
  `9adf13522e818ee49de16ac1020a7697c3416877e6bc6baa918840d7e963f8ee`. The
  shared-sequence join found 29,618 reads after the final write, including
  6,111 byte-equal reads across 3,130 unique output addresses.
- The recorded reader at physical PC `$1042AB` executed bytes
  `B1 00 9D E0 47 C8 E8 B1`; these match authentic Track 02 LBA 4,241, user
  offset 683, read in the same capture. The sequence is `LDA ($00),Y`,
  `STA $47E0,X`, `INY`, `INX`, then another indirect load. It byte-copies at
  least 1,052 unique decoded-buffer bytes, all matching the output, to logical
  `$47E0,X`; the physical destination depends on the active MPR2 mapping and
  is verified by the target-write trace below. The next step is to trace later
  consumers of those copied bytes. The RAM-resident reader at `$1F1C3E`
  executed bytes `B2 2E 85 0E E6 2E D0 02 E6 2F 86 0F A5 12 D0 02`; they match
  both the final PCE Fast RAM snapshot at offset `$1C3E` and authentic Track 02
  LBA 4,230, user offset 1,086, read in that capture. These source-byte matches
  support game-code ownership for the observed readers; the precise loading
  path and the semantic role of the decoded data are not yet established.
- Disassembly of the authentic runtime snapshot around `$1F1C3E` shows a byte
  refill helper: it loads through `($2E)`, stores to `$0E`, advances the
  `$2E/$2F` pointer, stores the refill count in `$0F`, and updates `$12/$13`
  before returning to the adjacent `$1F1C34` loop. That loop rotates `$0E`,
  `$10`, and `$11` while extracting bits. The observed `$0D` reads therefore
  enter a bit-reading path. Its output destination is now observed below, but
  its gameplay structure and meaning remain unknown.
- The opt-in PCE Fast code-bank write trace now covers physical PCs
  `$1F1C00–$1F1DFF` and records writes into physical `$0D0000–$0D1FFF` with the
  logical and physical destinations, MPRs, and shared event sequence. The
  former `$1F1CFF` upper limit missed writes at `$1F1D1D`. On a new cold
  authentic USA run, the trace recorded 10,128 writes. The reusable verifier
  joined all 5,064 ordered `$23AD` output writes to an exact address/value code
  trace row one shared-sequence step later: 1,840 at `$1F1C8D`, 1,432 at
  `$1F1CE6`, and 1,792 at `$1F1D1D`. The other 5,064 code-window writes occur
  after decoder return and remain unattributed. This replaces the earlier
  incomplete 3,272-match result and its 2,248 unexplained rows.
- A bounded write trace for the observed `$1042AB` reader was then narrowed to
  physical `$1047E0–$1048DF` after the broad two-bank window reached its
  65,536-row cap before the decoder returned. The narrow authentic capture
  recorded 12,928 target writes without truncation. Post-decode `$1042AB`
  reads matched the authentic output byte at 1,052 unique source addresses;
  1,972 of 2,012 byte-equal reads were followed immediately in the shared
  event sequence by a `$1042AD` write of the same byte. Its runtime code bytes
  are `9D E0 47`, the store in `STA $47E0,X`; the recorded logical and physical
  destinations map through MPR2=`$82` to `$1047E0–$10485E`, with 64 unique
  destination addresses. This verifies a byte-copy operation from the
  decoded buffer. It does not identify the copied structure or prove a
  rendering or gameplay effect.
- The current cold capture still returned `BLOCKED`: the final scripted
  controller mask had no poll witness (`events=12/12`, `input_reads=78,518`),
  and the transition receipt says `transition=missing`. It recorded no CD IRQ,
  `$E009` dispatch, or gameplay transition. Next follow the copied bytes from
  `$47E0` through the bit-reader's later consumers to a proven game-state or
  rendering effect, and repair the replay so each held mask has a poll witness.
  Keep the adjacent `$F425` ADPCM-buffer copy separate unless its own source
  and consumer are independently established.
- The capture remained `BLOCKED`: the final scripted button event had no
  controller-poll witness during its hold and the receipt says
  `transition=missing`. No gameplay or render transition is claimed.
- Next: repair the capture plan so every scripted event is followed by a
  controller poll while its hold is active. Then separate the unmatched
  `$1F1Cxx` writes from the `$23AD` decoder output and trace the confirmed
  destination through a coherent gameplay/render transition. Keep the
  adjacent `$F425` ADPCM-buffer copy separate unless its own source and
  consumer are independently established.

- A follow-up cold US run on 2026-10-29 shortened the replay to ten events.
  It still returned `BLOCKED`: the final Button I event had no controller-port
  poll exposing its mask during its 15-frame hold (`events=10/10`,
  `input_reads=78,388`), and the transition receipt says `transition=missing`.
  Its authenticated media, System Card, and BRAM hashes match the preceding
  run; there was no autoload state. The raw `$23AD` trace contained 1,121,433
  lines and the bounded consumer trace 65,537 lines. Those raw r4 traces were
  later removed during TRV2 disk cleanup, so the candidate-read verifier cannot
  be rerun on this capture. This repeated poll gap means the replay still needs
  an input plan that demonstrably exposes every held mask before proceeding to
  semantic tracing.
- Review found that the capture wrapper accepted
  `THERON_CAPTURE_MAIN_RAM_CONSUMER_SAMPLE_LIMIT` through 1,048,576, while the
  instrumented C hook still stopped silently at 65,536. That limit is now
  configurable and has an explicit truncation receipt. A cold authentic test
  then showed that its shared budget filled with default `$1F0000–$1F7FFF`
  reads before any selected `$0D0000–$0D13C7` consumer reads were captured.
  The independent-limit correction passed patch-only application and a PCE
  Fast `-j1` build on TRV2. A cold authentic USA capture recorded exactly
  4,096 reads in each class with separate truncation markers. In a follow-up
  cold run, an earlier aggregate-cap binary recorded 53,790 reads in the
  selected `$0D0000–$0D13C7` range and 11,746 in default `$1F0000–$1F7FFF` RAM.
  The `$23AD` trace again verified one ordered 5,064-byte output against the
  expected digest. After its final write, the consumer trace read all 5,064
  output addresses 29,618 times; 6,111 reads matched decoded bytes at 3,130
  addresses. Prominent reader PCs include `$104287`, `$1042AB`, and `$1F1C3E`.
  This is byte-equal read-candidate evidence only; it does not establish the
  routines' source ownership, the downstream write effect, or gameplay use.
  The scripted input still missed a controller poll, and the capture recorded
  no CD IRQ, `$E009` dispatch, or gameplay transition. Next disassemble the
  candidate readers, trace their bounded destination writes, and join those
  writes to an authentic game-state or rendering effect. The follow-up used an
  earlier aggregate-cap binary without sample-class fields; its stream counts
  were re-derived from the physical address fields.
- A cold authentic JP Rev. 1 capture on 2026-10-29 extended the bounded CD
  RAM write trace to include runtime poll code `$0D04D2–$0D04E6`. The patch
  applied to the isolated Mednafen source, the instrumented PCE Fast build
  completed on TRV2, and the focused verifier/script checks passed three
  loops. The 300-second capture verified 483,328 source-bound Track 02 data
  reads and 64 runtime `$44D2` windows (60 with exact physical PC `$0D04D2`).
  It recorded all 21 expected poll-code bytes written in order to bank `$68`
  by PC `$EA9C`; this proves a runtime RAM write, not its source. None of the
  seven identical static Track 02 candidates was read during the capture, so
  the source-LBA-to-bank mapping remains unresolved. Eleven scripted inputs
  were consumed at System Card PC `$E4C5`, without a poll witness during their
  holds. The run recorded no CD IRQ, authenticated CD-to-RAM receipt, `$E009`
  dispatch, or gameplay transition (`transition=missing`). Do not claim that
  these input events caused the poll-code writes or that gameplay parity is
  established. Next identify the authentic source of the `$EA9C` writes and
  arrange a replay whose input masks overlap a game poll before tracing a
  visible state/render effect.


## 2026-10-29 — authenticate poll-code source and game input sample

- A new 300-second cold JP Rev. 1 capture used the original Track 02 and full
  System Card with no save-state autoload. It joins all 21 `$EA9C` writes to
  the immediately preceding `$EA99` reads at Track 02 LBA 3,625, writing the
  bytes to physical `$0D04D2–$0D04E6` with MPR2 `$68`. The 21 selected writes
  cover all 21 target addresses. This closes the earlier source-LBA gap for
  this runtime poll-code copy.
- The same replay applied all 12 scheduled inputs and the active-low UP
  direction mask was read on every frame 17,600–17,899 by non-System-Card code
  at `$44C1` (`SEL=1`, raw `$0010`, returned `$3E`). The adjacent `$44D2`
  sample is the button-bank phase and reads idle `$3F`; it must not be cited as
  the UP sample. The scripted-input verifier now attributes its witness to the
  matching read and ignores later unmatched reads when choosing the witness.
- The capture still ended `BLOCKED`: no CD IRQ, authenticated CD-to-RAM
  gameplay receipt, `$E009` dispatch, or gameplay transition was observed.
  Delivery of UP to a game-code poll and authentication of the poll-code copy
  do not prove that the input changed party state or caused a visible effect.
  Next trace the `$44C1` caller and its party-state or rendering consumer using
  the existing source-bound instrumentation; keep action and rendering parity
  open until such an effect is observed.
- `verify_theron_cd_ram_source_join.py` now filters writes by the requested
  MPR2 before validating that window. The capture also contained unrelated
  `$EA9C` writes into the same physical address window with MPR2 `$80`; those
  are excluded from the `$68` join. The filter change and the scripted-input
  witness attribution regression passed three consecutive focused test
  loops.
- Private trace SHA-256: input
  `e61e2b5b69316bd7492703ecdb90074782977273dc28880cfed97951e84d17e4`, CD
  reads `464f0e6cd97c3899c03733a342abb97818455d216b3e14ed21435398f6c78339`,
  and RAM writes
  `9530d3ee32a8acd3c2f5104851595ce48ac9faf0daacc4083fdfe418297b5cff`.
  Raw traces and original media remained on TRV2 and are not committed.

## 2026-10-29 — validate the PCE Fast TII position observer at runtime

- Added a capture-only observer for the original `$C1FA` `TII $20B4,$2040,$0002`
  position transfer. It records the latched opcode PC/MPR, source and
  destination logical/physical addresses and MPRs, byte value, and remaining
  block-transfer length. A source audit confirms that PCE Fast `BMT_TII` calls
  `WrMem(destination, RdMem(source))` and retains the latched PC across yields.
- The isolated PCE Fast object and executable rebuilt on TRV2 with `-j1`; the
  executable includes the observer. The focused live-capture test passed three
  loops, along with Python syntax validation and `git diff --check`.
- The authentic JP Rev. 1 PCE Fast replay loaded the user-created state and
  wrote command `$2905=$04`; the bounded movement-context trace recorded no
  `$2040/$2041` `runtime_state_write` rows, and the gated `$C1FA` TII observer
  produced zero rows. The position remained `$02/$03`; the bounded capture was
  also blocked before cold CD/loader receipts. These trace results do not prove
  that no position writes occurred outside the recorded rows or whether the
  movement was blocked by map geometry or another runtime condition. The active
  JP map for that state is still unresolved.
- Next bind the active map and destination tile from authentic Track 02/runtime
  evidence, then run an accepted command plus an identical no-input control.
  The 2026-10-30 cold scripted replay reached a game-owned controller poll and
  recorded the same `$C1FC` TII writes to `$2040/$2041`, but the capture still
  lacked CD IRQ, authenticated CD-to-RAM, and `$E009` handoff receipts. This
  does not prove that the verified story route or an active map was loaded in
  that run. The shared diagnostic event sequence and full MPR snapshots make
  hook ordering and physical mappings inspectable; they do not identify the
  candidate bytes' consumer or establish collision semantics. See
  `docs/source-lock/theron-disassembly/theron-pce-fast-tii-position-observer-20261029.md`.
  The initial observer gate used `$C1FA`; the follow-up below corrects it to
  `$C1FC` and records both ordered bytes. Details are in
  `docs/source-lock/theron-disassembly/theron-pce-fast-tii-position-observer-20261029.md`.

## 2026-10-30 — resolve stair-hosted actuator target consumers

- Bind each stair-hosted `FLOOR_PARTY` target category and regional raw record
  to the original actuator consumer, including SARMON `(1,9)` category 2
  (`ref=0x0803`; `feff3106` JP, `feff0902` USA).
- Do not infer mutation semantics from the data records. Capture a positive
  original-runtime event and an equivalent no-input control before enabling the
  target. Locate the current enablement site at
  `theron_v1_world_dispatch_source_actuator_events()` before implementing.

## 2026-10-30 — available Akutuba state does not reach a stair tile

- Built and ran `test_theron_v1_track02_dungeon_loader` from the current source
  on TRV2 against the installed authentic US and JP Track 02 data. The test
  passed. A temporary US source-map census found no stair-class tile on
  Akutuba map 0; the first US Akutuba stairs are on map 1 at `(8,1)` and
  `(17,8)`, with five more on map 2 and eighteen on map 3.
- Extended `test_theron_v1_track02_dungeon_map` to print a cardinal N/E/S/W
  bit mask for adjacent `OPEN` source tiles at each authenticated stair cell.
  On TRV2, the updated target built and the US and JP real-media CTests each
  passed three consecutive runs. The census found 39 US and 42 JP stair cells
  with at least one adjacent `OPEN` source tile. Akutuba map 1 `(17,8)` is a
  shared US/JP capture candidate with an adjacent `OPEN` tile to its south
  (mask bit 2). This mask reports source adjacency only; it does not establish
  a reachable route, active runtime map identity, stair direction, or target.
- The retained authentic post-Akutuba reference state
  (`f17f377df210b4a3ae904a13fb85a7f0`) is position-bound at `(2,3)` in the
  existing command captures, but it is not bound to a stair-bearing source
  tile. Do not use it to claim a stair transition or infer a destination from
  neighboring levels.
- Next obtain an authentic original-runtime state with its active Track 02
  level and a reachable stair tile bound in the same capture, then record a
  positive stair traversal and no-input control before implementing that
  specific transition. Keep all other stair routes blocked.

## 2026-10-30 — identify accepted UP+II movement-state transfer

- A corrected authentic JP Rev. 1 save-state replay used `ii@470:140,up@471:120`.
  At frame 471 the original accepted `$2905=$03` at `$CC99`, then cleared it
  at `$D39D` in frame 472. The position-write observer recorded the two actual
  transfer writes at opcode PC `$C1FC`, bytes `73b420`, `IBM_TII`:
  `$20B4->$2040=03` and `$20B5->$2041=03`, with physical opcode PC `$0DC1FC`
  and destination `$1F0040/$1F0041` under MPR1 `$F8`. The final RAM snapshot
  changed `$2040/$2041` from `02/03` to `03/03`. A save-state reader interprets
  these as coordinates `(2,3)->(3,3)`, but the fields' meaning is not yet
  source-bound.
- This capture corrected the earlier `$C1FA` opcode-PC assumption. The specific
  TII observer now keys on `$C1FC`; generic position writes also record code
  bytes through the PCE Fast `FastPageR` mapping. Direct zero-page observations
  are gated on MPR1 `$F8` to keep physical-address attribution valid.
- Patch-only validation and a full Mednafen build passed on TRV2 with `-j1`.
  The focused live-capture test passed three loops. The runtime capture remains
  `BLOCKED` for cold CD IRQ/authenticated CD-to-RAM receipts because it loads a
  save state. Active-map identity, collision evidence, Firestaff runtime
  comparison, and Theron movement parity remain open; see the source-lock note.
- A follow-up build with the corrected `$C1FC` TII gate recorded two
  `tii_candidate_state_transfer` rows with source `$1F00B4/$1F00B5`, source value `$03`,
  and matching destinations `$1F0040/$1F0041`. The hooks cover their explicit
  `WrMem()` and selected zero-page paths, not every possible physical RAM
  writer; this bounded capture does not establish an exhaustive write census.
- Do not change movement mechanics based only on this trace: it proves the
  original accepted UP+II command and changed candidate bytes, but not the
  bytes' gameplay meaning or active map. The native mapper implements the
  manual's Button II+direction contract, and authentic-data native `--debug`
  coverage for Button II+Up and Button II+Down now passes three loops. Bind the
  `$2040/$2041` consumer and JP map before claiming the emulator bytes represent
  coordinates or asserting full original movement parity.


- Follow-up capture: an authentic cold JP RUN hold (`run@480:300`) on PCE
  input index 4 reached the System Card poll at `$E4C5`, but no game-owned poll,
  CD IRQ, authenticated CD-to-RAM receipt, or `$E009` dispatch followed. This
  does not bind the observed `$42AB/$42B2` game scan to the cold launch and
  does not identify an active map. See
  `docs/source-lock/theron-disassembly/theron-jp-index4-cold-run-trace-20261030.md`.

## 2026-10-30 — retained BaseRAM snapshots do not identify the active JP map

- Reprojected hash-verified JP Rev. 1 Track 02 raw sectors to 2,048-byte user
  data by dropping each 16-byte sector header, then decoded Akutuba's four map
  arrays using `theron_v1_track02_dungeon_map_load_for_variant()` and the
  source offsets in `theron_v1_track02_dungeon_map.c`. This reproduces the
  discriminating source cells locked by
  `tests/test_theron_v1_track02_dungeon_map.c`: map 0 has `0x20` at `(2,3)`;
  map 2 has `0x00` there.
- Scanned all 106 retained, exactly 8 KiB `pce-fast.ram` snapshots against
  each map's exact contiguous tile bytes. There were no matches. Source map
  dimensions and SHA-256 values were: map 0, 6x8,
  `a7e0707986d898ecd397d92d9312d87f88e1acab8ced97bfaa1b7b0c34dc4b20`; map 1,
  19x13, `d09fcb98e731e6bb1e5ad62e523637c898ec9d0784d1cbf72672ba04c528837a`;
  map 2, 19x17,
  `12f2745d5e0baa3cadaca61d41a564df9569efe9d1556dd1b141e4a6e93ec5b2`; map 3,
  13x12, `19a50d0d5e0baa3cadaca61d41a564df9569efe9d1556dd1b141e4a6e93ec5b2`.
- This negative scan covers only contiguous copies in 8 KiB BaseRAM snapshots.
  It does not cover full physical RAM, VRAM, packed/decoded forms, or the live
  consumer, and does not prove that no map was loaded. The active-map identity
  and movement parity remain open. The next capture must use a cold JP route
  without a save-state and keep one shared event sequence across: authenticated
  Track 02 source reads for the Akutuba descriptor/map arrays; System Card
  transfer and any `$23AD` decoder input/output; the active map selector/index;
  and a game-owned read of a tile at the captured party pose. Retain reader and
  writer logical/physical PCs, instruction bytes, MPRs, LBA/user offset, and
  RAM addresses so each transfer can be traced to the source. The source maps
  differ at `(2,3)` between map 0 (`0x20`) and map 2 (`0x00`), which can serve
  as a discriminator only if the same run independently binds that coordinate
  to the party pose and tile consumer. Pair the accepted input with a no-input
  control and a same-session VDC/VCE/VRAM snapshot before making movement or
  viewport changes. Do not promote contiguous RAM byte matches alone.

## 2026-11-01 — authentic JP state contains all Akutuba source maps

- An offline scan of the existing authentic JP `.mc0` state found the exact
  1,260-byte Track 02 source span containing the Akutuba descriptor and all
  four map arrays. The state file SHA-256 is
  `b4f2a06788e4723110b19892f93e8ac4aef1b5c18c6358a9fe36f1baf747b068`; its
  gzip-inflated payload contains the source span once at offset `0x6633b`.
  The source span SHA-256 is
  `a8f780a39eee82ef9a36df53808de4e60bef7f05205c660e45f7d7c50d53e615`.
- This advances evidence of map-data presence in a saved emulator state. It
  does not identify which of the four resident arrays is active or bind a
  game-owned selector, pose, or tile consumer. The source-locked Mednafen
  1.32.1 inspector maps the span to the named HuC CD-RAM variable at physical
  page `$74` (`$0E891D`); the saved MPRs do not select that page and BaseRAM has
  no contiguous map-array copy. The prior 106-file scan remains accurate for
  its narrower scope: no contiguous map array was found in those 8 KiB
  `pce-fast.ram` sidecars.
- The nearby dungeon screenshot has a later timestamp than the state, but no
  hash-bound receipt proves it depicts that exact state. The `.mc0` contains an
  embedded preview and named VCE/VDC0/VRAM/SAT variables as one atomic snapshot;
  this does not join them to an active map, party pose, or tile consumer. The
  next useful evidence is a state-load capture that observes runtime remapping
  or copying, the active selector, and a pose-bound tile read in one event
  sequence.
  Keep the cold CD-to-RAM provenance and rendered-response requirements open.
  See the [source-sector report](docs/source-lock/theron-disassembly/theron-jp-akutuba-map-source-sector-20261101.md#offline-save-state-source-match-2026-11-01).

## 2026-10-30 — retry combined TIA and RAM-writer capture

- Added an optional bounded PCE Fast TIA trace output to the live-capture
  wrapper. It is disabled by default, requires the PCE Fast hook, validates the
  trace header, rejects truncation, and adds row counts to the capture receipt.
- A cold JP Rev. 1 run with authentic Track 02 and System Card 3.0 produced
  32 complete TIA transfers (2,048 byte rows), 2,240 zero-page rows, and 2,176
  writes covering the observed `$1047E0-$10481F` range. The existing TIA and
  authentic Track 02 verifiers passed. The RAM write trace was not truncated.
- The wrapper still ended `BLOCKED`: it observed no IRQ or authenticated
  CD-to-RAM receipt, so the run cannot establish a source-to-TIA provenance
  chain. The partial first attempt was also interrupted with SIGINT and lacked
  the required close-time VRAM snapshot; the corrected retry used SIGTERM and
  emitted the snapshots. The partial captures are retained privately on TRV2.
- The TIA hook is System Card execution evidence only. Game launch, native
  parity, and the complete Theron gameplay route remain unproven.

## 2026-10-30 — join TIA reads to preceding BaseRAM writes

- Added `scripts/verify_theron_tia_ram_source_trace.py` to join every TIA byte
  read to the latest strictly preceding BaseRAM write at the same physical
  address using the shared event sequence. It rejects malformed, reordered,
  truncated, unmapped, missing, or value-mismatched evidence.
- Against the retained authentic-media capture, the verifier matched all
  2,048 TIA reads with zero missing predecessors or value mismatches. The
  matching producer PCs are `$42ad` and `$42b4`.
- This proves a live RAM-to-TIA byte flow in the reference System Card run.
  It does not bind those writes to Track 02: the capture has zero raw-sector
  spans, zero CD IRQ callbacks, and zero authenticated CD-to-RAM receipts.
  Gameplay transition and native parity remain open.

- Follow-up review found that the v1 zero-page observer recorded direct
  `HU_Page1` offsets `$02/$03` as logical `$0002/$0003` and derived MPR slot 0.
  `HU_Page1` is the MPR1 window, so those rows do not prove the physical
  addresses previously reported. The historical row counts and instruction
  PCs remain observations, but discard the v1 zero-page MPR/physical mappings
  and the old zero-page verifier pass. The independent `tia_byte` mappings
  above are unaffected. The v2 observer now records `$2002/$2003`, an explicit
  zero-page offset, and derives the physical address from MPR1; a new authentic
  capture is still required to restore that evidence.

## 2026-10-30 — trace TIA byte transfers at `$468C`

- Added a bounded, reference-only PCE Fast observer for the authentic `TIA` instruction at `$468C`. It records decoded source, destination, encoded length, each read value and write address, MPR mappings, and shared event sequence numbers.
- A cold Japanese Rev. 1 capture recorded 32 complete transfers of the same 64-byte source range (`$47E0-$481F`) to alternating logical destinations `$0002/$0003`: 2,048 byte rows in total. The trace verifier passed with no truncation or incomplete transfer.
- This remains emulator evidence. The run still lacks a game IRQ, authenticated CD-to-RAM receipt, game-owned controller poll, and gameplay transition. Continue binding the transfer to its source provenance and eventual game consumers; do not treat the trace as native parity.

## 2026-10-30 — observe TIA zero-page transfers

- The original v1 observer recorded 2,240 reads and writes of offsets $02/$03 while the authentic JP System Card routine executed in $4600-$46FF. Later review found its physical mapping was wrong: direct `HU_Page1` accesses use MPR1, but v1 labeled the offsets as logical $0002/$0003 and selected MPR slot 0. Do not use those v1 rows or their verifier pass as physical-address evidence.
- The v2 trace encodes the corresponding bus addresses as $2002/$2003, retains the zero-page offsets explicitly, and resolves physical addresses through MPR1. The authentic v5 cold capture below validates this mapping.
- This remains reference trace evidence, not game-level semantics or native parity. The run has no game IRQ, authenticated CD-to-RAM receipt, game-owned input poll, or transition into gameplay. Continue tracing authentic source bytes through game-owned consumers.

## 2026-10-30 — follow the JP cold Run path into the next 256 instructions

- Added a bounded PCE Fast code-follow sidecar that starts at the authentic
  System Card fetch of `$6148`, records 256 instruction fetches with bytes and
  MPR mappings, and emits completion only when the next instruction-fetch
  hook confirms execution advanced beyond the 256th row.
- On authentic Japanese Rev. 1 media and System Card 3.0, the cold
  `run@480:300` capture produced 256 rows and the terminal completion record.
  `verify_theron_jp_code_follow_trace.py` reported `status=complete rows=256`.
  The same run produced 32 complete TIA transfers (2,048 byte rows) and 128
  v2 zero-page rows; the TIA verifier passed and confirmed the corrected MPR1
  mapping. In particular, direct `$02/$03` accesses carry the explicit
  `space=zp` tag, are represented in the `$2002/$2003` window, and use
  `mpr_slot=1` with MPR1=`$F8`.
- Scripted input was consumed only by the System Card poll (`$E4C5`); there
  were no non-System-Card polls. The transition receipt reports zero CD IRQ
  callbacks, zero authenticated CD-to-RAM receipts, and no gameplay transition.
  This is reference-only cold-loader evidence and does not establish a native
  handoff or gameplay parity.
- Raw capture files remain private on TRV2 under
  `/home/trv2/firestaff-theron-evidence/capture/theron-jp-code-follow-v6-cold-20261030/`.
  Trace SHA-256: code-follow `32dc1fde9e78dd6f3c21a61a5a7f5117d80fb2393f1bab26ec2643773048e1d4`,
  TIA `98d75b1f9ef1771a42d8fb661be0f19b8ecb24b9a77b5349df887cbae1bcefe7`,
  and transition receipt `5e53a6a9243d2556fba3414b7dc48cd6286a70b5446a849b87c750a493e94bc0`.

## 2026-10-30 — correlate the `$410D,X` dispatch bytes with disc reads

- Added `verify_theron_jp_indirect_jump_source_chain.py`. It reuses the strict
  JP Track 02 source and writer-PC validators, validates the complete code-follow
  window and indexed dispatch, then requires the latest traced System Card
  writer-PC store before each consumer to match an immediately preceding
  source-bound CD read.
- Against the authentic Japanese Rev. 1 capture, three consecutive runs matched
  the two `$4131/$4132` table bytes and the three bytes fetched at `$4319` to
  Track 02 offsets `2,876,817–2,876,818` and `2,877,305–2,877,307`. Each
  source-valid `$EA99` read is followed by a byte-equal `$EA9C` write in the
  shared event sequence, and each write is the latest `$EA9C` record before the
  dispatch/fetch. Other guest-PC writes are not included in that trace, so this
  is not exclusive memory provenance. The aggregate authenticated CD-to-RAM
  receipt remains zero and game-owned execution is still unproven. See the
  source-lock note for exact event IDs and hashes.

## 2026-10-30 — correlate the `$410D,X` dispatch with the next fetch

- Added an optional reference-only opcode `$7C` observer for PCE Fast at the
  two-byte table reads executed by the `$40E1` System Card code. It records the
  values returned by the existing `RdMem` calls, logical and physical table
  addresses, MPR state, resolved target, and shared event sequence; it makes no
  additional guest-memory reads. Its verifier joins dispatch events to the
  preceding `$40E1` fetch and the next recorded instruction fetch inside the
  bounded `$6148` code-follow window. Rows outside that window remain explicit
  but are not promoted to code-follow matches.
- A cold `run@480:300` capture on authentic JP Rev. 1 media and System Card 3.0
  recorded 40 indexed dispatch rows. One row fell within the 256-instruction
  follow window and matched on three consecutive verifier runs: event 102677
  at `$40E1`, base `$410D`, X=`$24`, effective table address `$4131` mapped by
  MPR2=`$80` to `$100131/$100132`, bytes `$19/$43`, resolved target `$4319`,
  followed by fetch event 102678 at `$4319` / physical `$100319`. The other 39
  dispatch rows occurred outside the bounded code-follow window and were not
  correlated to a later fetch by this verifier.
- The separate offline source-chain verifier authenticates the corresponding
  five Track 02 source bytes and matches them to the captured dispatch/fetch
  values and adjacent `$EA99` read / `$EA9C` write events 31301/31302 and
  31303/31304 to table writes at physical `$100131/$100132`, then events
  32277/32278, 32279/32280, and 32281/32282 to the three bytes fetched from
  `$100319-$10031B`. Every source read matches the authentic raw Track 02 byte;
  each write is the latest traced `$EA9C` store at that physical address before
  its dispatch or fetch. This writer trace does not cover writes from all guest
  PCs, so the chain does not establish exclusive memory provenance. The evidence
  does not complete the loader or establish a game-owned input poll or gameplay
  parity. The aggregate receipt
  still reports zero CD IRQ callbacks and zero authenticated CD-to-RAM receipts;
  scripted input remains at the System Card poll. See the source-lock note for
  trace hashes and capture limits.

- A targeted v3 PCE Fast capture now records cold code fetches at `$40D9` and
  `$6138/$613A/$613D/$613F/$6142/$6144` without a code-fetch overflow marker.
  Authentic Track 02 reads and guest writes back the 37 observed `$40D9` rows
  at `$1000D9-$1000DB`; this remains loader/firmware provenance, not a game
  handoff. A v4 replay with larger input and source/writer limits later
  established all scheduled events at the System Card poll and authenticated
  the observed Track 02 reads; its separate main-RAM consumer trace still hit
  its sample limit. Bind the fetched bytes to a game-owned consumer before
  enabling further Theron gameplay behavior. See
  `docs/source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md`.

## 2026-10-30 — v4 input and consumer evidence remains firmware bounded

- The v4 cold replay removed the input-trace cap as a blocker: all 11 scheduled
  events were followed by a System Card poll at `$E4C5`. It still observed no
  non-System-Card poll, CD IRQ, authenticated CD-to-RAM receipt, `$E009`
  dispatch, or gameplay transition. Treat `$42AB/$42B2` and the extended
  writer fetches as candidate boundaries until their caller and ownership are
  source-bound.
- The source-read verifier matched 483,328 authentic Track 02 reads with no
  unbound reads; the `$EA9C` writer rows had ordered value candidates. The
  main-RAM consumer trace hit its independent sample limit, and three bytes
  differ from the latest observed writer in the broader fetch comparison.
- Next, identify the caller and ownership of the candidate PCs and follow a
  source-authenticated transfer to a game-owned poll and visible gameplay
  state. Do not infer gameplay parity from the BIOS poll or loader bytes. See
  `docs/source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md`.

## Continue from the v17 instruction-start snapshot check

The v17 source-join verifier now requires explicit shared-sequence provenance
and immediate source-read/CD-RAM-write adjacency; its 11 authentic JP bytes
match the latest observed values at two instruction-start snapshots. This does
not show the actual opcode bus fetch, complete loader provenance, or a game
handoff. Continue tracing from the System Card/bootstrap boundary until an
authenticated transfer reaches game-owned code and input polling, then compare
that route against native Firestaff. Preserve this evidence boundary in
`docs/source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md`.

## 2026-12-16 — remaining live scene integration

- Connect the stage initializer to the source-owned count and direction
  producers and resolve the remaining stage arrays.
- The initial JP object chain now joins the bounded selector. Resolve
  runtime object mutations and the state-dependent selector paths, then
  connect geometry to rendering.
- Bind the stage seed and binary arithmetic state to the two source
  stage-word writes, and establish the remaining stage array producers.

## 2026-12-16 — live boot scene scheduling

- The first cold JP gate runs inside $4190 before the timer clear.
  The bounded initializer preserves this phase and updates the live RNG.
  A bounded scheduler retains the nested allocator owner. Connect the
  gate and draw to the native runtime with source-owned IRQ delivery.
- Connect the bounded boot scene adapter to source-owned gate samples and
  display state. Resolve subsequent stage and object mutations before
  claiming complete native gameplay.
- Bind the bitmap chain's fixed source call sites to the live VDC and
  establish scene dispatch ownership. The draw-gate helper requires the
  source entry and caller-owned interrupt and register state.
- Determine the consumers of non-stage decoded messages and the remaining
  stage metadata before using those records in scene rendering.
- Bind the verified bitmap call sites and clock to their actual live scene
  selectors and interrupt delivery. Fixed screen blits do not establish the
  first-person world selector or host timing.
- Connect accepted IRQ delivery and DMA progression to the source-owned
  display projection before scheduling live native frame publication.
- Establish live $C2DC message selection and glyph rendering before using
  the bounded message layout in native presentation.
- Connect the sprite IRQ callback and joypad source boundaries to live
  state, including the external calls and reset path.
- Resolve the source work following the first object-slot stores and
  connect the live orientation and cursor producers.
- Resolve the JP BIOS glyph provider and live message surface selection.
- Connect the bounded input dispatch, idle and direction continuations to
  live scene state and the actual drawing consumer. Resolve mutable bank
  ownership and subsequent movement before claiming gameplay parity.
- Schedule the cold presentation bridge from source-owned host timing and
  IRQ delivery. A stable display boundary is currently supplied by tests.

## 2026-12-16 — live scene continuation ownership

- The bounded descriptor selector and post-call party stores now accept
  explicit live bank and register state. Connect the actual $502F trigger,
  external calls and $C2AF copy before updating gameplay pose.
- The post-search idle route now preserves the source restart or return.
  Connect the caller's continuation and live movement ownership.
- CPU IRQ priority can be projected from explicit boundary snapshots.
  Instruction timing and delayed mask ownership remain unbound.

- The first five $A097 camera returns now preserve the source store order.
  Bind the live world tile reader and resolve the $A0EE continuation before
  using the result for live display.

## 2026-12-17 — remaining native scene ownership

- The $C529 source callback is connected to the scene object renderer.
  Establish the live $C529 register and mapping owner during scene dispatch.
- Resolve live $C761 visibility and subsequent scene dispatch before
  applying a standing-teleporter refresh. The $DC09 eligibility result alone
  does not establish a teleport.
- Bind the scene and scan-clock publication to the native runtime's actual
  IRQ, mutable bank state and display timing. Verify keyboard and mouse
  through a playable native frame sequence.

## 2026-12-17 — connect source continuations to native execution

- Route live ground triples through the bounded handler and lookup bridge.
  Keep unsupported branches explicit and verify source mutations between calls.
- Establish the live CPU, IRQ, mapped RAM and device timing owner before
  scheduling cold scanout in M11. The source projections require caller-owned
  state and do not yet establish a playable scene loop.
- Replace remaining controlled cold-entry inputs with their live script and
  save-memory producers, and verify movement and mouse input over native frames.

## 2026-12-17 — native debug launch evidence

- The rebuilt application passed the JP original-media
  `--debug --boot-probe --expect-runtime` launch with
  `enter,enter,action`. Its debug event stream still reported
  `native-vdc-frame-ready=0` and a non-authoritative compatibility tick.
  A second scripted run with forward and turn inputs reached party
  (3,2,0) through the compatibility route, with runtime tick 2.
  That receipt does not establish a native VDC frame or source input parity.
  Bind the live scene RAM, CD bank loading and IRQ scheduler before
  claiming native frame or movement parity.

## 2026-12-17 — direction continuation ownership

- The bounded $D312 bridge now carries live pad, sprite, zero-page and
  direction shadows through the source-backed search and turn continuations.
  External calls supply their returned CPU flags and publish their writes.
- The opt-in direction flow now suspends $D2F9 through the bridge and
  resumes with the current mapped page. Implement the remaining external
  calls against live RAM and establish their actual gameplay ownership.
  Bridge tests use controlled RAM with authenticated regional source media.
- The boot profile retains the verified cold CD banks $84–$87 for both
  regions. Copy these into live storage before applying writes. Bank
  mapping, the preceding transfer and frame timing remain unbound.

## 2026-12-17 — native startup and audio ownership

- The bounded startup sequence reaches the restored caller after both
  VBlank waits. Supply a live mapped machine, instruction timing and IRQ
  delivery before invoking it from the native host runtime.
- The cold RAM adapter supports partial initialization and subsequent
  writes. Connect source-owned CD transfers and intervening writes to
  the same memory owner before using it as a live scene.
- Bind AD_PLAY, AD_STOP and AD_STAT to a shared timed ADPCM device and
  the host mixer. Source request decoding alone does not establish
  playback or BIOS status behavior.
- Verify native VDC publication and keyboard and mouse interaction
  through playable frames with `--debug`. The compatibility input tests
  do not establish the native frame handoff.

- The boot profile now retains the authenticated startup source. Provide
  the live machine and IRQ scheduler before invoking the sequence.
- Connect authenticated ADPCM transfers and the bounded decoder to
  verified hardware timing, System Card status and the host mixer.
  The media handle owns its immutable copy until it is closed.

- Connect the mapped bus, timed startup and IRQ entry to a persistent native
  host owner. Execute the System Card handler and return through live state.
  Schedule ADPCM on the same host clock and connect command dispatch.
- Apply the retained bootstrap at the actual CD transfer completion boundary.
  Do not treat later scene bank receipts as a simultaneous startup snapshot.
- Connect cold-host instruction cycles to the live VDC/IRQ scheduler and
  implement native service continuations at the three external boundaries.
  The bounded host currently reports base cycles without bus subcycles.
- Finish the normal IRQ1 system-work path and route audio commands and
  hardware status reads to the ADPCM device on the same host clock.
- Connect the master clock's line callbacks to VDC scan events and the
  cold host's instruction-cycle callback. Subline IRQ timing and CPU
  stalls still require a live scheduling owner.
- Connect line-clock advancement to the cold host while preserving any
  unconsumed master ticks across frame boundaries. Route audio through
  the same elapsed master clock.
- Complete native services for nonempty backup RAM and the pending video
  initialization call. The bounded empty-directory service requires a
  caller-owned status source and clock speed control.
- Bind the stage-two dispatcher to its actual IPL handoff. The normal
  startup path now reaches $E009 after a caller-owned BM_READ return.
  The $40FA cold-host entry belongs to the alternate error path.
- Continue the normal $4050 startup path from the live $E009 CD_READ request.
  The $40FA cold-host entry belongs to the alternate nonzero BM_READ path.
  Preserve the caller's live mapping and device state at each handoff.

## 2026-12-17 — establish live reset ownership

The reset splash transfers private System Card data to VRAM. Its
unobservability before the game clear remains unproven, including during
interrupts. Establish a source-backed, BIOS-independent path to the live
$4002 handoff. The offline splash verifier checks the source only.

## 2026-12-17 — finish timed startup services

The startup backup RAM read prefix, masked body and VBlank wait execute
with live clocks. Complete the write path and subsequent loaded calls,
then establish the live reset handoff and playable frontend.

## 2026-12-17 — continue loaded startup

The direct bridge reaches $804A after the live VBlank wait. Execute the next
startup call and connect the live scene owners. Native gameplay remains unbound.

## 2026-12-17 — connect live scene scheduling

Connect the $A000 and camera owners to the timed scene scheduler, preserving
IRQ boundaries and live bus state. Verify the complete path from direct startup.

## 2026-12-17 — continue timed scene

Extend timed scheduling through the $A000 and camera owners, then verify the
complete native path from startup.

## 2026-12-17 — tile lookup

Execute the tile lookup callees and connect the gate to timed scene execution.

Continue the loaded startup at $800C through $8243.

Continue loaded startup at $800F through $81D4.

Continue the source far-call dispatch at $A1D1. The timed scene test uses
controlled tile pointers; verify the complete scene against live loaded state.

Continue the loaded $E006 service from its live call frame.

Continue the loaded $E900 CD_GET_DIR command through its real return to $81E3.
Complete live scene rendering and verify the full native boot and gameplay
path with original media. US boot and CD-DA integration require the original
US disc layout on the test host.

## 2026-12-17 — remaining tile loop

Execute the $C525 tile loop and connect the complete render path to native boot.
Verify the resulting gameplay with original media and live input.

## 2026-12-17 — remaining startup and row continuation

Continue startup at $8018 and the scene after the $C52E row return.
Enable the complete scene chain in the boot bridge once its remaining
boundaries are implemented and verified with original media.

Continue the scene subentry after $A01B and connect the regional far-call
sequence to the remaining scene routines.

Connect the $A01B body and its banked wrapper return to timed scene execution.

Continue the loaded startup at $801B and connect the scene wrapper's camera,
tile and dynamic calls to their live timed owners.

Continue the startup after $8021, including the Arcade Card probe.
Connect the tile helper's next call and remaining wrapper continuations.

Continue the scene reference after its live lookup call.

Continue the loaded startup bank helper after the setup handoff.

Continue the scene reference mapper and remaining trampoline boundaries.

Continue loaded startup after $8321.

Connect the reset splash loop to timed IRQ handling and the tile gate to
the timed scene scheduler. Complete the native frontend and gameplay path.

Continue the tile-family dispatch and the $C950 firmware UI table projection.

Continue the timed projection after the divide return and verify the
remaining tile-family dispatch against the original code.

Continue the nested loaded-item iteration after its source dispatch.

Continue the cold source at $E11B and the loaded VDC address service.

Continue the cold two-sector read at $E1A1 and its live completion.

Continue the cold source validation at $E1A4 and the live $2B26 entry.

Continue CD_PAUSE after the $DD subchannel request using authenticated
subchannel data and the source command timing. Verify regional availability.

Continue the live startup from $424B and verify the full path to playable
native gameplay with original JP and US media and keyboard and mouse input.

Bind authenticated subchannel data and device timing to CD_PAUSE, then
continue its $EFDF status handling and error recovery. Verify native routing.

Continue the initializer's $CD73 far call through its inline trampoline.

Complete CD_PAUSE status handling after $EFDF and verify the full live command
path. No authenticated Japanese subchannel image has been located.

Continue native startup from $4250 and verify playable gameplay with original
media and keyboard and mouse. Implement CD_PAUSE error recovery at $EFB9/$EFE6.

## Current native boundaries

Verify the remaining REQUEST SENSE callers and CD error paths against the reference.
The CD_PAUSE recovery path now routes the timed response and status exchange.

Verify original JP/US ZIP launches through playable native gameplay with
keyboard and mouse input. Japanese physical subchannel data remains unavailable.
The native drive derives protocol Q from the pinned CUE.

Continue native startup at the $42F2 stage-parameter call. Verify the remaining native gameplay transitions and IRQ scene execution.

Verify native JP/US gameplay after the CD and startup handoffs. The Japanese
drive Q model has no physical SUB or SBI data to validate against.

Continue the live $42F8 handoff after the regional palette upload. Verify dungeon rendering and keyboard and mouse play on original JP
and US media. Use the native debug snapshot to inspect remaining stops.

Continue the live $42FB stage dispatch and verify the resulting scene and
keyboard and mouse interaction on original JP and US media.
## 2026-12-18 — continue the regional scene dispatch

The held-Run path reaches JP $5800 and US $5786 on original media. Continue
the live regional loop and the next idle-bank $E009 return. Verify dungeon scanout
and keyboard and mouse interaction before declaring native play complete.
## 2026-12-18 — continue the regional service and idle dispatch

Continue the held-Run service after JP $5419 and US $539F and the idle
$49AB dispatch. Verify dungeon scanout and keyboard and mouse interaction
on original media.

## 2026-12-18 — continue after record comparisons and CD_PLAY

Continue after JP $50DF / US $50B3 and the idle $40F5 return.
Resolve device timing and verify native dungeon scanout and interactive play.

## 2026-12-18 — continue after the regional pointer tests

Continue from JP $505A / US $5050. Resolve device timing and verify
native dungeon scanout and interactive play.

## 2026-12-18 — verify subline scanout ordering

The matched US CPU trace is within three cycles at $5302. Frame-end
SAT and VCE agree, while scanout still differs in a tile-local region.
Measure per-line write and draw ordering before changing VDC scheduling.

## 2026-12-18 — continue the regional glyph service

Implement the source-bound JP $E060 and US $5DD5 continuations, including
the live coordinate and font table branches. Verify dungeon scanout and
interactive play on original media.

## 2026-12-18 — continue regional glyph rendering

Continue the JP path after $52FF and the US caller after $52C8.
Verify the resulting scanout and interactive play
with original media. The per-line scanout difference remains unresolved.

## 2026-12-18 — continue glyph geometry

Continue after JP $533E / US $52FD, including the row output and
caller return. Verify native dungeon scanout and interactive play.

## 2026-12-18 — continue record pointer restoration

Continue from JP $527D / US $523F through the caller and subsequent
record processing. Verify native dungeon scanout and interactive play.

## 2026-12-18 — continue after the VDC callback

Continue from JP $5251 / US $50D2 through the next record iteration.
Verify native dungeon scanout and interactive play with original media.

## 2026-12-18 — continue the restored record caller

Continue from JP $505D / US $5053 and verify native dungeon scanout
and interactive play against original media.

## 2026-12-18 — continue beyond the alternate JP glyph

Verify subsequent record processing after the native JP $F1C8 return and
compare dungeon scanout and interactive play against original media.

## 2026-12-18 — continue the selected-record caller

Trace the next regional record selection after JP $575E / US $56E7 and
verify native dungeon scanout and interactive keyboard and mouse play.

## 2026-12-18 — verify the live scene after the item callback

Continue the live scene path and verify native dungeon scanout and
interactive keyboard and mouse play against original media. The optional
world probe still needs a bank-qualified movement and no-input comparison.
At native frame 4430, the JP control and II+up runs reported no coordinate
changes or sampled world-route boundaries. The native and reference frame
origins and physical-pad consumption still need to be aligned.

## 2026-12-18 — continue the backup-memory dispatcher

Continue after JP $755F / US $755D through the source VBlank wait and
pad read. Verify the resulting native path through dungeon scanout and
keyboard and mouse movement against the original media.

The repeated backup-panel polls reach JP $7C80 / US $7C7E in the
paired live probe. The populated-directory transaction now returns to the
stage. Continue toward dungeon scanout and verify keyboard and mouse movement
against the original media.

The scripted native input probe reaches the selected-list command check.
Continue the source path after JP $5AF4 / US $5A72 and compare the actual
pad reads and scanout with the reference at corresponding guest events.

The paired scripted native probe reaches $5AF6 / $5A74 after the
selected-list scan. The test observes the requested pad nibbles near the
reference input events, but the native probe stops before dungeon movement.
The recorded reference and native frame clocks still need alignment by guest
events and scanout.

The completed panel transaction reaches the next System Card transfer at
$E033 in the stage caller. Extend the source-owned transfer for this
mapping and return frame, then continue toward dungeon scanout and
interactive movement. The selected-list scripted path reaches JP $5B44 /
US $5AC2 before its next unsupported call.

The stage stream now reaches $35F6 through the RAM dispatcher. Continue
from this source target and verify native dungeon scanout and interactive
movement with original media.

## 2026-12-18 — continue after the stage record read

The paired native stage-record probe returns to $3142 after AD_READ.
Continue through the remaining source caller and verify dungeon scanout and
keyboard and mouse movement against the original media. Other AD_READ
destinations remain unsupported.
# 2026-12-18 — continue after the stage initializer

Continue the live stage path after $49B4 and verify the remaining
caller handoffs. The empty-list path branches from $34EA to
$3516. Verify the remaining initializer paths, live dungeon scanout, and keyboard and mouse
movement against the original editions.

## 2026-12-18 — continue the panel input handoff

Continue the native path after $6DBA on both editions. Verify the following
input dispatch, dungeon scanout and interactive keyboard and mouse play
against original media.

## 2026-12-18 — continue beyond the panel directory

The ordered original ZIP replay reaches $48AE after the panel return and
VBlank wait. Continue the following System Card transfer and verify native
dungeon scanout and interactive keyboard and mouse play against original media.

## 2026-12-18 — resume the direction caller

Continue the source caller at $4720 JP and $4726 US after the native direction
RTS. Verify the startup path reaches the dungeon and exercise keyboard and
mouse movement through the real frontend with original media.

## 2026-12-18 — continue after the stage bank swap

The paired original ZIP replay reaches $3583 with the live bank shadows and
return frame. Continue the source caller and verify dungeon scanout and
interactive movement with original media.

## 2026-12-18 — continue stage and input queue ownership

Continue the stage caller after $355B and the pending-input queue at $CC80.
Verify live dungeon entry, scanout and interactive keyboard and mouse play
with original media.

Continue the pending-input queue bodies at $CC8C and $CC9E when selected.
The original live frontend still needs a verified dungeon handoff.

## 2026-12-18 — continue the mapped stage transfer

Continue the source-owned stage path after $355E and verify dungeon scanout
and interactive keyboard and mouse play with original media.

Continue after the mapped return at $3142 and verify native dungeon scanout and
interactive play with original media.

## 2026-12-18 — connect direction command successors

Connect the $D3B0 callee and far trampoline to the source-qualified command
instructions. Verify a native cold-start path and compare movement and
no-input runs against the original game.

## 2026-12-18 — continue after the direct-pad wait

Continue the source-owned path after JP $755C / US $755A and verify
native dungeon entry and interactive keyboard and mouse movement.

## 2026-12-18 — continue the command transfer return

Connect the $CD8F and $C23F successors and the $5332/$5337 callee to
source-owned gameplay. Verify the $CD87 mapping and movement from a native
cold start against the original game.

## 2026-12-18 — continue the world graphics call

Continue after the world-choice saved-pointer restoration and verify the native
dungeon view and movement from keyboard and mouse.

## 2026-12-18 — continue the cold main initializer

Trace the remaining main-gate calls and far-call continuations from a native
cold start through dungeon scanout and interactive movement.

Continue the outline drawing bodies and the $59A3/$59A5 indirect destination.
Trace the $C7BF/$C804 far returns and $C852 scene dispatch.
Verify their actual cold-start reachability and native dungeon scanout.

## 2026-12-19 — continue visibility and presentation

Connect the non-sentinel $C79F continuation, $C7D4 scene dispatch and
$BA4A/$BACD outline call. Verify native dungeon entry and keyboard and mouse
movement from a cold start against the original media.

Supply authenticated US CloneCD metadata for record-path and idle tests.
Use the authentic JP archive or original CUE and tracks for CDDA and
subchannel timing. The legacy projected CUE has different track positions.
Continue the remaining external drawing targets and verify cold dungeon
entry and interactive keyboard and mouse movement.

The latest strict JP cold replay passes the CD subchannel and fade sequence
and reaches the indirect target $61C4 at frame 3160. Trace its source
ownership and continue the live replay through dungeon entry. Verify the
world pointer drag against the live native frontend after that handoff.

The synced strict JP and US replays reach $E900 at frames 3160 and 2920
respectively after CD_SEEK setup.
Connect the transport continuation and verify cold dungeon entry and live
keyboard and pointer movement. Earlier $4029 stops used a stale executable.

Both live regions reach $402F after the CD_SEEK status tail. Continue
the bank-$80 reset sequence and verify native dungeon interaction. The
source-owned nested REQUEST SENSE path still stops at $E221 classification.

The strict JP replay reaches the first $E0D8 call at frame 3163 after the
bank-$80 reset prefix. Connect the System Card dispatch and continue to
the second call before verifying native dungeon interaction.

The native startup $10/$01 System Card paths now return to the bank-$80
caller. Strict JP/US replays reach $4B2D. Continue after the source delay
and verify the subsequent startup calls. Native dungeon entry, interactive
movement and save/reload still require end-to-end verification.

## 2026-12-19 — continue the stage-three descriptors

The strict original JP and US runs reach the BAT gateway at $41A7 after
stage-three CD reads, VDC setup, VBlank waits, the regional timer seed and
scene workspace initialization. Connect the far-call wrapper and BAT
upload, then continue the scene startup. Native dungeon entry, keyboard
and mouse movement, and save/reload still need end-to-end verification.


## 2026-12-19 — BAT and scene-table startup

The native bridge now routes the $41A7 BAT gateway, its timed source
instructions and VBlank waits, the $41DE/$41E1 clear-table gateway and the
$4159 scene-table gateway. Focused JP/US original-data tests cover the
wrapper, transfer timing and nested stack frames. The live replay exposed
an IRQ1 callback at $42BC/$42BF during the BAT wait. The bridge now borrows
the existing timed game IRQ owner for that callback and validates the
restored CPU and bank mappings before resuming startup.

The strict JP and US runs now reach $4163 after both scene buffer waits
and the $4505/$450B mapper. The live mapper changes MPR6 to $69, which
the next startup owner must retain.

The $4167 far-call owner accepts the startup descriptor and returns through
the live inline record. Strict JP/US runs reach $416E. The bridge preserves
the resulting MPR3=$69 and MPR4=$6A mappings and isolates the suspended
foreground owner's service flag. Original-track tests cover the $416E
continuation, $4172 mapper, $4175 outline and $418A initializer.
Verify the integrated cold replay through the remaining scene startup and
interrupts during the borrowed scene owner.
Dungeon entry, keyboard and mouse movement, and game-driven save/reload
remain pending end-to-end verification.

## 2026-12-19 — startup scene calculations

The strict original JP and US runs reach the far-return wrapper at
$4622/$4628 after $D55F and the nested $5D97/$DDB3 call. The regional
record output loops at $DABB/$DBF6 execute during cold startup. Focused
original-data tests cover bounds, digit accumulation, index calculation,
object geometry, sprite target preparation and the startup trampolines.
The live second-call stack has its own checked frame.

Continue the scene calls through dungeon entry. Verify keyboard and
mouse movement and game-driven save/reload.

## 2026-12-19 — cold-start continuation

The focused original-track suite passes 57 tests. The strict JP and US
cold replays reach bank $6A:$D663/$D676 before any world movement. Continue
that target and the remaining scene startup, then verify keyboard and mouse
movement and game-driven save/reload.

## 2026-12-19 — continue the object startup

The strict JP and US cold replays now reach $D3FF in bank $6C after
the $CF57 call. The bridge still needs to route the rest of the object
geometry instructions. Continue to dungeon entry and verify live keyboard
and mouse movement and game-driven save/reload.

## 2026-12-19 — continue the scene reference branch

Strict original JP/US replays reach $CC95/$CCA8 with MPR6=$6A and
the saved $69 caller frame. Continue the $5179/$517E call and its
following scene path. Dungeon entry, live keyboard and mouse movement,
and game-driven save/reload remain unverified.

## 2026-12-19 — continue the equal-type reference path

Strict JP/US original replays reach $CC55/$CC68. Continue the
equal-type branch and subsequent scene startup. Verify dungeon entry,
live keyboard and mouse movement, and game-driven save/reload.

## 2026-12-19 — continue the selected scene entry

Strict JP/US original replays reach $CCB7/$CCCA with bank $6B mapped
in slot 3. Continue the selected entry and verify native dungeon entry,
live keyboard and mouse movement, and game-driven save/reload.

## 2026-12-19 — continue the selected gateway

Strict original replays reach $453A/$4540 after slot selection and
occupancy recheck. Continue the inline-bank gateway and verify dungeon
entry, live keyboard and mouse movement, and game-driven save/reload.

## 2026-12-19 — continue the selected object scene

Strict original replays reach $D81B/$D82E after the inline-bank
gateway and the selected slot stores. Continue the $D663/$D676 call
and verify dungeon entry, live keyboard and mouse movement, and
game-driven save/reload.

## 2026-12-19 — continue the selected object arithmetic

Strict original JP/US replays reach $5D9D/$5D9F from the selected
$D663/$D676 routine. Continue the nested far call and subsequent scene
initialization. Verify native dungeon entry, live keyboard and mouse
movement, and game-driven save/reload.

## 2026-12-19 — continue the selected direction reader

Strict original JP/US replays reach $51C5/$51CA from the selected
$54AB/$54AD direction routine. Continue the reader and remaining scene
initialization. Verify native dungeon entry, live keyboard and mouse
movement, and game-driven save/reload.

## 2026-12-19 — resume the selected far return

Strict original JP/US replays reach $5DA2/$5DA4 after the selected
direction lookup and MPR4 mapping. Continue the far return and scene
initialization. Verify native dungeon entry, live keyboard and mouse
movement, and game-driven save/reload.

## 2026-12-19 — continue the selected reference call

Strict original JP/US replays reach $5148/$514D after the selected scene
far call. Continue the reference builder and its return, then verify native dungeon entry,
live keyboard and mouse movement, and game-driven save and reload.

## 2026-12-19 — validate the JP file-manager write layout

The bounded System Card write accepts the source-observed JP $0193-byte
payload for an existing DMS-SG.001 $01A9 record. Verify the $01A3 record
creation and reload consumers, and bind the actual file-manager overlay
and caller before claiming game-driven save and reload.

Strict original JP/US replays now reach the recursive $5142/$5147 builder
after the alternate lookup. Continue the recursive builder with its
original caller frame.

## 2026-12-19 — continue the gateway return

Strict original JP/US replays reach $CC9A/$CCAD after the selected scene
tail. Continue the gateway return and subsequent scene initialization.
Verify native dungeon entry, live keyboard and mouse movement, and
game-driven save and reload. The original recruitment capture does not
establish a progressed backup save.

Strict JP/US replays now reach $CD3F/$CD52 through the selected gateway.
Continue the callee and its selected return frame. The System Card tests
cover JP-sized creation and prefix readback with authentic payloads.
Bind the live game file-manager caller and verify a progressed save and
reload.

## 2026-12-19 — continue after the selected index return

Strict original replays reach $CDA1/$CDB4 after the neighbor index
returns. Continue the caller and scene initialization. The natural motion
receipt establishes same-frame input compatibility for one position copy;
the exact guest branch, native dungeon play and game-driven save and
reload still require verification.

## 2026-12-19 — continue the selected slot call

Strict original JP/US replays reach $5D8B/$5D8D after the reference
index and slot loop. Continue the selected child gateway and its return,
then verify native dungeon entry, live movement and a game-driven save
and reload.

## 2026-12-19 — continue the selected slot target

Strict original JP/US replays reach $6E:$CA9A through the selected
$5D8B/$5D8D wrapper. Adapt the target body to its selected caller frame.
Native dungeon play and a progressed save and reload remain open.

Strict original JP/US replays reach $CAA2 in the selected slot target.
Continue its branches and callees with the selected caller frame.


## 2026-12-19 — continue after the selected tile builder

Strict original JP and US replays reach $CACA. Continue the selected
slot after the builder returns, then verify native dungeon entry,
keyboard and mouse movement, and a game-driven save and reload.


## 2026-12-19 — continue the ground lookup caller

Strict original JP and US replays reach $4FC2/$4FC7 from $CACA. Bind
the existing ground lookup owner to this caller and verify the return.
Native dungeon play and game-driven save and reload remain open.


## 2026-12-19 — continue the selected mapper

Strict original JP and US replays reach $CAE1 after the selected square
call. Continue the mapper and slot loop, then verify native dungeon
entry, live controls and a game-driven save and reload.


## 2026-12-19 — continue selected comparisons

Strict original JP and US replays reach $CAE6 after the mapper.
Continue the selected comparisons and subsequent square call. Native
dungeon play and a game-driven save and reload remain unverified.


## 2026-12-19 — continue the selected comparison loop

Strict original JP and US replays reach $CBAA. Continue the mismatch
loop and matching square call, then verify native dungeon play and
game-driven save and reload.

## 2026-12-19 — continue the selected slot tail

Strict original JP and US replays reach $CBE1 after the second tile
lookup and the comparison loop. Continue the matching and mismatching
slot paths and their projector handoffs. Native dungeon entry, live
keyboard and mouse movement, and game-driven save and reload remain open.

## 2026-12-19 — continue the regional slot return

Strict original JP and US replays reach $CBCB and $CBDE respectively in
bank $6A. Continue the selected scene tail and its next source-bound call.
Interactive dungeon entry, live controls and a game-driven save and reload
remain unverified.

## 2026-12-19 — continue file-manager slot selection

The source-bound empty-slot wait and full directory write have focused
original-media coverage. Continue the cursor movement and selection
handoffs. Verify a game-driven save, reload and native dungeon controls.

## 2026-12-19 — continue the selected far call

Strict original JP and US replays reach $CE02/$CE15 after the selected
slot type and pointer paths. Continue the $45DD/$45E3 far-call wrapper
and its inline descriptor. Verify native dungeon entry, live keyboard
and mouse movement, and a game-driven save and reload.

## 2026-12-19 — continue the selected child

Strict original JP and US replays reach $CF02 with the selected far-call
frame. Adapt the child and nested returns to that frame. Native dungeon
play, live controls and a game-driven save and reload remain unverified.

## Continue the live selected child

Strict JP and US cold replays still stop at $CF02. Resolve the live frame
or code admission failure, then continue the source-owned startup path.
Verify native dungeon entry, live keyboard and mouse controls, and a
game-driven save and reload.

## Continue the selected far return

Strict original JP and US replays reach $CE07 and $CE1A respectively.
Continue the $45DD/$45E3 far call and its inline descriptor. Verify native
dungeon entry, live controls, and a game-driven save and reload.

## Continue the selected $C7C6/$C7D4 path

Verify the new far continuation in strict original replays, then continue
the next source-owned branch. Native dungeon controls and game-driven save
and reload remain unverified.

## Connect the resident save serializer

The authenticated $DE69/$DEF8 backup transport has focused coverage.
Connect its live $DE21 caller and verify a game-driven save and reload.

## Continue the resident serializer

The $DE21..$DEF8 source owner has focused capture-backed coverage. Continue
$DEFB and establish the live gameplay call and save/reload path.

## Continue the selected bitmap caller

The regional pixel output, clipping loop and inline return have focused
original-media coverage. Continue the direct $4933/$4939 call and its inline
helper, then verify the strict JP and US replay boundaries. Reach a playable
dungeon through the native frontend and verify keyboard and mouse movement,
interactive saving and reloading.

## Continue the selected sprite caller

The selected scene outline returns to $494B/$4951. Continue the following
mapper change and sprite call through their source-owned descriptor path,
then establish the native dungeon input and game-driven save and reload.

## Continue selected sprite and command returns

Complete the selected sprite's post-clip return to the C7 caller and continue
from that caller. The command tile lookup returns to $C242, whose continuation
still needs source-backed execution. Verify the complete path with live native
controls and a game-driven save and reload.

The command continuation now reaches $C258 or the $C332/$C446 branches.
Continue their source-owned callees and verify a live dungeon movement.
The selected row setup stops at $48A8/$48AE pending its callee.

Continue the selected $C7EA/$C7F8 caller after its sprite return. The row
setup reaches the mapped $B920/$B9A3 callee. Both paths still need a native
runtime handoff and a playable dungeon verification.

Continue the bitmap body after $B927/$B9AA for the row and selected C7
frames. Continue the selected ground return at $C746/$C754 and the command
after the $45DD/$45E3 far entry and the $C4DC/$C6FC branches.
Strict native replays still stop before live dungeon movement.

Verify populated JP save records and a game-driven save and reload after
the native frontend reaches a playable dungeon.

Continue the selected $5D97/$5D99 far entry and its $DDB3 callee.
Native live movement and a game-driven save and reload remain unverified.

Connect the selected ground $DDB3 and command $DAC3/$D07F callees to
their native owners, including nested calls and returns. Static scanout
coverage does not establish live movement or a game-driven save and reload.

The selected ground wrapper now returns through its timed copy and reaches
$C7DD/$C7EB and returns through the inline gateway to $C811/$C81F.
Continue the ground callee at $C81E/$C82C.
The timed scene resumes after the first command and the Japanese second
command. The second command executes its table and coordinate loops,
the $CE24 far gateway and the tile-builder caller through the transfer at
$D049. Continue $D050 and the US $C474 target at $D0B0.

An isolated original-game run shows movement through coordinate writes.
The original saves automatically on stage completion. A populated record
and native game-driven save and reload remain unverified.

The command drawing path now reaches the interior tile-builder entry after
the $CE24 inline gateway and clocked $CE51 transfer. Continue the interior
builder and its return, and the ground caller after its $C81E/$C82C inline
gateway. Native dungeon movement and game-driven save and reload still need
end-to-end verification.

The command's interior tile builder now returns to $CE68. Continue the
source-backed drawing loop from there. The US $D0B0 command reaches the
next external call at $D0D7 or $D10C. Continue those callees and the
ground caller after $C822/$C830. The strict replay still stops before
live dungeon movement.

The $CE68 marker loop now reaches its exhausted return or the $CEBF,
$CC87 and next-builder handoffs. Continue those source-owned paths and
verify the complete native route into live dungeon movement.

The selected $CC87 helper and its return now reach $CC94 or $5026/$502B.
Continue the source-owned branches and the ground caller after $C822/$C830.

The selected ground caller now executes through $C845/$C853 and calls
the $5E3A/$5E60 wrapper with its distinct stack frame. Continue that
wrapper and verify the live native dungeon and game-driven save and reload.

Continue the source-owned ground wrapper and its subsequent callers. The US
third-command positive path and nested drawing return are bounded and
differentially tested. Strict replay still has no native position changes.

Continue the nested glyph at JP $A2B6/$A190 and US $A1D3. Continue the
regional far targets after JP $B9A1/$B985 and US $DAA3. The selected-slot bitmap also needs its distinct
post-transfer caller. Continue the US collision body after its bounded
$D132..$D198 instructions. Verify native movement and game-driven save and
reload after reaching the live dungeon.

Continue the JP compact glyph tile helper at $A357 and the US glyph
caller after the second VDC pass returns to $DAA3. Continue the first US
tile helper at $A1F7. Verify native movement and game-driven save and reload
through the complete startup path.

Continue the JP tile caller after $A3FA and the glyph normalization after
$A19A. Continue the US caller at the $A1BA/$A332 handoffs. Verify both
regions through live dungeon movement and game-driven save and reload.

Continue the JP glyph copy/shift path at $A209 and the JP tile caller
handoffs at $A33E/$A4AB. Continue the US caller at $A1BA. Verify the
complete native startup and dungeon movement.

Continue the selected second glyph nested call and the loaded startup
after $8018. Verify the complete native dungeon, input, and game-driven
save and reload in both regions.

Continue the selected glyph dispatch and the live $801E VBlank wait.
Strict replay still stops at the regional ground branch without a
position change.

Continue the composed $383E startup call and the far gateway return.
The strict replay still requires live movement and a game-driven
persistent save and reload.

Continue the selected direct mapper far call with its live stack frame.

Continue from the selected glyph return and the indexed startup stream.
Verify native dungeon movement and game-driven persistent save and reload.

Continue the selected caller after $CE19/$CE2C and the indexed startup
scanner after the $6138 handler. Native movement and persistent in-game
save and reload still need end-to-end verification.

Continue the selected far gateway and empty-slot follow-on. Verify
interactive native movement and a game-driven persistent save and reload.

Continue the bank-$80 $4BE7 routine and the selected slot caller after
its clocked copy. Native movement and persistent in-game save and reload
remain unverified.

Continue the $49FB startup handler and the selected far wrapper at
$5DEF/$5DFB. Verify interactive native dungeon movement and game-driven
persistent save and reload.

Continue the direct startup after the pad read and the selected
surface caller after $5E0F/$5E1B. Verify interactive dungeon movement
and game-driven persistent save and reload from a cold launch.

Continue the clocked $343F transfer and the selected nested glyph and
far handoffs. Run strict movement replay and verify game-driven
persistent save and reload from a cold launch.

Continue the selected $45DD/$45E3 nested far gateway and the strict
replay's next JP and US boundaries. Verify native movement and persistent
game-driven save and reload.

Continue strict replay at JP $BA05 and US $5BA5. Verify the selected
nested $45DD/$45E3 gateway, clocked $343F transfer, native movement
and game-driven persistent save and reload.

Continue the direct $4CA0/$4CA3 handoff and strict replay after JP
$BA05 and US $5BA5. Verify native movement and persistent in-game
save and reload.

Continue direct startup at $4CA3/$3C59 and the second regional
inline glyph calls at JP $DA40 and US $DA1E.

Continue the JP $B920 and US $4F30 strict replay boundaries. Verify native
dungeon movement and a game-driven persistent save and reload.

Continue strict replay at JP $4EC3 and US $B9AD. Verify interactive native
movement and game-driven persistent save and reload.

Continue strict replay at JP $4EC3 and US $BA08. Verify interactive native
movement and game-driven persistent save and reload from a cold launch.

Continue strict replay at JP $4EFA and US $BA08. Verify interactive native
movement and game-driven persistent save and reload.

Continue strict replay at JP $4EDD and US $4F38. Verify interactive native
movement and game-driven persistent save and reload from a cold launch.

Continue the JP $4EFA and US $B9A3 boundaries. Reverify the corrected JP
BRAM draw prefix before publication. Verify native movement and persistent
game-driven save and reload from a cold launch.

Continue the JP $DB02 and US $4ECF boundaries using region-specific
original bytes and stack frames. Verify native movement and persistent
game-driven save and reload from a cold launch.

Continue the JP $DB02 and US $4F0B source handoffs. Verify interactive
native movement and game-driven persistent save and reload from a cold launch.

Continue the JP $B8DF and US $4F0B boundaries. Verify interactive native
movement and game-driven persistent save and reload from a cold launch.

Continue the JP $B8DF and US $BACD strict boundaries. Verify native
movement and game-driven persistent save and reload from a cold launch.

Continue JP $D1C9 and US $5983 source-owned display handoffs. Verify native
movement and game-driven persistent save and reload from a cold launch.

Continue JP $D0EA and US $5983 source-owned display handoffs. Verify native
movement and game-driven persistent save and reload from a cold launch.

Continue JP $5A74 and US $5983 source-owned display handoffs. Verify native
movement and game-driven persistent save and reload from a cold launch.

Resolve the live JP $5A74 and US $BACD strict replay boundaries. Verify native
movement and game-driven persistent save and reload from a cold launch.

Continue the JP scan body after $D17E and the alternate $D1B7 branch.
Continue the US $DBB6/$DBC6 and JP $B95B startup handoffs using original
regional bytes and live frames. Verify cold native dungeon movement with
keyboard and mouse and the resulting position changes.

Continue the JP $4578 helper return and the alternate scan branches.
Verify the remaining regional startup handoffs and native movement from
a cold launch with keyboard and mouse.

Continue from JP $4622 and the US $D1F2 startup handoff. Verify native
movement and game-driven persistent save and reload from a cold launch
with keyboard and mouse.

Continue from JP $C554 and US $D1F6. Verify native movement and
game-driven save and reload after the remaining source handoffs.

Continue JP from $C559 and the US far call at $D1F6. Verify native
movement and game-driven persistent save and reload from a cold launch.

Continue the JP $C576 call and alternate $C57B/$C593 paths. Capture the
US $D1F6 frame with a region-specific startup input sequence. Verify native
movement and persistent game-driven save and reload from a cold launch.

Continue the JP $C14E clocked copy and its return to $C162. The selected
slot setup now reaches the copy entry using the captured stack.

Continue the JP $C24D slot body with the $C578 outer frame. Capture
and verify its remaining branches and the far return to $5D4F.
The selected path now reaches $C282. Continue that branch and verify
the remaining slot body using the $C578 outer frame.
Continue the $C28A query and its $50F1 subcall with the $C578 outer frame.

Continue the JP $5D4A gateway after the timed copy. Native movement and
game-driven persistent save and reload still require cold-launch verification.

The selected JP slot now follows the $C28A call through the $50F1
predicate and $4FB2 comparison to $50F4 against authentic captured state.
Native dungeon movement and persistent save and reload remain unverified.

The selected JP slot now follows $50FB through its nested mapper and
lookup calls to $50FD against the authentic trace. The US wait continuation
retains its caller through the shared clip finish; strict replay reaches
$C515. Interactive movement and persistent save and reload remain open.

The JP slot now enters $5034 with the authentic return frame. The US wait
path follows the tile entry to $C612 or $C64D. Native movement and persistent
save and reload remain unverified.

The JP slot follows the nested $4FC2 call to $453A. The US wait path
now owns the tile planes, address calculation and VDC kernel through $C71A. Native
movement and persistent save and reload remain unverified.

The selected JP slot now follows the nested predicates to $4FD0 against
authentic captured CPU and RAM state. The US wait continuation routes
source-qualified mapper calls through the VDC kernel to the tile cursor.
Native movement and persistent save and reload remain unverified.

The JP square lookup now follows the nested predicate through $4FF4 against
authentic CPU and RAM captures. The US wait tile sequence retains its
outer frame while the mapper changes MPR5. Native movement and persistent
save and reload remain unverified.

The JP square scan now reaches $5021 against captured CPU and RAM state.
The startup return at $4B1C and the US row callback retain their source
frames. Native movement and persistent save and reload remain unverified.

The JP startup path now owns the $4B8B mapper setup through the $BA4A call.
The US wait return restores the saved MPR5 bank after the row callback.
Native movement and persistent save and reload remain unverified.

The JP bitmap continuation reacquires its owner from the authenticated
$4B1C BSR frame. The US $5B62 path validates its distinct low-bank caller
frame. Native movement and persistent save and reload still require a
complete strict replay and interactive verification.

The JP low-bank bitmap now retains the $4B2C caller through the $BA4A
transfer and rectangle owner. The US $5BE6 lookup retains its $C67F
caller through the shared type routines. Native movement and persistent
save and reload still require end-to-end verification.

The strict JP replay reaches $C313 after the selected pose builder and
pointer return. The US replay reaches the $D156 far handoff after the
regional initializer. Both still have zero observed position changes.
Continue the source-qualified paths and verify interactive movement and
persistent save and reload.

The JP continuation reaches the $C350 handoff and the US continuation
covers the $C72F palette path. Both strict replays still need to reach
interactive movement. The position-commit regression checks all 8,192
captured main-RAM bytes, including stack writes. It does not establish
the preceding collision decision or a playable cold-start session.

The next JP boundary after the second packed reader is $C3AC. The US
continuation now qualifies the $C5B2 gateway to $5039. Strict cold-start
replays must still reach a playable dungeon and demonstrate input-driven
movement and save/reload.

The strict JP replay reaches $C477 and US reaches the $5039 scene-reference
entry. Both report zero position changes. Continue these paths and verify
input-driven movement and persistent save/reload end to end.

## Native cold restore continuation

Integrate the source-qualified save restore gate and bounded copy loops
with the game-driven cold Continue path. Own the remaining copy and caller
continuation, then verify
persistent save and reload in a fresh native session for both regions.
The focused gate test does not demonstrate a playable restored session.

## Loaded restore continuation

The post-bounds far handoff now has a timed source-qualified owner.
Continue the loaded callee beyond the bounded prefix and resolve block
transfers, external waits and the third far call. Verify a cold game-driven
Continue and persistent reload.

## Regional scene continuation

Continue the JP path from the latest strict replay and the US path after
the $DD3F far call. Verify full native dungeon movement and cold save/reload.

## Loaded far callee

Continue the source-qualified loaded gateway after the $4E2C/$4E2F/$4E31
prologue and own its remaining branches and calls.
Verify game-driven cold Continue and persistent reload in a fresh session.

## Loaded gateway and regional scene

Continue the loaded helper after $B8C3/$B946 and the US scene path
after $DC15. Continue the loaded bitmap after $B946/$B9C9. Verify the
complete cold Continue and native movement and
save/reload using original media.

## US visibility continuation

Continue the native caller after the qualified $DC63 frontier.
Verify the enclosing game-driven path with original media and retain the
strict movement and cold-restore checks.

The US visibility continuation reaches $DA0E through $DC63. Continue
the enclosing game-driven path with original media.

Continue the JP native path after the $CD48 row continuation and verify
movement in the strict game-driven replay.

Continue the US $DA1E call reached from the $DBE8 loop.

Continue the JP row path after $CD79 and the loaded restore callee after
the third far dispatch. Verify a fresh native save and game-driven
movement with original media.

Continue the US paths after the $5B99 predicate. Verify the JP tile continuation with strict replay.

Qualify the shifted JP seventh restore block transfer. Verify a fresh native save and game-driven movement.

Continue the US paths after $DA29/$DA6E.

Continue the JP path after the qualified $CB9C return.

Continue the shifted JP restore after $456F and verify native movement.

Continue the US branches after $DA29/$DA6E and the JP mapper continuation.
Verify actual movement with the strict native replay.

Continue the remaining US nested owners after $D6AF.

Continue the shifted JP restore after $456F and verify a fresh native
save. Verify the source-derived $C589 frame in strict replay.

Continue the JP path after the qualified $CBF9 plane guard.

Verify the full native frontend path with reset-owned RAM validity and
continue the remaining game-driven movement and cold restore checks.

Continue the remaining US nested owners at $5D99/$D6AF and the
source-selected far calls. Verify strict game-driven movement.

Continue the US $D6C4 predicate and other nested owners. Verify the
native cold frontend with the live RAM validity tracker.

Resolve the cold $42AB mapped CD RAM read using original-source or
captured evidence. Continue strict native replay without inventing RAM.
The US $D75D/$D78C continuation remains open.

Continue the US $D75D/$D78C follow-up through its separate drawing
and query calls, and verify reachability from a native cold session.

Verify the $CC90 callback from a cold native JP session and continue
the remaining tile cursor paths where the original data permits.

Continue the remaining US pair-query child paths and verify the
draw-follow path from a cold native session.

Verify cold native replay beyond the CD power-on boundary and verify
the JP $CB9C continuation from a game-driven session.

Verify the US $D7A8 transfer from a cold session and continue its
separately owned downstream calls.

Resolve the strict original-ZIP JP $44EE and US $D98A frontiers and
the separate US $5CCE child boundary. Verify cold game-driven movement
and save/reload.

Continue the US $59BB child from the $D98A/$D9A0 path and verify
the original-ZIP replay through game-driven movement.

Continue the US $D9EF transfer after the product helper and verify
the original-ZIP replay through game-driven movement.

Continue the save failure wrapper after wrapper+11, then verify cold
save and reload with original media.

Continue the US $5ABF call after the $D9EF transfer and verify
game-driven movement with the paired native replay.

Continue $CD87 from the source-qualified US $D3C7 branch, then repeat
the paired cold movement verification.

Continue the JP $44EE variant after $CD24 and verify the original-ZIP
cold replay. The US $D3C7 zero branch also needs $CD87.

Continue the JP $CC5F nested return path and verify strict cold replay
through game-driven movement.

Continue the JP $CD51 path after the source-qualified $CC5F return and
verify movement through the full original-ZIP replay.

Continue the JP $CD6E path after the qualified TII source and verify movement through the full original-ZIP replay.

Continue the US actor path from $CD8B and verify movement against the
original ZIP replay.

Continue the US actor path from $CDAB and the alternate $CD97 branch and verify movement against the
original ZIP replay.

Continue the JP row path after the qualified TII and verify the full original ZIP.
Continue the US actor path from $CDAB and verify movement against the
original ZIP replay.

Continue the JP plane path after $CD7C and verify the full original ZIP.
Continue the US actor path from $CDAB and verify movement against the
original ZIP replay.

Own the US $DCDB and $4D70 callees reached by the actor continuation.
Verify the remaining JP and US paths with the original ZIPs.

Continue the JP row path after the $CB9C return and verify the full
original-ZIP replay.

Continue the cold initializer after $D9F6 and verify a fresh
native save reload. Continue the JP row callback from $CC9B.

Continue the JP row path after the $44EE mapper return and verify the full
original-ZIP replay.

Continue the US $D73B and $4501 callees with their original bank and
stack context. Verify the complete movement replay.

Continue the cold initializer after $DA04 and verify a fresh
native save reload. Continue the JP row callback from $CC9B.

Continue the JP callback after $C589 and check both original-ZIP replays.

Continue the cold initializer from the $D9CF far call and verify a fresh
native save reload.

Continue the US $D2CA and $BACD callees using the original bank and
stack context. Verify complete native movement.

Continue the cold $4E31 target after its mapper prefix and verify
native save reload.

Continue the cold $4EA3 target and verify
native save reload.

Continue the cold sprite transfer after $BACD and the JP row after its
mapper return. Verify native movement and save reload.

Continue the cold sprite indirect handoff after $BAD9 and verify native
save reload.

Continue the JP plane transfers for the $3480 row and verify the
original movement replay.

Continue the cold sprite indirect handoff after $B946. Verify native
movement and save reload.

Continue the cold rectangle handoff at $BB42 and the US $BACD
callee. Verify complete native movement and save reload.

Continue the cold extent handoff at $B962 and the US actor path. Verify complete native movement and save reload.

Continue the cold extent handoff after $BB68 and the US actor path. Verify complete native movement and save reload.

Continue the JP row after $CD0A and the cold sprite writer after $BBD7.
Verify a game-driven movement and persistent save and reload.

Continue the cold extent beyond $BBE0 and the US refresh after $5D87.

## Modern hardware verification

Check 4K and 32:9 presentation, pointer mapping and texture limits on
physical displays and GPU backends. Software rendering checks pass.

Continue native replay beyond the JP nested mapper and US slot copy.
Verify game-driven movement and persistent save and reload for both
original regional media sets.
