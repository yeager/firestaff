# Native platform and startup verification

**Theron reference source analysis (2026-12-03):** cold run 20 repeats the
authentic JP LBA 3740 byte-window copy to BaseRAM `$1F1809–$1F1810`. Its exact
TII observer does not cover the copied TAI instructions at `$3809/$3810`; the
broader TII candidate stream hit its limit. The wrapper rejected its D365 join because
the reduced consumer quota omitted the `$20C9` read. This does not change the
native platform status or establish gameplay. See the [run 20 report](../source-lock/theron-disassembly/theron-jp-ram-code-tii-window-run20-20261203.md).

**Theron item-use boundary (2026-12-02):** native Theron input routes
`USE_ITEM` to the facing-cell door attempt. No T900 held-item effect or retail
door actuation is established, and normal Theron input bypasses the shared M11
DM1 item-use function. See the [routing report](../source-lock/theron-native-use-item-routing-boundary-20261202.md).

**Last full review: 2026-09-18; Theron row refreshed 2026-12-04.** This page records what the native Firestaff runtime
has actually admitted from authentic player-supplied media. It is deliberately
not a compatibility wish-list: a parser, a disassembly reference, or an
emulator capture does not by itself prove a public start route.

**Theron JP start-pose gate (2026-12-04):** the native loader's first-floor
candidate remains `FIRST_FLOOR_FALLBACK`; JP fresh-start runtime admission
requires a source-bound retail coordinate and heading. A prior New Game run
reached a loaded-dungeon state and rendered a frame, but does not pass this
provenance gate. See the [start-pose audit](../source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md)
and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

Three UP and three DOWN-control replays from a generated emulator state also
recorded polls at `$44C1` and an UP-only `$D334`/`$D534` plus `$C8` write
route. The state remains rejected by Firestaff and the comparison does not
establish causality, movement, or native parity. See the [state-only trace](../source-lock/theron-disassembly/theron-jp-d334-c8-direction-state-only-20261204.md).

**Theron US reference boundary (2026-12-02):** source bytes for three reported standard-PCE instruction windows were checked against authentic US Track 02, with seven repeated occurrences each. The trace logs are unavailable locally and both cold-capture packages were rejected. This does not change the native platform status or establish gameplay parity. See the [source-map report](../source-lock/theron-disassembly/theron-us-map-reader-consumer-instruction-source-map-20261202.md).

## Terms

| Term | Meaning |
| --- | --- |
| **Playable** | Original media reaches ordinary gameplay through a maintained Firestaff runtime route. |
| **Verified start route** | Original media is selected, read in memory, and reaches a bounded title/New Game/runtime handoff in both direct CLI and start-menu selection. |
| **Data path** | The native media format is recognised, but an end-to-end start has not been proven. |
| **Not released** | The original game had no release on that platform; Firestaff must not manufacture one from another port's files. |
| **Outside target** | The platform is not an original-game target in the current matrix. |

All entries use original data in its supplied form. ZIP/CUE/disc members are
read in memory and are never extracted by the runtime. Development captures
may use tools such as a debugger or emulator, but no such program, BIOS or
firmware is a Firestaff runtime dependency. A route is downgraded or left
bounded when a reported visual, timing or input discrepancy lacks an
edition-matched original capture; a green parser or launch test cannot
override that rule.

On 2026-08-31 the complete DM1 real-media selection passed all 42 registered
routes: archive identity, CLI and start-menu admission, original saves, Atari
ST, FM Towns, DOS and Amiga paths, plus source-material gates. A separate
real-media CLI/start-menu matrix passed for DM1 and CSB across their available
DOS, Atari ST, Amiga and FM Towns media. On 2026-08-31 the CSB selection passed
12 maintained routes: standalone and nested Atari ST media (including the
French preservation archive), Amiga ZIP→ADF media, both FM Towns language
lanes, and M12→M11 handoff boundaries. The focused
native suite also passed all 73 registered DM2 real-media routes across DOS,
Amiga, FM Towns and Macintosh media. These are source-owner, launch, selected
runtime, save and format receipts; they do not claim un-captured gameplay or
pixel parity.
Theron's US CloneCD ZIP and JP Rev 1 CUE routes passed after inclusion in the
native label. These are start/menu and bounded-runtime receipts, not a claim
that campaign, capture or pixel parity is complete; the remaining evidence
gaps below stay open.

The 2026-09-09 revalidation used only supplied, unmodified containers.
`dm1_v1_fmtowns_archive_cli_boot` exercised the Towns `TMENU` → `EDM`/`JDM`
handoff, entrance and English/Japanese input matrix. CSB's native Atari STX,
Amiga ZIP→ADF and FM Towns routes passed; the FM Towns check validates the C28
palette, C002/C003 closed-prison composition and `MINI.DAT` map 4 bootstrap
pose. DM2's real FM Towns title/gameplay/corpus gates, Nexus's retail
`TITLE.CG`/`MAPD` admission and startup handoff, and Theron's Japanese Track 02
and CUE boot gates also passed. This confirms only the named bounded routes;
it does not promote unrecorded screens or campaign behaviour to full parity.

A further 2026-09-18 direct-CLI recheck used the same native, in-memory
admission paths and reached the bounded boot receipt for DM1 (DOS, Atari ST,
Amiga and FM Towns), CSB (Atari ST, Amiga and FM Towns), DM2 (DOS, Amiga and
FM Towns), Theron (PC Engine CD), and Nexus (Saturn). Each process exited
cleanly. This is start-route evidence only: it does not alter the explicitly
open visual, input, save, audio or campaign-parity rows below.

## Verification matrix

| Game | Atari ST | FM Towns | DOS | Amiga | PC Engine CD | Saturn |
| --- | --- | --- | --- | --- | --- | --- |
| Dungeon Master | **Verified start route** — EN/DE/FR ST/STX variants, direct CLI and menu handoff | **Verified start route** — JA/EN package, CLI, menu and TMENU/EDM handoff | **Playable** — PC 3.4 and manually unpacked French media | **Verified start route** — HD and v2.0 ZIP→ADF in memory, CLI and menu | Outside target | Outside target |
| Chaos Strikes Back | **Verified start route** — STX title→FTLCODE, CLI and menu | **Verified start route** — EN/JP F31 package | **Not released** | **Verified start route** — A31E/A31M ZIP→ADF, CLI and menu | Outside target | Outside target |
| Dungeon Master II: Skullkeep | Not released | **Verified start route** — authenticated Towns startup/input/CD-audio slices | **Verified start route** — hash-verified GDAT/G1 startup/runtime | **Verified start route** — original installer media, title/New Game/runtime | Outside target | Outside target |
| Theron's Quest | Outside target | Outside target | Outside target | Outside target | **Verified start route** — JP and US Track 02 CUE/BIN, CLI and menu | Outside target |
| Dungeon Master Nexus | Outside target | Outside target | Outside target | Outside target | Outside target | **Verified bounded MAPD asset presentation; not playable** — five retail CUE/BIN title planes are decoded and rendered in a bounded asset sequence, not as the complete Saturn title/menu. Japanese retail and English-version Ymir cold boots reach the native menu, and the English screenshot replay is pixel-exact. These are emulator references; Firestaff title composition/menu parity, HUD and dungeon remain unverified |

`ZIP→ADF` means nested archives are traversed in memory, not unpacked to
disk. CSB's PC-shaped CSBWin files are reverse-engineering evidence, never
evidence of an original DOS edition. Similarly, a Theron PC Engine capture or
Nexus Saturn capture never adds an emulator dependency to the released game.

## What each verified route proves

The direct CLI and start-menu tests prove the same selected edition reaches
the same native admission boundary. They do not imply complete campaign,
save, audio or pixel parity.

| Game/platform | Source identity and bound handoff | Explicitly still open |
| --- | --- | --- |
| DM1 Atari ST | English 1.0a/1.2, German 1.2 and French 1.3 ST/STX archive routes reach the bounded runtime through direct CLI and start-menu selection. | Full campaign and platform presentation parity. |
| DM1 FM Towns | The supplied JA/EN package reaches `dm1-runtime` through direct CLI and start-menu selection after native TMENU/EDM admission. | Wider executable/CD-audio and capture parity. |
| DM1 Amiga | The supplied HD and v2.0 preservation ZIP→ZIP→ADF routes reach bounded native runtime through direct CLI and start-menu selection. The Amiga big-endian legacy graphics layout is independent of the authenticated little-endian dungeon records and F0434 checksum. The installed `[HD]` disk enters directly, while the v2.0 floppy set completes SWSH/TITLE/ENTRANCE and reaches its first Hall runtime frame. The v2.0 `dm` executable is examined entirely in memory: it programs OCS COLOR00--COLOR31 through four Copper-list builders rooted at `$00dff180`, not immediate color-register writes. The proved builder receives COLOR00--15 as a caller-owned 16-word RGB4 table (`12(A5)`); COLOR16--31 are read from a distinct global table. The native RGB4 producer now mirrors the original 68000 fade routine: it copies the source table into a working table, adjusts each component by one or two toward the target, and presents exactly eight Copper updates. It accepts only verified original Amiga tables and supplies no fallback colors. The supplied original save disk is read as ZIP→ZIP→ADF in memory and its `DMGAMEG.DAT`/`.BAK` files authenticate the save header, five F0435 encrypted parts, four portraits and the F0434 dungeon checksum. Its authenticated `ZIP→ZIP→ADF→DMGAMEG.DAT` route is also accepted by Continue and direct CLI `--save`, with the original save adopted in memory. | A route-specific gameplay palette/capture that binds the active source and target tables to the composed renderer, plus wider gameplay parity. |
| DM1 DOS | PC 3.4 reaches native movement through direct CLI and start-menu selection; manually unpacked authentic French `EUDATA` does the same after the RAR2 launcher diagnostic. | Broader original-vs-Firestaff capture parity; Firestaff does not decode RAR2 itself. |
| CSB Atari ST | The supplied standalone STX plus English and French preservation ZIP→ZIP→STX packages are admitted in memory. A bounded original TOS 1.62 run reaches the `PRISON / RESUME` Entrance from the protected campaign disk. `Utility.stx::MINI.DAT` is admitted as its own source member and `csb_v1_atari_st_animation_assets_real` verifies title pages, source SND1 cue layout, VBlank ordering and FTLCODE handoff without extracting either disk. The Hint Oracle gates read `Utility.stx::HCSB.HTC` in RAM and bind its authored pages to the panel API. | An authenticated campaign/DSA `CSBGAME.DAT` (or source-equivalent original save) is required before claiming an original dungeon, HUD, door, movement or audio capture. Broader campaign and live Hint Oracle click parity remain open. |
| CSB FM Towns | The supplied EN/JA F31 package selects its language-private program and Utility chain independently. Both language variants admit the original ZIP in RAM, bind the matching `CDATA`/`CJDATA` `MINI.DAT` provenance, load the retail seed state, and decode startup surfaces. The native boot profile retains and admits all 24 original C06 `PORTRAIT/*.CMP` members directly from the ZIP/CD image; the portrait regression decodes their planar pixels from those RAM views and does not use a loose asset cache. | Champion Editor, broader CD-audio and campaign parity. |
| CSB Amiga | The supplied A31E/A31M ZIP→ADF routes select original program, graphics and dungeon assets and reach `csb-entrance-0` through direct CLI and start-menu selection without unpacking the game disk. The title, dungeon and APPB language-selection regressions now each consume their hash-verified ZIP→ADF member directly in RAM; the dungeon loader accepts the same virtual member path in production as the test boundary. `csb_v1_amiga_runtime_graphics_real` decodes C001–C004 title/entrance, C017/C040 HUD, pits, fields, stairs, wall/floor ornaments and door families from original big-endian DMCSB2 records. `csb_v1_amiga_amg_real_media` reads the five original SND2 effects directly from the utility ADF in RAM and verifies their source sample/trailer layout. | Full campaign, saves, runtime playback and visual parity. |
| DM2 DOS | The supplied retail ZIP reaches GDAT/G1 loading and native New Game. Its original dungeon data now completes a regression-locked pit, stair, door and active-creature runtime chain directly from the archive in RAM. The full-map DRAW_ITEM and static-object pixel probes also read the archive members directly; the admitted File_header corpus contains no legacy DB5/DB9 static-object roots, so that legacy blit route remains explicitly no-draw rather than using fabricated objects. The read-only `SKSAVE1` WIELD diagnostic derives the hit threshold from the selected map descriptor and party skill records: the inspected `0x140c` → `0x1116` route has map difficulty 8, party power 11 and effective dexterity 21, and correctly remains a miss. | Full renderer/mechanics parity and complete SKSAVE ownership; an authentic input/timing trace is still required before this diagnostic can prove a kill/drop. |
| DM2 FM Towns | The supplied Japanese disc is admitted in memory and an original emulator trace proves pre-title, FTL, castle title, emulator-directed input and a first-dungeon transition from one media-immutable session. Firestaff's native title/New Game path is covered separately. | The captured nominal menu checkpoint was still title animation; original menu, loading, HUD, palette/register and audio receipts are still required before visual or audio parity can be claimed or the reported startup defects can be corrected from evidence. |
| DM2 Amiga | Authentic installer data reaches title, New Game, runtime and the clipped native CHARSHEET frame. | Wider game/save/pixel/audio parity. |
| Theron PC Engine | Native Firestaff has bounded JP startup/data-loading observations and a US dungeon-2 route through authentic BRAM Continue. The JP fresh-start route is not currently admitted as playable because its retail start coordinate and heading remain unbound. The US stage-entry rebuild also preserves original-BRAM-verified vitals, attributes and skill experience; the authentic real-media stage-2 regression passed three TRV2 loops. The native Linux Debug SDL suite passed three authentic-JP-media loops for keyboard and Button II movement/turn, keypad 1/3 turns while Button II is held, mouse-panel movement/actions, touch movement/turn, and source-backed shield pickup/select/drop. These verify bounded native input routing, not retail input sampling, click hitboxes, or original movement semantics. Native class-level derivation remains open. Hash-verified US/JP full ISO projections admit the same eight creature-pointer and five regular-spawn zone records as their raw BINs; this is metadata admission only. Separate reference captures confirm four-second JP Button I holds on NEW GAME and FILE 1 advance into Akutuba; JP PCE Fast state-only traces bind input reads to RAM/TII and VRAM event ordering without proving movement or rendered effects. The Dec. 4 three-UP/three-DOWN state-only trace also records an UP-associated `$D334`/`$D534` route and `$C8` stores, but it does not establish input causality, field semantics, visible movement, cold handoff or native parity. See the [directional trace report](../source-lock/theron-disassembly/theron-jp-d334-c8-direction-state-only-20261204.md). A separate authentic JP Rev. 1 cold first-person replay passed three 23-event input-poll loops, including four non-System-Card read witnesses; that reference receipt does not prove a gameplay effect or change native readiness. An isolated cold authentic US Drator replay reached `start`, `left-event` and reentry with 132 `$C852` fetches; the first five 512-byte windows at physical `$0DC852` exactly match US Track 02 raw offset `$A3AD2`. The same-session trace joins writes and reads of row offsets 6–8 at `$1F093B-$1F093D` and records a later ten-byte TII copy into a work buffer. The filtered observer reached its cap after these reads; the route subsequently reached reentry. Generated-row consumer mapping and row-field semantics remain unresolved; the streaming verifier correctly rejected the explicitly truncated 8,388,608-row BIOS trace with low memory. The later authentic cold US capture used the PCE Fast `drator-row` and System Card `run-path` filters. Its complete `$C852` window records ordered `$C85E` `JSR $5039` and `$5039` dispatch under MPR2 `$68`; live target bytes differ from the static candidate. Live `$CBC6` windows match retail candidates, but `$45C3` failed source verification. The wrapper rejected the package at source validation and trace caps. Three identity-checked searches found no contiguous 8 KiB page in raw US Track 02 or Track 19 matching the 102 unique MPR2 `$68` instruction windows; decoded or relocated code remains possible. See the [runtime-page source scan](../source-lock/theron-disassembly/theron-us-mpr2-68-runtime-page-source-scan-20261101.md). | Exact-LBA 3674 filtering is implemented for CD reads and FIFO-origin RAM receipts before their quotas, but no accepted authentic capture has established the source-to-consumer join. JP category semantics, runtime spawn/RNG consumers, complete wrapper verification, downstream buffer semantics, an untruncated handoff capture; source-bound dynamic viewport and paired retail frame; active-map/movement semantics; cold game-owned CD→RAM handoff; positive JP progress save/Continue; later campaign, combat, audio and full gameplay parity. See [current Theron capture readiness](../theron/THERON_CAPTURE_READINESS.md), [ordered US call-window report](../source-lock/theron-disassembly/theron-us-c852-runtime-call-capture-20261101.md), [spawn-record source lock](../source-lock/theron-track02-spawn-record-iso-projection-20261101.md) and [Drator capture boundary](../source-lock/theron-us-drator-c852-cold-capture-20261031.md). |
| Nexus Saturn | The authentic Japanese retail package is read from its existing ZIP/CUE/BIN members in memory. `TITLE.BIN` + `TITLE.CG` MAPD planes and their palette are admitted for bounded asset rendering, not the complete Saturn title/menu; Ymir verifies the retail cold-boot-to-title-menu sequence; DM.BIN HUD/champion tables and the full LEV00–LEV15 face/material corpus remain source-owned. | Firestaff title composition/menu parity; menu/face placement, HUD and dungeon require their own same-revision Saturn VDP consumer captures. No fallback presentation is used. |

**Theron JP reference-trace update (2026-12-03):** authentic cold UP run 8 joins the taken `$D52C BNE $D534`, `$D534 STA $C8` fetch (A=`$FF`), direct BaseRAM write receipt at physical `$1F00C8`, and expected `$D536` successor in shared events 1424716–1424719. The V5 observer ends `d4ec_descriptor_d534_store_dispatched route=bcc_direct`. All 24 scheduled inputs were followed by controller reads, which establishes polling only. BIOS `$E11D`, CD IRQ, complete dynamic CD-to-RAM receipts (256 authenticated receipts were available), and a transition receipt remain absent. Loaded-source identity, input causality, gameplay effect, and native parity remain unproven. Authentic run 12 hit the 1,048,576-read ceiling before its retained `$D534` writes. Run 14 used the SET `$F4` observer in a 600-second authentic capture. The exact `$1F00C8` consumer filter retained only the initial read, did not truncate, and recorded no later read through the final `$D534` write at event 4,539,519. The broader consumer stream truncated at unrelated offset `$0241`. The wrapper still rejected handoff because `$E11D` and CD IRQ were absent; see the [run 14 report](../source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run14-20261203.md). A follow-up opcode audit found SET `$F4` directly reads `HU_Page1[HU_X]`; its capture-only hook and fixture now cover that path. This reference capture does not change native support status. See the [run 8 report](../source-lock/theron-disassembly/theron-jp-d334-cold-up-run8-20261203.md), [V5 observer contract](../source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md), and [D4EC disassembly](../source-lock/theron-disassembly/theron-jp-d4ec-cold-callee-disassembly-20261203.md).

**Theron progression and capture update (2026-12-01; historical):** the authentic US BRAM Continue route preserves verified vitals, attributes and skill-experience pairs through the Track 02 stage roster rebuild; the real-media regression passed three TRV2 loops. The schema-v3 JP decision trace completed uncapped at 3,893 rows; the separate v6 capture had 3,955 decision rows but lacked `$E209`/`$E11D` and stopped before guest-input verification. Lazy N/Z flags mean the logged P field does not establish BNE outcomes at `$E1C4/$E1EA`; the branch-successor sidecar and authentic callback runs are documented in the current capture report. Authentic US/JP Track 02 disassembly identifies static skill-rank candidates; a three-loop alias audit found their candidate-relative raw windows vary across dungeon copies but did not bind live source pages or helper semantics. An opt-in bounded PCE Fast instruction/MPR trace targets both entries and the isolated TRV2 rebuild compiles and links, while authentic gameplay capture remains pending. No runtime helper, bank or rank consumer is joined, so native class-level derivation remains open. See [capture readiness](../theron/THERON_CAPTURE_READINESS.md), the [static candidate report](../source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md), and the [2026-12-02 operand recapture](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-v2-capture-20261202.md).

**Theron native JP input update (2026-12-03):** three runs of the native Linux Debug event-loop regression passed against authentic Japanese Rev. 1 Track 02. The test verifies keyboard and Button II movement/turn routes, keypad 1/3 turns while Button II is held, mouse-panel movement and actions, touch movement/turn, and the source-backed wooden-shield pickup/select/drop route with expected party state and debug receipts. A separate JP keyboard-action regression passed three loops for G/I/P/U and Return. This establishes bounded Firestaff input routing on real JP data, not retail PCE input timing, original movement semantics, or full gameplay parity. See the [JP event-loop report](../source-lock/theron-native-jp-sdl-input-events-real-media-20261203.md), [source-locked JP transaction](../source-lock/theron-native-jp-sdl-item-transaction-20261202.md), and [input controls](../theron/theron_input.md).

**Theron capture-tooling update (2026-12-02):** the standard cold-capture wrapper now exposes the bounded `$E206 → $EC05` return-follow trace; its retained authentic 45-row sidecar was reverified in three TRV2 loops against the JP Track 02 BIN, System Card image and same-run bootstrap receipt. It still lacks `$E209`/`$E11D` and complete guest controller-read consumption. The bootstrap-follow v6 wrapper gate now delegates header validation to the shared verifier. Neither change establishes game handoff or gameplay. See [capture readiness](../theron/THERON_CAPTURE_READINESS.md) and the [completed wrapper fix](../../DONE-theron.md#2026-12-02--align-the-cold-capture-wrapper-with-bootstrap-follow-v6).

**Theron JP capture update (2026-12-02):** callback-branch run 1 passed scoped decision, successor, operand, return-follow and related System Card checks. A subsequent source validation matched 2,081 target-follow fetch rows in `$4000-$40E3` to authentic Track 02. The full wrapper was not rerun; all 11 inputs ended at System Card polls and no `$E209`/`$E11D` handoff or game-owned poll was observed. This remains reference evidence, not gameplay. See [the run report](../source-lock/theron-disassembly/theron-jp-syscard-callback-branches-run1-20261202.md) and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

**Theron JP map-reader update (2026-12-02):** the r17-r19 state-only loops
separate the caller-filtered `$44E7` path, whose immediate map-array reads
target Map 0 through MPR3=`$74`, from 64 Map 3 reads per loop at `$AE66`.
The `$AE66` entry prefix is uniquely matched to authentic JP Track 02; its full
runtime window is not. Follow-up r20 passed both scripted input reads and
joined all 90 `$AEC0-$AEC2` scratch reads to their latest preceding writes;
three analyzer invocations produced identical output. The full capture package
was rejected without indexed `$40E1`. Active-map, pose, consumer and rendered
tile semantics remain unproven, and the save remains rejected by the
preview-dimension check. See the [caller/scratch observer report](../source-lock/theron-disassembly/theron-jp-map-reader-caller-scratch-observer-20261202.md),
[combined trace](../source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md#map-reader-callerscratch-observer-follow-up-r20-package-rejected),
and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

**Theron JP Map 3 raw source access (2026-12-02):** the native Track 02 layer
exposes the bounded `$AE66` indexed lookup as opaque bytes for authentic JP
media. The real-media regression checks both observed X inputs, index `$1F`,
and the three bytes `$3C/$63/$18`, plus its rejection boundaries. The decoder
does not feed map selection, movement, collision, or rendering and does not
change the parity status. See the [decoder report](../source-lock/theron-disassembly/theron-jp-ae66-map3-lookup-correlation-20261202.md).

**Theron JP map-reader consumer-context update (r22, 2026-12-02):** three
45-second state-only loops verified the `$5999`, `$599D`, and `$C208`
instruction windows against authenticated JP Track 02 without per-site
truncation; both scripted input events were consumed at `$44C1`. The save is
rejected by the inspector, and the wider main-RAM trace hit its cap. This adds
no cold-loader provenance, active-map/pose binding, VDC-I/O/frame join,
gameplay, or parity evidence. See the [r22 report](../source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md)
and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).
The 2026-12-04 diagnostic re-read found the source span in HuC CD RAM bank
`$74` and observed BaseRAM `$40/$41 = $02/$03`; the bytes remain semantically
unidentified and do not change the rejected-state boundary. See the [diagnostic note](../source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md#follow-up-diagnostic-state-inspection-2026-12-04).

**Theron US saved-state update (2026-11-01):** a read-only join maps all four
authentic Akutuba arrays into `HuC.SysCardRAM` and confirms saved MPR3 selects
physical page `$74` in the `$6000–$7fff` window. All four arrays are resident
together, so the active map and live tile consumer remain unbound. See the
[state-map report](../source-lock/theron-us-authentic-standard-pce-state-map-binding-20261101.md).

**Theron JP cold System Card update (2026-12-01):** the capped status trace
shows `$90` recurring between `$C8`/`$D0`; BIOS source shows the `$D0` path
copying queued `$224C,X` data to `$1801`. The command's meaning remains
unknown. The source-verified `boot-exchange` filter passed on a cold authentic
capture with 122 paired indexed read/write accesses after the trace hook was
corrected to use instruction-local X. The run stopped before `$E11D` and
produced no LBA 3674 read or game-owned CD-to-RAM join. See
the [exchange analysis](../source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md)
and [cold capture report](../source-lock/theron-disassembly/theron-jp-active-map-cold-capture-20261201.md).

**Theron JP input-replay follow-up (2026-12-01):** the v4 22-event cold replay used a clean upstream Mednafen 1.32.1 PCE Fast build. Bounded status, callback, I/O/RAM, decision (6,305 rows), bootstrap (65,536 rows), and 129-instruction C852 checks passed; bootstrap and target-follow traces reached their caps. The verifier still found no guest controller read exposing the frame-2,880 mask, and the launch verifier found no `$E11D` branch. Later `$44C1/$44D2` reads expose mask `0001` in the polling window but do not fill the missing frame-2,880 read or establish a downstream consumer; the run establishes neither complete input consumption nor gameplay. See the [replay report](../source-lock/theron-disassembly/theron-jp-boot-exchange-input-replay-20261201.md).

**Theron System Card trace-tool update (2026-12-01):** decision-trace schema
v2 covers the previously missing `$E166/$E168/$E16B` branch and follows the
service checks through `$E209`, with source-byte validation at each added PC.
Its focused instrumentation and verifier tests passed three loops. No
authentic run has exercised the new schema, so it establishes no BIOS return
or game handoff. See the [exchange analysis](../source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md).

## Reproduction and evidence

The status is maintained with the operational matrix and source-locked test
receipts, not screenshots. Start with:

- [platform status](../PLATFORM_STATUS.md)
- [game-data format reference](../GAME_DATA_FORMATS.md)
- [verified media hashes](../VERIFIED_HASHES.md)
- [Nexus title evidence](../nexus/nexus_title.md)
- [Theron capture readiness](../theron/THERON_CAPTURE_READINESS.md)

The path roots are `$HOME/.firestaff/data/dm1`, `dm2`, `csb`, `nexus` and
`theron`. No game data, captures, BIOS images or generated artefacts belong in
the source repository.
