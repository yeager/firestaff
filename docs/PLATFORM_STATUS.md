# Game and platform status

**Theron native startup (2026-12-19):** Original JP and US strict replays
reach $CE07 and $CE1A respectively after the selected $CF02 child returns.
Focused original-media tests cover the selected child frame and startup tile
return. Explicit US CloneCD selection binds its own authenticated IMG and SUB.
Interactive dungeon play and a game-driven save and reload remain unverified.
See the [native launch notes](theron-native-launch.md).

**Theron JP state-only CDDA probe (run 17, 2026-12-04):** seven scripted
controls from an authentic-media first-person state were consumed at
non-System-Card polls. The CDDA-command observer saw zero commands. The
normal Firestaff inspector rejects this state and no cold handoff was
attempted; the trace therefore does not identify track selection or prove
native audio parity. See the [run 17 report](source-lock/theron-disassembly/theron-jp-state-only-cdda-command-probe-run17-20261204.md)
and [real-media inventory](theron/THERON_REALDATA_INVENTORY.md).

**Theron System Card cold replay (run 15, 2026-12-04):** authentic JP
verification passed for 15/15 scripted controller events, all observed at
System Card `$E4C5`; TIA and bounded System Card status, callback-state,
I/O/RAM, branch-successor, and return-follow checks passed. The BIOS `$E11D`
launch branch, CD IRQ, and game `$E009` dispatch were absent, and the transition
receipt is `missing`. Main-RAM consumer tracing truncated at its row cap. This
is input-poll evidence only; it does not demonstrate a game handoff or native
parity. See the [run 15 report](source-lock/theron-disassembly/theron-jp-syscard-wait-flag-capture-run15-20261204.md)
and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Theron System Card wait-flag tracing (2026-12-04):** authentic JP run 11
verified 58,874 `$FCBF` absolute `$0000` reads through MPR0, including 10 reads
with bit `$20` set, and recorded 4,532 unbound candidate writes through
`$2000`. The TIA sidecar passed with 96 complete moves. The full capture was
rejected at its 512 MiB output limit before input and handoff gates completed;
flag source and meaning remain unknown. See the [run 11 report](source-lock/theron-disassembly/theron-jp-syscard-wait-flag-capture-run11-20261204.md)
and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Theron authentic JP CD-audio admission (2026-12-04):** CUE readiness now
validates every resolved WAVE as bounded 44.1 kHz stereo 16-bit PCM using the
Track 01 handoff parser. Three Debug real-media loops passed for all 17 audio
tracks in authentic `TQJP.cue`; an invalid 48 kHz WAVE was rejected. This
proves input-media validation, not game-trigger timing or full audio parity.
See the [real-data inventory](theron/THERON_REALDATA_INVENTORY.md) and
[capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Theron native JP direct-start debug probe (2026-12-04):** authentic Track 02
starts directly without the Firestaff Run menu. The `enter,enter,action` route
loads four dungeon source headers and 455 nonzero tiles; authentic Track 19
opens the JP item-name bank and proven Sarmon mapping. The first-floor pose
remains fallback-derived, and dynamic dungeon rendering remains gated. See
[capture readiness](theron/THERON_CAPTURE_READINESS.md#native-direct-start-debug-probe-2026-12-04),
[real-data inventory](theron/THERON_REALDATA_INVENTORY.md), and the [start-pose
audit](source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

**Theron JP CUE-path follow-up (2026-12-04):** the initial authentic
`TQJP.cue` probe's zero CDDA/Track 19 readiness was superseded. The focused
Debug real-media regression passed three loops on both direct CUE and JP
directory routes, preserving Track 01 streaming (8,263,060 PCM data bytes),
the Track 19 name bank and dungeon-4 item mapping. Source-bound first-floor
pose and production dungeon rendering remain open. See [capture
readiness](theron/THERON_CAPTURE_READINESS.md#jp-cue-and-native-directory-follow-up-2026-12-04).

**Theron JP `$4FA7` and pose-context verification (2026-12-04):** the
authentic `$50D2` reader window gives six conditional same-page `$4FA7`
source candidates, and the V5 offline verifier validates stack mapping and
return-candidate fields before source matching. Neither result identifies a
loaded code copy or assigns gameplay semantics. See the [`$4FA7` source
report](source-lock/theron-disassembly/theron-jp-4fa7-same-page-source-candidate-20261204.md)
and [V5 observer contract](source-lock/theron-disassembly/theron-jp-pose-candidate-instruction-context-tool-20261204.md).
The observer was rebuilt in a clean TRV2 build tree and its marker was found
in the executable; no new capture was made.

**Theron JP state-only direction probe (2026-12-04):** repeated UP and DOWN
controls verify guest polls, with the `$D334`/`$D534` route and `$C8` stores
present only in the UP captures. These results do not prove causality, field
semantics, cold handoff, or native parity. See the [trace report](source-lock/theron-disassembly/theron-jp-d334-c8-direction-state-only-20261204.md).

**Theron JP static target-copy audit (2026-12-04):** six `$C5AE` caller
candidates target `$5D5C`, while a seventh targets `$5D5F`; `$C5DC` callers
target `$C160`, whose seventh candidate body differs. These recurring static
bytes do not bind a runtime MPR/source copy or define candidate fields. See
the [target-copy report](source-lock/theron-disassembly/theron-jp-candidate-reader-static-target-copies-20261204.md)
and its [authentic-media verifier](../scripts/verify_theron_jp_static_reader_target_copies.py).

**Theron JP pose-candidate trace tooling (2026-12-04):** movement-context V5
adds bounded physical-PC/MPR, register and raw stack-byte contexts at ten
candidate reader/callee sites. The instrumented reference source compiled on
TRV2, but no capture has used these rows; loaded-copy identity and field
semantics remain open. See the [observer contract](source-lock/theron-disassembly/theron-jp-pose-candidate-instruction-context-tool-20261204.md)
and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Theron JP candidate-reader caller dataflow (2026-12-03):** static analysis
records caller-level register flow and branch behavior for four recurring
authentic Track 02 windows. Repeated copies and MPR-separated helper targets
leave runtime source mapping and field meanings unresolved; the native
start-pose fallback remains gated. See the [static dataflow note](source-lock/theron-disassembly/theron-jp-candidate-reader-static-caller-dataflow-20261203.md)
and [start-pose audit](source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

**Theron delayed-door target integrity (2026-12-03):** queued remote events
now require exact live-object matches for both the authenticated door target
and source actuator, including their complete raw bytes. The authentic US
regression rejects sixteen target identity fields and a post-queue actuator
byte mutation; restored source data completes the four-tick transition. Three
TRV2 real-media loops passed with both regional Track 02 inputs. Retail
actuator semantics and full gameplay parity remain open. See the
[source-lock note](source-lock/theron-delayed-door-target-provenance-20261203.md).

**Last status review: 2026-12-04.** This is the
operational status matrix. It separates media recognition, verified runtime
slices and end-to-end playability. A row marked as supported does not mean
that every menu, save format or visual parity gate is complete.

**Theron JP shifted-button capture boundary (2026-12-04):** an authentic cold
replay retimed Button I past the frame-1548–1619 controller-poll gap. All 15
scripted holds now match reads below the trace cap, but every read remains a
System Card `$E4C5` poll; `$E11D`, game-owned input, CD IRQ, and accepted
handoff remain absent. This is input-delivery evidence, not gameplay or native
parity. See the [run 10 report](source-lock/theron-disassembly/theron-jp-scripted-button-release-gap-capture-run10-20261204.md)
and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Theron capture and runtime boundary (2026-12-03):** native US delayed-door
dispatch now rejects a target unless its complete live identity and raw bytes
match the authenticated source record; the real-media mutation regression
passed three TRV2 loops. JP cold-reference runs and authentic state probes add
instruction, memory-read, input-poll, and exact-frame observations, but the
cold wrapper still rejects handoff and those state observations do not bind
XP/rank, start pose, or active map to a unique loaded source copy. These are
source-analysis results, not additional native gameplay coverage. See the
[door provenance lock](source-lock/theron-delayed-door-target-provenance-20261203.md),
[JP TAI run 25](source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run25-20261203.md),
[skill-memory probe 18](source-lock/theron-disassembly/theron-jp-skill-display-memory-trace-probe18-20261203.md),
and [start-pose audit](source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

**Theron JP source-analysis update (2026-12-03):** cold run 25 joined both
`$3809/$3810` TAI instructions to 4,570 independent destination writes; the
focused verifier passed three loops. Same-run BIN/LBA provenance and transfer
buffer meaning remain unknown, and the wrapper rejected handoff without BIOS
`$E11D` or a CD IRQ. Authentic state-only probe 18 joins selected skill-helper
fetches to bounded BaseRAM reads, but does not bind XP or rank semantics. See
the [run 25 report](source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run25-20261203.md),
[probe 18 report](source-lock/theron-disassembly/theron-jp-skill-display-memory-trace-probe18-20261203.md),
and [start-pose audit](source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

**Theron JP cold display update (2026-12-03):** run 9 records a Japanese
story-card at exact frame 2880, while run 6 records a dungeon-like display at
frame 5400. Both are emulator observations from authentic media; neither
passed the wrapper's handoff checks or proves gameplay, input effect, active
map, or party pose. Run 9's `run-path` filter covered only 2 of 30 required
I/O/RAM addresses and its decision trace reached its row cap. See the [run 9
report](source-lock/theron-disassembly/theron-jp-title-frame-cold-capture-run9-20261203.md),
[run 6 report](source-lock/theron-disassembly/theron-jp-pce-fast-frame5400-cold-capture-run6-20261203.md),
and [exact-frame guide](theron/THERON_EXACT_FRAME_SNAPSHOT.md).

**Theron native start-pose boundary (2026-12-03):** Track 02 level data does
not establish the retail party-start coordinate or heading. The native loader
labels its first-floor selection as a fallback, and runtime-entry admission
requires `RUNTIME_CAPTURE` pose provenance. Keep native entry gated until a
source-bound pose is established. The December 3 JP cold locator run adds no
locator-read evidence: its observer watched instruction PC `$6A99`, which is a
data-table address, and collected zero hits. The cold capture was also rejected
before game handoff; the zero PC rows do not establish whether the table was
read. See the [source-pose audit](source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md)
and [locator run 1 report](source-lock/theron-disassembly/theron-jp-map-locator-cold-capture-run1-20261203.md).
Static target-copy candidates at `$5D5C/$5D5F` and `$C160` have since been
compared against the authentic projection, but runtime MPR/source ownership
and pose semantics remain unproven; see the [target-copy audit](source-lock/theron-disassembly/theron-jp-candidate-reader-static-target-copies-20261204.md).

**Theron item-use status (2026-12-02):** in-dungeon `USE_ITEM` reaches the
Theron facing-cell door attempt. The original T900 held-item consumer and
retail door actuator remain unbound; normal Theron dispatch bypasses the shared
M11 DM1 item-use routine. Authentic JP input coverage proves pickup,
selection, and drop only. See the [routing boundary report](source-lock/theron-native-use-item-routing-boundary-20261202.md).

For Theron implementation and capture details, use the concise
[capture-readiness summary](theron/THERON_CAPTURE_READINESS.md); the dated
startup runs below are history and should not be read as complete parity.

**Theron D365 trace (2026-12-03):** authentic cold run 14 joined the `$D365`
`CMP #$FF` to a same-event `$20C9=$02` BaseRAM read and observed the not-taken
successor `$D36B`; the wrapper and three verifier loops passed the D365 join.
It rejected the full handoff: BIOS `$E11D`, CD IRQ, game dispatch and loader
TII were absent. This is a bounded instruction/operand trace only;
source-copy identity, gameplay, and native parity remain unverified. See the
[run 14 report](source-lock/theron-disassembly/theron-jp-d365-follow-cold-run14-20261203.md),
[tool contract](source-lock/theron-disassembly/theron-jp-d365-follow-trace-tool-20261203.md),
and [run 11 boundary](source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-consumer-run11-20261203.md).

**Latest Theron JP D334 trace (2026-12-03):** authentic cold UP run 8 joins the taken `$D52C BNE $D534`, `$D534 STA $C8` with A=`$FF`, a direct BaseRAM receipt writing logical `$00C8` / physical `$1F00C8`, and the expected `$D536` fetch in shared events 1424716–1424719. The V5 observer ended `d4ec_descriptor_d534_store_dispatched route=bcc_direct`. All 24 scheduled events were read at following controller polls, which proves polling only. A source audit found direct zero-page reads through `HU_Page1` bypassed the general consumer hook; the reference-only observer was rebuilt on TRV2. A later opcode audit found SET `$F4` directly reads `HU_Page1[HU_X]`; its capture-only hook and fixture now cover that path. Authentic cold run 11 recorded `$D528` pointer-byte reads at physical `$1F00C5/$1F00C6`, confirming the direct-page hook on real runtime data. Run 12 hit the 1,048,576-read ceiling before its retained `$D534` writes. Run 13 ended before its `$D534` writes. Run 14 used the rebuilt SET `$F4` observer in a 600-second authentic capture: exact-range consumer coverage retained one initial read, recorded no later `$1F00C8` reads through the final `$D534` write at event 4,539,519, and did not truncate. The broader consumer stream truncated at unrelated offset `$0241`; this remains bounded evidence for that capture route, not a global semantic claim. BIOS `$E11D`, CD IRQ, complete CD-to-RAM receipts, and accepted transition are still absent. Gameplay meaning, input causality, loaded-source identity, and native parity remain open. See the [run 14 report](source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run14-20261203.md), [run 13 report](source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run13-20261203.md), [run 12 report](source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run12-20261203.md), [run 8 report](source-lock/theron-disassembly/theron-jp-d334-cold-up-run8-20261203.md), [direct-page observer note](source-lock/theron-pce-fast-direct-page-consumer-read-20261203.md), [observer contract](source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md), and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Latest `$D349` trace result (2026-12-02):** an authentic cold UP capture
applied and read back all 24 scripted inputs, then filled the status-aware
8,192-row follow window at `$5145`. It ended `status=row_limit` without
`$D334/$D337` or the branch successor. Its wrapper timed out without `$E11D`
and rejected the package. The post-cap event gap does not bound the missing
instruction count. See the [run 4 report](source-lock/theron-disassembly/theron-jp-d349-up-cold-run4-20261202.md),
[tool contract](source-lock/theron-disassembly/theron-jp-d349-follow-trace-tool-20261202.md),
and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**D4EC static disassembly and bounded runtime (2026-12-03):** authentic JP Track 02 bytes confirm
the `$D4EC-$D615` routine at seven byte-identical source locations. It branches
on `$290D` and `$DB`, and a later shared helper clears `$2912` before calling
`$D2F9`. Run 5 observed the `$290D=$02` route through BCC to `$D515` and the direct
`$D534` join, but did not execute `$D4F5 LDX $DB`; this does not identify
the loaded copy or prove gameplay semantics. See
the [disassembly report](source-lock/theron-disassembly/theron-jp-d4ec-cold-callee-disassembly-20261203.md)
and [Theron TODO](../TODO-theron.md#2026-12-03--join-the-d534-store-to-baseram-run-8).

**Historical D334 V2 continuation (2026-12-03):** an authentic cold JP UP capture
verified the `$D339-$D341` path, the not-taken `$D341` branch, `$D343 → $D3BC`,
and `$D4EC` call entry. The independent input verifier accepted all 24 events.
The full wrapper remains rejected without BIOS `$E11D`, CD IRQ, and the complete
CD-to-game handoff. This does not establish source-copy identity, field
semantics, input causality, gameplay effect, or native parity. See the [run 3
report](source-lock/theron-disassembly/theron-jp-d334-cold-up-run3-20261203.md),
[tool contract](source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md),
and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Historical D334 V1 consumer-follow result (2026-12-03):** an authentic cold JP UP
capture joined the `$D349` write of `$10` to physical `$1F0912`, the following
`$D334` read of `$10`, the `$D337` BNE with lazy `HuCPU.ZNFlags=0`, and the
immediate `$D339` fetch. The input verifier accepted all 24 events. The full
wrapper rejected the package because BIOS `$E11D`, CD IRQ, and a complete
CD-to-game handoff were absent. This does not identify the loaded one of seven
identical source copies, assign gameplay meaning, prove UP causality, or
establish native parity. See the [capture report](source-lock/theron-disassembly/theron-jp-d334-cold-up-run2-20261203.md),
[observer contract](source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md),
and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Latest JP first-person cold input receipt (2026-12-02):** three authentic
JP Rev. 1 cold PCE Fast replay loops verified all 23 scripted inputs at
following matching reads, including four non-System-Card poll witnesses at
the observed `$44C1/$44D2` game-region sites. This is input-poll evidence, not
a complete handoff or gameplay effect. The zero-preview state remains
rejected by default. See the [poll receipt](source-lock/theron-disassembly/theron-jp-first-person-cold-input-poll-receipt-20261202.md).

**Map-reader verifier update (2026-12-02):** source matching now rejects
MODE1/2352 headers, trailers, and candidates crossing a 2048-byte payload
boundary. Three authentic-JP-media test loops revalidated the static
`$5999/$599D/$C208` candidates. Loaded-source ownership and gameplay remain
unproven. See the [projection report](source-lock/theron-disassembly/theron-jp-map-reader-payload-projection-verifier-20261202.md).

**Latest authentic JP operand recapture (2026-12-02):** v2 passed three source/branch verifier loops for 1,237 compare joins and 74 pointer reads. The full package was rejected after 8/11 inputs and still lacks the `$E11D` game handoff. See the [capture report](source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-v2-capture-20261202.md).

**Earlier state-only pointer/input follow-up (2026-12-02):** three mouse replays and a Button I replay used an emulator-generated save. Their pointer sidecars hit the 20,000-event cap, the retained `$D1BE/$D1DD` reads did not vary with scripted input, and no `$D515->$D530->$D588` path was observed. This adds no pointer/click or gameplay evidence. See the [capture report](source-lock/theron-disassembly/theron-jp-state-only-pointer-input-follow-up-20261202.md).

**Later sampled pointer replay (2026-12-02):** a state-only follow-up
completed all 41 scripted mouse-device updates and retained 2,472 sampled
`$D220` rows without truncation. Four watched pointer-RAM writes remained
unchanged. The generated state lacks cold CD-to-RAM provenance and reports
`transition=missing`; this adds no mouse semantics, gameplay, or native-parity
claim. See the [capture report](source-lock/theron-disassembly/theron-jp-state-only-d220-sampled-mouse-capture-20261202.md).

**Latest JP state-only map-reader follow-up (r20, 2026-12-02):** both input
reads passed, and 90 `$AEC0-$AEC2` reads matched their latest preceding
same-byte writes. Three analyzer invocations produced identical output. The
full reference package was rejected without indexed `$40E1`; active-map,
pose, movement, and renderer semantics remain open. See [capture readiness](theron/THERON_CAPTURE_READINESS.md)
and the [r20 report](source-lock/theron-disassembly/theron-jp-map-reader-caller-scratch-observer-20261202.md).

**Earlier cold JP first-person checkpoint (2026-12-02):** an authentic-media PCE
Fast run reached the Akutuba first-person HUD and generated a 230,518-byte
state with a zero-sized preview. The normal Firestaff inspector rejects it;
the new explicit diagnostic option reads it for source analysis only. The
Akutuba source span appears at HuC CD RAM `$0E891D` on page `$74`, mapped by
saved MPR slot 3. Its input trace hit the read cap before event frame 3300,
and the consumer verifier rejected that package; a later run passed a scoped
poll-consumption check. This adds no accepted save, verified handoff,
active-map binding, gameplay effect, renderer, or parity evidence. See the
[source-bind report](source-lock/theron-disassembly/theron-jp-first-person-empty-preview-state-source-bind-20261202.md)
and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Earlier JP System Card decision baseline (2026-12-01):** schema v3 completed without truncation at 3,893 rows across 16 PCs. The separate v6 bootstrap-follow run reached its 8,192-row cap at BIOS `$FCC2` after `$4046`; 2,081 fetched windows in `$4000-$40E3` match authentic JP Track 02 and MPR2 mapping. The return-follow capture source-mapped `$EC05 → $2CCA → $2CD1 → $4000` and joined that target to a same-run bootstrap receipt. `$E209` and `$E11D` remain unobserved, and the return-follow capture failed the frame-2,880 guest-input gate. The P field cannot resolve lazy N/Z outcomes at `$E1C4/$E1EA`. This is source-matched reference execution, not a verified game handoff or gameplay. See the [decision/return-follow report](source-lock/theron-disassembly/theron-jp-syscard-decision-v3-cold-capture-20261201.md) and [v6 capture report](source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md).

**Previous JP bounded return-follow capture (2026-12-02):** run 4 verified every sector of the authentic MODE1/2048 ISO against the raw Track 02 projection, then source-mapped 45 return-follow rows through `$EC05 → $2CCA → $2CD1 → $4000` and joined the target to the same-run bootstrap trace. The broad decision trace and target-follow trace still hit their 8,192-row caps. The branch sidecar recorded 1,237 `$E1C4 → $E1C6` and 74 `$E1EA → $E1EC` successors, with no `$E11D` successor; the capped decision stream prevented the joined verifier from passing. The input gate rejected frame 2,760. This is not a verified handoff, launch, gameplay, or T900 result. See the [run 4 report](source-lock/theron-disassembly/theron-jp-bounded-return-follow-run4-20261202.md) and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Latest JP bounded return-follow capture (2026-12-02), run 7:** the authentic ISO passed raw Track 02 projection verification. The 1,311-row decision/successor join and 45-row `$EC05 → $2CCA → $2CD1 → $4000` return-follow join passed. All 11 scripted events were applied and read by System Card polls; zero non-System-Card polls were observed. The complete capture remains rejected: `$E209`/`$E11D`, CD IRQ callbacks, and game-owned handoff were absent. This establishes BIOS input consumption only, not game input, launch, gameplay, or T900 semantics. See the [run 7 report](source-lock/theron-disassembly/theron-jp-bounded-return-follow-run7-20261202.md) and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Earlier JP operand trace (run 2, 2026-12-02):** the corrected authentic trace passed 1,237 `$E1C2` comparison joins; exclude the 74 historical `$E1E8` scan rows, which used invalid `pointer + Y` for opcode `B2 EC` (`LDA ($EC)`). The current observer/verifier have been corrected in v2; CI passed for the corrected implementation at its code-tested revision; an authentic v2 capture now verifies 1,237 compare joins and 74 pointer reads in three loops. The full wrapper rejected that run after only 8 of 11 inputs, and game handoff remains open. The full cold capture was rejected: only 10 of 11 inputs were emitted, and `$E209`/`$E11D`, CD IRQ, the game-owned poll, and handoff were absent. Run 7 was followed by callback run 1, a newer reference capture. Neither established a game handoff. See the [run 2 report](source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md), [trace contract](source-lock/theron-syscard-branch-successor-trace-tool-20261202.md#optional-exchange-operand-observer), and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Theron capture-tooling update (2026-12-02):** the standard cold-capture wrapper now exposes the bounded `$E206 → $EC05` System Card return-follow trace as an opt-in route. Its retained authentic v2 sidecar was reverified against the JP Track 02 BIN, System Card image and same-run bootstrap-follow receipt in three TRV2 loops; 45 source-mapped rows join `$EC05 → $2CCA → $2CD1 → $4000`. This makes the reference capture reproducible but does not close the missing `$E209`/`$E11D` handoff or guest-input gates. See [capture readiness](theron/THERON_CAPTURE_READINESS.md) and the [Theron TODO](../TODO-theron.md#2026-12-02--expose-the-bounded-system-card-return-follow-trace).

**Theron native JP input update (2026-12-03):** the native Linux Debug SDL suite passed three loops against authentic JP Rev. 1 Track 02. It checks keyboard and Button II movement/turn routes, keypad 1/3 turns while Button II is held, mouse-panel movement and actions, touch movement/turn, and pickup/select/drop of the source-backed wooden shield with expected party state and debug receipts. The US SDL input and BRAM Continue controls also pass three loops. This verifies bounded native routing, not retail PCE input sampling or full gameplay parity. See the [JP event-loop report](source-lock/theron-native-jp-sdl-input-events-real-media-20261203.md), [JP item transaction](source-lock/theron-native-jp-sdl-item-transaction-20261202.md), and [US SDL report](source-lock/theron-native-sdl-input-real-media-20261101.md).

**Theron branch-successor tooling (2026-12-02):** run 7's earlier v1 scope passed its 1,311-row decision/successor join and 45-row return-follow join. Callback run 1 passed scoped decision (2,625), branch-successor (1,314), return-follow (45), bootstrap, status, callback-state, and I/O/RAM checks individually. Its operand verifier reported 1,311 rows, but exclude the 74 historical `$E1E8` scan rows: opcode `B2 EC` is `LDA ($EC)`, without Y indexing. Only 1,237 `$E1C2` compare joins retain scoped evidence. The corrected v2 observer/verifier use the pointer address; CI passed for the corrected implementation at its code-tested revision; an authentic v2 capture now verifies 1,237 compare joins and 74 pointer reads in three loops. The full wrapper rejected that run after only 8 of 11 inputs, and game handoff remains open. The trace observed `$E166 → $E168`, `$E16B → $E16D`, and `$E166 → $E176`; all 11 inputs reached System Card polls and none reached a non-System-Card poll. After a stale verifier copy was corrected, the scoped validators passed individually, but the full wrapper was not rerun. `$E209`/`$E11D` and a game-owned poll remain absent, so no handoff is established. See the [callback run 1 report](source-lock/theron-disassembly/theron-jp-syscard-callback-branches-run1-20261202.md), [capture readiness](theron/THERON_CAPTURE_READINESS.md), and [trace contract](source-lock/theron-syscard-branch-successor-trace-tool-20261202.md).
**Earlier JP operand trace (run 2, 2026-12-02):** 1,237 `$E1C2` compare rows joined source-checked decisions. The 74 `$E1E8` scan rows are invalid because the observer used `pointer + Y` for opcode `B2 EC` (`LDA ($EC)`). Ten emitted inputs were verified at BIOS polls, but the eleventh was not emitted. The full capture remains rejected: `$E209`/`$E11D`, CD IRQ, and game-owned polling were absent. See the [run 2 report](source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md), [trace contract](source-lock/theron-syscard-branch-successor-trace-tool-20261202.md#optional-exchange-operand-observer), and [TODO](../TODO-theron.md#2026-12-02--capture-operands-for-the-jp-system-card-response-branches).


The preceding functional revision `e70c460d` had successful GitHub Actions main CI run
[`40487479502`](https://github.com/yeager/firestaff/actions/runs/40487479502)
and Pages deployment run
[`40487479478`](https://github.com/yeager/firestaff/actions/runs/40487479478)
completed successfully after PR #142 merged. These checks establish that
revision's build, test and documentation deployment status; they do not
establish that all five games are playable. The original-media startup sweep
below is dated history and has not been rerun at that revision.

On 2026-10-20, the current `main` commit `f97398d8` passed another local
original-media startup sweep. DM1 passed the Atari ST 1.2, Amiga 3.6, English
DOS and FM Towns native CLI suites. Its mixed-library M12 test selected
FM Towns automatically and reached authenticated first runtime frames for
Atari ST, Amiga and DOS. CSB passed the Amiga, Atari STX and FM Towns native
CLI suites, including Atari's source C200 entrance event and the FM Towns
English `MINI.DAT` party. The DM1, CSB and DM2 return-to-menu matrix also
passed its configured original-media sessions, including availability
rescans, direct-CLI exit behavior, return during rescans, and discovery after
adding or removing media. `firestaff_cli_game_option_forms` passed its normal
no-game startup guard and CLI spelling checks. These runs use SDL dummy
video/audio and local original archives; they verify bounded startup and
launcher behavior, not native display, sound output or full visual parity.

Also on 2026-10-20, fresh isolated configurations started the application
without `--game` against a shared root containing only links to the installed
original DM1, CSB and DM2 data. The normal M12 main-menu keyboard flow selected
each game and reached its real-data runtime: DM1 selected FM Towns and loaded
HoC map 0 at (1,3); CSB selected FM Towns and loaded its `MINI.DAT` party on
map 4 at (22,18); DM2 selected FM Towns, completed all 225 original title
frames, reached the first champion on map 0 at (1,8), and accepted a turn.
The logs began with `startup game=none mode=menu` and recorded each actual
M12 game handoff. These SDL dummy sessions verify the previously untested
no-CLI-game main-menu selection path and bounded runtime entry, not native
presentation or audio output.

## Status terms

| Status | Meaning |
|---|---|
| **Playable** | Original data reaches normal gameplay through a maintained runtime gate. |
| **Verified route** | Authentic media is read and a bounded startup, New Game or gameplay route is tested. |
| **Data path** | The format or media is admitted and source-locked, but end-to-end gameplay is not proven. |
| **Preservation** | The edition is documented or retained as reference only. It cannot select a normal game route. |
| **Unsupported** | The platform is outside the game's Firestaff support matrix. |

On 2026-10-08, the current `main` commit `5126347d` passed a focused local
startup/menu revalidation against supplied original media: DM1 Amiga v2.0
(`dm1_v1_amiga_v20_archive_cli_boot`), CSB Atari ST
(`csb_v1_atari_original_archive_cli_boot`), and DM2 FM Towns
(`dm2_v1_fmtowns_native_cli_boot`). The real-media return-to-menu regression
(`return_to_menu_rescans_dm1_csb_dm2_real_media`) passed all four configured
routes and rediscovered DM1, CSB and DM2 after each return. The empty-data menu
flow (`m12_startup_menu`) also passed its DM1/CSB/DM2 missing-media checks.
These tests ran on Mac16,10 with headless SDL; they do not verify native M5
HiDPI presentation or input.

On 2026-10-10, `dm2_v1_fmtowns_native_cli_boot` was run directly against the
installed original FM Towns ZIP after CTest's configured archive path skipped
the case. Bare `--game dm2` and M12 both selected FM Towns; its New Game menu
matched the source RGB digest, and ordinary main-loop input reached the first
party. This remains headless startup evidence, not physical M5 parity.

On 2026-10-12, the complete `dm2_v1_fmtowns_native_cli_boot` test passed
against the installed original FM Towns package on Mac16,10 in 346 seconds.
It checked bare CLI and M12 AUTO selection from the full data root, completed
all 225 TWANIM frames by 40 seconds, compared the presented New Game menu
pixels with the decoded original `TITLE/0/4` RGB digest, and drove New Game to
the first champion on map 0 through both direct CLI and M12. The normal-loop
runtime frame used the original graphics with zero core fallback draws. These
checks use SDL's dummy video and audio drivers; they do not verify a native
window, HiDPI input or audible playback.

The same day, `csb_v1_fmtowns_native_cli_boot` passed against the original
CSB FM Towns package in 110 seconds. It covered automatic and explicit F31
selection, keyboard and mouse start-menu routes, the original
`TITLE.ANM → SWITCHTW → CHTWE/CHTWJ → C004 Prison → MINI.DAT` chain, and the
authentic first party at map 4, (22,18), direction 2. Captures checked the
closed-door C28 palette composition in Original, Modern and Custom modes; the
1920×1080 FIT route also reached the same party. This uses SDL dummy output
and does not prove native HiDPI or audio parity.

Also on 2026-10-12, `dm1_v1_fmtowns_archive_cli_boot` passed against the
original DM1 FM Towns ZIP in 264 seconds. It exercised bare and explicit CLI
launch, English EDM and Japanese JDM selection through the start menu,
language-specific runtime admission and movement inputs, and the source-owned
Hall route through mirror selection and champion resurrection. SDL dummy
output establishes route and input behavior only; this run did not assess
visual, audible or native HiDPI parity.

`dm1_v1_m12_auto_multi_platform_menu` also passed against the installed
English FM Towns, DOS 3.4, Atari ST 1.2 and Amiga 2.0 archives. The mixed-data
M12 AUTO route selected FM Towns and reached its original Hall-of-Champions
runtime; the menu and direct CLI routes also selected each explicitly chosen
edition and reached its authenticated first runtime frame. This is startup
and route evidence with SDL dummy output, not native-display parity.

On 2026-10-12, both `dm1_v1_pc34_native_cli_boot` and
`dm1_v1_m12_auto_multi_platform_menu` passed again from commit `62793e3` against
the installed original media. The PC 3.4 test reached its first source-owned
runtime frame from the authentic retail ZIP and loose files extracted from
that ZIP in the test scratch area. The mixed-platform menu test discovered the
authentic FM Towns, DOS 3.4, Atari ST 1.2 and Amiga 2.0 editions, selected FM
Towns through AUTO, and verified bare CLI and explicit platform routes. The
tests took 255.74 and 88.10 seconds respectively. SDL dummy output verifies
startup routing and source identities, not native Retina presentation or
input.

`csb_v1_atari_stx_native_cli_boot` passed the same day against the original
Atari STX and campaign archive. It covered the retained Atari title, menu
keyboard and pointer paths, the original map-0 party pose and movement input,
the authentic two-champion recruitment route, and the normal M12-to-entrance
handoff. The runtime probes retained a nonzero source viewport receipt. SDL
dummy output does not establish native display or audio parity.

`csb_v1_amiga_native_cli_boot` passed against the original A31 ZIP in 67
seconds. It exercised both the A31M title/program route and A31E C03_GAME
handoff, Original and Modern startup/input paths, the full first-movement
input matrix, M12 launch and AUTO discovery of the original FTL Amiga package.
The runtime receipt retained a nonzero viewport hash. SDL dummy output does
not establish native display or audio parity.

`dm2_v1_dos_native_cli_boot` passed against the installed English DOS retail
ZIP in 73 seconds. It reached the source New Game menu through the normal M12
route and loaded the first party at map 0, (1,8), facing north. A presented
menu capture was checked for a populated multicolour source surface; the run
used SDL dummy video and audio and does not establish native display or audio
parity.

`dm2_v1_amiga_native_cli_boot` passed in 103 seconds against the original
Amiga ZIP→ADF data. The M12 keyboard and pointer paths reached the source
SWSH/TITL New Game screen and loaded the first map-0 party with zero fallback
draws; the presented runtime frame was nonblank, and the authentic movement
and action input matrix passed. SDL dummy output does not establish native
display or audio parity.

`dm2_v1_mac_native_cli_boot` passed in 168 seconds against the authentic
Macintosh retail ZIP. The normal loop completed the original `Title.MooV`,
opened New Game and mirror selection, reached runtime and accepted two moves;
the M12 route checked a scaled 1920×1080 host surface, and direct `--game`
Back exited the process instead of reopening the start menu. Its screenshot
checks are headless smoke checks, not native HiDPI or pixel-parity evidence.

The 2026-10-10 original-media return-to-menu checks also cover DM1 Atari ST
1.1 and Amiga 3.6. Each route reached its source-owned runtime, returned to
the launcher, and rediscovered DM1, CSB and DM2 from an isolated collection
root. Combined with existing checks, this closes headless return/rescan
coverage for DM1 DOS/Atari ST/Amiga/FM Towns, CSB Atari ST/Amiga/FM Towns, and
DM2 DOS/Macintosh/Amiga/FM Towns; it does not establish physical desktop
input or platform visual parity.

On 2026-10-12, commit `0b8f1f347` passed the complete local
`return_to_menu_rescans_dm1_csb_dm2_real_media` matrix against the installed
original-media collection in 1,188 seconds. The regression now also verifies
that SDL3 window-close requests cancel synchronous return scans, without
redrawing the launcher, for keyboard and mouse return paths. The focused
`asset_scan_access_denied` test passed with the authentic DM1 FM Towns archive
staged; it covers reporting an unreadable folder beside valid game data, a
same-process rescan after access is restored, and discovery on a fresh startup.
That permission test uses filesystem mode changes, not the native macOS TCC
privacy dialog. GitHub Actions run `38238388059` passed its full Linux, macOS
and Windows build/test matrix, including the SDL3 close-request regression on
all three operating systems. These results establish scan and launcher
behavior, not physical M5 HiDPI rendering, input, or game-specific visual/audio
parity.

## Latest real-media revalidation

On 2026-10-31, the current `main` commit `17f9c2e41` passed a fresh
real-media startup sweep. `firestaff_cli_startup_diagnostics_real_media`
passed for all five games in 160.57 seconds. The three Swedish scan tests
passed for DM1 PC34, CSB FM Towns and DM2 FM Towns, covering explicit and
saved language selection in direct launch and the no-game menu. Both
unsupported-platform CLI gates also passed before renderer startup.
`m12_main_menu_game_selection_real_media` passed in 488.23 seconds against the
installed original-media collection. It verified keyboard selection for all
five game cards, authentic-media handoffs and the Nexus/Theron pointer cases.
The separate priority-game pointer test passed in 34.10 seconds for DM1, CSB
and DM2, and the scan-in-progress pointer test passed in 32.61 seconds. The
menu cases checked source hashes around the selected media. Together these
tests cover keyboard and mouse game-card selection for all five games, plus
the priority games' platform choices and deferred selection during scanning.
GitHub Actions run
[`41214887945`](https://github.com/yeager/firestaff/actions/runs/41214887945)
passed for this commit. These checks establish bounded CLI and menu startup
routes only. They do not establish full gameplay or native display/audio
parity, and Nexus remains gated before playable runtime.

After PR #233 merged, the updated `main` commit `a1f7901f5` passed a fresh
priority-game M12 selection test in 188.82 seconds. The menu pointer routes
for DM1, CSB and DM2 passed in 30.48 seconds, and the corresponding
scan-in-progress selection routes passed in 27.08 seconds. All cases used the
installed original-media collection and verified bounded game handoffs. They
do not establish full gameplay or visual parity. GitHub Actions run
[`41216993783`](https://github.com/yeager/firestaff/actions/runs/41216993783)
is the cross-platform verification for the merged revision.

On 2026-10-31, `firestaff_cli_startup_diagnostics_real_media` passed in
171.94 seconds against the installed original-media root. The test checked
CLI startup diagnostics for DM1, CSB, DM2, Nexus and Theron. The separate
`m12_main_menu_game_selection_real_media` test passed in 435.08 seconds and
checked keyboard and pointer game-card selection and launch handoff for all
five games. These tests cover launcher and bounded startup routes; they do not
establish complete gameplay or visual/audio parity, and Nexus remains
capture-gated at its Saturn title.

The same day's `dm2_v1_mac_extracted_native_cli_boot` passed in 210.37 seconds.
It exercised DM2 Macintosh direct CLI launch, selected-game menu launch and
first-run game discovery from a ZIP made in test scratch from the supplied
authentic extracted Mac files, including their AppleDouble sidecars. The ZIP
retained the original file bytes and was not presented as a reconstructed CD
image. Hash checks confirmed that the supplied files remained unchanged.
These checks prove the tested bounded Macintosh startup routes, not complete
Macintosh sound or gameplay parity.

The same day's primary-platform startup matrix passed for DM1 DOS PC34,
Atari ST 1.1, Amiga 3.6, FM Towns and Apple IIGS; for CSB Atari ST, Amiga 3.5
and FM Towns; and for DM2 English/French DOS, Amiga and FM Towns. The tests
used the installed original-media collection and exercised the maintained CLI
and start-menu routes. The FM Towns DM1 test was repeated after one sampled
door-frame interval measured 61 ms against its 60 ms per-frame ceiling; the
test now allows up to 65 ms of host scheduler jitter while retaining its
45 ms minimum and 1,450–1,800 ms total-door-duration bounds. The repeated test
passed. Authentic Amiga 2.0 German media also exposed a false F0906/F0907
admission check: ReDMCSB's MEDIA441 compiles that check for A20E, A20F and A21E,
not A20G/A22G. After correcting the edition gate, German A20 direct CLI, M12
start-menu and first-Hall checks passed; neighboring A20 English/French, A21/
A22 English, A22 German and Amiga 3.6 startup checks passed as well. These
bounded routes do not establish visual, audio or complete gameplay parity.

On 2026-10-28, `test_m12_main_menu_game_selection_real_media.sh` passed
against the current working tree and the installed original-media root. It
verified keyboard and mouse selection for all five game cards, plus default-
root menu handoff for DM1, CSB, DM2, Nexus and Theron. These card and handoff
receipts do not claim that every selection reaches a playable runtime: Nexus
remains capture-gated at its Saturn title. The 2026-10-27 first-runtime matrix
and reproduction details remain in the [five-game startup
analysis](STARTUP_SUPPORT_GAP_ANALYSIS.md#latest-local-real-media-menu-check-2026-10-27).
The SDL dummy run does not establish native-display, audio or physical-input
parity.

Recent reports of DM1/CSB input and presentation faults and DM2/FM Towns
palette/menu/dungeon faults remain open parity work until they are reproduced
against matching original media and resolved with source or capture evidence.
A green launch test below is therefore not a substitute for visual, audio,
input or campaign parity.

On 2026-10-27, the local startup sweep ran against `main` snapshot
`f6c7ad006` before unrelated Theron commits were merged. DM1 passed
`dm1_v1_pc34_native_cli_boot`,
`dm1_v1_atari_st_archive_cli_boot`,
`dm1_v1_amiga_v20_archive_cli_boot`, and
`dm1_v1_fmtowns_archive_cli_boot` for English and Japanese routes. CSB passed
`csb_v1_atari_stx_native_cli_boot`, `csb_v1_amiga_native_cli_boot`, and
`csb_v1_fmtowns_native_cli_boot`. DM2 passed
`dm2_v1_dos_native_cli_boot`, `dm2_v1_dos_fr_native_cli_boot`,
`dm2_v1_mac_native_cli_boot`, `dm2_v1_amiga_native_cli_boot`, and
`dm2_v1_fmtowns_native_cli_boot`. The initial Towns invocation skipped
because its source-menu RGB helper had not been built in the incremental
build directory; after building that test target, the same real-media test
passed. The original game archives were read in place and left unchanged.
These SDL dummy-driver checks establish the tested CLI/menu startup and
bounded runtime routes only; they do not close native display, HiDPI, physical
input, audible output, visual parity or complete-gameplay gaps.

On 2026-08-30 the local, non-CI DM2 regression set passed against supplied
archives without extracting or modifying them. It
covered `dm2_v1_dos_native_cli_boot`, `dm2_v1_dos_fr_native_cli_boot`,
`dm2_v1_dos_sksave_archive_menu_resume`,
`dm2_v1_dos_sksave_archive_menu_resume_matrix`,
`dm2_v1_amiga_native_cli_boot`, `dm2_v1_fmtowns_native_cli_boot`, and
`dm2_v1_mac_native_cli_boot`. The matrix proves the stated bounded launch,
menu, New Game/first-movement and DOS read-only resume routes only; it does
not promote untraced combat, cross-platform save writing, complete GUI or
pixel/audio parity to playable status.

The same local revalidation passed the DM1 and CSB native launch matrices
against their supplied original media.  DM1 covered PC/DOS, Atari ST, Amiga
and FM Towns archive routes, including nested original containers.  CSB
covered Atari ST, Amiga ZIP-to-ADF and FM Towns English/Japanese routes.  The
FM Towns CSB evidence now explicitly drives the original F31 chain
`TITLE.ANM → SWITCHTW → CHTWE/CHTWJ → C004 Prison → MINI.DAT`, then checks the
published live party pose and a source-owned turn.  These are bounded
real-media launch and first-gameplay checks only; they do not imply full
campaign, save, audio or pixel-capture parity.

On 2026-09-01 a follow-up run repeated the maintained real-media startup
routes after DM1 viewport ordering work. DM2 passed DOS, Amiga and FM Towns;
CSB passed Atari ST, Amiga and FM Towns. The checked tests are
`dm2_v1_{dos,amiga,fmtowns}_native_cli_boot` and
`csb_v1_{atari_stx,amiga,fmtowns}_native_cli_boot`. These results reaffirm
native, in-memory startup and bounded first-runtime behavior only.

On 2026-09-05 the CSB Atari ST, Amiga and FM Towns maintained real-media
routes were run again on the current tree: `csb_v1_atari_stx_native_cli_boot`,
`csb_v1_amiga_native_cli_boot`, and `csb_v1_fmtowns_native_cli_boot` passed.
The FM Towns Japanese selection was also run explicitly against its supplied
archive, traversing the same title, switch, prison and `MINI.DAT` route. This
is fresh evidence for in-memory startup and the first source-owned movement;
it is not a claim of complete campaign, save, audio or pixel parity.

The same 2026-09-05 revalidation passed DM2's maintained native launch matrix:
`dm2_v1_dos_native_cli_boot`, `dm2_v1_amiga_native_cli_boot`,
`dm2_v1_fmtowns_native_cli_boot`, and `dm2_v1_mac_native_cli_boot`. The
Macintosh route specifically covers the retail ZIP's native title, mirror
selection and observed input matrix. As elsewhere in this document, this is
bounded startup/runtime evidence rather than a complete parity assertion.

On 2026-09-09 the current native build was revalidated against only supplied,
unmodified game containers. `dm1_v1_fmtowns_archive_cli_boot` reached the
FM Towns `TMENU` → `EDM`/`JDM` handoff, entrance, English/Japanese input
matrix and a captured F20 frame. CSB passed
`csb_v1_atari_stx_native_cli_boot`, `csb_v1_amiga_adf_archive_cli_boot` and
`csb_v1_fmtowns_native_cli_boot`; the latter checks the C28 palette with the
C002/C003 closed-prison composition and the `MINI.DAT` map 4, party 22/18/2
bootstrap pose. DM2's real FM Towns media passed its title, gameplay and
corpus gates. Nexus passed real `TITLE.CG`/`MAPD` title admission and its
startup handoff gates. Theron passed Japanese raw track-02 intake, level-block
and later-dungeon gates, plus the Japanese CUE boot route. These are bounded
route receipts, not a claim of complete campaign, save, audio or pixel parity.

On 2026-09-29 the authentic startup smoke tests passed for DM1 PC 3.4 DOS,
DM1 Atari ST, CSB Atari ST and DM2 Macintosh. The DM1 PC 3.4 normal start-menu
route now also records that it selected the source-owned `GRAPHICS.DAT` C001
intro and completed all 23 `TITLE.C` F0437 steps before entering runtime.
`dm2_unsupported_platform_cli` passed its PC-9821 alias-rejection checks and,
with the supplied Japanese archive present, confirmed that automatic discovery
and the start menu do not launch it. These are bounded startup results; they
do not establish full presentation, audio or campaign parity.

The focused DM2 Macintosh movie-runtime test also passed against the supplied
retail ZIP with the full `Title.MooV` running at its per-sample QuickTime
deadlines. It checks the source-derived total duration and that the startup
menu is ready at EOF, closing the prior test gap that fast-forwarded the title
after checking only its opening frames. SDL dummy output does not prove native
window pacing or audible playback.

The authentic FM Towns CSB EN/JA handoff tests also ran with SDL's dummy audio
driver. Both verified that C0_MUSIC_ENTRANCE resolves to physical CD-DA track
02 and that its selected CUE/IMG PCM reaches an active, unpaused audio stream
after the original Game-program handoff. This verifies source selection and
queue acceptance, not audible hardware or retail sound parity.

## Dungeon Master

| Platform | Status | Current scope | Open boundary |
|---|---|---|---|
| PC DOS 3.4 | **Playable** | The supplied English distribution ZIP is consumed in memory: direct CLI, start-menu handoff and a native movement step all bind `dungeon-master/dmaster/DATA/GRAPHICS.DAT` (MD5 `fa6b1aa29e191418713bf2cda93d962e`) through the admitted IMG3 decoder. V1 startup, menus, viewport, HUD, input, combat and saves use matching original data. | Broader original-vs-Firestaff capture and V2 finished material. |
| PC DOS French SFX | **Playable from ZIP or extracted files** | The authenticated repack `Dungeon-Master_DOS_FR_EUDATA.zip` reaches the first runtime frame through direct CLI and M12 start-menu launch, admits the original `IMG3` handoff and advances one native movement step. The same authentic `EUDATA` also works after manual extraction. Its supplied `DMSAVE.DAT`/`.BAK` pair completes a source-backed F0435 → F0433 → F0435 round trip against the original `DUNGEON.DAT`, preserving party, C03/C04 timeline and active-group state. | The original RAR 2.0 wrapper remains unsupported and must be repacked or manually extracted. |
| Atari ST | **Verified route** | Native ST/STX media is read in RAM. The supplied English 1.0a, English 1.2, German 1.2 and French 1.3 archive routes reach the bounded runtime through direct CLI and start menu; each selected `GRAPHICS.DAT` is hash-locked. The supplied preservation collection is read as `ZIP → ZIP → STX` and admits only its `[!]` original member, including its release-specific `DUNGEON.DAT` identity; cracked siblings remain excluded. The menu receipt reports the admitted `DMCSB1` Atari decoder only after its original graphics and dungeon pair bind. | Complete gameplay parity and original-media capture. |
| Amiga 2.0 English/French/German | **Verified route** | The supplied preservation ZIP → original ZIP → ADF route is read in RAM. English is hash-locked at `GRAPHICS.DAT` MD5 `6a2f135b53c2220f0251fa103e2a6e7e`; French and German original ADFs are hash-locked before being repacked byte-for-byte as ZIP for the product's ZIP/ADF readers. All three languages reach the bounded native runtime through direct CLI and M12 start-menu handoff with the selected original title, entrance and paired dungeon. The supplied HD package (`Dungeon Master (1988)(FTL)[HD].zip` → ADF) also reaches runtime. The original save-disk `DMGAMEG.DAT`/`.BAK` is authenticated in memory through its Amiga-specific F0435 parts and F0434 dungeon checksum; it stays separate from PC34 data. | Format-specific save-world materialization, broader gameplay, Amiga-specific presentation/input ownership and capture parity. |
| Amiga 2.1/2.2 English | **Verified route** | The original Amiga software archive's ADF members are hash-checked and repacked byte-for-byte as ZIP for transport. Both editions reach `dm1-runtime` through direct CLI and M12 start-menu launch after their native F0437 title and F0441 entrance sequences; the paired original dungeon binds to the authenticated owner. | Broader gameplay and complete presentation/input parity. |
| Amiga 2.2 German | **Verified route** | The original 910,058-byte ADF member is hash-locked at SHA-256 `5abc4f549941eed4e6af48bd52d348212b38b0a17fd3e83609c8aaabc2e4cd73`, then exercised through ZIP transport and direct disk selection. CLI and M12 routes complete native F0437/F0441 startup and reach the first runtime pose. | Original emulator frame alignment, broader gameplay, audio and complete presentation parity. |
| Amiga English Demo | **Verified route** | The supplied original demo archive reaches the first Hall runtime frame through direct CLI, the M12 no-game picker, and loose-file M12 discovery. The real-media test checks the original graphics and dungeon identities and confirms the supplied files remain unchanged. | The demo's original campaign limit; this route does not establish retail-edition gameplay parity. |
| Amiga 3.6 English/French/German startup | **Verified route** | The authentic original ZIP is hash-locked at `GRAPHICS.DAT` MD5 `7f9458e4a3972d06e649a6fa85a7f34b`. English direct CLI archive and discovered-directory routes, plus M12 start-menu handoff, reach the first runtime pose through the authenticated A36 entrance path. The original-media regression also starts French and German through direct CLI `--lang`, selecting the exact `DUNGEONF.DAT` or `DUNGEONG.DAT`, and through M11 runtime/M12 handoffs from loose files and ZIP; wrong-language files are rejected. Tests cover the native C696 zones, all 64 two-pixel door steps, fifteen driver palette steps and the G2004 English/French/German graphics map. Seven original localized bitmap payloads are verified; three mappings currently have index-level evidence only. | Original emulator frame alignment, audible hardware output, wider gameplay and complete presentation parity. |
| Additional Amiga media formats | **Data path** | The supplied software archive includes the official SPS IPF 3.6 image and unofficial IPF variants. Current end-to-end startup proofs cover the identified ADF/ZIP editions; these protected-track IPF images are not yet admitted by the native Amiga media path. | Bounded IPF decoding, protection-aware media validation and startup proof against the original SPS image. |
| FM Towns | **Verified route** | The supplied JA/EN original ZIP reaches `dm1-runtime` through direct CLI and start menu only after the native `TMENU.INF` selection and selected `EDM.EXP`/`JDM.EXP` receipt validate. The boot receipt publishes that selected program and its MD5 alongside the authenticated FM Towns graphics receipt. | Wider gameplay, executable/CD-audio parity and capture proof. |
| Apple IIGS 2.0/2.1 English | **Verified route** | Original ProDOS media binds `GRAPHICS.GAME`, `DUNGEON.GAME`, the edition-specific `DUNGEON.MASTER` and `SYSTEM/START` to one disk. `test_firestaff_iigs_cli_real_media.sh` covers direct CLI, AUTO platform selection, the original title and mouse-gated entrance for both editions. `test_m12_main_menu_game_selection_real_media.sh` selects each edition from the no-game launcher and requires its first native runtime frame. `m11_dm1_iigs_startup_real_media` covers bounded HoC movement and selected native interactions. These routes use SDL dummy video/audio. | Complete campaign and interaction coverage, native display/input behavior, audible hardware output and visual parity. |
| PC-9801 | **Preservation** | Japanese floppy provenance is documented. | No Firestaff runtime route. |
| X68000 | **Unsupported** | Not part of the DM1 support matrix. | None planned in the current target. |

## Chaos Strikes Back

| Platform | Status | Current scope | Open boundary |
|---|---|---|---|
| Atari ST | **Verified route** | Native STX title, 50 Hz `ANIMATE.SCR`/`ANIMATE.DAT` title path, FTLCODE handoff, first runtime HUD/viewport frame and start-menu CLI route are tested against supplied campaign media. The Atari presenter emits a nonzero FNV-1a receipt for its completed source-owned 224×136 indexed viewport; the full start-menu path reaches live gameplay at map 0, (9,0), facing south. ReDMCSB confirms the authentic new-game party is empty; an original-media CLI probe verifies one northward step to (9,1), but not a normal paced route to a mirror or successful champion recruitment. The supplied Atari save disk has no campaign save files. This remains separate from the PC F0128 session gate. The supplied nested retail archive is read directly as ZIP → ZIP → STX in memory; its `GRAPHICS.DAT` is hash-locked. The French preservation ZIP route was previously verified, but the archive is currently absent from the configured user data directory, so its CTest is skipped. | Normal paced campaign navigation, Champion Hall/party interaction, restored French-media verification, and capture parity. |
| Amiga | **Verified route** | Native A31E, A31M and A33M ZIP → ADF routes read graphics, dungeon and required launcher/language programs in RAM. A31E verifies `APPB.FTL` / `BJELoad_R` and reaches `csb-entrance-0`; A31M/A33M bind `TITL.DAT` beside the selected graphics file, whether the receipt is a virtual ADF member or an installed AmigaDOS directory, then use the source language-selection route to `APPB.FTL` / version-specific `KAOS.FTL`. A33M's distinct C03_GAME digest is hash-locked; original-media tests cover CLI ZIP → ADF, loose-folder CLI, and the ZIP-backed M12-to-M11 route through language choice and runtime. The F0107 wall-ornament path uses source MEDIA720 scale selection and type-0/type-7 anchors decoded from authentic Amiga Graphics.DAT item 696; focused checks validate real-data parsing and anchor values, not the final framebuffer. A31M/A33M SWSH parsing also verifies the authentic palette, logo and sample data. | Matched original frame; palette/light, alcove and inscription appearance; floor trapdoor visibility; native intro timing and audible output; full campaign, save and visual parity. |
| FM Towns | **Verified route** | English/Japanese native packages have separate data, startup, Utility Disk and input paths. The authentic F31 title runs through `SWITCHTW`, the selected `CHTWE`/`CHTWJ` Game owner and the visible C004 Prison transition before `MINI.DAT` publishes its live party pose; the first source-owned turn is tested in both languages. Start-menu launch reports the source-bound `TITLE.ANM` palette/frame handoff and nonzero frame hash; an explicit F0435 save instead reports its verified C03 executable handoff. | Wider gameplay, Champion Editor and CD-audio parity. |
| PC-9801 | **Unsupported** | Preservation reference only. | None. |
| X68000 | **Unsupported** | Preservation reference only. | None. |

## Dungeon Master II: The Legend of Skullkeep

| Platform | Status | Current scope | Open boundary |
|---|---|---|---|
| DOS | **Verified route** | English and French retail ZIPs have separate authenticated GDAT identities and native launch paths. English reaches a presented first runtime frame through M12 → MVE → New Game; French now reaches its initial party through that same ordinary start-menu route, with its source movement checked in a separate direct probe. All eight supplied `data/sksave0..3.{dat,bak}` members resume through the native start-menu route directly from the English distribution ZIP in memory. | Complete V1 renderer/mechanics parity, French presentation/input parity and full SKSAVE ownership. |
| Amiga | **Verified route** | Original Amiga archive reaches title, New Game, bounded runtime and the clipped native CHARSHEET inventory frame through verified GDAT/RAW4 material. Decompiled retail `SKUL.FTL` confirms moneybox events 228–233 map to RAW4 rectangles `0xDD–0xE2` and slots 0–5. The resolved hitboxes sit at y=220 below M11's 320×200 surface, so that pointer route remains disabled. | Wider gameplay, native display/input coordinate contract for moneybox interaction, save and full pixel/audio parity. |
| FM Towns | **Verified route** | Authentic Towns data and platform-specific startup, input, CD-audio and gameplay slices are tested. The HUD portrait proof reads `GRAPHICS.DAT` through the supplied ZIP → original IMG → ISO chain in RAM and verifies all 16 original `CHAMPIONS` records; it never relies on an extracted `DATA/` directory. | Complete native runtime ownership and full parity. |
| Macintosh large retail | **Verified route** | Authentic English retail ZIP is read in RAM. HFS, big-endian dungeon data, New Game, bounded wall input, and an accepted real-GDAT frame with zero fallback draws pass. The normal Mac CLI loop now plays the complete authentic Title.MooV and reaches loaded runtime. Its 256-row `PalIRGB`/`dtPalette16` pair remains distinct from the Amiga physical 16-colour palette route. Decompiled CODE(8)/DATA(0) independently confirms moneybox events 228–233 map to RAW4 rectangles `0xDD–0xE2` and slots 0–5. Those hitboxes resolve at y=220 below M11's 320×200 surface, so the moneybox pointer route remains disabled pending recovery of the native display/input coordinate contract. Native QuickTime code admits original `moov`/`mdat` sample spans and decodes all four retail films: Cinepak/`twos` Title, Animation RLE/`raw ` Swoosh, and Cinepak/`raw ` Credits/Ending. The normal-loop regression uses SDL dummy video/audio and does not verify a native window, HiDPI input or audible playback. No FFmpeg, BIOS, extraction, or host codec is used. | Complete Mac GAME_LOAD/Resume, dynamic pointer/drag owner, moneybox display/input coordinates, MIDI timing and full pixel/audio parity. No authentic Mac save is present. |
| Macintosh Japanese/French localized editions | **Preservation** | The supplied French-named SIT is hash-identified as the known English retail runtime tuple; its real-media test verifies the English Macintosh CLI route and an accepted source-asset viewport/HUD frame. It is not evidence of a French runtime. No separate Japanese retail runtime set is staged in the configured data root. | Authentic localized runtime files and independent source-owned startup proof. |
| PC-9821 Japanese retail | **Unsupported** | Removed from Firestaff discovery, launcher choices, CLI aliases and native media/runtime admission at the user's request. A regression test rejects explicit aliases and the authentic archive through both direct CLI and launcher discovery. Reference facts remain documentation only. | None; do not add a Firestaff route. |
| PC-9801 demo / IBM PS/V | **Preservation** | Separate Japanese demo and floppy media remain classified independently. | Native startup, game-view and input are not implemented. |
| X68000 | **Unsupported** | Not part of the DM2 support matrix. | None planned in the current target. |

## DM Nexus

| Platform | Status | Current scope | Open boundary |
|---|---|---|---|
| Sega Saturn | **Verified bounded title-asset route; not playable through Firestaff** | After M12 admits a recognized full image, an authentic Japanese CUE-only disc, or an extracted owner, CUE/BIN members can supply title assets; Firestaff decodes and renders the five retail `TITLE.BIN`/`TITLE.CG` MAPD planes with their palette in a bounded sequence; this is not the complete native Saturn title or menu. The CLI and start-menu paths stop at the capture-gated title/menu handoff. The real-media CUE-only regression verifies direct CLI and pointer-menu admission, retains the selected CUE as the runtime media owner, and rejects a selected non-Nexus CUE even when valid Nexus media is also present. Japanese title-session traces bind the `TITLE.CG` upload, MAPD palette and NBG0 bitmap producer; the display consumer and full composition remain unbound. Ymir references verify Japanese and English no-save cold boots to the native three-choice title menu; a separate Japanese New Game replay reaches a native 3D corridor viewport. The English screenshot replay is pixel-exact with 126 informative retail-byte matches among 137 textured draws; 11 zero-filled spans are excluded. These are emulator checkpoints, not Firestaff native-menu or gameplay evidence. Merged PR #19 adds a capture-only NBG1 tile-fetch address correction tested on authentic startup data. Disc parsing, CDDA ownership, DMDF/DGN/MNS/PRS3 decoding and capture receipts remain source-bound. A real-media regression now authenticates extracted JP/EN/FR ownership using regional `RLOWFIX.BIN` plus at least two localized title/menu/font hashes and admits supplemental disc media only when canonical shared `DM.BIN` and those regional members agree. Authentic JP and EN menu tests passed on TRV2, and the Japanese CUE was rejected for an EN extraction. The capture-only priority compositor now also matches one authentic Ymir Japanese retail gameplay frame across all 71,680 RGB pixels; it remains a single-state host comparison and does not admit the live renderer. The native title/menu compositor gate remains closed; these handoffs do not establish a playable route. See [Nexus TODO](../TODO-nexus.md#2026-10-29--keep-extracted-nexus-resources-and-supplemental-media-in-one-region). | Complete Saturn title/menu rendering and input, verified edition ownership for mixed extracted/disc directories, same-revision menu/face/HUD/dungeon consumer evidence, native event/audio playback and full gameplay. |
| Saturn demo or fan translations | **Preservation** | Classified separately from the canonical Japanese retail route. | Independent media and runtime proof. |

## Theron's Quest

**Native source verification (2026-12-19):** original JP and US strict
replays reach the selected slot comparison loop at $CBAA. Focused source,
input, backup lifecycle and native debug checks pass. Explicit JP CUE
selection rejects a mismatched region and invalid descriptors without
falling back to a sibling archive. Interactive dungeon play and a
game-driven save and reload remain unverified. See the
[native launch status](theron-native-launch.md) and [Theron work](../TODO-theron.md).


**Native cold-scene verification (2026-12-16):** JP source-backed tests
match the ordered scene VWR stream and complete captured VRAM. Separate
SAT timing and captured-map scan tests pass. JP/US native `--debug` probes
report host idle ticks with source clocks explicitly unbound. The full
interactive scene and source-owned host timing remain open. See the
[cold scene trace](THERON_V1_COLD_SCENE_TRACE.md) and
[scan evidence](source-lock/theron_cold_scan_jp.md).


**Latest reference replay (JP-labelled r21, 2026-12-02):** bounded BIOS helper and guest-input verifiers pass on an emulator-generated state. The unattested media identity, missing cold CD/RAM traces, map-reader contexts, VDC-I/O, and paired screenshot keep the package rejected. Mednafen logged an SBI open attempt, but the local authentic CUE/archive does not reference or contain SBI; its role is unverified. This does not change the native support status or prove gameplay. See the [r21 report](source-lock/theron-disassembly/theron-jp-state-only-r21-consumer-capture-rejected-20261202.md).


**US standard-PCE source-map update (2026-12-02):** an isolated run summary reports two US state-only replays and contexts at `$5999`, `$599D`, and `$C208`; each has seven repeated raw Track 02 candidates. The media bytes and offsets were independently rechecked, but the states and trace logs are unavailable locally, leaving runtime mappings provisional. The wrapper rejected both packages for missing cold-route provenance. This does not establish gameplay, selected source ownership, JP/PCE Fast equivalence, or native parity. See the [source-map report](source-lock/theron-disassembly/theron-us-map-reader-consumer-instruction-source-map-20261202.md).

**JP map-reader consumer-context update (r22, 2026-12-02):** three 45-second state-only PCE Fast loops passed the then-current verifier against authentic JP Track 02. A later source-only TRV2 check revalidated the reported 7/7/6 candidate offsets inside sector payloads; the original runtime traces were not rerun with the hardened verifier. Both scripted inputs were read at `$44C1`; the emulator-generated state remains rejected by Firestaff's inspector and the broader main-RAM trace hit its cap. No cold loader, selected source occurrence, gameplay, or native parity is established. See the [r22 report](source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md), [projection report](source-lock/theron-disassembly/theron-jp-map-reader-payload-projection-verifier-20261202.md), and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

A 2026-12-04 diagnostic re-read of that same state located the Akutuba source
span in HuC CD RAM bank `$74` and observed BaseRAM `$40/$41 = $02/$03`.
Those bytes are not confirmed party coordinates; the zero-preview state
remains rejected, and the active-map/pose consumer and native gameplay route
remain unproven. See the [diagnostic follow-up](source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md#follow-up-diagnostic-state-inspection-2026-12-04).

**Native JP Map 3 source decoder (2026-12-02):** the `$AE66` Map 3 sequence is exposed as a bounded raw-data decoder over authentic JP Track 02. Its real-media regression verifies observed X inputs `$07/$09`, output index `$1F`, and bytes `$3C/$63/$18`, with wrong-variant, decimal-mode, range, and truncation checks. This source access does not establish loaded-source ownership or gameplay semantics; it does not change the native parity score. See the [decoder report](source-lock/theron-disassembly/theron-jp-ae66-map3-lookup-correlation-20261202.md) and [capture readiness](theron/THERON_CAPTURE_READINESS.md).


**Theron progression update (2026-12-03):** the authentic US BRAM Continue route preserves verified vitals, attributes and skill-experience pairs through the Track 02 stage roster rebuild; the real-media regression passed three TRV2 loops. Authentic US/JP Track 02 disassembly identifies static skill-rank candidates; a three-loop static alias audit found copy-dependent candidate-relative JP and US projections, without binding live MPR/source pages or helper semantics. A bounded state-only replay from an authentic JP Akutuba F5 save displayed Apprentice Fighter, Ninja, Priest, and Wizard after five controller events were read by the reference controller observer. The existing rank hook still recorded zero complete candidate windows; displayed values are not joined to XP, evaluator/helper execution, or a same-run Track 02 source occurrence. The state replay has no cold System Card handoff and establishes no native parity. Continue with a bounded instruction trace around the transient skill-display action; native class-level derivation remains gated on a source-bound return contract. See the [skill-display report](source-lock/theron-disassembly/theron-jp-skill-display-state-probe-20261203.md), [state-only capture report](source-lock/theron-disassembly/theron-jp-skill-rank-autoload-state-capture-run1-20261203.md), [static candidate/alias report](source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md), and [trace-tool contract](source-lock/theron-disassembly/theron-skill-rank-runtime-trace-tool-20261201.md).

**Theron JP visual checkpoint (2026-12-01):** a separate authentic-media PCE Fast run reached the first-person dungeon HUD after twenty Button I taps. Its input trace capped at frame 2752, the rank trace contains no candidate window, and no state was saved; this is reference-screen evidence only. See the [visual checkpoint report](source-lock/theron-disassembly/theron-jp-first-person-visual-checkpoint-20261201.md).

**Native source-receipt update (2026-11-01):** the native `--debug` spawn
receipt was verified in three JP and three US gameplay-startup loops using
authentic raw Track 02 BINs, then in three more loops per region using the
authenticated split MODE1/2048 ISO images. All twelve runs reached a loaded
level, emitted one table header, eight pointer rows and five zone rows, and
matched every field to the corresponding media projection with the reusable
verifier. This verifies metadata reporting only; original spawn
selection/semantics and creature behavior remain unverified. See the
[receipt report](source-lock/theron-track02-spawn-debug-receipt-20261101.md).

**JP cold active-map capture update (2026-12-01):** the authentic cold
reference run enabled the exact-LBA 3674 filter but was rejected without the
`$E11D` handoff, an LBA 3674 read, CD IRQ, or authenticated CD-to-RAM receipt.
System Card validators passed. The visible publisher and landscape checkpoints
were not joined to game-owned execution and do not establish gameplay or
renderer ownership. See the [capture report](source-lock/theron-disassembly/theron-jp-active-map-cold-capture-20261201.md).

The capped System Card status trace has recurring `$90` phases between
`$C8`/`$D0`; it is not one continuous `$90` stall. The source-locked `$D0`
path reads `$224C,X` and writes the byte to `$1801`, but the command meaning
is unknown. The source-verified `boot-exchange` filter passed on a cold
authentic capture with 122 paired indexed read/write accesses after the trace
hook was corrected to snapshot instruction-local X. RUN reached BIOS poll
`$E4C5`; execution then followed `$E176`/`$CC17` into status polling without
`$E11D`, CD IRQ, or game-owned polling. See the
[analysis](source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md).

**JP map-data update (2026-11-01):** an offline scan of an authentic JP
`.mc0` state found the exact Akutuba descriptor and all four map arrays from
Track 02 in its inflated payload. A source-locked Mednafen 1.32.1 inspector
maps the match to the named HuC CD-RAM variable at physical page `$74`
(`$0E891D`); the saved MPRs do not select that page. All four arrays are
resident, so this does not identify the active map, a runtime consumer, or a
rendered result.
See the [source-map report](source-lock/theron-disassembly/theron-jp-akutuba-map-source-sector-20261101.md#offline-save-state-source-match-2026-11-01).

**US saved-state map update (2026-11-01):** a read-only comparison against
authenticated US Track 02 finds all four Akutuba arrays in the authentic
standard-PCE state's `HuC.SysCardRAM`. Saved MPR3 selects page `$74` in the
`$6000–$7fff` window. Two prior collision-trace addresses align with map-0
bytes only conditionally because that trace has no same-event MPR snapshot.
The saved mapping does not identify the active map, tile consumer, movement
semantics or rendered result. See the [US state map report](source-lock/theron-us-authentic-standard-pce-state-map-binding-20261101.md).

| Platform | Status | Current scope | Open boundary |
|---|---|---|---|
| PC Engine/TurboGrafx-16 Japanese | **Verified bounded native route** | Native Debug startup selects authentic JP Track 02 and bypasses the Firestaff Run menu. The `enter,enter,action` boot route loads four dungeon source headers and 455 nonzero tiles; with authentic `TQJP19.iso`, the JP item-name bank and Sarmon mapping are admitted. Bounded SDL command regressions cover keyboard, Button II, mouse/touch and source-backed shield actions; source-only loading covers all seven dungeons. The first-floor parser candidate remains `FIRST_FLOOR_FALLBACK` until the retail coordinate and heading are source-bound, and no dynamic renderer route is yet proven. Cold reference captures include a story-card at frame 2880 and a dungeon-like display at frame 5400, but neither proves handoff, gameplay, input effect, active-map identity, or pose. See [run 9](source-lock/theron-disassembly/theron-jp-title-frame-cold-capture-run9-20261203.md), [run 6](source-lock/theron-disassembly/theron-jp-pce-fast-frame5400-cold-capture-run6-20261203.md), and the [start-pose audit](source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md). | Wrapper-verified cold handoff; source-bound start pose, active map and tile consumer; paired retail frame; spawn/movement/combat/item-use semantics; positive JP save restore; full visual, audio and gameplay parity. See [capture readiness](theron/THERON_CAPTURE_READINESS.md), [skill probe 18](source-lock/theron-disassembly/theron-jp-skill-display-memory-trace-probe18-20261203.md), and [TAI run 25](source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run25-20261203.md). |
| PC Engine/TurboGrafx-16 US | **Verified bounded routes** | Native direct launch bypasses Firestaff's Run menu and System Card; the Debug probe itself stopped at `levelLoaded=0`. Authentic US Track 02 plus matching Ak-Tu-Ba-complete BRAM reaches dungeon 2 through Continue. Native `--debug` and SDL-loop regressions cover bounded keyboard and mouse-panel command dispatch, champion cycling, wait, and pickup/reselect/drop of an authentic floor item; they do not establish original-game movement semantics or mouse USE effects. An isolated cold reference replay reached Drator `start`, `left-event` and reentry with 132 `$C852` fetches; its first five 512-byte windows at physical `$0DC852` exactly match US Track 02 raw offset `$A3AD2`. The same-session trace proves writes and reads of generated row offsets 6–8 and a later ten-byte TII copy into a work buffer. Static reader windows at `$CBC6` and `$45C3` now match authenticated US Track 02 bytes; the verifier reports four and three possible raw offsets, respectively. This validates a constructed retail-byte fixture, not the live code occurrence or a unique LBA join. The observer reached its cap after these reads; the route subsequently reached reentry. The streaming verifier processed the explicitly truncated 8,388,608-row BIOS trace at low memory and correctly rejected its marker. Status and callback sidecars passed; the wrapper rejected the full capture package. The later cold run used source-scoped BIOS and `drator-row` filters, but the package remained rejected because of the live `$45C3` mismatch and trace caps. A later authentic JP state-only `$3879` trace reached the shared 8,192-row cap before `$C852`; its separate first-hit sidecar reported zero rows (`not_observed`), and JP `$C85E` was opcode `$A6` at physical `$0D285E`, with no `$5039` execution. A later authentic US cold trace records ordered `$C852` → `$C85E` `JSR $5039` → `$5039` dispatch under MPR2 `$68`; the live target bytes differ from the static stage-two candidate. The wrapper rejected this package because live `$45C3` did not match retail Track 02 and status/consumer traces hit their caps. No contiguous 8 KiB page in raw US Track 02 or Track 19 matched the 102 unique MPR2 `$68` code windows; a separate authentic `$23AD` output matched 0/102 windows, while other decode or runtime-write sources remain possible. C852 schema v3 and the all-writer trace now share a per-run capture ID; the wrapper receipt binds their hashes, full-page range and completeness counts. The join verifier has fixture coverage, but a fresh cold capture is still required before causal attribution. | Live reader source-occurrence/LBA binding; downstream buffer semantics; an untruncated handoff capture; US native title-hold parity capture; later progression, JP Continue, authentic gameplay presentation, broader save behavior, combat, item-use, AI, audio and complete parity remain open. See the [ordered call-window report](source-lock/theron-disassembly/theron-us-c852-runtime-call-capture-20261101.md), [runtime-page source scan](source-lock/theron-disassembly/theron-us-mpr2-68-runtime-page-source-scan-20261101.md) and [Drator capture boundary](source-lock/theron-us-drator-c852-cold-capture-20261031.md). |

The reference-only Mednafen instruction-start trace patch sequence passed
three clean patch-only runs and the instrumented PCE build/install on TRV2.
Controller dry-run and mouse parser checks each passed three loops. A follow-up
cold US run validates three scripted inputs at System Card controller polls
and records one `$E009` dispatch, but observes no game-owned poll or runtime CD
source-read join. This is not evidence of an authenticated handoff or gameplay
and does not alter the native routes above. A later matched three-run JP PCE Fast state-only comparison records repeatable `$20B4->$2040/$2041` TII transfers after Button II+UP guest reads; three Button II-only controls retain the prior candidate bytes. This is input-conditioned transfer evidence, not yet mapped movement or proof of field meaning, collision behavior, visible effect, cold CD handoff, or parity. The earlier F5 wall probe remains a separate no-transfer result. See the [state-only comparison](../parity-evidence/verification/theron_v1_jp_state_movement_input_compare_20261031/README.md), [capture-readiness record](theron/THERON_CAPTURE_READINESS.md), and
[source-locked follow-up report](source-lock/theron-disassembly/theron-us-cold-scripted-input-returned-mask-20261031.md).

A separate US saved-state PCE Fast capture loaded its existing state and
recorded 1,354 short-format rows at `$44CA/$44DB`. Standard-PCE and PCE Fast
instrumentation share the output path and row label, so these are not verified
PCE Fast read receipts despite separate scripted input-apply records. RAM,
VRAM, and SAT snapshots differ from control, but the changes are not joined to
received input, party pose, map cell, or a display consumer. This adds no
verified action or renderer mapping; see the
[saved-state capture report](source-lock/theron-disassembly/theron-us-state-scripted-input-boundary-20261031.md).

A separate corrected PCE Fast capture from an authentic Japanese Akutuba
state validates 4,096 bounded VRAM commit rows after the guest read of scripted
UP at `$44C1`. The input read and first commit are adjacent in shared event
order (`58758` and `58761`); the capture uses state-only mode and reports
`transition=missing`. This confirms trace-gate operation and event ordering
only. It does not establish causality, VRAM meaning, a visible response,
game-owned cold handoff, or Firestaff parity. See the
[source-locked input-gated trace report](source-lock/theron-disassembly/theron-jp-pce-fast-input-gated-vram-trace-20261031.md).

## Data and preservation rules

Firestaff reads the original file or container in its supplied form. It may
use temporary in-memory decoding during development, but production does not
extract game data to a Firestaff-owned directory. A DOSBox save is never
treated as a Macintosh save, and a parser or synthetic fixture never upgrades
a row to playable. See [game-data setup](DATA_SETUP.md),
[preservation](wiki/Preservation.md) and [verified hashes](VERIFIED_HASHES.md).
