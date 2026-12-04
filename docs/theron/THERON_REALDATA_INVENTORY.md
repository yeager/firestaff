# Theron’s Quest: real-data inventory

For current native-runtime capability, capture limits, and outstanding
evidence joins, see the [capture-readiness summary](THERON_CAPTURE_READINESS.md)
and [Theron TODO](../../TODO-theron.md). This inventory records authenticated
media identity and data admission; it does not imply full gameplay parity.

Capture evidence must pair authentic media with isolated emulator profiles and
keep all firmware, saves, captures and trace outputs outside the repository.
Save-state replays cannot provide provenance for the CD-to-RAM transfer that
populated data already present in the saved state. Assess any later observed
transfer separately. See the concise
[reference-capture runbook](THERON_MAC_SDL_MEDNAFEN_LOCAL.md) for current
evidence constraints; older machine-specific paths are no longer maintained.
The independent 2026-12-04 JP first-person state's diagnostic source-span
inspection is recorded in the [source-lock report](../source-lock/theron-disassembly/theron-jp-independent-firstperson-state-only-20261204.md);
the private state and screenshots remain outside the repository.

This page records the local media identities used by Firestaff’s Theron
bring-up. It separates the PC Engine CD data track from the related Track 19
ISO files so a valid-looking image cannot be attached to the wrong loader.

## Authenticated local media

The latest native regional regression used authentic JP Rev. 1 and US Track
02 BINs, the verified full JP MODE1/2048 projection assembled from authentic
ISO components, the JP end suffix and Track 19. The raw BIN, assembled
projection and suffix were checked together; see the [regional regression
record](../source-lock/theron-native-regional-runtime-regressions-20261203.md).
These checks establish bounded loader and input routes, not complete retail
campaign or presentation parity.

The local external-disk JP runtime directory `.firestaff/data/theron` now
contains the authentic `TQJP02.bin`, `TQJP02End.iso`, and `TQJP19.iso`. The
Track 19 file was copied from the retained TRV2 capture corpus and rechecked at
MD5 `f9f069a5e489b91207f3156059b756f1`; the suffix was rechecked at MD5
`397039af02d50d15c70b74088eb8a1cb`. Together with the raw BIN, the JP ISO
components materialize the complete verified MODE1/2048 projection. These
files are user data and remain outside Git.

The local directory also contains an authentic JP `TQJP.cue` (MD5
`72aeb5deb8410c34af802ea73aa88f38`) and all 19 declared track files. Its
Track 02 ISO is `TQJP02.iso` (6,596,608 bytes; MD5
`62a39bbf43415c9739c41c2481080a49`), and Track 19 is `TQJP19.iso`; audio
members are PCM WAVE files named `TQJP01.wav`, `TQJP03.wav`, and `TQ04.wav`
through `TQ18.wav`. For example, Track 01 has MD5
`bd047efbcb8f5f5123d5c056f1df4d0c`. The cue references the existing files by
relative path, and the bundle was copied and hash-checked against the retained
TRV2 corpus. It is local ignored user data, not repository content.

CD-audio availability now parses each resolved `.wav` track's RIFF chunk
bounds and verifies CDDA-compatible 44.1 kHz stereo 16-bit PCM before setting
the CUE receipt ready. The Track 01 playback handoff and this all-track
availability check share the same parser. Three focused Debug loops against
the authentic JP CUE validated all 17 WAVE tracks; the unit regression also
rejected a readable 48 kHz WAVE. This covers format admission, not retail
track-trigger mapping or audio timing. The 2026-12-04 state-only run 17 replay
verified seven game-poll input events but observed no CDDA commands; it did
not establish that the game never issues them. See the [run 17 report](../source-lock/theron-disassembly/theron-jp-state-only-cdda-command-probe-run17-20261204.md).

The initial CUE-path probe selected `pce-jp-cue-iso` but resolved the data
track to a hash-named file in the user cache, and reported Track 01 CDDA and
Track 19 unavailable. A follow-up fix preserves CUE sibling context across
projection resolution and accepts the authentic WAVE data chunk's partial
final sector. The focused real-media Debug test then passed three loops for
both direct CUE and JP directory routes: Track 01 CDDA became ready and
streamed all 8,263,060 data bytes, while Track 19 and its dungeon-4 item
mapping were verified. The initial result is historical and superseded; see
the [follow-up readiness record](THERON_CAPTURE_READINESS.md#jp-cue-and-native-directory-follow-up-2026-12-04).

| File | Size | MD5 | Ownership in Firestaff |
|---|---:|---|---|
| `TQUS02.bin` | 8,104,992 | `f23601102138f87c33025877767ebf76` | US Track 02, raw MODE1/2352 |
| `TQJP02.bin` | 8,102,640 | `b7afb338ad31be1025b53f9aff12d73a` | JP Track 02, raw MODE1/2352 |
| `TQJP02End.iso` | 305,152 | `397039af02d50d15c70b74088eb8a1cb` | Authentic empty 149-sector suffix of JP Track 02; not launchable alone |
| `TQUS19.iso` | 5,984,256 | `51b40a17b92a30339957ba564aa0015c` | US Track 19 ISO |
| `Dungeon Master - Theron's Quest (USA) (Track 19).bin` | 7,754,544 | `fd45d13690a214b17b48a6b7c05b93b4` | US Track 19 raw MODE1/2352; 225-sector pregap, 2,922 ISO-equivalent payload sectors, 150-sector tail |
| `TQJP19.iso` | 6,291,456 | `f9f069a5e489b91207f3156059b756f1` | JP Track 19 ISO; its bytes also equal the first 3,072 sectors of the JP Track 02 ISO projection |
| `Dungeon Master - Theron's Quest (Japan) (Rev 1) (Track 19).bin` | 7,752,192 | `27d54f58154662885bb67d5967e5111e` | JP Rev. 1 Track 19, raw MODE1/2352 with 224-sector CUE pregap |
| `TQUS02-ceb02343868f80cec899e9b239aff2da.iso` | 6,596,608 | `ceb02343868f80cec899e9b239aff2da` | Materialized US split Track 02 ISO |

`TQJP19.iso` remains the JP Track 19 metadata source by filename and content
role. Independently, its exact 6,291,456 bytes match the first 3,072 MODE1/2048
sectors after the 224-sector INDEX 01 pregap in authentic `TQJP02.bin`.
`TQJP02End.iso` matches the remaining 149 sectors (raw sectors 3296–3444);
these user-data bytes are all zero in both sources. Concatenating the two
verified files produces the complete 6,596,608-byte JP Track 02 ISO projection
with MD5 `62a39bbf43415c9739c41c2481080a49`, byte-for-byte equal to the
projection from the authentic raw BIN. The tail alone remains incomplete and
is rejected as launch media. Native intake now materializes this JP pair with
the same component and complete-image hash checks used for the US split pair.

## 2026-12-03 evidence update

A previous `$6A99` observer targeted instruction PC `$6A99`, although that
address is a table in the authentic JP Track 02 data. Its zero PC hits in cold
run 1 are not evidence about table reads. That route retained no locator-list
read receipts; its `$50D2/$50D6` contexts had MPR2 `$80` and Page1 pointer zero.
A separate autoloaded state-only trace observed reads from `$6A9D/$6A9E`
through MPR3 `$74`, but did not establish cold handoff or gameplay. The revised
analyzer validates byte, effective-address, and MPR checks for mapped data
reads. The instrumenter now emits bounded `$50D2/$50D6` read rows for
`$6A91-$6B02` through MPR3 `$74`; run 1 predates this observer, so no new cold
read evidence is implied. See the [read
analyzer contract](../source-lock/theron-disassembly/theron-jp-map-locator-read-analyzer-20261203.md),
[analyzer](../../scripts/analyze_theron_jp_map_locator_context.py), and [corrected run 1
report](../source-lock/theron-disassembly/theron-jp-map-locator-cold-capture-run1-20261203.md),
[authentic table analysis](../source-lock/theron-disassembly/theron-jp-akutuba-map-index-reader-20261101.md),
and [open Theron work](../../TODO-theron.md#2026-12-03--correct-the-6a99-locator-observation).

Static JP Track 02 caller analysis now records four recurring reader windows
and their exact register/branch flow. Repeated source occurrences do not bind
the loaded runtime copies, and the helper calls span MPR windows; therefore
the candidate fields remain unnamed and no active-map, start-pose, or tile
consumer is established. This analysis does not add a production source
binding. See the [static caller dataflow note](../source-lock/theron-disassembly/theron-jp-candidate-reader-static-caller-dataflow-20261203.md)
and [start-pose audit](../source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

The diagnostic movement-context V5 observer can record runtime physical-PC/MPR
contexts for the static candidates, but no authentic capture has used it yet.
It adds no production data binding and does not change the inventory evidence
or resolve the loaded source copy. See the [observer contract](../source-lock/theron-disassembly/theron-jp-pose-candidate-instruction-context-tool-20261204.md).

The December 4 target-copy audit distinguishes recurring candidates: six
`$C5AE` callers target `$5D5C`, one targets `$5D5F`, and the seventh `$C160`
candidate body differs. These are static projection relationships only; no
loaded source occurrence, active-map/pose consumer, or field meaning is
established. A separate three-UP/three-DOWN state-only replay found an
UP-associated `$D334`/`$D534` route and `$C8` stores after verified `$44C1`
polls, but not input causality or movement semantics. Neither result creates
a real-data runtime binding. See the [target-copy audit](../source-lock/theron-disassembly/theron-jp-candidate-reader-static-target-copies-20261204.md),
[authentic-media verifier](../../scripts/verify_theron_jp_static_reader_target_copies.py),
[directional trace](../source-lock/theron-disassembly/theron-jp-d334-c8-direction-state-only-20261204.md),
and [start-pose audit](../source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

The separate `$4FA7` analysis starts from the unique authenticated `$50D2`
reader window and finds six conditional same-page callee candidates in the
MODE1/2048 projection. The repeated code remains ambiguous and the call
relationship is conditional; no runtime source copy or helper-field meaning
is established. See the [source report](../source-lock/theron-disassembly/theron-jp-4fa7-same-page-source-candidate-20261204.md)
and [verifier](../../scripts/verify_theron_jp_4fa7_same_page_candidate.py).

The focused native delayed-door regression independently mutates sixteen live
target identity fields and mutates a live actuator raw byte after queueing.
Each invalid case leaves the target closed with the event pending; restoring
authentic source data permits the existing four-tick transition. Three TRV2
loops passed with authenticated US and JP Track 02 inputs. This guards the
source-ledger boundary and does not establish retail actuator behavior. See
the [target provenance source lock](../source-lock/theron-delayed-door-target-provenance-20261203.md).

Recent JP reference work includes a cold-run TAI execution/write join and
state-only skill-memory reads. The TAI run does not bind its executed copy to
a same-run authenticated BIN/LBA source and leaves transfer-buffer meaning
unknown; the wrapper rejected game handoff. Skill reads are not linked to XP
or a rank consumer. The start pose and active-map consumer also remain
unbound, so the native first-floor candidate remains fallback-only. These
observations do not add production data bindings or parity. See the [TAI
report](../source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run25-20261203.md),
[skill-memory report](../source-lock/theron-disassembly/theron-jp-skill-display-memory-trace-probe18-20261203.md),
and [start-pose audit](../source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

## Real bindings currently admitted

The native delayed-door dispatcher now verifies both the live door target and
the live source actuator against their complete authenticated ledger records
before applying a queued remote event. The real-media regression rejects
sixteen independently altered target fields and a live actuator-byte mutation;
it passed three loops on TRV2 with both US and JP Track 02 inputs. This protects
the runtime-to-ledger identity boundary; it does not verify retail actuator
semantics or full gameplay parity. See the
[delayed-door provenance note](../source-lock/theron-delayed-door-target-provenance-20261203.md).

Recent reference traces do not add new production data bindings. JP cold run
25 joins both `$3809/$3810` TAI instructions to 4,570 independent destination
writes, but the same-run raw BIN/LBA source and transfer-buffer meaning remain
unknown; the wrapper also rejected the game handoff. State-only skill-display
probe 18 joins selected helper fetches to bounded BaseRAM reads, without
identifying XP or rank semantics. Cold display runs 6 and 9 remain observations
without an accepted handoff, and the JP native first-floor candidate remains a
fallback until its retail coordinate and heading are source-bound. These
traces are reverse-engineering evidence, not newly admitted runtime data or
parity evidence. See the [run 25 report](../source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run25-20261203.md),
[probe 18 report](../source-lock/theron-disassembly/theron-jp-skill-display-memory-trace-probe18-20261203.md),
and [start-pose audit](../source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

- The raw US and JP Track 02 files have hash-verified startup bitmap spans,
  level-bank offsets, object/ground-reference receipts and HuC6280 bank-$1f
  disassembly bytes.
- The authenticated Track 02 level bytes do not currently bind Theron's
  retail start coordinate or heading. Native loading retains a first-floor
  parser candidate with `FIRST_FLOOR_FALLBACK` provenance; it is not promoted
  as a retail spawn. Runtime-entry admission still requires a source-bound
  pose. See the [start-pose source audit](../source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md)
  and [open Theron work](../../TODO-theron.md#2026-12-03--bind-the-native-start-pose-to-retail-evidence).
- The US and JP Track 19 ISOs, plus the supplied JP Rev. 1 raw Track 19 BIN,
  have hash-verified item-name, item-property, level-label and startup-envelope
  metadata receipts. The raw form retains its CUE-defined 224-sector pregap;
  only its following user-data sectors are normalized in memory for these
  ISO-addressed readers.
- The authentic US raw Track 19 BIN is now also staged locally. Its complete
  2,922-sector post-pregap payload was compared sector-by-sector with
  `TQUS19.iso`; the probe also bound its decoded name/property bank against
  the authenticated US Track 02 dungeon-4 item source. The trailing 150 raw
  sectors are retained in the source file but are not part of the ISO view.
- The raw BIN palette windows are copied only after the exact regional hash and
  MODE1/2352 user-data mapping pass. The US assembled ISO has a separate
  direct-ISO palette path.
- The production viewport and dungeon handoff remain fail-closed. A byte
  span, palette-shaped window, or indexed atlas is not promoted to a dungeon,
  object, VDC/VCE consumer, HUD, or semantic level binding by itself.
- The production forcefield handoff retains the cross-checked numeric
  champion-record fields, but compiles out the unbound US names and titles.
  The explicit roster table remains available only to fixture/probe targets;
  JP startup names/titles are admitted only through the real JP cluster reader.
- The authentic US Akutuba-complete BRAM restore preserves Theron's maximum
  vitals, seven attributes and twenty temporary/persistent skill-experience
  pairs across the Track 02 stage roster rebuild. A hash-verified real-media
  stage-2 regression passed three TRV2 loops. US and JP static Track 02
  disassembly also identifies skill-rank evaluator candidates that combine
  persistent and temporary XP and repeatedly halve the total against 500;
  runtime bank mapping, category helpers, and the consuming rank remain
  unverified. Authentic state-only probes 17 and 18 visibly reach the four
  Apprentice labels and join two `$D588` reads of `$2E7A=$45` and two `$D59F`
  reads of `$2E1C=$00` to their instruction fetches. These values still have
  no XP-to-rank join, and no independent `$C8` write receipt exists; the
  observed `$06` operand remains semantically unidentified. A three-loop
  static alias audit found copy-dependent JP
  candidate-relative windows at `$5B62`, `$5B8D` and `$CF7B`, plus varying US
  projections; these raw offsets do not establish live helper semantics. See
  the [BRAM restore source lock](../source-lock/theron-original-backup-ram-body-layout-2026-09-23.md#native-cross-stage-progression-regression--2026-12-01)
  and [rank candidate report](../source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md).
- The JP raw Track 02 champion cluster is independently receipt-bound at raw
  offset `0x0B3D98`: eight newline/NUL-framed records decode their numeric
  fields from the A–P nibble representation. A wrong regional MD5, offset
  mutation or malformed field rejects the receipt.
- The authentic JP native SDL route now reaches the property-verified wooden
  shield at level-0 coordinate `(4,0)` through the open corridor and checks
  pickup, source-slot selection, and drop against the Japanese raw BIN. Its
  three-loop receipt is bounded to that source object and input route; it does
  not claim regional inventory semantics beyond the tested transaction or
  item-use behavior. Theron `USE_ITEM` currently routes to a facing-cell
  `THERON_CMD_USE`; only the door attempt is implemented, and its retail
  actuator remains source-gated. The standard Theron dispatcher bypasses the
  shared M11 DM1 item-use routine, whose direct-call potion and generic
  food/water branches are not Theron evidence. See the [native JP SDL
  evidence](../source-lock/theron-native-jp-sdl-item-transaction-20261202.md)
  and [item-use routing boundary](../source-lock/theron-native-use-item-routing-boundary-20261202.md).
- The JP/US map-reader consumer-context source verifier now matches instruction
  windows only within hash-authenticated MODE1/2352 user-data payloads. Its
  source-only regression was repeated against authentic JP Track 02; it does
  not identify which repeated source copy was loaded. See the
  [projection report](../source-lock/theron-disassembly/theron-jp-map-reader-payload-projection-verifier-20261202.md).
- The JP `$AE66` Map 3 lookup has a bounded native raw-data decoder backed by
  authentic JP Track 02. Its real-media regression verifies two observed input
  indexes and the three source bytes `$3C/$63/$18`; the API rejects wrong
  variants, decimal mode, out-of-range indexes, and truncated projections.
  The returned bytes remain opaque and are not used for active-map selection,
  movement, collision, or rendering. See the
  [lookup and decoder report](../source-lock/theron-disassembly/theron-jp-ae66-map3-lookup-correlation-20261202.md).
- The eight creature-pointer records and five regular-spawn zone records are
  now source-bound from both raw BINs and the complete regional MODE1/2048 ISO
  projections. The ISO decoder uses the pregap-normalized shared offset
  `0x203818`, requires the exact regional full-image hash and roster marker,
  and is regression-checked against each raw BIN. This admits source metadata
  only. In both regions pointer records 0–4 resolve in order to the five zone
  records; records 5–7 have zero offsets. This does not establish runtime
  pointer selection, JP category semantics, or the original RNG consumer.
  See the [spawn-record projection source lock](../source-lock/theron-track02-spawn-record-iso-projection-20261101.md).
- A read-only join of the authentic US standard-PCE `.mc0` state with the
  hash-verified US Track 02 projection finds each of the four Akutuba map
  arrays exactly once in `HuC.SysCardRAM`. Its saved MPR3 selects page `$74`
  in CPU window `$6000–$7fff`; map selection and a live map/pose/tile-consumer
  join remain unverified. A separate JP state-only trace captures reads from
  a candidate pointer-like structure adjacent to the map arrays, but does not
  bind them to an active map or tile consumer. The save-state bytes do not
  establish the earlier CD-to-RAM transfer. See the [US state-map report](../source-lock/theron-us-authentic-standard-pce-state-map-binding-20261101.md)
  and the [JP reader disassembly](../source-lock/theron-disassembly/theron-jp-akutuba-map-index-reader-20261101.md).
- Later-level runtime receipts retain the retail resource frame length
  (`LE16(+2)-5`) and exact user-data end offset in addition to the block and
  payload hashes. The payload remains opaque until the HuC6280 consumer is
  bound.
- The US MPR2 `$68` runtime-page join has a capture-provenance contract: C852
  schema v3 and the all-writer trace must share a per-run capture ID, and the
  wrapper receipt must bind both sidecar hashes, the full physical
  `$0D0000–$0D1FFF` range, and completeness counts. The verifier compares
  fetched bytes with their latest preceding writes; it does not identify the
  writer's source data. Its fixtures pass, but no authentic same-session
  capture has yet exercised the contract. See the
  [runtime-page write join verifier](../../scripts/verify_theron_runtime_page_write_join.py)
  and [capture-readiness summary](THERON_CAPTURE_READINESS.md).

## Known placeholder boundaries

The following are intentionally not presented as real game data:

- procedural stone palettes and inferred V1 tile/material mappings;
- synthetic V2.2 shapes, HUD widgets and overlay pixels;
- inferred US roster names or JP names copied into the US route;
- fixture dungeon/object consumers and random generator placement;
- a host viewport draw without an authenticated HuC6280 `$2600` RAM consumer
  and source-LBA join.

The Theron source and capture requirements are tracked in
[`TODO-theron.md`](../../TODO-theron.md), especially
`THERON-PALETTE-ROUTE`, `THERON-BITMAP-ROUTE-PROVENANCE`,
`THERON-V1-TRACK02-VRAM-CONSUMER` and `THERON-V1-HUC6280-RAM-CONSUMER`.
The provenance boundary follows the Theron’s Quest platform and Track 02
description in `docs/DMWEB_REFERENCE.md` and the local source-lock notes.
