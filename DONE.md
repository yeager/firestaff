# Firestaff DONE — cross-game completed work

## 2027-01-01 — A tidier launcher and command line

The launcher draws with its own lettering (Alegreya, OFL, subset in
`assets/fonts/`), full-size game pictures and one gold selection colour. The
save list and the change log had no Modern view and showed the main menu; they
have one now. Mouse areas are unchanged apart from the save list, whose rows
share their numbers with the renderer in `include/menu_row_metrics_m12.h`. The
launcher is always scaled smoothly (`M11_Render_PresentLauncherRGBA`), since
nearest-neighbour scaling drops rows from small letters.

`po/translations_other.py` held English text for 13 languages and wrote it over
the checked-in translations on every update. Those tables are empty now.

`--help` fits 80 columns and is grouped; unknown options get a suggestion;
`--scan-data` ends with the number of games that can be started.

Checked in a real window under Xvfb in Swedish at 1920x1080 and 1366x768 without
game files. Without an installed CJK font, Japanese, Chinese and Korean still
use the bitmap letters, which lack some characters.

## 2026-12-31 — The originals beside Firestaff in emulators

DM1 PC 3.4, CSB Atari ST 2.1 and DM2 DOS were run in DOSBox and Hatari and
compared with Original mode: DM1 and CSB tick by tick, DM2 by its pictures. The
method, the results and what was not compared are in
`docs/parity/ORIGINAL_EMULATOR_COMPARISON.md`. The open CSB differences are in
`TODO-csb.md`. This entry records the measurement, not the fixes.

## 2026-12-30 — One renderer for the macOS item comparisons

The macOS CI job took 115 to 179 minutes, most of it in 19 item tests of 716 to
1,026 s each. Two-frame tests cost about as much as tests with many frames, so
the time was start-up in Apple's software OpenGL, repeated by every process.
`dm1_modern_item_batch_gl` runs the same 19 sources, frames and checks on one
renderer, as the game does. CI runs it and the creature comparison in a new
`modern-gl-macos` job beside the build, which fails if either test is skipped.
No check was removed. What the batch no longer covers is creating and
destroying a renderer once per item; the creature, contact shadow and smoke
tests still create their own.

On Linux with Mesa's software OpenGL the batch passes in 24 s with the same
output as the 19 separate tests, and a fault injected for one coin type fails
only the coin test.

The first hosted run, 52844944064, took 23 minutes in all, against 115 to 179.
`cmake-build (macos-15)` took 15.5 minutes and `modern-gl-macos` 23, of which
the batch ran for 20. In the batch, set-up took 0.2 s and the first test, with
two frames, 152 s. A separate coin process in run 52806750771 had needed 819 s
for set-up and 180 s for its first frame. Why set-up was so slow there is not
known.

## 2026-12-29 — Ambient sound playback

AMBIENT SOUND and AMBIENT VOLUME now control a looping SDL3 stream. The layer
reads `underground.wav`, `combat.wav` or `quiet.wav` from
`~/.firestaff/ambient`. It accepts any encoding `SDL_LoadWAV` decodes, up to
64 MiB. OGG, MP3 and FLAC were listed by the old resolver but never had a
decoder, so they are no longer matched. Firestaff ships no ambient audio.

The setting stays off by default and has no effect in Original presentation.
Master volume and mute apply, host pause holds the loop, and game-view
shutdown stops it before the launcher returns. Combat uses the GROUP.C
F0207:1691 attack timestamp with the 25-tick F0304 window and is DM1 only.
Resting selects the quiet file in DM1, CSB and DM2.

`m11_ambient_layer` plays generated WAV files through SDL's dummy driver and
measures the device mix: level at several volumes, context switching, and
silence when off, stopped, missing, unsupported or corrupt. Scene selection is
tested with synthetic view states. No original media or audio hardware was
used.

## 2026-12-29 — Correct the scanner test's cache filename

`asset_find_by_hash` now reads `asset_scan_cache_v2.dat`, the file the scanner
writes. Its only cache-content checks ran when `7zz` was installed, so hosts
without it passed despite the stale name. A new assertion checks the digest of
a natively read ZIP member; it fails with the old name and passes with the new
one. The test also uses a private home, so parallel scanner tests cannot
overwrite its cache. `asset_find_by_hash` and
`asset_find_by_hash_iso_case_duplicate` passed on Linux without `7zz`. The 7z
cases were not run or changed.

## 2026-12-29 — UI SCALE for host-owned in-game text

In V2.0, V2.1 and V2.2, UI SCALE 150 and 200 now enlarge the text Firestaff
draws over the game: the session timer reminder and dialog, the return
confirmation, host plaques, rest and death notices, the F10 panel, the FPS
counter, achievement notifications, the combat log and the host map labels.
Text that does not fit wraps or steps down to the largest size that does.
Source-owned text and imagery are not scaled, and Original mode is unchanged.

The F10 panel, the return confirmation and host plaques take their pointer
areas from the layout they draw. This also corrects plaque choices in the
replaced V2 HUD, which previously tested the original dialog's click zones.

`m11_host_text_ui_scale` compares 100% frames with hashes recorded before the
change, checks Original mode at every setting, clicks drawn choices, tabs and
rows, and checks 19 translations at 150 and 200. It uses no original media.
See [docs/UI_SCALE.md](docs/UI_SCALE.md) for the inventory and the checks that
were not run.

## 2026-12-28 — Refresh DM1 source references

The DM1 catalog updater now replaces stale I34E source locations before
extracting current ones. The original ENDGAME.C comments and translations
remain unchanged. Regeneration and the subsequent catalog check passed.

## 2026-12-23 — Preserve startup progress aspect on ultrawide displays

The 16:9 startup intro and modern scan progress surfaces now fit inside the
window at their native aspect instead of stretching across a 32:9 display.
The main launcher still uses its full-window presentation. The focused
3840x1080 rectangle test expects a centered 1920x1080 surface, and the
authentic-media startup intro capture test passes. A physical 32:9 display
capture remains open.

## 2026-12-17 — CSB single rune input

The F31 spell control accepts a single power rune through the native cast
route, which clears the incomplete spell. Empty spells remain rejected.

## 2026-12-17 — CSB D1C teleporter and F31 spell runes

D1C draws the native visible teleporter field. F31 spell runes use the
original C261–C264 zone centers, including the one pixel horizontal offset.

## 2026-12-17 — CSB teleporter fields and hand labels

D3C and D2C now draw the visible native teleporter fields. Turning refreshes the
status box for a held compass. F31 leader hand labels use source glyph geometry
and the Japanese text route when required. Full field and object interleaving
and matching F31 ROM captures remain open.

## 2026-12-17 — CSB distant side teleporters

D3L2/R2 teleporters now retain the native viewport tail for footprints
and fields before the teleporter pass.

## 2026-12-17 — CSB movement stamina and floor ornament coverage

The source versions preceding MEDIA346 spend movement stamina for dead
champions without queuing damage. Added coverage for all eleven G0191 floor
ornament offsets and their upper bound.

## 2026-12-17 — CSB front inscriptions, formation and torch icons

Closed fake walls now expose their front inscription. F31 formation icons use
relative cells and the F31 held ordinal. Torch charge changes invalidate the
status and action hand only when their source icon changes.

## 2026-12-17 — CSB fake wall faces and invisible portraits

Closed fake walls retain explicit text and sensor faces without random wall
ornaments. F31 inventory portraits now apply the source requested invisibility
hatch. The alternating pattern follows the platform source; its exact EGB
starting phase still needs a matching original capture.

## 2026-12-17 — CSB near stairs, wall impacts and inventory frames

Restored F0125/F0126 near side stairs and wall collision damage at map
boundaries. F31 inventory status frames now follow the native food, water,
poison and attribute conditions.

## 2026-12-17 — CSB front wall faces and native identity

Restored the side and front wall ornament passes for D2L/R and D3L/R,
with an explicit CSB gate in the shared viewport. D1L/R side stairs use
their native zones. Wall collisions now
request the source damage sound. F31J identity text uses native name and
title bytes and clips the C553 glyphs to the viewport.

## 2026-12-17 — CSB pit, stair and inscription composition

Matched the D1C ceiling path for open pits and front stairs to ReDMCSB.
Corrected F31J ASCII inscription background and F0107 shadow and foreground
placement while preserving transparency for Japanese glyphs. F0107 retains
the first three lines of longer text. Corrected the D1C door floor ornament
and waking after lightning damage rounds to zero. The focused viewport and
inscription tests passed on trv2. The preceding CSB V1 non-media suite
reported 450 tests, with six skipped; it predates these changes.

The shared door floor path is explicitly enabled only by CSB. It now draws
the D1 and D2 side and center door ornaments and D3 center door ornament
in source order. D3 front and side stairs use the native placement.
F31 spell closure clears only the C013 area. Blocked movement preserves
the input commands specified by each source variant. Physical
projectiles wake the party when armor rounds positive damage to zero, but
do not damage or wake a resurrection candidate. F31E action labels use
the native C699 text instead of translated UI strings.

The CSB V1 non-media suite was rerun on trv2: 450 tests, six skipped.
Focused local original-media checks passed for FM Towns English and
Japanese, Amiga graphics and Atari text. These checks linked current CSB
owners with existing host libraries; they do not prove full visual parity.

## 2026-12-17 — Theron scanline rendering

Added staged RGBA scanout using live VDC/VCE state per line. The pinned
US frame 2951 reference matches all 64,000 active pixels. Static snapshots
differ for this frame. The source scheduler and host viewport integration
remain open. The bounded ground owner now composes scan and draw entry.

## 2026-12-17 — Theron scene boundaries

Verified the live ground selector and square-scan scratch clear against
regional media and trace evidence. Added the bounded ground return and
regional draw-entry projection. Cold viewport publication now supports
deferred host presentation and rejects a changed world pose. The source
CPU and IRQ scheduler remain unconnected to M11.

## 2026-12-17 — Theron cold draw gate

Bound the cold draw gate to the initialized regional owner and active
nested schedule. The adapter verifies the world snapshot and clears
the source busy byte. The caller owns entry and IRQ delivery.

## 2026-12-17 — Theron host scene scan

Bound pending regional scene publication to the host scan start event.
The adapter forwards scan events and rejects stale poses. Source CPU
scheduling and SDL runtime integration remain open.

## 2026-12-17 — Theron base palette continuation

Added the source-owned $C1E4 continuation with explicit external
call returns and live scratch. The scheduler rejoins the selector at
$C26C. Regional media tests cover the supported transitions.

## 2026-12-17 — Theron ground entry bridge

Bound the source ground entry to live selector fields and the mapped
sample. Verified the scratch-save trampoline and corrected its API
description. The bridge stops at the ground scan boundary.

## 2026-12-17 — Theron projection arithmetic

Added the bounded source arithmetic routine with scratch and register
results. Regional instruction comparisons cover controlled inputs.
Live scene entry and CPU timing remain caller-owned.

## 2026-12-17 — Theron sprite palette scheduling

Bound the first sprite palette resume to the live mapped bank. The US
cold reference matches 32 sprite colors alongside the verified background
colors. The middle sprite block and IRQ timing remain caller-owned.

## 2026-12-17 — Theron world selector prefix

Bound the source selector prefix to authenticated world extents and
explicit caller X. Regional media tests cover the unchanged route,
invalid banks and mismatched world identity. Later caller state remains
externally owned.

## 2026-12-17 — Theron source projection and display checks

Corrected the ground projection to use live source index $29 and
comparison byte $BB. Corrected the repeated background palette upload
and verified 48 US colors against the captured owner. The US frame
5135 display regression matches all 64,000 active pixels from captured
device state. Live scene ownership remains open.

## 2026-12-17 — Theron open-scan projection

Added the bounded $5764 projection through the $570D call and return
boundary. Regional instruction tests cover all coordinate bytes and four
selector/dimension variants. Far-call execution and live timing remain
caller-owned.

## 2026-12-17 — Theron open-scan continuation

Added the bounded $5803 source projection through the $5764 call boundary.
The JP/US BIN/ISO instruction tests compare RAM and registers across all
input X, direction and table indices. Live execution of this branch remains
unobserved in the cold capture.

## 2026-12-17 — Theron US cold draw and adjacent visibility

Added the bounded US cold shadow and draw path and composed the adjacent
visibility call, target and masks. US BIN/ISO cold draws and JP/US BIN/ISO
visibility checks passed on trv2. Live frame ownership remains unresolved.

## 2026-12-17 — Theron scene square scan and visibility target

Added source-checked JP/US square scanning and adjacent visibility target
projection and square dispatch. The square scan matches three cold JP calls
through the observed RAM and bank boundaries. Dispatch was checked against
regional instructions for all tile and direction byte combinations. The visibility target was checked against independent
instruction execution for 24,000 JP cases. Both source readers accept authentic
JP/US BIN and ISO media. The helpers still require caller-owned live state and
trampolines. They do not establish complete native scene rendering.

## 2026-12-09 — Require and package desktop SDL3_ttf

Desktop configuration now fails early when SDL3_ttf development files are
missing; iOS and Android retain the bitmap fallback. macOS and Steam Deck
AppImage packaging require and bundle the linked SDL3_ttf runtime library.
Build instructions and the generated SPDX SBOM identify the dependency. The
SPDX regression and shell syntax checks pass, and a local SDL3_ttf runtime
probe initializes and shuts down the extracted Ubuntu runtime package. Full
Firestaff and platform package builds remain unverified in this environment.

## 2026-12-08 — Declare SDL3_ttf package requirements

Linux RPM metadata now declares the SDL3 and SDL3_ttf runtime packages and the
SDL3_ttf development pkg-config dependency. Steam Deck AppImage and macOS package
builders now fail if SDL3_ttf cannot be found and bundle it with Firestaff,
preventing packages that install but fail to launch with a missing
`libSDL3_ttf` library. Debian and Steam Deck package metadata already declare
SDL3_ttf. Shell syntax and whitespace checks pass; package artifacts were not
built in this check.

## 2026-12-06 — Update README campaign and IIGS status

Refreshed the README with verified IIGS D3 ornament coverage and separated
unpublished map-3 campaign experiments from the public replay. The latest
local combat attempt still ends in a party death; no campaign completion is
claimed. Checked README local links and whitespace. Documentation only.


## 2026-12-06 — Refresh README verification boundaries

Updated the README to distinguish the integrated off-party/explosion test
snapshot from subsequent melee-journal and IIGS ornament checks. Removed the
superseded combat snapshot summary, retained the failed natural campaign
boundary and historical map-5 qualification, and made deferred savegame work
explicit. Checked local documentation links and whitespace; no runtime code
or game media changed.


## 2026-11-01 — Resolve modern-art paths with external game-data storage

Added a shared resolver for per-game V2.2 modern-art manifests, material
gates and the DM1 reviewed-pack receipt. It maps canonical media paths back
to the logical Firestaff profile when `~/.firestaff/data` is a symlink to an
external volume, and preserves sibling mappings for custom roots. The focused
`fs_game_modern_asset_dir` CTest passed for all five game IDs and the custom
root case; changed C files passed syntax checks and the incremental Firestaff
build linked successfully. The authentic-media `--presentation-mode v22`
matrix then confirmed that every game still resolves to v21. DM1 now reports
its manifest at the profile's actual `assets/dm1/modern` path, but its
source-material and review-receipt gates correctly remain closed for its
generated PBR pack. CSB's source pack remains partial with unbound viewport
projections; DM2, Nexus and Theron remain fail-closed. GitHub Actions run
41269568862 passed on macOS, Linux and Windows. This closes only external-root
discovery; it does not claim a visible V2.2 effect or relax material gates.


## 2026-10-31 — Native Theron US Continue and JP fresh-start revalidated

An isolated macOS Debug build ran the authentic US Continue route with
Ak-Tu-Ba-complete Backup RAM and the Japanese fresh-start route with each
region's hash-verified Track 02. Both focused CTest cases passed; their
wrappers use isolated user-data roots and verify that source media stays
unchanged. The tests cover bounded startup, US Continue/save routing and
native input transactions, not retail-frame parity or complete Theron
gameplay. See the [Theron work log](DONE-theron.md) and
[capture-readiness record](docs/theron/THERON_CAPTURE_READINESS.md).


## 2026-10-31 — Authentic Japanese Theron fresh-campaign handoff

Added an M11 integration check that starts an authentic Japanese Theron's
Quest campaign from the title, selects Ak-Tu-Ba, admits the eight source roster
names through the Soul Room, selects Theron, and reaches source-verified level
0. The wrapper requires the installed `TQJP02.bin` size and MD5 and isolates
save paths; the test asserts there is no Continue claim or fabricated quest
progress. The new CTest built with warnings as errors and passed three
consecutive runs against the original media. This verifies that JP startup
route only; it does not establish full Theron gameplay or platform parity.


## 2026-10-30 — Keep RetroAchievements startup diagnostics behind `--debug`

The CLI emitted RetroAchievements credential status whenever the feature was
enabled, even without `--debug`. The status line is now debug-only, while the
runtime still applies its configuration and processes events normally. The
regression runs an enabled no-debug launch and requires silence, then runs with
`--debug` and confirms status output while ensuring the API token is never
printed. The focused test passed against the current build. This is a logging
change; it does not alter achievement authentication or game startup.


## 2026-10-30 — Authentic pointer selection for priority games

Added an independently runnable real-media M12 selector check for DM1 PC,
CSB Atari ST, and DM2 Amiga. Each route clicks the game, platform, and Original
presentation cards and verifies that the selected authentic archive reaches
the matching launch handoff. The check snapshots the source archive hashes,
and skips as a whole when any required original archive is unavailable. All
three routes passed against the installed game data using the SDL dummy video
driver. This verifies the scripted menu pointer path and media handoff; it does
not establish native mouse behavior or complete platform/gameplay parity.

## 2026-10-29 — Launcher horizontal keys in Game Options

The SDL keyboard path now routes Left and Right to Game Options, where the
selected platform, edition, and option values can be changed. Before this
fix, horizontal arrows were translated only in Settings, so the real-media
CSB version-selection menu could not use its keyboard edition control. The
settings key-routing test and authentic CSB Amiga 3.5 menu-selection CTest
passed. A full-app SDL dummy run with the original CSB Amiga 3.1 media also
used one Right key in Game Options and handed off `amiga31-multi`. The full
real-media picker regression now includes that route. On 2026-10-29, its
platform-only matrix completed with exit code 0 against the installed
originals: DM1 PC/Atari/Amiga, CSB Amiga (including the Right-key edition
change)/Atari, and DM2 PC/Amiga (eight handoffs). Active-game input and
text-edit arrows remain routed to their existing handlers; native physical
keyboard behavior and full CSB gameplay parity are not claimed.

## 2026-10-28 — DM1 HoC floor pressure plate

The authentic PC34 Hall of Champions plate at map 0 (6,9) now renders from
the original 62x21 C10 graphic. The viewport clips it at native size into the
64x25 G0206 D1C zone instead of dropping it when the bitmap is smaller than
the zone. A real-media regression confirms its pixels contribute from the
approach pose; Linux compilation and the focused PC34 CTest passed. Other
platform and viewport parity remains open.

## 2026-10-28 — Unsupported game/platform CLI regression coverage

The fail-fast CLI test now covers both CSB PC and DM2 Atari ST. Against the
TRV2 app build, both combinations emitted their game-specific diagnostic and
exited before SDL renderer initialization or media scanning. The test requires
no game archives and does not imply that other game/platform routes have been
fully verified.

## 2026-10-28 — CSB Atari archive discovery in return-to-menu test

The authentic return-to-menu regression now falls back to the installed
`Chaos Strikes Back.stx` when the historical `chaos_strikes_back_ftl.zip`
alias is absent. It does not treat an Amiga FTL ZIP as Atari media. An explicit
`FIRESTAFF_CSB_ATARI_ARCHIVE` override still takes precedence. On TRV2, the
CSB Atari ST and mixed CSB Amiga/Atari return cases passed with authentic
media and the updated test script. Both reported availability for all five
games after returning to the launcher. Nexus and Theron were detected only;
they were not launched. This covers the tested return/rescan route and does
not establish full platform or visual parity.

## 2026-10-27 — CLI text-option values fail before startup

The argument parser now rejects a following command-line switch when a
value-taking text option such as `--script`, `--data-dir`, `--theron-native`,
or `--save` has no value. Previously, for example, `--data-dir --debug` could
consume `--debug` as a path and continue into launcher startup. The CLI option
regression test covers the affected forms; the app build, unsupported-platform
matrix, and authentic DM1 PC Swedish scan-label test passed. The check prevents
malformed commands from falling through into game-data discovery; it does not
change valid option values.
Relative paths beginning with a single dash remain accepted as values.

## 2026-10-25 — Nexus event-44 analyzer regression coverage

The new event-44 instruction checks passed against the hash-verified retail
DM.BIN and RLOWFIX.BIN on the build host. Updated the analyzer's small opcode
fixtures for the four newly checked words and added independent corruption
checks for each word. All 23 analyzer unit tests pass. These fixtures test the
real-data evidence tool; they do not establish retail mouse-action parity.

- 2026-10-25: Rebuilt after the DM2 RECT_7 presentation extraction and ran
  authentic DM2 FM Towns, Macintosh and Amiga startup/runtime checks. FM Towns
  passed its CLI, cache, menu, first-party and runtime screenshot routes in
  425.24 seconds. Macintosh and Amiga native CLI checks passed in 191.79 and
  121.03 seconds. Direct-click launcher and DM1 FM Towns click-geometry tests
  also passed. These scripted/headless checks preserve the tested routes; they
  do not establish full cross-platform visual or physical-input parity.

- 2026-10-25: Added opt-in `fast-dev` and `fast-dev-ccache` CMake presets for
  app-only Ninja builds. On this host, the app-only configuration took 3.17
  seconds versus 5.42 seconds with tests enabled. The app-only build graph has
  2,321 compile invocations versus 16,891 commands in the full test graph;
  end-to-end compile time was not measured.

- 2026-10-25: Audited the published v3.0.411 macOS arm64 executable against
  the installed original-media collection. Direct `--game` boot probes
  resolved DM1, CSB, DM2, Nexus and Theron's Quest to authenticated editions.
  The M12 no-game picker passed keyboard and mouse selection for all five
  games. The separate original-media runtime test reached an active first
  dungeon runtime for DM1, CSB and DM2. Direct-start exit and mouse return to
  the launcher passed for those three priority games; each return rescan
  reported all five games. `test_firestaff_cli_game_option_forms.sh`,
  `test_dm1_v1_m12_auto_multi_platform_menu.sh`,
  `test_csb_v1_fmtowns_native_cli_boot.sh`,
  `test_m12_main_menu_game_selection_real_media.sh`,
  `test_m12_main_menu_runtime_real_media.sh`, and the `direct-exit` and
  `mouse-return` modes of `test_return_to_menu_rescans_dm1_csb_dm2_real_media.sh`
  passed. Original media stayed outside Git. These runs used SDL's dummy
  display/audio drivers: they verify the exercised CLI/menu/runtime routes,
  not physical input, native display or audio, full gameplay, or visual parity.
  The full runtime test covered DM1/CSB/DM2; Nexus and Theron were verified at
  menu handoff and short CLI boot-probe only.

- 2026-10-24: Fixed gamepad `Use Item` dispatch for Theron's native runtime.
  The shared M11 mapper now emits the dedicated `M12_MENU_INPUT_USE_ITEM`
  token instead of generic `M12_MENU_INPUT_ACTION` (wait/tick). Added a
  regression for gameplay and menu contexts; the focused bridge test passed
  three repeated runs. This corrects host input translation, not original
  retail item-use/T900 semantics.

- 2026-10-24: Rebuilt the current-source `firestaff` executable and reran
  `test_m12_main_menu_game_selection_real_media`; all 16 menu routes passed.
  Keyboard and mouse selected DM1, CSB and DM2 from the five-game launcher,
  and both input methods selected Nexus and Theron. Keyboard routes also
  selected DM1/CSB/DM2 when each game's own directory was the scan root, and
  the default `~/.firestaff/data` root launched all three without CLI game or
  data-dir options. Original media hashes stayed unchanged. SDL dummy verifies
  launcher input and handoff, not native presentation or full gameplay.

- 2026-10-24: The current Xcode-built macOS arm64 executable accepted direct
  `--game <id> --debug --boot-probe --boot-probe-frames 2 --duration 0`
  launches against all five authentic installed data folders. The selected
  defaults were DM1 FM Towns EN, CSB FM Towns EN, DM2 FM Towns JA, Theron's
  Quest PC Engine US and Nexus Saturn JA. Each emitted a game-handoff receipt
  and exited successfully. The short probe reached DM1's runtime but only the
  title/startup phases for the other games; it does not prove they reach an
  active dungeon or establish native display/audio parity.

- 2026-10-24: Rebuilt the current macOS arm64 launcher and reran the no-game
  M12 main-menu selection matrix against the installed authentic media.
  Keyboard and mouse selection each handed off to the expected original
  edition for DM1, CSB, DM2, Nexus and Theron's Quest. The DM1/CSB/DM2 routes
  also passed with each individual game directory used as the scan root, and
  with the ordinary `~/.firestaff/data` root and no `--game` or `--data-dir`.
  These are authentic-media launcher handoff checks under SDL's dummy display;
  they do not establish native display parity or complete gameplay parity.

- 2026-10-23: Added a real-media regression for launching the main menu with
  only CSB installed under `~/.firestaff/data/csb` and no CLI game selection.
  The scripted menu route selected authentic FM Towns CSB and reached its
  first loaded dungeon runtime at `(4, 22, 18)`. The original archive hash
  remained unchanged. The test skips when the licensed archive is unavailable.

- 2026-10-23: Extended the authentic Apple IIGS DM1 regression so both
  original G20 and G21 editions must complete title playback, the mouse-gated
  entrance and door animation, and the M12 handoff into an active loaded
  dungeon. The runtime probe confirms the IIGS-specific phase and loaded level.
  `firestaff_iigs_cli_real_media` passed locally in 28.18 seconds using the
  originals under `~/.firestaff/data/dm1`; source archive hashes stayed intact.

- 2026-10-23: Extended the native data-directory callback regression from DM1
  PC 3.4 to authentic DM1, CSB and DM2 media under `~/.firestaff/data/<game>`.
  Each case exercises worker-thread result delivery, main-thread scan and
  admission, persistence of the selected game folder, and reopening the same
  game's startup path. It verifies the automatically selected edition is
  authenticated and unchanged after reopening. All three passed locally. The
  test returns CTest's skip code when original media is absent, so CI does not
  require licensed game files. Gitleaks found no secrets; no original media
  was added.

- 2026-10-18: M12 scan progress now translates the `search root` and
  `matching editions` phases instead of exposing their internal English task
  names. The locale regression checks the English and Swedish labels. CTest
  now supplies the source `po/` directory explicitly, so out-of-source builds
  load the same runtime catalogs as in-tree builds. `m12_data_dir_cancel`
  passed on macOS with the configured original-media collection.

- 2026-10-18: The authentic repacked DM1 French DOS ZIP passed direct CLI and
  M12 startup, IMG3 handoff and a source-owned movement step. RAR 2.0 itself
  remains unsupported; the ZIP and manually extracted original files are the
  supported paths.

- 2026-10-18: Original DM1 Amiga 2.1/2.2 English ADFs passed authenticated
  media checks, native title/entrance startup, direct CLI and M12 handoff.
  Original Amiga 2.2 German passed the same startup boundary through ZIP and
  direct-disk routes. These checks verify initial runtime only.

- 2026-10-15: Re-ran the original FM Towns direct-exit matrix for DM1,
  CSB and DM2 on the macOS build containing `66854d163`. Each `--game`
  session reached its source-owned runtime and exited after the in-game
  return command, without reopening or rescanning the launcher. All three
  routes passed with isolated configuration and SDL dummy drivers; this
  verifies session exit behavior, not native display/audio parity.

- 2026-10-15: M12 permission/error regressions passed on `8939e58fe`.
  `asset_scan_access_denied` used the authentic DM1 FM Towns archive and
  verified unreadable roots, partial collection access, and revoked archive
  access after cache population. `m12_no_data_popup_once_gate` passed its
  empty-directory popup lifecycle checks. These tests simulate filesystem
  permission failures; they do not exercise the native macOS privacy dialog.

- 2026-10-14: Re-ran the authentic DM1 PC 3.4, CSB FM Towns and DM2 FM Towns
  startup suites on the current macOS M4 build. Each direct `--game` route
  and M12 start-menu route reached a source-owned runtime using the installed
  original media. DM1 also passed its title, entrance and Hall input checks;
  CSB reached its original `MINI.DAT` party; DM2 reached the original New Game
  menu and first champion. These results cover the tested editions and do not
  close the other platform, Nexus or Theron startup gaps in `TODO.md`.

- 2026-10-14: The focused M12 launcher checks passed on the current source:
  startup-menu state, mouse navigation, AUTO platform priority, selected-root
  policy, data-scan cancellation, and direct mouse card hit targets. The
  asynchronous folder-dialog check also passed against the original extracted
  DM1 PC 3.4 files; it authenticated the source and persisted the selected
  folder using an isolated configuration. The native file-picker UI itself
  remains host-permission dependent.

- 2026-10-13: Fixed the shared M11 loop pacing so VSync presentation counts
  toward the 16 ms frame period instead of being followed by a second full
  delay. Cached the M12 1920x1080 decorative backdrop for alternating menu
  frames while redrawing controls and selection animation each frame. On the
  Mac mini M4 with SDL's dummy video driver and original media installed, the
  debug run increased from 29.8 to 58.2–58.3 menu frames per second against a
  62.5 target; reported process CPU rose from 43% to 65% of one core as the
  renderer produced nearly twice as many frames. A native Cocoa run on the
  M4 then held 59.5–59.7 frames per second at the same target, with 72.6% of
  one core reported for the debug process and a 1900x998 window/drawable. The
  native result verifies VSync pacing on that display; it does not establish
  HiDPI behavior. GPU load is unavailable in this report. Authentic FM Towns
  CLI/menu tests passed for DM1, CSB and DM2 after the change.

- 2026-10-13: Revalidated normal original-media startup after the frame-pacing
  change: DM1 PC 3.4 and FM Towns; CSB Amiga 3.1 and FM Towns; DM2 DOS, Mac,
  Amiga and FM Towns. The DM2 DOS menu test now waits 1,800 host frames and
  allows 50 seconds for its MVE intro before sending New Game input; the old
  1,000-frame wait sent keys before the menu appeared at the corrected loop
  rate. The DM1 PC-34 full-redraw telemetry check now leaves enough time for
  the runtime handoff and a complete five-second performance sample. Direct
  `--game` exit passed for DM1, CSB and DM2. Mouse-driven return to M12 passed
  for all three, and each rescan reported availability for all five games.

- 2026-10-13: Replaced the M12 bitmap-font placeholders for Swedish Ä, Å and Ö
  with distinct uppercase and lowercase glyphs. The Unicode regression checks
  the glyph shapes and translated startup labels; it passes, and a fresh M12
  capture confirms the corrected Settings, Language and folder-access text.

- 2026-10-12: The renderer now handles SDL window-close requests, including
  during the initial originals scan. An end-to-end test injects that event from
  the progress callback during direct `--game` startup. With authentic media,
  DM1, CSB and DM2 each exit cleanly and the runtime receipt confirms the game
  never became active. `m11_direct_launch_prepare_all_games` passed. The
  separate return-to-menu rescan close path remains open in `TODO.md`.

- 2026-10-12: SDL window-close events during the initial originals scan and
  return-to-menu rescan now propagate to the M11 quit flag. Direct launch,
  deferred scanning and the main loop stop after cancellation instead of
  continuing into game startup. The changed M11 translation unit compiled with
  macOS Clang, `m12_data_dir_cancel` passed, and regenerated startup-menu
  source references pass `bash po/update.sh --check`; full-window close
  integration coverage remains open in `TODO.md`.

- 2026-10-12: `--menu --game <id> --verbose` now reports original-media
  availability, platforms and candidate filenames for every prioritized game
  scanned by the interactive menu, even when `--game` sets an initial card.
  The authentic-media uppercase-DM1 collection regression passed for DM1,
  CSB and DM2.

- 2026-10-12: M12 now recognizes selected game-data directory names without
  case sensitivity and ignores trailing path separators, so selecting an
  uppercase `DM1/` folder scans its parent collection and retains sibling game
  availability. The authentic-media startup diagnostics regression passed for
  DM1, CSB and DM2 using symlinks to the installed originals.

- 2026-10-12: The keyboard flow, legacy and modern platform-card renderers,
  and mouse hit-test now use one shared catalog-order list, removing duplicated
  platform filtering that could shift visible card hit indexes. The direct-click
  test confirms CSB shows Towns, Amiga and Atari ST without a compatibility-only
  PC card. The menu hit test and authentic DM1, CSB and DM2 M12 startup
  regressions passed.

- 2026-10-12: The real-media direct-CLI diagnostics test now stages original
  CSB Atari ST 2.1, Amiga and FM Towns editions together. AUTO still selects
  FM Towns, while explicit Atari ST, Amiga and FM Towns choices retain their
  authenticated source archive. The complete diagnostics script passed
  against the installed original-media collection.
- 2026-10-12: The same direct-CLI diagnostics test stages DM2 DOS, Amiga,
  FM Towns and Macintosh editions together and verifies explicit source
  selection for all four, alongside AUTO's FM Towns preference. The complete
  test passed against the installed original-media collection.

- 2026-10-12: The authenticated mixed-root M12 handoff test now drives DM2
  DOS, Amiga, FM Towns and Macintosh selections through each original intro,
  source New Game flow and first dungeon runtime. DOS, FM Towns and Macintosh
  also verify that the first runtime frame is admitted with original assets
  and no core fallbacks; the existing FM Towns AUTO route remains covered.
  `m12_persisted_root_original_handoff` passed against the staged original
  collection on this host. This closes a test-coverage gap and makes no claim
  about CI cross-platform results yet.

- 2026-10-11: Closing the window during the deferred first-run originals scan
  now requests cancellation and waits only for the scanner's next progress
  boundary. A cancelled start-menu scan no longer falls through to an
  unreported default-root scan. The real-corpus cancellation regression and
  focused launcher hit, DM2 menu-action, font/artpack, startup-menu and AUTO
  platform-priority tests passed. This fixes shutdown responsiveness; it does
  not alter data admission or game startup.

- 2026-10-11: The native Cocoa launcher exercised DM1 keyboard card/platform
  navigation and DM2 mouse card/platform navigation, plus CSB and DM2
  platform-to-presentation selection, using the installed original-media
  root. Escape returned from platform selection to the launcher without
  starting a game. `--debug` now logs mapped launcher
  pointer coordinates, hit kind/index, click state, selected-card changes and
  menu-view transitions. `menu_hit_launch_direct_click_m12` passed against the
  same tree; it covers the DM1/CSB/DM2 card hit targets and verified-media
  launch gates. This is an input/flow check, not visual-parity evidence.

- 2026-10-11: Five focused DM1 HiDPI input/viewport geometry regressions passed,
  including 1512x982 logical-window to 3024x1964 drawable mappings. The
  `m11_display_aspect_present_rect` test also passed its Retina coordinate
  matrix and the opt-in native Cocoa resize-before-event probe (grow and
  shrink). This host reports a 1x native drawable, so the probe confirms the
  live-resize path but does not substitute for an actual 2x MacBook Pro M5.

- 2026-10-11: Re-ran three original-media startup regressions on the current
  tree; all passed in 269.31 seconds of wall time. DM1 PC 3.4 passed mixed
  installation selection, bare `--game dm1`, normal M12 launch through its
  source-owned runtime frame, and the complete startup input matrix. CSB FM
  Towns discovered its original data from `~/.firestaff/data/csb`, reached
  its authentic `MINI.DAT` party through M12, and mapped the source C004 Enter
  button at 1920x1080. DM2 bare `--game dm2` selected FM Towns despite a saved
  PC preference, completed the original title and New Game route, and reached
  the first champion through both CLI and M12. These are bounded startup and
  menu/runtime receipts, not visual-parity claims.

- 2026-10-11: `m11_direct_launch_prepare_all_games` passed against the full
  installed original-media collection through `~/.firestaff/data`: 210
  assertions passed, no failures, and three scoped skips. No game was skipped
  for missing media. The run resolved all five game roots, prepared each
  `--game` launch through M12, and verified the selected-entry handoff and
  source-specific M11 boot receipt for DM1, CSB, DM2, Nexus and Theron's Quest.
  It does not drive every visible menu card or prove a first presented runtime
  frame for all five. Hosted cross-platform Actions run 38152019124 passed for
  commit `1570da3670fd9fa836d05abc8458a177a071b5cd`.

- 2026-10-11: Exercised the native macOS Data Directory picker in an isolated
  Cocoa app with a separate config. Selected the original-media root on the
  external volume and granted Firestaff access when macOS asked. The app saved
  `/Volumes/Extern-disk/FirestaffUserData/data`; after terminating and
  relaunching it, startup diagnostics loaded that saved path and matched
  original DM1, CSB and DM2 `GRAPHICS.DAT` and `DUNGEON.DAT` files. This proves
  the native picker, macOS access and persisted-root scan for these three
  games, not the visual menu state or the other three file/folder dialogs.

- 2026-10-11: Re-ran `dm1_v1_pc34_native_cli_boot` against the installed
  authentic PC 3.4 ZIP after the mixed-edition dungeon-selection fix. The
  complete original-media CLI/start-menu/input regression passed locally in
  263.61 seconds. GitHub Actions run 38149214046 also passed for current main
  commit `2cd463195f692f0e42c229434e202a3dab55dc90`. Issue #13 remains fixed on
  main; released v3.0.376 predates that commit and does not contain this fix.

- 2026-10-11: Expanded `dm1_v1_m12_auto_multi_platform_menu` to use one
  authentic mixed DM1 install containing FM Towns, PC 3.4, Atari ST v1.2, and
  Amiga 2.0. AUTO selected FM Towns; explicit M12 platform-card selections
  for PC, Atari ST, and Amiga each reached the first source-owned runtime
  frame with the expected graphics identity and party pose. The bare CLI
  AUTO route also passed. This verifies mixed-root selection and startup on
  the local SDL dummy driver, not native Retina input or visual parity.

- 2026-10-12: Extended the mixed-root DM1 startup regression to verify direct
  `--game dm1 --platform` selection for Atari ST 1.2, Amiga 2.0 and PC 3.4
  through the source-owned first runtime frame. The Atari input is now pinned
  to its exact v1.2 ZIP instead of a multi-edition nested archive. The local
  CTest passed in 71.26 seconds against original media: AUTO, explicit CLI and
  explicit M12 routes for all staged editions. It uses SDL's dummy video
  driver and does not verify native Retina input or visual parity.

- 2026-10-11: Built and ran `test_m12_data_dir_dialog_real` against the
  original media in the user's data root. It passed worker-thread folder
  result delivery, main-thread asset admission, saving the selected data root,
  and reopening M12 without replacing that saved path. This test uses the
  real asynchronous dialog-result callback; it does not open the operating
  system's native folder picker or verify macOS TCC prompts.

- 2026-10-11: After the user granted access to the external volume, launched
  the current Cocoa build with its configured `~/.firestaff/data` symlink.
  The scan read from `/Volumes/Extern-disk/FirestaffUserData/data` and
  reported all five installed games READY. The original-media CLI startup
  diagnostics passed for DM1, CSB and DM2: bare `--game` selected FM Towns
  for each, DM2 completed all 225 timed Towns title frames in 26,221 ms, and
  DM1's Towns and PC title sources were traced. The existing scan-progress
  card was also inspected in the native Cocoa window. This does not verify the
  native Data Directory picker, MacBook Pro M5 Retina behavior, or visual
  parity.

- 2026-10-11: Re-ran the three priority games' authenticated startup routes
  against the current local build. Bare CLI startup diagnostics selected the
  original FM Towns edition for DM1, CSB and DM2 from their default data roots;
  the DM2 trace recorded all 224 intermediate TWANIM frames and source
  completion at 26,223 ms. DM1's mixed-platform M12 route reached its first
  Towns runtime frame. CSB's mixed Towns/Atari/Amiga M12 routes reached the
  original MINI.DAT, C200 and A31M runtime states. DM2's normal Towns route
  rendered the New Game menu with the authenticated `TITLE/0/4` digest and
  reached its first champion through the ordinary loop. These SDL dummy-driver
  runs verify source and launch paths, not native desktop input, HiDPI display
  or visual parity.

- 2026-10-11: Expanded the authentic-media direct-launch exit regression to
  cover bare `--game dm1`, `--game csb` and `--game dm2` through their FM Towns
  routes. The test drives the source-owned CSB SWITCHTW and DM2 New Game/mirror
  selection where required, waits for the first runtime receipt, returns from
  the game and verifies that no launcher rescan occurs. All three passed
  against the installed original archives on macOS. The DM2 Macintosh
  `test_dm2_v1_mac_native_cli_boot` also reaches an authenticated one-champion
  gameplay session after direct `--game dm2 --platform mac`, sends Back and
  confirms Firestaff exits without the M12 rescan. These checks verify the
  headless scripted input paths, not native desktop behavior.

- 2026-10-11: Extended `return_to_menu_rescans_dm1_csb_dm2_real_media` to
  confirm the return dialog with mouse input for DM1 PC 3.4, CSB FM Towns and
  DM2 FM Towns. Each authentic route reached runtime before clicking YES, then
  returned to M12 and rediscovered DM1, CSB and DM2 media. The existing
  `returns` CTest runs all three mouse branches alongside its keyboard routes.
  The focused local original-media run passed all three; this verifies the
  scripted pointer path, not physical M5 pointer behavior.

- 2026-10-11: Re-ran the full authentic-media `returns` CTest on the current
  source. All direct-game exit and M12 return routes passed for DM1, CSB and
  DM2, including the installed Atari ST, Amiga, DOS, Macintosh and FM Towns
  cases. Every return rescan rediscovered DM1, CSB and DM2; the shared
  DM1/CSB collection test also passed. The 1,104.70-second run used SDL's
  dummy video driver and verifies scripted startup/input paths, not physical
  desktop behavior, HiDPI presentation or visual parity.

- 2026-10-11: `return_to_menu_rescans_media_mutations_real_media` passed in
  94.45 seconds using original DM1, CSB and DM2 archives. It removed the CSB
  archive while DM1 was running and confirmed CSB became unavailable after
  returning to M12, then added the original archive during another DM1 session
  and confirmed CSB became available without restarting Firestaff. The test
  uses SDL's dummy video driver and verifies scripted input, not physical
  desktop behavior or visual parity.

- 2026-10-11: Re-ran original-media startup and menu coverage after the shared
  scan-progress UI change. DM1 PC 3.4 passed its complete CLI/menu/input
  regression; CSB FM Towns, Amiga ADF and Atari ST passed their launch routes;
  DM2 FM Towns, DOS, Amiga and Macintosh passed their normal title/menu and
  runtime routes. These use SDL's dummy video driver and do not verify native
  desktop input, HiDPI behavior or visual parity.

- 2026-10-11: Simplified the launcher and intro data-scan indicators to use
  restrained panels, thin progress tracks, readable TTF status text, and no
  estimated wait time. Added the standard macOS Arial fallback for systems
  without the bundled font. The app and `test_m12_data_dir_cancel` rebuilt and
  passed on macOS; this verifies scan rendering logic, not a visual check on
  every desktop backend.

- 2026-10-10: Return-to-menu `--debug` no longer filters scan progress by
  game and reports availability for all five after the rescan. The authentic
  DM1/CSB/DM2 return matrix passed all 11 routes (927.44 s), including full
  original-data roots where Nexus/Theron are available and isolated roots
  where they are not. The final isolated CSB Atari rerun also passed with the
  portable five-status assertion. This verifies five-game launcher rescanning
  after a DM1/CSB/DM2 return; it does not test launching Nexus or Theron.

- 2026-10-10: Five focused CTests passed on the startup and return-to-menu
  changes. After integrating the latest Theron-only updates from `origin/main`,
  the current checkout and A36 test rebuilt, and CLI diagnostics passed again.
  All six CTests across those runs passed: filesystem access-denied reporting
  (5.36 s), DM2 FM
  Towns native CLI/menu startup (261.57 s), DM1/CSB/DM2 original-media return
  and rescan across 11 routes (918.66 s), DM1 Amiga 3.6 CLI/menu handoff
  (12.38 s), the in-memory A36 F0441 media receipt (0.37 s), and mixed-media
  CLI startup diagnostics for DM1/CSB/DM2 (128.16 s). CSB Atari and Amiga
  return/rescan cases also passed when run individually. This verifies bounded
  headless startup/menu behavior, not physical desktop presentation, audio,
  HiDPI, or visual parity.

- 2026-10-10: File-level EACCES/EPERM during media scans now records the
  containing folder, including when a cached MD5 would otherwise make the
  archive look available without opening it. `asset_scan_access_denied` passed
  on macOS after it cached a byte-for-byte copy of authentic DM1 FM Towns media,
  revoked read permission, and verified the launcher still reports the folder
  while the readable original remains available. This tests POSIX mode denial,
  not TCC prompts or other-platform ACLs.

- 2026-10-10: The release workflow now passes explicit draft state to
  `gh release edit`, so retrying a draft with `draft=false` can publish it.
  Actions release runs share one non-cancelling concurrency group and check the
  Stockholm daily quota before building and again immediately before publish.
  Daily-limit cases and the workflow policy regression passed locally. The
  quota covers this serialized workflow, not release publication outside it.

- 2026-10-10: Extended `return_to_menu_rescans_dm1_csb_dm2_real_media` to
  verify both directions of a live media change. With authentic DM1 and DM2
  archives present, the test adds the authentic CSB FM Towns archive while
  DM1 is running and confirms it appears after returning to M12 without an
  app restart. Its existing companion case removes CSB during gameplay and
  confirms it disappears after the same return path. All four normal-return
  routes (DM1 DOS, DM1 FM Towns, CSB FM Towns and DM2 FM Towns) plus both media
  mutation cases passed locally against the installed original archives.
  This verifies the headless launcher rescan, not macOS TCC prompting or
  physical desktop behavior.

- 2026-10-10: Split the original-media return-to-menu regression into normal
  return routes and live media-mutation routes. The split prevents the 300 s
  outer CTest runner limit from cutting off the final assertions, keeps all
  test scratch under the build directory, and gives each suite a 240 s CTest
  timeout. Both CTests passed against authentic DM1, CSB and DM2 archives:
  normal routes in 216.73 s and removal/addition mutation routes in 94.81 s.

- 2026-10-10: `firestaff_cli_startup_diagnostics_real_media` passed against
  the installed authentic DM1, CSB and DM2 collection. It rechecked each
  game's default-platform choice, selected edition and searched media paths
  through the CLI diagnostics route. This does not establish physical M5
  presentation or visual parity.

- 2026-10-10: Re-ran the complete `dm2_v1_fmtowns_native_cli_boot` script
  against the installed original FM Towns ZIP. Bare `--game dm2` and the M12
  menu selected FM Towns; the authentic New Game menu matched its source RGB
  digest; and New Game reached the first party through the ordinary main loop.
  The runtime capture contained 28,587 nonblack pixels, including both the
  dungeon and right panel. This verifies headless startup and first runtime,
  not physical M5 display parity.

- 2026-10-09: Re-ran `return_to_menu_rescans_dm1_csb_dm2_real_media` on the
  current `main` base. DM1, CSB, and DM2 started with original media in one
  M12 session, returned to the launcher, and were rediscovered by its scan;
  the test passed in 221.46 seconds. This verifies the headless launcher flow,
  not physical M5 display, audio, or input behavior.

- 2026-10-09: M12 distinguishes an inaccessible selected game-data directory
  from a path that does not exist. The regression runs against an original
  DM1 FM Towns archive beside both an unreadable child and a selected folder
  beneath an unreadable parent; the focused `asset_scan_access_denied` CTest
  passed and verified the access-specific launcher message. This validates
  POSIX permission diagnostics, not macOS TCC prompts or other-platform ACLs.

- 2026-10-09: M12 now reports operating-system-denied folders during startup
  and data-directory rescans even when another supported game is available.
  The `asset_scan_access_denied` CTest passed on macOS with the authentic DM1
  FM Towns ZIP staged beside an unreadable directory, verifying both startup
  and rescan behavior. This verifies launcher diagnostics, not macOS TCC
  permission prompts or full game startup parity.

- 2026-10-08: Re-ran the authentic-media CLI/startup matrix for DM1, CSB and
  DM2 across the locally supplied DOS, Macintosh, Atari ST, Amiga and FM Towns
  editions. Of the 24 matrix tests, 23 passed and the loose-file Atari R1 Hint
  Oracle test skipped because its two standalone STX paths are absent. The
  separate `csb_v1_hint_oracle_native_7z_cli_boot` passed against the original
  Atari multi-member preservation archive and verified both CLI and M12 menu
  handoffs. This yields 24 passing original-media startup routes and one
  documented skip; it does not claim complete game or visual parity. The
  original-media `m12_persisted_root_original_handoff` also passed in 49.06
  seconds, and `return_to_menu_rescans_dm1_csb_dm2_real_media` passed in
  214.75 seconds, verifying that gameplay returns to M12 and rescans DM1, CSB
  and DM2 with the supplied media still discoverable. Finally,
  `firestaff_cli_startup_diagnostics_real_media` passed in 124.12 seconds:
  `--debug` recorded all 225 authentic DM2 FM Towns title frames and its
  completion time, `--verbose` reported candidate filenames and edition
  selection, DM1/CSB AUTO preferred FM Towns in mixed original-media roots,
  and explicit DM1 PC selection remained honored.

- 2026-10-08: Fixed CSB Amiga 3.3 multiplayer startup handoff. ReDMCSB
  `COMPILE.H:270-272` identifies A33M `KAOS.FTL` as `C03_GAME`, and
  `APPA.C:71-81` routes its EN/FR/GE choices through that program. Firestaff
  previously accepted only A31M's `KAOS.FTL` hash, so authentic A33M remained
  at the completed `TITL.DAT` title. The handoff and sidecar admission now
  accept the exact A33M digest `dc2f97e177843046a969ebc2d7b74778` from the
  selected ADF; fingerprint lookup recognizes it as original CSB Amiga
  `KAOS.FTL`, and M12 labels the shared media family 3.1/3.3. The registered
  `csb_v1_amiga33_original_adf_cli_boot` passed in 70.05 seconds using the
  original ADF repackaged into ZIP. The new
  `csb_v1_amiga33_loose_folder_cli_boot` passed in 71.01 seconds against the
  same original ADF installed as AmigaDOS files. The new
  `csb_v1_amiga33_m12_m11_real_media_handoff` passed against the original ZIP,
  covering real M12 selection, package ownership, native title, language
  handoff, entrance, and live runtime (55 assertions, 2.78 seconds). The three
  original-media routes cover CLI title,
  original/modern presentation modes, the input matrix, M12 start-menu runtime
  and AUTO Amiga route. The existing A31 test passed in 70.96 seconds, the
  fingerprint test passed, and the M11 handoff regression passed in 1.46
  seconds. This verifies startup and input, not full campaign parity.

- 2026-10-08: `test_csb_v1_amiga_adf_archive_cli_boot.sh` passed in 10.25
  seconds against the installed original `Chaos Strikes Back (FTL).zip`.
  The ZIP-to-ADF route reached the source entrance, launched through M12, and
  verified native movement. This confirms the archive-backed Amiga media
  route; it does not establish full Amiga parity.

- 2026-10-08: With the current launcher freshly linked,
  `firestaff_cli_startup_diagnostics_real_media` passed in 124.92 seconds
  against installed original media. It verified that `--debug` reports search
  roots, candidates and selected editions, `--verbose` lists candidate files,
  DM2 FM Towns logs all 225 timed title frames, and DM1/CSB/DM2 AUTO select
  FM Towns when it is available. It also checked unsupported DM1 PC-98 media
  stays unselectable. SDL dummy-video diagnostics do not verify a physical
  desktop display.

- 2026-10-08: With the current launcher freshly linked,
  `return_to_menu_rescans_dm1_csb_dm2_real_media` passed in 222.06 seconds
  against the installed authentic DM1, CSB and DM2 FM Towns archives. It
  launched DM2 from the menu, returned from runtime, and verified that all
  three game roots were rescanned and rediscovered. This is headless menu-flow
  evidence, not physical M5 display or input verification.

- 2026-10-08: Removed a 200 ms polling ceiling from the asynchronous M12 data
  directory scan regression. The test now waits up to five seconds while
  continuing to pump menu updates; all original result assertions remain. The
  focused CTest passed four consecutive times with isolated scratch roots and
  once with the host's default `TMPDIR`, after a transient timeout on the old
  ceiling.

- 2026-10-08: Re-ran the installed original-media startup matrices on the
  local macOS host: 11 DM1 CLI routes across PC/DOS, Atari ST and FM Towns,
  plus Amiga HD/v2.0 CLI and v2.0 title/entrance checks; six CSB Atari ST,
  Amiga and FM Towns routes; and five DM2 DOS English/French, Macintosh,
  Amiga and FM Towns routes all passed. The shared startup
  diagnostics test also passed, including the 225-frame DM2 FM Towns title
  trace, default data-root/AUTO selection, and rejection of PC-98 as a
  selectable DM1 platform. CSB's French Atari preservation ZIP case was not
  run because its expected archive is not installed. SDL dummy-driver checks
  establish startup/runtime receipts, not physical display, audio, or HiDPI
  behavior. Separately, GitHub Actions run 37766018435 passed on Windows,
  macOS and Ubuntu, including the focused Windows DM1/CSB/DM2 startup contracts.

- 2026-10-08: The persisted-root M12-to-M11 regression now covers authenticated
  CSB Amiga 3.1 English and verifies that the reopened root retains its native
  A31E boot profile. Against installed original data, the expanded persisted
  root test passed in 43.04 seconds, the dedicated A31E startup handoff passed
  in 1.84 seconds, the mixed CSB FM Towns AUTO route passed in 53.35 seconds,
  and the DM1/CSB/DM2 return-to-menu rescan passed in 217.65 seconds.
  A fresh original-media rerun of the cross-game return-to-menu rescan also
  passed on 2026-10-08 in 218.60 seconds.
  The M12 scan-progress test passed with the full five-game corpus enabled,
  checking completion/cancellation callbacks, the visible lower-middle bar,
  and discovery of all five installed game roots.
  DM1 Atari ST 1.1 also passed its authentic CLI/M12/Hall route in 63.42
  seconds. These checks verify startup and menu flow, not visual parity or
  physical M5 HiDPI behavior.

- 2026-10-07: The authentic all-games launcher regression now asserts that
  AUTO selects the matched FM Towns edition for DM1, CSB and DM2 whenever it
  is installed. The test passes against the external original-media
  collection; this verifies startup selection and does not claim visual
  parity or physical M5 behavior.

- 2026-10-07: The authentic multi-edition startup matrix passed all 14
  installed DM1 and five DM2 CLI-start tests, plus seven CSB CLI-start tests.
  Two CSB cases skipped because the Atari R1 campaign/Utility Disk and French
  Atari preservation ZIP are not installed. The DM1/CSB/DM2 mixed-media AUTO,
  selected-root launcher preparation, menu return/rescan and startup-diagnostic
  tests also passed. These checks establish startup routing and source-owned
  runtime receipts, not visual parity or physical M5 HiDPI behavior.

- 2026-10-07: Extended `return_to_menu_rescans_dm1_csb_dm2_real_media` with an
  authentic DM1 FM Towns run. The normal M12 route reaches the first HoC frame,
  returns to the launcher, and rediscovers all three original DM1, CSB, and DM2
  collections. The complete regression passes in 210.66 seconds, including
  the existing DM1 PC, CSB FM Towns, and DM2 AUTO return routes.

- 2026-10-07: Extended the persisted-root original-media launcher regression
  to cover DM1 Amiga 2.0, CSB FM Towns Japanese and DM2 Macintosh retail in
  addition to the existing DM1 PC 3.4, CSB FM Towns English and DM2 DOS cases.
  Each selected edition survives menu reopen and reaches its source-owned M11
  startup state. The focused original-media test passes against the external
  collection; the full local CTest catalogue remains unavailable because one
  unrelated test requires the absent ReDMCSB checkout.

- 2026-10-07: Three original-media DM1 CLI startup routes passed: DOS English
  in 45.14 seconds, nested PC-34 ZIP in 230.82 seconds, and FM Towns in
  262.33 seconds. The PC-34 route also rejected an isolated copy missing its
  required SWSH prelude, consumed the complete 23-step C001 title through
  M12, and reached the HoC runtime. FM Towns completed its platform-specific
  boot and movement checks. These are headless startup/input checks, not
  physical M5 or visual-parity claims.

- 2026-10-07: DM1 Amiga HD and Amiga v2.0 original-media CLI startup tests
  passed in 13.02 and 59.09 seconds. The HD route reached its authenticated
  runtime startup; v2.0 completed its source disk/title and Hall of Champions
  route. These headless checks do not establish physical M5 presentation or
  visual parity.

- 2026-10-07: `dm1_v1_dos_fr_zip_cli_boot` passed in 14.43 seconds with the
  original French DOS ZIP and required PC-34 source media. This verifies the
  localized CLI/title/menu startup path against authentic data.

- 2026-10-07: `dm1_v1_atari_st_11_archive_cli_boot` passed in 63.50 seconds
  against original DM1 Atari ST 1.1 media, exercising its CLI/start-menu
  startup path. This verifies that edition's source startup route; it does
  not claim physical M5 output or visual parity.

- 2026-10-07: CMake now enables the real-corpus M12 rescan integration check
  when all five installed game directories are present. `m12_data_dir_cancel`
  passed against `/Volumes/Extern-disk/FirestaffUserData/data`, proving the
  selected DM1 leaf is promoted to the collection root, all five original
  game datasets are rediscovered, and reopening the launcher exposes them.
  The check uses installed media and skips unsupported packed archives rather
  than extracting them through external tools.

- 2026-10-07: Extended `return_to_menu_rescans_dm1_csb_dm2_real_media` to
  launch DM2 without `--platform`, using the normal FM Towns default and its
  original Japanese archive. The complete real-media regression passed again
  on 2026-10-07 in 134.92 seconds: DM1 PC-34, CSB FM Towns and DM2 FM Towns
  each reached a loaded game, returned to M12, and rediscovered authentic DM1,
  CSB and DM2 media. This proves the return rescan works for the prioritized
  three-game set, including DM2's default platform.

- 2026-10-06: The initial full game-data scan and subsequent launcher rescans
  now share the modern true-color progress presentation instead of switching
  back to the indexed legacy screen. The progress panel retains localized game
  and scan-step labels. A renderer regression checks the 50% fill and task
  label; the current-source CLI build and data-directory regression pass, and
  a headless startup-menu scan over the installed five-game corpus returns to
  the menu without a renderer error. An opt-in regression starts with the
  installed DM1 leaf and verifies that the return rescan discovers all five
  installed games. Physical desktop interaction still needs a separate check.
  Direct CLI probes without `--platform` also pass against installed original
  media: DM1 reaches a loaded runtime; CSB reaches map 4 with its authenticated
  party; DM2 defaults to FM Towns and reaches map 0 with real graphics and no
  fallback draws. The CSB and DM2 probes include source menu inputs to enter
  new games.

- 2026-10-07: `m11_direct_launch_prepare_all_games` passed against a temporary
  root containing only symlinks to the installed original DM1, CSB and DM2
  media. It recorded 148 passing assertions, no failures and four explicit
  skips; Nexus and Theron were not staged. For each available game, the test
  exercised direct `--game` preparation and the visible M12 game/platform/
  custom/launch handoff into M11, preserving the hash-verified selected edition.
  The separate direct boot probes reached each game's source-owned startup
  checkpoint. This does not claim that every edition reaches its first M11
  runtime frame through the visible menu.

- 2026-10-06: The 480x270 legacy launcher now routes mouse clicks to its
  visible platform and presentation cards. The route is limited to those two
  card stages, and clicks outside the card are ignored. The focused M12
  polished UI flow passes with the updated menu and hit-test code; the touched
  engine and UI translation units pass syntax checks. Full hosted CI is pending.

- 2026-10-06: The legacy palette menu now renders the active platform and
  presentation card flow instead of showing detailed game options while its
  input handler changes cards. Platform readiness follows the selected
  architecture; the V2.1 card and detailed-options action have explicit
  labels. The compact layout is covered at 320x200 and 320x100, and the new
  V2.1 label has reviewed translations. GitHub Actions run 37502261102 passed
  on Linux, macOS and Windows; the M12 flow regression passed on all three,
  while the separate M12 menu-selection regression passed on Linux and macOS
  and was skipped by its Windows workflow condition.

- 2026-10-06: DM1 Amiga ADF startup now keeps the authenticated dungeon's
  little-endian F0434 fields separate from the big-endian IMG2 graphics flag.
  The installed `[HD]` disk enters through its direct runtime route, while the
  v2.0 floppy preservation set completes SWSH/TITLE/ENTRANCE and the first
  Hall runtime frame. Original-media tests pass for Amiga HD, Amiga v2.0,
  English DOS, Atari ST v1.2, FM Towns JA/EN and CSB Amiga; DM2 startup
  diagnostics and six focused DM1/CSB/DM2 launcher CTests also pass. This
  proves these routes only, not full platform/gameplay or visual parity.

- 2026-10-06: `--debug` now reports scan roots with elapsed time, presented
  startup phase/frame changes with elapsed host time, selected
  game/platform/edition and source path, DM1's source-phase handoff, DM2 FM
  Towns TWANIM/Timer-A progress, and Macintosh Title.MooV frame progress.
  Verbose renderer output includes logical-window and drawable dimensions for
  HiDPI diagnosis. Authenticated DM1, CSB and DM2
  direct launches, DM1 M12 menu launch, DM2 Macintosh movie playback and the
  persisted-root original-media handoff passed locally. SDL dummy-driver runs
  do not establish physical M5 presentation or visual/audio parity.

- 2026-10-05: Consolidated 51 optional DM1/CSB CMake test registrations into
  one helper, removing 680 lines from the root build file. Every target and
  CTest name remains separate. A before/after local CMake configuration has
  byte-identical CTest JSON and identical compile commands and Ninja link
  rules for all 51 targets; hosted platform builds await this commit.

- 2026-10-05: Moved only the DM1, CSB and DM2 launcher card RGB arrays from
  the mixed generated-card C source to three exact 129,600-byte project-owned
  binaries and deterministic build-time C generation. Each array compares
  byte for byte with its previous initializer; the Nexus/Theron arrays and
  lookup logic remain byte-identical. The full batch removes about 21,500
  tracked text lines and 1.17 MB of tracked bytes. Generated C compilation and
  local CMake configuration pass; hosted platform builds await this commit.

- 2026-10-04: The 17,071-line launcher readme-logo RGB initializer is now an
  exact 307,200-byte project-owned binary. The shared build generator preserves
  the compiled logo symbol and rail symbol; both generated C files pass syntax
  compilation and local CMake configuration succeeds. The logo bytes match the
  original initializer (SHA-256 `d8b16134f3917dee186ef726e0e13062491cd88eb4bf6edd342be28cbbc7ad34`).
  Hosted Linux, macOS and Windows builds passed in run 37238198304.

- 2026-10-04: Replaced the launcher's 41,498-line rail RGB initializer with
  the same 746,880 bytes stored as a project-owned binary and a deterministic
  build-time C generator. The original initializer and binary compare byte for
  byte (SHA-256 `f9e5da21319ef238f523938fa5dbcf58c95d888708cade4eb89635067776b5a3`);
  the generated C compiles and local CMake configuration succeeds. This reduces
  tracked text by 41,431 net lines and tracked bytes by about 2.38 MB without
  changing startup artwork. Hosted Linux, macOS and Windows builds passed in
  run 37237242658.

- 2026-10-04: The persisted-root original-media M12 regression now follows
  the authenticated DM2 FM Towns AUTO selection through its full SWOOSH/TITLE
  sequence, the source New Game target, and the first mirror action into a
  loaded one-champion dungeon session. It passes with the local mixed DM1,
  CSB and DM2 collection under SDL dummy drivers. This is a menu-to-game
  functional check; it does not establish physical M5 input or visual parity.

- 2026-10-03: The opt-in persisted-root original-media handoff test now also
  checks AUTO after a stale matched version row for DM1, CSB and DM2. Each
  launch intent selects authenticated FM Towns media, and M11 owns the DM1
  startup receipt, CSB English FM Towns program/graphics, and DM2 Japanese
  FM Towns disc. The macOS Actions-built binary passed against the local
  collection. Explicit PC 3.4/CSB FM Towns/DOS cases remain covered. This
  proves menu-to-runtime handoff, not gameplay or physical M5 presentation.

- 2026-10-03: An opt-in original-media test persists the selected M12 data
  root, reopens the menu, and calls the normal launch-intent and selected-entry
  handoff for DM1 PC 3.4, CSB FM Towns and DM2 DOS. A macOS Actions-built
  binary passed locally against the authenticated collection with SDL dummy
  drivers. It verifies source-owned M11 startup state for these three
  editions, not later gameplay or every platform.

- 2026-10-03: The start menu keeps an authenticated data root selected with
  the folder picker when reopened, even when the default root admits more
  games. A macOS GitHub Actions build ran the original DM1 PC 3.4 picker
  corpus locally: the previous build failed the reopen check and the corrected
  build passed. The fallback policy test and hosted cross-platform build pass.
  This picker test alone verifies root selection, not game launch.

- 2026-09-29: DM1 PC/F20 no longer treats one presented title frame as a
  completed intro. All source steps or all TITLE.DAT frames and the final
  guard must finish before Entrance; an interrupted title aborts the handoff.
  The post-launch regression and an authentic PC-34 M12-to-M11 startup pass.
- 2026-09-29: CSB Atari ST SND1 zero-amplitude PSG samples now remain silent
  in loud and soft modes. Focused PCM regressions cover both mute tables and
  a nonzero sample; physical-device output is not established by this check.
  Three sounds in the supplied Atari archive remain rejected by the bounded
  source decoder, as recorded in TODO-csb.md.

- 2026-09-29: Release CI verified repeated Windows config and JSON writes.
  iOS packaging then exposed LZMA ARM CRC intrinsics incompatible with the
  baseline Apple Clang target. An iOS-only source definition selects software
  CRC; arm64 iPhoneOS compilation, no-CRC-instruction assembly inspection and
  the standard CRC32 test vector pass locally. Hosted iOS packaging remains
  the final check against the release runner compiler.

- 2026-09-29: Release CI exposed Windows CRT rename rejecting existing
  configuration files. Config and both JSON exports now use native replacement
  without deleting the previous file first. Three focused launcher CTests
  pass locally, including second-write readback and failed-replacement retention;
  Windows verification awaits the next hosted run.

- 2026-09-29: Translated the five new Custom Music folder dialog messages
  into Swedish and recorded them in the catalog maintenance table. Reviewed
  wording against Swedish terminology/translation memory and checked the
  selected strings with l10n-lint, svlang, Hunspell and GNU gettext.

- 2026-09-29: Added an explicit hosted CI build/run step for the launcher
  options, data-directory cancellation and font/artpack dialog regressions
  on Linux, macOS and Windows. The exact three-test command passes locally
  and workflow YAML parses. Hosted results remain pending publication;
  these tests cover settings/ownership contracts, not original-media parity.

- 2026-09-29: DM2 launcher save discovery honors FIRESTAFF_DM2_SAVE_ROOT,
  matching the existing runtime override, and requires hash-admitted DM2
  media rather than a directory named dm2. Candidates still pass primary
  DAT and original SKSave checks. Save-manifest import preserves the chosen
  data root and persists the validated fallback save instead of overwriting
  it with a missing imported path. The authentic DOS corpus regression
  failed before the fix and passes afterward, including the no-media gate.
  Six focused CTests pass, plus rebuilt DM1 PC34 332, CSB Amiga 48 and
  DM2 DOS 60 original-media handoff assertions.

- 2026-09-29: Quick Resume retains its remembered save path while disabled
  and reprobes when enabled through Settings. An unrelated settings save
  no longer erases that path. A new isolated test reads the authentic Amiga
  v2.0 nested ZIP/ADF save in memory: OFF-save and ON/OFF/ON checks failed
  before the fix and pass afterward, without fabricated saves or forced
  asset availability. Five focused CTests and rebuilt original-media handoff
  checks pass (DM1 PC34 332, CSB Amiga 48, DM2 DOS 60 assertions). This
  verifies menu preferences, not new save support.

- 2026-09-29: Unicode Font and Artpack dialogs now apply selections and
  persist settings only from main-thread Update. Independent result tokens
  survive menu destruction until callbacks return; cancellation and
  overlong paths preserve the prior choice. All four focused dialog tests
  pass, including worker delivery, late callback after owner free and an
  actual installed font path persisted to isolated configuration. Artpack
  coverage uses admission metadata, not artwork/rendering evidence.
  Rebuilt original-media handoff checks pass DM1 PC34 332, CSB Amiga 48
  and DM2 DOS 60 assertions.

- 2026-09-29: Data Directory folder callbacks now publish an independently
  owned result; Update starts the scan on the main thread. Destruction is
  safe before a late callback. An original PC34 archive passes folder
  selection, hash admission and isolated configuration persistence. Rebuilt
  launcher checks pass DM1 PC34 332, CSB Amiga 48 and DM2 DOS 60 assertions.
  Process-specific configuration/originals overrides isolate integration
  checks without changing HOME or scanning the installed media collection.
  All three focused dialog/handoff CTests pass; desktop interaction remains
  a separate verification task.

- 2026-09-29: Connected Custom Music folder selection to a native folder
  picker. Admission stores a complete absolute directory and preserves the
  previous choice on invalid/cancelled input. Native callbacks publish to
  an independently owned result; the main-thread Update applies it, and late
  callbacks remain safe after menu destruction. Worker cancellation and
  late-completion tests pass in the launcher-options handoff test.
  Soundtrack file resolution now returns absolute paths and rejects short
  output buffers; a test derives a WAV from authenticated SONG PCM and
  verifies relative-path resolution, WAV readability and missing-file fallback.
  Both focused CTests pass. Rebuilt original-media launcher checks pass
  DM1 PC34 332, CSB Amiga 48 and DM2 DOS 60 assertions. These checks do not
  prove native desktop picker
  interaction or replacement soundtrack playback, which remains unwired.

- 2026-09-29: PC34 DM1 Credits now waits for input without inheriting
  the ENTRANCE.C 1800-tick timeout, matching SELECTOR.C:1002-1004. Other
  entrance media keep their existing timed wait. Authentic runtime coverage
  holds Credits for over 37 seconds before sending Return, then checks the
  same score owner and a prompt return to the entrance. The long scenario
  and both normal/no-device selector scenarios pass through CTest.

- 2026-09-29: Restored PC34 selector-owned SONG playback after 60 VGA
  retraces, with bounded refill, source-requested 11126 Hz and the authentic
  sequence-index-1 loop. Credits preserves the stream; exits stop it.
  Fixed a nullable Credits result write and a total-timeout/per-tick mixup
  that blocked input and refill for 36 seconds. Authentic selector tests
  pass Credits/Quit, Enter, Resume and early Quit with and without a device.
  DM1 transport checks pass 332 assertions, including PCM across two loop
  seams; CSB Amiga passes 48 and DM2 DOS passes 60 launcher assertions.
  The authentic live SONG probe passes 11 invariants. Dummy SDL verifies
  transport and event flow, not physical sound or Retina presentation.

- 2026-09-29: Stopped substituting SONG.DAT for positive PC34 CD-track
  requests, matching ReDMCSB MUSIC.C/IO.C and IBMIO.C F8123's empty PC driver
  operation. Explicit title playback remains separate, as does FM Towns CDDA.
  Authentic tests cover track IDs 1, 15, 20 and 5 with stopped music and with
  a partially consumed paused title queue, preserving gain and effects.
  DM1 launcher checks pass 280 assertions and CSB Amiga checks pass 48,
  without skips. Continuous title looping remains tracked in TODO.md.

- 2026-09-29: Restored keyboard Left/Right navigation between launcher
  Settings tabs. The SDL key route now emits menu navigation in Settings
  while preserving active gameplay and text-editor input. The focused
  regression exercises Game to Graphics and back through the production
  mapping and Settings handler; the narrow build and CTest pass.

- 2026-09-29: Isolated DM2 Mac film PCM in a dedicated stream with live
  master gain, selected-device routing, host pause and shutdown ownership.
  Credits cancellation/reopen clears only film audio, preserving original
  snd-resource effects. EOF queues any decoder tail before waiting for SDL
  drain, then clears the movie owner. Authentic tests pass cancellation with
  queued Credits PCM plus snd 10001, reopen, normal final-frame/tail drain,
  four movie gain readbacks and explicit unavailable-audio operation. The
  menu-to-gameplay and live-clock checks remain enabled. Narrow build and
  DM1/CSB original-media launcher regressions pass; physical listening and
  FFmpeg-specific end-packet execution remain separate verification work.

- 2026-09-29: Added opt-in full-duration DOS intro playback to the authentic
  DM2 launcher test (`FIRESTAFF_DM2_LIVE_INTRO=1`). A fresh selected-media
  session runs without clock writes, fast-forward or audio-queue clearing;
  it verifies ordered delivery of all 217 frames, the 18,082,176-us source
  duration, completion without rejection and return to the source menu.
  This host completes in 18.717 seconds with SDL dummy audio; all 63 checks
  pass without skips. Audible synchronization and physical display delivery
  are separate from this real-time host-clock test.

- 2026-09-29: Shared live SDL3 logical/drawable dimension queries between
  presentation, pointer mapping and window-size getters, closing the stale
  render/live-input split before resize-event handling. Dummy probes retain
  cached dimensions. Geometry tests pass, and an opt-in native Cocoa probe
  passes actual grow/shrink before M11 HandleResize: 900x650 to 1060x770 to
  940x670. The native test checks production presentation bounds, size getters
  and pointer mapping. Its drawable density is 1x; Retina hardware remains
  unverified. The sandbox cannot open Cocoa, so this probe ran on the host.

- 2026-09-29: Kept the final DOS MVE page for its complete source timer
  period and retained queued SDL PCM until drained before releasing the movie
  owner. Pause rebases the final-page timestamp; no-device and explicit
  boot-probe fast-forward retain their separate contracts. Authentic INTRO
  tests pass the exact final-period boundary and normal final-packet drain.
  The test locates the last audio-bearing boundary before the original's
  eleven terminal image-only boundaries, without fabricated PCM. DOS launcher
  checks pass 60 assertions with SDL dummy output and 55 with unavailable
  output, all without skips; the source presenter test and narrow build pass.

- 2026-09-29: Corrected SDL3 pointer mapping for fixed-scale HiDPI windows.
  Logical window coordinates now map through the same drawable rectangle
  as rendering, with independent density ratios per axis and rejected bars.
  Native dimension-query failures reject input; dummy probes retain cached
  dimensions. Geometry regressions pass for 1x-4x, both integer settings,
  FIT, Retina and mixed-axis density. The entrance command suite passes 308
  checks, and authentic DM1/CSB launcher regressions pass. This does not prove
  native Retina event delivery or fix the pre-resize live/cache discrepancy.

- 2026-09-29: Added a live-clock check before the DM2 Mac test's accelerated
  movie traversal. Eight authentic title-frame transitions now run under
  SDL's unmodified monotonic clock; the test requires held frames, rejects
  frames ahead of their source timestamp and fails if progress stalls.
  The narrow build and full M12/movie/runtime test pass. This checks a short
  pacing segment, not full-film timing, physical audio/video sync or HiDPI.

- 2026-09-29: Extended the authentic DM2 Macintosh retail movie regression
  through normal M12 pointer selection: game card, Mac platform, Custom
  options and verified launch intent. The same session passes title/credits,
  timer/focus pause, New Game and source mirror selection, then draws an
  accepted runtime frame with real assets, no core fallbacks and zero fallback
  draws. The narrow build/test passes on the installed retail ZIP. A separate
  CLI boot probe also reaches its admitted startup phase. This proves the
  headless menu/API path, not desktop input delivery or visual parity.

- 2026-09-29: Bound both temporary DM1 title-music owners to authenticated
  SONG.DAT beside the selected GRAPHICS.DAT, including virtual archive paths.
  Missing/incompatible companions clear initialization-time fallback music;
  the runtime binder also clears before path-validation short circuits.
  The original-media SWSH/SONG test verifies exact selection, invalid rebind,
  queued-music removal and no resurrection on host resume. DM1 launcher
  coverage remains 248 passed with no skips across four presentation modes.
  Narrow app build and refreshed localization source references pass.

- 2026-09-29: Applied launcher master/music/SFX and mute before the four
  temporary DM1/CSB SWSH/title audio owners queue their first source sound.
  Authentic DM1 SONG.DAT/SWSH checks pass with reduced gain, mute and retained
  host pause. The equivalent CSB PC34 test is wired but skips locally because
  its authenticated package is unavailable; CSB runtime coverage is not claimed.
  Mac QuickTime's complete movie mix now uses master gain, consistently with
  DOS MVE, instead of dropping all film audio when Music is zero. SDL readback
  of authentic Title/Swoosh/Credits/Ending PCM passes four master/music settings;
  Mac movie startup/menu/pause regressions and the narrow app build also pass.
  These checks do not establish physical-output listening or full startup parity.

- 2026-09-29: Shared the selected playback-device name across M11 effects,
  SONG.DAT, CDDA and the independent DM2 GDAT/MVE devices. A leaf SDL library
  resolves the current name on every stream open, with default fallback for
  empty or unavailable names, avoiding stale device IDs and circular runtime
  dependencies. Authentic DM1 launcher tests pass 248 checks, including
  actual SDL device names for all three M11 streams. Real GDAT and MVE tests
  verify the selected opened device; empty/missing-name fallback and no-device
  MVE also pass. Narrow app/standalone builds and localization checks pass.
  Dummy-device evidence does not establish physical multi-device hotplug.

- 2026-09-29: Wired DM2 launcher master/SFX gain to the GDAT effect backend
  before lazy device open, after binding the authenticated source session.
  The device applies user gain separately from original voice attenuation;
  mute preserves source voice progression. DOS MVE's separate mixed-audio
  stream receives master/mute before its first PCM packet. Runtime setters
  retain queue/pause ownership and the no-device MVE path retains source
  receipts. Authentic DOS launcher checks pass 49 assertions, including
  changed gain and muted/unmuted relaunch. Real GDAT playback and complete
  intro/end MVE packet tests pass, including forced no-device delivery;
  Mac retail movie regressions also pass. Narrow app build passes.

- 2026-09-29: Connected master/music gain to the dedicated CDDA stream.
  FM Towns CD music now responds to either mute and to volume changes after
  PCM is queued, without clearing its position or changing pause ownership.
  The opt-in audio transport regression passes with one second of authentic
  DM1 FM Towns track 2 read from the retail CUE/BIN ZIP in memory. It checks
  gain before/after queueing, both mutes, full gain, queue retention and
  overlapping source/host pause. Assertions remain active in Release builds.
  This is SDL dummy-device evidence, not a physical-output listening test.

- 2026-09-29: Gave native SONG.DAT playback a dedicated SDL music stream.
  Source track zero and Music Off now stop queued music without touching SFX;
  subsequent requests replace the prior queue. Master/music gain changes
  already queued playback. Host pause retains PCM, resumes only its own
  suspension, and cannot resurrect music stopped while paused. Rebinding and
  shutdown clear the music owner. Authentic DM1 DOS launcher tests pass 228
  checks across four modes using selected SONG.DAT and SND3, including a live
  effects queue. CSB Amiga 48, DM2 DOS 44 and Mac retail movie tests pass.
  Narrow app build and independent review pass. This preserves the existing
  sequence decoder; it does not establish per-track selection/loop parity.

- 2026-09-29: Refreshed startup-menu POT/PO source references after AUTO PAUSE
  changed main-loop line numbers. This fixes the localization-catalogs failure
  in Actions run 36539879762; local `bash po/update.sh --check` passes with
  current catalogs and no structural errors.

- 2026-09-29: Implemented DM1/CSB/DM2 AUTO PAUSE runtime wiring. Focus
  loss and session-timer pause use independent reason bits, preserving audio
  suspension until the last owner releases it. Source idle/food/movie clocks
  and input stop during focus pause. Synchronous intro waits measure active
  time, and the main loop rebases after pause or a completed synchronous
  launch. New pause ownership resets the gesture recognizer.
  Authentic-media checks: DM1 DOS 172, CSB Amiga 48, DM2 DOS 44 pass without
  skips; Mac retail movie focus/timer pause, resume and New Game also pass.
  Authentic Atari MINI.DAT cold-resume checks reject a stale swipe across
  focus pause and accept a fresh swipe. Main-loop
  syntax and HUD source gates pass. The optional Cocoa probe opens a window
  outside the sandbox but cannot acquire actual input focus; desktop focus
  behavior through the complete main loop remains an explicit TODO.

- 2026-09-29: Fixed session-timer startup and frame-time accounting. Timer
  initialization now follows per-game startup resets, and millisecond carry
  preserves ordinary subsecond frames. The deadline requests a redraw and
  its dialog is composed after source rendering, including CSB/DM2 early
  return paths. Forced pause gates idle/food clocks, pointer input and direct
  save/load shortcuts while permitting dismissal of a pending F0349 command.
  Host audio pause preserves queued PCM and existing device/CDDA pause state;
  DOS MVE and Mac movie draws freeze decoding and resume with rebased clocks.
  Evidence: real-media handoff checks DM1 152, CSB Amiga 48, DM2 DOS 41,
  all without failures/skips; DOS test requires an active authentic MVE.
  Mac full retail Title.MooV pause/audio/resume and subsequent New Game pass.
  Repeated paused CSB redraw is byte-stable. The real DM1 object corpus passes
  43 chest residents and 976 records, including timer dismissal during the
  original food wait and source C08 completion. Main-loop syntax check and
  independent review pass. The HUD source gate follows the extracted source
  renderer and also locks source-before-timer composition in the public wrapper.
  Audio evidence uses SDL dummy devices; physical
  audio output and window-focus AUTO PAUSE remain separate verification/work.

- 2026-09-29: Launcher map/log preferences now replace stale QoL runtime
  values at DM1/CSB/DM2 start: minimap visibility, size and corner, plus
  combat-log visibility and line limit. Existing source-kind overlay gates
  remain unchanged. Real-media handoff checks pass: DM1 DOS 3.4 112,
  CSB Amiga A31E 45, DM2 DOS English 36, all without failures or skips.
  The data-free QoL configuration contract also passes. These checks prove
  live preference transfer, not overlay visuals or map-export contents.

- 2026-09-29: The DM1/CSB/DM2 launcher now applies the current automap
  visit-recording preference when starting a game, replacing the stale value
  loaded before menu edits. Authentic DM1 DOS 3.4 handoff: 104 passed,
  0 failed, 0 skipped, including enabled/disabled runtime values across four
  presentation modes. This verifies the preference handoff, not map-export
  contents or visual overlay parity.

- 2026-09-29: DM1/CSB/DM2 launcher speed now reaches the live QoL timing
  owner using the existing in-game Cheats mapping (50/100/150 percent).
  Cheats off or invalid speed restores 100 percent; the selected game takes
  precedence over the previously active global multiplier at launch.
  Authentic DOS 3.4 M12/M11 handoff: 100 passed, 0 failed, 0 skipped,
  including all three speeds and the cheats-off reset. Authentic CSB Amiga
  A31E handoff passes 44 checks including 50 percent; DM2 DOS English passes
  35 checks including 150 percent. Both report zero failures and zero skips.

- 2026-09-29: Made the Custom menu SPEED HOTKEYS status tile non-interactive
  so clicking it cannot change simulation speed. Removed its SPEED selection
  highlight. The existing pointer launch test passes after rebuilding.

- 2026-09-29: Fixed the source packaging omission behind issue #12. The
  published 3.0.348 SDL3.dll imports libiconv-2.dll, while its ZIP contains only
  SDL3.dll. Windows packaging now resolves and copies the recursive PE import
  tree and rejects unresolved DLLs. CMake import-graph checks with fixture
  objdump output verify transitive copying, Windows/API-set exclusions and
  failure on a missing libiconv dependency. Hosted Windows CI now stages the
  actual shipping executable and runs --help without MSYS2 on PATH; that
  native check and a replacement release remain pending.

- 2026-09-28: Added a read-only comparison view for two authentic Saturn
  Backup RAM images. It shows payload-relative changed ranges and bounded raw
  byte previews without assigning field meanings or writing either image.
  The BKR self-test now requires exactly the four captured samples with their
  recorded SHA-256 digests; the regression passed on TRV2 against those real
  files. The remaining Saturn payload schema and native save/load consumer are
  still unresolved.

- 2026-09-28: Added the authenticated Japanese Saturn `RLOWFIX.BIN` MD5 to
  Nexus's shared canonical asset table. The prior boot-profile gate accepted
  this real 72,332-byte roster archive, but the engine's named-file reader
  rejected it when seeding PLRD champions. A regional CUE regression now
  verifies the Japanese source receipt, RES* decode and 20-row champion pool;
  it passes on TRV2 against `.firestaff/data/nexus`. Regional checks skip only
  when that region's real CUE is absent. English and French hashes remain
  independently authenticated.

- 2026-09-26: The M12 launcher-options regression now pins its audio `OFF`
  assertion to explicit English rather than inheriting the host's AUTO
  locale. This prevents a Swedish host from incorrectly failing the test on
  the correct localized value `AV`; the options-handoff, M12 direct-click, and
  CLI option-form tests pass together.

- 2026-09-26: The active M11 CLI now rejects invalid `--game` values and
  malformed, missing, zero, negative, and out-of-range `--width`/`--height`
  values before game-data scanning or renderer initialization. Dimensions from
  1 through 4096 remain accepted. The CLI option regression passes; the former
  `--width nonsense` case now exits with code 2 instead of `rc=-6`. The
  authentic CSB Atari STX menu-to-C200 runtime regression still passes.

- 2026-09-26: DM1's authentic DOS English, Amiga HD and FM Towns CLI/start-menu
  regressions pass from installed original archives. The nested DOS archive
  also passes the full PC-34 M12 Hall-of-Champions and input/capture matrix;
  this rerun passed after an earlier attempt was interrupted by host disk
  exhaustion. FM Towns passed its two original-program input matrices.

- 2026-09-26: Verified authentic DM1 Atari ST M12-to-runtime routes and C127
  Hall-of-Champions recruitment on all six admitted editions: English v1.0a,
  v1.0b, v1.1 and v1.2, German v1.2, and French v1.3. The edition-specific
  CLI checks use the original archives/STX, require the menu startup handoff
  and HoC first-frame runtime receipt, then confirm source-coordinate pointer
  recruitment. The nested English v1.2 archive also passes its movement/input
  checks; German and French pass their native movement checks. The local CI
  production/source-boundary CTest selection also passes all 48 tests after
  building its missing test executables.

- 2026-09-24: Made M11's `--scale-mode` parser reject malformed and out-of-range
  values before renderer initialization. It accepts the documented numeric
  modes 0..5 and equivalent `1x`, `2x`, `3x`, `4x`, `fit`, and `stretch`
  names. The data-free CLI regression covers every accepted form plus blank,
  nonnumeric, uppercase, negative and out-of-range input. The local M11 build
  and CLI regression pass.

- 2026-09-24: DM1 Atari ST now has a platform-specific M12-to-HoC handoff.
  Its receipt follows STARTUP1.C's direct entrance route, excludes the PC34
  SWSH/title and special-palette phases, and requires the common entrance
  command before creating the HoC first-frame runtime receipt. The interactive
  entrance accepts the Atari source mouse route and ignores keyboard entrance
  shortcuts. Authentic Atari ST v1.2 English, German and French start-menu
  regressions, the DM1 PC34 start regression, the startup state-machine gate,
  HiDPI pointer mapping and entrance command dispatch tests pass. Headless
  media tests use the bounded test handoff and do not claim host-window capture
  completeness. Atari's F0437 title presentation and recruitable champions
  remain open.

- 2026-09-24: Corrected DM1 Atari ST's startup media receipt to preserve
  ReDMCSB STARTUP1.C's F0437-before-F0441 order. The Atari plan now requires a
  typed F0437 completion boundary without borrowing PC34 SWSH timing or
  palettes. Startup state-machine and sequence gates pass; Atari F0437's
  original-pixel presentation and palette remain open.

- 2026-09-24: Extended the DM1 F0128 M11 wiring regression with an optional
  authentic Atari ST v1.2 runtime path. It enters through the normal M12
  launcher handoff and proves the source dungeon is mounted and its live
  F0128 plan is valid, ready, and dispatched. The focused data-backed check
  passes all 30 assertions; the CTest remains skip-safe without user media.
  Atari palette ownership is still unverified, so this receipt does not claim
  that the rendered viewport has authentic non-black pixels.

- 2026-09-24: Corrected the real-media M11 launcher regression so it requires
  the full DM1 Hall-of-Champions pixel-capture chain only when a non-dummy
  presentation window exists. Headless runs now assert that unavailable
  capture evidence stays unclaimed. The authentic Atari ST direct-launch and
  ordinary M12 handoff cases pass for DM1 and CSB; DM1's zero-champion startup
  and CSB's zero-champion startup remain open gameplay gaps in TODO.

- 2026-09-24: Fixed native startup from authentic Theron's Quest US
  CloneCD-derived raw CUE/BIN media. Its Track 02 slice omits the 225-sector
  pregap, so campaign-mask and retrieval-text decoders now use CloneCD's
  compact source layout while the verified receipts retain the normalized US
  regional identity. On TRV2, the real-media CUE regression passed; the full
  all-games launch gate also passed (207 passed, 0 failed, 3 optional skips).
  The authentic ZIP's direct, keyboard-card and mouse-card routes also pass on
  TRV2, including the normal launcher handoff into a source-backed runtime.
  These startup receipts do not claim complete Theron gameplay or parity.

- 2026-09-24: The all-games direct-launch integration now advances Theron's
  authentic Japanese M12-selected edition through the ordinary M12-to-M11
  handoff and source-owned startup inputs, then asserts its loaded runtime
  party receipt. On TRV2 with authentic files under `.firestaff/data/theron`,
  the full gate passed 207 assertions with 0 failures and 3 optional
  media-specific skips. First presented runtime-frame coverage remains open
  in TODO.

- 2026-09-24: Fixed CSB Quick Resume dropping a validated save path unless an
  optional DSA-corpus identity had been bound. The M12 intent now carries the
  exact path for an ordinary CSB save after its native full-resume validation;
  the focused gate passes with the DSA identity explicitly unset. Authentic
  DSA-bearing save behavior remains an open media-corpus item.

- 2026-09-24: Fixed DM2's explicit `--menu --game dm2 --save` path so Enter
  selects M12 Quick Resume instead of discarding the path on a new-game row.
  Against the authentic DOS ZIP, direct resume and M12 resume now verify all
  eight `SKSAVE0–3` primary/backup slots at their original saved poses.

- 2026-09-24: The authentic DM2 French DOS ZIP now passes the normal M12 menu
  through its MVE and New-Game inputs to the native runtime receipt. Its
  retail initial party is present at `(map=0,x=1,y=8,direction=0,count=1)`;
  the separate direct probe retains the French GDAT hash and movement check.

- 2026-09-24: Fixed the authentic CSB Atari ST test's invalid `--menu` plus
  `--boot-probe` combination. Its normal M12-to-M11 route now asserts the
  source-owned entrance state at `csb-entrance-4`. Reaching gameplay through
  the Atari C200 primary-mouse command remains open in TODO; the initial roster
  still has zero champions.

- 2026-09-24: Fixed the two standalone Theron roster test targets to link
  `firestaff_theron`, which supplies the production Track 02 MD5-to-variant
  resolver required by the champion initialization path. Both focused roster
  tests now link and pass on the local macOS build.

- 2026-09-24: Normal CLI scripts now honor `waitN` / `wait:N` as main-loop
  frames and emit both mouse-down and mouse-up for `click:x:y`, matching a
  complete left click. The release is required by the source-owned CSB Amiga
  A31 AppB language selector. With authentic A31 media, the M12 start-menu
  route now verifies the handoff through its first loaded runtime frame.
  Authentic DM1 PC 3.4 and Atari ST v1.2 start-menu routes now verify their
  first runtime frame. German Atari ST 1.2 and French Atari ST 1.3 now have
  separate authenticated M12-to-runtime receipt checks. The authentic DM2 DOS
  English start menu also passes through its source MVE intro to the first
  presented runtime frame. DM2 Amiga now advances the complete original
  SWSH/TITL streams and selects New Game through its authenticated GDAT pointer
  rectangle before verifying the loaded retail party and presented runtime
  frame.
  PC 3.4 Original/Modern C040, C007 and the complete native input matrix
  still pass. The focused build and launcher
  contract test pass; the remote CSB test skips because that host has no game
  media. Cross-platform launch coverage remains open in TODO.

- 2026-09-23: Startup-menu audio-device preferences now decode quoted TOML
  strings before storing them, so names containing quotes or backslashes remain
  stable across repeated save/load cycles. A focused regression covers that
  round trip with an isolated config directory; the existing M12 settings-tab
  navigation regression also passes. Removed the committed
  `startup-menu.toml`, which contained machine-specific paths and an
  exponentially escaped audio-device value, and ignored that per-user file.
  Both focused regressions pass.

- 2026-09-06: M10 projectile collision admission now checks current-cell
  party/group occupants before forward movement (PROJEXPL.C F0219:687-697).
  It uses the source square's GROUP rather than requiring an active AI row,
  respects living cell occupancy and C48 grace, and preserves party-first
  priority. The same-square group test failed before the change; positive
  group/party-priority and negative grace/empty-cell cases now pass. Seven
  authentic DOS spell/throw regressions also pass. These bounded ownership
  fixtures do not prove all creature footprints or original capture parity.

- 2026-09-06: F0215 no longer skips C14 retirement when a surviving
  monster retains the thrown weapon in GROUP.Slot. A source-shaped RAM
  timeline regression proves the dagger has one group owner, the raw and
  decoded carrier is free, and the launch-square SFT is compacted. The test
  fails specifically on C14 retirement with the old early return and passes
  with the fix. Five authentic DOS spell tests now also require the whole
  fresh C14 pool to be unused after impact. All six tests and the production
  build pass. This fixture is not an emulator or full gameplay parity claim.

- 2026-09-06: Pending source C48/C49 events now prevent premature M11
  projectile stepping, not just repeat stepping after M10 dispatch. The
  source M10 terminal path unlinks C14 before clearing Next, preserving
  following C15 records and compacting empty SFT entries before item drops.
  Authentic DOS tests now reuse the original launch square for the F0213
  party-burst test instead of relocating the party to the impact square.
  Nine spell/throw/lifecycle regressions pass and the production build
  succeeds. GROUP.Slot transfers and broader emulator timing remain open.

- 2026-09-06: Source-bound DM1 Fireball/Lightning now apply F0213's initial
  burst after successful C15/C25 publication. Both use fire damage, source
  party precedence, nonmaterial quartering and fire-resistance RNG. C25
  consumes its separate attack roll without repeating party/group damage.
  An independent arithmetic test covers RNG stages/resistance/immunity;
  authentic DOS tests verify immediate party health loss and no C25 repeat
  using RAM-only impact placement. Eight final focused tests pass; the
  production binary builds. Legacy ownerless consumers retain their prior
  behavior until separately migrated. C25 unlink now maintains empty-square
  SFT flags/offsets through F0515. Cross-platform and emulator parity remain
  incomplete; the separate C14 empty-launch-square gap is recorded in TODO.

- 2026-09-06: Extended authentic DOS spell lifecycle verification to all
  four one-shot effects (including no premature retirement), and Poison
  Cloud's complete three-point decay through final raw/decoded C15 free.
  Fixed continuation events retaining the pre-decay owner fingerprint,
  which stalled the cloud after its first decay. All five original-media
  spell tests pass; damage timing and emulator comparisons remain open.

- 2026-09-06: Authentic DOS Poison Bolt now verifies raw/decoded C15
  retirement through its due C25 event and absence of a stale render
  receipt. This exposed two lifecycle defects: M11 advanced source-bound
  effects before their M10 event, and M10 despawn omitted original C15
  unlink/free. The source timeline now owns these effects exclusively;
  F0220 removes its authenticated source Thing before retiring the host
  slot. Five real-media spell captures and two DM1/CSB explosion runtime
  regressions pass. Emulator timing/RNG comparison remains open.

- 2026-09-06: Original DOS public spell tests now cover Fireball, Lightning,
  Harm Non Material, Poison Bolt and Poison Cloud with authentic C14 Slots,
  C15 fingerprints and captures in V1/V2.0/V2.1. Added missing FF86 launch
  mapping; corrected Poison Bolt impact to noncentered C006 rather than
  lingering C007. Raw spell C14 records retain the original magical Thing
  instead of the host no-carried-object sentinel (PROJEXPL.C F0212:76,
  F0213:149, F0217:574-585). RAM-only party setup leaves media unchanged.
  This proves the tested DOS path, not cross-platform or emulator parity.

- 2026-09-06: Authentic public LO FUL IR now reaches an original-data C15
  render receipt after wall impact. Fixed three exposed production gaps:
  fresh PC startup omitted F0434/G0236's seven spare Thing pools and 300 SFT
  entries; wall explosions were placed inside the blocker instead of the
  source square; F0115 explosion scheduling confused scheduler ordinals
  with viewport square enums. Allocation is atomic/idempotent, preserves
  original records, honors source caps and excludes save imports. Its unit
  test covers free markers, capped preservation and late-failure rollback.
  The former false-pass C15 test now binds the DOS ZIP, casts via public
  rune input, advances native ticks, requires a raw-C15 fingerprint and
  final capture in V1/V2.0/V2.1, then rejects stale missing-material capture.
  Production build and seven focused regressions pass (0.67s, no skips).
  Party setup is RAM-only; original maps/media are neither edited nor
  extracted. This is not complete emulator or cross-platform parity.

- 2026-09-06: DM1 F0115 live projectile-art selection now binds camera
  direction/cell, view lane and map parity together. Corrected rotating
  weapons' front/back bitmap choice, perpendicular cell-dependent flips,
  parallel vertical flips and SIDE lane behavior (DUNVIEW.C:5731-5805).
  Admission loads the actual directional bitmap instead of direction zero.
  Independent literal oracle covers 2,240 combinations plus 448 center-lane
  wrapper checks and invalid-output immutability. The original DOS archive
  supplies both an object-art weapon and a rotating projectile-art weapon
  to public THROW, original bitmap capture and raw-record rejection tests
  across V1/V2.0/V2.1. Three focused tests pass (0.20s); four CSB viewport,
  DM1 presentation/spell and FM Towns regressions pass (12.04s). Camera and
  mastery fixtures remain RAM-only; this is not emulator flight parity.

- 2026-09-06: DM1 live projectile presentation now passes camera-relative
  cells to C2900, packed F0115 ordering and flip selection, not absolute
  dungeon cells. The original DOS throw regression exposed the wrong-side
  render, then passed all 12 D0C camera-cell/presentation combinations
  (Original, V2.0, V2.1): exact source X/Y for front cells and no projectile
  receipt for back cells. Party/camera setup remains RAM-only; original
  object records and graphics are unchanged. Production build and focused
  throw/presentation/render checks pass. The legacy C15 test lacks local
  media binding and is not counted as additional runtime evidence.

- 2026-09-06: Fixed DM1 PC34 thrown-object material admission for fresh live
  projectiles without fabricating a saved-C14 receipt. Original raw object
  records and mounted decoder bitmaps remain required; explicit saved
  catalogs retain their validation. Corrected the D0C source-table index
  from host enum 12 (D3L coordinates) to source index 0. The original DOS
  ZIP regression now actually runs, verifies object-art capture, rejects a
  RAM-corrupted object record and checks throw-driven Ninja level-up.
  Missing media is a CTest skip, not a pass. Production build, three focused
  tests (0.21s) and four XP/action/spell/F20 regressions (15.21s) pass.
  Fixtures reposition the party/camera in RAM; HoC and emulator flight
  comparisons remain open. No game media was changed or extracted.

- 2026-09-06: Unified live DM1 XP-to-level-up mutation/publication across
  spell success/failure, parry, melee, sensors, throw, actions and influence.
  Success XP moved into M10 before cooldown; M11 no longer awards it again.
  Original I34E public Mon Light casts cross a RAM-configured threshold in
  all three modes, publish maxima without refilling current vitals and
  survive animation/redraw without XP/stat/RNG replay. Production build and
  five final regressions pass (0.49s), following four expanded checks (16.30s).
  See the XP transaction document for fixture and remaining parity boundaries.

- 2026-09-06: Level-up exposes an explicitly validated antimagic rule;
  admitted DM1 F20 M11 magic/influence awards select modulo 3, while the
  PC34 wrapper retains modulo 4. The independent oracle now covers 48
  class/level/seed/rule combinations and rejects invalid rules without
  mutations. Production build and four skill/XP/action/F20 original-media
  regressions pass (11.82s). Remaining edition admission and orchestrator
  XP-to-level-up publication remain open; this is not full XP parity.

- 2026-09-06: Live PC34 lifecycle level-up follows F0304's fixed RNG
  order, fighter/ninja/priest health factors, one mana random draw,
  PC34 antimagic and stamina random bonus. Independent unit fixtures
  compare all maxima, untouched champion fields, markers and final RNG
  for 24 class/level/seed combinations. Production build, exact oracle
  (0.04s) and three DM1 XP/spell/action regressions (8.94s) pass. This
  is source-contract coverage, not original-emulator progression proof.

- 2026-09-06: Fresh CSB FM Towns boot binds BASE.C's original RNG seed
  31459 rather than the PC default zero. Existing source-save restoration
  remains authoritative after boot. Original EN/JP media handoff tests
  assert the title seed and pass their existing routes (15.01s).

- 2026-09-06: CSB public F0303 mastery query restores original flags,
  temporary/base XP averaging, edition signedness, uncapped threshold loop,
  resting override and original action-hand/neck bonuses. Five authentic
  modifier objects pass EN/JP F31 RAM-equipment checks with full champion
  restoration; no object records are fabricated. Production build and
  three initial checks pass (13.67s), followed by three expanded runtime,
  signedness and DSA regressions (0.05s). Opaque imported-summary fixtures
  explicitly ignore equipment when checking XP. Full casting, original
  F0304 mutation and emulator-route comparisons remain open.

- 2026-09-06: FM Towns Game handoff binds original G0487 from the verified
  CHTWE/CHTWJ executable spans, decoding all 29 little-endian spell records
  and retaining source offset/hash. Original-media tests independently
  compare every field, confirm Zokathra object/map descriptors and reject
  a RAM-mutated spell byte. No game data is extracted or compiled into a
  substitute table. Production build and EN/JP media tests pass (23.45s).
  Original cast execution and other editions' table admission remain open.

- 2026-09-06: DM1/CSB spell panel close/open no longer writes a cleared
  host buffer into the champion's paid incantation. F0394 clears selection
  and display only; reopening restores champion-owned symbols/step. CSB
  resolves its caster from runtime state. DM1 DOS/F20 original-asset RAM
  fixtures preserve a non-leader's runes/champion/mana through public
  reopen/reselection; F31 original-party tests additionally compare the
  black closed panel and unchanged source RNG across EN/JP and all three
  modes. Production build, seven regressions (36.71s, no skips) and four
  additional door-spell/Nexus/input/skill regressions (1.49s) pass.
  This is not an original-emulator timing or successful CSB cast claim.

- 2026-09-06: Removed the unused false Zokathra fireball helper, header
  and test target; corrected its direct documentation claims against
  MENU.C:1994-2027. Genuine DM1 object-creation tests remain. Added the
  original CSB cast transaction contract, separating retail edition tables
  from CSBWin-only parsers/DSA abort semantics. F0394's runtime selector now
  accepts -1 without changing champion runes, mana or leader; focused RAM
  contract tests cover clear/no-op/reselect and invalid negative indices.
  Production build and four runtime/input/media regressions pass (30.93s).
  This does not implement the remaining original CSB cast executor.

- 2026-09-06: CSB FM Towns spell-area rendering consumes original C009
  87x25 and M653, with the C696 Japanese eight-pixel vertical offset also
  applied to pointer input. Caster, incantation and symbol step come from
  the source runtime; a deliberately stale host caster cannot alter pixels.
  EN/JP original-media tests cover panel borders, available/selected glyphs,
  public rune entry and recant in Original/V2.0/V2.1. Production build and
  seven combined regressions pass (26.97 seconds, no skips). Japanese-name
  system glyphs, spell execution and emulator timing parity remain open.

- 2026-09-06: CSB FM Towns idle action cells render original C042..C048
  atlas icons through a fresh source-party mirror after viewport restoration.
  EN/JP placement follows C089..C096; Japanese pointer admission uses the
  full 62-pixel cell height. Original-media tests independently compare all
  pixels of the one eligible original cell and click its lower edge in each
  language/mode (six cases). Production build and seven combined regressions
  pass (25.36 seconds); both final media tests also pass. Hatched-cell pixel
  comparisons, remaining cell edges and the broader F31 HUD remain open.

- 2026-09-06: Restored the shared F0386 empty-hand hatch gate using
  ACTIDRAW.C:247-288: C201 selection does not bypass cooldown, candidate
  or resting markings. The companion state resolver also preserves the
  empty hand when applying F0330 timing. Predicate/state regressions cover
  enabled gates, expiry and invalid/dead champions. Production build,
  seven combined DM1/CSB regressions and three focused checks pass.
  These checks do not establish emulator pixel parity or restore the
  still-missing CSB FM Towns idle-icon compositor.

- 2026-09-06: CSB FM Towns closed-inventory movement panels consume cached
  original C013 with EN/JP C009 placement and Japanese source clipping.
  Full panel comparisons pass in both languages across Original/V2.0/V2.1.
  Real-party mouse rotations exposed unsupported LEFT/RIGHT tokens in the
  shared arrow path; explicit TURN_LEFT/TURN_RIGHT fixes those failures.
  Japanese input bypasses obsolete PC arrow geometry. Source party facing
  changes correctly without changing map position. Production build and
  seven combined regressions pass (25.13 seconds, no skips).

- 2026-09-06: CSB FM Towns viewport raster, receipt hash and HUD restoration
  share the original C696 C007 origin: English (0,33), Japanese (0,31),
  replacing the inherited (48,33) offset. Local sprite coordinates remain
  unchanged; full-page inscriptions and C080 admission/normalization use
  the selected F31 origin. Original-media final-frame tests compare all
  224x136 pixels through the independent aperture hash in both languages
  and Original/V2.0/V2.1, including an active menu beside the viewport.
  Emulator pixel parity and authentic C080 interaction sequences remain open.
  Production build and seven targeted regressions pass (22.80 seconds,
  no skips).

- 2026-09-06: CSB FM Towns active action menus now use package-bound native
  IMG2 C010 pixels after viewport restoration, with a fresh source-party
  mirror and no fabricated DM1 receipt. English text uses original M653;
  Japanese remains background-only. Final-frame source-border comparisons
  failed in all six EN/JP presentation cases before the fix and pass in
  Original, V2.0 and V2.1 afterward. Broader HUD admission, viewport origin
  and Japanese text remain open; this is not full menu or emulator parity.
  Production build and seven combined regressions pass without skips
  (22.72 seconds).

- 2026-09-06: DOS and English/Japanese FM Towns original-media tests now
  locate existing C04 groups through native square/thing traversal and
  source-owned map handoff. Nine positive non-leader hits across Original,
  V2.0 and V2.1 require actor-owned damage receipts and original group HP
  decreases while preserving leader/facing. No dungeon, monster or weapon
  records are generated; the RAM party is relocated and equipped from
  existing records. This is integration evidence, not an emulator trace.

- 2026-09-06: CSB FM Towns action clicks use authenticated English/Japanese
  C696 C082..C084 and C098 rectangles instead of seven-pixel text rows.
  Original MINI.DAT handoff tests verify name-band rejection, both inclusive
  Pass corners without stamina/leader changes, and first-row dispatch.
  Seven combined DM1/CSB regressions pass without skips (21.36 seconds).
  See parity-evidence/csb-fmtowns-action-regions.md for original
  hashes and region records. Menu pixel parity remains a separate gap.

- 2026-09-06: Extended the bounded RAM F0407/F0231 combat regression to a
  non-leader actor facing south while the leader and party face east.
  Surviving and fatal hits require positive damage, matching target HP
  writeback, the actor's damage receipt, unchanged leader/facing, and no
  action or skill XP awarded to the leader. Fatal and nonfatal cases
  retain equal increased actor XP (no duplicate kill reward). The old
  Fighter-only comparison missed STAB's Ninja XP; the regression now sums
  all 20 skills and requires an actual increase over the seeded baseline.
  It uses a complete four-champion formation for the non-leader case.
  The action runtime suite passes (7.65 seconds). This fixture is not original-media
  or emulator parity evidence; authentic target coverage remains open.

- 2026-09-06: Attack inspection feedback names the dispatched champion,
  not the party leader, using the pre-tick actor snapshot. A distinct-name
  non-leader regression failed before the fix and passes with original DOS
  and English/Japanese FM Towns media in Original, V2.0 and V2.1. All five
  targeted tests, including action/stamina runtime coverage, pass without
  skips (12.89 seconds). This does not establish full combat parity.

- 2026-09-06: Original-media DOS and English/Japanese FM Towns tests select
  an existing dungeon weapon and dispatch STAB/SWING through mouse input in
  Original, V2.0 and V2.1. The non-leader actor receives the action and stamina
  cost without changing the leader. Damage emission ownership is checked
  when present; these cases do not prove a successful hit against a target.
  Four targeted regression tests pass without skips (11.91 seconds).

- 2026-09-06: English FM Towns active-menu text follows F0768's original
  name/action baselines and7/12-character padding using original M653.
  Empty names remain empty rather than becoming invented EMPTY labels.
  Full87x45 panel comparisons pass for four actors and three modes with
  empty/nonempty names. Existing dungeon weapons supply one/two/three-row
  action sets:36 full English panels and36 Japanese border comparisons.
  Removed the Japanese text adapter's second synthetic-fill call from the
  live path.4/4 targeted tests pass,no skips(12.51 seconds). Japanese text
  remains unsupported by this renderer, not proven by background checks.

- 2026-09-06: Action dispatch passes its attacker explicitly in TickInput
  instead of changing the party leader. Original-media DOS/F20EN/F20JP
  PUNCH/KICK/WAR CRY row/gap tests preserve leader ownership across three
  modes; spell/XP regressions pass. Reconciled the old geometry test with
  I34's single C009 and source Pass behavior; it reopens the menu before
  testing row gaps. Expanded selection passes4/4,no skips(13.58 seconds).

- 2026-09-06: FM Towns active-menu pointers use EN/JP C098 and C082–C084
  region geometry rather than seven-pixel font rows. Original-media Pass
  tests cover both corners in three modes and JP's left-outside point,
  preserving leader/stamina/cooldowns (3/3 tests,no skips,11.17 seconds).
  Direct row-action/boundary parity remains to be tested independently.

- 2026-09-06: Removed the FM Towns live active-menu solid-colour substitute
  and icon overpaint. Original C010(EN87x45/JP96x72) now supplies the menu
  background. All actors/three modes pass right-border source-pixel checks;
  3/3 targeted original-media regressions pass (11.58 seconds,no skips).
  Full-panel/text and one/two-action coverage remain open.

- 2026-09-06: Japanese FM Towns action-icon mouse routing uses C089–C092
  at y94..155. Original-media tests cover both inclusive corners of all
  four cells in three modes, alive admission/dead rejection and unchanged
  leader ownership. Full executable build and3/3 targeted tests passed
  without skips (12.04 seconds), including movement/spell/DOS regressions.

- 2026-09-06: Japanese DM1 FM Towns movement clicks resolve the original
  six19-pixel-high regions instead of DOS coordinates. Original-media mouse
  tests turn left/right in all three source-HUD modes while preserving map
  position; spell/action pixel and DOS XP regressions also pass (3/3,
  no skips,11.02 seconds). Traversal and boundary coverage remain open.

- 2026-09-06: FM Towns idle action cells use original language-specific
  icon centering; Japanese movement graphics use the96x41 source with its
  nine-column parent clip. The Japanese message clear respects its224x33
  container instead of erasing movement controls. Full original-media cell
  and movement comparisons pass across three modes alongside spell/input
  and DOS XP regressions (3/3 tests, no skips,10.98 seconds). Pointer,
  hatching and Japanese text parity remain open.

- 2026-09-06: Japanese FM Towns spell pointer coordinates now follow C013's
  eight-pixel displacement. Caster selection visits all four absolute slots.
  Original-media DOS/EN/JP tests cover parent opening, sparse slot-3 caster
  selection, rune mana debit and recant without refund in all three source-HUD
  modes. The three targeted tests passed without skips (14.90 seconds).

- 2026-09-06: DM1 FM Towns spell rendering consumes the original 96x25
  C009 with its source-owned nine-column clip. Japanese C013 placement is
  eight pixels below English; the Japanese idle action clear no longer
  overwrites its bottom six rows. Original-media EN/JP and DOS spell-panel
  tests plus DOS XP regression passed (3/3, no skips). This establishes
  ASCII/rune panel rendering in Original/V2.0/V2.1, not Japanese text,
  action-icon/input geometry or full emulator parity.

- 2026-09-06: Simplified agent instructions, moved architecture and historical
  statistics into docs/PROJECT_GUIDE.md, corrected the reference path and
  consolidated verification/push rules while retaining data/runtime/security
  boundaries and explicit approval for releases.

- 2026-09-06: DM1 original YA protection expires on the correct live tick
  for only its recipient in twenty real-media regression cases.

- 2026-09-06: DM1 YA potions now give individual recipient shield and
  schedule C72 for that champion, verified using original potion records.

- 2026-09-06: DM1 antivenin now cancels the recipient's poison timeline
  and counter; original-media regressions preserve another poisoned champion.

- 2026-09-06: DM1 original water-flask consumption is verified across
  inventory owners, including empty-flask identity and carried weight.

- 2026-09-06: DM1 original waterskin tests additionally prove uncapped
  +800 water and rejection of empty skins for dehydrated champions.

- 2026-09-06: Original DM1 waterskins pass cross-owner drinking/depletion
  checks across five Atari/Amiga editions using normal mouse input.

- 2026-09-06: DM1 lethal poison reaches final-death cleanup through the
  normal idle update in twenty original-media regression cases.

- 2026-09-06: Twenty DM1 original-media cases verify live C75 damage
  and source-timed rescheduling while inventory remains open.

- 2026-09-06: DM1 no longer pauses idle simulation merely because its
  inventory is open; original-media tick/owner regressions pass.

- 2026-09-06: DM1 removes pending poison events when their champion dies;
  twenty original-media death regressions preserve unrelated queue entries.

- 2026-09-06: DM1 death ownership now has twenty registered original-media
  regressions across five Atari/Amiga editions, including living-caster
  preservation and final-death spell state. All passed locally.

- 2026-09-06: DM1 PC3.4 startup and 36 legacy-edition CLI/menu launches
  pass with the rebuilt application after leader-input fixes.

- 2026-09-06: DM1 newly selected leaders align with party direction;
  verified with five original Atari/Amiga input regressions.

- 2026-09-06: Revalidated all six DM1 original-media object/scroll corpus
  tests after the leader-selection fixes; all passed without skips.

- 2026-09-06: DM1 keyboard/mouse leader selection rejects zero-health
  champions; all five original Atari/Amiga load regressions pass.

- 2026-09-06: Restored DM1 source-layout name-click leader selection;
  five original Atari/Amiga tests verify press/release weight ownership.

- 2026-09-06: Fixed delayed DM1 held-weight transfer on leader selection;
  two-way keyboard cycling passes five original Atari/Amiga regressions.

- 2026-09-06: Five original DM1 Atari/Amiga load tests verify that a
  leader's floor drop preserves a second champion's carried object/load.

- 2026-09-06: Fixed stale DM1 carried load after a floor drop; five original
  Atari/Amiga load regressions now pass. Full encumbrance parity remains open.

- 2026-09-06: Five original DM1 Atari/Amiga editions pass occupied
  action-hand exchanges in both directions for all 606 allocated objects
  in Original/V2.1, retaining both Thing identities after mouse release.

- 2026-09-06: Legacy DM1 equipment tests independently decode F0141
  object-info indices from normalized dungeon bytes before selecting
  original G0237 masks. All five edition tests pass.

- 2026-09-06: Five original DM1 Atari/Amiga editions pass 307,900
  placement, pickup and rejection checks across all 30 inventory slots
  in Original/V2.1, using original G0237 masks and source G0038 rules.

- 2026-09-06: DM1 Atari/Amiga runtime equipment masks match original
  graphic-559 G0237 words for 606 allocated objects in each of five
  editions; all source-mask and transfer checks pass.

- 2026-09-06: Atari/Amiga real-media verification skips only absent paths;
  archive-open errors now fail. Negative checks confirm ENOENT returns 77
  and ENOTDIR returns 1 for both test binaries.

- 2026-09-06: Five original DM1 Atari/Amiga editions pass 230,280
  place/pickup transactions across both hands and all 17 backpack slots
  in Original/V2.1, including identity checks after mouse release.

- 2026-09-06: Original DM1 Atari/Amiga scrolls now exercise action-hand
  placement and pickup, checking held/slot identity before and after mouse
  release in five editions and Original/V2.1; all tests pass.

- 2026-09-06: Original C033 border pixels now verify all 30 DM1 inventory
  slots across five Atari/Amiga editions in Original/V2.1; all tests pass.

- 2026-09-06: Fixed DM1 Atari/Amiga inventory admission of original padded
  C033 graphics and scroll baseline conversion. Five real-media editions
  pass 350 scroll/mode raster checks in Original/V2.1.

- 2026-09-06: Corrected DM1 PC3.4 scroll text position from original C696
  and F0341/F0644 evidence. All 35 original scrolls now pass the corrected
  raster oracle in Original/V2.1; other media coordinates are unchanged.

- 2026-09-06: Fixed DM1 scroll cells to use the original six-column white
  background; three original-scroll raster failures are resolved and the
  complete PC3.4 corpus passes in Original/V2.1.

- 2026-09-06: DM1 scroll raster evidence now explicitly requires loaded
  font data and nonzero glyph ink; the original-media corpus passes.

- 2026-09-06: DM1 original-scroll tests now compare panel/text raster
  placement in Original/V2.1 using original C023 and M653 materials;
  shared layout/font decoding and transparent backgrounds remain separate.

- 2026-09-06: DM1 PC3.4 scroll eye tests now check original C023 border
  pixels in Original/V2.1; the complete original-object corpus passes.

- 2026-09-06: DM1 original-scroll eye checks now assert source text equality
  against each scroll's C02 reference, not merely successful panel routing.

- 2026-09-05: DM1 legacy original-media launch matrix now covers V2.0 as
  well as Original/V2.1: all 36 CLI/menu launches across six editions pass.

- 2026-09-05: DM1 JDM title verification distinguishes absent optional media
  from invalid supplied media; positive, failure and skip paths are checked.

- 2026-09-05: DM1 FM Towns original EN/JP launch/input matrix passes;
  Japanese title-receipt assertions remain active in Release test builds,
  and unavailable media no longer counts as a successful title test.

- 2026-09-05: DM1 PC3.4 passes same-chest refresh and cross-chest owner
  transitions in Original/V2.1 alongside the full original-object corpus.

- 2026-09-05: Rebuilt Firestaff passes Atari/Amiga CSB CLI startup; original
  Amiga ZIP/ADF C025 admission now verifies exact dimensions and pixel range.

- 2026-09-05: Atari CSB chest comparisons now include all 10,512 panel-area
  pixels and the 848 transparency-key positions; three presentation modes
  pass against original materials and the pre-open viewport.

- 2026-09-05: Atari CSB chest composition now uses C025 and original icon
  atlas crops. Source-material pixel checks pass in Original, V2.0 and V2.1;
  transparency-background and emulator parity are not yet established.

- 2026-09-05: Original Atari CSB chest pickups pass in three presentation
  modes using C232-relative native input geometry. Chest rendering remains
  a separate open requirement.

- 2026-09-05: Atari CSB passes 22,797 original-object backpack drags across
  Original, V2.0 and V2.1, checking source/destination/leader-hand ownership.

- 2026-09-05: Atari CSB passes 40,230 occupied-slot exchange/rejection checks
  using distinct original objects and original C559 acceptance masks, across
  Original, V2.0 and V2.1, in addition to empty-slot checks.

- 2026-09-05: The independent original C559 inventory oracle also passes in
  V2.0 and V2.1. Rebuilt Firestaff passes the original Atari STX CLI startup
  and scripted native runtime-input regression after the mouse-release fix.

- 2026-09-05: Independently verified Atari CSB allowed-slot values for all
  447 allocated objects against original C559 bytes; Original mode passes
  the full 30-slot input sweep using those bytes as the acceptance oracle.

- 2026-09-05: Atari CSB original-object input coverage now spans all 30
  inventory slots, including equipment rejection: 40,230 checks pass across
  Original, V2.0 and V2.1. Independent object-mask decoding remains separate.

- 2026-09-05: Original Atari CSB backpack verification now covers 447
  allocated original objects across 17 slots in three presentation modes;
  all 22,797 pickup/replacement roundtrips pass.

- 2026-09-05: Fixed an original-media Atari CSB inventory regression where
  releasing the mouse undid pickup. The new original-weapon roundtrip failed
  before the fix and passes in Original, V2.0 and V2.1 afterward.

- 2026-09-05: Hardened the CSB M11 HUD regression: failure to start selected
  media is now a test failure, not a successful skip. Invalid presentation
  selection uses CTest's skip code. Original Atari MINI.DAT passes the
  rebuilt test in Original, V2.0 and V2.1.

- 2026-09-05: Original CSB FM Towns EN/JP tests also verify reopening an
  already-open chest with a hole and switching chest owners while holding
  an original resident. Both container lists and the held item survive in
  Original and V2.1; save/resume is outside this interaction check.

Reviewed 2026-08-25. This ledger contains completed, evidence-backed work
only. Active work is in `TODO.md` and `TODO-<game>.md`.

- 2026-09-05: Rebuilt Firestaff after the shared CSB chest-slot change and
  passed six original-media regressions: DM1 object names/full inventory
  corpus plus CSB Atari ST, Amiga, FM Towns English and Japanese startup
  paths. Startup success does not establish Atari/Amiga chest-click parity.

- 2026-09-05: CSB M11 now retains open G0425 slot positions while keeping
  runtime-linked container contents synchronized. Original F31 EN/JP tests
  pass pickup, same-slot release, permitted replacement and close-order
  checks for all 60 residents in Original and V2.1. Pre-placed equipment
  lacking the container mask remains correctly rejected on reinsertion;
  only those rejected test placements are reset. The eye-close regression
  also passes. Atari/Amiga geometry and native save-resume remain separate.

- 2026-09-05: Fixed CSB FM Towns chest pointer admission. Boot retains
  C537..C544 from the original item-696 C106/C101/C100 graph alongside the
  30 inventory boxes; input admits chest children only for an open chest,
  and same-slot release does not repeat the exchange. Both original EN/JP
  tests pick up all 60 residents across 14 containers with independent chain
  restoration. Continuous replacement and open-slot persistence remain open.

- 2026-09-05: The CSB FM Towns original-media M11 test now traverses
  GAME/Enter into the original MINI.DAT party/dungeon before inventory
  inspection. Both English and Japanese pass with one original champion,
  14 readable containers and 60 visible residents. This establishes media
  ownership for subsequent chest input tests, not slot-persistence parity.

- 2026-09-05: Rebuilt the Firestaff application with the live chest fixes.
  The original English DOS archive CLI/menu regression passes, including
  Original, V2.0 and V2.1 launch modes. Unreleased notes now distinguish the
  verified interaction repair from the deferred changed-dungeon save gap.

- 2026-09-05: Fixed two live DM1 chest interaction faults: same-slot release
  now resolves C101/G0456 without repeating the press exchange, and open
  G0425 slots retain holes until F0334 relinks on close. The original PC3.4
  corpus preserves all 43 chest residents through pickup/replacement/close
  in Original and V2.1, and the full 611-record inventory matrix passes.
  Eye-close and HoC regressions pass; snapshot preparation closes the chest
  and publishes its current chain. Full changed-dungeon save persistence
  remains an explicitly deferred, separately reproduced limitation.

- 2026-09-05: Original PC3.4 scroll records now exercise the live inventory
  eye route in Original and V2.1 after the full slot matrix. Each opens its
  own scroll panel, not a generic object dialog, renders through M11 and
  retains the held Thing after release. The combined corpus passes; this
  checks routing and ownership, not text/pixel equality with an emulator.

- 2026-09-05: The 611-record PC3.4 inventory matrix additionally seeds a
  distinct, slot-admissible original resident in every slot. Original and
  V2.1 swaps preserve both Thing identities in both directions; denied
  incoming objects preserve the resident and held Thing across press/release.
  The combined empty/occupied 30-slot matrix passes. This uses controlled
  in-memory placements, not a proof of floor/chest ownership or all item pairs.

- 2026-09-05: Expanded the 611-record PC3.4 mouse corpus to all 30 inventory
  slots in Original and V2.1 (36,660 object/slot/mode combinations). Source
  G0038 masks determine admission; permitted placements roundtrip and denied
  placements preserve the held Thing across press/release. All checks pass.
  Occupied-slot swaps and chest contents remain separate unfinished coverage.

- 2026-09-05: The original PC3.4 object corpus now exercises live action-hand
  placement and retrieval through mouse press/release for all 611 decoded
  weapon, armour, scroll, potion, container and junk records in Original and
  V2.1. All roundtrips preserve Thing identity and single-exchange ownership.
  Existing name/icon checks remain; no replacement game records are created.
  Missing media is explicitly skipped. This does not cover every inventory
  slot, chest interaction, or emulator-rendered pixel equivalence.

- 2026-09-05: The original PC3.4 archive's live HoC pointer sweep now runs
  in both Original and V2.1, requiring all 24 candidates rather than any
  nonempty subset. Both modes select all 24 through the rendered input path;
  the existing resurrection/reincarnation regression and side/depth viewport
  material sweep pass. The test now honors TMPDIR instead of hardcoding a
  temporary location. This does not establish emulator pixel parity.

- 2026-09-05: Both optional real-media HoC mirror tests now return CTest's
  explicit skip code when no data directory is selected, rather than a false
  pass. With the existing French DOS original files selected, the directional
  test checks 24 sensors and 24 distinct portraits; the material test also
  passes. These are sensor/material-plan checks, not rendered-pixel parity.

- 2026-09-05: CSB Amiga and FM Towns EN/JP runtime-transition tests now
  explicitly cover V1 and V2.1. Both modes retain Amiga's first UP movement
  and the Towns original MINI.DAT map/party seed through Game/Enter input.
  All three original-media scripts pass; complete rendering parity is open.

- 2026-09-05: CSB Atari ST original STX regression explicitly checks both
  V1 and V2.1 through CLI and menu to a loaded dungeon, retaining the
  requested presentation mode. Existing title, input and pointer-launch
  assertions pass in the same run; audiovisual parity remains separate.

- 2026-09-05: Atari audio rejection clears the previous accepted flag,
  hash, period and sample count. Regression tests cover invalid fingerprints,
  short SND1 streams and recovery on the next valid request; original DM1
  Atari EN/DE/FR audio corpus tests continue to pass.

- 2026-09-05: Original/Modern CLI/menu coverage extends to original Atari
  DE/FR and FM Towns JP (12 additional combinations). Japanese launches
  must retain both JDATA and JDM fingerprints, preventing an English
  fallback from satisfying the presentation-mode regression.

- 2026-09-05: The native Paula-volume PCM entry point supports all 0..64
  levels instead of rejecting everything except 64. Tests lock all 65 gains,
  including silence, without changing sample cadence; original DM1 Amiga
  2.0/HD transport regressions pass. Asymmetric stereo remains unimplemented.

- 2026-09-05: DM1 Amiga uses an explicit MEDIA413 sound table instead of
  deriving periods from the PC table. Water elemental attack record 571
  now uses source period 138 rather than PC's 112. Original 2.0/HD corpus
  checks validate the corrected sample cadence across all engine events.

- 2026-09-05: DM1 original Atari English, Amiga 2.0 and FM Towns English
  media pass explicit V1/V2.1 launches through CLI and menu (12 combinations).
  The new real-media tests check selected mode and loaded runtime rather
  than accepting a default-mode launch as evidence for both presentations.

- 2026-09-05: Original DOS DM1 archive boot checks now explicitly select
  V1, V2.0 and V2.1 through both CLI and menu, asserting the resulting mode,
  original graphics fingerprint and loaded runtime. This closes a test gap
  where a successful default-mode launch did not prove mode selection;
  it does not establish filter/rendering parity or other-platform coverage.

- 2026-09-05: Rebuilt CSB startup regressions pass with original Atari STX,
  Amiga and FM Towns EN/JP media after the audio fixes. These cover their
  existing CLI/runtime and, where included, menu/input assertions; they do
  not establish complete gameplay or emulator audiovisual parity.

- 2026-09-05: The data-free Amiga audio regression now locks byte-sample
  cadence and signed amplitude timing, catching the previous extra clock
  division independently of availability of original game media.

- 2026-09-05: Rebuilt CLI/menu/input regressions pass after the legacy audio
  changes: original DM1 DOS English, Atari EN/DE/FR, Amiga 2.0/HD and FM
  Towns EN/JP. The Towns check independently reloads both language programs
  for all seven directional/action commands. These are startup/input checks,
  not emulator pixel, audio-waveform or complete gameplay parity proofs.

- 2026-09-05: Legacy DM1 startup clears the PC SND3 bank without attempting
  to parse Atari/Amiga/FM Towns media as PC audio. Original-media startup
  tests assert an empty PC bank for these editions; the PC3.4 regression
  continues to require all original SND3 entries.

- 2026-09-05: F31 EN/JP audio corpus tests independently locate each of
  the 35 selected records in the original container and compare payload
  bytes. Oversized sample counts in private RAM copies are rejected for
  every event with empty output; original archives are never modified.

- 2026-09-05: CSB FM Towns reads the BE16 PCM sample count without requiring
  exactly two unused tail bytes. Original explosion record 675 has 3970
  samples in 3973 bytes and was incorrectly rejected. EN/JP original-media
  tests now cover all 35 sound events and compare every host output sample;
  declared samples must still fit entirely within the source record.

- 2026-09-05: DM1 Amiga local sound events select original PCM records,
  skipping the two-byte header as SOUND.C requires. Original 2.0/HD tests
  compare every resampled byte value and period across all 35 engine events.
  The common Amiga PCM transport no longer incorrectly halves the audio
  clock a second time. The current clock is NTSC; PAL selection, stereo
  attenuation and channel arbitration are not covered by this change.

- 2026-09-05: DM1 FM Towns local effects use retained F20 unsigned PCM,
  not the PC SND3 bank or F31 signed bytes. DATA.C MEDIA507 selects the
  22 original records; TOWNSIO.C supplies BE16 length, the 31936-sample
  limit and 5500 Hz cadence. EN/JP original-media checks compare every
  host output sample to the selected source record. No BIOS or extraction
  is required; original channel/timing/distance parity remains open.

- 2026-09-05: CSB FM Towns PCM host gain uses the original 1..127 driver
  domain instead of saturating it with PC's 1..3 divisor. Original EN/JP
  archive tests cover all 127 gain steps; direct local effects request 127.
  This verifies transport scaling, not distance-event or emulator parity.

- 2026-09-05: DM1 Atari gameplay dispatch selects original SND1/PSG instead
  of the PC SND3 bank. ReDMCSB event-index translation preserves missing
  Atari effects as silence and the entrance Timer-A period as 145. Original
  EN/DE/FR transport checks cover every engine sound index and reject the
  three known short streams without generated markers. Original-emulator
  timing, arbitration and electrical-output parity remain unproven.

- 2026-09-05: Original Atari EN/DE/FR audio characterization verifies all
  22 transport payloads byte-for-byte against the DM1 graphics reader.
  Nineteen decode within their record boundaries; three known short streams
  are explicitly tested for safe rejection. This is not playback parity.

- 2026-09-05: Rebuilt post-M653-fix startup regressions pass on original
  Amiga 2.0/HD and FM Towns EN/JP media, including CLI/menu handoffs and
  the English/Japanese input matrices. The legacy corpus test additionally
  decodes all 532 admitted images for each FM Towns language and Amiga 2.0.

- 2026-09-05: DM1 legacy/Atari startup binds the raw original M653 font from
  retained media bytes instead of attempting the PC3.4 file-state loader.
  All 768 bytes match original Atari EN/DE/FR, Amiga 2.0/HD and FM Towns JP
  records; the PC3.4 object/pickup regression also passes. FM Towns system
  Kanji glyphs are a separate route and are not supplied by this M653 fix.

- 2026-09-05: The Atari bitmap API now enforces the same source-record
  classification as the production asset loader. Text, sound, font and code
  records remain available through raw reads but cannot enter raster decode.
  EN/DE/FR original-media checks and the Atari container unit test pass.

- 2026-09-05: The Atari original-media gate now raster-decodes every one of
  the 532 admitted image records and checks every output pixel is 4bpp.
  English 1.2, German 1.2 and French 1.3 all pass, in addition to their 563
  raw-record and 199-name checks. This is decoder coverage, not a same-state
  original framebuffer comparison or proof of viewport composition.

- 2026-09-05: Amiga M564 regression now uses M12's authenticated edition
  selection and native archive handoff. All 199 original object-name indices
  pass for the 2.0 and HD ZIP→ZIP→ADF packages. This validates name bytes,
  not inventory glyph pixels or the outstanding gameplay palette capture.

- 2026-09-05: Extended the Atari name/all-record gate to hash-selected German
  1.2 and French 1.3 original disk containers. Both verify all 199 names and
  563 expanded lengths, alongside English 1.2. Rebuilt native CLI/menu/input
  regression scripts pass for all three editions after the decoder change.

- 2026-09-05: DM1 Atari raw graphics now use ReDMCSB F0497's dictionary
  convention and F0496 repetition output instead of the incompatible generic
  LZW end-code route. M564 binds from the retained original Atari bytes.
  The authentic English 1.2 archive verifies all 199 object-name indices and
  all 563 expanded record lengths; Atari container and STX unit tests pass.
  Expanded-length checks are not a pixel-parity claim.

- 2026-09-05: CSB's public hand-name accessor preserves UTF-8 boundaries
  when copying the already-localized cached label into a smaller UI buffer.
  The hand/no-DM1-fallback regression passes with additional empty-output,
  exact-fit multibyte-character and buffer-guard checks.

- 2026-09-05: DM1 translated/Japanese object labels clip only at complete
  UTF-8 boundaries after full-source catalog lookup. The real JDATA first
  weapon hand-label test checks every output capacity and its guard byte;
  all original Japanese names/actions and the PC3.4 pickup/cursor regression
  pass. Original non-UTF-8 fallback labels retain their existing byte encoding.

- 2026-09-05: DM1 Japanese FM Towns actions now consume the authenticated
  JDM.EXP load-image pool at `0x243bc`, instead of falling through to PC3.4
  English action names. The receipt retains original CP932 bytes; M11 converts
  to UTF-8 at catalog lookup. All 44 names match the reviewed JDM pool, all
  199 real Japanese object-name checks pass, and the original-disc English
  startup/menu-owner regression passes. This does not establish glyph parity.

- 2026-09-05: Fixed DM1 legacy M564 binding to read the already-owned original
  GRAPHICS bytes instead of reopening a diagnostic display path through the
  PC3.4 container decoder. Authenticated Japanese FM Towns now uses F0031's
  NUL framing and native CP932-to-UTF-8 keys with expansion capacity and
  overflow rejection. All 199 JDATA names match their original indices;
  real PC3.4 hand/pickup tests and both-endian raw-record bounds tests pass.

- 2026-09-05: Corrected the historical pass627 capture guidance: accept an
  authenticated same-state original reference independently of whether its
  pixels match Firestaff. Removed the unsupported assertion that no renderer
  changes could be needed. Source review also identified the open F20J M564
  name-framing defect, now recorded in the DM1 work list.

- 2026-09-05: Original-media startup/input regressions pass for DM1 DOS 3.4,
  Atari EN/DE/FR, Amiga 2.0/HD, FM Towns EN/JP, and CSB Atari/Amiga/FM Towns
  English. The FM Towns DM1 gate now independently checks all seven input
  commands against Japanese JDM/graphics fingerprints as well as English EDM.
  These are native boot and bounded input checks, not original pixel parity.

- 2026-09-05: Added 216 authentic FM Towns Japanese CSB catalog keys to
  every CSB locale, including 39 reviewed Swedish action translations.
  All 218 extracted keys pass the native PO loader lookup/fallback check;
  catalog regeneration and completion statistics are current.

- 2026-09-05: CSB object-name presentation obtains the complete original
  name before converting its encoding and looking it up in the catalog.
  Small UI buffers can no longer change the lookup key or split a UTF-8
  character during final clipping. The native engine builds and Japanese
  FM Towns CLI/menu startup passes with the original CD archive.

- 2026-09-05: Native CP932 conversion now binds CSB Japanese object/action
  names to UTF-8 catalog keys. The same decoder serves the source extractor,
  removing its iconv dependency. All 65,792 one/two-byte inputs match Python's
  standard CP932 codec; buffer/error tests pass, and the 218-message original
  Japanese FM Towns corpus is byte-identical to the prior iconv extraction.

- 2026-09-05: CSB source-text extraction now propagates CP932 conversion
  failure instead of silently omitting an entry and reporting success. Its
  UTF-8 buffer covers the runtime text bound's worst-case expansion. The
  authenticated FM Towns Japanese corpus remains byte-identical after the
  change, preserving the 218-message extraction evidence.

- 2026-09-05: The optional CSB source-text extraction tool now links CMake's
  Iconv target explicitly, resolving the missing macOS iconv symbols. Its
  Linux ARM64 build passes. Runtime game targets do not depend on Iconv.

- 2026-09-05: Savegame Editor bundling selects Python before compiling
  gettext catalogs. The complete Linux ARM64 bundle and its self-test pass.
  Translation calls outside f-string expressions preserve extraction with
  older gettext versions; the current full catalog check passes.
- 2026-09-05: Standalone dungeon-loader tests link the authentic FM Towns
  receipt implementation. The creature-map test and all 28 scroll text
  assertions pass locally after the CI linker failure was reproduced.

- DM1 D3--D1 ordinary explosion rendering now follows F0115 call ownership:
  every MAIN/DOORPASS callback restarts its C15 list after packed-cell
  material, so door rear explosions render before F0111 and front-pass
  explosions render afterward. PC 3.4 item-696 C3014/C3031 anchors clip real
  GRAPHICS.DAT material to the 224x136 viewport; the global replay is removed.

- DM1 F0124's post-transaction Thieves Eye D1C wall restore now executes
  through a dedicated D1C square-tail scheduler callback between D1C and
  F0125. This covers wall routes that correctly have no F0115 step and removes
  the last direct restore call outside the verified callback stream.

- DM1 F0125/F0126 now rasterize every ordinary D0L/D0R C15 record inside
  the owning F0115 callback. The runtime receipt retains source cell and
  centered state, rotates non-centered cells relative to party direction,
  and places real F0114 material at the PC 3.4 item-696 C3014/C3031 anchors;
  unsupported back-cell projections and missing source graphics fail closed.

- DM1 F0128 now consumes F0125/F0126 D0L/D0R F0115 creature material from
  authentic G2033 rows 11/12 and each following F0113 teleporter field in the
  same scheduler callback stream. Negative G2028 continues to suppress side
  items/projectiles; no host placement or substitute bitmap was introduced.

- DM1 F0128 now consumes F0127's complete D0C `F0115_MAIN` transaction from
  its verified `C0x0021` callback step. Real PC 3.4 floor-item, projectile and
  restarted C15 explosion consumers all finish before F0113; the former direct
  item/projectile calls and source-invalid post-field explosion call are gone.

- DM1 F0128 now invokes the real PC 3.4 D1C Hall-of-Champions C346/C026
  mirror transaction from its owning F0107 scheduler callback. The separate
  post-F0107 mirror call was deleted, while the existing fail-closed C127,
  backing and portrait receipts remain the only material authority.

- DM1 F0128 F0104 door frames now rasterize in their own scheduler callback
  phase before optional F0110 and F0111. Centre and side F0111 helpers no
  longer duplicate frame pixels; open-door and D3L2/D3R2 frames use the same
  original GRAPHICS.DAT-backed plans.

- DM1 F0128 F0110 door buttons now have one callback owner at their exact
  source boundary between frame and F0111. The scheduler emits F0110 only for
  F0117 D3R and centre F0118/F0121/F0124; the direct D3R and centre replay was
  deleted. A real PC 3.4 HoC door proves F0108, DOORPASS1, F0110 and F0111
  callback receipts without modifying the dungeon or extracting its media.

- DM1 F0128's complete D3--D1 `F0104_WALL_MATERIAL` family now rasterizes
  through the verified per-square callback at the owning outer, side or centre
  square. The three later wall replay call sites were deleted; all pixels still
  come from the mounted PC 3.4 `GRAPHICS.DAT` wall consumers.

- DM1 F0128's D3--D1 foreground tail is now scheduler-callback owned. For
  each exact target square the verified plan dispatches F0104 pit/stairs,
  F0108 floor ornament, F0112 ceiling pit, F0115 `MAIN`/`DOORPASS2`, and
  F0113 field operations after that square's F0111 door boundary. The former
  hand-written per-square span loop was deleted, leaving one operation owner
  and preserving `DOORPASS1 -> F0111 -> DOORPASS2`. A new receipt is asserted
  by the authentic PC 3.4 HoC ZIP regression; the native ZIP CLI boot and the
  asset-free no-fallback scheduler gate also pass.

- DM1 F0128 now rasterizes the terminal F0125/F0126/F0127 D0
  F0104/F0112/F0113 primitives from the verified scheduler execute callback;
  the former per-square D0 replay owner was removed. F0127 remains split at
  its authentic boundary so D0C floor items/projectiles precede its F0113
  field overlay. A frame-local receipt counts callback-owned source steps, and
  the real in-memory PC 3.4 HoC regression proves that the mounted archive
  executes this path while retaining four-direction, F0115 and mirror/HUD
  behavior.

- DM1 F0128's complete pre-F0111 F0115 `DOORPASS1` family now rasterizes
  from the verified scheduler execute callback at each existing square-local
  door boundary. The hand-written span scan was deleted; the callback consumes
  the scheduler's exact square and cell-order word for center, side and D3
  outer lanes. A callback receipt and a real PC 3.4 ZIP dungeon-door probe
  prove that an authentic door produces exactly one callback-owned rear
  partition before its F0111 panel.

- DM1 PC 3.4 HoC launch-to-mirror production route is covered without a test
  teleport. The real archive supplies the collision graph and C127 owner; BFS
  derives a route from retail tuple `(map 0, 1,3,South)`, public M11 input
  replays it, then the test draws and clicks the published C026 rectangle and
  completes C040/C160 through the pointer owner. This proves the earlier
  zero-valued entrance summary fields are not a gameplay-path failure.

- DM1 FM Towns native title cadence now follows the source-owned EDM.EXP
  schedule: only the 18 zoom frames wait one 60 Hz VBlank, followed by the
  separate two-VBlank return guard. Cumulative 16/17 ms host delays produce
  exactly 300 ms for the zoom and 333 ms overall instead of the former 374 ms
  drift. `dm1_v1_fmtowns_title` and the authentic in-memory FM Towns ZIP
  CLI/menu/TMENU-to-EDM/CDDA/input test both pass.
- DM1 ReDMCSB `SPELFAIL.C:F0410` failures now publish through the real
  `TEXT.C:F0051/F0047` C015 message state instead of remaining host telemetry.
  The source fragments are appended separately, use C04 cyan, synchronize the
  70-tick expiry to the cast tick, and retain exact practice, meaningless-spell
  and empty-flask text. The focused text-state and authenticated M653 C015
  consumer gates pass. `MENU.C:F0381` now also owns the visible FLIP heads/
  tails result, including the source newline, bounded `@p` replacement, C04
  colour and 70-tick lifetime; malformed replacement tokens fail closed.
- Normal play now loads all five isolated game PO domains (`dm1`, `csb`, `dm2`,
  `nexus`, `theron`) in addition to the startup-menu domain, using the language
  selected in the launcher instead of incorrectly re-reading only the host AUTO
  locale. DM1 retail-derived object/action names, sensor/timeline messages and
  scroll text are resolved only at their final presentation boundary, leaving
  original data untouched and using the exact decoded source string as fallback.
  F0410 uses portable named fields so translations can reorder champion and
  skill names; a focused real-catalog gate verifies lookup, expansion and exact
  fallback, while the original English C015 source-lock remains green.
- DM1 C015 storage/wrapping now advances by Unicode codepoint rather than UTF-8
  byte, and its Original renderer keeps M653 for ASCII while drawing supported
  Latin-extended translated glyphs through the built-in Unicode table. Unknown
  codepoints produce one replacement glyph rather than corrupt M653 atlas reads.
- CSB's synthetic, unwired 33-key catalog—including the nonexistent `CSB PC
  3.4` save/edition label—was replaced by 220 unique C699/M564 msgids extracted
  in memory from the supplied original Amiga archive. The extraction tool
  records the admitted GRAPHICS/DUNGEON hashes, rejects media without both
  authenticated tables, emits valid POT, and never writes extracted game data.
  Exact matching DM1 translations seed CSB locale entries without cross-domain
  runtime fallback; every unmatched entry retains its source-text fallback.
- CSB FM Towns source-text extraction now follows the explicit CHTWE/CHTWJ
  launch selection and reads M564 item 694 plus executable-owned DYNA_BUTTONS
  directly from retained CD members. English and Japanese both produce
  `msgfmt`-valid UTF-8 POT output; F31J follows its source Shift-JIS NUL/byte-1
  object-name rule instead of treating Japanese high bytes as row delimiters.
- DM1 PC 3.4 inventory source-lock verification now reads the canonical
  `GRAPHICS.DAT` member directly from the original ZIP, with no extracted
  test copy. Mouth-consumable fixtures carry matching raw C08/C10 records and
  the chest/scroll fixture carries a byte-accurate raw C09/C10 chain, so the
  hardened runtime cannot silently fall back to decoded test structs. The
  focused pickup/inventory/eye/mouth/drop group passes 15/15, including the
  formerly skipped real-media F0731/F0734 material gate.
- Native M12/M11 launcher and boot-probe infrastructure is in production and
  accepts original data without runtime emulator dependencies.
- Real-media focused regressions cover DM1 PC 3.4, DM2 FM Towns, CSB Atari
  STX, Theron JP CUE startup, and Nexus title-resource intake.
- CI enforces media hygiene, native builds and deterministic checks on Linux,
  macOS and Windows.
- DM1/CSB F0128 D3L2/D3R2 door composition consumes the authenticated rear
  Thing pass before the F0676/F0677 door occluder and the front Thing pass
  afterward; focused DM1, CSB and live HoC render gates pass.
- CSB product support and documentation expose only the original Atari ST,
  Amiga and FM Towns editions. Retired PC-labelled probes, targets and
  documentation rows are removed; the complete CSB-labelled regression was
  green (155/155) before removal of the redundant negative PC test, and the
  resulting focused launcher/runtime suite is green (8/8).
- High-resolution nearest-neighbour RGBA expansion now uses exact quotient /
  remainder coordinate stepping instead of per-pixel integer division. The
  output mapping matched the former formula over 1,974,784 tested coordinates;
  a 320x200-to-3840x2160 arithmetic microbenchmark improved by 1.38x, while
  a per-frame 256-entry RGBA lookup table also removes repeated palette
  resolution from every expanded output pixel. The DM1/CSB filter, resolution
  selector and runtime-popup tests remain green.
- CSB FM Towns no longer carries SWITCHTW's C26 menu palette into Entrance.
  The native handoff locates and admits C28_ENTRANCE_CSB (G8174) inside each
  already hash-verified CHTWE/CHTWJ executable and presents those six-bit DAC
  values. The supplied ZIP proves the real offsets as `0x35898` (English) and
  `0x35a78` (Japanese); both archive tests and the English SWITCHTW-to-C004 M11
  route pass without extracting game files.
- CSB FM Towns now also releases temporary C28 after the Prison doors and
  selects the authentic C00_LIGHT0--C05_LIGHT5 dungeon palette. All six
  contiguous G8151--G8156 COLOR_DEF rows are admitted from the same verified
  CHTWE/CHTWJ executable; real offsets are `0x35494` (English) and `0x35674`
  (Japanese). Both full M11 language routes prove that the first live dungeon
  frame publishes a LIGHT palette rather than retaining C28.
# CSB Atari source text receipt

- 2026-10-10: The authentic DM2 Amiga return-to-menu regression now waits for
  the source-owned title and New Game path to report a loaded runtime before
  sending Back. The reusable `wait-game-runtime` script step checks the same
  boot-probe runtime receipt as CLI startup verification. Authentic DM2 Amiga
  passed with its verified 1x presentation geometry. Authentic DM1 Atari ST
  1.1 passed its original M12/Hall-of-Champions input route; Amiga 3.6 passed
  its authenticated F0441 entrance route. Both returned to the launcher and
  rescanned roots containing original DM1, CSB and DM2 archives. The headless
  real-media return matrix now covers DM1 DOS/Atari ST/Amiga/FM Towns, CSB
  Atari ST/Amiga/FM Towns, and DM2 DOS/Macintosh/Amiga/FM Towns.
- 2026-10-10: Release Actions serialize publication and check the one-release
  daily quota before building and immediately before publishing. Policy tests
  cover concurrent-run settings, same-tag retries, drafts, UTC-day boundaries,
  and explicit draft publication. The workflow cannot account for releases
  published outside the Actions workflow.

- Bound the supplied S21E STX directly to its authentic 563-item DMCSB1
  GRAPHICS.DAT and decoded the 1848-byte item-556 M564 stream in memory. All
  199 source object-name rows authenticate. F0913 now decodes the complete
  145,418-byte START.PAK body without over-reading fourteen words, while the
  44-row G0490 action table is uniquely admitted from GRAPHICS.DAT C560 item
  560 at offset 0x174 as required by STARTUP2 F0750. The resulting 221 unique
  player strings come only from the selected STX; no extracted game-data file
  or cross-platform name table is used.
  The live Atari boot/runtime now uses that native IMG/LZW M564/C560 path as
  well: BLOCK, FUSE and object names survive STX boot-to-runtime without the
  invalid PC record-694/699 decoder or compiled DM1 fallbacks.
  FM Towns English and Japanese likewise bind live M564 from retained packed
  CDATA/CJDATA GRAPHICS.DAT item 694 and G0490 from hash-admitted CHTWE/CHTWJ
  DYNA_BUTTONS at `0x29f50`/`0x2a0ec`. All 44 rows and N/X sentinels are
  validated before use, with the edition's English high-bit or Shift-JIS
  decoder and no loose-file, PC-record or cross-language fallback.
  Amiga A31M proves the corresponding big-endian DMCSB2 M564/C699 binding
  through the real ZIP-to-ADF M12/TITL/APPB/KAOS/M11 handoff. A31E/A35E,
  where G0490 is compiled rather than a GRAPHICS.DAT record, accept it only
  from the exact hash-verified APPB.FTL in the same admitted disk context.

- DM1 C080 leader-hand throws now preserve the original screen coordinates
  passed by CLIKVIEW.C F0377 into F0375. Viewport-origin subtraction remains
  confined to the later clickable-box loop, restoring the complete F0329 to
  F0328 throw route. F0190 death smoke also uses source-owned F0887/C15 in a
  loaded real dungeon and a bounded F0821/timeline fallback only in test/probe
  worlds with no source explosion table. The action/stamina matrix improved
  from 1280/64 to 1384/0. Its stale throw, G0243 smoke, F0381 lifetime and
  F0401 fear-delay oracles were corrected directly from source arithmetic.
  CLIMB DOWN now applies MOVESENS.C's rope stamina cost without generic pit
  damage. Projectile F0213 impacts now publish their authentic C25 lifecycle,
  including real C15 ownership where available; poison C25/C75 ordering and
  harm-non-material killed-all behavior are source-verified. Nine focused
  source/raw-data regressions pass.

- Added `verify_platform_status_matrix.py` and a CTest regression for the
  shared gap-review and platform-status formats. It requires the common
  missing-code/data/verification/closed classifications and priority section,
  then rejects missing game sections, malformed or duplicate platform rows,
  unknown status labels, and rows without both a current-scope statement and
  an explicit open boundary. This is a structural documentation guard only;
  it does not validate the claims or establish original-media, runtime, or
  visual parity.
- Reconciled the published completion roll-up with its existing target-level
  criterion scores: CSB V1 remains 43/100 and DM2 V1 remains 36/100, with no
  evidence-based score promotion. Family means and the total now derive from
  the same nine target scores; version-profile counts are not treated as
  independent parity evidence.
- Hardened the shared paired-capture diff writer: capture/region identifiers
  cannot contain path separators, generated mask filenames are index-unique,
  and resolved mask/report paths must remain inside the approved output
  directory. Negative tests cover traversal names and pre-existing symlinks.
- Versioned the paired-capture manifest contract to v2 and bound each state
  receipt to its exact capture ID and image SHA-256. The diff tool rejects
  reused state receipts for another checkpoint or frame; tests cover valid
  receipts and both mismatch cases across the shared five-game schema.
- Explicit game/platform pairs now check the static edition catalogue before
  scanning media and return an error when the requested platform has no
  launchable edition, both for direct launches and `--menu --game` selection.
  For example, `--game dm2 --platform atari` exits with status 2 and identifies
  Atari ST as unsupported. The focused unsupported-platform CLI test passes;
  this check validates game/platform compatibility, not the presence or
  integrity of installed media.
- The unsupported-platform CLI regression now exercises the shared guard for
  DM1/CSB/DM2: CSB+PC and DM1+Saturn are rejected, alongside DM2+Atari and the
  removed DM2 PC-9821 aliases, in both direct and `--menu` forms. The
  Xcode-built arm64 binary passed the expanded test before media scanning.
- The `--dm1-fmtowns-ja` and `--csb-fmtowns-ja` edition switches now reject a
  missing or mismatched game/platform pair during CLI validation rather than
  after Phase A begins. This preserves the `-1` internal platform sentinel as
  Auto for ordinary game launches. Focused edition-option and DM2 unsupported-
  platform CTests both pass.
- The authentic CSB-only M12 test now backs out of platform selection, returns
  to the game list, reselects CSB, and requires exactly one handoff to the
  original FM Towns English edition. The current-source run reached the
  authentic first runtime twice and confirmed the source archive hash was
  unchanged. This is SDL dummy input/runtime coverage, not native display or
  physical input parity.
- The DM1-only M12 menu regression now also backs out of the FM Towns platform
  picker and reselects DM1. The current Xcode arm64 binary passed both the
  default `.firestaff/data/dm1` startup and the Back/reselect route against the
  authentic FM Towns archive; each route checked that the original archive
  remained unchanged, and reselection produced exactly one game handoff. SDL
  dummy input does not verify native display or physical input.
- The `BUILD_TESTING=OFF` Xcode generator configuration now gives the bundled
  7z decoder the same supported feature subset as normal test builds. Previously
  the decoder's `Z7_NO_METHODS_FILTERS` definition was set only inside the test
  block, so an arm64 Xcode production build linked against missing Delta/branch
  conversion symbols. Xcode 27.1 now builds the Release `firestaff` target on
  arm64, and its version and early CLI argument checks pass. The target is a
  command-line executable, so code signing is not required for this compile.
- The CSB FM Towns utility disk option now validates explicit platform
  conflicts during CLI parsing for both argument orders. `--csb-utility-disk`
  still selects FM Towns when no platform is specified, and conflicting Atari
  ST or Amiga selections fail before media scanning. The focused
  `fmtowns_edition_option_validation` test covers both conflicts and orders.
- The CLI now rejects a missing `--boot-probe-expect-startup-animation` value
  when another option follows, instead of consuming that option as the
  animation expectation and continuing with an unintended launch. The CLI
  option-form regression covers this case.
- DM1 PC34 loose-media discovery now keeps `GRAPHICS.DAT` and its base
  `DUNGEON.DAT` within the same original `DATA` owner. It rejects a graphics
  orphan that would borrow a nested world's dungeon, and rejects a wrong or
  ambiguous standard world even when a renamed valid world is nearby. The
  authentic loose-media ownership regression and broader PC34 startup CLI
  test both pass against original data. This verifies startup ownership, not
  complete visual parity.
- 2026-10-30: Scripted CLI input and `--boot-probe` now accept separate
  `leftdown:x:y` / `leftup:x:y` tokens, alongside the existing right-button
  tokens, so a test can preserve a mouse-button hold across waits. The CLI help
  describes the syntax, and `m11_direct_launch_prepare_all_games` accepted the
  new token sequence. That broader test still had seven unrelated failures in
  this local data environment (DM1 FM Towns selection, Nexus title, launcher
  media selection, and Theron Japanese handoff); it reported 218 passed and 3
  skipped. This adds input-test capability only; it does not claim that any
  game's hold interaction is implemented or verified. A separate probe using
  the authentic CSB Atari ST 2.1 archive completed `enter`, a 20-frame hold,
  `leftdown:480:300`, another wait, and `leftup:480:300`; debug recorded both
  pointer events at source coordinates 160,100 and retained the real CSB
  runtime receipt. This verifies scripted pointer-event delivery only, not a
  specific wall interaction.

## 2026-12-22 — DM1 PC 3.4 candidate inventory body

ReDMCSB `PANEL.C F0355:2378-2384,2427-2434` clears save, rest and close
controls in C017 and draws candidate slots before `CHAMDRAW.C F0292` draws
the portrait, statistics and C040. Firestaff now keeps that draw order. A
fresh local original-media capture visibly includes the candidate body and
C040, and the three cleared controls match the available held-button DOS
frame at all 451 pixels. The focused authentic mirror equipment and HoC
viewport CTests pass. The original C040 frame remains uncaptured, so this
does not establish complete panel pixel parity. The authentic PC34 native
CLI boot regression also passed its candidate presentation and click routes
(1,668.48 seconds locally).

A later local DOS capture produced a distinct original C040 frame followed by
resurrection and inventory frames. The original status portrait belongs at
the top of the selected champion box (`PANEL.C F0354`); Firestaff's saved
portrait now draws there instead of in the inventory viewport. The top status
portrait region matches the original at all 928 RGB pixels. The candidate
name also moves four rows upward to the original C553 glyph position. Local
build and focused authentic PC34 mirror equipment and HoC viewport CTests
pass. Remaining C040 panel differences are tracked in `TODO-dm1.md`.

The PC34 inventory name and status values use bottom-aligned text positions
in ReDMCSB `CHAMDRAW.C F0292/F0289/F0290` and `PANEL.C F0355`. Firestaff's
top-aligned glyph helper now subtracts four rows for the health, stamina,
mana and load lines. A new local C040 capture matches the original name,
lower status text, portrait and C040 panel pixel for pixel. The complete
320x200 frame still differs at 412 pixels. The local `firestaff` target
builds and both focused authentic PC34 mirror equipment and HoC viewport
CTests pass.

ReDMCSB `CHAMDRAW.C F0292:771-812` clears the selected C151 status box
before drawing its saved portrait. Firestaff now clears the portrait's
non-bar portion with C12 at that point in the top-row composition. The
new original-media C040 comparison matches the entire top row at all
10,560 RGB pixels; the complete 320x200 frame differs at 291 pixels. The
local build and focused authentic PC34 mirror equipment and HoC viewport
CTests pass. Remaining inventory-slot and right-side HUD pixels are open.

PC34 C093 places the empty-hand C201 action icon at screen y=96. Moving
that bitmap down one row matches the original action region exactly. The
imported champion name is space padded; trimming it for F0393's spell-tab
print removes 15 spurious cyan pixels. `PANEL.C F0355` clears C568 when
the separate DOS `-M` show-music-state option is absent; the default
Firestaff PC34 inventory now clears that zone regardless of audio playback.
A source-slot-indexed `CHAMDRAW.C F0291` empty-slot overlay closes 209 of
the remaining 210 pixel differences. Keeping C017's embedded eye until the
source eye-release event closes the final pixel. The same-phase original
DOS and Firestaff C040 frames now match at all 64,000 RGB pixels for this
one candidate, pose and frame. The local build and focused authentic PC34
mirror equipment and HoC viewport CTests pass. Other candidate states and
animation frames remain unverified.

ReDMCSB `REVIVE.C F0282:847-875` prints a linefeed, candidate name and
resurrection suffix through the source `TEXT.C F0047` message area in the
champion's `G0046` color. PC34 now follows that path. `CHAMDRAW.C F0291`
expands C211/C212 by one pixel before drawing the 18x18 hand frames and
places each 16x16 icon at the unexpanded zone origin. The same-phase DOS
and Firestaff post-resurrection frames now match at all 64,000 RGB pixels
for this CHANI pose. The local build, two focused top-row tests and two
authentic PC34 mirror tests pass. Other champions and later states remain
unverified.

The next original DOS frame opens CHANI's food/water panel. Its C103/C104
bars begin at viewport (113,69) and (113,92), with a six-pixel fill.
Correcting Firestaff's narrower, displaced zones
reduces the full-frame difference from 1,284 to 114 RGB pixels. A temporary
local trace confirmed Firestaff's staged values at tick 29 are food 1684 and
water 1534, both within `REVIVE.C F0280`'s 1500–1755 range; the trace was
removed. The local build and focused food/water panel CTest pass. The
remaining bar lengths and status pixels require a matched RNG/state capture.

`PANEL.C F0355` initially retains C017's embedded eye; `F0352/F0353`
substitute C203/C202 only after an eye press or release. The PC34 inventory
now preserves that initial pixel and records the release blit separately.
The CHANI portrait-click frame difference falls from 114 to 113/64,000 RGB
pixels. The local build, focused eye material/route checks and original-media
capture pass. Other eye sequences still need matched original frames.

The recovered original I34E layout-696 records C103/C104 both have parent
C102, a type-9 95x6 zone. Replacing the earlier screenshot-inferred
100-pixel width with this authenticated width reduces the current CHANI
portrait-click comparison from 113 to 101/64,000 different RGB pixels.
The local build and focused food/water contract test pass. The original
RNG draw and small status differences remain unmatched.

ReDMCSB `PANEL.C F0344` truncates `(amount+1024)*10000/3072` before
`COORD.C F0637` scales C102's width. Firestaff now keeps that two-step
integer rounding; direct multiplication was one pixel too wide at 15
values across the normal bar range for C102's 95-pixel width. The source
boundary at food 1660 now yields 82 pixels. The focused needs source-lock
and basic needs CTests pass. CHANI's traced 1684/1534 values fall outside
those 15 boundaries, so the 101-pixel portrait comparison is unchanged.

## 2026-12-22 — DM1 PC 3.4 inventory name colors

ReDMCSB `CHAMDRAW.C F0292:847-850` selects yellow for the leader's
inventory name and title, gold for other champions. The normal Firestaff
inventory overlay now uses those indices instead of silver. The local
`firestaff` target builds, and the authentic PC34 mirror equipment and HoC
viewport CTests pass. Those tests do not establish pixel parity for the
candidate C040 panel or all inventory frames.

## 2026-12-19 — archive receipts and scanner test linkage

Standalone scanner tests now link the Theron CloneCD dependency. The DM2
DOS archive publisher checks both canonical member hashes before publishing
their paths, preserving scanned receipts for renamed or incomplete archives.
The focused ZIP tests and an authentic DOS archive scan passed.
