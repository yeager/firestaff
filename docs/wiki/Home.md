# Firestaff Wiki

> **Status reviewed 2026-12-01.** Firestaff has five active game targets.
> Each game's verified routes and open parity boundaries are listed in the
> [current platform status](../PLATFORM_STATUS.md). Theron's Quest runs in
> Firestaff's native C/SDL runtime: authentic JP fresh start and US Continue
> routes reach loaded dungeons, while full gameplay and visual parity remain
> open. An authentic JP state-only pointer trace branches around `$D588` and
> does not establish world-click semantics. Emulator traces are reference
> evidence, not Firestaff runtime support.
> A source-bound comparison maps all four US Akutuba arrays into an authentic
> standard-PCE save state's selected CD-RAM page, but does not identify the
> active map. The latest authentic JP cold input replay still stops in the
> System Card route before `$E11D`; its guest-read and rank-capture gates remain
> open. US/JP static skill-rank candidates and their bounded trace tool are
> documented, but no gameplay capture has reached a rank window.
> See [Project status](https://github.com/yeager/firestaff/blob/main/docs/PROJECT_STATUS.md),
> [preservation status](../PRESERVATION_STATUS_2026-08-11.md) and the
> [documentation index](../DOCUMENTATION_INDEX.md) for the canonical matrix.

**Latest System Card decision capture (2026-12-01):** schema v3 removes the hot `$E900/$E9C5` status-poll PCs from the decision sidecar, leaving those to the independent status trace. The authentic JP cold run completed 3,893 decision rows across 16 PCs without truncation and observed `$E206` once, but no `$E209` or `$E11D`. A targeted authentic instruction follow traced `$E206` → `$2B26` → `$E009` → `$EC05`; its 2,009 observed service-code bytes match a unique JP Track 02 source window; all 74 comparison iterations take the equal branch before the loop exits, and `$E209` remains absent. The capture package remains rejected: `$E11D` was absent and frame-2,880 lacked a matching guest controller read. Static disassembly identifies a 74-byte compare via `$3020` and `$DFB6`. A corrected authentic trace verified all 74 equal operand pairs and uniquely matched the `PC Engine CD-ROM SYSTEM` / Hudson-NEC identification string at raw Track 02 offset `0x81360`; the first, wrong-MPR attempt remains invalid. The full capture still lacks `$E11D` and a frame-2,880 guest input read, so this does not establish game launch or gameplay. See the [v3 cold-capture report](../source-lock/theron-disassembly/theron-jp-syscard-decision-v3-cold-capture-20261201.md).

> The latest Theron trace-tool change adds source-checked System Card return
> branches through `$E209`; focused checks passed, but no authentic capture
> has exercised the new schema. The cold game handoff and full gameplay remain
> unverified. See the [capture-readiness report](../theron/THERON_CAPTURE_READINESS.md).

Firestaff reimplements five classic Dungeon Master game engines with
source-locked, native original-data routes. Each platform remains separately
scoped: a verified parser or startup route is not described as visual or full
campaign parity until that platform has the required original runtime evidence.
It is a pure C application targeting macOS, Linux, Windows, iOS (AltStore
Classic sideload), and Android, rendering via SDL3.

## Reading status correctly

The project uses deliberately narrow status labels. **Playable** requires an
end-to-end original-data route; **verified route** proves a bounded real-media
route; **data path** proves admission or decoding only. Neither a parser, a
source-locked unit test nor a startup screenshot establishes complete visual,
audio, input, save or campaign parity. The canonical matrix is
[Platform status](../PLATFORM_STATUS.md).

Firestaff uses only the original game media selected by the player at runtime.
It does not bundle or require a BIOS, firmware, System Card, external emulator
or data from another edition. Game containers stay intact and are read in
memory; private research artefacts are not part of the repository or wiki.

## Supported Games

| Game | Platform | Reference Source | Wiki Pages |
|------|----------|-----------------|------------|
| [Dungeon Master (DM1)](DM1-Technical-Reference) | PC DOS 3.4, Atari ST, Amiga and FM Towns data paths | ReDMCSB | [Technical Reference](DM1-Technical-Reference), [PC34 Internals](DM1-PC34-Internals), [FM Towns guide](DM1-FMTowns-Guide), [RE Documentation](DM1-Reverse-Engineering) |
| [Chaos Strikes Back (CSB)](CSB-Technical-Reference) | Bounded native Atari ST, Amiga and FM Towns routes; Amiga F0107 uses source MEDIA720 scales and authentic C696 anchors. Matched-frame, palette/light, inscription and trapdoor parity remain open; native intro timing/audio is unverified. No original DOS/PC route. | ReDMCSB and CSBWin | [Technical Reference](CSB-Technical-Reference), [FM Towns guide](CSB-FMTowns-Guide), [DSA and Save Internals](CSB-DSA-and-Save-Internals), [RE Documentation](CSB-Reverse-Engineering) |
| [Dungeon Master II (DM2)](DM2-Technical-Reference) | Bounded DOS, Amiga (including native CHARSHEET), FM Towns and Macintosh real-media routes | skproject, DMWeb and disassembly | [Technical Reference](DM2-Technical-Reference), [FM Towns guide](DM2-FMTowns-Guide), [GDAT Internals](DM2-GDAT-Internals), [RE Documentation](DM2-Reverse-Engineering) |
| [Theron's Quest](Therons-Quest-Technical-Reference) | PC Engine CD | PC Engine disassembly and CD analysis | [Technical Reference](Therons-Quest-Technical-Reference), [Track 02 Internals](Therons-Quest-Track02-Internals), [RE Documentation](Therons-Quest-Reverse-Engineering) |
| [DM Nexus](Nexus-Technical-Reference) | Sega Saturn | Saturn SH-2 disassembly and retail media analysis | [Technical Reference](Nexus-Technical-Reference), [DGN/PRS3 Internals](Nexus-DGN-and-PRS3-Internals), [SAL/MAP Internals](Nexus-SAL-MAP-Internals), [RE Documentation](Nexus-Reverse-Engineering) |

## Platform Guides

- [macOS](Platform-macOS) — DMG/ZIP install, Homebrew build, Gatekeeper notes
- [Windows](Platform-Windows) — installer/portable ZIP, MSYS2 build
- [Linux](Platform-Linux) — deb/rpm, Steam Deck (pacman/AppImage), build from source
- [iOS](Platform-iOS) — AltStore Classic sideloading, SideStore, game data via Files app
- [Android](Platform-Android) — APK sideloading, game data transfer

## By audience

- **Players:** start with the repository [README](../../README.md),
  [game-data setup](../DATA_SETUP.md) and [project status](../PROJECT_STATUS.md).
- **Developers:** read [architecture](Architecture-Overview),
  [building and installing](Building-and-Installing), the active per-game
  TODO files, completed per-game DONE ledgers and
  [missing functions by game](../MISSING_FUNCTIONS_BY_GAME.md).
- **Reverse-engineering researchers:** use the [reverse-engineering index](Reverse-Engineering-Index),
  source-lock pages and [parity evidence](Parity-Evidence).
- **Preservation researchers:** start with [preservation and provenance](Preservation),
  [verified hashes](../VERIFIED_HASHES.md) and [game-data setup](../DATA_SETUP.md).

## Reverse Engineering

- [Reverse Engineering Index](Reverse-Engineering-Index) — overview of all RE documentation, cross-game formats, parity evidence
- [DM1 RE](DM1-Reverse-Engineering) — 1388 F-numbered functions, DUNGEON.DAT format, creature types, ReDMCSB file map
- [CSB RE](CSB-Reverse-Engineering) — IMG1 graphics format, DSA scripting system, 357 CSB modules
- [DM2 RE](DM2-Reverse-Engineering) — 56 skproject files, GDAT format, symbol audit, hex-offset modules
- [Theron RE](Therons-Quest-Reverse-Engineering) — PC Engine CD layout, Track 02 format, champion/item system
- [Nexus RE](Nexus-Reverse-Engineering) — Saturn disc structure, DGN geometry, BPK/PRS3 archive, MNS materials

## Project Pages

- [Building and Installing](Building-and-Installing) — build from source, install release packages, sideload on iOS/Android
- [Architecture Overview](Architecture-Overview) — layer model, module layout, data ownership
- [Release Process](Release-Process) — versioning, CI/CD, release artifacts
- [Parity Evidence](Parity-Evidence) — how source-lock documents work
- [Preservation](Preservation) — provenance, evidence levels, captures and data boundaries
- [Game Data](Game-Data) — what original data files are needed and where to place them
- [Game-data Formats](Game-Data-Formats) — verified containers, records and save boundaries
- [Native Platform Verification](Native-Platform-Verification) — actual CLI/start-menu evidence by original platform
- [Tsugaru Development and Capture Reference](Tsugaru-Development-Capture-Reference) — FM Towns emulator architecture, reproducible original captures and strict runtime boundary
- [Documentation Index](../DOCUMENTATION_INDEX) — complete cross-game status and page map

## Documentation policy

[Documentation Index](../DOCUMENTATION_INDEX#documentation-roles) explains
which pages are current status, technical evidence or historical context. Use
that order when an older plan or release note conflicts with this wiki.

## Quick Links

- [GitHub Repository](https://github.com/yeager/firestaff)
- [Releases](https://github.com/yeager/firestaff/releases)
- [Issue Tracker](https://github.com/yeager/firestaff/issues)
