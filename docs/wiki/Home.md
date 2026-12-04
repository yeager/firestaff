**Theron JP directional state-only trace (2026-12-04):** three UP and three
DOWN-control replays verified scripted polls at `$44C1`; only UP runs followed
the observed `$D334`/`$D534` route and recorded `$C8` stores. This repeatable
association does not prove input causality, `$C8` meaning, visible movement,
cold handoff, or native parity. See the [trace report](../source-lock/theron-disassembly/theron-jp-d334-c8-direction-state-only-20261204.md).

**Theron JP pose-candidate trace tooling (2026-12-04):** movement-context V5
adds bounded physical-PC/MPR, register, instruction-window and raw stack-byte
contexts at ten candidate reader/callee sites. The instrumented source compiled
on TRV2, but no capture has used the new rows; loaded-copy identity and field
semantics remain open. See the [observer contract](../source-lock/theron-disassembly/theron-jp-pose-candidate-instruction-context-tool-20261204.md)
and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

**Theron JP `$4FA7` static candidate audit (2026-12-04):** an authenticated
`$50D2` reader window gives six conditional same-page `$4FA7` candidates.
Repeated source bytes do not identify the loaded runtime copy or helper-field
semantics. See the [audit](../source-lock/theron-disassembly/theron-jp-4fa7-same-page-source-candidate-20261204.md)
and [verifier](../../scripts/verify_theron_jp_4fa7_same_page_candidate.py).

**Theron source-analysis capture (2026-12-03):** cold run 20 repeats the
authentic LBA 3740 to `$1F1809–$1F1810` copy join. Disassembly identifies the
copied instructions as TAI; run 20's TII-only observer does not determine
whether they executed. The general TII candidate stream hit its cap. The run
package was rejected because its reduced consumer
quota omitted the `$20C9` read required by the D365 verifier. This does not
establish gameplay or parity. See the [run 20 report](../source-lock/theron-disassembly/theron-jp-ram-code-tii-window-run20-20261203.md)
and [capture observer](../../scripts/instrument_mednafen_theron_pce_fast_tii_source_window.py).

**Theron experimental run 16 (2026-12-03):** the retry with the corrected
physical `$1F00C9` writer filter was stopped by the 1 GiB capture-output
watchdog at 1,075,913,524 bytes. Two writes were retained; the `$D365` follow
trace stayed header-only, and verification did not complete. This partial
capture does not change run 14's bounded evidence or the open parity status.
See the [run 16 report](../source-lock/theron-disassembly/theron-jp-d365-writer-cold-run16-20261203.md).

**Theron D534 trace update (2026-12-03):** authentic JP cold UP run 8 joined the `$D534 STA $C8` fetch (A=`$FF`), direct BaseRAM receipt for `$1F00C8`, and expected `$D536` fetch in one event sequence. The V5 trace confirms the `$D52C BNE $D534` route. The capture lacks BIOS `$E11D`, CD IRQ, complete dynamic CD-to-RAM receipts, and an accepted transition; source audit found that the consumer trace missed direct zero-page reads; a later opcode audit identified the separate SET `$F4` read, now covered by the capture-only observer. Run 12 exposed the 1,048,576-read ceiling before its retained `$D534` writes. Run 13 ended before its writes. Run 14 used the rebuilt SET `$F4` observer for a 600-second authentic capture; its exact `$1F00C8` filter retained only the initial read, stayed untruncated, and recorded no later read through the final `$D534` write at event 4,539,519. The broad consumer stream separately truncated at unrelated offset `$0241`. This is bounded evidence for this route only. See the [run 14 report](../source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run14-20261203.md), [run 13 report](../source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run13-20261203.md), and [run 12 report](../source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run12-20261203.md). The run does not establish input causality, gameplay meaning, loaded-source identity, or native parity. See the [direct-page observer note](../source-lock/theron-pce-fast-direct-page-consumer-read-20261203.md), [run 8 report](../source-lock/theron-disassembly/theron-jp-d334-cold-up-run8-20261203.md), [capture readiness](../theron/THERON_CAPTURE_READINESS.md), and [platform status](../PLATFORM_STATUS.md).

**Theron item-use boundary (2026-12-02):** normal in-dungeon `USE_ITEM`
dispatch reaches the Theron facing-cell door attempt; original T900 item
effects and retail door actuation remain unbound. See the [source-locked
routing report](../source-lock/theron-native-use-item-routing-boundary-20261202.md).

> **Status reviewed 2026-12-04.** Firestaff has five active game targets.
> Each game's verified routes and open parity boundaries are listed in the
> [current platform status](../PLATFORM_STATUS.md). Theron's Quest runs in
> Firestaff's native C/SDL runtime: JP startup/data-loading and selected input
> routes are bounded, and authentic US Continue reaches a loaded dungeon.
> JP fresh-start admission remains gated on a source-bound retail start pose;
> full gameplay and visual parity also remain
> open. The latest authentic JP operand recapture uses the corrected v2
> pointer observer: three verifier loops passed for 1,237 `$E1C2` comparisons
> and 74 `$E1E8` pointer reads. Its full wrapper rejected the package after
> only 8 of 11 inputs; `$E11D`, CD IRQ, game dispatch and loader TII were
> absent, so the run does not establish a handoff. The preceding callback
> branch capture passed scoped source joins but likewise ended at System Card
> polls. These are BIOS reference results only. Emulator traces are reference
> evidence, not Firestaff runtime support.
> A source-bound comparison maps all four US Akutuba arrays into an authentic
> standard-PCE save state's selected CD-RAM page, but does not identify the
> active map. The latest authentic JP cold reference replay stops in the
> System Card route before `$E11D`; the game-owned input and rank-capture gates
> remain open. Three JP save-state autoload loops (2026-12-03) observed active
> mapped Theron/Stage-2 selector execution and controller polling, but zero
> complete skill-rank windows and no same-run Track 02 source-occurrence bind.
> The next state-only probe is the in-game status/skill display. Authentic JP
> D334 run 8 verifies the bounded route through `$D536`; run 14's exact-range
> `$1F00C8` sidecar records no post-store read through that route's final
> `$D534` write. The separate frame-3800 run 11 repeats the reference display
> and extends main-RAM consumer sampling, but does not bind `$C9` to a unique
> loaded source copy or gameplay meaning. No BIOS `$E11D` handoff, CD IRQ, or
> gameplay parity is established. See the [run 8 report](../source-lock/theron-disassembly/theron-jp-d334-cold-up-run8-20261203.md),
> [run 14 report](../source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run14-20261203.md),
> and [frame run 11 report](../source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-consumer-run11-20261203.md).
> See [Project status](https://github.com/yeager/firestaff/blob/main/docs/PROJECT_STATUS.md),
> [preservation status](../PRESERVATION_STATUS_2026-08-11.md) and the
> [documentation index](../DOCUMENTATION_INDEX.md) for the canonical matrix.

**Theron reference update (2026-12-02):** the standard cold-capture wrapper now exposes the bounded `$E206 → $EC05` System Card return-follow trace as an opt-in route. Its retained authentic v2 sidecar was reverified in three TRV2 loops and joins 45 source-mapped rows through `$EC05 → $2CCA → $2CD1 → $4000` to a same-run bootstrap receipt. It still lacks `$E209`, BIOS `$E11D` and complete guest controller-read evidence. This updates capture tooling only; the handoff and gameplay remain unverified. See [capture readiness](../theron/THERON_CAPTURE_READINESS.md), the [Theron TODO](../../TODO-theron.md#2026-12-02--expose-the-bounded-system-card-return-follow-trace), and [v6 capture report](../source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md).

**Theron callback branch capture (2026-12-02):** the source-joined branch sidecar passed with 1,314 rows and observed `$E166 → $E168`, `$E16B → $E16D`, and `$E166 → $E176`. Scoped decision (2,625), branch-successor (1,314), return-follow (45), bootstrap, status, callback-state, and I/O/RAM checks passed individually after a stale verifier copy was corrected; the full wrapper was not rerun. Exclude the 74 historical `$E1E8` operand rows because `B2 EC` is `LDA ($EC)`, without Y indexing. Only 1,237 `$E1C2` compare joins retain scoped evidence. The v2 observer/verifier use the pointer address; CI passed for the corrected implementation at its code-tested revision; an authentic v2 capture now verifies 1,237 compare joins and 74 pointer reads in three loops. The full wrapper rejected that run after only 8 of 11 inputs, and game handoff remains open. All 11 inputs ended at System Card polls; none reached a non-System-Card poll. `$E209`/`$E11D` and a game-owned poll remain unobserved, so handoff/gameplay is not established. See the [trace contract](../source-lock/theron-syscard-branch-successor-trace-tool-20261202.md), [run 2 operand report](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md), and [capture readiness](../theron/THERON_CAPTURE_READINESS.md). The [authentic v2 operand recapture](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-v2-capture-20261202.md) passes three scoped verifier loops; the complete package remains rejected after 8/11 inputs.

**Theron map-reader state-only follow-up (r20, 2026-12-02):** both scripted
inputs passed. The observer joined 90 scratch reads to their latest preceding
writes, and three analyzer invocations produced identical output. The full
package was rejected without indexed `$40E1`; these joins do not establish
active-map, pose, movement, or rendering semantics. See the [r20 report](../source-lock/theron-disassembly/theron-jp-map-reader-caller-scratch-observer-20261202.md)
and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

**Theron JP Map 3 raw decoder (2026-12-02):** the native source layer now
exposes the bounded `$AE66` table lookup as three opaque bytes. Real-media
checks cover both observed X inputs, index `$1F`, and outputs `$3C/$63/$18`.
The values are not used by gameplay or rendering, and active-map/pose
semantics remain open. See the [source-correlation report](../source-lock/theron-disassembly/theron-jp-ae66-map3-lookup-correlation-20261202.md)
and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

> Historical `$E1C2`/`$E1E8` traces have an evidence defect: run 1's pre-load A comparison was invalid, and the later observer added Y indexing although opcode `B2 EC` is `LDA ($EC)`. Run 2's 74 scan rows remain invalid; `$E1C2` compare joins retain scoped evidence. The v2 observer/verifier now use the pointer address, CI passed for the corrected implementation at its code-tested revision; an authentic v2 capture now verifies 1,237 compare joins and 74 pointer reads in three loops. The full wrapper rejected that run after only 8 of 11 inputs, and game handoff remains open. Run 7 is a rejected handoff-oriented capture with accepted partial evidence. See the [run 1 rejection report](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run1-rejected-20261202.md), [trace contract](../source-lock/theron-syscard-branch-successor-trace-tool-20261202.md#optional-exchange-operand-observer), and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).
>
> The v3 decision trace completed uncapped at 3,893 rows; the v6 capture's
> separate decision sidecar had 3,955 rows. The return-follow capture joined
> `$EC05 → $2CCA → $2CD1 → $4000`, but `$E209`, `$E11D`, and the frame-2,880
> guest input read remain absent. Lazy N/Z flags mean P does not establish
> BNE outcomes at `$E1C4/$E1EA`; the earlier v1 successor sidecar captured its
> original branch scope, and the callback extension later observed 1,314
> source-joined branches. The scoped validators now pass after correcting a
> stale copied decision verifier; the full wrapper has not been rerun. All 11
> scripted inputs reached System Card polls, with zero non-System-Card polls.
> The cold handoff
> and gameplay remain unverified. See the [decision/return-follow report](../source-lock/theron-disassembly/theron-jp-syscard-decision-v3-cold-capture-20261201.md),
> [v6 report](../source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md)
> and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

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
