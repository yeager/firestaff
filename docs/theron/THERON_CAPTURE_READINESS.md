# Theron Capture Readiness

## Native cold-scene evidence, 2026-12-16

The [JP cold scene comparison](../THERON_V1_COLD_SCENE_TRACE.md) checks
3,392 ordered scene writes and complete final VRAM. The
[SAT scan clock](../theron-vdc-scan-clock.md) has a separate authenticated
69-frame timing capture. The [cold scan replay](../source-lock/theron_cold_scan_jp.md)
uses captured RAM and original map data, with bounded non-head splices.
These tests supply source boundaries and do not establish an autonomous
interactive scene. Native JP and US [debug timing probes](../THERON_V1_TIMING_DEBUG.md)
report the host idle tick and explicitly unbound source clocks.


## HuC6280 disassembly tooling

Theron source analysis uses MAME `unidasm` with the `h6280` architecture to
decode authentic Track 02 bytes and runtime instruction windows. This is a
development analysis dependency; Firestaff does not use MAME to run Theron.
On macOS, install the standalone MAME tools with Homebrew:

```sh
brew install rom-tools
```

The installed `unidasm` 0.289 was checked against three source-locked JP
Track 02 windows. Its decoded instruction streams matched the archived MAME
0.285 listings. Whitespace can differ between versions. For example, the
authentic JP bytes at raw offset `0x2c4f03` decode as:

```sh
unidasm .firestaff/data/theron/TQJP02.bin \
  -arch h6280 -basepc 0x5d93 -skip 0x2c4f03 -count 0x48
```

Use the raw-media offsets and entry PCs recorded in each source-lock listing;
decoding from the beginning of the BIN file does not select the same code
window. Treat linear disassembly as byte interpretation only. Control-flow,
bank mapping, and runtime ownership require their separate evidence receipts.

## JP state-only CDDA command probe (run 17, 2026-12-04)

Run 17 autoloaded the previously documented authentic-media first-person JP
state, which remains rejected by Firestaff's normal inspector. All seven
scripted controls were consumed at non-System-Card polls. The patched Mednafen
CDDA-command observer recorded zero commands; the state-only run did not
attempt a cold handoff. This does not identify track selection or prove that
Theron never issues CDDA commands. The main-RAM consumer trace was truncated.
Capture an authentic gameplay transition that issues a command and bind it to
a CUE track before implementing additional audio dispatch. See the [run 17
report](../source-lock/theron-disassembly/theron-jp-state-only-cdda-command-probe-run17-20261204.md)
and [real-media inventory](THERON_REALDATA_INVENTORY.md).

## System Card cold replay (run 15, 2026-12-04)

Run 15 completes the bounded scripted-input receipt: all 15 events were
followed by System Card `$E4C5` polls, with 1,173,278 input reads below the
1,300,000-row cap. TIA verification passed with 96 complete moves, 6,144 byte
rows, 384 direct-page rows, and no truncation. Status, callback-state, I/O/RAM,
branch-successor, and return-follow verifiers passed. The cold `$E11D` launch
branch, CD IRQ, and game `$E009` dispatch were absent; `transition=missing`.
The main-RAM consumer trace was truncated at its sample cap, and 256
authenticated CD-to-RAM receipts do not prove the game loader destination.
This establishes System Card input polling only. The `$FCBF` wait-byte writer
and meaning remain unknown. See the [run 15 report](../source-lock/theron-disassembly/theron-jp-syscard-wait-flag-capture-run15-20261204.md)
and [run 11 report](../source-lock/theron-disassembly/theron-jp-syscard-wait-flag-capture-run11-20261204.md).

## System Card `$FCBF` wait-flag trace (2026-12-04)

Run 10's System Card target reads absolute address `$0000` at `$FCBF` (`AD 00
00`, `LDA $0000`) and waits for bit `$20`. Authentic JP run 11 recorded 58,874
reads at this PC through MPR0 `$FF` / physical `$1FE000`; 10 reads returned
`$20`, while the other 58,864 returned `$00`. The trace also recorded 4,532
candidate bit-setting writes through logical `$2000` / MPR1 `$F8` and no such
writes through `$0000`. These writes are not bound to the wait byte and may
include System Card code-copy activity. The TIA sidecar passed with 96 complete
moves and no truncation, but the full capture was rejected at its 512 MiB
output budget before all input and handoff gates completed. Flag writer and
meaning remain unknown. See the [run 11 report](../source-lock/theron-disassembly/theron-jp-syscard-wait-flag-capture-run11-20261204.md),
[run 10 report](../source-lock/theron-disassembly/theron-jp-scripted-button-release-gap-capture-run10-20261204.md),
and [active Theron TODO](../../TODO-theron.md).

## Authentic JP CD-DA WAVE admission (2026-12-04)

The CUE availability gate now validates every resolved `.wav` CD-DA member
with the same bounded RIFF parser and 44.1 kHz, stereo, 16-bit PCM contract
used by Track 01 playback. A focused Debug regression rejected a 48 kHz WAVE
and passed three loops against the authentic JP `TQJP.cue`, checking all 17
original audio tracks. This proves media-format admission only; it does not
establish game-triggered track selection or audio timing parity. See the
[real-data inventory](THERON_REALDATA_INVENTORY.md).

## JP shifted Button I release-gap capture (run 10, 2026-12-04)

The authentic 300-second replay moved the previously unpolled frame-1560 hold
to frame 1620 and shifted later holds by 60 frames. All 15 events were applied
and matched by selected-port reads: 1,187,938 reads under the 1,300,000 cap.
Each match was still a System Card `$E4C5` poll; there were no game-owned polls.
The cold path still lacks `$E11D`, game `$E009`, CD IRQ, loader TII, and an
accepted transition. This confirms BIOS-bound input delivery only. See the
[run 10 report](../source-lock/theron-disassembly/theron-jp-scripted-button-release-gap-capture-run10-20261204.md).

## JP scripted Button I release-gap capture (run 9, 2026-12-04)

The authentic 300-second replay scheduled all 15 inputs and recorded 1,185,898
controller reads below its 1,200,000 cap. The first unconsumed event is Button
I at frame 1560; later reads do expose the mask at frames 2400 and 2520. The
verifier previously overwrote that first failure with a later event's status;
it now preserves the first missing-poll diagnostic. `transition=missing`,
with no `$E11D`, CD IRQ, game `$E009`, or loader TII transfer. See the [run 9
report](../source-lock/theron-disassembly/theron-jp-scripted-button-release-gap-capture-run9-20261204.md).

## JP scripted Button I release-gap capture (run 8, 2026-12-04)

The 900,000-read trace limit filled near frame 2360, before a controller read
for the frame-2400 event. The 240-second replay emitted only 14 of 15 planned
events and ended without a transition receipt. The `$E11D` BIOS carry branch,
CD IRQ, game `$E009`, and loader TII transfer were absent. See the [run 8
report](../source-lock/theron-disassembly/theron-jp-scripted-button-release-gap-capture-run8-20261204.md).

## JP scripted Button I release-gap capture (run 7, 2026-12-04)

Raising the controller-read limit to 600,000 still did not cover the late
authentic JP input plan. All 15 events were scheduled, but the trace filled
near frame 1964 before a controller read for the frame-2400 event. The wrapper
rejected the input gate (`input_reads=600000`, `read_limit=600000`), with
`transition=missing`; no `$E11D`, CD IRQ, game `$E009`, or loader TII transfer
was observed. See the [run 7 report](../source-lock/theron-disassembly/theron-jp-scripted-button-release-gap-capture-run7-20261204.md).

## JP scripted Button I release-gap capture (run 6, 2026-12-04)

Increasing the authentic JP PCE Fast input trace ceiling to 131,072 records
still did not let the wrapper verify all scheduled controller events. All 15
events were scheduled, but the read trace reached its ceiling before the
frame-2400 event was observed at a controller port. The wrapper rejected the
run (`input_reads=131072`, `read_limit=131072`); `transition=missing`, and no
BIOS `$E11D`, CD IRQ callback, game `$E009`, or loader TII transfer was
observed. See the [run 6 report](../source-lock/theron-disassembly/theron-jp-scripted-button-release-gap-capture-run6-20261204.md).

## JP scripted Button I release-gap capture (run 4, 2026-12-04)

With authentic JP Rev. 1 media, the 240-second PCE Fast replay recorded all 15
planned input-event records, including the final frame-2520 Button I event.
The output watchdog then stopped capture at 500,060,823 bytes; the wrapper
could not finish input-consumption verification or produce a transition
receipt. Its System Card decision trace hit its row cap and the captured prefix
contains no `$E11D` row, which does not establish that the branch was absent
later. This run improves scheduled-input coverage, but still does not establish
controller consumption, BIOS handoff, or gameplay. See the [run 4 report](../source-lock/theron-disassembly/theron-jp-scripted-button-release-gap-capture-run4-20261204.md).

## JP scripted Button I release-gap capture (2026-12-04)

A bounded authentic JP PCE Fast replay used separate one-second Button I holds
with one-second releases after the startup menus. The wrapper authenticated
raw Track 02 binding but observed only 13 of 15 planned events; the trace ended
before the final two scheduled presses. No BIOS `$E11D` carry branch, game
`$E009` dispatch, loader TII transfer, CD IRQ callback, or accepted transition
was observed (`transition=missing`). This replay therefore does not prove a
game handoff or gameplay. The report records the exact input plan and trace
hashes: [release-gap capture report](../source-lock/theron-disassembly/theron-jp-scripted-button-release-gap-capture-20261204.md).

## Native JP startup and mouse-boundary regressions

The registered M11 boundary test now checks the three-second mouse hold on both
sides of its exact threshold and maps presented mouse-panel coordinates back
to source space before dispatch. With authentic `TQJP.cue`, the test also checks
the exact `TQJP01.wav` PCM data length and hash-verified `TQJP19.iso` identity.
The focused test passed three loops with 134 checks, zero failures, and zero
skips. This verifies the host input and real-media handoff contract; it does
not establish retail world-space pointer hit targets or dungeon-rendering
parity.

## JP CUE-path initial probe (2026-12-04; superseded)

The authentic JP CUE and its declared track files were present under
`.firestaff/data/theron`. A native macOS Debug invocation used the CUE itself
as the data path:

```sh
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./build/firestaff \
  --game theron --data-dir .firestaff/data/theron/TQJP.cue \
  --debug --boot-probe --script 'enter,enter,action'
```

The resolver selected `edition=pce-jp-cue-iso` and materialized the verified
Track 02 ISO as
`/Users/bosse/.firestaff/cache/theron/TQJP02-62a39bbf43415c9739c41c2481080a49.iso`.
The probe reached `phase=theron-runtime`, `levelLoaded=1`, and reported four
source headers and 455 nonzero tiles. The same receipt reported
`theronTrack01CddaReady=0` and `theronTrack19NameBankReady=0`. The selected
cached Track 02 did not retain the CUE's sibling-media context in this route,
so this initial run did not verify Track 01 audio or Track 19 metadata binding.
The follow-up below supersedes that result.

## JP CUE and native-directory follow-up (2026-12-04)

After preserving the CUE package context across verified Track 02 projection
resolution and accepting the authentic Track 01 WAVE's final partial CD
sector, the focused debug runtime test passed three loops against the local
authentic JP media. Both direct CUE and native JP directory routes reported
Track 01 CDDA ready, started the stream and queued audio, with
`source-bytes=8263060` (the exact WAVE data chunk length). Both routes also
reported the authentic Track 19 name bank ready and the dungeon-4 item mapping
proven. The command used for this repeated check was:

```sh
FIRESTAFF_THERON_JP_CUE=/path/to/TQJP.cue \
  tests/test_theron_v1_jp_cue_runtime_boot.sh .codex-scratch/build-fast-dev/firestaff
```

The test prints a PASS receipt for each loop and verifies both routes. This
closes the CUE sibling-media and partial-sector CDDA gap for these bounded
routes. It does not establish a source-bound first-floor pose, production
dungeon rendering, retail audio parity, or complete gameplay parity. The
initial zero-readiness probe above is retained as historical evidence only.

## Native direct-start debug probe (2026-12-04)

The native macOS Debug build was run against authentic Japanese Rev. 1 data.
The initial no-input receipt selected `TQJP02.bin` (MD5
`b7afb338ad31be1025b53f9aff12d73a`), used `mode=direct`, and entered Theron
without the Firestaff Run menu. Before game actions, it remained at
`theron-startup-0` / `theron-title`, with `level-loaded=0` and no loaded dungeon
levels.

The documented native boot script was then run with a fully populated local JP
data directory:

```sh
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./build/firestaff \
  --game theron --theron-native jp --data-dir .firestaff/data/theron \
  --debug --boot-probe --script 'enter,enter,action'
```

The three actions were received as stage select, Soul Room, and `BOOT`. The
receipt reached `theron-runtime` with `levelLoaded=1`, `party=1,0,0`, four
loaded dungeon source headers, and 455 nonzero source tiles. With authentic
`TQJP19.iso` (MD5 `f9f069a5e489b91207f3156059b756f1`) present, the same receipt
reported Track 19 name bank ready, JP variant selected, and the dungeon-4
Track 02 to Track 19 item mapping proven. The same native command completed in three loops, and each
receipt reported `theron-runtime`, `levelLoaded=1`, four source headers,
`theronTrack19NameBankReady=1`, and
`theronTrack19ItemMappingProven=1`. `TQJP02End.iso` (MD5
`397039af02d50d15c70b74088eb8a1cb`) is the authentic 149-sector suffix used
together with the raw BIN to materialize the complete JP MODE1/2048 projection.
Both files were copied from the retained TRV2 authentic-media corpus into the
external-disk `.firestaff/data/theron` user-data directory and their MD5 hashes
were checked against the inventory. They are ignored user media, not tracked
repository payloads.

This confirms the bounded native direct-start, action routing, dungeon-data
loading and regional Track 19 mapping. It does not prove a retail start
coordinate/heading (`party=1,0,0` remains fallback-derived), a retail cold CD
handoff, dynamic dungeon rendering, or complete gameplay parity. The startup
report says original graphics data remains unbound and fallback visuals are
disabled. The next acceptance capture must source-bind the active map and pose
to the tile consumer and atomic VDC/VCE/VRAM scene. Keep the start-pose fallback
gated until the authentic value is established. See the [start-pose
audit](../source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md),
[active-map capture report](../source-lock/theron-disassembly/theron-jp-active-map-cold-capture-20261201.md),
[real-data inventory](THERON_REALDATA_INVENTORY.md), and [native parity
overview](../PROJECT_STATUS.md#theron-native-jp-direct-start-and-real-data-debug-probe-2026-12-04).

**JP directional state-only trace (2026-12-04):** three UP and three DOWN
controls from the same emulator-generated state verified the scripted polls
at `$44C1`. The UP traces follow the D334 V5 route through `$D534` and record
`$C8` stores; the DOWN controls do not. The state remains rejected by the
normal inspector, the wider consumer stream truncates at `$00D4`, and the
trace does not establish input causality, `$C8` meaning, cold source handoff,
or native parity. See the [trace report](../source-lock/theron-disassembly/theron-jp-d334-c8-direction-state-only-20261204.md).

**JP static reader-target audit (2026-12-04):** authentic Track 02 projection
contains six `$C5AE` caller candidates for `$5D5C` and a seventh for `$5D5F`;
the `$C5DC` calls target `$C160`, with a different seventh candidate body.
No runtime MPR/source copy is selected, and the `$40/$41/$3F` fields remain
unnamed. This static audit does not change the first-floor fallback gate. See
the [target-copy report](../source-lock/theron-disassembly/theron-jp-candidate-reader-static-target-copies-20261204.md),
[authentic-media verifier](../../scripts/verify_theron_jp_static_reader_target_copies.py),
and [start-pose audit](../source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

**JP pose-candidate context observer (2026-12-04):** trace format V5 adds
bounded instruction/register/MPR and raw stack-byte contexts at ten candidate
reader/callee PCs. The instrumented PCE Fast source compiled on TRV2; a
separate clean build produced a binary containing the V5 observer marker.
An isolated state-only replay subsequently captured the locator reader and
caller/callee contexts. It verified 434 `$50E4 JSR $4FA7` to `$4FA7` pairs,
including same-page MPR state and a stack-derived `$50E7` return candidate.
The caller and callee code windows each have six repeated authentic JP Track 02
matches; runtime source-copy identity and field semantics remain unknown.
The offline verifier checks captured 64-byte PC/MPR windows against the
authenticated raw JP BIN projection and reports all repeated source
candidates. Next, make a cold authentic JP capture and join CD source reads to
RAM writes before following active-map, pose and tile consumers; the verifier
alone does not identify a loaded copy. See the [caller/callee trace report](../source-lock/theron-disassembly/theron-jp-map-locator-read-analyzer-20261203.md)
for the run hash and exact evidence boundary.
See the [observer contract](../source-lock/theron-disassembly/theron-jp-pose-candidate-instruction-context-tool-20261204.md)
and [source-window verifier](../../scripts/verify_theron_jp_pose_candidate_context_source.py)
and [start-pose audit](../source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

**JP `$5D5F` cold source join (run 8, 2026-12-04):** an isolated authentic
JP capture joined all 64 bytes at physical `$105D5F-$105D9E` to byte-equal
Track 02 reads at LBA 4748 using the matching `TQJP.cue` (INDEX 01 LBA 3738).
The V5 trace had 171 complete contexts resolving to the unique projection
window at `0x1F955F`. The verifier tools now accept explicit CUE geometry;
their legacy default LBA 3590 is not valid for this capture. The overall run
remains rejected: BIOS `$E11D`, CD IRQ callbacks, and accepted handoff were
absent. The join does not identify a gameplay caller or establish active-map,
pose, tile, input, or native parity semantics. See the [run 8 source-join and
disassembly report](../source-lock/theron-disassembly/theron-jp-5d5f-cold-source-join-run8-20261204.md),
[static candidate audit](../source-lock/theron-disassembly/theron-jp-candidate-reader-static-target-copies-20261204.md),
and [V5 observer contract](../source-lock/theron-disassembly/theron-jp-pose-candidate-instruction-context-tool-20261204.md).

**JP combined PCE Fast exact-frame capture (run 3, 2026-12-04):** the
instrumented binary built with the standard Firestaff builder captured a
complete frame-3800 VRAM/VCE/SAT/surface bundle from authentic JP Rev. 1 media.
All 23 scripted events had matching controller reads. This run still stopped
before the BIOS `$E11D` launch branch or a CD IRQ; the wrapper counted only 256
authenticated CD-to-RAM receipts, and several V5 context windows reached their
sample limits; its merged source-graphics event order also hit limits and is
explicitly temporal-only. It supplies no accepted game handoff, active-map or
pose ownership, or renderer semantics. See the [combined capture report](../source-lock/theron-disassembly/theron-jp-combined-pce-fast-frame3800-cold-capture-run3-20261204.md)
and [exact-frame snapshot guide](THERON_EXACT_FRAME_SNAPSHOT.md).

**JP `$EA9C` pointer/effective-address capture (run 1, 2026-12-04):** a
focused authentic-media run joined 72 captured `$EA99` reads through the
`$EA9C` `$FA/$FB` pointer reads, actual logical/physical writer address, MPR
mapping, and matching CD-RAM callback; each matched source byte was checked
against the authenticated JP raw BIN. The old callback-side `Y` field is stale
for `GetIY`; the effective Y index is inferable from the pointer and actual
logical address but was not directly recorded. The source-read, direct-page,
and generic-write traces reach their configured caps; the callback trace has
654 rows. This is a partial byte-flow result.
The same run has no game IRQ or gameplay handoff and observed only 7 of 23
scripted actions. See the [run report](../source-lock/theron-disassembly/theron-jp-ea9c-pointer-effective-address-run1-20261204.md).
The bounded row-level verifier is
[`verify_theron_ea9c_pointer_source_join.py`](../../scripts/verify_theron_ea9c_pointer_source_join.py).

**JP `$4FA7` same-page source candidates (2026-12-04):** the authenticated
`$50D2` reader window projects to six repeated same-page `$4FA7` candidates.
The relationship is conditional on a shared contiguous source window; it does
not identify the loaded runtime copy or the values checked by the adjacent
helper code. See the [source-candidate report](../source-lock/theron-disassembly/theron-jp-4fa7-same-page-source-candidate-20261204.md)
and [authentic-media verifier](../../scripts/verify_theron_jp_4fa7_same_page_candidate.py).

**JP r22 diagnostic state re-read (2026-12-04):** the private
emulator-generated state maps the authenticated Akutuba descriptor/map span
to HuC CD RAM bank `$74`; BaseRAM offsets `$40/$41` contain `$02/$03`.
These observations do not establish party-pose meaning, active-map selection,
or a guest consumer. The zero-preview state remains outside Firestaff's
accepted save-state path, and the r22 run remains state-only reference
evidence. See the [diagnostic follow-up](../source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md#follow-up-diagnostic-state-inspection-2026-12-04).

## JP independent first-person state-only capture (2026-12-04)

A separate isolated Mednafen 1.32.1 profile booted authentic JP Rev. 1 media.
Holding RUN for four seconds left the System Card prompt; four-second Button I
holds selected New Game and FILE1, and twelve one-second holds with releases
advanced the introduction to the first-person Akutuba view. This profile is
separate from the older save-acquisition session, whose screenshot remains at
`Game Over`.

Clean emulator shutdown produced a 229,294-byte autosave with SHA-256
`fd72f3410d9a8a922156c0e323d72912b80077f811027fdbd9001df90a30b6c6`. The
normal inspector rejects it because the embedded preview is empty. The
explicit diagnostic inspection uniquely locates an authentic Track 02 source
span in HuC CD RAM page `$74` at physical `$0E891D`, and records VCE/VDC hashes
and registers. It finds no contiguous BaseRAM map0-map3 copy. This does not
identify a loaded active map, pose, consumer, input effect, cold source
handoff, or renderer semantics; it is not an accepted save or parity evidence.
The profile's BRAM remains the empty 2 KiB baseline (MD5
`dbdedb0ec809227b289c2bc5b18b9c9d`), with no progressed save. See the
[source-lock report](../source-lock/theron-disassembly/theron-jp-independent-firstperson-state-only-20261204.md)
and [open save work](../../TODO-theron.md#2026-12-04--acquire-a-progressed-authentic-jp-bram).

**JP progressed-BRAM acquisition (2026-12-04):** no usable progressed JP
BRAM has been produced. The earlier isolated save-acquisition session remains
at `Game Over`; its `.mcs` directory is empty and its `.sav` matches the empty
BRAM hash. The independent first-person run above also produced no progressed
save. The original manual says saves are written automatically only when a
stage is cleared; stopping mid-stage cannot produce one. Mirror resurrection
is not a save operation. Complete Aku-Tu-Ba in an isolated run, verify the
changed BRAM and campaign state against the source-locked save layout, then
use that authentic file for positive JP Continue coverage. Preserve the source
media and empty-BRAM baseline. See the [manual's save
instructions](https://mocagh.org/ftl/theronsquest-manual.pdf#page=3),
[reference input guide](theron_input.md#reference-pce-pad-bindings), and
[native empty-BRAM regression](../../DONE-theron.md#2026-10-31--verify-the-authentic-empty-jp-bram-at-native-m11-startup).

**Native regional real-media regression (2026-12-03):** three repeated runs
passed for the focused Track 02 dungeon loader using authentic JP/US raw BIN
media, the byte-verified JP full ISO projection, authentic JP end suffix and
Track 19. Three-loop native JP SDL input and keyboard-action suites also
passed. The evidence covers bounded data loading, source-backed item
transactions, and selected keyboard, keypad, mouse-panel and touch routes. It
does not establish physical mouse behavior, retail PCE input timing, visual or
audio parity, campaign/save parity, or a source-bound JP retail start pose. See
the [regression record](../source-lock/theron-native-regional-runtime-regressions-20261203.md)
and [start-pose audit](../source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

The initial `$6A99` observer and analyzer targeted instruction PC `$6A99`, but
the authentic JP Track 02 address is a data table. Cold run 1's zero PC hits do
not indicate whether the table was read; it retained no locator-list data-read
receipts, and the `$50D2/$50D6` contexts had a zero Page1 pointer under MPR2
`$80`. A separate autoloaded state-only trace records reads from `$6A9D/$6A9E`
through MPR3 `$74`, without proving a cold handoff or gameplay. The movement-
context instrumenter now records bounded `$50D2/$50D6` data reads from
`$6A91-$6B02` through MPR3 `$74`, with its own quota and physical-address
check. Run 1 predates this observer, so this is tooling coverage rather than a
new capture result. The analyzer validates source bytes, pointer-plus-Y
effective addresses, MPR mapping, and event-order joins. The next capture must
retain both context and read rows without truncation, then join the loaded
source to active-map, pose, and tile consumers.
See the [read analyzer contract](../source-lock/theron-disassembly/theron-jp-map-locator-read-analyzer-20261203.md),
[analyzer](../../scripts/analyze_theron_jp_map_locator_context.py), and [corrected run 1 report](../source-lock/theron-disassembly/theron-jp-map-locator-cold-capture-run1-20261203.md),
[authentic table analysis](../source-lock/theron-disassembly/theron-jp-akutuba-map-index-reader-20261101.md),
and [open Theron work](../../TODO-theron.md#2026-12-03--correct-the-6a99-locator-observation).

## 2026-12-03 — join authentic JP TAI execution to destination writes (run 25)

Cold run 25 joined both exact-PC `$3809/$3810` TAI instructions to all 4,570
independent destination writes at event delta +1; the TAI verifier passed three
loops. This supersedes the earlier missing-join status below. Same-run raw
BIN/LBA provenance and transfer-buffer meaning remain unknown. The wrapper
rejected handoff: BIOS `$E11D` was absent, CD IRQ callbacks were zero, only 256
authenticated CD-to-RAM receipts were available, and `transition=missing`.
Gameplay and native parity remain unproven. See the [run 25 report](../source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run25-20261203.md).

## 2026-12-03 — execute the authentic JP TAI code window (run 21)

Cold run 21 recorded both `$3809/$3810` TAI instructions and all 4,570
alternating-source transfer rows from authentic JP Rev. 1 media. Three
validation loops confirmed the code bytes, operands, source alternation,
destination sequence, and MPR1 `$F8` mappings. Its target-write observer used
the wrong physical range and retained only its header, so these rows are not
joined to independent destination-write receipts. Run 22 corrected the range
but hit its 65,536-row cap without a paired TAI sidecar. A paired capture remains
needed. Run 21's scoped D365 consumer/successor join passed three verifier
loops, but the wrapper did not accept handoff. Buffer meaning, gameplay, and
native parity remain unproven. See the [run 21 report](../source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run21-20261203.md),
[observer](../../scripts/instrument_mednafen_theron_pce_fast_tai_source_window.py),
and [verifier](../../scripts/verify_theron_pce_fast_tai_source_window.py).

## 2026-12-03 — run 20 TAI and D365 evidence boundary

Run 20 source-bound the `$3809–$3810` bytes as TAI instructions (`$F3`), not `TII` (`$73`). Its observer instrumented only `BMT_TII`, so the absence of TII rows does not establish whether either TAI executed. The wrapper also rejected the D365 join because the reduced general RAM-consumer quota omitted the required `$20C9` read; run 14 remains the latest accepted D365 verification. See the [run 20 report](../source-lock/theron-disassembly/theron-jp-ram-code-tii-window-run20-20261203.md).

**Latest D334 cold trace (2026-12-03):** authentic JP cold UP run 8 joins the taken `$D52C BNE $D534`, `$D534 STA $C8` fetch (A=`$FF`), direct BaseRAM write receipt at logical `$00C8` / physical `$1F00C8`, and expected `$D536` successor in shared events 1424716–1424719. The V5 observer ended `d4ec_descriptor_d534_store_dispatched route=bcc_direct` after 27,059 guest fetches. All 24 scheduled events were followed by matching controller reads (19 System Card, five non-System Card polls), which proves polling only. The wrapper remains blocked without BIOS `$E11D`, CD IRQ, complete dynamic CD-to-RAM receipts (256 authenticated receipts were available), or an accepted transition. The byte's gameplay meaning, loaded source identity, input causality, and native parity remain unproven. See the [run 8 report](../source-lock/theron-disassembly/theron-jp-d334-cold-up-run8-20261203.md), [V5 observer contract](../source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md), and [D4EC disassembly](../source-lock/theron-disassembly/theron-jp-d4ec-cold-callee-disassembly-20261203.md).

**D334 direct-page consumer capture (runs 11–13, 2026-12-03):** source audit found that PCE Fast zero-page opcodes and indirect pointer setup read `HU_Page1` directly, bypassing the general `RdMem()` hook. A capture-only observer resolves MPR1 to physical BaseRAM and joins reads to event, PC, and code-byte receipts. A follow-up audit also found SET `$F4` reads `HU_Page1[HU_X]`; its capture-only hook and fixture now cover that path. Authentic cold run 11 recorded `$D528 LDA ($C5),Y` pointer bytes at logical `$20C5/$20C6`, physical `$1F00C5/$1F00C6`, values `$1F/$78`, in shared events 3,236,146–3,236,147. Run 12 hit the 1,048,576-read ceiling before its retained `$D534` writes. Run 13 raised the limit to 2,097,152 and recorded D334 dispatch plus `$1F00C8` writes of `$FF` at events 4,508,848–4,508,849. Its consumer stream ended at event 4,507,679 with only the initial `$1F00C8` read retained, before those writes. Post-store consumption therefore remains unresolved. See the [run 13 report](../source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run13-20261203.md), [direct-page observer note](../source-lock/theron-pce-fast-direct-page-consumer-read-20261203.md), and [run 12 report](../source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run12-20261203.md).

**Native JP SDL input regression (2026-12-03):** the native Linux Debug
application passed three full runs of the Japanese real-media event-loop test
against authentic Rev. 1 `TQJP02.bin` (MD5
`b7afb338ad31be1025b53f9aff12d73a`). The routes cover keyboard, Button II
chords, keypad 1/3 turns while Button II is held, mouse-panel movement and
actions, touch forward/turn, and pickup/select/drop of a source-backed wooden
shield. A separate keyboard-action regression
also passed three loops for G/I/P/U and Return. Each route checks the loaded source
identity and expected native party state/action receipt. This does not establish
retail PCE input timing, rendering, or full gameplay parity. See the [JP input
report](../source-lock/theron-native-jp-sdl-input-events-real-media-20261203.md)
and [US SDL input report](../source-lock/theron-native-sdl-input-real-media-20261101.md).

**Latest JP first-person cold input poll receipt (2026-12-02):** three
authentic JP Rev. 1 cold PCE Fast loops passed the 23-event input-consumption
verifier using 100-frame Button I holds and an 8,388,608-read limit. Each loop
verified all 23 events against following matching controller reads, with 19
System Card and four non-System-Card poll witnesses; `$44C1/$44D2` were among
the observed non-System-Card sites. A one-frame negative control missed the
poll at frame 1140. This verifies observed polling only, not a complete
handoff, input effect, movement, or gameplay. The zero-preview state remains
rejected by default. See the [poll receipt](../source-lock/theron-disassembly/theron-jp-first-person-cold-input-poll-receipt-20261202.md).

**Historical D334 V3 D4EC result (2026-12-03):** authentic JP cold UP run 4 verified
the `$D4EC` entry and source-checked the `$D4EF BEQ` fall-through, `$D4F1 CMP
#$0D`, and taken `$D4F3 BCC $D515` route. The `$D515` successor opcode matched
`$0A`; `A=$02`, lazy `ZNFlags=$00000002` at BEQ, carry clear at BCC, and
`X=$01` at the successor were recorded. This BCC path bypasses `$D4F5 LDX
$DB`, so it does not observe a `$DB` read. All 24 scheduled inputs were read
during their active holds (19 System Card and five non-System-Card polls).
Scoped System Card, input, and trace checks passed, while the full handoff
remained blocked without BIOS `$E11D`, CD IRQ, complete dynamic CD-to-RAM
receipts, or a transition receipt. The filtered target-writer trace retained
3,115 rows; the broader main-RAM trace hit its per-offset cap for `0241`.
See the [run 4 report](../source-lock/theron-disassembly/theron-jp-d334-cold-up-run4-20261203.md),
[V3 observer contract](../source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md),
and [Theron TODO](../../TODO-theron.md#2026-12-03--join-the-d534-store-to-baseram-run-8).
The seven source copies, gameplay meaning, UP causality, and native parity
remain unproven.

**D4EC callee disassembly (2026-12-03):** the authentic JP raw BIN contains
the same `$D4EC-$D615` span at all seven known Track 02 candidates. Static
decode shows `$290D` and `$DB` selecting `$D4FE` or `$D515`; a later helper
reaches `$D60F`, clears `$2912`, and calls `$D2F9`. Runs 5 and 8 observed the
nonzero `$290D` route with A=`$02`, carry clear, and BCC to `$D515`; run 8
joins the direct `$D534` write to `$1F00C8` and the `$D536` successor. Neither run took `$D4F5 LDX $DB` or entered the classifier
helper; the `$D4FE` and classifier-return routes remain open. Runtime
source-copy identity still needs an exact LBA-to-RAM join. See the
[disassembly report](../source-lock/theron-disassembly/theron-jp-d4ec-cold-callee-disassembly-20261203.md),
[run 8 report](../source-lock/theron-disassembly/theron-jp-d334-cold-up-run8-20261203.md),
[historical run 5 report](../source-lock/theron-disassembly/theron-jp-d334-cold-up-run5-20261203.md),
and [historical run 4 report](../source-lock/theron-disassembly/theron-jp-d334-cold-up-run4-20261203.md).

**Earlier D334 V1 consumer-follow result (run 2, 2026-12-03):** an authentic JP cold UP
replay applied and read back all 24 scheduled inputs. The corrected D334
observer armed on a source-matched `$D349` fetch with A=`$10`, matched the
exact JP reader byte window, recorded `$D337` BNE with lazy
`HuCPU.ZNFlags=0`, and verified the immediate `$D339` successor. Same-run
sidecars join a `$D349` write of `$10` to physical `$1F0912` and a subsequent
`$D334` read of `$10` by event sequence. The input verifier confirmed all 24
events with following controller reads and matching masks (19 System Card
polls, five non-System-Card polls). The full wrapper rejected the package:
BIOS `$E11D`, CD IRQ, raw-sector spans, and the complete CD-to-game handoff
were absent. The general main-RAM consumer sidecar contains 23,205 read rows
and reports truncation at per-offset limit 16 for offset `0241`; its separate
global limit was 65,536. The relevant D334 read is present; the filtered
writer sidecar retained 372 rows without truncation. The replay continued to
frame 5,435, then Mednafen was stopped with SIGTERM before its configured
900-second duration limit.
Runtime source-copy identity, `$2912` field semantics,
input causality, gameplay effect, and native parity remain unproven. See the
[D334 run 2 report](../source-lock/theron-disassembly/theron-jp-d334-cold-up-run2-20261203.md),
[run 4 report](../source-lock/theron-disassembly/theron-jp-d349-up-cold-run4-20261202.md),
[run 3 report](../source-lock/theron-disassembly/theron-jp-d349-up-cold-run3-20261202.md),
[consumer-read report](../source-lock/theron-disassembly/theron-jp-d349-input-consumer-read-20261202.md),
[tool contract](../source-lock/theron-disassembly/theron-jp-d349-follow-trace-tool-20261202.md),
[D334 observer contract](../source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md),
and [Theron TODO](../../TODO-theron.md#2026-12-03--join-the-d534-store-to-baseram-run-8).

**Cold JP first-person checkpoint and empty-preview diagnostic (2026-12-02):**
a fresh PCE Fast run on authentic JP Rev. 1 media reached the first-person
Akutuba dungeon screen and produced a 230,518-byte emulator state. The HUD is
visible in the same-run screenshot, but the state preview dimensions are
`0x0`; Firestaff's normal inspector continues to reject it. The explicit
`--diagnostic-empty-preview` option parses named state sections for source
analysis only and prints an admission-rejected marker. It located the
Akutuba descriptor/map span in HuC CD RAM page `$74` at physical `$0E891D`,
which appears in saved MPR slot 3; no contiguous BaseRAM map copy was found.
The initial input trace hit its read cap before event frame 3300 and its
independent verifier rejected that package; a later cold replay passed a
scoped poll-consumption check (linked above). This establishes
neither an accepted save nor cold loader provenance, active-map selection,
movement, rendering ownership, gameplay input, or native parity. See the
[source-bind report](../source-lock/theron-disassembly/theron-jp-first-person-empty-preview-state-source-bind-20261202.md)
and [inspector](../../tools/inspect_theron_mednafen_pce_fast_state.py).

**Map-reader source-verifier hardening (2026-12-02):** JP and US Track 02
windows are now matched only inside hash-authenticated MODE1/2352 user-data
payloads, and a 64-byte window may not cross a payload boundary. Three TRV2
loops using authentic JP Track 02 revalidated all previously listed 7/7/6
static candidates at `$5999`, `$599D`, and `$C208`. This validates payload
locations, not the loaded code copy, cold loader, map/pose semantics, gameplay,
rendering, or native parity. See the [verifier report](../source-lock/theron-disassembly/theron-jp-map-reader-payload-projection-verifier-20261202.md).

**Earlier state-only mouse/Button I follow-up (2026-12-02):** three mouse
replays and one Button I replay recorded scripted device input and repeated
guest reads, but the watched pointer sidecars reached their 20,000-event cap.
The `$D1BE/$D1DD` read streams were identical across the different scripts;
none of the Button I rows reached `$D515`, `$D530`, or `$D588`. The `$D1E0`
branch targets `$D220`, which motivated the bounded trace expansion below.
These emulator-generated-state captures do not identify pointer coordinates,
click targets, or actions, and do not establish cold-load provenance,
gameplay, rendering, or native parity. See the [pointer/input follow-up
report](../source-lock/theron-disassembly/theron-jp-state-only-pointer-input-follow-up-20261202.md).

**Initial `$D220` pointer recapture (2026-12-02):** three one-second
state-only PCE Fast loops retained 1,342, 1,769, and 1,342 register rows at
`$D220`, without a pointer-sidecar truncation marker. The runs stopped during
neutral input before any nonzero mouse delta or button sample; all reported
zero watched pointer-RAM writes, zero CD data-port reads, zero authenticated
CD-to-RAM receipts, and `transition=missing`. They verify that the expanded
reference trace window records the branch destination from the generated
state, but do not bind its code to a loaded Track 02 occurrence or establish
mouse movement, gameplay, or parity. See the [capture report](../source-lock/theron-disassembly/theron-jp-state-only-d220-pointer-capture-20261202.md).

**Latest sampled `$D220` mouse replay (2026-12-02):** one 45-second state-only
PCE Fast run completed all 41 scripted mouse-device updates and recorded 838
guest reads at `$44C1`. The D220-only sampler retained 2,472 pointer rows (all
at `$D220`) without truncation. Its four watched pointer-RAM writes have the
same hash as the earlier mouse replays despite the positive/negative deltas
and button sample; this does not establish how the game consumes those inputs.
The generated state has no cold CD/RAM handoff and reports `transition=missing`.
See the [sampled capture report](../source-lock/theron-disassembly/theron-jp-state-only-d220-sampled-mouse-capture-20261202.md).

**Pointer trace tooling update (2026-12-02):** the optional Mednafen
instrumenter covers `$D220-$D25F`, with a hard 100,000-row sidecar limit. Its
opt-in `THERON_CAPTURE_POINTER_TRACE_D220_ONLY=1` mode samples every 64th
instruction entry in that window and requires PCE Fast plus
`THERON_CAPTURE_POINTER_C1DF_TRACE=1`. The regression loops and live-capture
contract checks pass, and the PCE Fast reference emulator rebuilt on TRV2 with
the sampler hook. A retained state-only capture now records all 41 scripted
device updates without sidecar truncation; it still has no cold load or CD/RAM
handoff and establishes no gameplay or parity. See the [sampled capture
report](../source-lock/theron-disassembly/theron-jp-state-only-d220-sampled-mouse-capture-20261202.md)
and [tooling report](../source-lock/theron-disassembly/theron-jp-pointer-trace-window-extension-20261202.md).

**Latest authentic JP System Card operand capture (v2, 2026-12-02):** three verifier loops passed for 1,237 source- and branch-joined `$E1C2` comparisons and 74 corrected `$E1E8` pointer reads against authenticated JP media. The full wrapper rejected the package because only 8 of 11 inputs were emitted; `$E11D`, CD IRQ, game dispatch, and loader TII were absent. This closes the operand recapture only, not the cold handoff or gameplay gate. See the [v2 report](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-v2-capture-20261202.md).

**Latest JP map-reader consumer-context capture (r22, 2026-12-02):** three
45-second state-only PCE Fast replay loops passed the capture wrapper and the
then-current raw-byte 64-byte context verifier against hash-authenticated JP
Rev. 1 Track 02. A later source-only check revalidated the reported 7/7/6
candidate offsets inside sector payloads; the original raw traces were not
rerun with the hardened verifier. Each
retained `$5999`, `$599D`, and `$C208` with the same repeated source-candidate
offsets and no per-PC context truncation. Both scripted events were applied
and read at non-System-Card `$44C1` polls. The emulator-generated save remains
rejected by the Firestaff inspector; the broader main-RAM trace hit its cap,
`transition=missing`, and there is no CD-to-RAM join, VDC-I/O trace, or paired
in-game screenshot. This verifies bounded trace tooling only, not loaded-source
ownership, gameplay, rendering, or native parity. See the [r22 report](../source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md).

**JP `$AE66` lookup correlation (r20, 2026-12-02):** a source-matched
disassembly and three analyzer invocations join all 30 observed Map 3 reads
and 90 subsequent scratch writes to byte values in authentic JP Track 02.
The scratch-flow analyzer was also corrected to parse the instrumenter's
decimal event sequence correctly; its 90/90 joins now report 3–5 event
distances. The r20 wrapper still rejected the package without indexed
`$40E1`; active-map selection, pose, tile meaning, and rendering remain
unproven. See the [lookup report](../source-lock/theron-disassembly/theron-jp-ae66-map3-lookup-correlation-20261202.md)
and [r20 trace report](../source-lock/theron-disassembly/theron-jp-map-reader-caller-scratch-observer-20261202.md).

The native source layer now exposes the bounded `$AE66` lookup as three
opaque bytes for authentic JP Track 02. The real-media regression verifies
the captured index `$1F` outputs `$3C/$63/$18` for both observed X inputs.
No gameplay consumer uses the values; active-map, pose, and rendering remain
unresolved. See the [source-correlation report](../source-lock/theron-disassembly/theron-jp-ae66-map3-lookup-correlation-20261202.md).

**Latest JP state-only capture (r21, 2026-12-02):** the generated first-person state replay passed the A1A9 verifier (2,176 rows, 17 calls), the A1B7 verifier (340 writes / 17 complete 20-byte transfers), and scripted input verification for `right@61` and `up@181` at 554 polls, including two non-System-Card reads. The package is rejected because the media variant and stage-3 record were unknown, CD source/loader-writer traces and map-reader contexts were absent, and the main-RAM trace truncated at its per-offset cap. Mednafen logged an attempted `TQJP.sbi` open; however, the local authentic archive contains no SBI and its CUE does not reference one, so the warning’s significance is unverified. Close-time VRAM/VCE/VDC snapshots have no VDC-I/O receipt or paired in-game frame. This is state-only instrumentation evidence, not cold-loader or gameplay evidence. See the [r21 report](../source-lock/theron-disassembly/theron-jp-state-only-r21-consumer-capture-rejected-20261202.md).

**US standard-PCE source-map follow-up (2026-12-02):** an isolated run summary reports two authentic US state replays with 64-byte contexts at `$5999`, `$599D`, and `$C208`; each context has seven repeated Track 02 candidates. I independently rechecked the source bytes and all seven raw offsets for each window against authentic US Track 02. The save states and raw traces are unavailable locally, so runtime MPR mapping and trace counts remain provisional. Both packages were rejected for incomplete cold-route provenance. This does not establish a selected load source, gameplay consumer, JP/PCE Fast equivalence, or native parity. See the [US source-map report](../source-lock/theron-disassembly/theron-us-map-reader-consumer-instruction-source-map-20261202.md).

**Latest state-only map-reader follow-up (r20, 2026-12-02):** both scripted
input events passed verification, and the scoped trace classified 623 reads to
candidate Map 0 and 30 reads to Map 3. It also joined 90 `$AEC0-$AEC2`
scratch reads to their latest preceding writes. Three analyzer invocations
produced identical output (SHA-256
`a596c0b3c73bf55ba4af163d3e0f32ab3864c3d95d7d9e2382655a27bbf46ea5`).
The full capture package was rejected because the indexed `$40E1` dispatch was absent; the emulator-created
save remains rejected by Firestaff's zero-preview-dimension check. Return
addresses `$0D08/$0D0A`, active-map selection, party pose, and scratch-consumer
semantics remain unresolved. This is reference instrumentation evidence, not
accepted gameplay or native-parity evidence. See the [r20 caller/scratch
report](../source-lock/theron-disassembly/theron-jp-map-reader-caller-scratch-observer-20261202.md)
and [combined trace report](../source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md#map-reader-callerscratch-observer-follow-up-r20-package-rejected).

**Bounded consumer-context tooling (2026-12-02):** the updated PCE Fast
instrumenter records 64-byte instruction windows at `$5999`, `$599D`, and
`$C208`. `scripts/verify_theron_map_reader_consumer_context.py` checks trace
sequence, MPR-to-PC mapping, all required sites, per-site truncation, and exact
byte candidates in authenticated JP or US Track 02. Enable it with
`THERON_CAPTURE_PCE_FAST_MAP_READER_CONTEXT_VERIFY=1` for the capture wrapper.
The authentic-media state-only r22 loops passed this verifier; repeated source
offsets remain candidates and do not resolve loaded occurrence or cold-loader
provenance.

**Handoff-oriented cold capture (run 7, 2026-12-02):** run 7 replayed the authentic
JP MODE1/2048 CUE for 240 seconds through frame 3,101. The 1,311-row decision
stream, all 1,311 joined branch-successor rows, and the 45-row return-follow
join `$EC05 → $2CCA → $2CD1 → $4000` passed their bounded checks. All 11
scripted events were applied and followed by a System Card controller read,
but there were zero non-System-Card polls. `$E209`/`$E11D`, CD IRQ callbacks,
and the game-owned handoff were absent; the wrapper rejected the full package.
This verifies BIOS input consumption only, not game input, launch, gameplay,
or T900 semantics. See the [run 7 report](../source-lock/theron-disassembly/theron-jp-bounded-return-follow-run7-20261202.md),
[run 5 report](../source-lock/theron-disassembly/theron-jp-bounded-return-follow-run5-20261202.md),
[run 4 report](../source-lock/theron-disassembly/theron-jp-bounded-return-follow-run4-20261202.md),
[earlier rejection](../source-lock/theron-disassembly/theron-jp-t900-consumer-trace-rejected-20261202.md),
and [Theron TODO](../../TODO-theron.md#2026-12-02--trace-the-jp-system-card-game-handoff-after-run-7).

**Earlier exchange-operand capture (run 2, 2026-12-02):** the corrected
instrumenter/verifier produced 1,237 `$E1C2` comparisons and 74 `$E1E8` scan
rows, but the scan verifier incorrectly assumed Y indexing. Source opcode
`B2 EC` is `LDA ($EC)`, so those historical scan rows remain invalid. A
corrected v2 observer, verifier, and fixture have since been implemented and
the authentic pointer-read recapture is documented in the [v2 report](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-v2-capture-20261202.md).
The source-decision, branch-successor,
and 45-row return-follow checks also passed. All 10 input events emitted in
this 240-second run were verified at BIOS `$E4C5` polls, but event 11 was not
emitted. `$E209`, `$E11D`, CD IRQ callbacks, and game-owned polling were absent;
the wrapper rejected the full capture. Only the `$E1C2` comparison rows retain scoped reference evidence; the
invalid `$E1E8` scan rows establish no operand or device semantics.
See the [run 2 report](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md),
[run 1 correction report](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run1-rejected-20261202.md),
and [trace-tool contract](../source-lock/theron-syscard-branch-successor-trace-tool-20261202.md#optional-exchange-operand-observer).

**Latest callback-branch capture (run 1, 2026-12-02):** the 2,625-row decision and 1,314-row branch verifiers passed. Exclude its 74 historical `$E1E8` scan rows: opcode `B2 EC` is `LDA ($EC)`, without Y indexing. Only 1,237 `$E1C2` compare joins retain scoped evidence. The corrected v2 operand observer/verifier use the pointer address; CI passed for the corrected implementation at its code-tested revision; an authentic v2 capture now verifies 1,237 compare joins and 74 pointer reads in three loops. The full wrapper rejected that run after only 8 of 11 inputs, and game handoff remains open. The trace observed `$E166 → $E168`, `$E16B → $E16D`, and `$E166 → $E176`; all 11 inputs ended at System Card polls, with none at a non-System-Card poll. The return-follow verifier found no `$E209` or `$E11D`. After a stale verifier copy was corrected, scoped validators passed individually, but the full wrapper was not rerun. A separate source check matched 2,081 target-follow fetch rows in `$4000-$40E3` to authentic JP Track 02 bytes. This reference capture does not establish handoff or gameplay. See the [run 1 report](../source-lock/theron-disassembly/theron-jp-syscard-callback-branches-run1-20261202.md), [run 2 operand report](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md), and [callback trace contract](../source-lock/theron-syscard-branch-successor-trace-tool-20261202.md#callback-boundary-branch-extension).

**Earlier broad JP reference boundary (2026-12-01):** the schema-v3 System Card decision trace completed uncapped at 3,893 rows across 16 PCs. Separately, the v6 bootstrap-follow trace reached its 8,192-row cap at BIOS `$FCC2` after `$4046`, with 2,081 fetched windows in `$4000-$40E3` matched to authentic JP Track 02 under MPR2. The v2 return-follow capture source-mapped `$EC05 → $2CCA → $2CD1 → $4000` and joined `$4000` to a same-run bootstrap receipt. `$E209` and `$E11D` were still absent; the package also failed the frame-2,880 guest-input gate. Lazy N/Z flags prevent the logged P field from resolving BNE outcomes at `$E1C4/$E1EA`. These reference results do not prove the BIOS handoff or gameplay. See the [decision/return-follow report](../source-lock/theron-disassembly/theron-jp-syscard-decision-v3-cold-capture-20261201.md) and [v6 capture report](../source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md).

**Next cold capture:** use the run 7 BIOS receipts, run 1 callback and
target-follow source joins, and run 2 operand/source joins
to investigate the command/status sequence and controls needed to reach a
game-owned poll. Run 2 emitted 10 of 11 planned inputs, all verified at BIOS
polls; runs 1 and 7 verified all 11 at BIOS polls. Keep the narrow `branch-successor`
decision scope and return-follow trace enabled. Acceptance
still requires the `$E209`/`$E11D` handoff and a game-owned input receipt. See
the [run 7 report](../source-lock/theron-disassembly/theron-jp-bounded-return-follow-run7-20261202.md)
and [Theron TODO](../../TODO-theron.md#2026-12-02--trace-the-jp-system-card-game-handoff-after-run-7).

**Current summary: 2026-12-04.** This is the maintained evidence overview for
Theron native runtime and reference captures. Historical source-lock reports
retain their original capture dates and are not additional current status
summaries. Start with [project status](../PROJECT_STATUS.md), the
[Theron TODO](../../TODO-theron.md), and the [documentation index](../DOCUMENTATION_INDEX.md).

**Initial JP first-person state-only input traces, r4/r5 (2026-12-02):** two
emulator-created save-state replays verified scripted inputs at `$44C1` and
exercised the instrumented map-reader sites. Their reader-context rows hit
the 4,096 sample cap; neither recorded a movement-command or movement-state
write. The state inspector rejects the save because preview dimensions are
zero. These traces do not establish movement, active-map selection, a
pose-bound tile read, or rendering. See the [trace report](../source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md).

The original expanded reader-context loops (r7–r9) included `$50E4/$50E7/$50E9`.
In 682 of 902 bounded nearby output/read pairs per loop,
the captured A:X result matches a following map-array read address. This is a
candidate pointer-output join only; active-map identity, party pose, movement,
and renderer output remain unbound. The same traces reached the 4,096 context
cap. Details and hashes are in the [follow-up report](../source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md#expanded-reader-context-follow-up-three-loops).
All 682 matching addresses fall inside the authentic Map 0 and Map 3 spans;
Map 1 and Map 2 were not read in these bounded runs.

The start-frame-focused r10 capture covered the scripted UP interval before
reaching its shared 4,096-row cap. A per-PC quota update was then confirmed in
three fresh loops (r11–r13): each retained 1,005–1,013 rows at every one of
the six reader/store PCs without truncation. In frames 175–301, all three
matched 238 of 314 nearby output/read pairs; their map-array reads fell in
authentic Map 0 and Map 3 spans. These are candidate address-production
joins only. Active-map identity, pose binding, movement semantics, and
rendering remain open. See the [three-loop quota report](../source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md#per-pc-context-quota-follow-up-r11r13).

The runtime `$4FA7` callee is separately disassembled from state-mapped MPR2
bank `$68`; its entry has seven Track 02 projection candidates. This does not
bind its load path or caller-data semantics. See the [state-mapped callee
report](../source-lock/theron-disassembly/theron-jp-state-mapped-4fa7-callee-20261202.md).

Three caller-filtered loops also verify the `$44E7` A + Page1 `$00` result as
MPR3=`$74`, followed two shared trace events later by a map-array read through
that bank. The immediate reads target Map 0; separate Map 3 reads occur at
`$AE66`. Bank `$74` holds all four map arrays; active-map selection and pose
binding remain unproven. See the [MPR3 helper report](../source-lock/theron-disassembly/theron-jp-state-mapped-44e7-mpr3-helper-20261202.md).

The newer r17–r19 capture attributes each of 64 Map 3 reads per loop to the
separate `$AE66` site. Its `ADC $6DF6,X` entry prefix is uniquely matched to
the authentic JP Track 02 projection, while the full runtime window is not.
The observed A/X values address `$6DFD/$6DFF` inside the source Map 3 range.
This establishes a distinct Map 3 read path, not active-map selection, pose,
or tile-render semantics. See the [state-mapped `$AE66` report](../source-lock/theron-disassembly/theron-jp-state-mapped-ae66-map3-read-20261202.md)
and the [combined trace report](../source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md#caller-filtered-mpr3-helper-follow-up-r17r19).

The authenticated-address analyzer classifies each retained r17-r19 trace as
1,327 Map 0 reads and 64 `$AE66` Map 3 reads, with no Map 1/Map 2 or unmatched
addresses. The two Map 3 addresses correspond to candidate cells `(12,0)` and
`(12,2)` in the source array. The movement-context instrumenter now captures
`$AE66`'s stack value as an unverified return candidate and observes reads and
writes at `$AEC0-$AEC2`. Its initial full TRV2 build exposed misplaced hooks in the separate
indirect-jump-follow patch (`WrMem` and the `ROL` macro). The contextless patch
was replaced with a count-checked, idempotent source-anchored installer. Three
patch-only loops passed, and the full PCE Fast build compiled, linked, and
installed on TRV2. Fresh r20 input verification passed both planned events; the
trace records 623 Map 0 and 30 Map 3 reads plus 90 scratch-byte writes and 90
matching reads. The full wrapper rejected the package because no `$40E1`
indexed dispatch occurred. `$0D08/$0D0A` are still unverified return
candidates, and scratch-consumer semantics remain open. See the
[caller/scratch observer report](../source-lock/theron-disassembly/theron-jp-map-reader-caller-scratch-observer-20261202.md).

**Earlier JP input-replay result (2026-12-01):** the authentic v4 cold replay
scheduled 22 controller events and recorded 1,058,336 input reads through
frame 11,624 before timeout. The clean upstream Mednafen 1.32.1 PCE Fast
build passed bounded status, callback, I/O/RAM, decision, bootstrap, and C852
window validation. The decision trace had 6,305 rows; bootstrap and
target-follow traces reached their 65,536- and 128-row caps. The input
verifier still found no controller-port read exposing the frame-2,880 mask
before the next event. The `$44C1/$44D2` reads expose mask `0001` in the later
polling window but do not fill the missing frame-2,880 read or establish a
downstream consumer. The launch verifier found no `$E11D` branch. The replay
proves neither complete input consumption nor gameplay. See
the [replay report](../source-lock/theron-disassembly/theron-jp-boot-exchange-input-replay-20261201.md)
and [Theron TODO](../../TODO-theron.md#2026-12-01--repair-and-rerun-the-jp-boot-exchange-input-trace).

**JP save-state attempt (2026-12-01):** an isolated PCE Fast run against the
authentic JP CUE produced a 96,471-byte autosave (`.mca`, SHA-256
`e7c398a4daf0c77f68e6553e907834d70533c0db9188d745053c36fafadd1e24`). The
before/after screenshots show the opening landscape/story sequence, not the
first-person dungeon HUD. The source-locked state inspector rejects the file
because its preview dimensions are empty or exceed the supported limit. A
separate earlier r5 screenshot appears to show the first-person dungeon HUD,
but it is not tied by a capture receipt to authentic media, that emulator
session, or this save state. A separate cold authentic-media PCE Fast run did
reach the first-person HUD after a scripted input sequence. Its input-read
trace hit the configured cap, its rank sidecar contains no candidate rows,
and it produced no accepted save state. See the [visual checkpoint report](../source-lock/theron-disassembly/theron-jp-first-person-visual-checkpoint-20261201.md).
The next rank capture must preserve complete guest reads and pair the HUD with
an inspector-accepted state before state-only tracing.

**Latest cold-capture audit:** two isolated authentic US cold runs sent RUN
and Button I through the System Card, including four-second host holds. The
BIOS input trace saw active-low values `$37` and `$3E`, but neither run
observed `$E11D`, a game-owned poll, or a skill-rank candidate window. A
separate scripted replay applied all four scheduled events, then failed the
controller-consumption check because the Button I mask was not read before
the next event. These are failed cold-start attempts, not gameplay or rank
evidence; extending the hold did not change the handoff boundary. Do not send
rank actions until a game-owned menu is established. The capture wrapper has
an opt-in PCE Fast branch-successor trace for `$E11D`, `$E1C4`, `$E1EA`,
`$E166`, and `$E16B`. Its bounded verifier checks actual next PCs, BIOS
mapping, shared event order, and joins each row to a preceding source-checked
decision instruction. Run 5 exercised the earlier v1 scope. Callback-branch
run 1 exercised the v2 callback extension and passed the scoped decision,
branch, exchange-operand, return-follow, bootstrap, status, callback-state, and
I/O/RAM verifiers. It recorded 1,314 joined branch rows, including
`$E166 → $E168`, `$E16B → $E16D`, and `$E166 → $E176`. A later independent
source check matched 2,081 target-follow fetch rows in `$4000-$40E3` to
authentic JP Track 02 bytes. All 11 scheduled inputs
were read by System Card polls, with zero non-System-Card polls. The first
wrapper check stopped at a stale TRV2 copy of the decision verifier; after
updating that copy, the individual validators passed, but the full wrapper was
not rerun. `$E209`/`$E11D` and game-owned polling remain absent, so handoff and
gameplay remain unverified. See the [run 1 capture report](../source-lock/theron-disassembly/theron-jp-syscard-callback-branches-run1-20261202.md),
[trace contract](../source-lock/theron-syscard-branch-successor-trace-tool-20261202.md),
and [current task](../../TODO-theron.md#2026-12-02--capture-the-system-card-callback-return-branches).

A follow-up isolated diagnostic applied a five-second Run event at frame 960.
It timed out with BIOS status polling and no `$E11D`, game-owned poll, or rank
window. The run is diagnostic only and adds no gameplay evidence. Continue
tracing the source-bound command and input path while retaining the bounded
branch-successor scope and input-consumption check; see the [Theron TODO](../../TODO-theron.md#2026-12-02--capture-the-system-card-callback-return-branches).

**System Card decision update (2026-12-01):** the v4 sidecars show `$EA4D`
reading `$1801=$04`, `$EA50` writing `$04` to `$2259`, and `$E162` reading
`$2259=$04` before `$E176`, but do not explain why the device returned `$04`.
The decision trace/source verifier covers `$E166/$E168/$E16B/$E16D/$E172`,
`$E174/$E176/$E17C` and service checks through `$E209`; focused checks passed
three loops. An earlier authentic capture hit the 8,192-row decision cap and
observed `$E206` once but no `$E209` or `$E11D`; see its
[historical rejection report](../source-lock/theron-disassembly/theron-jp-syscard-decision-v2-cold-capture-20261201.md).
The schema-v3 decision trace later completed uncapped at 3,893 rows. The separate
v6 capture had 3,955 decision rows, but the full package was rejected because
`$E209` and `$E11D` were absent. The wrapper stopped before checking guest-input
consumption. With lazy N/Z
flags, the logged P field cannot prove the `$E1C4/$E1EA` BNE outcomes. The
opcode-local successor sidecar captures actual destinations at `$E1C4`,
`$E1EA`, `$E166`, and `$E16B`; callback-branch run 1 joined its emitted rows to
source-checked decisions. The active gate remains a source-bound trace toward
`$E209`/`$E11D` plus a complete controller-read receipt. Keep the current
decision schema and hot-poll allowlist. See the [v6 capture report](../source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md),
[System Card exchange analysis](../source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md)
and [Theron TODO](../../TODO-theron.md#2026-12-02--trace-the-complete-system-card-return-decision).

The authenticated US Continue route now preserves Theron's original-BRAM-
verified vitals, attributes and skill experience through the Track 02 stage
roster rebuild. Its real-media stage-2 regression passed three TRV2 loops.
Class-level derivation from that experience remains open; inventory, equipment
and recruited companions continue to come from the stage roster. See the
[body-layout source lock](../source-lock/theron-original-backup-ram-body-layout-2026-09-23.md#native-cross-stage-progression-regression--2026-12-01).

Static US and JP skill-rank evaluator candidates have now been decoded from
authentic Track 02 copies. They combine persistent and temporary XP and
compare a repeatedly shifted total against 500, but category helpers, runtime
bank mapping and the consuming rank are not source-bound in a gameplay
session. Native skill-level derivation remains open pending that join; see the
[candidate report](../source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md).
The follow-up static alias audit disassembled candidate-relative JP `$5B62`,
`$5B8D` and `$CF7B` windows across all seven dungeon copies in three
reproducible loops. JP projections differ between dungeon 1 and later copies
at `$5B62`/`$5B8D`, and between dungeon 1–6 and dungeon 7 at `$CF7B`; projected
US windows also vary across copies. These raw-offset projections do not bind
live MPR/source pages or establish helper semantics. Native XP-to-rank remains
open; see the candidate report's alias audit and the
[completed work note](../../DONE-theron.md#2026-12-02--audit-static-skill-rank-helper-aliases).
An opt-in PCE Fast trace and verifier now capture bounded instruction/MPR
windows at the US and JP candidates, including registers, stack return PC,
zero-page `$B1-$BA`, and shared event sequence. Python and Bash syntax checks
pass, and the isolated TRV2 PCE Fast rebuild compiled and linked. No authentic
gameplay capture has exercised the trace. The verifier proves only the bounded
candidate window and address mapping; it does not identify bank ownership,
helper returns or the rank consumer. See the
[trace-tool contract](../source-lock/theron-disassembly/theron-skill-rank-runtime-trace-tool-20261201.md).

The latest authenticated JP state-only replay used five scripted controller
events and verified each event reached a controller read. It recorded zero
spawn-consumer/register entries, zero RNG samples, and no dungeon transition;
it does not establish movement or spawn semantics. Explicit state-only PCE
Fast autoload captures skip the cold-start System Card hook and trace checks,
as well as the combined CD/controller/HuC6260, raw-sector, input/IRQ, and
authenticated CD-to-RAM handoff checks. They still require a verified
autoload receipt and the remaining applicable trace schemas. The shell
regression checks the conditional System Card hook gates. See the
[runtime spawn capture report](../source-lock/theron-disassembly/theron-runtime-spawn-capture.md).

The native `--debug` spawn-source receipt is implemented and has now been
verified against authentic JP Rev. 1 Track 02 in three headless TRV2 Firestaff
loops. All 14 table, pointer, and zone lines in every loop matched an
independent MODE1/2352 extraction after authentic MD5 validation. Each launch
loaded four native source dungeon levels; a separate authentic DM1 FM Towns
control emitted no Theron receipt. This verifies the bounded source report and its
game boundary, not original-game pointer selection, spawn/RNG behavior,
creature creation, or visual/gameplay parity. See the
[debug receipt note](../source-lock/theron-track02-spawn-debug-receipt-20261101.md).

The PCE Fast reference wrapper now supports the exact source-sector filter
`THERON_CAPTURE_PCE_FAST_EXACT_SOURCE_LBA=3674`. It gates CD data-port rows and
FIFO-origin RAM receipts before their trace quotas; CD FIFO origin tracking
continues across all sectors to preserve byte attribution. This is capture
tooling only. The earlier exact-LBA cold authentic JP active-map run enabled the filter but
recorded zero LBA 3674 reads or source-bound rows and was rejected before the game handoff.
No accepted capture has joined the LBA to a game-owned active-map or tile
consumer. The rejected run's authentic screen checkpoints show changing
publisher and landscape imagery; without a joined handoff they do not prove
gameplay or renderer ownership. See the [cold capture report](../source-lock/theron-disassembly/theron-jp-active-map-cold-capture-20261201.md).
See the [filter implementation and verification note](../source-lock/theron-jp-akutuba-exact-lba-capture-tool-20261101.md).
The data-port verifier accepts the authenticated raw BIN and MODE1/2048 ISO
projection, and can require complete LBA 3674 user-byte coverage for the
descriptor/map span; see that note for the exact command and fixture boundary.

The earlier December 1 exact-LBA active-map attempt used an isolated
instrumented PCE Fast binary and completed the bounded System Card trace
validators. It still timed out before the `$E11D` launch branch, with no CD
IRQ, LBA 3674 read, or authenticated CD-to-RAM receipt. A separate cold
boot-exchange capture later passed the System Card I/O/RAM verifier but also
stopped before `$E11D`; it recorded 256 authenticated CD-RAM write receipts
without an exact-LBA or game-owned consumer join. Neither rejected package is
gameplay evidence. The next capture must preserve a complete cold handoff and
game-owned poll before attempting the active-map join. The capped status trace
shows
`$90` recurring between `$C8`/`$D0` phases; it was not one continuous `$90`
authentic BIOS disassembly shows the `$D0` path reading from `$224C,X` and
writing the byte to `$1801`, without establishing the loop's role or command
semantics. The new source-verified
`THERON_CAPTURE_SYSTEM_CARD_IO_RAM_PC_FILTER=boot-exchange` mode preserves the
existing `run-path` contract. Schema v4 snapshots instruction-local X before
opcode fetch; this avoids stale `HuCPU.X` during the interpreter's local
register window. A second cold authentic capture passed the full I/O/RAM
verifier with 122 `$E97A`/`$E97E` pairs. Its first four indexed reads were
`$224C`/X=`$00` through `$224F`/X=`$03`, each followed by a matching `$1801`
write. The full capture package remains rejected because it did not observe
`$E11D` or reach the game handoff; the wrapper also reported no CD IRQ callback.
The same `run@480:300` input was verified at the System Card `$E4C5` poll with
active-low `$37`, but the verifier observed no game-owned poll. BIOS flow
`$E11B` → `$E14C` read `$2259=$00` and later `$04`, then took
`$E166` → `$E176` → `$E179`/`$CC17` and reached `$E95E` status polling without
`$E11D`. A separate no-input cold control was rejected before any System Card
`$1800` read and does not test the `$E174` return. The RUN capture's 256
authenticated CD-RAM write receipts are not yet joined to an exact LBA or
game-owned consumer. See the
[System Card exchange analysis](../source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md).

Everything below this maintained summary is a dated capture and tooling
runbook. Historical results retain their original scope and may refer to
earlier diagnostic paths; they do not supersede the current parity boundaries
above or the linked project status and TODO pages.

An authentic US standard-PCE save-state comparison maps all four US Akutuba
arrays from the hash-verified Track 02 projection into `HuC.SysCardRAM`.
Saved MPR3 selects physical page `$74` in CPU window `$6000–$7fff`; this
establishes the saved guest mapping, not which resident map is active. Two
older movement-trace read addresses align with map-0 source bytes under that
mapping, but the trace did not preserve MPR at each read. The active selector,
pose-bound tile consumer, and render update are still unbound. See the
[US state map binding](../source-lock/theron-us-authentic-standard-pce-state-map-binding-20261101.md).

The current native regression build also passed eight selected US/JP
real-media and input CTests in three consecutive loops (24 executions):
regional Track 02 source checks, JP fresh start, US BRAM Continue, JP
later-dungeon runtime, and both regions' keyboard/SDL input routes. The longer
SDL route includes mouse-panel and touch input, movement, wait, champion
selection, and the US item interaction sequence. These tests establish those
bounded routes only; they do not close the gameplay-parity gaps below. A separate native macOS Debug run of the US event-loop suite passed three consecutive times against hash-verified authentic Track 02 (MD5 `f23601102138f87c33025877767ebf76`; 348.13 seconds total); see the [run receipt](../source-lock/theron-native-sdl-input-real-media-20261101.md). A newer authentic US cold Drator replay exercised the independent instruction
window and observed `$C852` → `$C85E` `JSR $5039` → `$5039` in order. Its
first five `$C852` 512-byte windows match US Track 02 at raw offset `$A3AD2`;
the live `$5039` bytes (`44 05 86`) differ from the old static stage-two
candidate. The wrapper rejected the package because live `$45C3` windows did
not match retail Track 02 and multiple trace quotas were reached. See the
[ordered call-window report](../source-lock/theron-disassembly/theron-us-c852-runtime-call-capture-20261101.md). A separate authentic JP
PCE Fast save-state-only run exercised the `$3879` trace patch after the
wrapper accepted the JP MODE1/2048 Track 02 identity. The shared trace still
reached 8,192 rows before recording `$C852`; it recorded JP `$C85E` as opcode
`$A6` at physical `$0D285E`, with no `$5039` execution. Disabling the optional
`$44D2` detail did not prevent the broad shared cap. The new independent
`<trace>.c852-runtime-window` sidecar remained at zero rows and the receipt
reported `not_observed`, which is the expected result when no `$C852` hit
occurs. It records the first `$C852` plus 128 following instruction dispatches
with PC/opcode/operands/register/MPR state, independent of the broad quota. The
wrapper accepts the JP MODE1/2048 ISO identity `62a39bbf43415c9739c41c2481080a49`. Set
`FIRESTAFF_THERON_DISABLE_44D2_TRACE=1` to omit that optional detail when
reproducing the capture. This state-only JP result does not prove a cold handoff or gameplay semantics;
the US call path is covered by the separate bounded trace described above. An earlier local US attempt lacked intervening authentic tracks and was
rejected at Track 03. A later capture used the complete archived US track set
and reached the Drator route; see the ordered call-window report for its
source-validation failure and trace limits.

For the separate T900 item-progression gap, the real-data quest-name regression
now lists five ground-linked records whose type index matches the local
quest-name index, across US/JP dungeons 3, 6 and 7. These source locations are
capture targets only; they do not establish artifact identity or a T900
consumer. See the
[ground-item index report](../source-lock/theron-t900-ground-item-index-candidates-20261101.md).

The 2026-10-31 original-game capture maps the runtime `$C852` code window to
Track 02 raw offset `$A3AD2`. The cold Drator route diagnostic reached start,
left-event and reentry, while the bounded consumer trace hit its row cap
before reentry. The wrapper rejected the package because the exhaustive BIOS
trace hit its row cap. The current next capture work is the JP active-map
source-to-consumer join above; when conducting a separate US Drator
reader-source replay, use the source-scoped BIOS mode below to bound that
replay. The existing capture also joins generated-
row publication bytes to later reads and a work-buffer copy. Enable the bounded
fetch hook with
`THERON_CAPTURE_PCE_FAST_C852_FETCH_TRACE=1`; it runs after `RdAtPC()` and
before instruction dispatch, and writes `${THERON_LIVE_TRACE_OUTPUT}.c852-fetch`
with at most 4,096 hits per observed code site. In addition to `$C852`, it
records 512-byte instruction windows beginning at the Drator row-reader
candidate PCs `$CBC6` and `$45C3`, with physical PC, MPR snapshot, registers
and `event_sequence` from the same shared counter used by the row-lifecycle
trace. These code-fetch receipts can be searched against the authenticated
Track 02 BIN to narrow repeated static occurrences; they do not prove source
ownership until the bytes match and the physical mapping is accounted for.
The `$C852` source bytes also contain a direct `JSR $5039` at `$C85E`; matching
static target bytes occur at `$5039` in the authentic US and JP stage-two
payloads. The earlier capture available when this static candidate was first
reported had no MPR2 or instruction path for the call. The latest US trace records `$C85E` and the following `$5039` dispatch with
ordered events and all MPRs, but the live target bytes do not match the static
stage-two candidate. Binding the runtime target to authentic source bytes,
then following the operand read and `$3879` path, remains open. An identity-
checked scan compared all 102 unique MPR2 `$68` instruction windows with raw
US Track 02 and Track 19 and found no contiguous 8 KiB source-page match. This
bounded scan does not rule out decoded, relocated, mixed-source or runtime-
written code. A cross-capture comparison found that none of the 102 observed
instruction windows matches the 5,064-byte `$23AD` output from a separate
authentic US run; this is not a same-session provenance join. The existing code-RAM write trace filters writer PCs to
`$1F1C00–$1F1DFF`; the reference wrapper also provides an all-writer
`WrMem()` hook for physical `$0D0000–$0D1FFF`. Set
`THERON_CAPTURE_PCE_FAST_MAIN_RAM_TARGET_WRITE_RANGE=0d0000-0d1fff`,
`THERON_CAPTURE_PCE_FAST_MAIN_RAM_TARGET_WRITE_SAMPLE_LIMIT=1048576`,
and `THERON_CAPTURE_PCE_FAST_CODE_RAM_WRITE_TRACE=1`; build with the `$23AD`
hook enabled and set `THERON_CAPTURE_HUC6280_23AD_TRACE_OUTPUT` to retain its
ordered output. The target-write sidecar includes a shared `event_sequence`
and an explicit truncation marker. The C852 patch now emits the same counter
under schema v3 and a per-run capture ID; the all-writer trace carries that ID,
configured range and sample limit. The wrapper receipt binds both sidecar hashes
and completeness counts, and the verifier requires that receipt before joining
events. Nine bounded fixtures exercise success and rejection paths; no compiled
binary or authentic cold capture has validated runtime output yet. Run
[`verify_theron_runtime_page_write_join.py`](../../scripts/verify_theron_runtime_page_write_join.py)
to compare captured fetch bytes with the latest prior physical writes; this
still leaves source-read ownership open. The exact procedure and interpretation
are in the [runtime page scan](../source-lock/theron-disassembly/theron-us-mpr2-68-runtime-page-source-scan-20261101.md),
[ordered call-window report](../source-lock/theron-disassembly/theron-us-c852-runtime-call-capture-20261101.md) and the
[static candidate report](../source-lock/theron-disassembly/theron-us-stage2-c852-call-target-5039-20261101.md).
The PCE and PCE Fast `$3879` trace-hook extension starts a bounded
128-instruction window at the first runtime `$C852` instruction and retains
the caller range, MPRs and CPU registers through later instructions that may
reach `$5039`. The complete Mednafen 1.32.1 patch-only chain applied in three
consecutive isolated regression loops; a separate patch-only pass with PCE
Fast enabled also passed. The instrumented PCE Fast emulator was built against
SDL2 2.32.10 and passed the isolated startup/runtime version check. An
authentic JP state-only run exercised the patch but hit the shared 8,192-row
cap without `$C852`; the sidecar remained header-only and the receipt reported
`not_observed`. A clean rebuild after the sidecar's independent dispatch gate
change passed isolated SDL2 2.32.10 startup validation, and a second authentic
JP state-only run again reported zero rows and `not_observed`; no `$5039`
execution was recorded. Therefore the ordered US runtime `$C852`→`$C85E`→`$5039` dispatch is now
observed in a bounded reference trace. Runtime target source ownership, data
semantics, a complete accepted handoff package and native parity remain
unproven.
Use the [US Track 02 code-window verifier](../../scripts/verify_theron_pce_fast_code_fetch_source.py)
to validate the exact media hash, opcode/window consistency, MPR-to-physical-PC
relationship and all matching raw offsets. A complete verification requires
both `$CBC6` and `$45C3` to appear and match the retail image; per-PC row
sequences must be contiguous, shared event sequences must increase, and any
truncation marker rejects the report. Multiple matching offsets remain
explicit rather than being collapsed to one source occurrence. The verifier's
regression passed three loops, and a tooling fixture using 512-byte windows
read from the hash-verified US retail BIN resolved all four `$CBC6` and three
`$45C3` matching raw offsets. These are authentic source bytes but constructed
execution rows, not a runtime capture. A later authentic run emitted live
reader windows: `$CBC6` matched retail candidates, while `$45C3` did not match
the retail image and caused the strict wrapper to reject the source report.
For an isolated US raw Track 02 replay, set both
`THERON_CAPTURE_PCE_FAST_C852_FETCH_TRACE=1` and
`THERON_CAPTURE_PCE_FAST_CODE_FETCH_SOURCE_VERIFY=1`. The capture wrapper
requires the authenticated US MODE1/2352 BIN and runs the verifier before
accepting the source report. It writes
`${THERON_LIVE_TRACE_OUTPUT}.c852-fetch-source-report` and records the report
path in the transition receipt. This strict source gate is opt-in and does
not apply to JP or MODE1/2048 ISO captures.
Correlate them with the
main-RAM consumer-read trace, which identifies data reads by reader PC and
physical mapping. `FIRESTAFF_THERON_PCE_FAST_MAIN_RAM_CONSUMER_RANGE` filters
physical data-read addresses, not instruction PCs.

The JP active map is also still unbound. A scan of 106 retained 8 KiB BaseRAM
snapshots found no contiguous copy of any authenticated Akutuba map tile array;
this negative result does not cover other RAM, packed data, or a live consumer.
An offline scan of a separate authentic JP `.mc0` state found the complete
descriptor-plus-four-map source span once at inflated offset `0x6633b` (state
SHA-256 `b4f2a06788e4723110b19892f93e8ac4aef1b5c18c6358a9fe36f1baf747b068`).
The source-locked Mednafen 1.32.1 inspector maps it to the named
`HuC.ROMSpace + 0x68 * 8192` CD-RAM variable, at page `$74`, page offset
`$091d` (physical `$0E891D`). The saved MPRs do not select page `$74`, and no
contiguous copy of a map array occurs in saved BaseRAM. The state also embeds
an RGB preview and named VCE/VDC0/VRAM/SAT variables, which form an atomic
state snapshot; they are not independently joined to the active map or party
pose. All four maps are present, so the active map remains unknown. See the
[state inspector](../../tools/inspect_theron_mednafen_pce_fast_state.py) and
[source-state report](../source-lock/theron-disassembly/theron-jp-akutuba-map-source-sector-20261101.md).
The authenticated source descriptor and all four Akutuba tile arrays map
to one raw MODE1 sector: Track 02 file sector 308 / disc LBA 3674. The
December 1 cold run enabled this exact-LBA filter but yielded no data-port
rows, so the option has been exercised without a source hit. Map 0 and
map 2 discriminating `(2,3)` bytes are at raw BIN offsets `$B10E6` and
`$B121F`. The capture wrapper supports an exact-LBA 3674 option for both
CD data-port rows and FIFO-origin RAM receipts, applying each filter before
its trace quota. No accepted authentic capture has yet used that option to
join authenticated media bytes through RAM to a consumer. Filtering rows
after capture does not reduce trace volume or prevent cap truncation. The
repeatable source mapping
is reported in the [JP Akutuba sector trace plan](../source-lock/theron-disassembly/theron-jp-akutuba-map-source-sector-20261101.md)
and can be recomputed with the
[`identity-checked planner`](../../tools/plan_theron_jp_akutuba_map_trace.py).
For a source-only view of all four map arrays, pass `--dump-grids`; it prints
descriptor values and raw bytes in `y` rows and `x` columns without assigning
semantics to unknown fields or tiles, or choosing the runtime map.
The next cold JP capture must preserve one shared event sequence from
hash-verified Track 02 descriptor/map source reads, through System Card
transfer and any `$23AD` decode, to the game-owned active selector and a tile
read at the captured party pose. Include fetched instruction bytes, logical and
physical PCs, MPRs, disc LBA/user offset, RAM destinations, and an atomic
VDC/VCE/VRAM snapshot. At `(2,3)`, authenticated Akutuba map 0 has `0x20` and
map 2 has `0x00`; use that as a map discriminator only after the runtime pose
and tile consumer are independently bound. Compare an accepted input with a
no-input control before changing movement or viewport behavior. See the
[active-map evidence boundary](../../TODO-theron.md#2026-10-30--retained-baseram-snapshots-do-not-identify-the-active-jp-map).

For a source-scoped Drator byte-consumer replay, the wrapper also supports
`THERON_CAPTURE_SPAWN_CONSUMER_PC_FILTER=drator-row`. This PCE Fast-only mode
records reads of physical `$1F093B-$1F093D` only at the observed US reader
addresses `$CBC9`/`$0DABC9` and `$45C3`/`$0D05C3`. The versioned sidecar parser
checks the data range, logical address window, PC/address pair and sequence.
The receipt remains non-semantic. A changed physical bank intentionally
produces no accepted row until a new authentic source mapping is captured.
Use this with the System Card `run-path` filter below to keep both traces
bounded; neither filter alone establishes a complete capture or gameplay.
The focused parser, wrapper and reference-patch contract checks passed three
consecutive loops; the later authentic cold US capture used this spawn filter.
The package remained rejected because the live `$45C3` source check failed and
other traces reached their caps. See the [completed tooling entry](../../DONE-theron.md#2026-11-01--add-source-scoped-drator-row-consumer-trace-filter).
Generated-row semantics remain open.

The reference capture wrapper now supports
`THERON_CAPTURE_SYSTEM_CARD_IO_RAM_PC_FILTER=run-path`. This source-scoped mode
keeps only System Card data reads at `$EA4D`, callback writes at `$EA50`, and
the callback-result read at `$E162`; the verifier checks each logical PC and
the captured instruction bytes against the hash-verified System Card image.
It also admits the observed callback target `$2259`. The default `none` mode
retains the broader trace. The filtered receipt excludes repeated `$1800`
status-poll instructions by design. It reduces trace volume but does not prove
a completed BIOS handoff or gameplay. The later authentic US capture used this
mode; its package still failed at live `$45C3` source verification and trace
caps. A future accepted cold handoff must pass the independent callback, input
and transition verifiers.

Three consecutive loops passed the focused instrumenter, streaming-verifier
and wrapper-script regressions for this mode. These loops exercise the
instrumentation and fail-closed row validation; they do not represent a game
capture. See the [capture-tooling work-log entry](../../DONE-theron.md#2026-11-01--add-source-scoped-system-card-ioram-capture-mode) and the
[System Card RUN source lock](../source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md).

The isolated 2026-10-31 authentic US cold run reached Drator `start`,
`left-event` and `reentered-event` at level `$03`, position `$02,$03`. The
rebuilt reference binary recorded 132 `$C852` fetches at physical `$0DC852`.
The first five
512-byte runtime windows have SHA-256
`c2396321541223629083719fe542d90c5ba81ad63e85af1ba9353aa339e72351`, exactly
matching the authentic US Track 02 candidate at raw offset `$A3AD2`. The
[HuC6280 disassembly](../source-lock/theron-disassembly/theron-us-c852-a3ad2-20261031.asm)
records this 512-byte source window. Later
windows vary as execution advances. This maps the captured runtime code window
to that source occurrence; it does not prove `$C852` is the generated-row
consumer or assign semantics to the row bytes. The filtered
consumer trace filled its 1,048,576-row sample limit before route reentry; the
route later reached reentry. The trace retained a same-session byte join:
writes to physical `$1F093B-$1F093D`
(`$02,$03,$00`) at events 10,644,901, 10,644,902 and 10,644,910 are followed
by reads of those bytes at events 10,644,912–10,644,914. A later PC `$45C3`
`TII $2935,$2400,$000A` reads the same offsets and values at events
10,647,071–10,647,073. The target-write trace retained 139 rows. Callback-state
verification passed with 412,791 rows (87 reads and 412,704 writes), but the
System Card I/O/RAM trace reached its 8,388,608-row cap. Its former verifier
loaded all 8.4 million rows into a list and reached about 3.2 GB RSS before it
was stopped. The current streaming verifier processed the trace with about
18 MB RSS and correctly rejected the explicit cap marker. The wrapper
completed, but the capture package is not accepted because the trace is
truncated. Iterator-mode regression coverage passes.

The generator receipt and this cold run now prove a same-session write/read
match for row offsets 6–8 and a ten-byte copy into a work buffer. The capture
does not prove that the `$C852` fetch itself reads those bytes. Keep row bytes
semantically opaque and trace the consumer's downstream use. The
streaming I/O/RAM verifier uses bounded memory but correctly rejects this
capture's explicit truncation marker. This capture does not
close the separate native
viewport gap, which still requires a same-run map/pose-to-VDC/VCE/VRAM-to-frame
join. See the
[generator source-lock report](../source-lock/theron-generator-rng-state-2026-08-21.md)
and [active TODO](../../TODO-theron.md).

A static source search now finds two compatible US Track 02 instruction
candidates for the captured Drator row readers. The `$CBC9` trace PC fits an
absolute,Y load beginning at `$CBC6`; the `$45C3` candidate is a ten-byte TII
from `$2935` to `$2400`, including workspace offsets 6–8. Each appears in
the verifier reports four matching raw offsets for `$CBC6` and three for
`$45C3`. These constructed retail-byte windows narrow the disassembly target,
but do not prove that either window was fetched during the authentic replay,
bind a unique runtime occurrence or LBA, or assign row-field semantics. See the
[reader source-candidate report](../source-lock/theron-disassembly/theron-us-drator-row-reader-source-map-20261101.md).

The complete clean-source Mednafen 1.32.1 patch chain applied in three
consecutive loops. A fresh instrumented PCE Fast build against real SDL2 2.33.0
compiled and installed, and the isolated capture-wrapper runtime verifier
passed for both compiled and running SDL versions. This clears the former
`sdl2-compat` runtime gate. The 2026-10-31 run has since reached Drator and
proved the generated-row byte reads described above; `$C852` source mapping is
resolved for the captured code window, while downstream buffer semantics
remain open. No Drator-positioned save or state artifact is checked into the repository. Use a
separately verified authentic state or reproduce the original Drator route
with hash-verified media in a new isolated profile and evidence directory; do
not reuse an occupied capture profile.

Firestaff runs Theron in its native C/SDL runtime and skips the Firestaff Run
menu and System Card on direct launch. Authentic JP fresh-start and US
Continue routes reach loaded dungeons. The native input panel has bounded
keyboard and mouse regressions for movement, champion selection, wait, and
US pickup/reselect/drop; USE command effects remain unverified. The standard
route dispatches to the Theron facing-cell `THERON_CMD_USE` door attempt, while
the T900 item consumer and retail door actuator remain unbound. Normal Theron
input bypasses the shared M11 DM1 item-use function. See the [routing boundary
report](../source-lock/theron-native-use-item-routing-boundary-20261202.md).
Native JP M11 rejects the authentic empty BRAM, while positive JP progress restoration remains
untested. Current claims are bounded routes, not complete gameplay or visual
parity.

The 2026-11-01 source update admits the eight creature-pointer records and
five regular-spawn zone records from authenticated US and JP full-ISO
projections. Each decoded record matches its regional raw Track 02 BIN, and
native ISO dungeon startup now binds those records. The first five pointer
records' source-relative offsets (`$0058`, `$00D7`, `$0102`, `$0129`, `$0150`)
resolve in order to the five authenticated regular-spawn zone records in both
US and JP data; the remaining three pointer offsets are zero. This is an
authenticated static table join only. It does not establish runtime pointer
selection, category meaning, a spawn consumer, RNG, creature generation, or
combat. See the
[ISO projection source lock](../source-lock/theron-track02-spawn-record-iso-projection-20261101.md).

On 2026-10-31, a clean macOS Debug/SDL3 build passed three repetitions each of
the authentic USA and Japanese Rev. 1 native SDL input suites. These runs
verify event dispatch and bounded state changes; they do not close original
mouse-hitbox, rendered-frame or complete retail-input parity.

The Theron CUE resolver now permits same-stem `.ogg` substitutions only for
CUE-declared `.wav` audio tracks. A focused three-run regression confirms that
such an audio alias remains accepted and that an OGG cannot satisfy a missing
Track 02 data file. This protects media admission; it does not verify CD-DA
playback or audio parity.

## 2026-10-31 — matched JP state-only comparison records candidate transfers

Three PCE Fast replays from the authentic Akutuba F5 state recorded the same
Button II+UP guest reads followed by `$C1FC` TII transfers from `$20B4` into
candidate bytes `$2040/$2041`. Three matched Button II-only controls recorded
no such transfer and retained the prior values. The input-conditioned
transfer repeated, but active-map identity, position semantics, collision
behavior, and any rendered effect remain unproven. VRAM snapshots differ in
two action repetitions, and all six runs report `transition=missing` with no
authenticated CD-to-RAM receipt. This is reference evidence only; it does not
establish native gameplay parity. See the
[state-only comparison](../../parity-evidence/verification/theron_v1_jp_state_movement_input_compare_20261031/README.md).
The same `$C1FC` TII is associated in the source-locked teleporter analysis
with copying destination coordinates. A follow-up three-run trace records an
identical 128-instruction context into `$C1FC`, including a `$C1D6` call/return
and conditional fall-through. This bounds the dynamic path but does not
source-bind the tested fields, establish the routine's gameplay purpose, or
identify the active-map object. The movement-versus-teleporter question stays
open. See the [control-flow capture](../source-lock/theron-disassembly/theron-pce-fast-tii-control-flow-20261031.md).

## 2026-10-31 — corrected input-gated PCE Fast VRAM trace captured

The complete reference-only Mednafen trace patch chain applied in three
isolated regression loops, and the corrected instrumented PCE Fast binary
built and installed on TRV2. The callback passes guest-visible
`pce_jp_data[index]` to the gate. A bounded authentic JP Akutuba-state replay
then recorded the scripted UP at guest PC `$44C1`, port `raw=0010`, event
sequence `58758`; its first gated VRAM commit follows at shared event sequence
`58761`. The capture wrapper validated the V5 trace schema, 4,096 contiguous
commit rows, same-frame input receipt, and close-time snapshots. Its
state-only mode marks cold System Card checks not applicable because autoload
bypasses that path.

The transition receipt remains `missing`; no cold-start CD-to-RAM handoff,
map binding, semantic VRAM interpretation, visible input effect, causality,
or renderer/Firestaff comparison is established. This verifies gated trace
capture only and does not change native Theron support or parity status. See
the [source-locked capture report](../source-lock/theron-disassembly/theron-jp-pce-fast-input-gated-vram-trace-20261031.md)
and [Theron TODO](../../TODO-theron.md).

## 2026-10-31 — JP title-menu four-second Button I hold visibly advances

An isolated cold Mednafen 1.32.1 PCE Fast run used hash-verified JP Rev. 1
Track 02 (MD5 `b7afb338ad31be1025b53f9aff12d73a`) and System Card 3.0 (MD5
`ff1a674273fe3540ccef576376407d1d`). On the title menu, a four-second Button I
hold with NEW GAME selected opened file selection; a second four-second hold
with FILE 1 selected entered the Akutuba story screens. Twelve one-second
Button I presses with release intervals reached the first-person dungeon.
This visibly confirms the reported long hold for the JP retail title route.
A Mednafen `.mc0` save state was created in the isolated profile; it is an
emulator snapshot, not in-game BRAM. The screenshots and state remain outside
Git. The capture does not provide a joined game-owned input/CD-loader receipt,
completed stage, positive BRAM, native timing, or Firestaff parity. See the
[source-locked route and artifact hashes](../source-lock/theron-jp-four-second-title-action-capture-20261031.md).

## 2026-10-31 — native Debug direct launch bypasses Firestaff's Run menu

An isolated macOS Debug build launched the native Theron title/startup path
directly from authentic US Track 02 data without showing Firestaff's Run menu
or booting a PC Engine System Card. The `--boot-probe` receipt remained in the
startup phase with `levelLoaded=0`; this is a launch-boundary check, not a
loaded-dungeon or gameplay result. The existing JP fresh-start and US Continue
tests remain the evidence for reaching native dungeons. See the
[source-locked launch note](../source-lock/theron-native-debug-direct-launch-20261031.md).

## 2026-10-31 — authentic JP empty BRAM at native startup

The native M11 startup integration pairs authentic Japanese Rev. 1 Track 02
with the captured empty JP SRAM (BRAM). The file has a valid container and
body layout but a zero campaign byte, so M11 correctly withholds Continue and
keeps the new Akutuba route unchanged. The integration passed three TRV2
Debug loops and verifies that neither source file changes. This is a negative
empty-slot boundary only: no authentic progressed JP BRAM is available, so
positive JP Continue/save round-trip and retail JP save compatibility remain
unverified. See the [source-locked save-body report](../source-lock/theron-original-backup-ram-body-layout-2026-09-23.md)
and [`DONE-theron.md`](../../DONE-theron.md).

## 2026-10-31 — cold JP emulator route reaches Akutuba but saves no progress

An isolated Mednafen 1.32.1 PCE Fast profile booted the authentic Japanese
Rev. 1 disc from cold media, held RUN for four seconds at the System Card
prompt, selected New Game and the first file, advanced the Akutuba story
screens, and reached the first-person dungeon. The profile was kept separate
from Firestaff data. Its only 2,048-byte `.sav` output has SHA-256
`de8e415730226a1f0e39666b1ea291b6abec07bcaeb7223dc33ea01a71f89eaa` and
MD5 `dbdedb0ec809227b289c2bc5b18b9c9d`, exactly matching the already
verified empty JP BRAM. No stage-clear or progressed BRAM was produced. The
screenshots and emulator state remain in the private TRV2 Theron evidence
store and outside Git. They are reference artifacts, not Firestaff output or
parity evidence. The
cold route confirms the long RUN hold and New Game navigation, but not a
game-owned input trace, stage completion, positive save/Continue, or native
rendering parity. Continue by completing the original Akutuba stage and
validating any resulting BRAM before using it as positive-save evidence.

## 2026-10-31 — JP PCE Fast poll-to-RAM event ordering

Three isolated emulator runs replayed `up@61:120` from an authentic JP
Akutuba F5 dungeon state. The PCE Fast trace binds the scripted mask and
controller slot to the same-frame active-low guest read at `$44C1`
(`raw=0010`, `value=3e`). A further three UP runs from the same exact state
and three neutral controls compare the `$2912` main-RAM consumer: each UP run
records `$D334` reading `00`, `$D349` writing `10`, then `$D334` reading `10`;
the controls show no `$D334` or `$D349` access. The v2 verifier rejects
ambiguous module/slot/mask records and validates the shared order: poll event
2342, `$D334` read event 3000, `$D349` write event 3001, and later `$D334` read
event 3023 in each UP run. This is an event-order join, but does not prove the
poll caused the write. `$2912`'s meaning, party movement, and screen effect
remain unproven. See the [guest-read
receipt](../source-lock/theron-disassembly/theron-jp-pce-fast-scripted-input-receipt-20261031.md)
and [same-state comparison](../source-lock/theron-disassembly/theron-jp-pcefast-input-state-compare-20261031.md).

A separate follow-up UP/neutral pair from the authenticated wall-facing F5 state
also reproduces the `$D334` read → `$D349` write → `$D334` read sequence; it
is distinct from the earlier three-UP/three-neutral event-sequence comparison.
The authenticated F5 pose faces a wall: separate UP,
neutral, and DOWN screenshots retain the same front wall, and the bounded
observer records no `$C1FC` TII or `$2040/$2041` position write. This is a
blocked-wall observation, not a gameplay or renderer result. A later matched
directional replay observed repeatable candidate-position transfers, but
active-map identification, collision semantics, and a screen join remain
open. See the [comparison](../../parity-evidence/verification/theron_v1_jp_state_movement_input_compare_20261031/README.md)
and the historical [blocked-wall
probe](../source-lock/theron-disassembly/theron-jp-up-input-latch-blocked-wall-probe-20261031.md).

## 2026-10-31 — authentic JP and US native routes pass a macOS Debug build

A fresh isolated macOS Debug configuration built the native Firestaff target
and its Theron real-media CTest integrations. JP fresh-start passed against
hash-verified original Track 02, and US Continue/save passed against
hash-verified US Track 02 plus the authentic Ak-Tu-Ba-complete BRAM. The tests
isolate user-data paths and check that their original media inputs remain
unchanged. This confirms bounded native startup/save routes on macOS; the JP
loaded-dungeon diagnostic used `FIRST_FLOOR_FALLBACK` and does not satisfy the
current source-bound playable-entry gate. The tests also do not establish
retail presentation parity, complete campaign behavior, or the missing cold
game-owned handoff. Detailed hashes and scope are in
[`DONE-theron.md`](../../DONE-theron.md).

## 2026-10-31 — historical capture and renderer checkpoint

The supported Firestaff route remains native C/SDL. Authentic US Continue
evidence reaches dungeon 2. An earlier Japanese fresh-start diagnostic reached
a loaded dungeon with `FIRST_FLOOR_FALLBACK`; it does not pass the current
source-bound playable-entry gate for Theron’s retail start coordinate and
heading. These observations establish bounded host/game-data paths, not a
source-bound retail renderer. The production viewport still needs a same-run join from
authenticated Track 02 map identity and party pose through game-owned VDC/VCE
registers, VRAM/BAT and rendered output. A matched no-input reference frame is
also required to separate display animation from state-driven scene changes.

The available original-reference evidence that can be promoted today is
narrower: a Japanese dungeon capture shows host mouse motion moving the retail
hand cursor, but does not establish guest coordinates or click semantics. The
US save-state route records raw mouse input reaching guest reads and candidate
command-consumer activity, but does not bind the raw bit to Button I or to a
committed party movement or viewport change. The Japanese close-time RUN trace
ends in System Card BIOS. A newer cold US trace records one `$E009` dispatch. A follow-up validates
all three scripted inputs at System Card controller polls, but observes no non-System-Card
poll, runtime CD source-read join, or authenticated CD-to-RAM handoff. It does
not establish a game-owned handoff, title-menu action, or gameplay input
semantics. See the [returned-mask capture report](../source-lock/theron-disassembly/theron-us-cold-scripted-input-returned-mask-20261031.md).

A separate authentic JP state-only code-follow trace reaches `$D515`, but its
indexed record yields `$FF` and branches around the `$D530` call to `$D588`.
It has one controller event at `$44D2`, no mouse-coordinate receipt, and no
cold CD-to-RAM provenance; the seven identical Track 02 copies remain
ambiguous. The next pointer trace must produce the `$D530` → `$D588` path and
join its result to the Button-I consumer before native world clicks can be
enabled. See the [branch-boundary report](../source-lock/theron-disassembly/theron-jp-d515-alternate-branch-boundary-20261101.md).

A separate US saved-state PCE Fast run loaded its existing state and recorded
scripted input-apply events. Its shared input trace contains 1,354
short-format rows at `$44CA/$44DB`, all reporting `raw=0000`; because standard
PCE and PCE Fast instrumentation share a path and row label, these are not a
verified PCE Fast read receipt. RAM, VRAM, and SAT differ from the control
snapshot, while VCE and VDC state match; those changes are not joined to a
received input, party pose, map cell, or display consumer. This proves neither
action semantics nor game ownership and cannot supply a tile mapping. See the
[saved-state input boundary report](../source-lock/theron-disassembly/theron-us-state-scripted-input-boundary-20261031.md).

Instrumented Mednafen builds are diagnostic reference tools only; none are part
of Firestaff's shipped runtime. A successful emulator build or input-delivery
receipt does not by itself establish original-game behavior or native parity.
Do not substitute fixture tile mappings, synthetic screens, or edited save
states for these missing real-data joins. See the [Theron TODO](../../TODO-theron.md),
[source-locked capture notes](../source-lock/theron-disassembly/), and
[native platform status](../PLATFORM_STATUS.md#therons-quest) for the current
work order and detailed evidence.

For replay-input captures, the default guest input-read trace window is
8,388,608 rows, the wrapper's existing maximum. This keeps late scripted
events from appearing in the host sidecar after the guest-read trace has
capped; set `THERON_CAPTURE_INPUT_TRACE_LIMIT` explicitly to request a smaller
bounded window. Hitting the limit still requires treating later guest reads as
incomplete.

## 2026-10-31 — authentic US PCE mouse-input capture boundary

The preserved US gameplay state (MD5 `f17f377df210b4a3ae904a13fb85a7f0`)
loaded in standard PCE in the earlier capture build; PCE Fast rejected its
serialization format in that build. A later instrumented PCE Fast binary
(MD5 `cdef1c8ebe6ec3248ea19559cdd13fe3`) reports a successful load of the same
state. Its scripted-input trace is still inconclusive because every guest
input-read record reports `raw=0000`; see the [saved-state input boundary
report](../source-lock/theron-disassembly/theron-us-state-scripted-input-boundary-20261031.md).
The earlier successful standard-PCE replay used authentic US Track 02 MODE1/2352 media (MD5
`f23601102138f87c33025877767ebf76`) and the verified System Card. The state
already contains dungeon-bank bytes `$20DA=01`, `$20DB=00`.

One neutral capture and three repeated captures with raw mouse-button mask
`0x01` held for 60 updates were made from that exact state and media. All three
held-input captures agree on close-time RAM and command-consumer stream. The
input trace records 60 scripted updates and 60 guest device reads. The command
consumer reads logical `$2905=$50` twice at PC `$D34D` in the instrumented
listing; across the 473 reads, these are dispatch observations, not a decoded
game action. Close-time RAM differs from neutral in 24 bytes, while VRAM, VCE,
SAT and VDC snapshots match the neutral capture. Known candidate position
bytes `$2031`, `$203F`, `$2040`, `$2041`, and pointers `$2E3B`/`$2E7B` are
unchanged. A separate motion-only probe latched hardware delta `x=-10`, but
did not change those bytes or the close-time display snapshots.

All replay validations end `transition=missing`: loading the save state skips
the original CD-to-RAM transfer, so no authenticated runtime media-origin
receipt exists. These captures establish guest mouse-read and command-consumer
activity only. They do not bind mask `0x01` to Button I, prove movement or an
item action, identify a target, establish a game-owned pose/map join, or verify
rendering/parity. The [source-locked capture report](../source-lock/theron-disassembly/theron-us-pce-mouse-held-command-capture-20261031.md)
records artifact hashes and the full evidence boundary.

Capture tooling fixes are also retained: optional BRAM arguments are now added
only when a verified filename exists, avoiding macOS Bash `nounset` failure;
the PCE Fast TIA zero-page instrumentation patch is opt-in. The isolated
patch-only pipeline passed three loops, and the instrumented PCE Fast build
passed the SDL 2.32.10 runtime check. Mednafen remains a diagnostic reference
tool and is not part of Firestaff's native C/SDL runtime.

Three fresh TRV2 patch-only runs applied the normal-PCE instruction-start
consumer trace sequence through selected-record and guest-input instrumenters.
The instruction PC and physical mapping are captured before opcode fetch, and
the fetched opcode is latched afterward. The instrumented Mednafen 1.32.1 PCE
build and install succeeded. Controller-patch dry-run and compiled mouse parser
checks each passed three loops. A subsequent cold US capture recorded one
`$E009` dispatch. A follow-up cold run validates three scripted inputs at System Card controller polls; no
game-owned poll or runtime CD source-read join was observed. This is bounded
input-delivery evidence only; native runtime evidence and parity gaps are
unchanged. See the [returned-mask capture report](../source-lock/theron-disassembly/theron-us-cold-scripted-input-returned-mask-20261031.md).

## 2026-10-31 — PCE Fast capture tooling repaired

The isolated reference-capture wrapper previously failed under macOS Bash
`nounset` when its optional authentic-BRAM argument list was empty. The wrapper
now adds that Mednafen option only when a verified BRAM filename exists. The
PCE Fast build also applies its expensive zero-page TIA tracing patch only when
the corresponding opt-in trace flag is enabled; the complete patch-only
pipeline passed three isolated loops, and a PCE Fast instrumentation build
passed the real SDL 2.32.10 runtime check.

The earlier PCE Fast build rejected the preserved US state's serialization
schema, while a later instrumented PCE Fast binary reported successful loading
of the same state. The shared input trace remains ambiguous as described above.
No game media, save state or raw capture was committed.

## 2026-10-31 — cold System Card RUN callback remains before game handoff

The authentic Japanese cold `run@480:300` capture records one System Card
`RUN` event and no `SELECT` event. Shared-sequence I/O and RAM observations
bind `$1800=$C8`, `$1801=$04`, the resulting `$2259=$04` store, and the BIOS
branch `$E166->$E176`. No `$E174`, `$E11D`, `$E130`, or `$E209` receipt or
confirmed game-owned handoff appears. This identifies the callback byte and
BIOS path only; it does not assign meaning to `$2259` or demonstrate title
menu input or gameplay. See the [source-locked report](../source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md#2026-10-31-r5-callback-and-transfer-boundary)
and [100-instruction System Card listing](../source-lock/theron-disassembly/theron-system-card3-ea3b-20261031.asm).

The native Continue and fresh-campaign evidence below is independent of this
reference-only System Card trace.

## 2026-10-31 — authentic BRAM Continue reaches native dungeon 2

The native `theron_v1_m11_real_bram_continue` integration test passed three
TRV2 loops with authentic US Track 02 and the authentic Ak-Tu-Ba-complete
Backup RAM image. It verifies source-backed campaign and Theron stat restore,
Continue focus and acceptance, next-dungeon/Soul Room progression, forcefield
admission, and three native floor moves. A separate 10-frame CLI boot-probe
with no input remained at the title; it does not exercise Continue. The native
test is not a paired retail comparison and leaves the full-screen renderer and
later quest/save paths unresolved. See the dated result in
[`DONE-theron.md`](../../DONE-theron.md).

Firestaff runs Theron's Quest in its native C/SDL runtime. Mednafen is used
only as an external reference instrument for authentic original-game behavior
and data capture; it is never part of the shipped runtime or a substitute for
native Firestaff gameplay.

## 2026-10-29 — PCE mouse motion visibly moves the original cursor

A cold authentic Japanese Rev. 1 Mednafen PCE Fast run switched port 1 to the
emulated mouse at the dungeon. Two screenshots with host-mouse positions 150
screen pixels apart differ only in a 41×51-pixel box around the original hand
cursor. This confirms visual cursor motion in the original game. It does not
identify guest coordinates or prove what a click does: the probe has no
command or state-transition receipt, and the later click's black viewport is
inconclusive. See the
[source-locked capture note](../source-lock/theron-disassembly/theron-jp-mouse-pointer-motion-20261029.md).

## 2026-10-29 — cold Japanese reference route reaches dungeon view

A fresh Mednafen 1.32.1 `pce_fast` run opened the authentic Japanese Rev. 1
disc without loading a save-state. It showed story pages, a fade and then a
first-person dungeon after six separate 250 ms Button I presses. This
supersedes the earlier r1 capture's stopping point: a dungeon screenshot is
now available, but the r2 run did not include an instrumented guest-input,
CD-to-RAM, or command receipt. A separate mouse-mode capture confirms that
host-mouse motion moves the original hand cursor; neither screenshot sequence
proves the guest coordinates or click behavior. Mednafen reported the SBI
sidecar missing, and the full headered System Card image was unavailable. The
retail manual documents D-pad cursor movement and Button I actions; it does not
document physical mouse input. These captures do not prove the transition's
source provenance, gameplay behavior, or Firestaff parity. The private
screenshots, log and hash manifest remain outside Git in the TRV2 Theron
evidence store.

The separate [cold mouse-mode Run trace](../source-lock/theron-disassembly/theron-jp-cold-mouse-run-trace-20261029.md)
records Run and Button I at the original System Card poll, but the game
handoff still lacks CD IRQ and loader receipts. Mednafen also logged the
Japanese SBI sidecar missing; its role in the missing handoff is unknown.

## 2026-10-29 — authentic Japanese stage-message advancement captured

A cold Japanese Rev. 1 reference run used original Track 02, the canonical
headerless System Card 3.0 body, and the original SBI sidecar without loading
a save-state. Three real screenshots capture the Ak-Tu-Ba stage card, its
first story page after Button I, and a later page after another short Button I
press. The active-low Button I poll value `$3E` is present in the controller
trace. This proves one visible story-page transition after controller input.
It does not show hero selection or a dungeon, and it does not establish native
parity. The full headered card image was unavailable. Private evidence,
including hashes, remains outside Git in the TRV2 Theron evidence store.

## 2026-10-26 — PCE Fast captures default to a close-time snapshot signal

The reference capture launcher now defaults PCE Fast to `TERM` unless the
caller explicitly selects another shutdown signal. In an isolated TRV2 probe
using the authentic Japanese Rev. 1 disc and preserved gameplay state, `TERM`
reached Mednafen's `CloseGame` boundary and wrote complete 8 KiB main-RAM,
64 KiB VRAM, VCE, SAT and VDC-state snapshots. The prior PCE Fast `INT`
default did not exit that older instrumented binary before the bounded force
kill and therefore produced no snapshots.

This selects a reliable reference-capture shutdown path only. It does not
assign meaning to any captured RAM byte, prove a party pose or movement, or
alter Firestaff's native runtime.

## 2026-10-26 — native launch does not expose the System Card Run menu

Firestaff's Theron launcher consumes a hash-verified Track 02 image and enters
the native C/SDL startup/runtime path. It does not boot a PC Engine System Card,
display its `RUN` menu, or require a controller-button hold to cross that
firmware screen. System Card menus and their hold timing remain reference-only
capture evidence and are not part of the shipped game flow.

The native route may still present source-backed Theron title, stage-selection,
and Soul Room states when a fresh game requires them. It may enter a loaded
dungeon only through a verified Track 02 level/party handoff. Firestaff must
not replace those states with a guessed party, position, or level merely to
shorten startup; full direct-to-dungeon launch needs an authenticated initial
party-and-level receipt.

## 2026-10-26 — five-second cold-start RUN is delivered but remains System Card-only

An isolated `pce_fast` reference capture used the authenticated Japanese Rev.
1 disc and verified System Card 3.0 with `run@9600:300`: a five-second RUN
hold beginning at reference frame 9,600. The scripted-plan and
controller-read receipts both passed. The active-low RUN mask appeared in 414
controller reads during the hold, but every witnessed poll belonged to System
Card PC `$E4C5`; no non-System-Card poll followed.

The run also produced close-time PCE Fast RAM, VRAM, VCE, SAT and VDC-state
snapshots, plus source-bound CD data-port reads. It produced no raw-sector
span, SCSI command, authenticated CD-to-RAM origin receipt, CD IRQ, or game
`$E009` dispatch. The capture helper therefore rejected it as
`transition=missing`. This proves delivery of the requested long RUN hold to
the original controller path only. It does not prove a Theron title/menu
action, game launch, dungeon admission, or native runtime parity. Raw capture
artifacts are discarded after the summary is recorded.

## Bounded cold CD-read trace options

The PCE Fast reference wrapper leaves the CD data-port trace at its historical
65,536-row all-source cap by default. A cold source-join capture may set
`THERON_CAPTURE_PCE_FAST_CD_DATA_READ_START_AT_TRACK02=1` to record only
source-valid data-port reads whose LBA falls inside the selected Track 02, and
`THERON_CAPTURE_PCE_FAST_CD_DATA_READ_TRACE_LIMIT` to choose a cap from 65,536
through 1,048,576 rows. The wrapper records both values in its transition
receipt. This filter applies only to that diagnostic sidecar; separate
CD-to-RAM, CPU, VDC and VCE traces keep their own bounds and meanings. It does
not prove a CD-to-RAM consumer or screen mapping until those receipts are
joined in the same cold session. The 2026-10-29 Japanese cold capture and its
limits are summarized in the [filtered Track 02 capture note](../source-lock/theron-disassembly/theron-jp-cold-track02-filtered-input-20261029.md).

## 2026-10-24 — authentic runtime input comparison remains inconclusive

## 2026-10-26 — frame-windowed PCE Fast replay still has no gameplay receipt

An isolated replay from the preserved authentic Japanese dungeon state used a
five-second Button I hold followed by held UP and RIGHT inputs. The replay
plan, application records, and non-System-Card controller reads agreed for all
three events. A bounded movement-context window starting immediately before
the directional events captured the original CPU's input-latch, data-read and
runtime-state activity, but no observed movement-command write followed either
direction. This is evidence of controller delivery only. It does not identify
a party coordinate, map, movement outcome, or renderer input, and does not
authorize native dynamic rendering. The private reference build and capture
artifacts were discarded after analysis; no game media or state was committed.

Three isolated PCE Fast captures on TRV2 loaded the same preserved Japanese
gameplay state, authentic Rev. 1 Track 02, and the verified System Card. A
scripted UP event and matched LEFT/RIGHT events each reached the non-System
Card controller poll at HuC6280 PC `$44D2`. The LEFT and RIGHT captures retained
identical party-RAM trace hashes and identical candidate bytes at `$2031`,
`$203F`, `$2040`, and `$2041`; no authenticated CD-to-RAM receipt or CD IRQ was
observed. The close-time VRAM hashes differed, while LEFT and RIGHT VDC state
and VCE hashes matched. With no VDC write trace or proven RAM field semantics,
those VRAM differences cannot be attributed to party movement. This confirms
input polling only; it does not establish movement, a map-to-graphics binding,
or dynamic-renderer parity.

The captures and bounded receipts were kept in a private TRV2 task cache and
removed after analysis; no game media, savestate, BIOS, or raw memory image was
added to the repository.
The reproducible capture entry point is
`scripts/capture_theron_mednafen_live_trace.sh` with
`THERON_CAPTURE_AUTOLOAD_STATE`, `THERON_CAPTURE_REPLAY_INPUT_SCRIPT`, and
`THERON_CAPTURE_MEDNAFEN_MODULE=pce_fast` set against authentic local media.

For a narrow follow-up probe, `THERON_CAPTURE_PCE_FAST_MOVEMENT_CONTEXT_MAIN_RAM_RANGE`
accepts one inclusive physical-RAM range as `first-last` hexadecimal addresses.
It records only writes in that range with the executing PC and MPR map. The
range is disabled by default; selecting one produces provenance evidence, not
field semantics or permission to enable dynamic rendering.

The bounded movement-context sidecar records the reference frame and the full
MPR0--MPR7 map for every observed input-latch or runtime-state write. This
makes a future same-session capture auditable against its scripted controller
event and executing physical bank. The sidecar is provenance evidence only:
it does not make a RAM field semantic, identify a Track 02 source offset, or
permit Firestaff to enable dynamic rendering.

## 2026-10-24 — authenticated screen snapshot renders; world pairing remains open

Three TRV2 Firestaff `--debug --boot-probe` loops accepted authentic US Track
02 and a hash-allowlisted VDC capture bundle. Each produced identical native
320x200 source and presented frames with 35,452 non-black pixels. This proves
capture admission and screen-space rendering in Firestaff. The captured image
is a frozen authentic frame: the boot probe had `gameTick=0`, no movement, and
the original screen has not been joined to Firestaff's loaded dungeon or party
coordinates. It is not evidence of dynamic dungeon rendering or visual/gameplay
parity. The receipt and reproduction command are recorded in
[`theron_v1_authenticated_snapshot_render_receipt_20261024`](../../parity-evidence/verification/theron_v1_authenticated_snapshot_render_receipt_20261024).

The follow-up native route reached party `(2,3,dir1)` and `gameTick=17` while
presenting the same frozen frame hash. This pose match remains a candidate
only: the capture's map/level fields are not source-joined to Firestaff's
world. The production renderer still needs an authenticated live
square-to-screen/material binding before it can replace the snapshot with
state-driven gameplay. Mouse hit regions likewise remain unavailable until
that native view exposes meaningful controls.

## Earlier 2026-10-24 — native menu input reaches the dungeon, one presentation path was black

A local macOS Debug build ran Firestaff's native C/SDL application with
authentic Japanese Rev. 1 `TQJP02.bin` copied from the user's TRV2 data
directory into the ignored local game-data directory. Firestaff's own SDL
script input selected a stage, opened the Soul Room, moved its cursor to the
forcefield entry, and entered a loaded dungeon. All three repeated runs
reported `level-loaded=1`, map 0, party `(1,0)`, `THERON READY`, and nonzero
game ticks and rendered frames. The reported champion count varied between
one and two. Measured intervals reported `game-ticks-per-sec=2.80–3.00`,
`game-frames-rendered-per-sec=4.99–5.19`, and
`game-frames-presented-per-sec=4.99–5.19`. The Firestaff-presented 1600x1000
capture remained black (SHA-256
`160ee7a7f88cd678205f9aceced67995f35203c647f6fc71ec104f556bdcd733`). This
verifies native startup, input, dungeon admission, and tick/render loop
activity, but not visible playability. The scripted inputs were discrete
key-down events and did not verify a continuous four-second hold in the
native runtime. No
emulator was used to run Theron. The next parity work is to bind authentic
graphics, palette, and tile mapping into the production native renderer.
The US/JP Stage-2 `$46B8` palette callers and their regional VCE routines are
now source-bound across raw MODE1/2352 sectors, including a shared 64-byte
payload written at VCE index `$E0`. The command stream's screen association
and matching graphics/pixel route remain unproven; see the
[palette source note](../source-lock/theron-stage2-static-vce-palette-20261024.md).

An opt-in PCE Fast write trace is available for the source-bound routine window
`$1F1C00–$1F1CFF` and physical RAM `$0D0000–$0D1FFF`. Enable it with
`FIRESTAFF_THERON_PCE_FAST_CODE_RAM_WRITE_TRACE_SUPPORT=1` when building the
instrumented reference binary, then `THERON_CAPTURE_PCE_FAST_CODE_RAM_WRITE_TRACE=1`
on a PCE Fast capture. It records the CPU logical and physical write addresses,
active MPR values, instruction PC, registers, and a shared event sequence,
capped at 65,536 records. The hook reports open/write errors and capture validation
rejects missing or invalid trace receipts. This instrumentation is for reference captures only;
output remains untrusted for native rendering until matched to authentic code,
source bytes, and a later gameplay/render transition. See the
[decoded-buffer bit-reader note](../source-lock/theron-disassembly/theron-us-decoded-buffer-bit-reader-20261029.md).
Consumer reads can be bounded with
`THERON_CAPTURE_MAIN_RAM_CONSUMER_SAMPLE_LIMIT` (4,096–2,097,152; default
65,536). The default `$1F0000–$1F7FFF` consumer stream and an optional physical
range selected by `THERON_CAPTURE_PCE_FAST_MAIN_RAM_CONSUMER_RANGE` each have
their own limit, so early default-RAM reads cannot consume the selected range's
budget. Records identify `sample_class`; each stream writes its own explicit
truncation marker when a configured sample cap or the per-address cap drops a
read. Reaching the total cap alone does not mark a stream truncated. A truncated
stream is incomplete for absence or coverage claims. This range selects
physical data-read addresses only; it cannot select an instruction PC. To
observe an instruction address, use a bounded opcode-fetch hook at the CPU
fetch/dispatch boundary.

## 2026-10-29 — decoded-buffer read candidates

A follow-up cold USA reference capture verified the ordered 5,064-byte `$23AD`
output, then recorded 29,618 reads from that physical output span. All 5,064
output addresses were read after the final decoder write; 6,111 reads matched
the corresponding decoded byte across 3,130 addresses. The strongest reader
groups are physical PCs `$1042AB`, `$1042B2`, `$104287`, `$10428C`, and
`$1F1C3E`. This run used an earlier aggregate-cap trace binary, so its
per-stream counts were reconstructed from physical addresses; separate stream
caps were independently exercised in the preceding capture. The run did not
record a CD IRQ, `$E009` dispatch, or gameplay transition, and the last
scripted input lacked a controller-poll witness. These reads remain candidates
until their destination writes are traced into an authentic game-state or
rendering effect. See the [decoder bit-reader note](../source-lock/theron-disassembly/theron-us-decoded-buffer-bit-reader-20261029.md).

## Earlier 2026-10-24 — TRV2 headless native full-loop presentation check

Firestaff was built from source commit `d43df8905e22a207696f4439bde7afb02b808b53`
on TRV2 and run three times for 15 seconds through the native application
path with authentic Japanese Rev. 1 Track 02. Each run admitted the verified
Track 02 file and kept the SDL host loop active at about 62.5 loops per
second. The Debug perf receipts reported zero game ticks, zero rendered game
frames, and zero presented frames in every run. Firestaff's own presented
surface capture was 320x200 and black in all three runs. `SDL_VIDEODRIVER=dummy`
was required because the TRV2 session had no `DISPLAY` or `WAYLAND_DISPLAY`,
so no interactive window or input was verified. This is stronger than the
boot-probe-only startup receipt, but still does not establish visible native
gameplay. Firestaff reported that the later original graphics bank is not
captured and fallback visuals stay disabled. The next parity blocker is to
bind and decode authentic graphics data and then verify nonzero native game
ticks and presented frames. No emulator participated in these Firestaff runs.

## 2026-10-24 — current evidence boundary

An isolated Debug build from clean commit `2748eed3db4a3a9d7b1db2e1522b050440b3e0a2`
was built on TRV2 and exercised three times through Firestaff's native
`--debug --boot-probe` route with the authentic JP Rev. 1 Track 02 image. Each
run reported `phase=theron-runtime`, `levelLoaded=1`, party `(1,0,0)`, two
champions, 291 source objects, four loaded dungeon levels, and 455 nonzero
source tiles. The probe also reported `frames=0` and `runtimeTick=0`. This
confirms a clean native build and bounded startup/data admission; it does not
confirm interactive gameplay, dungeon drawing, or parity. The isolated source
and build directory was removed from `/dev/shm` after the three loops.

The Oct. 24 pit safety change was then built from a checksum-verified source
snapshot on TRV2. The real-media `theron_v1_track02_dungeon_loader` test passed
three loops against authentic US Track 02 MD5
`f23601102138f87c33025877767ebf76` and JP Track 02 MD5
`b7afb338ad31be1025b53f9aff12d73a`. Each loop found 18 authentic pit-target
party-actuator occurrences per edition and retriggered each 128 times; the
queue retained one equivalent pending occurrence and the target source tile
stayed unchanged. The movement guard is in Firestaff's native C path and runs before
creature combat. No authentic active creature was co-located with a pit, so
that conditional interaction remains untested. The full native Firestaff
binary was also rebuilt and launched three times with `--debug
--boot-probe --theron-native jp`; each reached `theron-runtime`, but reported
`frames=0` and `runtimeTick=0`. This demonstrates startup only, not gameplay,
pit semantics, or dungeon rendering parity.

Three current-source Firestaff `--debug` runs on TRV2 passed with authentic JP
Rev. 1 Track 02 (MD5 `b7afb338ad31be1025b53f9aff12d73a`) through the default
`FIRESTAFF_DATA` directory and `--theron-native jp`. Each reached
`phase=theron-runtime` with the level loaded, party `(1,0,0)`, two champions,
291 source objects and four loaded dungeon levels. This also verifies the
null-safe default-data path when no `--data-dir` argument is supplied. The
separate movement regression remains recorded below. The
`test_theron_v1_track02_dungeon_loader` real-media test also passed three
loops and reported pit-record candidates across all seven JP/US dungeons.
These checks establish Firestaff runtime admission and source-record
candidates only; they do not prove original-game movement, pit semantics or
visual parity.

An authentic JP Mednafen state was visibly in dungeon gameplay, but its active
map and party coordinates are not joined to Track 02. The latest isolated
autoload attempt produced raw VDC and RAM snapshots, but had no verified input
delivery, command-consumer receipt, or CD transition. The capture helper
therefore rejected the bundle as incomplete. An earlier host-key attempt
reached the PCE pad interface but did not prove movement. A separate US
cold-start attempt remained on the System Card screen. These are reference
diagnostics only; do not promote them to original-game parity. The pit
consumer remains blocked; see the
[pit evidence gap](../source-lock/theron-disassembly/theron-pit-gate-evidence-gap-20261024.md).

The fresh clean-source Oct. 24 `pce_fast` reference binary contains the
scripted-input hook. A bounded replay from the authentic JP state recorded
one non-System-Card controller poll but no matching replay-plan/event/apply
or game-command-consumer receipt, and the capture helper rejected the bundle.
This provides no evidence of movement. Before interpreting any later
reference capture, require plan, event, apply, and controller-read receipts
to agree. Firestaff gameplay continues to run in the native C/SDL runtime.

Next reference-capture work is to verify a controlled input with same-session
command-consumer, party-pose and active-map receipts, then bind the executing
pit query/caller to its physical bank and authentic Track 02 record. Keep game
media and private emulator artifacts on the operator's machine. Continue
implementing and validating gameplay in Firestaff's native runtime.

## Historical 2026-10-24 — title-action hold question

At that date, the user reported that starting from the original game's menu
required holding the selected action for several seconds. The later 2026-10-31
authentic JP capture confirms four-second Button I holds on NEW GAME and FILE 1
advance through the Akutuba story to the dungeon. This resolves the JP title
action observation. DMWeb identifies Button I as the selector but does not
specify the hold duration. No equivalent verified US title-menu hold capture
is recorded here; do not generalize the JP timing to US or treat it as native
Firestaff timing or gameplay parity.

On 2026-10-25, three additional isolated four-second RUN traces likewise
stopped at System Card BIOS controller reads rather than game-owned input or
Theron title/menu execution. They are retained only as operator-local negative
diagnostics and do not change the later positive JP title-action result.

Reference context: [DMWeb Theron's Quest edition records](../DMWEB_REFERENCE.md)
separate Japanese and US media and include original menu/gameplay references;
[Greatstone SCK](http://greatstone.free.fr/dm/) publishes a CSBWin custom
dungeon named "Theron's Quest Conversion," not retail PC Engine data. Neither
substitutes for an authenticated runtime capture of the menu input.

## 2026-09-25 — JP cold-start capture is System Card-only

The hash-locked authentic JP Rev. 1 cold full-disc capture has a VDC-I/O stream
that exactly replays its captured 64 KiB VRAM snapshot (30,453 VWR commits,
12,544/12,544 words matched). However, visual inspection shows the PC Engine
CD-ROM System Card screen, not Theron game graphics. Its 512 `$2600-$27FF`
reads are zero-valued BIOS `$CB22` reads, with no authenticated CD-to-RAM
receipt and no game transition. The bundle is deliberately not admitted by the
Theron production viewport, and it is not a Theron screenshot. A temporary
admission/CLI test was reverted after this source mismatch was identified.
Keep capture files operator-local; game-owned JP rendering remains blocked.

## Local media boundary

The PCE Fast reference-capture wrapper can optionally record HuC6260 VCE
color-table data writes alongside CD data-port reads, CD RAM target writes,
and CPU-port VWR commits. Set
`THERON_CAPTURE_PCE_FAST_VRAM_COMMIT_TRACE=1` with
`THERON_CAPTURE_MEDNAFEN_MODULE=pce_fast`; the wrapper writes the VCE stream
to `<trace>.pce-fast.vce-write` when color-table writes occur and adds it to
the shared event-order JSONL. Register 4 and 5 records identify the palette
address, old/new 9-bit value and guest instruction address. The chronology
establishes temporal order only; it does not prove causal CD-to-palette data
flow, DMA writes, tile use, or world-cell mapping. A cold Japanese Rev. 1
boot/title-menu capture now provides an authentic VCE write stream with 11,592
ordered records over all 512 palette addresses. The Firestaff event-merger
parser accepts every row. A paired real runtime screenshot still shows
`NEW GAME` selected after a four-second Run hold. The private TRV2 evidence bundle remains outside Git in the Theron evidence
store. This capture used the hash-verified canonical headerless System Card 3.0 ROM
body (`38179df8f4ac870017db21ebcbf53114`) and authentic Japanese Rev. 1 Track
02 (`b7afb338ad31be1025b53f9aff12d73a`), without an autoload state. The full
headered System Card image was unavailable and the optional SBI file was
missing. This does not verify the original firmware container or reach dungeon
gameplay, and therefore does not establish Theron gameplay parity. An older
operator-local
`theron-spawn-search-r26` bundle contains a 1,024-byte VCE endpoint snapshot,
but its receipt records zero non-System-Card CD reads. Treat it as a palette
snapshot only, not a Theron dungeon palette or source-to-tile mapping.

Theron capture uses user-supplied System Card firmware, CUE/BIN and other
original media selected from operator-local storage. None of those payloads
may be committed to GitHub. The repository check is
`scripts/verify_no_original_media_tracked.sh`, and `.gitignore` provides the
same protection for normal local work.

For an exact US Akutuba source-frame comparison, provide the five authenticated
VDC bundle paths through `THERON_VRAM_SNAPSHOT`, `THERON_VCE_SNAPSHOT`,
`THERON_VDC_STATE_SNAPSHOT`, `THERON_VDC_SAT_SNAPSHOT`, and
`THERON_VDC_IO_TRACE`. Set `THERON_VRAM_CAPTURE_BMP` to Firestaff's temporary
output path and `THERON_EXPECTED_SOURCE_BMP` to the corresponding
operator-local original-Mednafen BMP. The optional real-capture test compares
the two BMP files byte-for-byte. The verified US Akutuba frame currently
matches exactly; neither that screen-space receipt nor its local reference
promotes dungeon/gameplay semantics or a public screenshot.

**Update 2026-08-09:** an authenticated VDC/VCE pair now reaches the
production Theron boot presenter. M11 installs the captured VCE palette before
presenting the indexed frame, and the boot facade admits this source-only
screen replay without unlocking generated tiles or unproven square-to-tile
semantics. The resulting frame remains diagnostic evidence: it is not yet a
README-eligible gameplay screenshot.

**Historical capture (2026-08-12).** The fresh authentic US CUE/ISO capture used
the real System Card 3.0 and the instrumented real-SDL2 Mednafen build. It
observed 161 raw sectors, 51 SCSI read commands, 25 CD IRQ callbacks, two
authenticated CD-to-RAM receipts and 32 game-main-RAM `$E009` dispatches. It
still observed zero game-owned `$E009` data reads. This is a useful bounded
result: the transport is real, while the dungeon handoff is not yet proven.

**Fresh local replay, 2026-08-13:** using the same hash-verified US Track 02
and an operator-supplied System Card 3.0, a private replay
produced 161 raw sectors, 51 SCSI read commands, 25 CD IRQ callbacks, 161
sector bindings, 47 byte-exact FIFO-to-RAM origin receipts, 4,096
source-window spawn-consumer reads, 4,608 raw RNG-window samples, and 65,536
VDC I/O writes. `scripts/verify_theron_origin_ram_receipt.pl` passed for all
47 receipts. The spawn sidecar reaches `$CC4C`, `$4644` and `$4667`, but not a
valid `$B0E5` category; the RNG sidecar is not a `$5D64/$5D6A` source join.
The replay therefore remains transport/provenance evidence only.
The raw output remains outside GitHub in private operator storage.

### Historical runtime/status checkpoint (2026-08-13; superseded)

The external-`TMPDIR` Theron regression is green: 253 selected CTest cases
passed (247 executed, six expected capture skips). With the local authenticated
fixtures, the VRAM/VCE readiness, Main-RAM consumer, and CD-state sidecar tests
also pass. These are transport/readiness gates only; they do not promote the
missing game-owned dungeon, spawn, or RNG consumers.

An additional authenticated GUI capture now proves the real BIOS Run-to-CD
Track 02 startup handoff. Its original emulator image is kept local and is
not a public Firestaff screenshot. Its complete hashes and narrow evidence
boundary are recorded in
[`docs/source-lock/theron-authentic-track02-handoff-2026-08-08.md`](../source-lock/theron-authentic-track02-handoff-2026-08-08.md).

The same real US CD route also has a local original-emulator dungeon frame;
it is not part of the public repository or README. Firestaff's Theron
runtime uses ordinary desktop controls: arrow keys or W/A/S/D for movement,
mouse button 1/2 for Button I/II, and a free mouse pointer that never hops
between objects.

README-eligible screenshots must be rendered by Firestaff itself.

At that 2026-08-13 checkpoint, the Firestaff runtime had no
`README_ELIGIBLE` Theron row. The status at that time was:
Firestaff can hash-verify JP/US Track 02 data, lock
raw bank-anchor offsets, read the authenticated US 53-entry descriptor table
from its real MODE1 user-data offset, and reach
the M11 Theron runtime, but per-entry semantic Track 02 dungeon-table binding,
broader loader parity, runtime playability proof, and reviewed screenshot
promotion are still active work.

The 2026-08-13 external-disk cold-start capture added a bounded raw window
receipt:
the real US route reached seven game-main-RAM `$E009` dispatches, nine
`$4644` preconsumer entries and 32 `$4667` helper entries after 40 raw-sector
spans. This is positive CD→RAM→HuC6280 runtime evidence. It did not reach
`$B0E5`, a dynamic `$C96B/$CC4C` return or a source-owned T700/T900 consumer,
so it does not unlock RNG, AI, attack, damage, loot, generator timing or
statistic semantics. The full boundary is recorded in
[`docs/source-lock/theron-disassembly/theron-runtime-spawn-capture.md`](../source-lock/theron-disassembly/theron-runtime-spawn-capture.md).

The loader sidecar importer accepts the literal `\\n` record separators found
in the early local Mednafen artifact. Normalization is parser-only: the source
file is still hashed as-is, and the receipt remains limited to loader
coordinates rather than semantic publication.

The same normalization is applied to the Main-RAM consumer trace and its
code-window verifier, so a transport-escaped sidecar cannot be accepted by
the loader stage but rejected later by the consumer stage.

The 2026-08-13 authenticated replay sidecar was parser-ready but remained
initialisation-only: its `$2600-$27FF` window contains 512 `$CB22` reads, all
zero-valued, with no `$C3A0` reader. Run that sidecar through the parser-only
gate with `THERON_MEDNAFEN_MAIN_RAM_CONSUMER_PARSE_ONLY=1`; the code-window
assertion remains a separate gate because this replay did not execute the
`$2c54-$2c69` window. This prevents a transport receipt from being mistaken
for a dynamic level/object consumer.

An operator-supplied raw VDC/VCE bundle can be replayed by the explicit
diagnostic capture tool when its exact receipts are present. This is a
screen-space snapshot replay path; it is not the production dungeon viewport
and does not prove a source-bound map/pose-to-render chain, square-to-tile
perspective, creature ownership, or HUD layout. The production Theron world
viewport remains fail-closed pending that evidence.

Tests and captures recorded at this historical checkpoint:

- `tier1_strict_boot_probe`: JP canonical, JP extras, and US extras reach the
  `TQR level load` boot milestone when those data paths are present.
- `theron_v1_m11_direct_launch`: M11 consumes the hash-verified Track 02 path
  without re-walking the data root and builds the bounded Theron runtime state;
  it does not establish a source-bound rendered dungeon viewport.
- `theron_v1_raw_bin_runtime_boot`: a configured user-owned `TQUS02.bin`
  layout is launched through the actual CLI, enters the source-backed Theron
  runtime, loads the first level and forms the initial party. It is a
  real-media test and SKIPs on hosts without that copyrighted file; it does
  not assert unproven later rendering, combat or dungeon semantics.
- `theron_v1_viewport_renderer` and `theron_v1_rendering`: data-free viewport,
  palette, UI-chrome, and M11 blit contracts are covered. These contract tests
  do not establish the production world renderer or authentic visual parity.
- `theron_v1_cross_route_mechanics`: synthetic runtime mechanics now cover a
  bounded movement/interact route across explicit door opening, pools, alarms, triggers,
  teleporters, pits, post-move drain, and click-route TAKE.
- `theron_v1_runtime_screenshot_readiness`: when real Track 02 data is
  present, the verifier launches Firestaff under dummy video and records M11
  runtime-probe JSON plus source/presented BMP hash receipts. Rows that report
  deterministic fallback assets are capture-path proof, not final art or
  source-bank proof. Without an explicit authenticated VDC/VCE pair the gate
  is a successful SKIP; a black fail-closed viewport is never accepted as a
  screenshot. To inspect the diagnostic screen-space replay, supply an
  authenticated VDC/VCE pair with --vram-snapshot and --vce-snapshot. This
  does not prove a production world-render route. Missing data is also
  a successful SKIP, not a failure.
- `theron_v1_track02_bank` and `theron_v1_track02_descriptor_table`: when
  real Track 02 data is present, both probes hash-gate the bank-anchor
  offsets and the 9-word little-endian stride table shape on the US ISO
  (`0x1584`) plus all three US raw BIN anchors and all three JP raw BIN
  anchors. The probes discover configured operator-supplied `TQUS02.bin` and
  `TQJP02.bin` files, while environment overrides remain available. The
  descriptor-table decoder is
  shape-driven only: it validates
  the 9-word stride sequence (entries 0x0020..0x2020, stride 0x0400) without
  claiming per-entry semantic type, dungeon-level binding, or loader
  handoff.
- `theron_v1_track02_dungeon_loader`: authenticated dungeon-text codons are
  copied into the live world as raw source words during a real US/JP dungeon
  load. This is a lossless handoff for the future HuC6280 consumer;
  `world_dungeon_text()` still publishes zero strings while control-code
  ownership and the destination renderer remain unresolved.
- `theron_v1_mednafen_vdc_io_trace`: the optional Mednafen VDC-port sidecar
  now has a strict receipt parser for its header, contiguous sequence,
  monotonic timestamp, port/register bounds and HuC6280 writer coordinates.
  The live transition receipt also records `vdc_io_writes` and requires a
  positive write count, so a header-only sidecar cannot be admitted as a
  complete transport capture. It proves only an original CPU-to-VDC write
  witness; it does not join source bytes to VRAM or open text, BAT, square, HUD
  or object semantics.
- `theron_v1_level_descriptor`: reads all 53 six-byte descriptor records from
  authenticated US Track 02 user data at UD `0x619900` and rejects a bytewise
  mismatch against the source-locked table. This is a real-data receipt, not
  a decoder for the referenced graphics blocks and not proof of dungeon-level,
  object, tile-bank or palette semantics.
- `theron_v1_runtime_screenshot_promotion_gate`: a bounded provenance gate
  that audits every row of the readiness manifest against an explicit
  README-eligibility contract (real Firestaff runtime capture, no
  deterministic fallback assets, `TQR level load` boot marker, semantic
  Track 02 loader evidence in the probe, unique source BMP sha256 per row,
  valid 320x200 presented BMP) and locks the non-promotion state until at
  least one row is `README_ELIGIBLE` AND a human reviewer promotes it from
  tracked evidence.
- `theron_v1_runtime_screenshot_promotion_checklist`: a bounded companion
  to the promotion gate that surfaces the explicit per-row review
  checklist a human reviewer must work through before any single row may
  be promoted into `verification-screens/` or `docs/compare/`, and folds
  an optional operator-local reviewer sign-off file into the audit. The
  checklist reuses the upstream promotion-gate manifest as a contract
  source-of-truth, so a contract drift in the gate fails this gate as
  well, and locks the non-promotion state until BOTH the machine
  contract AND an explicit reviewer sign-off for at least one row are
  present. Default verdict today is `REVIEW_CHECKLIST_NO_ROW_PROMOTED`:
  every readiness row still uses deterministic fallback assets and shows
  no semantic Track 02 loader evidence, so no Theron capture may yet be
  promoted into the README even if a reviewer has signed off.
- `theron_24h_readiness`: the daily readiness rollup ties the Track 02 bank,
  save/load, cross-route mechanics, runtime screenshot, dungeon progression,
  cross-slot, and M11 launch gates into one PASS/FAIL manifest so later
  screenshot promotion can start from a known-good baseline.
- `theron_v1_srm_classifier` (probe + unit test, 2026-06-25): bounded
  Save Disk manifest that detects the gzipped-deflate body dmweb's
  `community/documentation/miscellaneous.html` and greatstone page
  reference for Theron's Quest savegames, reports a clean
  `present_count=0, recognized_count=0` ABSENT manifest on the current
  host (no real `.srm` file is staged), and accepts a real `.srm`
  when one is supplied through `FIRESTAFF_THERON_SRM_DIR`. The default
  configuration uses five disk slots matching the original Save Disk
  cartridge model. The
  classifier is the bounded real-artifact counterpart to the
  synthetic `theron_v1_save_load.c` `slotN.tqsv` in-game save
  format; the two are kept separate because the underlying save
  models are different (Save Disk cartridge vs. in-game save
  format). See `include/theron_v1_srm_classifier.h` for the
  classifier contract and `docs/DMWEB_REFERENCE.md` §6 for the
  format anchor. The bounded gzip probe can inflate synthetic
  recognized payloads, and the Firestaff-only readiness envelopes can
  restore `Theron_DungeonProgression` plus party/champion body fields
  into `Theron_V1_Party`. Real Sphenx/TQ-RTC body layout decode,
  inventory/equipment import, real `.srm` promotion, and launchable
  save conversion remain out of scope and are tracked under
  `docs/FIRESTAFF_GAP_LIST.md` A3 `Savegame format (Theron .SRM)`.

These are Firestaff readiness receipts. They govern Firestaff-rendered
screenshots, not the separately labelled original-media capture documented
above. Do not add a Firestaff Theron image to the README until the
`theron_v1_runtime_screenshot_promotion_gate` classifies at least one
readiness row as `README_ELIGIBLE` AND a human reviewer promotes that specific
row from tracked evidence into `verification-screens/`. Do not use generated,
illustrated, or mock Theron images as screenshots. A green readiness row proves
the launch/capture path is alive; it does not prove semantic Track 02
dungeon-table parity, real `.srm` interchange, broader playability, or that
the captured frame is README-eligible.

The promotion gate remains the single source of truth for whether a Firestaff
runtime Theron screenshot is eligible to be promoted into public docs. Today it reports
`NO_README_PROMOTION_PERMITTED`: every readiness row still uses
deterministic fallback assets and shows no semantic Track 02 loader
evidence, so no Theron capture may yet be promoted into the README even
if the runtime-screenshot gate is green. The original-media image is labelled
separately and does not change this Firestaff-runtime verdict.

Run the focused readiness check with:

```bash
ctest --test-dir build -R '^theron_v1_runtime_screenshot_readiness$' --output-on-failure
ctest --test-dir build -R '^theron_v1_track02_' --output-on-failure
ctest --test-dir build -R '^theron_v1_srm_classifier' --output-on-failure
```

Run the promotion-provenance check with:

```bash
ctest --test-dir build -R '^theron_v1_runtime_screenshot_promotion_gate$' --output-on-failure
ctest --test-dir build -R '^theron_v1_runtime_screenshot_promotion_checklist$' --output-on-failure
```

The generated reports live at:

- `parity-evidence/theron_v1_runtime_screenshot_readiness.md` — geometry
  and hashes only, screenshot bytes operator-local until promotion.
- `parity-evidence/theron_v1_runtime_screenshot_promotion_gate.md` — row
  classification against the eligibility contract and the current
  `NO_README_PROMOTION_PERMITTED` lock.
- `parity-evidence/theron_v1_runtime_screenshot_promotion_checklist.md` —
  per-row reviewer checklist with machine + reviewer sign-off verdicts
  and the current `REVIEW_CHECKLIST_NO_ROW_PROMOTED` lock.

## Native Debug probe on December 16

The current Debug build on TRV2 was run three times with
`--game theron --debug --boot-probe --script 'enter,enter,action'`.
The JP CUE route reached `theron-runtime` with `levelLoaded=1`,
authenticated spawn and Track 01 and Track 19 readiness. The US raw
Track 02 route reached the same runtime and authenticated spawn in
three runs. The probe reports the host runtime handoff. It does not
verify playable native scene rendering or complete input parity.

## Runtime teleporter tile state

The JP Akutuba source actuator at level 0, (2,3) opens its linked
teleporter after 15 world ticks in the native test. The runtime tile changes
from `B4` to `BC`, and the immutable source map retains `B4`. The matching
US source-record test also checks that the runtime tile and live teleporter
state agree after a delayed event. These tests cover the bounded event
consumer. Original timer allocation identity and full scene parity remain
open.

## Source-bound scene and input checks

The native scene checks now cover the three object-call entries selected
by draw gates 5–7 and the mode-zero direction branch through its external
display call. See [object calls](../theron-v1-scene-object-call.md) and
[direction processing](../theron-v1-direction-zero-source.md) for the
boundaries. Held desktop Button I is retained in the native pad snapshot.
The [activation queue reference](../theron-gameplay-activation-queue-reference.md)
also joins the original queue write and restore to the teleporter trace.
These checks do not establish complete native scene scheduling or input
parity.

The [object draw boundary](../theron-v1-scene-object-draw.md) projects
the call entry and return around the external draw. The
[descriptor](../theron-v1-scene-descriptor.md) and
[clipping prefix](../theron-v1-scene-clip-prefix.md) have separate
source checks and pinned cold-trace comparisons. The
[clipping completion](../theron-v1-scene-clip-finish.md) covers the
remainder of $C39E. The draw routines still require live state ownership.

The [teleporter departure trace](../source-lock/theron-disassembly/theron-teleporter-party-departure-20261217.md)
also binds the original linked actuator to the queued event. Native movement
now schedules the verified departure and exposes the delayed tile state to
movement and scene inputs. Automatic teleportation while standing on a newly
opened pad remains unverified in the native scene scheduler.

The host motion sampler also reads held configured SDL gamepad buttons and
axes while the game window has focus. The virtual gamepad test covers held
and released inputs. Source IRQ ownership remains a separate requirement.
