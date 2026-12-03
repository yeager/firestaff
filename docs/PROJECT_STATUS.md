# Firestaff project status

**Latest Theron JP skill-display trace (probe 18, 2026-12-03):** an authentic Akutuba F5 state reached the four Apprentice labels. A frame-350 snapshot and frame-340 instruction trace were paired with a complete targeted BaseRAM read range: two `$D588` fetches join reads of `$2E7A=$45`, and two `$D59F` fetches join reads of `$2E1C=$00`. The broad consumer stream separately capped at `$00B4`; the rank sidecar remains header-only. These bytes are not linked to XP or rank semantics, `$C8` write provenance is absent, and the state replay has no cold handoff. Native parity is unproven. See the [probe 18 report](source-lock/theron-disassembly/theron-jp-skill-display-memory-trace-probe18-20261203.md), [verifier](../scripts/verify_theron_skill_display_memory_trace.py), and [rank trace contract](source-lock/theron-disassembly/theron-skill-rank-runtime-trace-tool-20261201.md).

**Theron JP skill-display instruction follow-up (probe 17, 2026-12-03):** one replay now pairs a rendered frame-350 VDC snapshot of the four Apprentice labels with a bounded instruction trace triggered at frame 340. Five scheduled inputs were read, and execution at `$D4EC/$D515/$D52E/$D588/$D534` was recorded. The rank sidecar still has zero complete `$66A7/$6EBA` candidate windows, and no exact runtime-to-Track-02 source occurrence was joined. This remains save-state reference evidence; rank semantics, cold handoff, and native parity are unproven. See the [probe 17 addendum](source-lock/theron-disassembly/theron-jp-skill-display-state-probe-20261203.md#follow-up-same-run-frame-and-instruction-window-probe-17).

**Latest Theron JP source-analysis capture (run 25, 2026-12-03):** an exact-PC PCE Fast observer joined both `$3809/$3810` TAI instructions to all 4,570 independent destination writes at event delta +1; the focused verifier passed three loops. The scoped D365 check passed and scheduled inputs were polled. Same-run raw BIN/LBA provenance and transfer-buffer meaning remain unknown. The wrapper rejected handoff: BIOS `$E11D` and CD IRQ callbacks were absent, only 256 authenticated CD-to-RAM receipts were recorded, and `transition=missing`. This is execution/copy evidence, not gameplay or native parity. See the [run 25 report](source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run25-20261203.md), [observer](../scripts/instrument_mednafen_theron_pce_fast_tai_source_window.py), and [verifier](../scripts/verify_theron_pce_fast_tai_source_window.py). Run 20's TII-only observer result remains a separate rejected capture; see its [report](source-lock/theron-disassembly/theron-jp-ram-code-tii-window-run20-20261203.md).

**Theron native start-pose boundary (2026-12-03):** authenticated Track 02 level bytes do not establish the retail party-start coordinate or heading. The native loader labels its first-floor selection as a fallback, and runtime-entry admission requires `RUNTIME_CAPTURE` pose provenance. The available cold JP capture did not join the active map, party pose, and tile consumer. Keep that route gated pending source-consumer evidence; see the [source-pose audit](source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md) and [active-map capture report](source-lock/theron-disassembly/theron-jp-active-map-cold-capture-20261201.md).

**Theron experimental run 16 (2026-12-03):** the retry with the corrected physical `$1F00C9` writer filter exceeded the 1 GiB capture-output watchdog at 1,075,913,524 bytes. It retained two writes to `$1F00C9`, but produced only a header in the `$D365` follow trace and did not complete verification. Run 18 later source-bound one observed `$3809` byte window in a separate cold capture; that does not make run 16 complete or prove the `$D365` code source. See the [run 16 report](source-lock/theron-disassembly/theron-jp-d365-writer-cold-run16-20261203.md).

**Theron JP D334 trace (2026-12-03):** authentic cold UP run 8 joins the taken `$D52C BNE $D534`, `$D534 STA $C8` with A=`$FF`, a direct BaseRAM receipt writing logical `$00C8` / physical `$1F00C8`, and the expected `$D536` fetch in shared events 1424716–1424719. The V5 observer ended `d4ec_descriptor_d534_store_dispatched route=bcc_direct`. All 24 scheduled events were read at following controller polls, which proves polling only. BIOS `$E11D`, CD IRQ, complete CD-to-RAM receipts, and accepted transition are still absent. Gameplay meaning, input causality, loaded-source identity, and native parity remain open. See the [run 8 report](source-lock/theron-disassembly/theron-jp-d334-cold-up-run8-20261203.md), [observer contract](source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md), and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Theron JP skill-rank autoload trace (2026-12-03):** three bounded replays of the authentic Akutuba F5 state verified autoload and observed active mapped Stage-2 selector execution plus controller polling. No rank trace reached a complete candidate window, and the loaded runtime is not bound to a same-run Track 02 source occurrence. The next diagnostic is to operate the in-game status/skill display while capturing candidate calls, helper returns, and the rank consumer. This does not establish a cold handoff or gameplay parity. See the [state-only capture report](source-lock/theron-disassembly/theron-jp-skill-rank-autoload-state-capture-run1-20261203.md).

**Latest JP first-person cold input receipt (2026-12-02):** three authentic
JP Rev. 1 cold PCE Fast replay loops passed the 23-event input-consumption
verifier with 100-frame Button I holds and an 8,388,608-read producer limit.
All 23 events per loop were followed by matching controller reads; 19 reads
were witnessed in System Card code and four at non-System-Card sites, including
the observed `$44C1/$44D2` game-region pair. This is poll evidence, not proof
of handoff, input effect, movement, or native gameplay. The previous one-frame
event missed a poll; the earlier read-cap result belongs to that separate run.
The empty-preview state remains rejected by default. See the [cold input
receipt](source-lock/theron-disassembly/theron-jp-first-person-cold-input-poll-receipt-20261202.md)
and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Cold JP first-person checkpoint (2026-12-02):** authentic JP Rev. 1 PCE Fast
media reached the first-person Akutuba HUD and produced a 230,518-byte state
with an empty preview. The default Firestaff inspector rejects it; the new
opt-in diagnostic parses its named sections for source analysis only. The
Akutuba descriptor/map span is present at HuC CD RAM `$0E891D` on page `$74`,
mapped by saved MPR slot 3. The initial input trace hit its cap before event
frame 3300 and that run's independent verifier rejected its package. A later
cold replay passed the scoped poll-consumption check; loader provenance,
active-map/pose/render joins, gameplay effects, and native parity remain
unproven. See the [source-bind report](source-lock/theron-disassembly/theron-jp-first-person-empty-preview-state-source-bind-20261202.md)
and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Map-reader source-verifier update (2026-12-02):** the 64-byte context
verifier now matches only inside authenticated MODE1 user-data payloads and
rejects windows crossing sector payload boundaries. Three TRV2 loops using
authentic JP Track 02 revalidated the reported 7/7/6 candidates. This does not
identify the loaded source occurrence or prove cold loading, gameplay, or
native parity. See the [projection report](source-lock/theron-disassembly/theron-jp-map-reader-payload-projection-verifier-20261202.md).

**Earlier state-only pointer/input follow-up (2026-12-02):** three mouse
replays and a Button I replay used an emulator-generated save. The watched
sidecars hit their 20,000-event cap, the retained `$D1BE/$D1DD` reads did not
vary with scripted input, and no `$D515->$D530->$D588` path was observed.
`$D1E0` branches to untraced `$D220`. This does not establish pointer or click
semantics, cold loading, gameplay, or native parity. See the [capture
report](source-lock/theron-disassembly/theron-jp-state-only-pointer-input-follow-up-20261202.md).

**Later sampled pointer replay (2026-12-02):** a 45-second state-only run
completed all 41 scripted mouse-device updates and retained 2,472 sampled
`$D220` rows without truncation. Four watched pointer-RAM writes were unchanged
from earlier replays. The generated state has no cold CD-to-RAM provenance and
`transition=missing`; the run establishes neither pointer/click semantics nor
gameplay or native parity. See the [capture
report](source-lock/theron-disassembly/theron-jp-state-only-d220-sampled-mouse-capture-20261202.md).

**Latest authentic JP System Card operand capture (v2, 2026-12-02):** the corrected observer and source/branch verifier passed three loops over 1,237 `$E1C2` comparisons and 74 `$E1E8` pointer reads. The raw BIN-to-ISO projection was authenticated. The full package was rejected after only 8 of 11 inputs were emitted, without `$E11D`, a CD IRQ, game dispatch, or loader TII. This is scoped operand evidence, not game handoff or gameplay. See the [v2 report](source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-v2-capture-20261202.md).

**Latest Theron state-only replay (r21, 2026-12-02):** bounded A1A9, A1B7, and two-event input checks passed against an emulator-generated first-person state on a JP-labelled route whose media identity was not attested. The package was rejected because cold CD-to-RAM traces, map-reader contexts, and a paired VDC/VCE frame were missing. Mednafen logged an SBI open attempt, but the local authentic CUE/archive does not reference or contain SBI; its role is unverified. This provides no cold-loader, gameplay, or native-parity claim. See the [r21 report](source-lock/theron-disassembly/theron-jp-state-only-r21-consumer-capture-rejected-20261202.md).

**Latest US reference disassembly (2026-12-02):** an isolated run summary reports state-only standard-PCE contexts at `$5999`, `$599D`, and `$C208`, each with seven repeated US Track 02 candidates. The authentic source bytes and all offsets were independently rechecked; trace logs and states are unavailable locally, so runtime mapping remains provisional. Both packages were rejected for missing cold-route provenance. This does not prove a selected code source, gameplay consumer, or native parity. See the [US source-map report](source-lock/theron-disassembly/theron-us-map-reader-consumer-instruction-source-map-20261202.md).

**Latest JP map-reader consumer-context capture (r22, 2026-12-02):** three 45-second state-only PCE Fast loops passed the then-current 64-byte verifier against hash-authenticated JP Rev. 1 Track 02. The reported windows and 7/7/6 raw candidates were later checked against the sector-payload projection in three source-only TRV2 loops; the original runtime traces were not rerun with the hardened verifier. Both scripted input events were read at `$44C1`, but the emulator-generated state remains rejected by Firestaff's inspector, the broader main-RAM trace hit its cap, and no cold loader, active-map/pose semantics, VDC-I/O, paired frame, gameplay, or native parity is established. See the [r22 report](source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md), [projection report](source-lock/theron-disassembly/theron-jp-map-reader-payload-projection-verifier-20261202.md), [capture readiness](theron/THERON_CAPTURE_READINESS.md), and [verifier](../scripts/verify_theron_map_reader_consumer_context.py).

**JP `$AE66` source-joined lookup (r20, 2026-12-02):** all 30 state-only Map 3 reads and 90 following `$AEC0-$AEC2` scratch writes correlate with indexed table bytes in authenticated JP Track 02. Three analyzer loops passed after fixing decimal event-sequence parsing; all scratch write/read joins remain valid at 3–5 event steps. The trace package was rejected without indexed `$40E1` dispatch, and this source/data correlation does not establish a loaded code occurrence, active-map selection, party pose, tile meaning, or rendering. See the [lookup report](source-lock/theron-disassembly/theron-jp-ae66-map3-lookup-correlation-20261202.md) and [analyzer](../scripts/analyze_theron_jp_ae66_map3_lookup.py).

**Native JP Map 3 source decoder (2026-12-02):** Firestaff now exposes the bounded `$AE66` sequence as three opaque bytes from authentic JP Track 02. A real-media regression checks both observed X inputs, which produce index `$1F` and bytes `$3C/$63/$18`; bounds, media variant, decimal mode, and truncated input are also guarded. The values do not feed gameplay, map selection, or rendering. This source-decoder addition does not change the Theron parity score or close the active-map/pose/consumer gap. See the [source-correlation report](source-lock/theron-disassembly/theron-jp-ae66-map3-lookup-correlation-20261202.md).

**Last status review: 2026-12-03.** This page is the
concise status source for the README and wiki. The full documentation
map is in [`DOCUMENTATION_INDEX.md`](DOCUMENTATION_INDEX.md).

**JP caller/scratch byte-flow follow-up (r20, 2026-12-02):** an authentic-data
state-only reference replay passed both scripted input reads and recorded 623
candidate Map 0 reads, 30 Map 3 reads, and 90 `$AEC0-$AEC2` scratch reads each
matching the latest preceding same-byte write. The scratch analyzer produced
identical output across three invocations (SHA-256
`a596c0b3c73bf55ba4af163d3e0f32ab3864c3d95d7d9e2382655a27bbf46ea5`). The
full capture package was rejected because no indexed `$40E1` dispatch occurred;
the save inspector also rejects the emulator-created state for zero preview
dimensions. This establishes repeatable byte-flow ordering only. Active-map
selection, pose-bound tile use, movement semantics, and rendering remain
unproven. See the [caller/scratch report](source-lock/theron-disassembly/theron-jp-map-reader-caller-scratch-observer-20261202.md),
[combined trace report](source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md),
and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Earlier per-PC map-reader evidence (2026-12-02):** three fresh state-only
loops retained 1,005–1,013 rows at each of six reader/store PCs without
truncation. All passed guest-read checks and reproduced 238 exact A:X-to-array
read matches among 314 nearby pairs during frames 175–301. None observed a
movement-command or movement-state write. See the [trace report](source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md).

The latest r17–r19 extension retained seven independently quota-limited sites,
including caller-filtered `$44E7` and the separate `$AE66` reader. Each loop
records 1,005 caller-verified `$44E7` calls deriving MPR3=`$74`, whose immediate
array reads target Map 0; each also records 64 source-range-verified Map 3
reads at `$AE66`. The 64-byte `$AE66` code prefix matches authentic JP Track 02
once in the MODE1/2048 projection; the full 160-byte runtime window does not.
This distinguishes two read paths but does not identify active-map selection,
party pose, or a tile/render consumer. The save remains state-only and rejected
by the inspector. See the [Map 3 disassembly report](source-lock/theron-disassembly/theron-jp-state-mapped-ae66-map3-read-20261202.md)
and [combined trace report](source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md#caller-filtered-mpr3-helper-follow-up-r17r19).

**Original expanded reader-context follow-up (r7–r9):** three fresh loops included `$50E4/$50E7/$50E9`
and repeated a candidate A:X-to-array-read join in 682 of 902 bounded nearby
pairs per run. This binds some reader outputs to addresses; active map, party
pose, and rendering remain unresolved. All matched addresses fall in the
authentic Map 0 or Map 3 source spans; Maps 1 and 2 were not read. The traces
remain capped, and no
movement writes were observed. See the [three-loop trace details](source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md#expanded-reader-context-follow-up-three-loops).

The follow-up per-PC quota loop set retains every `$50D2/$50D6/$4FA7/$50E4/$50E7/$50E9`
site independently; full details and hashes are in the same trace report.
Offline state mapping also disassembled the RTS-bounded `$4FA7` callee at MPR2
bank `$68`; its 11-byte entry has seven authentic Track 02 projection
candidates, so no unique load path or gameplay meaning is claimed. See the
[callee report](source-lock/theron-disassembly/theron-jp-state-mapped-4fa7-callee-20261202.md).
Three caller-filtered loops also join `$44E7`'s A + Page1 `$00` result to
MPR3=`$74` and the next Map 0 read; separate Map 3 reads occur at `$AE66`.
The 64-byte `$AE66` prefix matches authentic JP Track 02 uniquely in the ISO
projection, and the 64 reads per loop fall within the source Map 3 range. Bank
`$74` contains all four maps, so active-map and pose semantics remain open;
see the [MPR3 report](source-lock/theron-disassembly/theron-jp-state-mapped-44e7-mpr3-helper-20261202.md)
and [`$AE66` report](source-lock/theron-disassembly/theron-jp-state-mapped-ae66-map3-read-20261202.md).

**Latest JP System Card reference capture (2026-12-02, callback run 1):** scoped decision, branch-successor, return-follow, bootstrap, status, callback-state, and I/O/RAM checks passed individually after a stale TRV2 verifier copy was corrected; the full wrapper was not rerun. Exclude the operand verifier's 74 historical `$E1E8` scan rows because `B2 EC` is `LDA ($EC)`, without Y indexing. Only 1,237 `$E1C2` compare joins retain scoped evidence. The corrected v2 observer/verifier use the pointer address; CI passed for the corrected implementation at its code-tested revision; an authentic v2 capture now verifies 1,237 compare joins and 74 pointer reads in three loops. The full wrapper rejected that run after only 8 of 11 inputs, and game handoff remains open. A subsequent
source check matched 2,081 target-follow fetch rows in `$4000-$40E3` to
authentic JP Track 02 bytes. All 11 scripted inputs ended at System Card
polls. `$E209`/`$E11D`, CD IRQ, and a game-owned poll were absent, so the
capture does not establish a game handoff or gameplay. See the [run 1
report](source-lock/theron-disassembly/theron-jp-syscard-callback-branches-run1-20261202.md)
and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Prior JP System Card decision result (2026-12-01):** schema v3 completed without truncation at 3,893 rows across 16 PCs. The separate v6 bootstrap-follow run reached its 8,192-row cap at BIOS `$FCC2` after `$4046`, with 2,081 instruction windows in `$4000-$40E3` source-matched to authentic JP Track 02 under MPR2. A later return-follow capture source-mapped `$EC05 → $2CCA → $2CD1 → $4000` and joined the target to a same-run bootstrap receipt. None of these runs observed `$E209` or BIOS `$E11D`; the return-follow package also lacked the guest controller read for frame 2,880. Lazy N/Z flags mean the logged P field cannot resolve BNE outcomes at `$E1C4/$E1EA`. These results establish bounded source-matched execution and a transfer to `$4000`, not a verified game handoff or gameplay. See the [decision/return-follow report](source-lock/theron-disassembly/theron-jp-syscard-decision-v3-cold-capture-20261201.md) and [v6 capture report](source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md).

**Previous JP return-follow capture (2026-12-02):** run 4 verified every MODE1/2048 ISO sector against the authentic raw Track 02 projection and source-mapped 45 return-follow rows through `$EC05 → $2CCA → $2CD1 → $4000`. The decision and target traces reached their 8,192-row caps. The branch sidecar recorded `$E1C4/$E1EA` successors but no `$E11D`, and the input verifier rejected frame 2,760. This does not establish handoff, gameplay, or T900/item semantics. See the [run 4 report](source-lock/theron-disassembly/theron-jp-bounded-return-follow-run4-20261202.md) and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Latest JP return-follow capture (2026-12-02), run 7:** the authentic ISO passed raw Track 02 projection verification. The 1,311-row decision/successor join and 45-row return-follow join passed. All 11 scripted events were applied and followed by a System Card controller read, but there were zero non-System-Card polls. `$E209`/`$E11D`, CD IRQ callbacks, and game-owned handoff were absent; the wrapper rejected the full package. This verifies BIOS input consumption only, not game input, launch, gameplay, or T900/item semantics. See the [run 7 report](source-lock/theron-disassembly/theron-jp-bounded-return-follow-run7-20261202.md), and [Theron TODO](../TODO-theron.md#2026-12-02--trace-the-jp-system-card-game-handoff-after-run-7).

**Earlier JP operand trace (run 2, 2026-12-02):** the corrected authentic trace passed 1,237 `$E1C2` comparison joins; exclude the 74 historical `$E1E8` scan rows, which used invalid `pointer + Y` for opcode `B2 EC` (`LDA ($EC)`). The current observer/verifier have been corrected in v2; CI passed for the corrected implementation at its code-tested revision; an authentic v2 capture now verifies 1,237 compare joins and 74 pointer reads in three loops. The full wrapper rejected that run after only 8 of 11 inputs, and game handoff remains open. The full cold capture was rejected: only 10 of 11 inputs were emitted, and `$E209`/`$E11D`, CD IRQ, the game-owned poll, and handoff were absent. Run 7 was the preceding handoff-oriented trace; callback run 1 is the newer reference capture and also lacks a game handoff. See the [run 2 report](source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md), [trace contract](source-lock/theron-syscard-branch-successor-trace-tool-20261202.md#optional-exchange-operand-observer), and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Theron capture-tooling update (2026-12-02):** the standard cold-capture wrapper now exposes the bounded `$E206 → $EC05` System Card return-follow trace as an opt-in route. Its retained authentic v2 sidecar was reverified against the JP Track 02 BIN, System Card image and same-run bootstrap-follow receipt in three TRV2 loops; 45 source-mapped rows join `$EC05 → $2CCA → $2CD1 → $4000`. This fixes capture reproducibility only. Run 7 verified all 11 scripted events at System Card polls, but observed no game-owned poll, `$E209`, or `$E11D`. No game handoff or gameplay claim follows. See the [capture-readiness record](theron/THERON_CAPTURE_READINESS.md) and [Theron TODO](../TODO-theron.md#2026-12-02--expose-the-bounded-system-card-return-follow-trace).

**Earlier JP operand trace (run 2, 2026-12-02):** the corrected authentic run 2 passed 1,237 `$E1C2` compare rows; the 74 `$E1E8` scan rows are invalid because opcode `B2 EC` is `LDA ($EC)`, without Y indexing. All 10 input events emitted in the run were verified at BIOS polls, but input 11 was not emitted. `$E209`/`$E11D`, CD IRQ, and game-owned polling were absent, so the complete cold capture was rejected. See the [run 2 report](source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md), [trace contract](source-lock/theron-syscard-branch-successor-trace-tool-20261202.md#optional-exchange-operand-observer), and [Theron TODO](../TODO-theron.md#2026-12-02--capture-operands-for-the-jp-system-card-response-branches).

**Theron reference update (2026-12-01):**

**Theron native input update (2026-12-02):** the authentic JP SDL input regression now follows the loaded Ak-Tu-Ba level-0 corridor to its source-bound wooden shield and verifies native keyboard pickup, same-source inventory selection, and drop. The expanded JP route passed three loops; US SDL and US BRAM Continue controls passed three loops each. This is bounded interaction coverage, not full inventory or campaign parity. See the [native JP evidence](source-lock/theron-native-jp-sdl-item-transaction-20261202.md) and [input controls](theron/theron_input.md).

**Theron item-use routing boundary (2026-12-02):** normal in-dungeon input routes `USE_ITEM` through the Theron boot runtime to `THERON_CMD_USE` on the facing cell. The current mechanic only attempts a door action; its retail actuator and the T900 held-item consumer remain unbound. Normal Theron dispatch bypasses the shared M11 DM1 potion/food/water routine, though a direct call with a Theron state could still reach those unsupported branches. The authentic JP shield route proves pickup/select/drop only. See the [routing boundary report](source-lock/theron-native-use-item-routing-boundary-20261202.md).

**Theron branch-successor tooling (2026-12-02):** run 7's earlier v1 scope passed its 1,311-row source-joined decision/successor result and 45-row return-follow join. The callback extension passed scoped decision (2,625), branch (1,314), return-follow (45), bootstrap, status, callback-state, and I/O/RAM checks. Its operand verifier reported 1,311 rows, but 74 `$E1E8` scan addresses used invalid `pointer + Y` for opcode `B2 EC` (`LDA ($EC)`); only 1,237 `$E1C2` compare joins retain scoped evidence. It observed `$E166 → $E168`, `$E16B → $E16D`, and `$E166 → $E176`; all 11 scripted inputs reached System Card polls and zero reached a non-System-Card poll. The first wrapper attempt stopped on a stale copied decision verifier; the verifier was corrected, but the full wrapper has not been rerun. `$E209`/`$E11D` and game-owned polling remain absent, so the capture is not accepted as a handoff or gameplay result. See the [run 1 capture report](source-lock/theron-disassembly/theron-jp-syscard-callback-branches-run1-20261202.md), [trace contract](source-lock/theron-syscard-branch-successor-trace-tool-20261202.md), and [capture readiness](theron/THERON_CAPTURE_READINESS.md).
 a cold authentic JP capture passed
the strict System Card I/O/RAM verifier with 122 paired `$E97A`/`$E97E`
accesses after the trace hook was corrected to snapshot instruction-local X.
Its verified RUN input reached BIOS poll `$E4C5`; execution then followed
`$E11B` → `$E14C` → `$E176`/`$CC17` into status polling without `$E11D`, CD
IRQ, or a game-owned poll. The run recorded 256 authenticated CD-RAM writes,
but no exact-LBA or game-owned consumer join. Command meaning and game handoff
remain unknown. See the [exchange analysis](source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md)
and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Theron cold-capture result (latest):** two authentic US cold attempts
delivered RUN and Button I to BIOS polls (including four-second holds), but
did not reach `$E11D`, a game-owned poll, or a rank candidate. A separate
scripted replay failed the guest-read check for its Button I event. These
captures do not change native-support status; the callback/service return and
complete game handoff remain open.

A follow-up isolated JP diagnostic applied a five-second Run event at frame
960, then timed out during BIOS status polling without `$E11D`, a game-owned
poll, or a rank window. It adds no gameplay evidence. Defer another long
traced replay until the BIOS return and scripted-input consumption boundary
are understood; see [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Theron JP input-replay follow-up (2026-12-01):** the authentic v4 cold
replay scheduled 22 events using a clean upstream Mednafen 1.32.1 PCE Fast
build. Status, callback, I/O/RAM, decision (6,305 rows), bootstrap (65,536
rows), and 129-instruction C852 checks passed their bounded validators; the
bootstrap and target-follow traces reached their configured caps. The input
verifier still found no read exposing the frame-2,880 mask before the next
event, and the launch verifier found no `$E11D` handoff. Later `$44C1/$44D2`
reads expose mask `0001` in the later polling window but do not fill the missing
frame-2,880 read or establish a downstream consumer. This run proves neither complete guest input
consumption nor gameplay. See
the [replay report](source-lock/theron-disassembly/theron-jp-boot-exchange-input-replay-20261201.md).

**Theron US progression update (2026-12-01):** the native US BRAM Continue
route now retains the original-body-verified vitals, attributes and skill
experience across the Track 02 stage roster rebuild. The authentic BRAM plus
hash-verified Track 02 stage-2 regression passed three TRV2 loops. Native
class-level derivation from experience and positive JP progress restoration
remain open. Static US/JP rank-evaluator candidates now show the XP-add and
divide-by-two path but lack runtime MPR and helper-return joins. An opt-in
bounded PCE Fast instruction/MPR trace now targets both candidate entries;
the isolated TRV2 PCE Fast rebuild now compiles and links, while authentic
gameplay capture remains pending. See the [candidate report](source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md),
[trace-tool contract](source-lock/theron-disassembly/theron-skill-rank-runtime-trace-tool-20261201.md),
[static alias audit, which found candidate-relative raw windows vary across dungeon copies without binding live helpers](source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md#static-helper-address-alias-audit),
[body source lock](source-lock/theron-original-backup-ram-body-layout-2026-09-23.md#native-cross-stage-progression-regression--2026-12-01)
and [capture readiness](theron/THERON_CAPTURE_READINESS.md).

**Theron JP save-state attempt (2026-12-01):** an isolated authentic-media
PCE Fast run created an autosave, but its screenshots remain on the opening
landscape/story sequence and the source-locked state inspector rejects its
preview dimensions. A separate cold authentic-media PCE Fast run now reached
the first-person dungeon HUD after twenty Button I taps. Its input trace hit
the 1,048,576-read cap at frame 2752, its rank trace has no candidate rows,
and no state was saved, so neither capture supplies an accepted state for
rank analysis. See the [visual checkpoint report](source-lock/theron-disassembly/theron-jp-first-person-visual-checkpoint-20261201.md).

This is the short, user-facing status summary for the whole project. Detailed
source audits and capture receipts remain in the linked game documentation.

| Game | Current status | What is verified | Main open boundary |
|---|---|---|---|
| Dungeon Master 1 | Playable PC DOS 3.4; bounded native routes for other editions | PC 3.4 runtime, viewport, HUD, input, combat and saves; Apple IIGS 2.0/2.1 original-media CLI/M12 first-world startup; Apple Silicon macOS boot smoke and original-data gates | Broader original-vs-Firestaff capture, IIGS title/entrance and DOC playback, and V2 material; the unreleased historical Macintosh prototype has no local authenticated data |
| Chaos Strikes Back | Verified bounded real-media routes; active hardening | Atari STX 50 Hz title-to-FTLCODE/runtime route, start-menu CLI, Amiga and FM Towns routes; FM Towns C28 entrance palette and MINI.DAT bootstrap state; Amiga F0107 source MEDIA720 scale and C696 anchor selection from authentic Graphics.DAT; SWSH palette/logo/sample parsing and playback path | Matched Amiga frame, palette/light, inscription and trapdoor verification; native intro timing and audible output; DSA/save corpus, wider campaign and viewport evidence |
| Dungeon Master II: Skullkeep | Verified bounded real-media routes; active hardening | M12 source-owner selection, English/French DOS menu-to-runtime routes, Amiga title/New Game/runtime, FM Towns in-memory title/menu/runtime slices, source-owned viewport/HUD and focused mechanics | Edition-matched title palette/timing, input, audio and dungeon-composition parity across editions |
| DM Nexus | Active real-data bring-up | Saturn DMDF/DGN data, CUE-owned CDDA and STABG source selection, source-bound decoding and bounded rendering of five authentic MAPD title planes, capture-only VDP1/VDP2 decoders, and an NBG1 tile-fetch address correction tested against an authentic Japanese startup frame in merged PR #19. Firestaff does not yet reproduce the native Saturn title composition or menu. Japanese retail and English-version Ymir cold boots reach the native title menu; the English screenshot replay is pixel-exact, and its source join has 126 informative matches among 137 textured draws. A capture-only Firestaff priority composition also matches one authentic Ymir gameplay frame across all 71,680 native RGB pixels; this one-state comparison does not admit the live renderer. Extracted JP/EN/FR owners use regional `RLOWFIX.BIN` plus localized UI hashes; supplemental discs must match the owner. Authentic JP and EN menu tests passed, including rejection of a Japanese CUE for an extracted EN owner. The authentic Japanese CUE/BIN-only layout now reaches the same capture-gated title through CLI and menu admission. | Full Firestaff Saturn title composition and title-to-menu parity; menu/face, HUD and dungeon source-to-VDP material semantics; native event/audio playback and full playability; production readiness remains 0% |
| Theron's Quest | Verified bounded native JP and US routes; active real-media bring-up | Native direct launch skips Firestaff's Run menu/System Card; US Debug boot probe ends at `levelLoaded=0`. Native JP fresh start reaches a loaded dungeon; authentic US Track 02 plus matching Ak-Tu-Ba-complete BRAM reaches dungeon 2 through Continue. The eight selected regional real-media/native startup, later-dungeon and input CTests passed three consecutive loops (24 executions); SDL coverage includes mouse-panel/touch input, movement, wait, champion selection and US item pickup/reselect/drop. Native M11 rejects the authentic empty JP BRAM; positive JP progress restoration remains open. Source-only loaders admit all seven dungeons in both regions. A bounded native `--debug` spawn-source receipt was byte-verified in three headless JP loops against an independent extraction from the authentic Track 02 BIN; an authentic DM1 control emitted no Theron receipt. This verifies source-metadata reporting only, not runtime selection, spawning or rendering; see the [receipt evidence](source-lock/theron-track02-spawn-debug-receipt-20261101.md). Authenticated US/JP full-ISO projections now bind the same eight creature-pointer and five regular-spawn zone records as their raw BINs; pointer records 0–4 resolve in order to those zones, and records 5–7 have zero offsets. This is source metadata only, not evidence of runtime pointer selection, category semantics, or spawning. A newer authenticated JP state-only replay consumed five scripted controller events but recorded zero spawn-consumer/register entries, zero RNG samples, and no dungeon transition; it does not establish movement or spawn semantics. A cold JP reference capture confirms four-second Button I holds on NEW GAME and FILE 1 advance into Akutuba; its `.mc0` is an emulator device snapshot, not BRAM, and the captured 2 KiB BRAM remains empty. Three JP PCE Fast pairs show repeatable guest-read-conditioned `$C1FC` TII transfers from `$20B4` to candidate `$2040/$2041` bytes; a 128-instruction repeated context includes `$C1D6` call/return and conditional fall-through. The static source associates the TII with teleporter destination copying, so the dynamic path does not establish player movement. An isolated authentic US cold Drator replay reached `start`, `left-event` and reentry and recorded 132 `$C852` fetches; its first five 512-byte runtime windows at `$0DC852` exactly match authentic Track 02 raw offset `$A3AD2`. Its same-session trace joins writes and reads of generated row offsets 6–8 and records a later ten-byte TII copy to a work buffer. A strict verifier accepts constructed `$CBC6` and `$45C3` fetch windows read from the authenticated US BIN and lists four and three matching raw offsets, respectively; these tooling rows do not bind the live reader instructions to a unique runtime LBA/occurrence. The filtered observer reached its cap after the row reads; route reentry was recorded separately. The 8,388,608-row BIOS trace is explicitly truncated; its streaming verifier processed it at low memory and correctly rejected the truncation marker. The wrapper rejected the capped capture package. A later authentic JP state-only trace reached the 8,192-row `$3879` cap before `$C852`; its separate first-hit sidecar reported zero rows (`not_observed`), and JP `$C85E` was opcode `$A6` at `$0D285E` with no `$5039`. A later authentic US cold trace records ordered `$C852` → `$C85E` `JSR $5039` → `$5039` dispatch under MPR2 `$68`; live bytes at `$5039` differ from the static candidate. Its wrapper package was rejected because live `$45C3` did not match retail Track 02 and status/consumer traces hit their caps. A hash-gated scan found no contiguous 8 KiB match for the 102 unique MPR2 `$68` windows in raw US Track 02 or Track 19; a separate authentic `$23AD` output matched 0/102 windows, while other decode or runtime-write sources remain possible. C852 schema v3 and the all-writer trace share a per-run capture ID, with wrapper-receipt hashes and full-page completeness checks. The verifier has fixture coverage, but no authentic same-session capture has exercised it. Generated-row semantics remain open. A later authentic run used the source-scoped BIOS and Drator-row filters; the capture still failed source validation and reached trace caps. Separate authentic-state capture verifies bounded VRAM trace ordering after a single guest read. Three repeatable JP state-only traces now classify 1,327 reads to candidate Map 0 and 64 `$AE66` reads to Map 3, with no unmatched source addresses; this still does not establish active-map identity, pose, or tile semantics. The bounded PCE Fast observer records `$AE66` stack-return candidates and `$AEC0-$AEC2` read/write events. Its source-anchored indirect-jump-follow installer passed three patch-only loops and the full TRV2 PCE Fast build. Fresh r20 input verification passed both events and captured 623 Map 0 reads, 30 Map 3 reads, and 90 scratch write/read joins; the overall package was rejected because no indexed `$40E1` dispatch occurred. The stack candidates and scratch semantics remain unresolved. See the [caller/scratch report](source-lock/theron-disassembly/theron-jp-map-reader-caller-scratch-observer-20261202.md). The JP active-map capture now has a concrete acceptance chain from authenticated Track 02 reads through runtime selection and a pose-bound tile consumer to atomic VDC/VCE/VRAM state; no capture has joined that chain yet. Active-map identity, field semantics, collision, visible effect, cold CD handoff and native parity remain unproven. | Full wrapper-verified handoff capture; generated-row consumer semantics; downstream row-buffer semantics; source-bound dynamic viewport and paired retail frame; active-map/position semantics; collision and pose-to-render joins; authenticated cold game-owned handoff; later progression; positive JP progress-save round-trip; broader save, audio and complete gameplay parity. See [capture readiness](theron/THERON_CAPTURE_READINESS.md), [ordered US call-window report](source-lock/theron-disassembly/theron-us-c852-runtime-call-capture-20261101.md), [Drator capture boundary](source-lock/theron-us-drator-c852-cold-capture-20261031.md), [runtime spawn capture](source-lock/theron-disassembly/theron-runtime-spawn-capture.md), [state comparison](../parity-evidence/verification/theron_v1_jp_state_movement_input_compare_20261031/README.md), [active-map capture chain](../TODO-theron.md#2026-11-01--define-the-jp-active-map-capture-acceptance-chain), and [instruction context](source-lock/theron-disassembly/theron-pce-fast-tii-control-flow-20261031.md). |

Latest reference-capture update (2026-12-01): the December 1 JP exact-LBA active-map run was rejected without `$E11D`, an LBA 3674 read, CD IRQ, or authenticated CD-to-RAM receipt. A separate JP boot-exchange capture passed the BIOS I/O/RAM verifier with 122 paired `$E97A`/`$E97E` accesses and 256 authenticated CD-RAM write receipts, but no exact-LBA or game-owned consumer join; RUN reached BIOS poll `$E4C5` and returned to status polling without `$E11D`. Two latest authentic US cold retries delivered RUN and Button I to BIOS polls but still did not reach `$E11D`, a game-owned poll, or the rank window; a scripted replay failed the Button I guest-read check. These are capture blockers, not gameplay evidence. See the [JP cold active-map capture](source-lock/theron-disassembly/theron-jp-active-map-cold-capture-20261201.md), [System Card exchange analysis](source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md), and [capture readiness](theron/THERON_CAPTURE_READINESS.md).


An offline scan of an authentic JP `.mc0` state found the exact 1,260-byte
Akutuba descriptor-and-map source span in the inflated payload at `0x6633b`.
A source-locked Mednafen 1.32.1 inspector maps it to HuC CD-RAM physical page
`$74` (`$0E891D`); the saved MPRs do not select that page. All four maps are
present, so the active map remains unknown. The state includes an embedded
preview and named VCE/VDC0/VRAM/SAT snapshot variables, but no pose-bound
consumer. This does not change the native parity boundary; see the [source-match report](source-lock/theron-disassembly/theron-jp-akutuba-map-source-sector-20261101.md#offline-save-state-source-match-2026-11-01).

A read-only comparison of the authenticated US standard-PCE state
(`f17f377df210b4a3ae904a13fb85a7f0`) and US Track 02 maps all four authentic
Akutuba arrays to `HuC.SysCardRAM` offsets `0x18ad7`, `0x18afa`, `0x18bd2`
and `0x18cf2`. Saved MPR3 selects page `$74`, which maps the page into
`$6000–$7fff`; the four arrays remain resident together, so this does not
identify the active map. Two addresses from an older movement trace align
with bytes in map 0 under the saved mapping, but that trace lacks a
contemporaneous MPR record. See the [US state map binding report](source-lock/theron-us-authentic-standard-pce-state-map-binding-20261101.md).

A newer JP PCE Fast state-only reference capture validates 4,096 bounded VRAM
commits after an authentic-state guest read at `$44C1` (shared events 58758–58761).
It confirms trace-gate operation and event ordering only: the run reports
`transition=missing` and does not prove causality, a visible response, cold
media handoff, or Firestaff parity. See the [source-locked capture report](source-lock/theron-disassembly/theron-jp-pce-fast-input-gated-vram-trace-20261031.md).

The opt-in `$C852` fetch hook has now been used in an authentic US cold replay
that reached Drator start, left-event and reentry. Its first five 512-byte
runtime windows exactly match US Track 02 raw offset `$A3AD2`. The same-session
trace proves a write/read match for generated-row offsets 6–8 and a later
ten-byte TII copy to a work buffer. A strict source-byte verifier matches
constructed `$CBC6` and `$45C3` windows against the authenticated US BIN and
finds four and three matching raw offsets, respectively. These constructed
windows do not identify a live fetched occurrence or bind it to an LBA. The
8,388,608-row BIOS trace is explicitly
truncated; its streaming verifier rejects the cap marker. Generated-row
semantics remain open; the wrapper completed but rejected the capped BIOS trace. See
[capture readiness](theron/THERON_CAPTURE_READINESS.md) and the
[source-locked capture boundary](source-lock/theron-us-drator-c852-cold-capture-20261031.md).

The latest local M12 real-media sweep separately exercised keyboard and mouse
selection for all five game cards. Its first-runtime route passed for DM1,
CSB, DM2 and Theron US; a direct Theron JP selection also passed. Nexus
selection remains an authentic title handoff only; it does not pass the Saturn
menu capture gate or start gameplay. The detailed commands, data-preservation checks and limits are in
the [startup support gap analysis](STARTUP_SUPPORT_GAP_ANALYSIS.md#latest-local-real-media-menu-check-2026-10-27).

## Completion reporting

Firestaff does not assign invented percentages to a game, version or platform.
Completion is reported by the strongest evidence-backed status in the platform
matrix: **Playable**, **Verified route**, **Data path**, **Preservation**, or
**Unsupported**. A verified boot probe is therefore not reported as completed
gameplay, and a parser or synthetic fixture never raises a row above its
real-media evidence.

| Game | Completion status | Platform source of truth |
|---|---|---|
| Dungeon Master 1 | Playable on PC DOS 3.4; other editions remain separately scoped. | [DM1 platform rows](PLATFORM_STATUS.md#dungeon-master) |
| Chaos Strikes Back | Verified bounded routes on Atari ST, Amiga and FM Towns; no original DOS/PC release. | [CSB platform rows](PLATFORM_STATUS.md#chaos-strikes-back) |
| Dungeon Master II: Skullkeep | Verified bounded routes on DOS, Amiga, FM Towns and the listed Macintosh editions. | [DM2 platform rows](PLATFORM_STATUS.md#dungeon-master-ii-the-legend-of-skullkeep) |
| DM Nexus | Verified Saturn data and bounded MAPD title-plane render; Japanese retail and English-version Ymir references reach the native menu, but Firestaff does not yet reproduce that native title/menu or start Nexus as a playable game. The measured implementation coverage is documented separately. | [Nexus platform row](PLATFORM_STATUS.md#dm-nexus), [Nexus completion](nexus/NEXUS_COMPLETION.md), [English cold-boot evidence](nexus/nexus_startup.md#english-cold-boot-reaches-the-native-title-menu-2026-10-27) |
| Theron's Quest | Firestaff runs the game in its native C/SDL runtime. Direct native launch enters Theron's title/startup path without Firestaff's Run menu or a System Card; the dedicated US Debug boot probe reported `levelLoaded=0`. Separately, JP reaches a loaded dungeon with native ticks and rendered frames, and authentic US Continue reaches dungeon 2. Three native JP SDL event-loop runs also verify keyboard, Button II, mouse/touch and source-backed item routes against authentic Track 02; see the [input report](source-lock/theron-native-jp-sdl-input-events-real-media-20261203.md). The viewport is not yet proven to update from authenticated game state, and neither dungeon route has a paired retail image. A separate authentic US reference trace records `$C852` → `$C85E` `JSR $5039` → `$5039` under MPR2 `$68`; live target bytes differ from the static candidate, and the wrapper rejected the package because live `$45C3` failed source matching and bounded traces hit their caps. Host save persistence and campaign-state translation remain distinct evidence boundaries. | [Theron platform rows](PLATFORM_STATUS.md#therons-quest), [capture readiness](theron/THERON_CAPTURE_READINESS.md), [US ordered call-window report](source-lock/theron-disassembly/theron-us-c852-runtime-call-capture-20261101.md), [runtime-page source scan](source-lock/theron-disassembly/theron-us-mpr2-68-runtime-page-source-scan-20261101.md), [direct-launch evidence](source-lock/theron-native-debug-direct-launch-20261031.md) |

The completion matrix also includes evidence-coverage scores for individual
game targets; those scores describe documented gate coverage, not a percentage
of a finished game. Nexus separately reports its six-domain implementation
coverage (44.0%), weighted startup-to-HUD chain (33.1%), and production grade
(0%) under its Saturn capture model. Neither set of figures replaces the
evidence-backed status labels above.

The dated [preservation status](PRESERVATION_STATUS_2026-08-11.md) records
the current source, format and real-media boundary for every game.

## CSB boundary in brief

CSBWin is retained as a source/disassembly reference for engine and format
research. It is not game data, not a Firestaff PC route, and cannot make CSB
into a DOS title: CSB has no original DOS release and `--platform pc` remains
closed. PC-9801 and X68000 are also unsupported CSB platforms.

## Shared presentation priority

Across all five games, presentation work is sequenced in the same order:

1. **Startup** — authentic media admission, title/intro route and launch gate.
2. **Menu** — source-bound navigation, options and game selection.
3. **HUD** — real bitmap, palette, font and layout ownership.
4. **Viewport** — source-backed map, object, creature, lighting and camera output.

An earlier stage must be stable before a later stage is described as complete.
This keeps a working launcher or synthetic HUD fixture from being mistaken for
full original-data gameplay.

## Evidence rules

“Verified” means that the relevant source or real-data receipt exists and its
focused checks pass. A synthetic fixture can prove a parser or state-machine
contract, but it cannot prove original-media parity. Screenshots in public
documentation must be real runtime captures; generated or fallback art is not
promoted as game evidence.

## Runtime dependency boundary

Production Firestaff starts only from user-supplied game media. It neither
requires nor reads BIOS, firmware, or System Card files, and it never launches
an external emulator. Historical capture and reverse-engineering material may
refer to those tools as evidence provenance, but it is not a runtime input or
installation requirement.

## Build and CI

The canonical local build is documented in [`DATA_SETUP.md`](DATA_SETUP.md)
and the CI checks in [`CI.md`](CI.md). GitHub Actions runs strict warnings,
asset hygiene, native builds on three operating systems, headless probes and a
cross-platform determinism comparison. Rapid pushes to `main` cancel obsolete
runs, so status must always be read from the newest commit.

The [Firestaff wiki](https://github.com/yeager/firestaff/wiki) expands this
summary with per-game format, hardware and reverse-engineering notes. The
checked-in wiki source is under [`docs/wiki/`](wiki/).
