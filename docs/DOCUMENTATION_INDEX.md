# Firestaff documentation

**Theron native JP direct-start debug probe (2026-12-04):** authentic Track 02
launches directly without the Firestaff Run menu; the three-action boot route
loads four dungeon headers and 455 nonzero tiles. Authentic Track 19 enables
its JP name bank and proven Sarmon item mapping. The party pose remains a
fallback, and dynamic dungeon rendering is still gated. See the [probe
record](theron/THERON_CAPTURE_READINESS.md#native-direct-start-debug-probe-2026-12-04),
[real-data inventory](theron/THERON_REALDATA_INVENTORY.md), and [project
status](PROJECT_STATUS.md#theron-native-jp-direct-start-and-real-data-debug-probe-2026-12-04).

**Theron JP CUE-path follow-up (2026-12-04):** three Debug real-media loops
verified Track 01 CDDA streaming and Track 19 mapping through both direct CUE
and JP directory routes. The initial zero-readiness probe is historical; see
the [follow-up capture-readiness record](theron/THERON_CAPTURE_READINESS.md#jp-cue-and-native-directory-follow-up-2026-12-04).

**Theron JP candidate-reader caller dataflow (2026-12-03):** static analysis
of authentic Track 02 records register flow and branch behavior for four
recurring reader windows. Callee MPR/source mapping and pose/map/tile meanings
remain unproven; the native start-pose fallback stays gated. See the [static
dataflow note](source-lock/theron-disassembly/theron-jp-candidate-reader-static-caller-dataflow-20261203.md),
[candidate-reader report](source-lock/theron-disassembly/theron-jp-candidate-2040-2041-readers-run18-20261203.md),
and [start-pose audit](source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

**Theron JP pose-candidate trace tooling (2026-12-04):** movement-context V5
adds bounded physical-PC/MPR, register and raw stack-byte observations at ten
candidate reader/callee sites. A clean TRV2 build produced a binary containing
the V5 marker, but no capture has yet used the new rows; loaded-copy identity
and semantics remain open. The offline source-window verifier also validates
the MPR1-backed stack mapping and derived return candidate before checking
authenticated code windows. See the [observer contract](source-lock/theron-disassembly/theron-jp-pose-candidate-instruction-context-tool-20261204.md)
and [capture-readiness summary](theron/THERON_CAPTURE_READINESS.md). The
[source-window verifier](../scripts/verify_theron_jp_pose_candidate_context_source.py)
checks complete V5 code windows against authenticated JP Track 02 bytes while
retaining repeated source matches as ambiguous candidates.

The static `$C5AE/$C5DC/$C160` target-copy audit has a repeatable verifier
that authenticates the JP raw BIN and its MODE1/2048 projection before checking
the seven candidate windows. It passed three loops against the real media. See
the [audit](source-lock/theron-disassembly/theron-jp-candidate-reader-static-target-copies-20261204.md)
and [verifier](../scripts/verify_theron_jp_static_reader_target_copies.py).

**Theron `$AE66` caller investigation (2026-12-03):** the r20 stack candidates are `$0D08/$0D0A` while `MPR0=$FF`, which Mednafen
models as I/O, not System Card ROM. The trace has no decoded caller and does
not prove either value is an executed callsite; the earlier BIOS-bank
projection was incorrect and withdrawn.
See the [stack-candidate mapping-correction report](source-lock/theron-disassembly/theron-jp-map-reader-stack-candidate-mapping-correction-20261203.md).
The [movement-context instrumenter](../scripts/instrument_mednafen_theron_pce_fast_movement_context_trace.py)
now retains raw stack bytes/addresses and a bounded preceding instruction window
for the two observed candidates; it does not assert that either is a caller.

**Latest Theron source-analysis update (2026-12-03):** cold JP run 25 joined
both `$3809/$3810` TAI instructions to 4,570 independent destination writes;
same-run BIN/LBA provenance and transfer-buffer meaning remain unknown, and
the wrapper rejected handoff without BIOS `$E11D` or a CD IRQ. See the [run 25
report](source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run25-20261203.md)
and [TAI verifier](../scripts/verify_theron_pce_fast_tai_source_window.py).

**Theron JP directional state-only trace (2026-12-04):** three UP and three
DOWN-control replays from the same generated state verify controller polls;
the UP runs reach the `$D334`/`$D534` route and write `$C8`, while the controls
do not. This does not establish input causality, `$C8` semantics, cold handoff,
or native parity. See the [trace report](source-lock/theron-disassembly/theron-jp-d334-c8-direction-state-only-20261204.md).

**Theron candidate-reader re-analysis (2026-12-03):** an authenticated-data
analyzer source-matched 18 of 20 distinct `$2040/$2041` reader contexts in
each of two separate cold captures (runs 17 and 18) to recurring Track 02 code
windows. Party-pose and map semantics remain unproved; neither capture binds
the loaded source copy, and both consumer traces are globally truncated. See
the [candidate-reader report](source-lock/theron-disassembly/theron-jp-candidate-2040-2041-readers-run18-20261203.md)
and [analyzer](../scripts/analyze_theron_jp_candidate_pose_field_reads.py).
The newer [skill-display probe 18](source-lock/theron-disassembly/theron-jp-skill-display-memory-trace-probe18-20261203.md)
joins bounded helper fetches to BaseRAM reads, but does not bind XP or rank
semantics. The [native start-pose audit](source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md)
records that the current first-floor coordinate is only a parser fallback.
None of these captures establish gameplay or native parity.

**Run 26 source-capture rejection (2026-12-03):** a mistaken raw/ISO offset
used LBA 3964 instead of the corrected LBA 3740 user offset 9. No matching CD
reads were retained, so the observed BaseRAM writes do not establish another
source join. See the [rejection report](source-lock/theron-disassembly/theron-jp-ram-code-source-window-run26-rejected-20261203.md).

**Latest exact-frame cold display (2026-12-03):** JP run 6 captured a
dungeon-like frame at 5400 and verified 15/15 scripted controller polls, but
the wrapper rejected handoff without `$E11D`, CD IRQ, game `$E009`, or complete
dynamic CD-to-RAM provenance. See the [run 6 report](source-lock/theron-disassembly/theron-jp-pce-fast-frame5400-cold-capture-run6-20261203.md).
The subsequent run 9 moved RUN to frame 480 and recorded a Japanese
story-card at exact frame 2880. The wrapper rejected handoff, and its
`run-path` I/O/RAM filter covered only 2 of 30 required addresses while the
decision trace hit its row cap. See the [run 9 report](source-lock/theron-disassembly/theron-jp-title-frame-cold-capture-run9-20261203.md);
the image is not verified gameplay or input-effect evidence.

**Theron run 16 (2026-12-03):** an experimental cold replay was stopped by
the 1 GiB capture-output watchdog at 1,075,913,524 bytes. The corrected
physical `$1F00C9` writer filter retained two writes, but the `$D365` follow
trace remained header-only and the run did not complete verification. Treat
this as partial tooling evidence only; it does not replace run 14 or establish
source identity, handoff, gameplay, or parity. See the [run 16 report](source-lock/theron-disassembly/theron-jp-d365-writer-cold-run16-20261203.md); raw sidecars are retained outside Git on the external disk.

The latest authentic JP first-person cold replay passed three scoped 23-event
controller-poll verification loops. The zero-preview state remains rejected
by default and the receipt does not prove a game handoff or gameplay effect.
See the [cold input receipt](source-lock/theron-disassembly/theron-jp-first-person-cold-input-poll-receipt-20261202.md)
and [source-bind report](source-lock/theron-disassembly/theron-jp-first-person-empty-preview-state-source-bind-20261202.md).
Authentic JP D334 run 8 records the V5 `$D534 STA $C8` BaseRAM write at
physical `$1F00C8` and verifies the `$D536` successor in the same event
sequence. The exact `$1F00C8` run 14 sidecar remained untruncated through the
final `$D534` write and recorded no later read; the broad stream separately
capped at an unrelated offset. The wrapper still rejected game handoff. See
the [D334 run 8 report](source-lock/theron-disassembly/theron-jp-d334-cold-up-run8-20261203.md),
[consumer run 14 report](source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run14-20261203.md),
[V5 observer contract](source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md),
and [direct-page observer note](source-lock/theron-pce-fast-direct-page-consumer-read-20261203.md).

The authentic JP frame-3800 cold capture was repeated in run 11 with matching
surface and PCE device-state payload hashes. Its expanded main-RAM consumer
trace does not identify a unique loaded code copy or establish `$C9` gameplay
semantics; the wrapper still reports a missing transition. See the [run 11
consumer report](source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-consumer-run11-20261203.md).
Cold run 14 adds an authentic `$D365` comparison-follow join: `$20C9=$02`,
the `CMP #$FF` flags, and not-taken `$D36B` successor passed in the wrapper
and three repeated verifier loops. The full wrapper rejects handoff because
BIOS `$E11D`, CD IRQ, game dispatch and loader TII are absent. See the
[run 14 report](source-lock/theron-disassembly/theron-jp-d365-follow-cold-run14-20261203.md)
and [observer contract](source-lock/theron-disassembly/theron-jp-d365-follow-trace-tool-20261203.md).
The D334
consumer-follow observer and its authentic cold UP capture are documented in
the [tool contract](source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md)
and [run 2 report](source-lock/theron-disassembly/theron-jp-d334-cold-up-run2-20261203.md).
The report confirms a same-run `$2912` writer/read join and `$D339` BNE
successor; full handoff remains rejected without `$E11D`.
Historical run 3 verifies the V2 continuation through `$D341`,
its not-taken route to `$D343`, the `$D3BC` JSR, and `$D4EC` call entry. The
full wrapper still rejects the package without BIOS `$E11D` and a complete
CD-to-game handoff. See the [run 3 report](source-lock/theron-disassembly/theron-jp-d334-cold-up-run3-20261203.md),
[updated contract](source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md),
[capture readiness](theron/THERON_CAPTURE_READINESS.md), and [Theron TODO](../TODO-theron.md#2026-12-03--join-the-d534-store-to-baseram-run-8).

This is the documentation map for the Firestaff project. It covers
all five supported games, the shared launcher and engine layers, data setup,
CI, source-lock evidence and release packaging. For Theron, the latest
state-only pointer-input trace, JP exchange-operand result, first-person cold
input-poll receipt, native JP SDL input regression, still-rejected full cold
handoff capture, map-reader traces, and the next capture route are
linked from the [capture-readiness summary](theron/THERON_CAPTURE_READINESS.md) and
[reverse-engineering wiki](wiki/Therons-Quest-Reverse-Engineering.md).
The current native regional regression note records three repeated runs of
the focused Track 02 dungeon-loader suite against authentic JP/US BIN media,
the verified JP ISO projection, and authentic regional suffix/Track 19 inputs,
plus three-loop JP/US native SDL input routes. It documents bounded loader and
input coverage only; it does not establish a source-bound JP retail start pose,
physical mouse parity, or full gameplay/render/audio parity. See the [regional
regression record](source-lock/theron-native-regional-runtime-regressions-20261203.md)
and [start-pose source audit](source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).
The exact-frame PCE Fast guide and frame-3800/frame-5400 reports document
authentic-media display observations; neither scene is accepted as gameplay
because the cold handoff and complete CD-to-RAM provenance remain unverified.
The current native item-use dispatch and the unverified T900/door effects are
summarized in the [source-locked routing boundary](source-lock/theron-native-use-item-routing-boundary-20261202.md).
The opt-in cold `$D349` hook, byte-matched UP trace, matched neutral control,
and still-rejected handoff are documented in the [trace-tool contract](source-lock/theron-disassembly/theron-jp-d349-follow-trace-tool-20261202.md),
[UP run 2](source-lock/theron-disassembly/theron-jp-d349-up-cold-run2-20261202.md),
[neutral run 1](source-lock/theron-disassembly/theron-jp-d349-neutral-cold-run1-20261202.md)
and [short UP run 1 rejection](source-lock/theron-disassembly/theron-jp-d349-up-cold-run1-rejected-20261202.md).
The same cold UP capture now has a repeated source-checked `$D334` read join
around the `$D349` write; its remaining limits are in the [consumer-read
report](source-lock/theron-disassembly/theron-jp-d349-input-consumer-read-20261202.md).
The Dec. 2 status-aware UP capture applied and read back 24 inputs, then
filled the 8,192-row window at `$5145` before `$D334/$D337` and its successor;
see the historical [run 4 report](source-lock/theron-disassembly/theron-jp-d349-up-cold-run4-20261202.md).
The corrected D334 observer's Dec. 3 authentic cold UP run confirms a same-run
`$2912` writer/read join and `$D339` successor from lazy `HuCPU.ZNFlags=0`.
The full wrapper rejected the run without BIOS `$E11D`, CD IRQ, or a complete
CD-to-game handoff. The [run 2 report](source-lock/theron-disassembly/theron-jp-d334-cold-up-run2-20261203.md)
records the evidence and limits. The observer remains bounded by its independent
one-million-instruction cap;
see the [D334 observer contract](source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md),
[D349 trace contract](source-lock/theron-disassembly/theron-jp-d349-follow-trace-tool-20261202.md),
and [Theron TODO](../TODO-theron.md#2026-12-03--join-the-d534-store-to-baseram-run-8).
The authentic JP `$D4EC-$D615` static decode, run 5 direct `$D534` result, and remaining
limits are documented in the [D4EC disassembly report](source-lock/theron-disassembly/theron-jp-d4ec-cold-callee-disassembly-20261203.md);
neither this route nor the earlier call-entry trace establishes a loaded source
copy or gameplay meaning.

## Current project boundary

The public status is intentionally conservative. A parser, fixture or
source-lock test proves a narrow contract; it does not by itself prove
original-media playability or pixel parity.

| Game | Verified today | Active boundary |
|---|---|---|
| Dungeon Master (DM1) | Playable PC 3.4 V1 route; separately verified Atari ST, Amiga and FM Towns starts | Continued original-route captures and V2 visual polish |
| Chaos Strikes Back (CSB) | Bounded native real-media routes on Atari ST, Amiga and FM Towns; Amiga F0107 uses source MEDIA720 scales and authentic C696 anchors, and A31M/A33M SWSH resources have a verified playback path | Matched Amiga frame, palette/light, inscription, floor trapdoor, native intro timing/audio, wider campaign, save and viewport evidence |
| Dungeon Master II: Skullkeep | Bounded real-media routes on DOS, Amiga, FM Towns and Macintosh | Full record/save ownership and wider source UI, audio and mechanics parity |
| DM Nexus | Bounded presentation of retail MAPD title assets from Saturn CUE/BIN, plus source-owned disc/format work. Japanese retail and English-version Ymir cold boots reach the native title menu; the English screenshot replay is pixel-exact with 126 informative retail-byte matches among 137 textured draws. Capture-only Japanese title-prompt work binds selected `TITLE.BIN` pixels and command 171; a full-trace VDP1 pass binds 113 executed polygons to authentic DGN image/CLUT pairs; 11 additional zero-texture commands are verified transparent without claiming a source owner, while 49 commands remain outside that DGN-bound replay. Full-frame parity is unclaimed. Menu frame 119 binds five visible commands to `TITLE.BIN`; the VDP1/VDP2 stacks for gameplay frames 239 and 397 and the four-champion Continue frame 2173 match all 286,720 doubled screenshot samples exactly. These are reference-emulator results, not Firestaff gameplay support. | Full Firestaff Saturn title composition and title-to-menu parity; menu, HUD and dungeon display-consumer evidence; bounded capture decoders do not change production readiness |
| Theron's Quest | Native Debug startup accepts authenticated JP Track 02 and bypasses the Firestaff Run menu, but the verified boot probe remains at the title (`level-loaded=0`, no dungeon or active champion). Bounded native loaders and selected input routes exist; US Continue reaches a loaded dungeon using matching authentic BRAM. JP first-floor start pose, active map/tile consumer and dynamic rendering remain open; this is partial support, not full parity. | Source-bound JP cold handoff and start pose; active map/tile consumer and paired retail frame; spawn/movement/combat/item-use semantics; positive JP save restore; full visual, audio and gameplay parity. See [capture readiness](theron/THERON_CAPTURE_READINESS.md#native-direct-start-debug-probe-2026-12-04), [run 9](source-lock/theron-disassembly/theron-jp-title-frame-cold-capture-run9-20261203.md), [run 25](source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run25-20261203.md), and [start-pose audit](source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md) |

Across every game, work is ordered as **startup → menu → HUD → viewport**.
Later presentation claims remain blocked when an earlier source or real-data
handoff is not proven.

## Documentation roles

Use the following hierarchy when documentation appears to disagree:

1. **Current public status:** this index, [project status](PROJECT_STATUS.md),
   [platform status](PLATFORM_STATUS.md), and the corresponding checked-in
   wiki pages are the current support contract.
2. **Technical reference:** format, reverse-engineering and source-lock pages
   record the evidence, implementation details and known boundaries behind a
   current claim.
3. **Planning and historical records:** dated audits, reports, release notes
   and files under `docs/plans/` preserve decisions at the time they were
   written. They are not current status unless a current-status page links to
   the specific conclusion.

Current public-status pages must describe only source-owned or real-media-backed
behaviour. They must not contain local machine paths, private captures,
disassemblies, BIOS/firmware, game archives, saves, or other copyrighted source
material. A README screenshot may show Firestaff itself, but is never evidence
for an original game's output. Historical records are being retained as dated
research and must not be copied into current status or wiki pages.

Per-game technical notes are grouped under `docs/dm1/`, `docs/csb/`,
`docs/dm2/`, `docs/nexus/` and `docs/theron/`. Shared engine, menu and
gameplay notes are under `docs/shared/`; cross-game status and project guides
remain at the top of `docs/`.

## Start here

- [README](../README.md) — user-facing overview, supported platforms and quick start
- [Project status](PROJECT_STATUS.md) — short cross-game status matrix
- [Five-game startup support gap analysis](STARTUP_SUPPORT_GAP_ANALYSIS.md) — authenticated CLI coverage and unresolved launcher/runtime gaps
- [Platform status](PLATFORM_STATUS.md) — current status for every game and platform
- [Active top-10 native-parity queue](parity/ACTIVE_TOP_10.md) — current
  evidence-backed priorities and explicit data blockers
- [Game data setup](DATA_SETUP.md) — legal data intake and scanner behavior
- [Runtime-media ownership](DATA_SETUP.md#runtime-media-ownership) — original
  container ownership, bounded-memory reads and the no-extraction rule
- [Game-data formats](GAME_DATA_FORMATS.md) — verified containers, record families and save boundaries
- [CI guide](CI.md) — GitHub Actions checks and local reproduction
- [Verified hashes](VERIFIED_HASHES.md) — canonical data identities
- [Historical technical gap analysis](FIRESTAFF_GAP_LIST.md) — preserved
  research; use project/platform status and per-game TODO files for active work
- [Missing functions by game](MISSING_FUNCTIONS_BY_GAME.md) — code, data and verification gaps
- [Synthetic data by game](SYNTHETIC_DATA_BY_GAME.md) — fixtures, placeholders and real-data replacements
- [Preservation and provenance](wiki/Preservation.md) — evidence levels, capture manifests and external data rules
- [Preservation status (reviewed 2026-08-12)](PRESERVATION_STATUS_2026-08-11.md) — cross-game real-media, format and disassembly boundary
- [External preservation archive](PRESERVATION_ARCHIVE.md) — moved historical runs and checksum manifest
- [Archived project history](archive/HISTORY-archived-2026-08-08.md) — older mixed completion log
- [Legacy DM1 tracking list](archive/DM1-tracking-list-2026-05-26.md) — superseded by the current per-game TODO and DONE logs
- [Latest versioned release summary](releases/RELEASE_3.0.390.md) — older summaries are grouped in the same directory; see the [current changelog](https://github.com/yeager/firestaff/blob/main/RELEASE_NOTES.md)
- [DMWeb and Greatstone references](DMWEB_REFERENCE.md) — external provenance index
- [Theron input controls](theron/theron_input.md) — native keyboard mappings, visible in-dungeon mouse movement panel, and Button I/II behavior
- [Theron native main initialization](THERON_V1_NATIVE_MAIN_INIT.md) documents the source-qualified regional paths and verification limits.
- [Theron real-data inventory](theron/THERON_REALDATA_INVENTORY.md) — Track 02/19 media identities, admitted source bindings, capture-provenance contract and placeholder boundaries
- [Theron delayed-door target provenance guard (2026-12-03)](source-lock/theron-delayed-door-target-provenance-20261203.md) — authenticated target-ledger matching and repeated real-media regression evidence; retail actuator semantics remain open
- [Theron JP skill-display memory trace, probe 18 (2026-12-03)](source-lock/theron-disassembly/theron-jp-skill-display-memory-trace-probe18-20261203.md) — joins selected `$D588/$D59F` fetches to a complete targeted BaseRAM read range; rank meaning and cold handoff remain open
- [Theron native start-pose source audit (2026-12-03)](source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md) — documents why the first-floor parser candidate is not an authenticated retail spawn
- [Theron JP title/story exact-frame follow-up (2026-12-03)](source-lock/theron-disassembly/theron-jp-title-frame-followup-20261203.md) — authentic-media cold replay shows the file-selection screen at frame 600 and a story screen at frame 2500; input verification and game handoff remain incomplete
- [Theron JP PCE Fast frame 5400 cold capture, run 6 (2026-12-03)](source-lock/theron-disassembly/theron-jp-pce-fast-frame5400-cold-capture-run6-20261203.md) — authentic-media dungeon-like display and 15/15 controller-poll receipts; full handoff and dynamic CD-to-RAM provenance remain missing
- [Theron JP title/story exact-frame cold capture, run 9 (2026-12-03)](source-lock/theron-disassembly/theron-jp-title-frame-cold-capture-run9-20261203.md) — frame-2880 Japanese story-card observation; the wrapper rejected handoff and the filtered trace did not satisfy its verifier contract
- [Theron PCE Fast exact-frame snapshot guide](theron/THERON_EXACT_FRAME_SNAPSHOT.md) — capture-hook setup, bundle format and evidence limits
- [Theron JP PCE Fast frame 3800 capture (2026-12-03)](source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-cold-capture-run1-20261203.md) — aligned authentic-media display frame; wrapper rejected handoff and source-to-pixel ownership remains open
- [Theron JP frame 3800 consumer trace, run 11 (2026-12-03)](source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-consumer-run11-20261203.md) — extends the main-RAM consumer trace past the frame event; the cold handoff and `$C9` field meaning remain unverified
- [Theron JP `$3809` BaseRAM source window, run 18 (2026-12-03)](source-lock/theron-disassembly/theron-jp-ram-code-source-window-run18-20261203.md) — eight CD bytes from authentic LBA 3740 join to sequential BaseRAM writes and the unique raw BIN occurrence at `0x81C79`; corrected disassembly identifies two TAI instructions, while handoff remains missing
- [Theron JP `$3809` TII observer audit, run 20 (2026-12-03)](source-lock/theron-disassembly/theron-jp-ram-code-tii-window-run20-20261203.md) — repeats the source-copy join; the TII-only observer does not determine whether the copied TAI instructions execute and the D365 quota join was rejected
- [Theron JP `$3809/$3810` TAI execution, run 25 (2026-12-03)](source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run25-20261203.md) — joins all 4,570 TAI transfer rows to independent writes; run 18 separately proves the unique Track 02 source window was read and copied to BaseRAM, but run 25's execution is not joined to that source capture; transfer-buffer meaning remains unknown and game handoff was rejected
- [Theron JP code-source attempt rejection, run 26 (2026-12-03)](source-lock/theron-disassembly/theron-jp-ram-code-source-window-run26-rejected-20261203.md) — incorrect LBA 3964 filter retained no CD reads; observed destination writes do not add a source-to-RAM join
- [Theron JP candidate `$2040/$2041` reader windows, runs 17 and 18 re-analysis (2026-12-03)](source-lock/theron-disassembly/theron-jp-candidate-2040-2041-readers-run18-20261203.md) — two separate cold captures repeat the same source-matched reader contexts against authentic Track 02; loaded-copy, pose and map semantics remain unproved
- [Theron JP candidate-reader static caller dataflow (2026-12-03)](source-lock/theron-disassembly/theron-jp-candidate-reader-static-caller-dataflow-20261203.md) — exact caller-level register flow and branch behavior at four recurring windows; MPR-bound callee/source mapping and pose/map/tile semantics remain open
- [Theron JP candidate-reader static target-copy audit (2026-12-04)](source-lock/theron-disassembly/theron-jp-candidate-reader-static-target-copies-20261204.md) — authentic projection confirms repeated caller/target byte candidates and copy variants; runtime MPR/source ownership and gameplay semantics remain open
- [Theron JP `$4FA7` same-page source candidate (2026-12-04)](source-lock/theron-disassembly/theron-jp-4fa7-same-page-source-candidate-20261204.md) — authentic `$50D2` source window yields six conditional same-page `$4FA7` candidates; runtime source-copy identity and helper semantics remain open
- [Theron JP D334/C8 directional state-only trace (2026-12-04)](source-lock/theron-disassembly/theron-jp-d334-c8-direction-state-only-20261204.md) — three UP and three DOWN controls verify polls and an associated `$D334`/`$D534` versus `$C8`-write difference; causality, field meaning, cold handoff, and native parity remain unproved
- [Theron native regional runtime regression (2026-12-03)](source-lock/theron-native-regional-runtime-regressions-20261203.md) — three-loop authentic JP/US dungeon-loader and native SDL input verification with explicit parity limits
- [Theron JP map-locator cold capture, run 1 (2026-12-03)](source-lock/theron-disassembly/theron-jp-map-locator-cold-capture-run1-20261203.md) — the observer watched instruction PC `$6A99`, a data-table address; zero PC hits are not a locator-read result, and the cold route was rejected before handoff
- [Theron JP map-locator read observer](../scripts/instrument_mednafen_theron_pce_fast_movement_context_trace.py) — emits bounded `$50D2/$50D6` data-read rows for `$6A91-$6B02` through MPR3 `$74`; this does not retroactively add rows to cold run 1
- [Theron JP map-locator read analyzer](../scripts/analyze_theron_jp_map_locator_context.py) — validates read rows, effective addresses, MPR mapping, event ordering, and values against authentic JP Rev. 1 media
- [Theron JP map-locator read analyzer contract (2026-12-03)](source-lock/theron-disassembly/theron-jp-map-locator-read-analyzer-20261203.md) — source identities, table span, trace joins, test fixture boundary, and evidence limits
- [Theron JP PCE Fast TII source-window observer](../scripts/instrument_mednafen_theron_pce_fast_tii_source_window.py) — capture-only bounded TII candidate observer; it does not instrument the copied TAI instructions at `$3809/$3810`
- [Theron JP D365 cold comparison follow, run 14 (2026-12-03)](source-lock/theron-disassembly/theron-jp-d365-follow-cold-run14-20261203.md) — historical authentic `$20C9=$02` to `$D365` comparison and `$D36B` successor join; full wrapper rejected the missing game handoff
- [Theron JP cold RAM source-window verifier](../scripts/verify_theron_jp_cold_ram_source_window.py) — authentic raw/ISO identity, CD-read to BaseRAM event joins, and byte-window validation
- [Theron JP D365 follow-tool contract (2026-12-03)](source-lock/theron-disassembly/theron-jp-d365-follow-trace-tool-20261203.md) — opt-in reference observer, exact operand join, configurable code-RAM destination range and limits
- [Theron JP cold active-map capture (2026-12-01)](source-lock/theron-disassembly/theron-jp-active-map-cold-capture-20261201.md) — authentic cold PCE Fast run exercised the exact-LBA filter but was rejected before `$E11D`; no source read or game-owned poll was observed
- [Theron JP System Card decision and return-follow capture (2026-12-01)](source-lock/theron-disassembly/theron-jp-syscard-decision-v3-cold-capture-20261201.md) — records the uncapped schema-v3 decision trace (3,893 rows) and the separate v2 return-follow capture joining `$EC05 → $2CCA → $2CD1 → $4000`; `$E209`, `$E11D`, and frame-2,880 guest input remain unobserved
- [Theron JP T900 consumer trace rejection (2026-12-02)](source-lock/theron-disassembly/theron-jp-t900-consumer-trace-rejected-20261202.md) — authentic cold run observed `$2600-$27FF` reads/writes, but hit decision/bootstrap caps, missed `$E11D`, and failed the frame-2,880 input-consumption gate; no T900 semantics are claimed
- [Native Theron JP SDL input events on authentic media (2026-12-03)](source-lock/theron-native-jp-sdl-input-events-real-media-20261203.md) — three native event-loop runs pass against authentic JP Rev. 1 media; input/gameplay parity boundaries remain explicit
- [Theron JP D334 consumer-follow trace tool (2026-12-03)](source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md) — source-matched observer checks authentic JP reader bytes and the PCE Fast lazy `HuCPU.ZNFlags` branch route
- [Theron JP D334 cold UP run 2 (2026-12-03)](source-lock/theron-disassembly/theron-jp-d334-cold-up-run2-20261203.md) — same-run `$2912` writer/read join and `$D339` successor verified; full handoff rejected without `$E11D`
- [Theron JP D334 cold UP run 3 (2026-12-03)](source-lock/theron-disassembly/theron-jp-d334-cold-up-run3-20261203.md) — authentic V2 continuation verifies the `$D341` not-taken path through `$D4EC` call entry; complete handoff remains unverified
- [Theron JP D334 cold UP run 8 (2026-12-03)](source-lock/theron-disassembly/theron-jp-d334-cold-up-run8-20261203.md) — authentic V5 trace joins the `$D534` direct BaseRAM write at `$1F00C8` to the `$D536` successor; game handoff remains blocked
- [Theron JP D334 `$C8` consumer capture run 14 (2026-12-03)](source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run14-20261203.md) — 600-second authentic capture with SET `$F4` hook; exact-range filter records no post-store read and does not truncate
- [Theron JP D334 `$C8` consumer capture run 13 (2026-12-03)](source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run13-20261203.md) — authentic run with the 2,097,152-read budget records the later `$D534` writes, but the consumer stream ends first; post-store consumption remains unresolved
- [Theron JP D334 `$C8` consumer capture run 12 (2026-12-03)](source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run12-20261203.md) — historical run capped at 1,048,576 reads before the retained `$D534` writes
- [Theron PCE Fast direct-page consumer observer (2026-12-03)](source-lock/theron-pce-fast-direct-page-consumer-read-20261203.md) — source audit, observer contract and authentic run 11–13 evidence
- [Theron JP D334 cold UP run 5 (2026-12-03)](source-lock/theron-disassembly/theron-jp-d334-cold-up-run5-20261203.md) — historical authentic V4 trace follows the `$D4EC` BCC route through `$D515` to `$D534`; full handoff remains blocked and the classifier helper was not entered
- [Theron JP D334 cold UP run 4 (2026-12-03)](source-lock/theron-disassembly/theron-jp-d334-cold-up-run4-20261203.md) — historical V3 trace verifies the `$D4EC` BCC route to `$D515`; `$DB` was not read on this route
- [Theron JP D4EC cold callee disassembly (2026-12-03)](source-lock/theron-disassembly/theron-jp-d4ec-cold-callee-disassembly-20261203.md) — authentic source decode and bounded runtime result at seven identical Track 02 locations; loaded-copy identity remains unresolved
- [Theron JP bounded return-follow run 4 (2026-12-02)](source-lock/theron-disassembly/theron-jp-bounded-return-follow-run4-20261202.md) — verified the raw-BIN/MODE1-ISO sector projection and 45-row `$EC05 → $2CCA → $2CD1 → $4000` return join; decision/target caps remain, `$E11D` was absent, and the frame-2,760 input gate failed
- [Theron JP bounded return-follow run 7 (2026-12-02)](source-lock/theron-disassembly/theron-jp-bounded-return-follow-run7-20261202.md) — 1,311 decision/successor rows and the 45-row return-follow join pass; all 11 inputs are read by System Card polls, with zero game-owned polls and no `$E209`/`$E11D` handoff
- [Theron JP bounded return-follow run 5 (2026-12-02)](source-lock/theron-disassembly/theron-jp-bounded-return-follow-run5-20261202.md) — historical authentic run exercising the narrow decision scope; 1,311 decisions and source-joined successors pass, while `$E209`/`$E11D` handoff is absent and 3 of 21 input events were not emitted
- [Theron current capture-tooling status (2026-12-02)](theron/THERON_CAPTURE_READINESS.md) — run 7 validates the narrow decision/successor and return-follow joins; all inputs reached System Card polls, but `$E209`, `$E11D`, and a game-owned poll remain absent. See the [TODO](../TODO-theron.md) and [completed tooling record](../DONE-theron.md#2026-12-02--verify-the-bounded-jp-branch-successor-decision-scope)
- [Theron JP first-person state-only input traces (2026-12-02)](source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md) — three per-PC-quota loops retain all six reader/store sites without truncation and repeat the candidate address join; active-map/pose/render semantics remain open
- [Theron JP first-person cold input poll receipt (2026-12-02)](source-lock/theron-disassembly/theron-jp-first-person-cold-input-poll-receipt-20261202.md) — three authentic cold loops verify all 23 scripted inputs at following controller reads; poll evidence does not establish a game handoff or gameplay effect
- [Theron JP cold first-person empty-preview source bind (2026-12-02)](source-lock/theron-disassembly/theron-jp-first-person-empty-preview-state-source-bind-20261202.md) — authentic cold run reached the first-person HUD; diagnostic parsing found the Akutuba source span in mapped CD RAM, while the zero-preview state and capped input trace remain rejected
- [Theron JP first-person state-only input traces (2026-12-02)](source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md#map-reader-callerscratch-observer-follow-up-r20-package-rejected) — r20 passed both scripted input events and produced the scoped map/scratch joins; the wrapper rejected the full package because the indexed `$40E1` dispatch was absent
- [Theron map-reader consumer-context verifier](../scripts/verify_theron_map_reader_consumer_context.py) — validates bounded `$5999/$599D/$C208` instruction windows, MPR mapping, sequence and truncation; source matches must lie wholly inside hash-authenticated JP/US MODE1 user-data payloads
- [Theron JP map-reader payload-projection verifier (2026-12-02)](source-lock/theron-disassembly/theron-jp-map-reader-payload-projection-verifier-20261202.md) — three TRV2 loops using authentic JP media revalidate 7/7/6 static source candidates at `$5999/$599D/$C208`; no loaded-source occurrence is selected
- [Theron JP map-reader consumer-context state-only capture r22 (2026-12-02; diagnostic re-read 2026-12-04)](source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md) — three authenticated-media state replay loops pass the verifier; a later inspector re-read maps the source span to HuC CD RAM bank `$74` and records unlabelled BaseRAM `$40/$41` bytes, while main-RAM truncation, missing cold-loader provenance, and absent VDC-I/O/frame evidence keep the result reference-only
- [Theron JP state-only pointer and input follow-up (2026-12-02)](source-lock/theron-disassembly/theron-jp-state-only-pointer-input-follow-up-20261202.md) — three mouse replays and a Button I replay use an emulator-generated state; pointer sidecars reach their event cap, `$D1BE/$D1DD` read streams do not vary with scripted inputs, and no `$D515->$D530->$D588` path is observed
- [Theron JP pointer trace window extension (2026-12-02)](source-lock/theron-disassembly/theron-jp-pointer-trace-window-extension-20261202.md) — optional reference instrumentation adds `$D220-$D25F` and a bounded 100,000-row pointer sidecar; local checks and isolated TRV2 PCE Fast build pass, while a cold source-bound capture remains pending
- [Theron JP `$D220` state-only pointer capture (2026-12-02)](source-lock/theron-disassembly/theron-jp-state-only-d220-pointer-capture-20261202.md) — three bounded loops retain the expanded window without sidecar truncation, but stop during neutral input with no cold source provenance or pointer-RAM writes
- [Theron technical reference](wiki/Therons-Quest-Technical-Reference.md) — current bounded input, state-only trace and tooling evidence with explicit limits
- [Theron JP state-mapped `$4FA7` callee (2026-12-02)](source-lock/theron-disassembly/theron-jp-state-mapped-4fa7-callee-20261202.md) — maps the runtime callee through save-state MPR2, disassembles its 11-byte loop, and records seven source candidates without assigning gameplay-field semantics
- [Theron JP state-mapped `$44E7` MPR3 helper (2026-12-02)](source-lock/theron-disassembly/theron-jp-state-mapped-44e7-mpr3-helper-20261202.md) — disassembles the bank-map helper and joins its caller, `$74` MPR3 result, and subsequent map-array reads in three loops
- [Theron JP state-mapped `$AE66` Map 3 reader (2026-12-02)](source-lock/theron-disassembly/theron-jp-state-mapped-ae66-map3-read-20261202.md) — source-matches the reader entry prefix and joins repeated `$6DFD/$6DFF` accesses to the Map 3 range; active-map, pose, and render semantics remain unknown
- [Theron JP state-only r21 consumer capture rejection (2026-12-02)](source-lock/theron-disassembly/theron-jp-state-only-r21-consumer-capture-rejected-20261202.md) — A1A9, A1B7, and scripted guest-input checks pass, but media identity, cold CD/RAM source traces, map-reader contexts, and an atomic in-game frame are missing; the SBI warning is unresolved
- [Theron US standard-PCE state-only instruction source map (2026-12-02)](source-lock/theron-disassembly/theron-us-map-reader-consumer-instruction-source-map-20261202.md) — records three reported 64-byte contexts with seven repeated source occurrences each; raw media matches were rechecked, while runtime logs are unavailable and both cold-route packages were rejected
- [Theron JP map-reader address analyzer (2026-12-02)](source-lock/theron-disassembly/theron-jp-map-reader-address-analyzer-20261202.md) and [analyzer script](../scripts/analyze_theron_jp_map_reader_addresses.py) — authenticates the JP Track 02 BIN and maps observed reader addresses to source-derived array spans; the r17-r19 source joins are summarized in the [caller/scratch observer report](source-lock/theron-disassembly/theron-jp-map-reader-caller-scratch-observer-20261202.md)
- [Theron JP map-reader caller and scratch observer (2026-12-02)](source-lock/theron-disassembly/theron-jp-map-reader-caller-scratch-observer-20261202.md) and [scratch-flow analyzer](../scripts/analyze_theron_jp_map_reader_scratch.py) — r20 passed both input events and recorded 623 Map 0 reads, 30 Map 3 reads, and 90 scratch write/read joins; after correcting decimal event-sequence parsing, three analyzer invocations pass all 90 joins with 3–5 event distances; the full package was rejected without `$40E1`
- [Theron JP `$AE66` Map 3 lookup and native raw decoder (2026-12-02)](source-lock/theron-disassembly/theron-jp-ae66-map3-lookup-correlation-20261202.md) and [source-join analyzer](../scripts/analyze_theron_jp_ae66_map3_lookup.py) — 30 original state-only r20 observations and 99 later r20 observations join indexed values to authentic JP Track 02; `theron_v1_track02_jp_map3_lookup_raw()` exposes the bounded three-byte lookup, with real-media checks for X=`$07/$09`, index `$1F`, and `$3C/$63/$18`; gameplay meaning, active-map/pose and tile use remain unresolved
- [Theron JP scratch-flow analyzer correction](../scripts/analyze_theron_jp_map_reader_scratch.py) — parses the instrumenter's `%u` event sequence as decimal; r20's 90 write/read joins remain valid with corrected 3–5 event distances
- [Theron JP System Card exchange analysis and decision trace (2026-12-01)](source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md) — documents the corrected instruction-local X trace, 122 verified BIOS read/write pairs, RUN input at `$E4C5`, and v6 decision-sidecar result: 3,955 rows without `$E209`/`$E11D`. Lazy N/Z flags mean the logged P field does not prove the BNE outcomes at `$E1C4/$E1EA`
- [Theron JP bootstrap-follow v6 capture (2026-12-01)](source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md) — 8,192 target rows reach BIOS `$FCC2` after `$4046`; 2,081 fetched windows in `$4000-$40E3` match authentic JP Track 02 and MPR2 mapping. Bootstrap/target caps are reached; the 3,955-row decision sidecar passes, but `$E209`/`$E11D` are absent and the wrapper stops before checking scripted-input consumption. The P field does not resolve lazy N/Z branch outcomes at `$E1C4/$E1EA`
- [Earlier Theron JP System Card decision and return-follow captures (2026-12-01)](source-lock/theron-disassembly/theron-jp-syscard-decision-v3-cold-capture-20261201.md) — the 45-row return trace joins `$EC05/$2CCA/$2CD1` to `$4000`; its earlier 128-row follow capture stopped at `$4040` before the later v6 capture extended the trace
- [Theron System Card service-follow instrumenter](../scripts/instrument_mednafen_theron_syscard_service_follow.py) and [source verifier](../scripts/verify_theron_syscard_service_follow.py) — bounded authentic instruction/MPR capture after `$E206`; verifier joins observed opcode bytes to the unique JP Track 02 source window, checks 74 equal comparison iterations and the `$EC05` terminal route
- [Theron System Card return-follow instrumenter](../scripts/instrument_mednafen_theron_syscard_return_follow.py) and [source verifier](../scripts/verify_theron_syscard_return_follow.py) — schema v2 stops after the indirect-target sample; the authentic trace source-maps the complete zero-result branch and joins `$2007` to `$4000` under MPR2=`$80`, with a same-run bootstrap dispatch receipt; the verifier checks source bytes, branch PCs, register result, pointer and target mappings, terminal consistency, and event join
- [Theron System Card exchange-operand instrumenter](../scripts/instrument_mednafen_theron_syscard_exchange_operands.py) and [source/branch verifier](../scripts/verify_theron_syscard_exchange_operands.py) — opt-in bounded `$E1C2` compare and `$E1E8` zero-scan operands joined to source-checked decisions and actual successors; 1,237 `$E1C2` comparison joins remain scoped; exclude the 74 historical `$E1E8` scan rows because `B2 EC` is `LDA ($EC)`, without Y indexing; the v2 observer/verifier now use the pointer address; CI passed at the code-tested revision, and the authentic v2 recapture passes three loops for 1,237 comparisons and 74 pointer reads; the full run emitted only 8 of 11 inputs
- [Theron JP System Card exchange-operand v2 authentic recapture (2026-12-02)](source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-v2-capture-20261202.md) — three verifier loops pass for 1,237 `$E1C2` comparisons and 74 corrected `$E1E8` pointer reads; the full wrapper rejects the package after only 8 of 11 planned inputs, with no `$E11D` handoff or gameplay claim
- [Theron JP System Card exchange-operand run 2 (partially invalid operand trace; full capture rejected)](source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md) — 1,237 `$E1C2` comparisons join to source-checked decisions; exclude 74 `$E1E8` scan rows because `B2 EC` is `LDA ($EC)`, without Y indexing; all 10 emitted inputs reached BIOS polls, but `$E209`/`$E11D` and the eleventh event are absent
- [Theron JP System Card exchange-operand run 1 (rejected)](source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run1-rejected-20261202.md) — run 1 exposed an invalid pre-load A comparison; a later observer added an incorrect Y index although `$E1E8` opcode `B2 EC` is `LDA ($EC)`. Run 2's 74 scan rows remain invalid; the corrected v2 recapture is documented in the adjacent report
- [Theron System Card exchange-operand trace contract](source-lock/theron-syscard-branch-successor-trace-tool-20261202.md#optional-exchange-operand-observer) — describes opt-in capture requirements, joined evidence and limits; run 2 and callback run 1 reported 1,237 valid `$E1C2` comparison joins; exclude 74 historical `$E1E8` scan rows because `B2 EC` is `LDA ($EC)`; v2 now uses the pointer address; CI passed at the code-tested revision, and the authentic v2 recapture passes three loops for 1,237 comparisons and 74 pointer reads; the full run emitted only 8 of 11 inputs
- [Theron JP System Card callback branch capture, run 1 (2026-12-02)](source-lock/theron-disassembly/theron-jp-syscard-callback-branches-run1-20261202.md) — 1,314 source-joined branch rows including `$E166 → $E168`, `$E16B → $E16D`, and `$E166 → $E176`; scoped validators passed after correcting a stale verifier copy, while `$E209`/`$E11D` and game-owned polling remain absent
- [Theron System Card branch-successor instrumenter](../scripts/instrument_mednafen_theron_syscard_branch_successor.py) and [verifier](../scripts/verify_theron_syscard_branch_successor.py) — bounded PCE Fast sidecar for `$E11D`, `$E166`, `$E16B`, `$E1C4`, and `$E1EA`. Run 7's earlier v1 scope passed 1,311 joined decision/successor rows. Callback run 1 passed scoped decision (2,625), branch-successor (1,314), return-follow (45), bootstrap, status, callback-state, and I/O/RAM checks individually. Exclude the operand verifier's 74 historical `$E1E8` scan rows: opcode `B2 EC` is `LDA ($EC)`, without Y indexing. Only 1,237 `$E1C2` compare joins retain scoped evidence. The corrected v2 observer/verifier use the pointer address; CI passed for the corrected implementation at its code-tested revision; an authentic v2 capture now verifies 1,237 compare joins and 74 pointer reads in three loops. The full wrapper rejected that run after only 8 of 11 inputs, and game handoff remains open. The trace observed `$E166 → $E168`, `$E16B → $E16D`, and `$E166 → $E176`. All 11 inputs reached System Card polls; none reached a non-System-Card poll. The full wrapper was not rerun, and `$E209`/`$E11D` handoff and game-owned polling remain absent. See the [trace contract](source-lock/theron-syscard-branch-successor-trace-tool-20261202.md) and [current status](theron/THERON_CAPTURE_READINESS.md)
- [Theron Track 02 raw/ISO projection verifier](../scripts/verify_theron_track02_raw_iso_projection.py) — verifies the complete authenticated JP raw Track 02 and MODE1/2048 ISO sector projection before the ISO capture is source-checked against the raw BIN
- [Theron JP bootstrap-target source verifier](../scripts/verify_theron_jp_bootstrap_target_source.py) — authentic JP Track 02 MD5 and source-window SHA-256 gate, per-fetch opcode-byte comparison, MPR2/physical mapping checks; three loops passed on the captured `$4000-$4041` prefix
- [Theron JP `$E206` service-follow disassembly](source-lock/theron-disassembly/theron-jp-e206-service-follow-20261201.asm) — static HuC6280 decode of authentic Track 02 `$2B26-$2CD4`; the `$2B26-$2CC7` window is tied to 505 event-sampled fetches, while a later bounded return trace confirms the `$2CCA` zero-result route through `$2007` to `$4000`; target ownership remains unresolved
- [Theron System Card compare operand instrumenter](../scripts/instrument_mednafen_theron_syscard_compare_operands.py) and [verifier](../scripts/verify_theron_syscard_compare_operands.py) — records `$3020+Y`/`$DFB6+Y` operands with MPR1 zero-page mapping checks; three verifier loops confirmed the 74-byte identification string uniquely at authentic JP Track 02 offset `0x81360`
- [Earlier Theron JP System Card decision-trace cold capture (2026-12-01)](source-lock/theron-disassembly/theron-jp-syscard-decision-v2-cold-capture-20261201.md) — historical 8,192-row cap rejection with `$E206` but no `$E209`/`$E11D`; the later v6 capture passes this sidecar at 3,955 rows, while the handoff and guest-input gaps remain
- [Theron JP host-key cold handoff trace](source-lock/theron-disassembly/theron-jp-hostkey-cold-system-card-handoff-20261101.md) — authentic manual RUN/Button I reads confirmed at the BIOS poll; launch branch and wrapper acceptance still missing. The capture wrapper now preflights selected PCE Fast dependencies before launch
- [Theron native SDL input on authentic US media](source-lock/theron-native-sdl-input-real-media-20261101.md) — three native event-loop runs on hash-verified US Track 02; tested keyboard, mouse-panel, touch and item actions plus parity limits
- [Theron native JP SDL item transaction (2026-12-02)](source-lock/theron-native-jp-sdl-item-transaction-20261202.md) — three real-media loops exercise pickup, source-slot selection and drop of the property-verified Japanese wooden shield; the US SDL and BRAM Continue controls also pass three loops
- [Theron skill-rank evaluator candidates and alias audit](source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md) — authentic US/JP static candidates combine persistent and temporary XP; a three-loop static audit found candidate-relative projections vary across dungeon copies, without binding runtime helpers, banks or consumers; the US stage-entry persistence fix is documented in the [BRAM body source lock](source-lock/theron-original-backup-ram-body-layout-2026-09-23.md#native-cross-stage-progression-regression--2026-12-01)
- [JP skill-rank autoload capture (2026-12-03)](source-lock/theron-disassembly/theron-jp-skill-rank-autoload-state-capture-run1-20261203.md) — three state-autoload loops reached active mapped Stage-2 selector code and controller polls; none reached a complete rank window; next diagnostic is the in-game status/skill display
- [Theron skill-rank runtime trace tool](source-lock/theron-disassembly/theron-skill-rank-runtime-trace-tool-20261201.md) — documents the opt-in bounded US/JP PCE Fast instruction/MPR trace and verifier; an isolated current-build JP state-autoload capture now exercises the hook but records no complete rank window; gameplay and source-occurrence binding remain pending
- [Theron US rank cold-capture retries (2026-12-03)](theron/THERON_CAPTURE_READINESS.md) — RUN and Button I reached BIOS polls but did not reach `$E11D`, game-owned polling, or a rank window; a scripted input replay failed the Button I guest-read check
- The [JP visual-checkpoint report](source-lock/theron-disassembly/theron-jp-first-person-visual-checkpoint-20261201.md) records a cold authentic-media PCE Fast run that reached the first-person HUD, with its input-trace cap and missing state/rank joins.
- The same [capture-readiness report](theron/THERON_CAPTURE_READINESS.md) records that the separate JP autosave remained in the opening story and the state inspector rejected its preview dimensions.
- [Theron skill-rank trace instrumenter](../scripts/instrument_mednafen_theron_pce_fast_skill_rank_trace.py) and [trace verifier](../scripts/verify_theron_skill_rank_trace.py) — capture up to eight 4,096-instruction windows at the static candidate entries and validate trace structure; acceptance does not prove helper or rank semantics
- [Theron V1 parity definition matrix](../parity-evidence/theron_v1_parity_definition_matrix.md) — acceptance criteria and evidence gates; use capture readiness for current route status
- [Theron ISO spawn-record projection](source-lock/theron-track02-spawn-record-iso-projection-20261101.md) — hash-verified US/JP ISO offsets and raw-BIN parity; pointer records 0–4 statically resolve to the five zone records, without inferring runtime spawn semantics
- [Theron spawn-source debug receipt](source-lock/theron-track02-spawn-debug-receipt-20261101.md) — native `--debug` output verified in three authentic JP and US runtime loops each against all 8 pointer and 5 zone source records; spawn selection and semantics remain unproven
- [Theron spawn-receipt verifier](../scripts/verify_theron_spawn_debug_receipt.py) — validates native debug logs against hash-authenticated JP/US raw BINs or MODE1/2048 ISO projections, including every decoded field and source offset
- [Theron JP boot-exchange input replay (2026-12-01)](source-lock/theron-disassembly/theron-jp-boot-exchange-input-replay-20261201.md) — earlier clean PCE Fast replay; bounded checks pass, but `$E11D` and the frame-2,880 guest-read join are absent; no handoff or gameplay is established
- [Theron System Card I/O/RAM trace filter](../scripts/instrument_mednafen_theron_syscard_io_ram_trace.py) — `run-path` retains `$EA4D`, `$EA50`, `$E162` and callback `$2259`; `boot-exchange` adds source-verified BIOS PCs, instruction-local X and `$E97A`/`$E97E` byte-pair checks. The cold capture passed this verifier, but did not reach `$E11D` or a game-owned consumer
- [Theron Drator row-consumer capture filter](../scripts/capture_theron_mednafen_live_trace.sh) — opt-in PCE Fast `drator-row` mode retains observed US reads at `$CBC9`/`$0DABC9` and `$45C3`/`$0D05C3` for `$1F093B-$1F093D`; the v2 parser checks address provenance only, three tooling loops pass, and the later authentic run's package remained rejected
- [Theron capture readiness](theron/THERON_CAPTURE_READINESS.md) — canonical current summary of native `--debug` evidence, reference captures, evidence limits, the latest matched JP state-only UP/control data-read trace, the cold JP route and empty BRAM result, and the JP active-map source-to-consumer acceptance chain
- [Theron JP Akutuba source-sector trace plan](source-lock/theron-disassembly/theron-jp-akutuba-map-source-sector-20261101.md) — identity-verified descriptor and four arrays map to raw Track 02 sector 308 / disc LBA 3674; the authentic JP `.mc0` source span maps to HuC CD-RAM page `$74`, while runtime selection remains unknown
- [Theron JP Akutuba exact-LBA capture filter](source-lock/theron-jp-akutuba-exact-lba-capture-tool-20261101.md) — `THERON_CAPTURE_PCE_FAST_EXACT_SOURCE_LBA=3674` gates CD data-port rows and FIFO-origin RAM receipts before their quotas without changing FIFO byte-origin tracking; the December 1 cold attempt enabled it but had zero matching reads, and no accepted authentic source-to-consumer join exists
- [Theron US standard-PCE saved-state map binding](source-lock/theron-us-authentic-standard-pce-state-map-binding-20261101.md) — all four US Akutuba arrays match authentic `HuC.SysCardRAM` bytes and saved MPR3 mapping; active map selection and same-event source provenance remain unresolved
- [Theron US `$C852` ordered call-window capture](source-lock/theron-disassembly/theron-us-c852-runtime-call-capture-20261101.md) — authentic US cold trace records `$C85E` `JSR $5039` followed by a `$5039` dispatch under MPR2 `$68`; live target bytes differ from the static candidate, live `$45C3` fails retail-source verification, and the wrapper rejects the capped package
- [Theron US MPR2 `$68` runtime-page source scan](source-lock/theron-disassembly/theron-us-mpr2-68-runtime-page-source-scan-20261101.md) — three identical searches of identity-checked raw US Track 02/19 found no contiguous 8 KiB page matching all 102 unique instruction windows; a separate authentic `$23AD` output matched 0/102 windows; documents the all-writer hook and capture-bound C852 schema v3; a new cold capture remains pending
- [Theron MPR2 `$68` runtime-page scan tool](../scripts/analyze_theron_runtime_mpr_page_source.py) — validates the complete 129-dispatch trace and source-media identities before matching observed instruction windows
- [Theron runtime-page write join verifier](../scripts/verify_theron_runtime_page_write_join.py) — requires schema-v3 C852 and all-writer sidecars bound by capture ID, wrapper receipt, full `$0D0000–$0D1FFF` range, uncapped status and SHA-256; nine fixture cases cover successful joins and fail-closed boundaries. No authentic same-session capture has exercised it, and it does not assign CD-source ownership
- [Theron US `$C852` stage-two call target](source-lock/theron-disassembly/theron-us-stage2-c852-call-target-5039-20261101.md) — static caller and target candidates are source-locked; the later live `$5039` bytes differ from this candidate, so runtime source ownership is unresolved
- [Theron `$C852` first-hit instruction-window sidecar](../scripts/mednafen_1.32.1_theron_pce_fast_44d2_runtime_code_window.patch) — independent 129-dispatch PCE Fast trace with registers/MPRs and completion receipt; JP state-only replay reported zero hits, while a later authentic US cold capture recorded the ordered call path
- [Theron `$3879` trace patch and authentic JP state-only result](../DONE-theron.md#2026-11-01--document-authentic-jp-state-only-3879-trace-and-intake-fix) — three-loop patch validation and SDL2 2.32.10 build; authentic JP state-only replay hit the shared 8,192-row cap before `$C852`, with no `$5039` execution
- [Theron Mednafen PCE Fast state inspector](../tools/inspect_theron_mednafen_pce_fast_state.py) — source-locked reader for authentic 1.32.1 `.mc0` sections, CD-RAM/MPR mapping, and embedded VCE/VDC0/VRAM/SAT snapshot inventory
- [Theron JP Akutuba trace-target planner](../tools/plan_theron_jp_akutuba_map_trace.py) — derives raw offsets and disc LBAs from the authentic JP Rev. 1 BIN after checking its full media identity; optional `--dump-grids` prints descriptor fields and all four maps as opaque raw tile bytes
- [Theron reference-capture runbook](theron/THERON_MAC_SDL_MEDNAFEN_LOCAL.md) — diagnostic capture constraints, including the aggregate trace-output budget; retired machine-specific build paths have been removed
- [Theron native Debug direct launch](source-lock/theron-native-debug-direct-launch-20261031.md) — confirms the Firestaff Run menu is bypassed; the startup probe did not load a dungeon
- [Theron PCE Fast `$C1FC` control-flow trace](source-lock/theron-disassembly/theron-pce-fast-tii-control-flow-20261031.md) — bounds a repeated 128-instruction context; input-conditioned transfer, teleporter association, and unknown map/field semantics do not prove player movement
- [Theron `$C1FC` retail TII source candidates](source-lock/theron-disassembly/theron-position-tii-retail-occurrences-20261101.md) — identity-checked scanner lists 21 raw Track 02 candidates per edition; no candidate is bound to the executing fetch, runtime CD read, active map or position semantics
- [Theron `$C1FC` retail TII source scanner](../tools/analyze_theron_position_tii_source.py) — authentic-media-only static candidate census, registered as a CTest; emits offsets and context hashes without source bytes
- [Theron T900 ground-item index candidates](source-lock/theron-t900-ground-item-index-candidates-20261101.md) — five matching ground-linked records across US/JP dungeons 3, 6 and 7 with source references and raw offsets; capture targets only, not quest-item or T900 semantics
- [Theron T900 evidence boundary](source-lock/theron_t900_proof_2026-08-08.md) — records admitted authentic data/provenance and the still-unproven original item consumer, with links to the newer ground-placement capture shortlist
- [Theron runtime record-table source join](source-lock/theron-disassembly/theron-runtime-record-table-consumer-20260814.md) — joins authentic Track 02 CD reads to `$611D` runtime record writes and the `$C3A0` caller; record roles remain unclassified and the T900 gameplay transaction is still unproven
- [Theron US `$C3A0` record-consumer disassembly](source-lock/theron-disassembly/theron-us-c3a0-record-consumer.asm) and [JP counterpart](source-lock/theron-disassembly/theron-jp-c3a0-record-consumer.asm) — regional authentic source windows for the table caller; static code does not classify the records or prove T900 semantics
- [Theron cold System Card RUN trace](source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md#2026-10-31-r5-callback-and-transfer-boundary) — joins the observed port bytes to a BIOS branch but does not observe a confirmed game handoff
- [Theron authentic empty JP BRAM M11 regression](../tests/test_theron_v1_m11_jp_empty_bram.c) — native UI rejection of the captured empty JP slot; positive JP progress restoration remains unverified
- [Theron JP PCE Fast input receipt](source-lock/theron-disassembly/theron-jp-pce-fast-scripted-input-receipt-20261031.md) — three authentic-state runs bind a scripted direction mask to its same-frame PCE Fast guest read
- [Theron JP PCE Fast input-gated VRAM trace](source-lock/theron-disassembly/theron-jp-pce-fast-input-gated-vram-trace-20261031.md) — corrected PC/raw gate admits 4,096 bounded VRAM commits after an authentic-state guest read; event ordering does not prove causality or parity
- [Theron `$C852` fetch-trace hook](../scripts/instrument_mednafen_theron_pce_fast_c852_fetch_trace.py) — bounded opt-in reference instrumentation; the isolated 2026-10-31 cold US run reached Drator `start`, `left-event` and `reentered-event`, recording 132 fetches. Its first five 512-byte windows match authentic Track 02 raw offset `$A3AD2`. Same-session writes and reads of offsets 6–8 are proven, and PC `$45C3` later copies the ten-byte row to a work buffer. Generated-row consumer semantics remain open.
- [Theron US `$C852` HuC6280 disassembly](source-lock/theron-disassembly/theron-us-c852-a3ad2-20261031.asm) — 512 source-matched bytes from authenticated US Track 02 at raw offset `$A3AD2`; source mapping is proven, while register semantics and generated-row consumer ownership remain open
- [Theron US Drator cold capture boundary](source-lock/theron-us-drator-c852-cold-capture-20261031.md) — records route reachability, the same-session row-byte join, the `$A3AD2` runtime source match, and the capture-verification boundary
- [Theron US Drator row-reader source candidates](source-lock/theron-disassembly/theron-us-drator-row-reader-source-map-20261101.md) — disassembles the `$CBC9`/`$45C3` reader candidates; constructed windows match four and three retail offsets, and the later live `$CBC6` fetch matches retail candidates while live `$45C3` fails source verification
- [Theron JP PCE Fast state comparison](source-lock/theron-disassembly/theron-jp-pcefast-input-state-compare-20261031.md) — three UP/control pairs share an event sequence from the `$44C1` guest poll through the `$D334`/`$D349` `$2912` transaction; ordering is repeatable, while causality and gameplay semantics remain unproven
- [Theron JP state-only UP/control data-read comparison](source-lock/theron-disassembly/theron-jp-state-only-up-control-data-read-20261101.md) — authenticated state-only pair verifies the `$44C1` scripted input read and 256 identical authentic-source-matched data reads; the reads precede the map arrays and no movement-command write is observed, so movement and renderer semantics remain open
- [Theron JP blocked-wall movement probe](source-lock/theron-disassembly/theron-jp-up-input-latch-blocked-wall-probe-20261031.md) — UP, neutral and DOWN leave the authentic F5 wall image unchanged; bounded position hooks record no movement, so this is not movement or renderer evidence
- [Theron JP state-only input/position comparison](../parity-evidence/verification/theron_v1_jp_state_movement_input_compare_20261031/README.md) — three Button II+UP runs repeat candidate-position TII transfers while matched Button II-only controls retain the prior bytes; map identity, field meaning, collision behavior and visual response remain unresolved
- [Theron JP title-action capture](source-lock/theron-jp-four-second-title-action-capture-20261031.md) — authentic cold JP route confirms four-second Button I holds on NEW GAME and FILE 1 advance into Akutuba; `.mc0` is an emulator state, not BRAM, and no game-owned loader join or native hold-timing parity is claimed
- [Theron PCE Fast input/state comparison verifier](../scripts/verify_theron_pcefast_input_state_comparison.py) — checks a hash-bound UP/control trace manifest and ordered RAM evidence
- [Theron US PCE mouse-held capture](source-lock/theron-disassembly/theron-us-pce-mouse-held-command-capture-20261031.md) — repeated guest mouse-read and candidate command-consumer receipts; save-state replay has no runtime CD provenance
- [Theron US saved-state scripted-input boundary](source-lock/theron-disassembly/theron-us-state-scripted-input-boundary-20261031.md) — non-BIOS read PCs and changed snapshots, but ambiguous standard-PCE/PCE Fast trace records; no action or renderer mapping is established
- [Theron US cold `$E009` capture boundary](source-lock/theron-disassembly/theron-us-cold-select-i-hold-e009-capture-20261031.md) — earlier raw-mask-verifier result, retained as historical evidence
- [Theron US returned-mask capture](source-lock/theron-disassembly/theron-us-cold-scripted-input-returned-mask-20261031.md) — three scripted inputs reach System Card polls; no game-owned poll or runtime CD source provenance was observed
- [Theron System Card RUN trace](source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md#2026-10-31-r5-callback-and-transfer-boundary) and [bounded `$EA3B` disassembly](source-lock/theron-disassembly/theron-system-card3-ea3b-20261031.asm) — callback byte and BIOS branch evidence; game handoff remains unobserved

- [Theron JP cold map-byte writer capture (2026-11-01)](source-lock/theron-disassembly/theron-jp-cold-map-byte-writer-capture-20261101.md) — authentic cold route rejected before game handoff; documents the PCE Fast input-verifier correction, remaining event-consumption blocker, trace limits, and evidence hashes

## Per-game technical notes

Focused implementation, format and parity notes are grouped by game. These
pages provide starting points; current support claims remain in the status
documents above and in the per-game TODO/DONE logs.

| Folder | Starting points |
|---|---|
| DM1 (`docs/dm1/`) | [V1 bug audit](dm1/DM1_V1_BUG_AUDIT.md), [placeholder inventory](dm1/DM1_PLACEHOLDER_INVENTORY.md) |
| CSB (`docs/csb/`) | [graphics gaps](csb/csb_gap_graphics.md), [mechanics gaps](csb/csb_gap_mechanics.md) |
| DM2 (`docs/dm2/`) | [overview](dm2/dm2_overview.md), [platform variants](dm2/dm2_variants_platform.md) |
| Nexus (`docs/nexus/`) | [startup](nexus/nexus_startup.md), [file classification](nexus/NEXUS_FILE_CLASSIFICATION.md), [frame 119 menu source joins](nexus_vdp1_menu_frame119_source_join.md), [frame 13162 DGN command replay](nexus_vdp1_frame13162_dgn_window.md), [Ymir gameplay VDP priority composition](nexus_ymir_vdp_priority_composition.md), [cold-boot frame 13162 composition](nexus_vdp1_coldboot_frame13162_composition.md) |
| Theron's Quest (`docs/theron/`) | [capture readiness](theron/THERON_CAPTURE_READINESS.md), [exact-frame snapshots](theron/THERON_EXACT_FRAME_SNAPSHOT.md), [capture runbook](theron/THERON_MAC_SDL_MEDNAFEN_LOCAL.md), [real-data inventory](theron/THERON_REALDATA_INVENTORY.md), [input guide](theron/theron_input.md) |
| Shared engine and UI (`docs/shared/`) | [launcher options](shared/menu_options.md), [DM1 original entrance reference](shared/menu_startup.md), [champions](shared/champ_classes.md), [AI](shared/ai_creature.md) |

## Active per-game work logs

These files record implementation evidence and the remaining gaps for each
game. Read them with the status matrix above: a completed focused check closes
only the behavior and edition it names.

- [Dungeon Master TODO](https://github.com/yeager/firestaff/blob/main/TODO-dm1.md) and [DONE log](https://github.com/yeager/firestaff/blob/main/DONE-dm1.md)
- [Chaos Strikes Back TODO](https://github.com/yeager/firestaff/blob/main/TODO-csb.md) and [DONE log](https://github.com/yeager/firestaff/blob/main/DONE-csb.md)
- [Dungeon Master II TODO](https://github.com/yeager/firestaff/blob/main/TODO-dm2.md) and [DONE log](https://github.com/yeager/firestaff/blob/main/DONE-dm2.md)
- [Nexus TODO](https://github.com/yeager/firestaff/blob/main/TODO-nexus.md) and [DONE log](https://github.com/yeager/firestaff/blob/main/DONE-nexus.md)
- [Theron's Quest TODO](https://github.com/yeager/firestaff/blob/main/TODO-theron.md) and [DONE log](https://github.com/yeager/firestaff/blob/main/DONE-theron.md)

## Wiki map

The checked-in pages under [`docs/wiki/`](wiki/) are the source for the GitHub
wiki and are copied by `scripts/sync_wiki.sh` during release work.

### CSB Atari ST provenance

- [CSB Atari Mania reference](csb/CSB_ATARIMANIA_REFERENCE.md) — local Atarimania
  print-PDF provenance, stated product facts and strict evidence boundary.

### Per-game pages

- **DM1:** [technical reference](wiki/DM1-Technical-Reference.md), [PC34 internals](wiki/DM1-PC34-Internals.md), [reverse engineering](wiki/DM1-Reverse-Engineering.md), [FM Towns guide](wiki/DM1-FMTowns-Guide.md)
- **CSB:** [technical reference](wiki/CSB-Technical-Reference.md), [DSA and saves](wiki/CSB-DSA-and-Save-Internals.md), [FM Towns guide](wiki/CSB-FMTowns-Guide.md), [reverse engineering](wiki/CSB-Reverse-Engineering.md)
- **DM2:** [technical reference](wiki/DM2-Technical-Reference.md), [GDAT internals](wiki/DM2-GDAT-Internals.md), [reverse engineering](wiki/DM2-Reverse-Engineering.md), [platform status](PLATFORM_STATUS.md)
- **Nexus:** [technical reference](wiki/Nexus-Technical-Reference.md), [DGN/PRS3](wiki/Nexus-DGN-and-PRS3-Internals.md), [SAL/MAP](wiki/Nexus-SAL-MAP-Internals.md), [reverse engineering](wiki/Nexus-Reverse-Engineering.md)
- **Theron:** [technical reference](wiki/Therons-Quest-Technical-Reference.md), [Track 02 internals](wiki/Therons-Quest-Track02-Internals.md), [reverse engineering](wiki/Therons-Quest-Reverse-Engineering.md), [input notes](theron/theron_input.md), [capture readiness](theron/THERON_CAPTURE_READINESS.md)

### Shared pages

- [Wiki home](wiki/Home.md)
- [Reverse-engineering index](wiki/Reverse-Engineering-Index.md)
- [Game data](wiki/Game-Data.md)
- [Game-data formats](wiki/Game-Data-Formats.md)
- [Architecture](wiki/Architecture-Overview.md)
- [Building and installing](wiki/Building-and-Installing.md)
- [Parity evidence](wiki/Parity-Evidence.md)
- [Platform guides](wiki/Platform-macOS.md)
- [Release process](wiki/Release-Process.md)

## Evidence vocabulary

- **Source-locked:** behavior is anchored to a reference source or disassembly and guarded by a focused test.
- **Real-data verified:** the tested asset is identified by its canonical hash and the relevant parser/loader contract passes.
- **Runtime proven:** the real-data path reaches the claimed runtime milestone.
- **Playable:** the public route has end-to-end original-data runtime proof. At present this label is reserved for the DM1 PC 3.4 V1 route.
- **Fixture-only:** useful for a narrow parser or state-machine contract, but not evidence for original-media rendering.

## Rebuilding the documentation

Documentation changes are ordinary repository changes. Before publishing a
release, run the focused tests for the affected game, check Markdown links and
run the build/CI commands in [CI.md](CI.md). Do not commit original game data,
emulator saves, private capture logs or generated placeholder art.

**Last reviewed:** 2026-12-04. This index includes the latest JP
directional state-only trace and links current Theron source-analysis,
capture-readiness, and native-runtime evidence. It reflects the source and
authenticated-media limits recorded on the linked status and per-game
work-log pages. The complete Mednafen 1.32.1 patch-only chain, including the
new `$3879` window extension, applied in three consecutive isolated loops; a
separate pass with PCE Fast enabled also passed. The instrumented PCE Fast
emulator built against SDL2 2.32.10 and passed isolated startup/runtime
version verification. A later authentic US cold replay records the ordered
`$C852`→`$C85E`→`$5039` dispatch in a complete 129-instruction sidecar; live
target bytes differ from the static candidate, and the capture package was
rejected at `$45C3` source verification and trace caps. See the
[US call-window report](source-lock/theron-disassembly/theron-us-c852-runtime-call-capture-20261101.md)
and [Theron capture readiness](theron/THERON_CAPTURE_READINESS.md).
A rebuilt cold US replay
reached Drator `left-event` and reentry, and captured 132 `$C852` fetches at physical
`$0DC852`; the first five 512-byte windows exactly match Track 02 offset `$A3AD2`. The filtered
consumer trace hit its cap after recording the same-session row write/read
match and a later ten-byte TII copy. Callback-state verification passed. The
8,388,608-row BIOS trace is explicitly truncated; its streaming verifier
processed the file at about 18 MB RSS and correctly rejected the truncation
marker. The runtime `$C852` source is mapped to Track 02 raw offset `$A3AD2`; downstream buffer semantics remain open; the wrapper rejected the capped BIOS trace. A corrected PCE Fast state capture validates the
input-gated VRAM trace
after the authentic guest read; its bounded 4,096-row receipt does not establish
causality or a renderer join. A cold US follow-up validates three scripted inputs at System Card
controller polls, while its `$E009` dispatch remains unjoined to game-owned
polling and runtime CD data; native support status is unchanged. Each receipt
remains bounded to its cited edition, route and test; it does not imply
complete parity.

The reference capture wrapper now offers a BIOS run-path PC filter for the
source-locked `$EA4D`, `$EA50` and `$E162` accesses and callback target
`$2259`. Its instrumenter, streaming verifier and wrapper regressions passed
three loops. The later authentic US cold capture used this filter but remained
rejected at trace caps and live `$45C3` source verification, so native support
status is unchanged. See [capture readiness](theron/THERON_CAPTURE_READINESS.md).

The December 1 JP cold trace shows `$90` recurring between `$C8`/`$D0` phases.
The source-locked BIOS listing shows `$D0` reading `$224C,X` and writing that
byte to `$1801`; command semantics remain unknown. The source-verified
`boot-exchange` filter passed on a cold authentic capture with 122 paired
indexed reads/writes. The run's verified RUN input reached BIOS poll `$E4C5`,
then followed `$E176`/`$CC17` into status polling without `$E11D`, a CD IRQ, or
game-owned polling. See the [System Card exchange analysis](source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md).

The 2026-11-01 ISO projection receipt also binds the same eight creature-pointer
and five regular-spawn zone records from the authenticated US and JP full ISO
projections as from their regional raw BINs. Pointer records 0–4 resolve in
order to the five zones in both variants; records 5–7 have zero offsets.
Native ISO dungeon startup admits these records as source metadata. This static
join does not establish runtime pointer selection, category semantics, runtime
consumers or RNG behavior. See the [projection source lock](source-lock/theron-track02-spawn-record-iso-projection-20261101.md).
