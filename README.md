# Firestaff

Firestaff is a clean-room engine for the Dungeon Master games. It reads the
original files you own, identifies each edition by its content hash and keeps
that data separate from the program.

Firestaff has bounded native routes for Dungeon Master, Chaos Strikes Back,
Dungeon Master II: Skullkeep and Theron's Quest using verified original media.
Nexus is available in the launcher and has Saturn data and asset support, but
does not yet reach playable gameplay through Firestaff. Coverage is deliberately
conservative: a route is available only when the selected edition has a
verified native handoff. Full campaign, save and visual parity remain active
work, especially for Chaos Strikes Back, Nexus and Theron's Quest.

[![CI](https://github.com/yeager/firestaff/actions/workflows/verify.yml/badge.svg)](https://github.com/yeager/firestaff/actions/workflows/verify.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

<p align="center">
  <img src="assets/branding/firestaff-logo.png" alt="Firestaff logo" width="360">
</p>

## Current status

The cross-game status pages were last broadly reviewed on 2026-12-03; the
Theron status was refreshed on 2026-12-04 with repeated native JP/US
real-media loader and input regression results. The
latest full five-card authentic-media selection check verified keyboard and
mouse selection plus default-root handoff for DM1, CSB, DM2, Nexus and Theron.
Separate real-media runtime checks reached Firestaff gameplay for DM1, CSB,
DM2 and Theron's Quest. Candidate Nexus tests verified JP/EN extracted-owner
selection and matching supplemental-disc binding, but Nexus still stops at its
Saturn title compositor gate and is not a playable route. These SDL dummy and
CLI checks do not verify native display, audio, or physical input, and do not
establish complete game parity.

Theron's latest JP first-person cold emulator replay passed three loops of a
scoped 23-event controller-poll verifier using authentic JP Rev. 1 media.
Each event was followed by a matching controller read; the witnesses include
System Card polls and four non-System-Card reads at `$44C1/$44D2` game-region
candidates. This does not establish a complete handoff, gameplay effect, or
native parity. The zero-preview state remains rejected by the normal Firestaff
inspector. See the [poll receipt](docs/source-lock/theron-disassembly/theron-jp-first-person-cold-input-poll-receipt-20261202.md)
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).
The native delayed-door dispatcher verifies both the live target and live
source actuator against their authenticated records before applying a queued
event. Its real-media regression rejects sixteen target-identity mutations and
a post-queue actuator-byte mutation; it passed three TRV2 loops. This integrity
guard does not establish retail door semantics or full gameplay parity. See the
[source-lock note](docs/source-lock/theron-delayed-door-target-provenance-20261203.md).
An exact-frame PCE Fast snapshot from a separate authentic-media cold replay
now aligns frame 3800 with its scripted-input frame and captures VDC, VCE,
SAT and rendered-surface data. The display rectangle contains a corridor-like
scene and status/control graphics, but the wrapper rejected the game handoff:
there was no `$E11D`, CD IRQ, or complete dynamic CD-to-RAM receipt set. Treat
this as an emulator display observation, not verified retail gameplay or
native-parity evidence. See the [capture report](docs/source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-cold-capture-run1-20261203.md)
and [exact-frame guide](docs/theron/THERON_EXACT_FRAME_SNAPSHOT.md).
Follow-up run 11 repeated the same frame payload and recorded the main-RAM
consumer window through later events, including 13 reads of `$20C9`; it still
does not identify the loaded source copy or field meaning. See the [run 11
report](docs/source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-consumer-run11-20261203.md).
Authentic cold run 14 used the reference-only `$D365` observer to join
`$20C9=$02` to the `CMP #$FF` flags and not-taken branch successor `$D36B`;
the wrapper and three repeated verifier loops passed the D365 join. The full
handoff was rejected without BIOS `$E11D`, CD IRQ, game dispatch or loader TII;
this does not establish gameplay or native parity. The loaded source copy
remains unknown. See the [run 14 report](docs/source-lock/theron-disassembly/theron-jp-d365-follow-cold-run14-20261203.md),
[tool contract](docs/source-lock/theron-disassembly/theron-jp-d365-follow-trace-tool-20261203.md),
and [Theron TODO](TODO-theron.md).
Cold run 18 separately joins eight authentic LBA 3740 bytes to sequential
BaseRAM writes at `$1F1809–$1F1810`; corrected disassembly identifies two
`TAI` instructions. This does not prove transfer execution, buffer meaning,
game handoff, or gameplay. See the [run 18 report](docs/source-lock/theron-disassembly/theron-jp-ram-code-source-window-run18-20261203.md)
and [source-window verifier](scripts/verify_theron_jp_cold_ram_source_window.py).
Cold run 20 repeats that source-copy join with a TII-only observer, which does
not determine whether the copied TAI instructions execute. Its broad candidate
stream hit the 4,096-row cap. A distinct `$3836` TII remains a static source
candidate. The run package was rejected because the reduced consumer quota
omitted the `$20C9` read required by the D365 verifier. This does not establish
gameplay or native parity. See the [run 20 report](docs/source-lock/theron-disassembly/theron-jp-ram-code-tii-window-run20-20261203.md)
and [observer](scripts/instrument_mednafen_theron_pce_fast_tii_source_window.py).
Cold run 21 observed both `$3809/$3810` TAI instructions but did not join
them to destination-write receipts. Run 25 fixed the physical range and joined
all 4,570 transfer rows to independent writes at event delta +1; the TAI
verifier passed three loops. The scoped D365 check passed and scripted inputs
were polled, but same-run raw BIN/LBA provenance and transfer-buffer meaning
remain unknown. The wrapper still rejected handoff (no BIOS `$E11D`, no CD IRQ,
256 authenticated CD-to-RAM receipts, `transition=missing`), so gameplay and
native parity are not established. See the [run 25 report](docs/source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run25-20261203.md),
[observer](scripts/instrument_mednafen_theron_pce_fast_tai_source_window.py),
and [verifier](scripts/verify_theron_pce_fast_tai_source_window.py).
The later run 26 source-capture attempt used the incorrect LBA 3964 filter and
was rejected; its `$EA9C` destination writes were not joined to CD reads.
The corrected code window is at LBA 3740 user offset 9, already joined to
BaseRAM writes in run 18. Run 26 adds no source, handoff, or gameplay evidence;
see its [rejection report](docs/source-lock/theron-disassembly/theron-jp-ram-code-source-window-run26-rejected-20261203.md).
The initial JP `$6A99` observer watched for instruction execution at that
address, but `$6A99` is a data-table address. Its zero PC hits in cold run 1 do
not report table reads; the run had no locator-list memory-read observer, and
the retained `$50D2/$50D6` contexts had a zero pointer under MPR2 `$80`. The
trace instrumenter now records bounded `$50D2/$50D6` reads from `$6A91-$6B02`
through MPR3 `$74`, with physical-address checks and a separate quota. This
observer change does not add capture evidence: run 1 predates it, and its
handoff was rejected. A separate autoloaded state-only trace records reads
from `$6A9D/$6A9E` through MPR3 `$74`, without establishing a cold handoff or
gameplay. The analyzer validates source bytes, effective addresses, MPR mapping
and event-order joins for new read rows. A source-bound cold trace joined to
active-map/pose consumers remains open. See the [corrected run 1 report](docs/source-lock/theron-disassembly/theron-jp-map-locator-cold-capture-run1-20261203.md),
[read analyzer contract](docs/source-lock/theron-disassembly/theron-jp-map-locator-read-analyzer-20261203.md),
[analyzer](scripts/analyze_theron_jp_map_locator_context.py),
[authentic table analysis](docs/source-lock/theron-disassembly/theron-jp-akutuba-map-index-reader-20261101.md),
and [Theron TODO](TODO-theron.md).
Authenticated-data re-analysis of two distinct cold captures (runs 17 and 18)
source-matched recurring reader code windows around candidate BaseRAM
`$2040/$2041` accesses in both traces. This does not bind the loaded source
copy or identify party-pose or active-map semantics; both traces are globally
truncated. See the [candidate-reader
report](docs/source-lock/theron-disassembly/theron-jp-candidate-2040-2041-readers-run18-20261203.md)
and [analyzer](scripts/analyze_theron_jp_candidate_pose_field_reads.py).
The follow-up static target-copy audit records repeated authentic JP caller
and target candidates, including an ambiguous `$5D5C/$5D5F` disassembly and a
variant seventh `$C160` candidate. It does not establish runtime MPR/source
ownership or pose semantics; see the [target-copy audit](docs/source-lock/theron-disassembly/theron-jp-candidate-reader-static-target-copies-20261204.md).
The audit's raw-BIN projection and all 21 static target windows are
reproducibly checked by [the authentic-media verifier](scripts/verify_theron_jp_static_reader_target_copies.py).
The r22 state was also re-read diagnostically against authentic JP Rev. 1
media: its descriptor/map span appears in HuC CD RAM bank `$74`, while
BaseRAM `$40/$41` contains `$02/$03`. These bytes remain semantically
unidentified, and the zero-preview state is not accepted by Firestaff. See
the [diagnostic follow-up](docs/source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md#follow-up-diagnostic-state-inspection-2026-12-04).
Movement-context trace V5 now records bounded instruction/register/MPR and
stack-byte contexts at ten candidate reader/callee PCs. The instrumented
reference source compiled, but no capture has used the new rows, so runtime
source ownership and pose semantics remain open. See the [observer contract](docs/source-lock/theron-disassembly/theron-jp-pose-candidate-instruction-context-tool-20261204.md)
and [Theron TODO](TODO-theron.md#2026-12-04--source-bind-the-pose-candidate-instruction-contexts).
The hardened source-window verifier checks stack mappings and the derived
return candidate before comparing contexts against authenticated media. A
separate static audit reports six conditional same-page `$4FA7` source
candidates from the authentic `$50D2` reader window; neither analysis selects
the loaded runtime copy or proves gameplay semantics. See the [verifier](scripts/verify_theron_jp_pose_candidate_context_source.py),
[`$4FA7` report](docs/source-lock/theron-disassembly/theron-jp-4fa7-same-page-source-candidate-20261204.md),
and [its verifier](scripts/verify_theron_jp_4fa7_same_page_candidate.py).
Three UP and three DOWN-control replays from that generated state record a
repeatable `$D334` → `$D534` route and `$C8` stores in the UP runs, with no
matching route or `$C8` stores in the DOWN controls. The input polls are
verified, but causality, `$C8` meaning, cold handoff, and native parity remain
unproved; see the [directional state-only trace](docs/source-lock/theron-disassembly/theron-jp-d334-c8-direction-state-only-20261204.md).
An authentic JP save-state probe also paired a frame-350 skill-screen snapshot
with a frame-340 instruction window. It shows the four Apprentice labels and
two `$D588` helper visits followed by a `$D534` store of `$06` to `$C8`, but
does not identify the memory values, connect ranks to XP, establish a cold
handoff, or prove native parity. See the [probe 17 report](docs/source-lock/theron-disassembly/theron-jp-skill-display-state-probe-20261203.md#follow-up-same-run-frame-and-instruction-window-probe-17)
and [Theron TODO](TODO-theron.md).
Probe 18 adds direct `$2E7A` and `$2E1C` RAM reads joined to two `$D588/$D59F`
helper passes in the same frame-340 instruction window. Its targeted range is
complete, while the broad consumer stream caps at `$00B4`; XP linkage, field
meaning, `$C8` write provenance, and cold handoff remain open. See the [probe
18 report](docs/source-lock/theron-disassembly/theron-jp-skill-display-memory-trace-probe18-20261203.md)
and [verifier](scripts/verify_theron_skill_display_memory_trace.py).
The Track 02 level data still does not establish Theron's retail start
coordinate or heading. Native loading labels its first-floor selection as a
fallback, and the JP cold capture did not join an active map to a party-pose
consumer. Keep that route gated until a source-bound pose is captured; see the
[start-pose audit](docs/source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md)
and [open Theron work](TODO-theron.md).
An additional exact-frame cold replay showed the authentic Japanese file
selection screen at frame 600 and a story screen at frame 2500 after its
recorded input timeline. The wrapper rejected the run without `$E11D`, CD IRQ,
game `$E009`, or a complete CD-to-RAM handoff; one late scripted input also
failed its controller-read check. These are display observations only and do
not establish gameplay, active-map identity, party pose, or parity. See the
[frame follow-up](docs/source-lock/theron-disassembly/theron-jp-title-frame-followup-20261203.md).
Cold run 6 later captured a first-person dungeon-like display at exact frame
5400 from authentic JP Rev. 1 media. All 15 long-hold inputs were followed by
matching controller and mask reads, but the wrapper still rejected handoff:
there was no BIOS `$E11D`, CD IRQ, or game `$E009` dispatch, and only 256
authenticated CD-to-RAM receipts were retained. Treat this as a reference
display and polling result, not verified retail gameplay or native parity.
See the [run 6 report](docs/source-lock/theron-disassembly/theron-jp-pce-fast-frame5400-cold-capture-run6-20261203.md).
Cold run 9, with RUN moved to frame 480, captured a Japanese story-card at
frame 2880. The snapshot receipt is frame-aligned, but the wrapper rejected the
capture: no `$E11D`, CD IRQ, game `$E009`, or accepted transition was recorded;
the filtered I/O/RAM trace covered only 2 of 30 required addresses and the
decision trace hit its row cap. This display does not prove gameplay or input
effect. See the [run 9 report](docs/source-lock/theron-disassembly/theron-jp-title-frame-cold-capture-run9-20261203.md)
and [exact-frame guide](docs/theron/THERON_EXACT_FRAME_SNAPSHOT.md).
An opt-in PCE Fast `$D349` instruction-follow hook was built on TRV2. A cold
UP run matched all 2,048 rows to seven byte-identical JP Track 02 copies and
triggered during its UP hold; a matched neutral run reached frame 4240 without
a trigger. Both full captures were rejected without `$E11D` and a completed
transition, and neither identifies a unique loaded copy or gameplay effect.
See the [tool contract](docs/source-lock/theron-disassembly/theron-jp-d349-follow-trace-tool-20261202.md),
[UP report](docs/source-lock/theron-disassembly/theron-jp-d349-up-cold-run2-20261202.md)
and [neutral report](docs/source-lock/theron-disassembly/theron-jp-d349-neutral-cold-run1-20261202.md).
The UP main-RAM sidecar also records a source-matched `$D334` read of
`$2912=$00` before the follow window and twelve reads of `$10` afterward;
the matched neutral sidecar has no such read. This does not establish a branch
outcome or gameplay effect. See the [read-correlation report](docs/source-lock/theron-disassembly/theron-jp-d349-input-consumer-read-20261202.md).

An authentic JP cold UP run 8 joins the taken `$D52C BNE $D534`, `$D534 STA $C8` fetch with A=`$FF`, direct BaseRAM write to physical `$1F00C8`, and expected `$D536` successor in one event sequence. The V5 observer ends `d4ec_descriptor_d534_store_dispatched route=bcc_direct`; 24 scripted events were followed by controller reads, which is polling evidence only. The wrapper remains blocked without BIOS `$E11D`, CD IRQ, complete dynamic CD-to-RAM receipts, and an accepted transition. A source audit found that direct zero-page reads bypassed the general consumer hook; a reference-only observer covers the direct-page macros, and a follow-up audit found and instrumented the separate SET `$F4` read path. Authentic cold run 11 confirms the observer records `$D528` pointer-byte reads at physical `$1F00C5/$1F00C6`. Run 12 exposed the 1,048,576-read ceiling before its `$D534` writes. Run 13 ended before the `$D534` writes. Run 14 used the rebuilt SET `$F4` observer in a 600-second authentic capture and retained one initial `$1F00C8` read, with no later read through the final `$D534` write at event 4,539,519. The exact target-range observer recorded one read and no truncation; broad consumer tracing did truncate at unrelated offset `$0241`. This is bounded negative evidence for this route and capture only. See the [run 14 report](docs/source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run14-20261203.md), [run 13 report](docs/source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run13-20261203.md), and [run 12 report](docs/source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run12-20261203.md). The trace does not establish loaded-source identity, input causality, `$C8` gameplay meaning, or native parity. See the [direct-page observer note](docs/source-lock/theron-pce-fast-direct-page-consumer-read-20261203.md), [run 8 report](docs/source-lock/theron-disassembly/theron-jp-d334-cold-up-run8-20261203.md), [V5 observer contract](docs/source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md), and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

Theron's latest JP cold-start System Card reference capture (2026-12-02) passed scoped decision, branch-successor, return-follow, bootstrap, status, callback-state, and I/O/RAM checks. The operand verifier's 74 `$E1E8` scan rows are invalid: opcode `B2 EC` is `LDA ($EC)`, without Y indexing. Only 1,237 `$E1C2` compare joins retain scoped evidence. The v2 observer and verifier now use the pointer address; CI passed for the corrected implementation at its code-tested revision; an authentic v2 capture now verifies 1,237 compare joins and 74 pointer reads in three loops. The full wrapper rejected that run after only 8 of 11 inputs, and game handoff remains open. A separate source check matched 2,081 target-follow fetch rows in `$4000-$40E3` to authentic JP Track 02. All 11 scheduled inputs ended at System Card polls; `$E209`/`$E11D` and a game-owned poll were absent, so the capture does not establish a game handoff or gameplay. See the [capture report](docs/source-lock/theron-disassembly/theron-jp-syscard-callback-branches-run1-20261202.md), [operand run 2 report](docs/source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md), and [readiness record](docs/theron/THERON_CAPTURE_READINESS.md). The [authentic v2 operand recapture](docs/source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-v2-capture-20261202.md) passes its scoped verifier but is not a handoff capture.

Theron map-reader analysis now has an opt-in verifier for bounded 64-byte
instruction windows at `$5999`, `$599D`, and `$C208`. It checks trace order,
logical-to-physical MPR mapping, site coverage, truncation, and exact candidates
inside hash-authenticated JP or US MODE1 sector payloads; candidates crossing a
payload boundary are rejected. The original r22 state-only loops passed the
then-current structural verifier and observed both scripted input reads. A
separate three-loop static check with authentic JP media revalidated the
reported source offsets under the stricter payload rule; the original raw
traces were not rerun. Repeated byte matches do not identify the loaded source
occurrence or prove gameplay. The save state is rejected by Firestaff's
inspector, and the broader traces remain incomplete.
An r20 source-join now matches 30 `$AE66` Map 3 reads and 90 indexed lookup
writes to authentic JP Track 02 bytes; active-map, pose, and tile semantics
remain unproven. The scratch-flow analyzer's event counter was corrected from
hexadecimal to decimal, preserving all 90 write/read joins with 3–5 event
distances. Firestaff now exposes the bounded `$AE66` lookup as three opaque
JP source bytes; the real-media test verifies `$3C/$63/$18` at index `$1F`.
Those bytes are not connected to map selection, movement, collision, or
rendering. See the [lookup report](docs/source-lock/theron-disassembly/theron-jp-ae66-map3-lookup-correlation-20261202.md),
[r22 report](docs/source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md)
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md). A focused
follow-up rechecked the static JP candidates against authentic raw sectors;
loaded-source ownership and gameplay semantics remain unproven.

Recent state-only mouse and Button I replays use an emulator-generated save.
Their pointer sidecars hit the 20,000-event cap, `$D1BE/$D1DD` read streams
remain identical across scripted inputs, and no `$D515->$D530->$D588` path
was observed. The reference instrumenter includes an opt-in, one-in-64
sampled `$D220-$D25F` mode. A state-only replay completed all 41 scripted mouse
device updates and retained 2,472 D220-only pointer rows without truncation,
but the four watched RAM writes were identical to earlier replays and there
was no cold CD/RAM handoff. These results do not establish pointer coordinates
or click actions. See the [sampled capture report](docs/source-lock/theron-disassembly/theron-jp-state-only-d220-sampled-mouse-capture-20261202.md)
and [pointer/input report](docs/source-lock/theron-disassembly/theron-jp-state-only-pointer-input-follow-up-20261202.md).

Firestaff detects real media and exposes paths only after their handoff gates
pass. Edition ownership is checked per route. Extracted Nexus JP/EN/FR owners
now use regional identity hashes, and supplemental discs must match the owner;
authentic JP and EN menu checks passed. The authentic Japanese retail CUE/BIN
layout is admitted through direct CLI and start-menu routes while retaining
the selected CUE as its media owner. Nexus still stops at the title compositor
gate and is not playable. The detailed status is kept in
[project status](docs/PROJECT_STATUS.md). The published documentation is
available at [yeager.github.io/firestaff](https://yeager.github.io/firestaff/).
The [preservation status](docs/PRESERVATION_STATUS_2026-08-11.md) is a dated
2026-08-12 snapshot; use the current status pages for today's support boundary.

| Game | Current scope |
|---|---|
| Dungeon Master | PC DOS, Atari ST, Amiga and FM Towns startup and selected dungeon routes have real-media coverage. The PC 3.4 Hall of Champions candidate panel is rendered from authenticated C040/C026 assets. Further gameplay and visual parity work continues. |
| Chaos Strikes Back | Atari ST, Amiga and FM Towns have bounded real-media runtime routes. FM Towns uses its authenticated entrance palette and MINI.DAT bootstrap state. Amiga F0107 wall ornaments now use source MEDIA720 scales and authentic C696 anchors; matched-frame, palette/light, inscription readability, floor trapdoor, and native-window intro/audio presentation remain open. Campaign and save coverage are also incomplete. |
| Dungeon Master II: Skullkeep | DOS, Amiga, FM Towns and Macintosh have real-media startup and selected runtime coverage. Amiga reaches its initial GDAT-backed M11 frame through the normal start menu with source movement covered. Broader input, save, native display/audio and dungeon-composition parity remain open per edition. |
| DM Nexus | Saturn disc parsing and source-bound MAPD decoding support a bounded render of the five authentic title planes. Firestaff does not yet reproduce the complete native Saturn title or menu. Ymir reference evidence verifies a no-save Japanese retail cold boot and a separate English-version disc-image cold boot to the native title menu; a separate Japanese New Game replay reaches the native 3D corridor viewport. The English screenshot replay matches the Ymir screenshot pixel-for-pixel, and its source join has 126 informative matches among 137 textured draws. These are emulator results, not Firestaff menu or gameplay support. Full title composition, menu rendering/control, stable gameplay, HUD and dungeon presentation remain capture-gated. |
| Theron's Quest | Firestaff runs Theron in its native C/SDL runtime. Bounded startup and loader routes consume authentic JP/US data, and US Continue reaches a loaded dungeon using matching Ak-Tu-Ba-complete BRAM; current JP fresh-start admission remains gated because its retail start coordinate and heading are not source-bound. The US stage-entry rebuild preserves BRAM-verified vitals, attributes and skill experience across the Track 02 roster rebuild, with its real-media stage-2 regression passing three TRV2 loops. This verifies bounded native routes, not full gameplay parity: class-level derivation, gameplay capture, dynamic rendering, broader input, audio and full save parity remain incomplete. System Card cold-start and emulator traces are reference evidence only; callback run 1 passed scoped decision, successor, return-follow, bootstrap, status, callback-state, and I/O/RAM checks. Its 74 `$E1E8` scan rows are excluded because opcode `B2 EC` is `LDA ($EC)`, while the observer used `pointer + Y`; and 2,081 `$4000-$40E3` target-fetch rows were later matched to authentic JP Track 02. All 11 scripted inputs ended at System Card polls; no game-owned poll, `$E209`/`$E11D` handoff, or CD IRQ was observed. This is BIOS input-consumption evidence, not gameplay. Authentic run 2's 1,237 `$E1C2` comparison joins remain scoped evidence; its 74 `$E1E8` scan rows are invalid because the observer used `pointer + Y` although opcode `B2 EC` is `LDA ($EC)`. The v2 observer and verifier now use the pointer address; CI passed for the corrected implementation at its code-tested revision; an authentic v2 capture now verifies 1,237 compare joins and 74 pointer reads in three loops. The full wrapper rejected that run after only 8 of 11 inputs, and game handoff remains open. Its full cold capture remains rejected: 10 of 11 inputs reached BIOS polls, with no `$E209`/`$E11D` handoff, CD IRQ, or game-owned poll. See the [run 2 report](docs/source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md), [trace contract](docs/source-lock/theron-syscard-branch-successor-trace-tool-20261202.md#optional-exchange-operand-observer), and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md). See [current capture readiness](docs/theron/THERON_CAPTURE_READINESS.md), the [run 7 report](docs/source-lock/theron-disassembly/theron-jp-bounded-return-follow-run7-20261202.md), and the [rank trace-tool contract](docs/source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md). Runtime helper, bank and rank-consumer evidence remains open; native class-level derivation is not yet implemented. A three-loop JP save-state autoload trace now observes active mapped Stage-2 selector execution and controller polling, but zero complete rank windows and no same-run Track 02 source-occurrence binding; the next diagnostic is the in-game status/skill display ([capture report](docs/source-lock/theron-disassembly/theron-jp-skill-rank-autoload-state-capture-run1-20261203.md)). Two latest authentic US cold retries delivered RUN and Button I to System Card BIOS polls but did not reach `$E11D`, game-owned polling, or a rank window; a scripted replay failed the Button I guest-read check. These are capture blockers, not gameplay evidence. See [current capture readiness](docs/theron/THERON_CAPTURE_READINESS.md) and the [trace-tool contract](docs/source-lock/theron-disassembly/theron-skill-rank-runtime-trace-tool-20261201.md). Source-only loaders verify all seven dungeons in both regions. Native SDL regressions cover bounded keyboard and mouse-panel movement, champion selection, wait, US sandals pickup/reselect/drop, and JP source-backed wooden-shield pickup/select/drop. The JP SDL input suite passed three native loops against authentic Track 02, including Button II+keypad 1/3 turns, and a separate keyboard-action suite passed three loops; the US SDL event-loop suite and US BRAM Continue control also passed three loops each. See the [JP input receipt](docs/source-lock/theron-native-jp-sdl-input-events-real-media-20261203.md), [US input receipt](docs/source-lock/theron-native-sdl-input-real-media-20261101.md) and [JP item-transaction evidence](docs/source-lock/theron-native-jp-sdl-item-transaction-20261202.md). Hash-verified US/JP ISO projections admit the same eight creature-pointer and five regular-spawn zone records as their raw BINs; pointer records 0–4 resolve in order to the five zones, while records 5–7 have zero offsets. This is static source metadata only; runtime pointer selection, JP category semantics, and spawning/RNG remain unverified. An earlier authenticated JP state-only replay consumed five scripted controller events but recorded zero spawn-consumer/register entries, zero RNG samples, and no dungeon transition; it does not establish movement or spawn semantics. The latest matched JP state-only UP/control pair verified the guest read at `$44C1`, then recorded 256 identical authentic-source-matched data reads per run before the map arrays; no movement-command write was observed. Movement and rendering remain unproven; see [the trace report](docs/source-lock/theron-disassembly/theron-jp-state-only-up-control-data-read-20261101.md). A static disassembly maps the unique `$50D2` code window to authentic JP Track 02 bytes, and a bounded trace observes reads from a candidate pointer-like structure in the unclassified `thing_list` tail. Its role, active-map relation and tile consumer remain unknown. Three authentic JP state-only traces recorded 1,677, 1,513 and 1,556 dynamic map-array reads across 17 source-matched byte addresses in Map 0 and Map 3; none reached the 4,096-row sample cap. A newer accepted state-only UP/control trace records same-event reader context and 946 map-array reads; one saved-state byte at `$0E8B14` differs from the authenticated BIN; audit found the original writer allowlist excluded that address, so the old zero-row result does not establish that it was unwritten. A cold run with the rebuilt isolated instrumenter reached no game handoff; loader provenance, active-map identity and rendering remain unresolved. See the [context capture](docs/source-lock/theron-disassembly/theron-jp-state-only-map-index-context-capture-20261101.md), [writer-trace audit](docs/source-lock/theron-disassembly/theron-jp-map-byte-writer-trace-audit-20261101.md), [capture report](docs/source-lock/theron-disassembly/theron-jp-state-only-map-array-read-capture-20261101.md) and [trace-tool note](docs/source-lock/theron-disassembly/theron-jp-map-array-read-trace-tool-20261101.md). The capture wrapper now skips cold System Card hook-presence checks only for explicit state-only autoload traces while preserving autoload-receipt and trace-schema validation. See [Theron capture readiness](docs/theron/THERON_CAPTURE_READINESS.md) and the [runtime spawn capture report](docs/source-lock/theron-disassembly/theron-runtime-spawn-capture.md). An authentic US Drator trace joins writes and reads of generated-row offsets 6–8 and a later ten-byte work-buffer copy. A strict verifier matches constructed 512-byte `$CBC6` and `$45C3` windows against authentic US Track 02 bytes and finds four and three possible raw offsets, respectively; this tooling fixture does not establish a runtime fetch or unique LBA/source occurrence. The `$C852` runtime window is separately source-mapped at raw offset `$A3AD2`. The bounded consumer trace hit its cap after the row reads; route reentry was recorded separately. The BIOS trace was explicitly truncated and the wrapper rejected the capture package. A later authentic JP state-only `$3879` trace hit its 8,192-row cap before `$C852`; an independent first-hit sidecar reported zero `$C852` rows, as expected, and JP `$C85E` was opcode `$A6` at physical `$0D285E` with no `$5039` execution. A later authentic US cold trace records ordered `$C852` → `$C85E` `JSR $5039` → `$5039` dispatch; the live target bytes differ from the static candidate. The wrapper rejected that package because live `$45C3` bytes did not match retail Track 02 and other traces hit their caps. An identity-checked scan found no contiguous 8 KiB page in raw US Track 02 or Track 19 matching the 102 unique MPR2 `$68` instruction windows; a separate authentic `$23AD` output also matched 0/102 windows. The next source join uses the existing all-writer `$0D0000–$0D1FFF` hook. C852 schema v3 and the all-writer trace now carry a per-run capture ID; the wrapper receipt binds their hashes, full-page range and completeness counts. The [runtime-page write verifier](scripts/verify_theron_runtime_page_write_join.py) has nine bounded fixture cases, but no authentic same-session capture has exercised it. It compares each fetched byte with its latest preceding write and does not identify the writer's source data. See the [ordered call-window report](docs/source-lock/theron-disassembly/theron-us-c852-runtime-call-capture-20261101.md) and [runtime-page source scan](docs/source-lock/theron-disassembly/theron-us-mpr2-68-runtime-page-source-scan-20261101.md). The later cold capture used the source-scoped BIOS and Drator-row filters, but still reached trace caps and failed the live `$45C3` source check. Generated-row semantics remain open. The JP Akutuba descriptor and all four source maps are located in raw Track 02 sector 308, and an offline scan found that complete 1,260-byte source span in an authentic JP `.mc0` state at inflated offset `0x6633b` (state SHA-256 `b4f2a06788e4723110b19892f93e8ac4aef1b5c18c6358a9fe36f1baf747b068`). All four arrays are present, so this does not identify the active map. The source-locked Mednafen 1.32.1 state inspector maps the bytes to HuC CD-RAM page `$74` (physical `$0E891D`); the saved MPRs do not select that page. The state embeds a preview and named VCE/VDC0/VRAM/SAT snapshot data, but no pose-bound consumer is joined. The PCE Fast reference wrapper now supports `THERON_CAPTURE_PCE_FAST_EXACT_SOURCE_LBA=3674`, gating CD data-port rows and FIFO-origin RAM receipts before their quotas while retaining all FIFO byte-origin tracking. The data-port verifier accepts authenticated raw BIN and MODE1/2048 ISO representations and can require complete byte coverage of the 1,260-byte source span; this verifies source bytes, not active-map selection or rendering. The earlier December 1 exact-LBA cold run enabled this filter but produced zero LBA 3674 rows and was rejected; a separate boot-exchange run recorded 256 authenticated CD-RAM write receipts without an LBA 3674 or game-owned consumer join. See the [exact-LBA tool note](docs/source-lock/theron-jp-akutuba-exact-lba-capture-tool-20261101.md). The JP active-map capture still requires a same-run join from authenticated Track 02 reads through map selection and a pose-bound tile consumer to atomic VDC/VCE/VRAM state. USE command effects, positive JP save restoration, later campaign play, combat, audio and visual parity remain open. See [Theron capture readiness](docs/theron/THERON_CAPTURE_READINESS.md), the [source-state report](docs/source-lock/theron-disassembly/theron-jp-akutuba-map-source-sector-20261101.md#offline-save-state-source-match-2026-11-01), and the [active-map capture chain](TODO-theron.md#2026-11-01--define-the-jp-active-map-capture-acceptance-chain). |

### Dungeon Master II: Skullkeep

DM2 has bounded native routes from four authenticated source families:

| Edition | Accepted source data | Verified runtime scope |
|---|---|---|
| DOSBox / PC English | `GRAPHICS.DAT` + `DUNGEON.DAT`; matching DOS saves are optional resume data | New Game, active runtime, movement, pits, stairs, level transitions, creatures and spell handoff |
| Amiga English | Original installer archive, read and verified in memory | M12 → SWSH/TITL → GDAT New Game → initial runtime frame and movement; receipt confirms real assets, zero core fallbacks and a visible frame |
| FM Towns Japanese | Original HME-242 ZIP/disc image; non-Japanese text uses the built-in GDAT-keyed l10n bridge | Title sequence, New Game, inventory, movement, level transitions and creatures |
| Macintosh English | Authentic retail ZIP/HFS media | New Game, active big-endian runtime, per-image movement-icon palettes, movement, stairs, level transitions and combat/creature handoff |

The shared DM2 data root may contain all four editions. Firestaff resolves a
selected version to its own source owner: the DOS `data` tree or symlink,
Amiga installer, FM Towns disc archive, or Mac archive. Original archives are
kept intact and archive members are read into bounded memory; Firestaff does
not use a sibling edition as a fallback.

The Macintosh M11 HUD loads each movement icon with its own palette from the
retail archive. The original-media New Game route verifies the HUD, movement,
stairs, level transitions and combat handoff.

### Language selection

Firestaff offers 20 interface languages: English, Swedish, German, French,
Spanish, Italian, Portuguese, Dutch, Polish, Czech, Russian, Japanese,
Korean, Simplified Chinese, Danish, Norwegian, Finnish, Hungarian, Turkish
and Indonesian. **Auto** uses the system language when it is supported and
otherwise uses English. A language chosen in the start menu or with
`--lang <code>` takes precedence over Auto.

For the Japanese FM Towns edition of DM2, Firestaff keeps the original Towns
disc as the only game-data owner. A built-in, GDAT-keyed bridge maps the
disc's authenticated text records to canonical English gettext entries, so no
PC-English `GRAPHICS.DAT` is required at runtime. The selected catalog then
applies the chosen supported language, including Swedish. Catalog completeness
is checked in CI; an unavailable or invalid catalog falls back to canonical
English rather than to text from another edition. See
[translation status](po/README.md) for the generated per-language coverage.

Focused real-media checks and their current boundaries are documented in
[TODO-dm2.md](TODO-dm2.md), [DONE-dm2.md](DONE-dm2.md),
[DM2 platform variants](docs/dm2/dm2_variants_platform.md)
and the [DM2 FM Towns wiki guide](docs/wiki/DM2-FMTowns-Guide.md).

Theron's Quest uses a DM1-like dungeon keyboard layout in Firestaff:
Up/W moves forward, Down/S moves backward, Left/Right/A/D step sideways, and
Q/E turn. Home/End and keypad 4/6 are alternate turn keys; keypad 1/3 step,
8/5 move forward and 2 moves backward. Tab selects the next living member of
the Soul Room party; G picks up a source-verified item in the facing cell; P
drops the selected source item on the party square; and U sends a USE command
for the facing object. Its effect on authentic doors and other objects remains
unverified. On the native Theron title screen, keyboard, left-mouse and mapped
gamepad accept/action inputs require a three-second minimum hold and activate
on release. This is a Firestaff host policy; it does not claim exact timing
parity with the original game.

The native dungeon view also provides a visible 4x3 Firestaff mouse panel.
Its first two rows click to turn, move and sidestep; the remaining rows select
the next champion, pick up or select an item, drop an item or send the USE
command, and wait. These host controls dispatch the same native Theron input
commands as the keyboard. They are not claimed as original PCE mouse
hitboxes: the retail game is controller
based, so clicks outside the panel are ignored until screen-space target
semantics are authenticated. Mouse motion only moves the pointer. Mouse button
2 remains Button II for cancel/back and does not advance a dungeon tick by
itself. On touch screens, a short touch is Button I and a long touch is Button
II. A recent authentic JP state-only pointer trace enters `$D515` but branches
around the `$D530` call to `$D588`; it contains no mouse-coordinate receipt or
cold CD-to-RAM provenance and does not establish world-click behavior. The
native dungeon presentation still needs a state-driven renderer, so
working input dispatch alone does not establish visual gameplay parity. The
matched JP PCE Fast `$C1FC` TII trace is input-conditioned state transfer; the
same instruction is associated with teleporter destination copying, so it
does not prove player movement. Active-map identity, field meaning, collision
and visible response remain open. See [Theron capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

### Theron's Quest runtime status

**Latest reference-capture boundary (2026-12-03):** authentic JP cold PCE
Fast run 11 reproduced the frame-3800 surface/VRAM/VCE/SAT/VDC payload hashes
and extended the main-RAM consumer trace beyond the snapshot. It still did not
verify the retail handoff: the wrapper reports `transition=missing`, and the
trace does not bind `$C9` to a unique loaded source copy or gameplay meaning.
Separately, D334 run 14's bounded `$1F00C8` sidecar retained the final
`$D534` write without truncation and recorded no later read. These emulator
observations do not establish native parity. See the [run 11 report](docs/source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-consumer-run11-20261203.md),
[run 14 report](docs/source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run14-20261203.md),
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

The v3 System Card decision trace completed uncapped at 3,893 rows across 16 PCs. The v6 bootstrap-follow capture separately recorded 3,955 decision rows and 2,081 source-matched target windows through `$40E3`. Run 4 verified the authentic MODE1/2048 ISO against all raw Track 02 payload sectors and source-mapped 45 return-follow rows through `$EC05 → $2CCA → $2CD1 → $4000`, but its broad decision and target traces capped; input consumption failed at frame 2,760. Run 5 exercised the narrow branch-successor decision scope: 1,311 decisions and all 1,311 joined successor rows passed their verifiers, and the 45-row return-follow join passed. Run 7 repeated these joins. All 11 scripted inputs were consumed at System Card polls, but no game-owned poll, `$E209`/`$E11D` handoff, or CD IRQ was observed. Neither run establishes gameplay or T900 semantics. See [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md), the [run 7 report](docs/source-lock/theron-disassembly/theron-jp-bounded-return-follow-run7-20261202.md), the [run 5 report](docs/source-lock/theron-disassembly/theron-jp-bounded-return-follow-run5-20261202.md), the [run 4 report](docs/source-lock/theron-disassembly/theron-jp-bounded-return-follow-run4-20261202.md), and the [decision/return-follow report](docs/source-lock/theron-disassembly/theron-jp-syscard-decision-v3-cold-capture-20261201.md).

The earlier authentic cold JP active-map capture (2026-12-01) enabled the exact-LBA 3674 filter but was rejected before the `$E11D` game handoff. That run recorded no LBA 3674 reads, CD IRQ callbacks, or authenticated CD-to-RAM receipts. Its changing screen checkpoints are not joined to game-owned execution and do not establish gameplay or renderer ownership. See the [cold active-map capture report](docs/source-lock/theron-disassembly/theron-jp-active-map-cold-capture-20261201.md) and [Theron capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

The accompanying System Card trace shows `$90` recurring between `$C8`/`$D0` phases, not a continuous permanent stall. Authentic BIOS disassembly shows the `$D0` path reading through `$224C,X` and writing that byte to `$1801`; command meaning remains unknown. The source-verified `boot-exchange` trace now snapshots instruction-local X. A second authentic cold capture passed the full I/O/RAM verifier with 122 `$E97A`/`$E97E` pairs. Its verified RUN event was consumed at System Card poll `$E4C5`, then BIOS followed `$E11B` → `$E14C` → `$E176`/`$CC17` into status polling without `$E11D`; the capture recorded no CD IRQ or game-owned poll. A separate no-input control did not reach System Card status reads. See the [exchange analysis](docs/source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md).

An earlier JP replay scheduled 22 events using a clean upstream Mednafen 1.32.1 PCE Fast build. V4 passed the bounded System Card status, callback, I/O/RAM, decision, bootstrap, and C852 checks, but the launch verifier found no `$E11D` and the input-consumption verifier found no controller-port read exposing the frame-2,880 mask before the next event. Later `$44C1/$44D2` reads expose mask `0001` but do not fill that missing read or establish a downstream consumer. The separate v6 capture also lacks `$E11D`; its input-consumption check was not reached. Neither capture establishes gameplay or complete input consumption; see the [v4 replay report](docs/source-lock/theron-disassembly/theron-jp-boot-exchange-input-replay-20261201.md) and [v6 capture report](docs/source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md).

A follow-up isolated diagnostic applied a five-second Run event at frame 960 and captured BIOS decisions plus controller/status traces. It timed out without `$E11D`, a game-owned poll, or rank window, so it adds no gameplay evidence. See [Theron TODO](TODO-theron.md#2026-12-01--obtain-an-inspector-accepted-jp-in-dungeon-state) for the next gate.

A three-loop static alias audit disassembled the candidate-relative JP `$5B62`, `$5B8D` and `$CF7B` windows across all seven dungeon copies. JP projections differ between dungeon 1 and later copies at `$5B62`/`$5B8D`, and between dungeons 1–6 and 7 at `$CF7B`; projected US windows also vary. These raw-offset results do not bind live MPR/source pages or establish helper semantics, so XP-to-rank remains open. See the [static candidate and alias report](docs/source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md).

The latest callback-branch run (2026-12-02) passed scoped decision, branch-successor, return-follow, bootstrap, status, callback-state, and I/O/RAM checks. Exclude its 74 historical `$E1E8` operand rows because `B2 EC` is `LDA ($EC)`, without Y indexing; only 1,237 `$E1C2` compare joins retain scoped evidence. The v2 observer/verifier use the pointer address, CI passed for the corrected implementation at its code-tested revision; an authentic v2 capture now verifies 1,237 compare joins and 74 pointer reads in three loops. The full wrapper rejected that run after only 8 of 11 inputs, and game handoff remains open. A separate source check matched 2,081 `$4000-$40E3` fetch rows to authentic JP Track 02. All 11 inputs ended at System Card polls; no `$E209`/`$E11D`, CD IRQ, or game-owned poll was observed. This is not gameplay evidence. See [run 1](docs/source-lock/theron-disassembly/theron-jp-syscard-callback-branches-run1-20261202.md), [run 2 operands](docs/source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md), and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

The earlier schema-v2 System Card decision capture hit its 8,192-row cap. The v6 capture passed its decision sidecar at 3,955 rows but did not observe `$E209` or `$E11D`. Run 7 repeated the 1,311-row decision/successor join and consumed all 11 scripted inputs at System Card polls, with no game-owned poll or `$E209`/`$E11D` handoff. Logged P values alone cannot establish lazy N/Z outcomes at `$E1C4/$E1EA`. See the [branch-successor trace contract](docs/source-lock/theron-syscard-branch-successor-trace-tool-20261202.md), [run 7 report](docs/source-lock/theron-disassembly/theron-jp-bounded-return-follow-run7-20261202.md), [run 5 report](docs/source-lock/theron-disassembly/theron-jp-bounded-return-follow-run5-20261202.md), [v6 capture report](docs/source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md) and [earlier rejection report](docs/source-lock/theron-disassembly/theron-jp-syscard-decision-v2-cold-capture-20261201.md).

A cold authentic JP Rev. 1 PCE Fast run reached the first-person Akutuba HUD and produced a same-run screenshot plus a zero-preview `.mca` state. The independent input-consumption verifier rejected the capture after its trace hit the read cap before event frame 3300. The optional inspector diagnostic can inspect the state for source analysis, but Firestaff's default save inspector still rejects it. No loader, active-map, gameplay-input, rendering, accepted-save, or parity claim follows. See the [source-bind report](docs/source-lock/theron-disassembly/theron-jp-first-person-empty-preview-state-source-bind-20261202.md) and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

Firestaff runs Theron's Quest through its native C/SDL runtime and admits
hash-verified US or Japanese Track 02 data with `--theron-native us` or
`--theron-native jp`. A native macOS Debug run with authentic Japanese Rev. 1
data advanced through stage select and Soul Room into a loaded dungeon using
Firestaff's SDL input path. The runtime reported about 2.8 game ticks/s and
5 rendered/presented frames/s in one interval. A follow-up native Linux Debug
run on trv2 used Xvfb only as the SDL display and authentic JP Rev. 1 Track 02;
it reached `theron-runtime`, loaded map 0 and advanced 73 game ticks in 18
seconds. No emulator was used for this Firestaff run. The latest
Firestaff-presented capture is nonblack, but has not been paired with an
original-emulator capture. The original graphics-bank binding, palette and
dungeon tile mapping are not yet connected to a validated renderer. These
runs confirm native startup, input
and tick-loop progress, not a visually playable game or complete parity. The
earlier JP fresh-start runs used `FIRST_FLOOR_FALLBACK` and do not satisfy the
current source-bound playable-entry gate for Theron's retail start coordinate
and heading; see the [start-pose audit](docs/source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).
The December 4 static JP reader-copy audit found repeated caller/target byte
windows and a seventh-copy variant, but did not bind any copy to runtime or
resolve pose fields. The V5 context observer compiled without a follow-up
capture; neither result changes this entry gate. See the [static target-copy
audit](docs/source-lock/theron-disassembly/theron-jp-candidate-reader-static-target-copies-20261204.md)
and [observer contract](docs/source-lock/theron-disassembly/theron-jp-pose-candidate-instruction-context-tool-20261204.md).
The V5 source-window verifier checks captured PC/MPR windows against the
authenticated JP Track 02 projection and retains repeated source occurrences
as ambiguous; it does not identify a loaded copy. See
[`verify_theron_jp_pose_candidate_context_source.py`](scripts/verify_theron_jp_pose_candidate_context_source.py).
In-dungeon `USE_ITEM` routes to the Theron facing-cell door attempt; the
original T900 item consumer and retail door actuator remain unbound. Normal
Theron input bypasses the shared M11 DM1 item-use routine, and authentic JP
item coverage proves pickup/select/drop only. See the [item-use routing
boundary](docs/source-lock/theron-native-use-item-routing-boundary-20261202.md).
Source-only verification of all seven dungeon records establishes data
admission, not campaign parity. Native movement, transitions, combat, audio,
presentation and save parity remain open.
The earlier cold Japanese System Card reference trace separately binds the
`$1800=$C8`, `$1801=$04` callback to `$2259=$04` and BIOS branch
`$E166->$E176`; no game-owned handoff was observed. A separate cold Japanese
run confirms that holding Button I for four seconds on NEW GAME opens file
selection, and holding it for four seconds on FILE 1 enters the Akutuba story;
shorter repeated presses advance to the dungeon. This confirms the Japanese
title-action timing in the original game, but does not join guest input to an
authenticated CD-to-RAM transition or establish native timing/parity.
Firestaff's separate native title gate requires a three-second minimum
accept/action hold, committed on release. See the
[source-locked title route](docs/source-lock/theron-jp-four-second-title-action-capture-20261031.md)
and [System Card trace](docs/source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md#2026-10-31-r5-callback-and-transfer-boundary).

The [capture-readiness record](docs/theron/THERON_CAPTURE_READINESS.md) is the
current summary of native runtime and original-reference evidence, including
the authentic US mouse-held save-state replay. That replay has no runtime CD
provenance and does not establish a semantic mouse action, movement, or
renderer behavior. A separate read-only comparison maps all four US
Akutuba source arrays into the saved standard-PCE `HuC.SysCardRAM` page
selected by MPR3. The arrays remain simultaneously resident, so this does not
identify the active map or prove the older trace's map reads without a
contemporaneous MPR record. See the [US state map binding report](docs/source-lock/theron-us-authentic-standard-pce-state-map-binding-20261101.md).

The Japanese F5 blocked-wall probe (autoload-state SHA-256
`2cc9938b96640a74db1a5b706113564b5d578d5011daf5f85c588ef1c98d70ee`) found
no candidate position writes for UP, neutral or DOWN. A separate matched
three-run comparison used the authentic JP Akutuba F5 emulator state with
SHA-256
`b4f2a06788e4723110b19892f93e8ac4aef1b5c18c6358a9fe36f1baf747b068`; it found
repeatable `$20B4->$2040` TII transfers after Button II+UP reads, while three
Button II-only controls retained the candidate bytes. A follow-up three-run
control-flow trace used the first state and records the same 128-instruction
path into `$C1FC`, including a `$C1D6` call/return and conditional fall-through.
Source-locked analysis
also associates the TII with teleporter destination copying; the dynamic path
does not establish the routine's gameplay purpose or identify the active-map
object. This is input-conditioned state-transfer evidence, not proof of
mapped movement, collision semantics, a visible response, or parity. The
active map and position meaning remain unknown, and the state-only runs lack a
cold CD handoff. See the [comparison evidence](parity-evidence/verification/theron_v1_jp_state_movement_input_compare_20261031/README.md)
and the historical [blocked-wall report](docs/source-lock/theron-disassembly/theron-jp-up-input-latch-blocked-wall-probe-20261031.md).

The reference-only Mednafen instrumentation chain, including the input-gated
PCE Fast VRAM trace hook, applied to an isolated source tree and the
instrumented PCE Fast binary built and installed on TRV2. An authentic JP save
state loaded, and its guest input trace records scripted UP at `$44C1` with
port `raw=0010`, while the controller device value is `device_raw=0000`. This
exposed and fixed a callback mismatch: the gate now receives the guest port
value. A corrected bounded state capture now validates 4,096 gated VRAM
commits after that authentic guest read in shared event order. State-only
mode skips cold System Card checks and reports `transition=missing`. This
verifies the trace gate and bounded event ordering only; causality, VRAM
semantics, a visible response, a cold handoff, and renderer parity remain
open. See the [source-locked trace report](docs/source-lock/theron-disassembly/theron-jp-pce-fast-input-gated-vram-trace-20261031.md).
A follow-up cold US capture validates all three scripted inputs at System
Card controller polls and records one `$E009` dispatch. It observes no
game-owned poll or runtime CD source-read join, so the observation does not
change native support status. See the
[returned-mask capture report](docs/source-lock/theron-disassembly/theron-us-cold-scripted-input-returned-mask-20261031.md).

A separate PCE Fast replay loaded an existing US state and reached input-read
PCs `$44CA/$44DB`, but its 1,354 short-format input rows share an output path
and label with the standard-PCE instrumenter, so guest receipt is ambiguous.
Its changed RAM/VRAM/SAT snapshots are not attributed to an action or
renderer state. See the [saved-state capture
boundary](docs/source-lock/theron-disassembly/theron-us-state-scripted-input-boundary-20261031.md).

README screenshots are Firestaff-rendered only; original-emulator captures
are not presented as Firestaff output. See the
[platform status](docs/PLATFORM_STATUS.md) and
[capture handoff record](docs/source-lock/theron-authentic-track02-handoff-2026-08-08.md)
for the evidence boundaries.

## Chaos Strikes Back editions

Firestaff recognises original CSB editions by hash rather than by their folder
names. The scanner currently covers the following families when the required
matching data is present:

| Original family | What Firestaff does with it today |
|---|---|
| Amiga 3.1 and 3.5 | Default CSB route when a verified native program handoff is available. Native startup, entrance, supported HUD and viewport material use the Amiga data path. |
| Atari ST 2.0 and 2.1 | Native media uses its own animation, runtime, HUD and supported viewport-material routes. |
| FM Towns English and Japanese | Native CD installations use their version-specific Towns packages for the supported title, Game and Utility routes. |
| PC-9801 Japanese 3.1 | Not supported. The media is retained only as preservation reference and cannot select a data, startup, gameplay or input route. |
| X68000 Japanese 3.1 | Not supported. The media is retained only as preservation reference and does not select a data, startup or gameplay route. |

Recognition is deliberately separate from a playability claim. A recognised
edition has passed the data gate; it does not imply that every screen, save
format or gameplay path has reached parity. Firestaff keeps each edition on
its own data path and never borrows files from another release to make a route
appear to work.

### CSBWin legacy saves

A complete original-named legacy CSBWin slot can resume with matching Atari
ST 2.0/2.1 `GRAPHICS.DAT` and `DUNGEON.DAT`, from both the launcher and CLI:

```bash
firestaff --game csb --data-dir /path/to/CSB --save /path/to/CSBGAME2.DAT
```

The loader validates the full save body and source provenance before starting.
It does not treat an arbitrary 512-byte header, renamed copy, compact roster,
or `DMSAVE.*` file as a CSB resume. Extended Features/DSA saves remain
fail-closed pending authenticated real-save coverage; its behavior is
source-locked against CSBWin reference code and does not create a CSBWin game
route.

## Your game data

No game data is included. Keep your legally owned files in any directory and
tell Firestaff where to look. It searches recursively and can inspect supported
loose files, ZIP archives and disc-image containers without relying on
filenames. Archives that need an external command-line tool are skipped by
default. To allow an installed `7zz`, `7z`, or `bsdtar` to inspect them, pass
`--enable-external-archive-tools` to the scan or game-launch command. The
scan output identifies archive candidates it skipped. See [game-data setup](docs/DATA_SETUP.md)
for details.

For the DAT-based games, `GRAPHICS.DAT` and `DUNGEON.DAT` must come from the
same original edition. The launcher rejects incomplete or mismatched pairs.
Optional title, animation, music and save files stay useful when they belong
to the same edition, but they do not replace the required game data.

Suggested layout:

```
~/.firestaff/data/
  dm1/
  csb/
  dm2/
  nexus/
  theron/
```

Use the launcher setting or `--data-dir` to select another root, then inspect
what was recognised:

```bash
firestaff --scan-data
firestaff --data-dir /path/to/games --scan-data
```

See [game-data setup](docs/DATA_SETUP.md) for the accepted media and the role
of optional files for each game. The [game-data format reference](docs/GAME_DATA_FORMATS.md)
explains the verified containers, record families and save boundaries.

Firestaff never requires, searches for, reads, or bundles a BIOS, firmware,
System Card, or external emulator. The only runtime input is your legally
obtained game data in the local data directory; repository CI enforces this
boundary.

The reproducible source dependency inventory is available as
[`sbom/firestaff.spdx.json`](sbom/firestaff.spdx.json) (SPDX 2.3). It excludes
game media and every user-local input.

## Included tools

Firestaff also ships desktop tools for working with files you own. They are
optional and never run while playing a game.

| Tool | Purpose | Documentation |
|---|---|---|
| Firestaff Artpack Studio | Creates and validates Modern-mode artpacks without modifying original game media. | [Artpack Studio guide](docs/shared/artpack_studio.md) |
| Firestaff Dungeon Studio | Views and edits supported dungeon data, with a built-in screenshot option for documentation and review. | [Dungeon Studio source](scripts/firestaff_dungeon_studio.py) |
| Firestaff Savegame Editor | Inspects and edits supported save files; always keep a backup of an original save. | [Savegame Editor source](scripts/firestaff_savegame_editor.py) |

The desktop bundles build translations from their `.po` source catalogs during
packaging. Generated `.mo` files are not stored in the source tree.

### Platform status at a glance

| Game | Playable | Verified runtime routes | Data/preservation only | Unsupported |
|---|---|---|---|---|
| DM1 | — | PC DOS, Atari ST, Amiga, FM Towns and Apple IIGS startup; selected dungeon routes | PC-9801 preservation | X68000 |
| CSB | — | Atari ST, Amiga and FM Towns bounded runtime routes | — | PC-9801, X68000 |
| DM2 | — | DOS, Amiga, FM Towns and Macintosh startup plus selected runtime routes | Mac JP/FR preservation | X68000 |
| Nexus | — | Saturn disc/resource parsing and bounded rendering of authentic MAPD title planes | Saturn demo/fan translations | — |
| Theron's Quest | — | bounded Japanese Rev. 1 title/story and data-loading observations (not admitted playable fresh start); US authentic Continue to dungeon 2 level 0 with bounded movement-command dispatch; native US sandals and JP wooden-shield pickup/select/drop routes; all seven US/JP dungeon sources load | Original transitions, T900 item use/placement, broader campaign/save, presentation, combat and audio parity remain evidence-gated; five same-index ground placements are documented as capture candidates only | — |

Initial Theron map investigation: three authentic JP state-only trace loops
reproduced a candidate `$50E4/$50E7/$50E9` output-to-array-read join, while
remaining capped and recording no movement writes. The save inspector rejects
the emulator-created state because preview dimensions are zero; active-map,
pose-to-tile, and render joins remain open. See the [dated trace report](docs/source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md)
and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

Three follow-up state-only loops with per-PC context quotas retained all six
reader/store sites without truncation and each matched 238 of 314 nearby
output/read pairs during the scripted UP interval. Active-map, pose, movement,
and render semantics remain open; details are in the dated trace report.
The runtime `$4FA7` helper is now disassembled through state-mapped MPR2, with
its seven repeated source candidates documented in the [callee report](docs/source-lock/theron-disassembly/theron-jp-state-mapped-4fa7-callee-20261202.md).
Three caller-filtered loops now join `$44E7` to MPR3=`$74` and the subsequent
Map 0 read; separate Map 3 reads occur at `$AE66`. Its 64-byte entry prefix
source-matches authentic JP Track 02, and repeated `$6DFD/$6DFF` reads fall
inside Map 3. The bank contains all four maps, so active-map selection remains
open. See the [MPR3 helper report](docs/source-lock/theron-disassembly/theron-jp-state-mapped-44e7-mpr3-helper-20261202.md)
and [`$AE66` Map 3 report](docs/source-lock/theron-disassembly/theron-jp-state-mapped-ae66-map3-read-20261202.md).
The source-address analyzer classifies each of three r17-r19 traces as 1,327
Map 0 and 64 Map 3 reads, with no unmatched addresses. `$6DFD/$6DFF` identify
candidate Map 3 cells `(12,0)` and `(12,2)`, not an active map or pose. The
PCE Fast observer now records `$AE66` stack-return candidates and
`$AEC0-$AEC2` accesses. After repairing the indirect-jump-follow hooks, three
patch-only loops and the full TRV2 PCE Fast build passed. Fresh r20 input
verification passed both events; its scoped trace records 623 Map 0 reads, 30
Map 3 reads, and 90 matching scratch write/read pairs. The analyzer verified
all 90 reads against their latest preceding writes and produced identical
output in three invocations. The full capture package was rejected because no
`$40E1` indexed dispatch occurred, and caller/pose semantics remain open. See
the [caller/scratch observer report](docs/source-lock/theron-disassembly/theron-jp-map-reader-caller-scratch-observer-20261202.md).

This table is a summary. Use [Platform status](docs/PLATFORM_STATUS.md) for
the exact feature boundary and [Project status](docs/PROJECT_STATUS.md) for
cross-game evidence rules.

## Running Firestaff

Build from source when a suitable package is not available:

```bash
git clone https://github.com/yeager/firestaff.git
cd firestaff
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=OFF
cmake --build build --target firestaff --parallel
./build/firestaff --scan-data
```

This builds the game without registering the large CTest suite or hashing
test-only game archives during configuration. To configure the full test
suite, use `-DBUILD_TESTING=ON` in a separate build directory, then build the
specific test targets you need before running them with `ctest`.

Firestaff requires CMake, a C11 compiler and SDL3. On macOS, SDL3 is available
through Homebrew:

```bash
brew install sdl3
```

Useful command-line options:

```text
firestaff --game <dm1|csb|dm2|nexus|theron>
          --data-dir <path>
          --platform <auto|pc|amiga|atari-st|fm-towns|mac|pce|saturn>
          --dm1-fmtowns-ja
          --csb-fmtowns-ja
          --csb-utility-disk
          --scan-data
          --enable-external-archive-tools
          --fullscreen
          --scale-mode <n>
          --no-music | --music
          --version
```

`--game` starts the selected game directly. When you choose Return to Menu
afterward, Firestaff exits. Add `--menu` to open the launcher first and return
to it after the game ends.

Use the shared data root to choose a game in the five-game launcher:

```bash
./build/firestaff --menu --data-dir "$HOME/.firestaff/data"
```

To request one game from the command line, use its game ID:

```bash
./build/firestaff --game dm1 --data-dir "$HOME/.firestaff/data"
./build/firestaff --game csb --data-dir "$HOME/.firestaff/data"
./build/firestaff --game dm2 --data-dir "$HOME/.firestaff/data"
./build/firestaff --game theron --theron-native us --data-dir "$HOME/.firestaff/data/theron"
./build/firestaff --game nexus --platform saturn --data-dir "$HOME/.firestaff/data/nexus"
```

Theron accepts `us` or `jp` with `--theron-native`; choose the region whose
authentic Track 02 data is installed. Nexus currently admits and renders the
five authentic MAPD title planes in a bounded sequence, but Firestaff does not
yet reproduce the native Saturn title composition or menu and its playable
route remains gated. A
successful menu selection or data scan does not by itself mean that a game is
fully playable. See the
[platform status](docs/PLATFORM_STATUS.md) for each edition's verified scope.

In the startup menu, **Settings → Audio → Music Volume → Off** disables
music while preserving sound effects and UI audio. `--no-music` applies the
same choice for a direct CLI launch; `--music` explicitly re-enables it.

Nexus decodes and renders the five retail MAPD title planes from the original
CUE/BIN in a bounded sequence. That source-backed asset route does not yet
reproduce the native Saturn title composition or menu.
Ymir reference evidence confirms a no-save Japanese retail cold boot and a
separate English-version disc-image cold boot to the native title menu, plus a
separate Japanese diagnostic replay from New
Game to a native 3D corridor viewport. Replaying the English screenshot from
the captured frame reproduces it pixel-for-pixel; the English source join has
126 informative matches among 137 textured draws, with 11 zero-filled spans
excluded. These are emulator results; they do not establish Firestaff's full
Saturn title composition or menu rendering/control. Firestaff's menu, HUD,
viewport and dungeon routes remain fail-closed until their real consumer
ownership and presentation evidence is bound.

Firestaff never delegates Nexus startup or gameplay to Mednafen (or another
emulator); emulator tooling is used only outside the product to obtain and
validate capture evidence.

`--csb-fmtowns-ja` explicitly selects the hash-verified Japanese FM Towns
package and fails if that original package is not present; it never guesses
from the host language or substitutes the English package.

`--dm1-fmtowns-ja` explicitly selects the hash-verified Japanese FM Towns
edition and fails closed if its original members are unavailable; the default
FM Towns selection remains the English edition.
### Theron's Quest (PC Engine CD)

Place the original US Track 02 BIN in `.firestaff/data/theron/` (or pass a
data root that contains `theron/TQUS02.bin`). When both regions are installed,
select either one without moving files:

```bash
./build/firestaff --theron-native us --data-dir "$HOME/.firestaff/data"
./build/firestaff --theron-native jp --data-dir "$HOME/.firestaff/data"
```

Hash-verified Track 02 members in external archives can also be read directly
in memory when the installed host archive tool is explicitly enabled:

```bash
./build/firestaff --theron-native jp \
  --enable-external-archive-tools \
  --data-dir "$HOME/.firestaff/data/theron"
```

When both a loose regional BIN and an archive member are present, the loose
BIN is preferred. Archive-only US and Japanese 7z startup—including the
authentic Track 01 CDDA handoff—is covered by the
`theron_v1_us_7z_direct_boot` and `theron_v1_jp_7z_direct_boot` real-media
tests when those corpora are installed.

When a complete CUE is present, native startup may bind matching original
Track 01 CDDA. A loose Track 02 never borrows audio from an unrelated file.

Firestaff's native input path maps Enter to title, stage and Soul Room
selection actions. These controls have not yet been shown on a rendered
Theron frame. An authentic Japanese reference capture confirms that four-second
Button I holds on NEW GAME and FILE 1 advance into the Akutuba story; native
Firestaff hold-duration parity remains unverified. For the input mapping and
capture evidence, see [Theron input notes](docs/theron/theron_input.md). The
Japanese Rev 1 CUE then
reaches the bounded native Akutuba runtime through
hash-verified Track 02 records. For a headless, reproducible CLI receipt, use:

```bash
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./build/firestaff \
  --game theron --data-dir "$HOME/.firestaff/data/theron" --boot-probe \
  --script 'enter,enter,action' \
  --boot-probe-expect-phase theron-runtime --boot-probe-expect-runtime \
  --boot-probe-expect-level-loaded 1 --boot-probe-expect-party 1,0,0 \
  --boot-probe-expect-startup-active 0
```

This confirms the native source-backed runtime route, not a recovered PC
Engine CD-runtime semantic handoff. Uncaptured creature AI, combat, generator,
sound-effect and text-control semantics remain unavailable rather than being
replaced with host behavior.

For source-locked emulator diagnostics and exact-frame display snapshots, see
the [Theron reference-capture runbook](docs/theron/THERON_MAC_SDL_MEDNAFEN_LOCAL.md)
and [exact-frame snapshot guide](docs/theron/THERON_EXACT_FRAME_SNAPSHOT.md).
`--csb-utility-disk` opens the separately preserved FM Towns C06 Utility Disk
after the normal verified CSB F31 boot; it implies `--game csb --platform
fm-towns` and fails closed if that package is unavailable. The start menu also
has a dedicated **CSB Utility Disk (FM Towns)** entry. This is distinct from
the Atari R1 Hint Oracle (`--csb-hint-oracle`) and never substitutes its data
or UI. Conflicting explicit `--game` selections are rejected, and the Utility
Disk and Hint Oracle modes cannot be combined. The Hint Oracle needs
`--data-dir <root>` containing the verified Atari
R1 `HCSB.HTC`, `HCSB.DAT` and native `MINI.DAT`; those files may be loose or
inside a supported archive. `--save <MINI.DAT>` is optional and selects an
explicit native save instead of the verified R1 `MINI.DAT` found in that root.
The initial Japanese C06 Utility chooser additionally requires the user's
authorised 256 KiB `FMT_FNT.ROM`; set `FIRESTAFF_FMTOWNS_FONT_ROM` to that
file before launch. Firestaff uses the ROM only for its original Shift-JIS
glyphs and keeps the route closed if the file is missing or malformed; it
never substitutes a system font or installs the ROM into game data.

Run the local test suite with:

```bash
ctest --test-dir build --output-on-failure
```

Some tests need original game data and skip when that corpus is not present.

## How the project is built

The launcher selects a game and its verified data. The game layer then owns
rendering, input and runtime state, while the data layer reads the original
files and models the dungeon.

```text
Launcher
  └─ Game runtime
       └─ Dungeon and data layer
            └─ Original game files supplied by the player
```

Gameplay work is checked against primary references. DM1 and CSB use
[ReDMCSB](http://dmweb.free.fr/Stuff/ReDMCSB_WIP20210206.7z), with CSBWin and
documented original formats as additional references. DM2 uses skproject;
Nexus and Theron's Quest use their respective platform analysis and original
media.

The [documentation index](https://yeager.github.io/firestaff/DOCUMENTATION_INDEX.html)
links the user guides,
data notes and technical references. The [project status](docs/PROJECT_STATUS.md)
is the place to check the current boundary before relying on a development
route.

## Legal

Firestaff is a clean-room engine reimplementation. You need game files from
copies you legally own; the repository contains no copyrighted game data.

Dungeon Master, Chaos Strikes Back and Dungeon Master II are trademarks of FTL
Games. DM Nexus is a trademark of Victor Interactive Software. Theron's Quest
is a trademark of Working Designs and Victor Interactive Software.

## License

MIT. See [LICENSE](LICENSE).
