# Firestaff project guide

Reference navigation, not mandatory reading for every edit. Descriptive
snapshots may be outdated; current code and verification evidence take precedence.

Contributor requirements and verification/publication policy live in
[AGENTS.md](../AGENTS.md). See also [archived project notes](PROJECT_NOTES_HISTORICAL.md).

## Architecture

### Layer Model

```
M12 — Modern launcher UI (1920×1080 HD canvas)
  ↓ launch
M11 — Game engine: rendering, input, game view, game loop
  ↓ delegates to
M10 — Data layer: dungeon, graphics, memory, tick orchestrator
  ↓ reads
Original game files (GRAPHICS.DAT, DUNGEON.DAT, etc.)
```

### Source Directories

| Directory | Purpose |
|-----------|---------|
| `src/engine/` | Main loop, game view, render pipeline, SDL integration |
| `src/ui/` | M12 launcher: menu logic, hit-testing, modern HD rendering |
| `src/memory/` | M10 data layer: dungeon, movement, combat, sensors, timeline, savegame |
| `src/shared/` | Cross-game: asset loading, palette, VGA compat, config, touch zones |
| `src/frontend/` | Title screens, entrance sequences, V1 chrome rendering |
| `src/dm1/` | DM1-specific: spell casting, skill/XP, collision, viewport, movement pipeline |
| `src/dm1v2/` | DM1 V2 graphics mode (filtered, upscaled, modern) |
| `src/csb/` | Chaos Strikes Back: game state, dungeon loader, chaos magic |
| `src/dm2/` | DM2 Skullkeep: game state, dungeon loader |
| `src/nexus/` | DM Nexus (Saturn): DGN level format, DMDF parser |
| `src/theron/` | Theron's Quest: profile, data, rendering, mechanics, progression |
| `src/test/` | Test utilities |
| `include/` | Public headers |
| `tests/` | Test sources |
| `probes/` | Headless verification probes (Phase A = CI, others = local) |
| `verification-screens/` | Local, ignored verification output; it may contain copyrighted game imagery and must never be committed |
| `docs/images/readme/` | The README's Original and Modern comparison pictures. The project owner approved these on 2027-01-01 as the one place for captures with original artwork. Real Firestaff captures only, no Theron's Quest pictures before its [promotion gate](../parity-evidence/theron_v1_runtime_screenshot_promotion_gate.md) allows them |
| `docs/compare/` | Public comparison documentation only; it must not contain game captures or extracted game assets |

### Key Files

| File | What It Does |
|------|-------------|
| `src/engine/m11_game_view.c` | Game view: rendering, input dispatch, HUD, dialog overlays |
| `src/engine/main_loop_m11.c` | SDL event loop, menu↔game transitions, mouse mapping |
| `src/engine/firestaff_game_loop.c` | Asset loading, game tick, V1 command processing |
| `src/ui/menu_startup_m12.c` | Launcher state machine: navigation, game options, launch logic |
| `src/ui/menu_startup_render_modern_m12.c` | Launcher HD renderer (1920×1080 canvas) |
| `src/ui/menu_text_m12.c` | Launcher text with the embedded typefaces in `assets/fonts/`; system fonts for Chinese, Japanese and Korean |
| `src/ui/menu_hit_m12.c` | Launcher mouse hit-testing |
| `src/shared/asset_status_m12.c` | Game version catalog and recursive hash-verified game-data scanner |
| `src/shared/changelog_m12.c` | Version string and changelog text |
| `src/engine/firestaff_accessibility.c` | Accessibility manifest (JSON, atomic writes) |
| `TODO.md` | Open work and remaining verification gaps |
| `DONE.md` | Verified completed work |

### Graphics Modes (V1/V2)

| Mode | Resolution | Description |
|------|-----------|-------------|
| V1 Original | Native game framebuffer | Original game assets and source rendering |
| V2.0 Filtered | Game-specific | Filter path; effects vary by game and are not uniformly connected |
| V2.1 Upscaled | Game-specific | Current shared M11 path uses 2× EPX presentation; this is not the planned 10× AI upscale |
| V2.2 Modern | Game-specific | Only admitted when a game's real-material gate and renderer support it; several routes fall back to V2.1 |

These names describe requested presentation tiers, not guaranteed visual
differences across games. In particular, DM2 currently resolves a V2.2 request
to V2.1, while DM1 and CSB require their respective finished real-material
gates before V2.2 is admitted. Check the runtime receipt for the resolved mode;
do not infer that a requested mode was activated from the CLI argument alone.

### Asset Discovery and Launch Gating

Firestaff finds game files by **hash**, not filename or path. The configured data root is searched recursively, so users may keep their own folder layout.

ZIP archives and ISO/BIN disc images are valid game-data containers. The scanner hashes entries/files inside those containers and reports matches as virtual paths such as `archive.zip::GRAPHICS.DAT` or `disc.iso::DUNGEON.DAT`. ZIP support covers stored entries everywhere and deflated entries when zlib is available at build time. ISO/BIN support is intended for ISO 9660 data images, especially DM2 disc images and the existing Saturn/Nexus path. Archive-backed required files are read directly from their original container into bounded process memory; Firestaff must not extract or cache game data on disk before launch.

Default data directory: `~/.firestaff/data/`
Suggested subdirectories: `dm1/`, `csb/`, `dm2/`, `nexus/`, `theron/`, `dm1-multilingual/`

The data root must be configurable from the start menu. The CLI also supports:

```bash
firestaff --scan-data
firestaff --scan-game-data
firestaff --data-dir ~/Games/FirestaffData --scan-data
```

The start menu automatically scans game data, shows availability for each game, and displays an OK popup when no game data is found or when a selected game is missing required files.

Required game data must block launch:

- DM1/CSB/DM2 require their required GRAPHICS and DUNGEON hashes.
- Nexus/Theron require their primary hash markers.
- Optional title, intro, FTL logo, and other non-essential extras may be skipped when absent.

### Supported Game Versions (hash-verified)

**DM1:** PC DOS 3.4 English and Multilanguage; Atari ST, Amiga, FM Towns,
and Apple IIGS runtime lanes. Verified media/version identities and the limits
of each bounded route are listed in `docs/PLATFORM_STATUS.md`.
**CSB:** Atari ST 2.0/2.1, Amiga 3.1/3.5, FM Towns English/Japanese. CSBWin/ReDMCSB are reference lineages, not Windows/DOS game editions.
**DM2:** DOS English/French, Amiga, FM Towns, and Macintosh large-retail
runtime routes. See `docs/PLATFORM_STATUS.md` for each route's verified scope
and remaining boundary; Macintosh localized editions and Japanese PC-98 media
remain preservation-only or unsupported, respectively.
**Nexus:** Saturn DMDF/DGN format (138 files)
**Theron:** PC Engine CD JP/US Track 02 provenance

## Build

```bash
TMPDIR=/dev/shm cmake -S . -B .codex-scratch/build -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=OFF
TMPDIR=/dev/shm cmake --build .codex-scratch/build --target firestaff -j1
./.codex-scratch/build/firestaff --scan-data
```

This is the quick application build. The default CTest inventory defines
thousands of standalone executables and can make an unqualified
`cmake --build` compile much more than the application. For tests, configure
a separate build with `-DBUILD_TESTING=ON`, build the specific test targets
you need, then run their CTest names with `ctest -R '<test-name>'`.

Requires SDL3. On macOS: `brew install sdl3`


## Historical statistics (not current metrics)

- **300+ source files**, **245K+ lines of C**
- **365+ headers**, **149+ tests**, **80+ probes**
- CI covers M10 verify, warnings, CMake builds, Phase A, audio probe, and determinism
- **Localization:** the current tree ships 20 languages in total: 19 localized
  catalogs plus English for the launcher, shared UI, all five game domains and
  Studio. The language table in `po/README.md` is generated from the live
  templates and catalogs; it distinguishes complete catalog coverage from
  language-specific wording. Use it and `po/validate_po_layout.sh` rather than
  this historical snapshot for exact coverage and validation status.
- **5 games:** DM1, CSB, DM2, DM Nexus, Theron's Quest

These counts and localization claims are historical, unverified snapshots.
Use the current tree, CMake test registration and po/README.md instead.

## Gameplay references

- [MoCAGH FTL collection](https://mocagh.org/loadpage.php?getcompany=ftl):
  edition-specific packaging, manuals and hint-book listings across the series.
- [Dungeon Master Adventurer's Handbook, first-release scan](https://mocagh.org/ftl/dm-hintbook1-alt.pdf):
  printed page10 covers combat/door/rest tactics; pages16-17 cover Level3 and
  its map (PDF pages12,18-19). Check the printed level numbering and map
  alignment against the engine's map index before using a route.
- [Ian Clark's Dungeon Master walkthrough](http://dmweb.free.fr/games/dungeon-master/solutions/walkthrough-ian-clark/):
  its introduction specifies PC Dungeon Master. Use the Level3 room/key
  sequence and later-level routes as gameplay references.

Keep edition-specific combat and timer assertions tied to ReDMCSB source
and original-media runtime evidence. Keep downloaded scans and rendered maps
in ignored local reference storage; repository documentation links to sources.
