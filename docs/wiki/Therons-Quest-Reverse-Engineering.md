**Correction to JP `$6A99` capture (2026-12-03):** `$6A99` is a data-table
address in authentic JP Track 02, not an instruction PC. The previous observer
watched PC `$6A99`; its zero rows do not say whether the table was read. Cold
run 1 had no locator-list data-read observer, and its `$50D2/$50D6` contexts
had a zero Page1 pointer under MPR2 `$80`. A separate autoloaded state-only
trace observed `$6A9D/$6A9E` reads through MPR3 `$74`, but did not establish
cold handoff or gameplay. The revised analyzer defines byte,
effective-address, and MPR checks for mapped data reads, but the capture
instrumenter now records bounded `$50D2/$50D6` reads from `$6A91-$6B02`
through MPR3 `$74`; the analyzer checks source bytes, effective addresses,
physical mapping, and event order. Run 1 predates this observer and provides
no such read rows. See the [read analyzer contract](../source-lock/theron-disassembly/theron-jp-map-locator-read-analyzer-20261203.md),
[analyzer](../../scripts/analyze_theron_jp_map_locator_context.py), and [corrected run 1 report](../source-lock/theron-disassembly/theron-jp-map-locator-cold-capture-run1-20261203.md),
[table analysis](../source-lock/theron-disassembly/theron-jp-akutuba-map-index-reader-20261101.md),
and [static caller dataflow note](../source-lock/theron-disassembly/theron-jp-candidate-reader-static-caller-dataflow-20261203.md).

# Theron's Quest (PC Engine CD) — Reverse Engineering Wiki

**JP `$4FA7` same-page candidate audit (2026-12-04):** the authentic
`$50D2` caller source window conditionally projects to six repeated `$4FA7`
code windows in Track 02. Their repeated occurrence and the adjacent
normalization/check instructions do not identify a loaded copy or assign
meaning to `$2D/$2E`. See the [source report](../source-lock/theron-disassembly/theron-jp-4fa7-same-page-source-candidate-20261204.md)
and [authentic-media verifier](../../scripts/verify_theron_jp_4fa7_same_page_candidate.py).

**JP `$AE66` stack-candidate projection (2026-12-03):** the 99 r20 map-reader
contexts carry `$0D08/$0D0A` stack-value candidates with `MPR0=$FF`, which
Mednafen maps as I/O rather than System Card ROM. The caller field remains
`$FFFF`; the earlier BIOS-bank projection was incorrect and is withdrawn. The
trace does not establish whether the bank changes before return. The movement-context
instrumenter now records raw stack bytes/addresses and a bounded preceding
instruction window for future captures, but not stack-write provenance or a
verified call. See the [mapping-correction report](../source-lock/theron-disassembly/theron-jp-map-reader-stack-candidate-mapping-correction-20261203.md)
and [instrumenter](../../scripts/instrument_mednafen_theron_pce_fast_movement_context_trace.py).

**Latest exact-frame cold display (2026-12-03):** JP run 9 captured a Japanese
story-card at frame 2880 after RUN was moved to frame 480. The exact-frame
receipt aligns the rendered frame with the scripted-input frame, but the
wrapper rejected handoff without BIOS `$E11D`, CD IRQ, game `$E009`, or an
accepted transition. The `run-path` filter retained only 2 of 30 required
I/O/RAM addresses, and the decision trace reached its row cap. This does not
establish that input caused the screen or that gameplay began. Earlier run 6
captured a dungeon-like display at frame 5400 and verified 15/15 controller
polls, but likewise did not pass handoff checks. See the [run 9
report](../source-lock/theron-disassembly/theron-jp-title-frame-cold-capture-run9-20261203.md),
[run 6 report](../source-lock/theron-disassembly/theron-jp-pce-fast-frame5400-cold-capture-run6-20261203.md),
and [exact-frame guide](../theron/THERON_EXACT_FRAME_SNAPSHOT.md).

**Latest native start-pose boundary (2026-12-04):** the authentic Track 02
level data does not bind Theron's retail start coordinate or heading. The
native loader's first-floor candidate remains `FIRST_FLOOR_FALLBACK`, and
runtime entry requires source-bound pose provenance. The December 4 static
caller/target audit found repeated JP source copies, including a seventh-copy
target variant, but did not identify a loaded copy or assign pose semantics.
The V5 context observer has compiled but has not been used in a capture. No
cold capture joins an active map, party pose, and tile consumer. Keep the
fallback gate closed. See the [static target-copy
audit](../source-lock/theron-disassembly/theron-jp-candidate-reader-static-target-copies-20261204.md),
[observer contract](../source-lock/theron-disassembly/theron-jp-pose-candidate-instruction-context-tool-20261204.md),
and [source-pose audit](../source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

**Latest copied-code execution join (2026-12-03):** cold JP run 25 observed
both `$3809/$3810` TAI instructions and joined all 4,570 transfer rows to
independent destination writes at event delta +1; the focused verifier passed
three loops. Same-run BIN/LBA provenance and transfer-buffer meaning remain
unknown, and the wrapper rejected handoff without BIOS `$E11D` or a CD IRQ.
See the [run 25 report](../source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run25-20261203.md),
[observer](../../scripts/instrument_mednafen_theron_pce_fast_tai_source_window.py),
and [verifier](../../scripts/verify_theron_pce_fast_tai_source_window.py).

Each of two distinct cold consumer traces (runs 17 and 18) contains 32 reads
of candidate BaseRAM `$2040/$2041`. Three loops of the analyzer on each trace
source-matched 18 of 20 distinct reader contexts to recurring authentic Track
02 code windows. Some matched windows load the values into X/Y or add them
with `$3F`; the evidence does not bind the loaded source copy or assign pose,
selector, or tile semantics. Both traces have unresolved global truncation
markers. See the [candidate-reader
report](../source-lock/theron-disassembly/theron-jp-candidate-2040-2041-readers-run18-20261203.md)
and [analyzer](../../scripts/analyze_theron_jp_candidate_pose_field_reads.py).

Static disassembly now records exact caller-level flow at the recurring
`$C5AE`, `$C5DC`, `$A007`, and `$A097` windows. The calls cross MPR windows,
their runtime source copies are not selected, and these instructions do not
assign pose/map/tile meanings. See the [static caller dataflow note](../source-lock/theron-disassembly/theron-jp-candidate-reader-static-caller-dataflow-20261203.md).

The December 4 static target-copy audit found the first six `$C5AE` callers
target `$5D5C`, while the seventh targets `$5D5F`; a separate seventh target
candidate at `$C160` has different bytes. These repeated candidates do not
identify a loaded runtime copy or establish the field's purpose. See the
[static target-copy audit](../source-lock/theron-disassembly/theron-jp-candidate-reader-static-target-copies-20261204.md).
The seven-copy source windows are checked by the [authentic-media verifier](../../scripts/verify_theron_jp_static_reader_target_copies.py);
this static check does not identify a runtime source copy.

The movement-context observer now emits V5 rows for ten candidate reader and
callee PCs, including physical PC/MPR mapping, registers, a bounded code
window, and raw MPR1 stack bytes. The instrumented reference source compiled,
but no capture has consumed these rows. They do not select a loaded source
copy or identify pose fields. See the [observer contract](../source-lock/theron-disassembly/theron-jp-pose-candidate-instruction-context-tool-20261204.md).

Run 26's follow-up source-capture attempt was rejected: it filtered LBA 3964
after confusing raw-payload and ISO-projection offsets. The unique TAI window
is at raw user-data offset `0x71009`, ISO projection offset `0x1009`, raw BIN
offset `0x81C79`, or LBA 3740 user offset 9. Run 26 observed the BaseRAM
destination writes without matching CD reads and adds no source join. Run 18
already proves the LBA 3740 source-to-BaseRAM copy in its own event sequence;
this still does not bind run 25's TAI execution to that source copy. See the
[run 26 rejection](../source-lock/theron-disassembly/theron-jp-ram-code-source-window-run26-rejected-20261203.md),
[run 18](../source-lock/theron-disassembly/theron-jp-ram-code-source-window-run18-20261203.md),
and [run 25](../source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run25-20261203.md).

**Latest source-to-RAM join (2026-12-03):** cold JP run 18 joins eight bytes
read from authentic Track 02 LBA 3740 to sequential BaseRAM writes at
`$1F1809–$1F1810`. The unique raw-source window disassembles as two `TAI`
instructions. This binds the bytes copied into BaseRAM, not the meaning or
execution of the transfers; the separate `$D365` runtime source and complete
game handoff remain unresolved. See the [run 18 report](../source-lock/theron-disassembly/theron-jp-ram-code-source-window-run18-20261203.md)
and [source-window verifier](../../scripts/verify_theron_jp_cold_ram_source_window.py).

**D365 observer result (2026-12-03):** authentic cold run 14 joined the
`$20C9=$02` operand to the `$D365` comparison and not-taken `$D36B` successor;
the wrapper and three verifier loops passed. The full wrapper rejected the
handoff because BIOS `$E11D`, CD IRQ, game dispatch and loader TII were absent.
Run 11 found seven byte-identical copies in authentic JP Track 02, and run 14's
code-RAM writer trace recorded no writes in the observed destination range.
The loaded copy is unresolved. See the [run 14 report](../source-lock/theron-disassembly/theron-jp-d365-follow-cold-run14-20261203.md),
[tool contract](../source-lock/theron-disassembly/theron-jp-d365-follow-trace-tool-20261203.md),
and [current TODO](../../TODO-theron.md).

**Latest source-analysis boundary (2026-12-03):** the authentic JP cold
frame-3800 run 11 reproduced the earlier display and device-state payload
hashes, while its expanded main-RAM trace still did not establish the loaded
code-copy identity or `$C9` semantics. The independent D334 run 14 captured a
bounded `$1F00C8` write stream without a post-store read. Neither wrapper
verified the retail handoff, and neither result establishes gameplay or
native parity. See the [frame consumer report](../source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-consumer-run11-20261203.md),
[D334 run 14](../source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run14-20261203.md),
and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

**Native item-use boundary (2026-12-02):** in-dungeon `USE_ITEM` reaches the
Theron `THERON_CMD_USE` route on the facing cell. That route currently only
attempts a door action, whose retail state change is unbound. It does not
establish a held-item effect or invoke the shared M11 DM1 potion/food/water
logic. The JP shield evidence covers pickup/select/drop only. See the
[routing boundary report](../source-lock/theron-native-use-item-routing-boundary-20261202.md).

**Latest cold first-person input receipt (2026-12-02):** three authentic JP
Rev. 1 cold PCE Fast replay loops passed the 23-event scripted-input poll
verifier with 100-frame Button I holds. Every event was followed by a matching
controller read; 19 witnesses were in System Card code and four were at
non-System-Card sites, including the observed `$44C1/$44D2` pair. This records
poll consumption, not a complete handoff, gameplay effect, or native parity.
The zero-preview state remains rejected by default. See the [receipt](../source-lock/theron-disassembly/theron-jp-first-person-cold-input-poll-receipt-20261202.md)
and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

**Cold first-person source-bind diagnostic (2026-12-02):** a cold run on
authentic JP Rev. 1 media reached the first-person Akutuba screen. The
zero-preview state remains rejected by default; a new explicit diagnostic
option parses it without changing Firestaff save admission. The Akutuba source
span is present in HuC CD RAM page `$74` at `$0E891D`, but loaded-source
provenance and active-map/pose/render consumers are unresolved. The initial
input trace hit its cap before event frame 3300; a later cold replay passed a
scoped poll-consumption check. See the [source-bind report](../source-lock/theron-disassembly/theron-jp-first-person-empty-preview-state-source-bind-20261202.md)
and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

> Current summary and task order: [Theron capture readiness](../theron/THERON_CAPTURE_READINESS.md)
> and [Theron TODO](../../TODO-theron.md). Older dated sections below record
> evidence as it was available and must not be read as current support claims.

**Map-reader payload-verifier update (2026-12-02):** the source verifier now
accepts a 64-byte window only when it lies wholly inside an authenticated
MODE1/2352 user-data payload. Three TRV2 loops using authentic JP media
revalidated the reported 7/7/6 `$5999/$599D/$C208` candidates. These repeated
source copies do not identify the loaded occurrence or prove gameplay. See
the [projection report](../source-lock/theron-disassembly/theron-jp-map-reader-payload-projection-verifier-20261202.md).

**Earlier state-only pointer/input follow-up (2026-12-02):** mouse and Button I
replays used an emulator-generated save. Their pointer sidecars hit the
20,000-event cap, the retained `$D1BE/$D1DD` reads did not vary with scripted
input, and no `$D515->$D530->$D588` path was observed. `$D1E0` branches to the
next pointer window to instrument at `$D220`. No pointer-coordinate, click,
gameplay, or native-parity semantics are established. See the [capture
report](../source-lock/theron-disassembly/theron-jp-state-only-pointer-input-follow-up-20261202.md).

**Pointer trace tooling update (2026-12-02):** optional Mednafen tracing now
covers `$D220-$D25F` and allows at most 100,000 pointer rows. Its opt-in
`THERON_CAPTURE_POINTER_TRACE_D220_ONLY=1` mode samples every 64th instruction
entry in that window and requires PCE Fast plus C1DF tracing. The focused
instrumenter and live-capture checks passed, and the isolated TRV2 PCE Fast
build includes the hook. A retained state-only replay completed 41 scripted
mouse-device updates and captured 2,472 D220-only pointer rows without
truncation, but had no cold CD/RAM handoff and showed no change in the four
watched pointer-RAM writes. See the [sampled capture report](../source-lock/theron-disassembly/theron-jp-state-only-d220-sampled-mouse-capture-20261202.md)
and [tooling report](../source-lock/theron-disassembly/theron-jp-pointer-trace-window-extension-20261202.md)
and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

The sampled replay supersedes the earlier same-day D220 attempts that ended
during neutral input before any mouse delta or button sample. It still uses a
generated save state and has no cold CD/RAM handoff; the changed input sequence
did not change the four watched RAM writes. No pointer-coordinate, click, or
gameplay behavior is established.

**Initial `$D220` state-only pointer recapture (2026-12-02):** three bounded
loops retained 1,342, 1,769, and 1,342 register rows at `$D220` without a
sidecar truncation marker. They ended during neutral input, before the scripted
mouse deltas or button sample, and recorded no watched pointer-RAM writes.
Their generated state has no cold CD/RAM provenance and `transition=missing`;
this is an instrumentation observation only. See the [capture report](../source-lock/theron-disassembly/theron-jp-state-only-d220-pointer-capture-20261202.md).

**Latest authentic JP operand recapture (v2, 2026-12-02):** the corrected pointer observer passed three source/branch verifier loops for 1,237 comparisons and 74 scan reads. The full package remains rejected after only 8 of 11 inputs and no game handoff. See the [capture report](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-v2-capture-20261202.md).

**Latest JP state-only consumer-context replay (r22, 2026-12-02; diagnostic re-read 2026-12-04):** three loops verified bounded instruction windows at `$5999`, `$599D`, and `$C208` against authenticated JP Track 02, and both scripted events were read at `$44C1`. A later diagnostic re-read found the descriptor/map span in HuC CD RAM bank `$74` and unlabelled BaseRAM bytes `$40/$41 = $02/$03`. The emulator-generated save remains rejected by Firestaff's inspector; the broader trace hit its cap. No cold-loader source join, active-map/pose semantics, VDC-I/O, paired frame, gameplay, or native parity is established. See the [r22 report](../source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md).

**JP `$AE66` lookup correlation (2026-12-02):** a source-matched instruction
sequence and the r20 state-only trace join 30 Map 3 reads and 90 indexed
scratch writes to authentic Track 02 bytes. This byte correspondence does not
identify a loaded source occurrence, active map, party pose, or tile use. The
scratch-flow analyzer's decimal event-sequence parsing was corrected; all 90
write/read joins still pass. Firestaff now exposes the bounded `$AE66` lookup
as three opaque bytes from authentic JP media; the real-media regression
checks X=`$07/$09` → index `$1F` → `$3C/$63/$18`, plus the input bounds and
rejection cases. These bytes are not used by gameplay or rendering. See the
[source-join and decoder report](../source-lock/theron-disassembly/theron-jp-ae66-map3-lookup-correlation-20261202.md)
and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

**JP state-only consumer replay r21 (2026-12-02):** bounded A1A9, A1B7, and guest-input checks pass, but the autoload state, unknown media variant, absent CD/RAM provenance and absent map-reader/VDC-I/O traces make the package unsuitable for cold-loader or gameplay claims. See the [r21 report](../source-lock/theron-disassembly/theron-jp-state-only-r21-consumer-capture-rejected-20261202.md).

**US standard-PCE state-only source map (2026-12-02):** an isolated run summary reports contexts at `$5999`, `$599D`, and `$C208` from authentic US states. Each 64-byte window has seven repeated Track 02 occurrences, independently rechecked against the available media. The trace logs are unavailable locally, and both cold-route packages were rejected for missing provenance. This is not gameplay or native-parity evidence. See the [US source-map report](../source-lock/theron-disassembly/theron-us-map-reader-consumer-instruction-source-map-20261202.md).

**Earlier exchange-operand trace (run 2, 2026-12-02):** only its 1,237 `$E1C2` compare joins retain scoped evidence. Exclude all 74 historical `$E1E8` rows because opcode `B2 EC` is `LDA ($EC)`, without Y indexing; the same defect invalidates the callback run 1 scan rows. The v2 observer/verifier now use the pointer address, CI passed for the corrected implementation at its code-tested revision; an authentic v2 capture now verifies 1,237 compare joins and 74 pointer reads in three loops. The full wrapper rejected that run after only 8 of 11 inputs, and game handoff remains open. The run 2 cold capture remains rejected: only 10 of 11 inputs reached BIOS polls, with no `$E209`/`$E11D` or game-owned poll. See the [run 2 report](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md), [callback run 1 report](../source-lock/theron-disassembly/theron-jp-syscard-callback-branches-run1-20261202.md), [trace contract](../source-lock/theron-syscard-branch-successor-trace-tool-20261202.md#optional-exchange-operand-observer), and [TODO](../../TODO-theron.md#2026-12-02--capture-operands-for-the-jp-system-card-response-branches).

**Callback branch capture (2026-12-02):** the source-joined branch sidecar passed with 1,314 rows and recorded `$E166 → $E168`, `$E16B → $E16D`, and `$E166 → $E176`. Scoped decision (2,625), branch-successor (1,314), return-follow (45), bootstrap, status, callback-state, and I/O/RAM checks passed individually after a stale verifier copy was corrected; the full wrapper was not rerun. Exclude all 74 historical `$E1E8` operand rows: opcode `B2 EC` is `LDA ($EC)`, without Y indexing. Only the 1,237 `$E1C2` compare joins retain scoped evidence. The v2 observer/verifier now use the pointer address; CI passed for the corrected implementation at its code-tested revision; an authentic v2 capture now verifies 1,237 compare joins and 74 pointer reads in three loops. The full wrapper rejected that run after only 8 of 11 inputs, and game handoff remains open. All 11 scripted inputs reached System Card polls and zero reached a non-System-Card poll. `$E209`/`$E11D` and a game-owned poll remain unobserved, so this is not a game handoff. See the [branch trace contract](../source-lock/theron-syscard-branch-successor-trace-tool-20261202.md), [run 2 operand report](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md), and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

**Latest JP consumer-trace result (2026-12-02):** run 7 replayed the authentic
MODE1/2048 ISO after raw Track 02 projection verification. Its 1,311-row
narrow decision stream and all 1,311 source-joined successors passed
verification; its 45-row return-follow trace also joined
`$EC05 → $2CCA → $2CD1 → $4000`. All 11 scripted inputs were read by System
Card polls, but zero non-System-Card polls occurred. `$E209`/`$E11D`, CD IRQ,
and game-owned handoff were absent, so the wrapper rejected the full capture.
This verifies BIOS input consumption only; it does not prove game input,
handoff, gameplay, or T900/item semantics. See the [run 7 report](../source-lock/theron-disassembly/theron-jp-bounded-return-follow-run7-20261202.md),
[run 5 report](../source-lock/theron-disassembly/theron-jp-bounded-return-follow-run5-20261202.md),
[run 4 report](../source-lock/theron-disassembly/theron-jp-bounded-return-follow-run4-20261202.md),
and the [earlier consumer-trace rejection](../source-lock/theron-disassembly/theron-jp-t900-consumer-trace-rejected-20261202.md).


**Earlier JP bootstrap-follow capture (2026-12-01):** the v6 target trace reached its 8,192-row cap in BIOS code at `$FCC2`, after passing `$4046`. Its 2,081 windows within `$4000-$40E3` match authentic JP Track 02 bytes and MPR2 mapping; the verifiers passed three loops. The 65,536-row bootstrap stream also reached its cap. Neither `$E209` nor `$E11D` was observed. The wrapper rejected the run at its launch gate before checking scripted-input consumption. This proves a longer source-matched bootstrap prefix, not loader completion or gameplay. See the [v6 capture report](../source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md).

**Handoff-oriented run 7 (2026-12-02):** this remains the latest accepted
handoff-oriented trace, with all 11 inputs verified at System Card polls; it
observed no game-owned poll, `$E209`/`$E11D`, or CD IRQ. The later run 2 passed
operand/source joins but its full capture was rejected, emitting 10 of 11
inputs without game handoff.

See the [run 7 report](../source-lock/theron-disassembly/theron-jp-bounded-return-follow-run7-20261202.md),
[run 2 report](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md),
and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

**Capture tooling update (2026-12-02):** the wrapper exposes the bounded `$E206 → $EC05` trace and verifies an authentic raw-BIN/ISO projection pair before using raw bytes for source joins. Run 7 passed the earlier 1,311-row v1 `branch-successor` join and verified 11/11 System Card input reads. The later callback extension passed 1,314 source-joined branch rows, including `$E166 → $E168`, `$E16B → $E16D`, and `$E166 → $E176`; its scoped validators pass after correcting a stale copied decision verifier. The full wrapper has not been rerun. All 11 scripted inputs reached System Card polls and zero reached a non-System-Card poll; `$E209`/`$E11D` and a game-owned poll remain absent. See [capture readiness](../theron/THERON_CAPTURE_READINESS.md), the [run 7 report](../source-lock/theron-disassembly/theron-jp-bounded-return-follow-run7-20261202.md), [Theron TODO](../../TODO-theron.md#2026-12-02--trace-the-jp-system-card-game-handoff-after-run-7), and [branch-successor trace contract](../source-lock/theron-syscard-branch-successor-trace-tool-20261202.md).

**Initial JP first-person state-only input traces, r4/r5 (2026-12-02):** bounded replays
passed exact input-consumption checks and exercised map-reader contexts from
an emulator-created save. Reader-context traces capped at 4,096 rows and
neither observed a movement-command or movement-state write. The inspector
rejects the save's zero preview dimensions. This does not establish movement,
active-map selection, or rendering. See the [trace report](../source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md).

The three-loop expanded-context follow-up additionally joins `$50E7/$50E9`
register outputs to 682 of 902 nearby map-array reads per run. It identifies
a repeated candidate array-address output, while active-map, party-pose, and
render semantics remain unproven. See the [expanded trace report](../source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md#expanded-reader-context-follow-up-three-loops).

Three follow-up state replays with per-PC quotas each retained more than 1,000
rows at all six reader/store PCs without truncation. All three repeated 238
exact candidate A:X-to-array-read matches among 314 nearby pairs during frames
175–301. They do not bind the active map or party pose and provide no movement
or render semantics. See the [per-PC quota report](../source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md#per-pc-context-quota-follow-up-r11r13).

The `$4FA7` callee is now disassembled from authentic state-mapped HuC ROMSpace
with MPR2=`$68`. Its exact 11-byte entry appears at seven locations in the
authentic JP Track 02 user-data projection. The mapping establishes the code
bytes in this state, but repeated source candidates do not identify a unique
load path or gameplay semantics. See the [callee report](../source-lock/theron-disassembly/theron-jp-state-mapped-4fa7-callee-20261202.md).

Three caller-filtered loops bind the source-matched `$50EC → $44E7` call to
MPR3=`$74` and a subsequent map-array read. The bank contains all four maps,
so this does not select an active map or identify the party pose. See the
[`$44E7` report](../source-lock/theron-disassembly/theron-jp-state-mapped-44e7-mpr3-helper-20261202.md).

The latest r17–r19 trace separates the immediate Map 0 path from 64 Map 3
reads per loop at `$AE66`. Its 64-byte entry prefix maps uniquely to the
authentic JP Track 02 projection; its complete 160-byte state window does
not. The repeated `$6DFD/$6DFF` reads lie within the Map 3 source array. This
does not identify the active map, party pose, or rendered tile. See the
[`$AE66` Map 3 report](../source-lock/theron-disassembly/theron-jp-state-mapped-ae66-map3-read-20261202.md)
and [combined trace report](../source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md#caller-filtered-mpr3-helper-follow-up-r17r19).

**Map-reader scratch observer (r20, 2026-12-02):** the source-anchored PCE
Fast observer passed a full TRV2 build. A fresh state-only replay passed both
scripted input events and joined 90 `$AEC0-$AEC2` reads to their latest
preceding writes; 623 reads map to candidate Map 0 and 30 to Map 3. Three
analyzer invocations produced identical output. The full package was rejected
because no indexed `$40E1` dispatch occurred. Stack
return candidates `$0D08/$0D0A` remain unverified, and active map, pose, and
consumer semantics are still open. See the [r20 caller/scratch report](../source-lock/theron-disassembly/theron-jp-map-reader-caller-scratch-observer-20261202.md#fresh-state-only-capture-r20-full-package-rejected).

**Skill-rank and cold-input update (2026-12-01):** authentic US and JP Track 02 disassembly identifies static evaluator candidates that combine persistent and temporary XP and repeatedly halve the total against 500. A three-loop static alias audit disassembled the JP candidate-relative `$5B62`, `$5B8D` and `$CF7B` windows across all seven dungeon copies; their projections vary by copy, as do the US projections. These raw offsets do not bind runtime MPR/source pages or prove helper semantics. The bounded instruction/MPR trace tool builds on TRV2. Three 2026-12-03 JP save-state autoload loops observed active mapped Theron/Stage-2 selector execution and controller polls, but none reached a complete rank window; the loaded runtime is not bound to a same-run Track 02 source occurrence. The next state-only diagnostic is to operate the in-game status/skill display and capture evaluator calls, helper returns and the rank consumer. The separate US cold retries delivered RUN and Button I to System Card polls without reaching `$E11D` or a game-owned poll; a scripted replay failed Button I guest-read verification. Runtime bank mapping, helper return semantics and the rank consumer remain unresolved. See the [JP state-autoload capture](../source-lock/theron-disassembly/theron-jp-skill-rank-autoload-state-capture-run1-20261203.md). See the [static candidate report](../source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md), [trace-tool contract](../source-lock/theron-disassembly/theron-skill-rank-runtime-trace-tool-20261201.md), and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

**Earlier JP cold-capture update (2026-12-01):** an authentic cold run enabled the exact-LBA 3674 filter but was rejected without the `$E11D` handoff, an LBA 3674 read, CD IRQ, or authenticated CD-to-RAM receipt. System Card trace checks passed, while the scripted input remained unjoined to game-owned polling. The changing publisher/landscape screenshots are not source-bound gameplay evidence. See the [cold active-map capture report](../source-lock/theron-disassembly/theron-jp-active-map-cold-capture-20261201.md).

A separate cold JP PCE Fast visual run reached the first-person dungeon HUD after the initial Run/Button I holds and twenty Button I taps. Its input trace capped at frame 2752, the rank trace contains no candidate window, and no save state was produced. This is a visual route checkpoint only; it does not bind source ownership or rank semantics. See the [visual checkpoint report](../source-lock/theron-disassembly/theron-jp-first-person-visual-checkpoint-20261201.md).

**System Card exchange correction (2026-12-01):** the capped status trace has recurring `$90` phases separated by `$C8`/`$D0`, not a continuous `$90` stall. The authentic BIOS listing shows `$D0` reading through `$224C,X` and writing that byte to `$1801`. A cold authentic capture passed the source-verified `boot-exchange` checks with 122 paired accesses after the trace hook was corrected to use instruction-local X. RUN reached BIOS poll `$E4C5`, then execution entered `$E176`/`$CC17` status polling without `$E11D`, CD IRQ, or game-owned polling. Command meaning and game handoff remain unestablished. See the [source-locked exchange analysis](../source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md).

**System Card decision boundary (2026-12-01):** schema v3 completed without
truncation at 3,893 rows across 16 PCs. A separate v6 bootstrap-follow run
recorded 3,955 decision rows and 2,081 source-matched target windows through
`$40E3`; the later v2 return-follow capture joined `$EC05 → $2CCA → $2CD1 →
$4000` to a same-run bootstrap receipt. None observed `$E209` or `$E11D`, and
the return-follow package failed the frame-2,880 guest-input gate. Lazy N/Z
flags mean logged P does not prove BNE outcomes at `$E1C4/$E1EA`. At the time
of this December 1 capture, the opt-in bounded sidecar had not yet been run;
run 4 later exercised the all-PC sidecar but its capped decision stream did
not pass the source join. Run 5 exercised the narrow decision scope and passed
the decision/successor join, but did not reach the BIOS handoff. The `$1801=$04` response and handoff
remain unresolved.
See the [decision/return-follow report](../source-lock/theron-disassembly/theron-jp-syscard-decision-v3-cold-capture-20261201.md),
[v6 report](../source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md),
[exchange analysis](../source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md)
and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

**Earlier JP input-replay result (2026-12-01):** the v4 authentic cold replay scheduled 22 events using a clean upstream Mednafen 1.32.1 PCE Fast build. Its bounded checks passed, but the launch verifier found no `$E11D`; the guest-input verifier found no controller-port read exposing the frame-2,880 mask before the next event. Later `$44C1/$44D2` reads expose mask `0001` but do not fill that missing read or establish a downstream consumer. The separate v6 capture also lacks `$E11D` and stopped before the input-consumption gate. See the [v4 replay report](../source-lock/theron-disassembly/theron-jp-boot-exchange-input-replay-20261201.md) and [v6 capture report](../source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md).

**US cold-input follow-up (latest):** two authentic US retries delivered
RUN and Button I to System Card BIOS polls, including four-second host holds,
but neither reached `$E11D`, a game-owned poll, or a skill-rank candidate.
The longer hold did not change the route. A scripted replay applied all four
scheduled inputs but failed to prove that the Button I mask was read before
the next event. Treat these as blocked cold-start traces, not gameplay
captures; investigate the callback/service return before another rank trace.

**Latest pointer-path update (2026-11-01):** an authentic JP state-only trace
enters `$D515`, reads `$FF` at the indexed comparison, and branches around the
`$D530` call to `$D588`. The single controller event is observed at `$44D2`;
the trace has no mouse-coordinate receipt or cold CD-to-RAM provenance. It
does not identify pointer records, hitboxes, or Button-I click semantics. See
the [branch-boundary report](../source-lock/theron-disassembly/theron-jp-d515-alternate-branch-boundary-20261101.md).

**Startup update (2026-08-08):** authenticated US Track 02 media proves the
bounded original startup transport. It is media evidence, not proof of
Firestaff's semantic runtime.

**Historical native and reference boundary (2026-12-02; gate reviewed
2026-12-04):** a prior native JP fresh-start run reached a loaded-dungeon
state, but its `FIRST_FLOOR_FALLBACK` pose does not satisfy the current
source-bound runtime-entry gate. The retail start coordinate and heading
remain unbound. Authentic US Track 02 plus matching Ak-Tu-Ba-complete BRAM reaches dungeon 2 through native
Continue, with bounded movement and item transactions. These verify bounded
native routes, not paired retail parity or complete gameplay. Dynamic viewport
source, later progression, combat, audio and full save parity remain open. Direct
launch bypasses Firestaff's Run menu and System Card. The latest JP emulator
reference return-follow maps `$EC05 → $2CCA → $2CD1 → $4000`; its narrow
decision/successor join passes, and all 11 scripted inputs were read by System
Card polls. No game-owned poll, `$E209`/`$E11D` handoff, or CD IRQ occurred, so
the result proves BIOS input consumption only. See the [run 7 report](../source-lock/theron-disassembly/theron-jp-bounded-return-follow-run7-20261202.md).
A separate US save-state
mouse replay proves guest reads and candidate command consumption only; it
has no runtime CD provenance and establishes no semantic action or movement.
Three same-state PCE Fast UP runs and neutral controls also show a repeatable
shared event order from `$44C1` poll (2342) through `$D334` read `$00` (3000),
`$D349` write `$10` (3001), and later `$D334` read `$10` (3023). No such
consumer/writer path appears in controls. This does not establish causality,
identify the byte's semantics, or prove movement. See the
[source-locked comparison](../source-lock/theron-disassembly/theron-jp-pcefast-input-state-compare-20261031.md).
The authentic Dec. 3 UP run applied and read back all 24 scripted inputs. The
corrected D334 observer matched the exact JP reader bytes and immediate
post-BNE fetch. Same-run sidecars join a `$D349` write of `$10` to
`$1F0912`, the later `$D334` read of `$10`, lazy `HuCPU.ZNFlags=0`, and the
`$D339` fall-through. This confirms the observed compare route, not a gameplay
effect or UP causality. The older status-aware 8,192-row run ended at `$5145`
with `status=row_limit` before `$D334`; three comparisons of an earlier
2,048-row run matched rows to seven identical JP Track 02 copies. The new
capture still does not identify which source copy was loaded. Its full wrapper
was rejected without BIOS `$E11D`, CD IRQ, or a complete CD-to-game handoff;
`$2912` semantics and native parity remain unproven. See the [D334 capture
report](../source-lock/theron-disassembly/theron-jp-d334-cold-up-run2-20261203.md),
[D334 observer
contract](../source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md),
[run 4 report](../source-lock/theron-disassembly/theron-jp-d349-up-cold-run4-20261202.md),
[consumer-read report](../source-lock/theron-disassembly/theron-jp-d349-input-consumer-read-20261202.md),
[D349 tool contract](../source-lock/theron-disassembly/theron-jp-d349-follow-trace-tool-20261202.md),
[UP run 2 report](../source-lock/theron-disassembly/theron-jp-d349-up-cold-run2-20261202.md)
and [neutral control](../source-lock/theron-disassembly/theron-jp-d349-neutral-cold-run1-20261202.md).
The authentic V2 cold UP capture now follows `$D339` through `$D341`, verifies
the not-taken carry route, the `$D343` jump, and `$D3BC`'s call to `$D4EC`.
The full wrapper remains rejected without BIOS `$E11D` and a complete handoff;
loaded-source identity, gameplay meaning, and native parity remain unproven.
See the [run 3 report](../source-lock/theron-disassembly/theron-jp-d334-cold-up-run3-20261203.md)
and [updated observer contract](../source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md).

Authentic cold UP run 8 continues the source-checked route through `$D515` and joins the taken `$D52C BNE $D534`, `$D534 STA $C8` fetch with A=`$FF`, the direct BaseRAM receipt at physical `$1F00C8`, and expected `$D536` successor in shared events 1424716–1424719. The V5 terminal is `d4ec_descriptor_d534_store_dispatched route=bcc_direct`. All 24 scheduled inputs were read by following controller polls, which does not establish input causality. BIOS `$E11D`, CD IRQ, complete dynamic CD-to-RAM receipts (256 authenticated receipts were available), and an accepted transition remain absent. No unique loaded source copy, gameplay meaning, or native parity follows. A source audit found that the consumer sidecar missed direct zero-page reads. A later audit found SET `$F4` directly reads `HU_Page1[HU_X]`; the capture-only observer and fixture now cover it. Run 12 hit the 1,048,576-read ceiling before its retained `$D534` writes. Authentic run 13 ended its broad consumer stream before the writes. Run 14 used the SET `$F4` hook in a 600-second authentic capture; the exact-range sidecar retained only the initial `$1F00C8` read, did not truncate, and recorded no later read through the final `$D534` write at event 4,539,519. The broad consumer stream separately truncated at offset `$0241`. This is bounded evidence for this route and capture only. See the [run 14 report](../source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run14-20261203.md), [run 13 report](../source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run13-20261203.md), and [run 12 report](../source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run12-20261203.md). See the [direct-page observer note](../source-lock/theron-pce-fast-direct-page-consumer-read-20261203.md), [run 8 report](../source-lock/theron-disassembly/theron-jp-d334-cold-up-run8-20261203.md), [V5 observer contract](../source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md), and [D4EC disassembly](../source-lock/theron-disassembly/theron-jp-d4ec-cold-callee-disassembly-20261203.md).

Three UP and three DOWN-control replays from one generated state produced a
repeatable difference: all scheduled polls were seen at `$44C1`, but only the
UP runs took the D334 V5 route through `$D534` and wrote `$C8`. The state is
not accepted by Firestaff, and the broader consumer stream truncated. This
does not establish input causality, field semantics, visible movement, a cold
source handoff, or native parity. See the [December 4 state-only report](../source-lock/theron-disassembly/theron-jp-d334-c8-direction-state-only-20261204.md).

Static disassembly of the authentic JP `TQJP02.bin` now confirms the
`$D4EC-$D615` callee span at all seven byte-identical Track 02 locations. The
entry loads `$290D`, then branches through `$D4FE` or `$D515` based on `$290D`
and `$DB`; a later helper reaches `$D60F`, clears `$2912`, and calls `$D2F9`.
Run 4 has observed the BCC route to `$D515`, but the `$D4FE` route and the
`$D4F5/$D4F7` `$DB`-dependent route remain static-only. The seven copies remain
indistinguishable without exact LBA-to-RAM loader provenance. Follow-up trace
work should continue at `$D515` with filtered physical RAM activity. See the
[D4EC disassembly report](../source-lock/theron-disassembly/theron-jp-d4ec-cold-callee-disassembly-20261203.md)
and [current Theron TODO](../../TODO-theron.md#2026-12-03--join-the-d534-store-to-baseram-run-8).

The follow-up UP/neutral trace reproduces the latch order, but the F5 save
faces a wall: UP, neutral, and DOWN reference screenshots retain the same
front wall, with no `$C1FC` TII or `$2040/$2041` position write observed by the
bounded movement hooks. It does not prove movement or renderer parity; see the
[blocked-wall probe](../source-lock/theron-disassembly/theron-jp-up-input-latch-blocked-wall-probe-20261031.md).
In a later matched three-run state-only comparison, Button II+UP guest reads
are followed by repeatable TII transfers to candidate `$2040/$2041` bytes;
Button II-only controls retain their previous values. This is input-conditioned
state transfer, not yet mapped movement: active-map identity, field semantics,
collision outcome and rendered response remain open. The same `$C1FC` TII is
also associated in the source-locked analysis with copying teleporter
destination coordinates. A follow-up three-run trace records the identical
128-instruction path into `$C1FC`, including a `$C1D6` call/return and
conditional fall-through. The code history does not source-bind the tested
fields, establish gameplay purpose, or identify the active-map object, so it
still cannot distinguish player movement from teleporter resolution. See the
[comparison bundle](../../parity-evidence/verification/theron_v1_jp_state_movement_input_compare_20261031/README.md)
and [control-flow capture](../source-lock/theron-disassembly/theron-pce-fast-tii-control-flow-20261031.md).
An isolated JP PCE Fast state-only run also verified the corrected input gate:
the scripted guest read at `$44C1` (`raw=0010`, event 58758) precedes the first
of 4,096 bounded VRAM commit rows (event 58761). The capture reports
`transition=missing`; this checks instrumentation and event ordering only. It
does not establish causality, VRAM meaning, a visible response, a cold media
handoff, or Firestaff parity. See the [source-locked trace report](../source-lock/theron-disassembly/theron-jp-pce-fast-input-gated-vram-trace-20261031.md).
An earlier authenticated JP state-only control replay consumed five scripted
controller events but recorded no `$B0E5` spawn entry, spawn-register sample,
RNG sample, or dungeon transition. This is evidence about that bounded
state-only route only; it establishes neither movement nor runtime spawning.
See the [spawn-consumer capture report](../source-lock/theron-disassembly/theron-runtime-spawn-capture.md).
A static disassembly comparison maps the unique 256-byte `$50D2` reader
window from the authentic JP state to one raw Track 02 offset. A bounded trace
observes reads from a candidate four-list structure at the end of the
unclassified `thing_list` region, but its role, active-map relationship and
tile consumer remain unproven. Three later state-only captures observe reads
from Map 0 and Map 3 whose values match authenticated Track 02. Static
source-matched windows decode the observed PCs `$50FE`, `$4FFC`, and `$4FD4`
as `LDA ($14),Y`, and `$AE66` as `ADC $6DF6,X`. The earlier state-only
captures did not preserve contemporaneous registers or fetched opcode bytes.
The compiled v4 hook now records opcode/register context, page-1 operands and
MPRs in accepted state-only captures. A separate audit found that the original
target-write allowlist omitted `$0E8B14`, so its zero-row result cannot rule out
a write. An isolated instrumenter now includes that address, but no cold loader
capture has used it yet. See the [writer-trace audit](../source-lock/theron-disassembly/theron-jp-map-byte-writer-trace-audit-20261101.md). The instructions do not
identify the active map or establish a renderer join. See
the [candidate reader report](../source-lock/theron-disassembly/theron-jp-akutuba-map-index-reader-20261101.md)
and [map-array capture report](../source-lock/theron-disassembly/theron-jp-state-only-map-array-read-capture-20261101.md).
The latest matched JP state-only pair verified a guest read of `up@61:120` at
`$44C1`, then retained 256 identical, authentic-source-matched data reads in
both the UP and neutral runs. These addresses precede the map arrays, no
movement-command write was observed, and the field semantics remain unknown.
The captures report `transition=missing`; they do not establish movement,
active-map selection, visible output or parity. See the
[matched trace report](../source-lock/theron-disassembly/theron-jp-state-only-up-control-data-read-20261101.md).
The `map_array_read` hook was exercised in three bounded JP state-only
captures. They retained 1,677, 1,513 and 1,556 reads without reaching the
4096-row cap; source-matched bytes appeared in Map 0 and Map 3. These reads do
not identify the active map or prove a pose-to-render join. See the [capture report](../source-lock/theron-disassembly/theron-jp-state-only-map-array-read-capture-20261101.md)
and [tool note](../source-lock/theron-disassembly/theron-jp-map-array-read-trace-tool-20261101.md).
Native M11 also rejects the authentic empty JP BRAM as Continue; positive JP
progress restoration remains unverified because no authentic progressed JP
BRAM is available. A cold Japanese emulator route reaches the Akutuba dungeon
after a four-second System Card RUN hold. A separate authentic JP capture
confirms that four-second Button I holds on NEW GAME and FILE 1 advance into
the story. Its `.mc0` snapshot is an emulator state, not in-game BRAM, and does
not prove a game-owned input/CD-loader join or native parity. See
the [JP save-body boundary](../source-lock/theron-original-backup-ram-body-layout-2026-09-23.md)
and [capture-readiness record](../theron/THERON_CAPTURE_READINESS.md).

**US saved-state map update (2026-11-01):** a source comparison binds all
four authentic Akutuba arrays to `HuC.SysCardRAM` in the USA standard-PCE
state, with MPR3 selecting physical page `$74`. The same page arithmetic makes
two old collision-trace reads consistent with map-0 byte offsets, but no MPR
was retained at those reads. This does not identify the active map or prove a
live source consumer. See the [state-map report](../source-lock/theron-us-authentic-standard-pce-state-map-binding-20261101.md).
Native Debug direct launch with authentic US Track 02 enters Theron's
title/startup path without Firestaff's Run menu or a System Card. Its boot
probe stops before dungeon loading (`levelLoaded=0`); this confirms launch
selection only. See the [source-locked direct-launch note](../source-lock/theron-native-debug-direct-launch-20261031.md).
The authentic US Drator cold replay maps the captured `$C852` runtime code window to the matching 512-byte Track 02 source window at raw offset `$A3AD2`. Its same-session trace joins generated-row writes and reads at offsets 6–8 and a later ten-byte TII copy to a work buffer. Constructed strict-verifier windows at `$CBC6` and `$45C3` match four and three raw offsets respectively. A later authentic run emitted live windows: `$CBC6` matches retail candidates, but `$45C3` does not match the retail image, so the strict wrapper rejected the source report. The same run records `$C852` → `$C85E` `JSR $5039` → `$5039` dispatch; the live target bytes differ from the static candidate. The `drator-row` filter was used, but consumer and BIOS traces reached their caps. Downstream buffer semantics remain unresolved. The complete 129-dispatch
sidecar contains 102 unique instruction windows under MPR2 `$68`; three
identity-checked searches found no contiguous 8 KiB match in raw US Track 02
or Track 19. This bounded negative result does not rule out decoded,
relocated, mixed-source, or runtime-written code. A separate authentic
`$23AD` output matched 0/102 windows in a cross-capture comparison. The
reference wrapper already has an all-writer hook for physical `$0D0000–$0D1FFF`,
and the C852 reference trace now uses schema v3 with a per-run capture ID.
The wrapper receipt binds both sidecars by SHA-256 and confirms the full page
range and completeness counts. The verifier has fixture coverage only; no
authentic same-session capture has exercised the join, and the byte comparison
does not identify writer source data. See the [runtime-page source scan](../source-lock/theron-disassembly/theron-us-mpr2-68-runtime-page-source-scan-20261101.md)
and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).
A separate authentic JP state-only `$3879` trace also reached its 8,192-row cap before `$C852`; it recorded JP `$C85E` as opcode `$A6` at physical `$0D285E` and no `$5039` execution. This does not establish the US caller path. See [capture readiness](../theron/THERON_CAPTURE_READINESS.md) and the [source-map report](../source-lock/theron-disassembly/theron-us-drator-row-reader-source-map-20261101.md).

Firestaff gameplay
runs natively; emulators are reference tools only. See [Theron input
notes](../theron/theron_input.md), [capture
readiness](../theron/THERON_CAPTURE_READINESS.md), and the
[Theron TODO](../../TODO-theron.md). DMWeb's original edition/manual
references and Greatstone SCK's extraction corpus inform provenance and media
handling.

**JP Akutuba source-map analysis (2026-11-01):** the authentic JP Rev. 1
Track 02 descriptor and four raw tile arrays occupy file sector 308. The
identity-gated planner can dump the four arrays as raw grids and report
descriptor values, but deliberately does not assign meaning to the two
unknown fields or tile values, choose the runtime map, or infer renderer
behavior. An offline scan also found the complete descriptor-and-map source
span in an authentic JP `.mc0` state at inflated offset `0x6633b`. The
source-locked Mednafen 1.32.1 inspector maps it to HuC CD-RAM page `$74`
(physical `$0E891D`); the saved MPRs do not select that page. Because all four
arrays are present, this does not identify the active map or its consumer. See
the [source-sector report](../source-lock/theron-disassembly/theron-jp-akutuba-map-source-sector-20261101.md)
and [capture chain](../../TODO-theron.md#2026-11-01--define-the-jp-active-map-capture-acceptance-chain). The exact-LBA 3674 filter is implemented for CD data-port and FIFO-origin RAM receipts, but no accepted authentic capture has used it to establish the required media-byte-authenticated pose-consumer join.

The PCE Fast capture wrapper now accepts
`THERON_CAPTURE_PCE_FAST_EXACT_SOURCE_LBA=3674` to reduce the CD data-port and
FIFO-origin RAM receipt sidecars before their quotas. FIFO provenance remains
tracked for all sectors, so intervening reads retain their source offsets. The
December 1 cold run enabled this filter but produced zero matching data-port
rows; no accepted authentic run has joined the sector to a game-owned consumer.
The same-session active-map and pose-bound tile-consumer joins remain open. See the
[capture-tool note](../source-lock/theron-jp-akutuba-exact-lba-capture-tool-20261101.md).

The black presented capture mentioned in older dated reports is historical;
it is superseded by the current nonblack snapshot observation above. Neither
result establishes visual parity.

Theron's Quest is the PC Engine CD / TurboGrafx-CD "light" spin-off of Dungeon
Master. Unlike DM1, CSB, and DM2, **there is no reconstructed reference
source code** for Theron's Quest — all behavior is derived from disc
provenance: raw Track 02 BIN/ISO bytes and System Card ROM behavior.
Firestaff's Theron modules are therefore written as
**bounded provenance receipts**: each module proves a narrow, byte-verified
fact (a record span, a descriptor table, a checksum) and explicitly refuses
to infer semantics beyond what the evidence supports ("fail-closed").

Confirmed disc identities:

| Release | Track 02 BIN MD5 | Track 02 ISO MD5 |
|---|---|---|
| JP (1992-09-18, Hudson Soft) | `b7afb338ad31be1025b53f9aff12d73a` | `397039af02d50d15c70b74088eb8a1cb` (Rev 1) |
| US (1993, Hudson Soft USA) | `f23601102138f87c33025877767ebf76` | `ceb02343868f80cec899e9b239aff2da` |

**US CloneCD package (2026-08-25):** the supplied ZIP is consumed without
extraction. Its `.ccd` declares Track 02 as an `.img` byte slice with MD5
`168bd6a63784e91885df8c47be62ab5a`. This raw layout omits the 225-sector
pregap present in the CUE/BIN representation, so it has a separate
source-verified offset map. Native CLI and start-menu startup reach the title
and the scripted Soul Room route (`theron-startup-2`); this does not establish
US gameplay, save, audio, or presentation parity.

Provenance gate: `docs/source-lock/tqr_v1_phase0_provenance_gate_H2339.md`.

Platform: PC Engine / TurboGrafx-CD, HuC6280 CPU @ 7.16 MHz (65C02
derivative), 256x224 (NTSC) / 320x224 resolution, 512-color palette with
16-color per-sprite tiles, data on CD-ROM Track 02.

---

## 1. Module Registry

Firestaff implements Theron across public interfaces, native runtime modules,
real-media readers and isolated evidence tooling. At this review, the tree has
175 Theron-named public headers and 184 Theron-named C source files. The
implementation is distributed across `include/theron_*.h`, `src/theron/` and
the boot-profile layer in `src/tqr/`; it is not concentrated in a single
source file. Capture and emulator-instrumentation tools support research and
verification only. Firestaff's production runtime remains native C/SDL and
does not launch or depend on an emulator or System Card.

```
include/theron_*.h              — 175 public headers at 2026-12-01
src/theron/theron_*.c           — 184 native implementation files at 2026-12-01
src/tqr/                        — boot-profile implementation
```

Representative module families:

| Category | Representative headers or responsibilities |
|---|---|---|
| **Boot and platform input** | IPL/System Card handoff, native startup routes, keyboard/gamepad input and mouse-panel input |
| **Authentic media and source readers** | Regional Track 02/19 identities, raw-sector and ISO projection readers, roster and text data |
| **Dungeon runtime** | Level framing, dungeon maps, object tables, world state, movement and bounded transitions |
| **Champions and saves** | Champion records, regional Backup RAM admission, between-dungeon Continue and skill-experience fields |
| **Presentation and audio** | Native viewport/HUD contracts, screenshot admission, palette/VRAM evidence and CD-audio availability |
| **Reverse engineering and capture** | HuC6280 disassembly, emulator instrumentation, trace parsing and source/runtime provenance gates; these are research tools, not runtime dependencies |

The naming convention `theron_v1_*` marks source-locked/provenance-bound
modules tied to real disc bytes and runtime contracts; `theron_v22_*` /
`theron_v2_*` identify presentation and enhancement modules. Neither naming
family by itself implies complete retail parity; use the current capture-
readiness and platform-status summaries for verified scope.

The Track 02 dungeon loader retains each authenticated little-endian text
word in live world state alongside the transient load receipt. This is a
lossless source handoff only: the public world-text table remains empty until
the original HuC6280 control-code consumer and its VDC destination are joined
by disassembly or runtime capture.

The same admission rule now applies to the VDC producer sidecar: the live
transition receipt publishes `vdc_io_writes` and rejects a capture with no
actual VDC write rows. This closes a provenance gap, but it does not identify
which writes belong to text, BAT, square, HUD, object or gameplay consumers.

**Fresh local replay (2026-08-13):** with the authenticated US Track 02 and
System Card 3.0, the external-disk Mednafen replay produced 161 raw sectors,
51 SCSI reads, 25 CD IRQ callbacks, 47 byte-exact FIFO-to-RAM receipts and
65,536 VDC-I/O writes. The strict origin verifier passes all 47 receipts, but
the same session has no game-owned FIFO-to-RAM receipt, spawn-consumer read or
RNG window. This is transport provenance only; the raw capture remains local
and is not a GitHub wiki artifact.

**Split-CUE normalization witness (2026-08-13):** a private CUE using the
authenticated concatenated ISO (`TQUS19.iso + TQUS02End.iso`, MD5
`ceb02343868f80cec899e9b239aff2da`) reached same-session game-owned
transport cleanly. It produced 161 raw sectors, 32 `$E009` dispatches and a
parser-approved 65,536-row main-RAM sidecar. The `$2600-$27FF` window still
contains only 512 zero-valued `$CB22` initialization reads, with no runtime or
`$C3A0-$C429` readers; the 256-row spawn sidecar has no valid `$B0E5` entry or
source-owned target publication. This is a stronger transport witness, not a
level/object or gameplay consumer; raw sidecars remain external-only.

**Cold-start capture boundary (2026-08-13):** a separate instrumented replay
read 256 raw 2352-byte sectors from LBA 3234, but remained in the BIOS/CD
reader. It produced no game-owned `$E009` dispatch, no CD/FIFO-to-RAM origin
receipt and no RNG window. Its 512 reads in `$2600-$27FF` were zero-valued
`$CB22` initialization reads, and its spawn sidecar stayed in `$20EC-$20EE`.
This is a reproducible negative witness: it must not be combined with another
session or used to unlock level, object, creature, combat, T700 or T900
semantics. The raw sidecars and instrumented emulator remain on the external
disk; only their hashes and conclusion are documented here.

The full Theron CTest selection is now green on an external temporary volume:
253 selected tests pass, including the three capture-gated tests when supplied
with the local authenticated VRAM/VCE, Main-RAM, and CD-state fixtures. Six
tests remain expected skips when those local fixtures are absent. This closes
the test-environment blocker, not the semantic one: no game-owned dungeon
handoff, runtime spawn consumer, or RNG window is admitted yet. Authenticated
US/JP raw BINs and complete ISO projections now admit the same source spawn
records. In each region, the first five pointer records resolve through their
source-relative offsets to the five regular-spawn zone records in order; the
last three pointers have zero offsets. This static link does not establish
runtime pointer selection, category behavior, or creature spawning. Details
are in the [projection source lock](../source-lock/theron-track02-spawn-record-iso-projection-20261101.md).

---

## 2. PC Engine CD Layout

Theron's Quest's disc has **no ISO-9660 filesystem** on the data track that
the game itself reads at runtime — the boot chain is a record-based System
Card access pattern, not a mounted filesystem walk. Some supplied files are
MODE1/2048 ISO projections used by external tools; they are not the PC Engine
runtime disc layout. Firestaff admits them only through separate full-image
hash checks. The authenticated US and JP projections preserve the spawn
pointer and zone records at pregap-normalized offsets, and those records are
checked against their regional raw BINs. See the
[spawn-record projection source lock](../source-lock/theron-track02-spawn-record-iso-projection-20261101.md).

### Boot chain (from `theron_v1_track02.h`, `theron_v1_stage2_runtime_handoff.h`, `theron_v1_stage3_irq2_dispatch.h`)

1. **IPL block** — Track 02's second logical sector is the standard PC
   Engine IPL info block. On both known raw variants it selects:
   - `THERON_TRACK02_IPL_RECORD = 0x0003a3`
   - Load/entry address `THERON_TRACK02_IPL_LOAD_ADDRESS = 0x4000`
   - 3 sectors (JP) or 4 sectors (US) for the initial executable
2. **First System-Card CD_READ** — the IPL executable's verified CD_READ
   call is at CPU address `0x40cd` (System Card entry `0xe009`), destination
   local RAM `0x3000` (`THERON_TRACK02_IPL_CD_READ_LOCAL_DESTINATION`).
3. **CD_EXEC into stage two** — `THERON_TRACK02_IPL_CD_EXEC_CPU_ADDRESS =
   0x40a4` (System Card entry `0xe00f`) issues `CD_EXEC` on
   **record `0x0003e7`** (`THERON_TRACK02_IPL_STAGE2_RECORD`), 17 sectors
   (`THERON_TRACK02_IPL_STAGE2_SECTOR_COUNT`), loaded and entered at
   `$4000`.
4. **Stage-two CD_READ** — the stage-two body issues a literal one-sector
   `CD_READ` at CPU address `0x4090` into local RAM **`$3800`**
   (`THERON_TRACK02_IPL_STAGE2_CD_READ_LOCAL_DESTINATION`). The record it
   reads is **dynamic** in the executable but has been pinned by authenticated
   CD/CPU evidence to:
   - JP: `THERON_TRACK02_IPL_STAGE2_CD_READ_RECORD_JP = 0x0004df`
   - US: `THERON_TRACK02_IPL_STAGE2_CD_READ_RECORD_US = 0x0004e0`
5. **BRK $ff payload dispatch** — the 2048-byte (`0x800`) payload transferred
   to `$3800` begins with the HuC6280 opcode `BRK $ff`; the immediate `$ff`
   is an IRQ2 dispatch selector, and the CPU continuation resumes at
   `$3802` (`theron_v1_stage3_irq2_dispatch.h`). This is transport-only
   provenance — it does not classify what follows as code vs. data.
6. **218-entry manifest** — following the BRK dispatch prefix, the payload's
   first `0x520` bytes (`THERON_TRACK02_IPL_STAGE2_DYNAMIC_MANIFEST_BYTES`)
   decode as a 4-byte prefix (`prefix_word0`, `prefix_word1`) plus
   **218 six-byte big-endian descriptors**
   (`THERON_TRACK02_IPL_STAGE2_DYNAMIC_MANIFEST_ENTRY_COUNT = 218`, entry
   size `THERON_TRACK02_IPL_STAGE2_DYNAMIC_MANIFEST_ENTRY_BYTES = 6`). Each
   descriptor is a `{word0, word1, word2}` triple
   (`Theron_V1Stage3ManifestWordTriple`). The descriptor words are
   deliberately treated as **opaque**: `theron_v1_stage3_manifest_evidence.h`
   establishes no asset/object/level/palette/CD-command semantics for them,
   only span, hash, and monotonicity bookkeeping
   (`zero_word2_count`, `nonmonotonic_word2_transitions`, `descriptor_hash`).
7. **System Card IRQ2 entry gate** — `theron_v1_system_card_irq2_entry_gate.h`
   documents System Card 3.0's real IRQ2 handler branch (set vs. clear F5
   bit 0 after CD_READ) without inferring which branch is live at any given
   moment (`selected_branch_unobserved`).

### Frame anchors

- INDEX 01 raw sector: JP `224` (`THERON_TRACK02_IPL_JP_INDEX01_RAW_SECTOR`),
  US `225` (`THERON_TRACK02_IPL_US_INDEX01_RAW_SECTOR`) — all IPL-family
  record numbers are relative to this.
- Raw sector size: `THERON_TRACK02_RAW_SECTOR_BYTES = 2352`.
- MODE1 user-data offset within a raw sector: `THERON_TRACK02_RAW_USER_DATA_OFFSET
  = 0x10`, length `THERON_TRACK02_RAW_USER_DATA_BYTES = 2048`.
- `theron_v1_track02_boot_record_topology.h` re-anchors every named span
  (IPL executable, IPL preload, stage-two executable, stage-three manifest,
  descriptor corpus) into one file-relative frame and joins them into a
  4096-slot membership bitmap (`THERON_V1_BOOT_TOPOLOGY_SLOT_CAPACITY`), fail
  -closed against unbounded spans.
- IPL preload table names record `0x3e3`, 2-sector read
  (`THERON_V1_BOOT_TOPOLOGY_IPL_PRELOAD_RECORD`).

### CD-DA (Track 01)

- `THERON_TRACK01_CDDA_SECTOR_BYTES = 2352`, 44.1 kHz, 2 channels
  (`theron_v1_track02.h`), queued up to `THERON_TRACK01_CDDA_MAX_QUEUED_SECTORS = 16`
  sectors — narration/music track, separate from the Track 02 data stream.

---

## 3. Track 02 Data Format

### IPL loader trace

`theron_v1_raw_loader_trace.h` and `theron_v1_stage2_runtime_handoff.h`
capture the full chain above as structured receipts (`Theron_V1RawLoaderTraceReceipt`,
stage-two handoff receipt) bound to authenticated CD/CPU register evidence
against the original CUEs — never a synthetic or generated trace.

### Dungeon descriptors (`theron_v1_track02_dungeon_descriptor.h`)

Theron-specific format — **not** standard DM1 `DUNGEON.DAT`. Source: US
Track 02 BIN, pointer table at UD `0x274018`, descriptor headers at UD
`0x274058`–`0x274170`.

```c
typedef struct {                       /* pointer record */
    uint16_t sprite_offset;
    uint16_t constant_278a;
    uint16_t desc_offset;
    uint16_t field3;
} Theron_DungeonPointerRecord;

typedef struct {                       /* 16-byte header, FF terminator */
    uint16_t field0;
    uint16_t field1;
    uint8_t  field2, field3, field4, field5;
    int      has_descriptor;
} Theron_DungeonDescriptor;
```

`THERON_TRACK02_DUNGEON_DESCRIPTOR_COUNT = 7` — one per dungeon.

### Level descriptor table (`theron_v1_level_descriptor.h`)

Table at UD `0x619900`: `THERON_LEVEL_DESCRIPTOR_COUNT = 53` records of 6
bytes each, describing tile graphics blocks:

```c
typedef struct {
    uint8_t  flags;
    uint8_t  sector_count;
    uint16_t data_size;
    uint8_t  reserved;
    uint8_t  cumulative_sector_offset;
} Theron_LevelDescriptor;
```

`sector_count = ceil(data_size / 2048)`; `cumulative_sector_offset` indexes
into the 7 level data blocks at UD ranges `0x09F000`..`0x21F000`
(`theron_v1_track02_level_data_blocks.h`).

### Object tables (multi-level, per-dungeon)

`theron_v1_track02_thing_data.h` defines a 16-category item/thing type
system, each with a fixed per-entry byte size:

| Category | Value | Bytes/entry |
|---|---|---|
| DOOR | 0 | 4 |
| TELEPORTER | 1 | 6 |
| TEXT | 2 | 4 |
| ACTUATOR | 3 | 8 |
| WEAPON | 4 | 16 |
| CLOTHING | 5 | 4 |
| SCROLL | 6 | 4 |
| POTION | 7 | 4 |
| CONTAINER | 8 | 4 |
| MISC | 9 | 8 |
| MISSILE | 10 | 4 |
| CREATURE | 14 | 0 (separate table) |
| CHAMPION | 15 | 8 |

`Theron_ThingData` bounds ground references (`THERON_MAX_GROUND_REFS =
2048`), per-category item counts (`THERON_MAX_ITEMS_PER_CAT = 512`), and
text data (1024 entries), loaded via `theron_v1_track02_thing_data_load()`
per dungeon index.

Doors and teleporters decode as fixed structs
(`theron_v1_track02_door.h`):

```c
typedef struct { uint16_t next_ref; uint8_t type, ornate, opens_up, button,
                  destroyable, bashable; } Theron_Door;              /* 4 bytes */
typedef struct { uint16_t next_ref; uint8_t x_dest, y_dest, rotation,
                  absolute, scope, sound, level_dest; } Theron_Teleporter; /* 6 bytes */
```

### Item names

- `theron_v1_track02_full_item_names.h` — the complete 80-entry runtime
  item name table, UD `0x099517`, null-separated ASCII, starting with
  "COMPASS" (`THERON_TRACK02_FULL_ITEM_COUNT = 80`).
- `theron_v1_track02_dm1_item_names.h`, `theron_v1_track02_item_names.h`,
  `theron_v1_track19_item_names.h` — auxiliary/legacy DM1-mapped item name
  tables.
- `theron_v1_track02_item_categories.h`, `theron_v1_track02_item_id_map.h`,
  `theron_v1_track02_item_properties.h` — category and property lookups.

### Creature data — real Track 02 records

The former DMWeb/DM1-indexed creature and generator table was removed because
it was not an authenticated Theron record and could be mistaken for runtime
semantics. The canonical path is now the real Track 02 category-4 loader:

- `theron_v1_track02_thing_data.c` decodes the source monster records from the
  supplied US/JP Track 02 bytes.
- `theron_v1_world_bind_track02_monster()` retains the raw type, count, packed
  cell position, HP words and provenance.
- `theron_v1_world_spawn_level_creatures()` materializes only matching,
  source-header-verified records into live creatures.
- `theron_v1_track02_creature_spawn.c` contains only the hash-gated US
  pointer/zone records and disassembly-bound category constants; it does not
  invent final stats or RNG results.

The original RNG consumer, dynamic generator timing, AI, combat, loot, T700
and T900 object rules remain capture-gated. A fixture or cross-game DM1 table
is not an acceptable substitute for those consumers.

### Combat messages (`theron_v1_track02_combat_messages.h`)

Source: US Track 02 BIN.

| Table | Count | UD region |
|---|---|---|
| Item condition adjectives | 7 | `0x0865D4` |
| Combat feedback (coin flip/reach/ammo) | 5 | `0x089A32` |
| System messages (WAKE UP, GAME FROZEN, resurrection, PASS) | — | `0x082E13`, `0x086E70`, `0x08BBBC` |
| File select menu ("PLAY") | — | `0x27519B` |
| Super CD-ROM² requirement string | — | `0x26C39D` |

### Thing data / sector record corpus

`theron_v1_track02_sector_record_corpus_discovery.h` selects exactly one
direct regular-file CUE + coalesced-trace pair, computes MD5 over the
supplied Track 02 image and trace, and refuses archive members, generated
traces, or interpreted record payloads. This underlies the reproducible
capture pipeline used to build all `theron_v1_track02_*` tables from real
disc dumps rather than hand-authored data.

---

## 4. Champion and Item System

### Champion slots (`theron_v1_champions.h`)

```c
#define THERON_CHAMPION_SLOT_THERON      0   /* persists across dungeons */
#define THERON_CHAMPION_SLOT_COMPANION_1 1
#define THERON_CHAMPION_SLOT_COMPANION_2 2
#define THERON_CHAMPION_SLOT_COMPANION_3 3
#define THERON_MAX_CHAMPIONS             4
#define THERON_MAX_PARTY                 4
```

Persistence rule: **Theron (slot 0)** carries stats and skills across
dungeons, while belongings and recruited heroes' abilities reset according
to the retail manual. Firestaff's authenticated US stage-entry route now
preserves the original-BRAM-verified vitals, attributes and skill-experience
pairs through the Track 02 roster rebuild; the real-media stage-2 regression
passed three TRV2 loops. Static US/JP rank-evaluator candidates combine
persistent and temporary XP and halve the total against 500. An opt-in bounded
PCE Fast instruction/MPR trace now targets both entries, but its current
isolated TRV2 PCE Fast rebuild now compiles and links, while authentic
gameplay capture remains pending; runtime helper returns, bank ownership and
rank consumption remain open. See the
[candidate report](../source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md)
and [trace-tool contract](../source-lock/theron-disassembly/theron-skill-rank-runtime-trace-tool-20261201.md).
**Companions (slots 1–3)** are chosen fresh from Soul Room
mirrors per dungeon (`THERON_PERSIST_FULL` vs `THERON_PERSIST_PARTIAL`, macro
`THERON_PERSISTENCE_FOR_SLOT`). See the
[BRAM body source lock](../source-lock/theron-original-backup-ram-body-layout-2026-09-23.md#native-cross-stage-progression-regression--2026-12-01).

`theron_v1_track02_champion_roster.h` documents the eight-record
cross-reference (`THERON_TRACK02_CHAMPION_COUNT = 8`) with numeric
record fields, skills and starting-equipment slot/item pairs. The US
Track 02 does not yet have an authenticated name/title text consumer, so
production keeps those labels empty; the complete named table is restricted
to explicit fixture/probe targets. JP startup names/titles are admitted only
through the real JP Track 02 text-cluster reader.

### Item types (`theron_v1_champions.h`)

| ID | Item |
|---|---|
| 0 | NONE |
| 1 | Potion (healing) |
| 2 | Antidote |
| 3 | Phoenix Down |
| 4 | Scroll (generic) |
| 5 | Food |
| 6 | Water |
| 7 | Key |
| 8 | Chest |
| 9 | Weapon |
| 10 | Armor |
| 11 | Shield |
| 12 | Helm |
| 13 | Boots |
| 14 | Amulet |
| 15 | Gauntlets |
| 127 | Gold (pseudo-item, tracking only) |
| 128 | QUEST_BASE (`THERON_IS_QUEST_ITEM(id)` = `id >= 128`) |
| 129 | Shield Defiant (Dungeon 1 — AKUTUBA) |
| 130 | Taza Poleyn (Dungeon 3 — FORMIC) |
| 131 | Tazahelm (Dungeon 6 — THIEF) |
| 132 | Taza Boots (Dungeon 2 — DRATOR) |
| 133 | Taza Armor (Dungeon 5 — SHADO) |
| 134 | Soulcage (Dungeon 4 — SARMON) |
| 135 | The Retaliator (Dungeon 7 — DEMON, final) |

`THERON_INVENTORY_SLOTS = 30` (same as DM1 champion inventory).

### Equipment slots

```c
#define THERON_EQUIP_SLOT_COUNT 9
THERON_ESLOT_WEAPON=0, ARMOR=1, SHIELD=2, HELM=3, BOOTS=4,
AMULET=5, GAUNTLETS=6, RING1=7, RING2=8
```

Held in `int16_t slots[THERON_EQUIP_SLOT_COUNT]` (item IDs, `-1` = empty).

### Champion classes

`THERON_CLASS_FIGHTER=0, NINJA=1, PRIEST=2, WIZARD=3` (`Theron_ChampionClass`).

### Wound bitmasks

`THERON_WOUND_HEAD = 1<<0`, `THERON_WOUND_BODY = 1<<1`.

---

## 5. Save System (SRM)

Theron's Quest has two coexisting save concepts in Firestaff, matching two
different real-world artifacts:

### Native between-dungeon save (`theron_v1_save_load.h`)

Strict restriction from the original game: **no in-dungeon saves** — only
at dungeon entrances. `saves/theron/slotN.tqsv`, 8 slots
(`THERON_SAVE_SLOT_COUNT`), magic `'TQR '` (`0x54515220`), XOR obfuscation
seed `0x5A` (distinct from CSB's CRC-based approach). 64-byte header:

| Offset | Size | Field |
|---|---|---|
| 0x00 | 4 | magic `'TQR '` |
| 0x04 | 2 | version = 1 |
| 0x06 | 2 | checksum (16-bit sum of all data words) |
| 0x08 | 1 | quest_items_collected (7-bit bitmap) |
| 0x09 | 1 | current_dungeon_id |
| 0x0A | 1 | current_dungeon_state |
| 0x0B | 1 | current_level (1..3) |
| 0x0C | 4 | dungeon_seeds[7] (4 bits × 7, packed) |
| 0x10 | 4 | dungeon_states[7] (2 bits × 7, packed) |
| 0x14 | 4 | champion_gold (32-bit party total) |
| 0x18 | 4 | playtime_seconds |
| 0x1C | 4 | timestamp (Unix epoch) |
| 0x20 | 32 | label (null-terminated) |
| 0x40 | 36 | reserved |

Followed by 4 champion blocks (`THERON_SAVE_CHAMPION_BLOCK_SIZE = 128`
bytes each, `THERON_SAVE_CHAMPION_COUNT = 4`), then a 4-byte footer
checksum.

### SRM disk-slot classifier (`theron_v1_srm_classifier.h`, `theron_v1_srm_runtime.h`)

The SRM tooling classifies historical community gzip artifacts while keeping
unknown bodies opaque. `FSTQPRG1` and `FSTQPTY1` are explicitly
Firestaff-defined fixture/interchange envelopes; production does not present
either one as an original Theron's Quest save or a Continue route.

- Files are `~/.firestaff/data/theron/save/slotN.srm`
  (override `FIRESTAFF_THERON_SRM_DIR`), 5 disk slots.
- Classifier verifies presence, gzip framing, and reports one of
  `PRESENT_AND_RECOGNIZED`, `UNRECOGNIZED` (present but not gzip — kept
  non-launchable), `MALFORMED` (gzip prefix present but truncated), or
  `ABSENT`.
- Rolling 32-bit checksum computed over the first 1 KiB (or whole file).
- **CRC32 and ISIZE validation** come from the gzip trailer itself (the
  container is real gzip; only the body layout inside is
  Firestaff-defined).
- **Export is no-replace/atomic**: `theron_v1_srm_runtime_export_path()`
  writes a gzip-wrapped `FSTQPTY1` body and "never overwrites a destination
  until compression and the complete write have succeeded."
- The fixture runtime can transactionally exercise progression/party restore
  and Track 02 identity binding. This is test infrastructure, not production
  proof of the original save-body layout.
- Receipt (`Theron_V1SrmRuntimeReceipt`) carries dungeon, level, quest_mask,
  champion_count, party_gold, and `Theron_RuntimeMediaIdentity
  track02_identity` — i.e. the save is bound to a specific verified disc
  image, not launchable against an arbitrary/unverified Track 02.
- Status codes: `OK`, `ZLIB_UNAVAILABLE`, `BAD_INPUT`, `IO_FAILED`,
  `UNSUPPORTED_BODY`, `MEDIA_UNVERIFIED` — all fail-closed.

`theron_v1_srm_opaque_admission.h` / `theron_v1_srm_opaque_runtime.h` /
`theron_v1_srm_operator_attestation.h` / `theron_v1_srm_corpus_manifest.h`
/ `theron_v1_srm_launch_discovery.h` build the surrounding discovery and
attestation pipeline for real-world `.srm` corpora, keeping any body whose
format is not yet decoded strictly non-launchable.

Separately, authentic 2 KiB PC Engine Backup RAM with `HUBM` and
`DMS-SG.001` is classified exactly. The complete `$0199`-byte data area is
preserved as three `$88`-byte slots plus the original selected-slot index at
data offset `$0198`. Each selected slot begins with the original `$86`-byte
writer body. Its first byte is the proven campaign byte. The remaining fields
are not, so this route restores no party, inventory, dungeon or full Continue
state.

---

## 6. Progression and Transitions

### Dungeon set (`theron_v1_dungeon_progression.h`)

```c
typedef enum {
    THERON_DUNGEON_1_AKUTUBA = 1,  /* Shield Defiant */
    THERON_DUNGEON_2_DRATOR  = 2,  /* Taza Boots */
    THERON_DUNGEON_3_FORMIC  = 3,  /* Taza Poleyn */
    THERON_DUNGEON_4_SARMON  = 4,  /* Soulcage */
    THERON_DUNGEON_5_SHADO   = 5,  /* Taza Armour */
    THERON_DUNGEON_6_THIEF   = 6,  /* Tazahelm */
    THERON_DUNGEON_7_DEMON   = 7,  /* Retaliator, final */
    THERON_DUNGEON_COUNT = 7,
    THERON_DUNGEON_INVALID = 0,
} Theron_DungeonID;
```

Rules:
- 7 mini-dungeons, 3–8 maps each (1 hub + 2–7 levels).
- Dungeon 1 unlocks first; completing it unlocks dungeons 2–6 together;
  dungeon 7 unlocks after the first six are complete.
- Between-dungeon saves only.
- Champion inventory resets each dungeon; Theron's stats/skills/quest
  items persist.
- Exit is gated on collecting all quest items in the current dungeon (one
  per dungeon, tracked as a bit in a 7-bit `quest_items_collected` mask —
  real names sourced from Track 02 retrieval messages, UD
  `0x27715B`–`0x277272`; creature-region names at UD `0x2741EF` map 1:1 to
  dungeons 1–7).

`Theron_DungeonMeta` (per-dungeon header, parsed per THQUEST.ASM T560
reference-behavior notes) carries `level_count`, `quest_item_count`,
`quest_item_bit`, `champion_reset`, `dungeon_seed` (deterministic RNG
seed), and `size_bytes`.

### Startup flow / stairs / forcefield (`theron_v1_startup_flow.h`)

Bounded phase model (title → stage select → Soul Room → forcefield →
dungeon), explicitly not claiming pixel/CD-DA/animation/full Track 02 menu
byte parity:

```c
THERON_STARTUP_PHASE_TITLE, STAGE_SELECT, SOUL_ROOM, READY, IN_DUNGEON
```

- `THERON_STARTUP_HERO_MIRROR_COUNT = 7` (one mirror per companion pool,
  matching the 7-dungeon set) and `THERON_STARTUP_MAX_COMPANIONS = 3`.
- Player selects a stage, resurrects up to 3 heroes from the Soul Room
  mirrors (no duplicates, party cap enforced), then enters the central
  forcefield to load the dungeon.
- Error surface is fully enumerated and fail-closed: bad/locked stage,
  bad/duplicate mirror, party full, no stage selected, not ready, mirror
  not selected, dungeon entry failure, level load failure.
- `Theron_StartupLevelLoadFn` callback hands off into
  `theron_v1_track02_dungeon_loader.h`/`theron_v1_world.h` level loading.

Level-transition structures exist in `theron_v1_dungeon_handoff.h` and
`theron_v1_world.h`, but the retail Track 02 analysis has not bound a stairs
direction or destination consumer. Source-loaded stairs are consequently
fail-closed; the legacy host `+/-1`/same-cell model is fixture-only. Door and
teleporter thing decoding is in `theron_v1_track02_door.h` (§3).

---

## 7. Palette System

`theron_v1_palette_runtime_admission.h` — a **runtime-owned provenance
receipt** for an observed VCE (Video Color Encoder) store route:

```c
typedef struct {
    int valid;
    int authenticated_palette_route_consumed;
    int runtime_surface_consumed;
    int runtime_palette_admission_allowed;
    Theron_Track02Variant track02_variant;
    char track02_md5[33];
    Theron_RuntimeMediaSurfaceKind surface_kind;
    unsigned int bitmap_route_bit;
    uint16_t bitmap_width, bitmap_height;
    size_t bitmap_first_raw_offset, bitmap_first_user_data_offset;
    uint32_t bitmap_checksum;
    uint16_t vce_index_address, vce_low_address, vce_high_address;
    uint8_t  vce_index, vce_low, vce_high;
    int bitmap_palette_relation_verified;
    int render_allowed, dungeon_draw_allowed, fallback_visuals_allowed;
} Theron_V1PaletteRuntimeAdmissionReceipt;
```

`theron_v1_palette_runtime_admit_track02_surface()` consumes **only** a
completed raw-CD palette-route receipt
(`Theron_V1Track02PaletteRouteReceipt`, from
`theron_v1_track02_palette_route.h`) plus a matching raw-source-verified
runtime surface. It explicitly documents that it admits the VCE index/
low/high store *sequence* alongside one source-owned indexed surface —
**it does not infer that those stores actually color any bitmap pixels**;
`bitmap_palette_relation_verified`, `render_allowed`,
`dungeon_draw_allowed`, and `fallback_visuals_allowed` are separate,
narrower gates a caller must check individually. `theron_v1_palette.h`
holds the underlying color/palette value types.

---

## 8. Bitmap and Capture System

### Bitmap capture runtime admission (`theron_v1_bitmap_capture_runtime_admission.h`)

Joins an already-authenticated CD capture with the source-owned "Soul
Room" runtime surface — again a byte-provenance admission only:

```c
typedef struct {
    int valid;
    int startup_media_capture_consumed, raw_loader_trace_consumed;
    int runtime_surface_consumed, source_to_runtime_verified;
    Theron_Track02Variant track02_variant;
    char track02_md5[33];
    unsigned int route_bit;
    size_t first_raw_offset, last_raw_offset, first_user_data_offset;
    uint32_t bitmap_checksum, bitmap_atlas_checksum, dynamic_cd_read_record;
    int palette_descriptor_relation_verified, pixel_decode_verified;
    int render_allowed, dungeon_draw_allowed, fallback_visuals_allowed;
} Theron_V1BitmapCaptureRuntimeAdmissionReceipt;
```

`theron_v1_bitmap_capture_admit_soul_room_runtime()` admits the one Soul
Room surface whose raw span is already proven disjoint from the authentic
dynamic CD_READ span — no palette, pixel, level, object, or drawing
semantics are inferred by this step alone; those are separate,
individually-checked booleans in the receipt.

Bitmap sizing constants (`theron_v1_track02.h`):
`THERON_TRACK02_STARTUP_BITMAP_TILE_BYTES = 32`,
`THERON_TRACK02_STARTUP_BITMAP_PIXELS = 64`,
atlas route bits `TITLE`, `STAGE`, `SOUL_ROOM`, `FORCEFIELD` (bitmask),
atlas max width `256`, max height `8`, 4bpp palette entry count `16`
(32 bytes).

### Capture config (`theron_v1_capture_config.h`)

```c
typedef struct {
    unsigned int version;
    const char *track02_hash;
    const char *system_card_hash;
    const char *status;
    int valid;
    int runtime_blocked;
} Theron_V1CaptureConfig;
```

`theron_v1_capture_config_validate(stored, current)` compares a
stored/expected config against the current one — the mechanism by which a
capture pipeline (or the runtime) refuses to proceed on hash mismatch.
Related: `theron_v1_capture_manifest.h`, which binds one raw Track02 image
+ System Card + host loader trace by MD5 (`Theron_V1CaptureManifest`),
with fail-closed `theron_v1_capture_manifest_matches_preflight_inputs()`
requiring hashes measured from the files about to be consumed (not
trusted from the manifest alone).

---

## 9. Stage 3 Mode 1

`theron_v1_stage3_mode1_header.h` documents the **physical MODE1/2352
sector envelope** for the already-proven one-sector stage-three load —
transport provenance only, not a payload decoder:

```c
typedef struct {
    int valid;
    Theron_Track02Variant variant;
    uint32_t track02_record;
    size_t raw_sector;
    uint8_t minute_bcd, second_bcd, frame_bcd;   /* MSF timecode, BCD */
    uint8_t mode;                                 /* MODE1 = 1 */
    size_t user_data_offset;                      /* 0x10 within raw sector */
    size_t user_data_bytes;                        /* 2048 */
} Theron_V1Stage3Mode1HeaderReceipt;
```

`theron_v1_stage3_mode1_header_from_original_media()` derives this from raw
Track 02 bytes plus the `Theron_Track02Stage2DynamicPayloadReceipt` (the
already-verified dynamic CD_READ payload from step 4 of the boot chain in
§2), confirming the sector's minute/second/frame BCD timecode, MODE1 tag,
and the standard `0x10`-byte user-data offset / 2048-byte user-data length
— i.e. it proves the sector *container* is a standard CD-ROM MODE1 sector
without asserting anything about the 218-descriptor manifest content
inside it (that's `theron_v1_stage3_manifest_evidence.h`, §2).

---

## Evidence and documentation trail

- `docs/source-lock/tqr_v1_phase0_provenance_gate_H2339.md` — disc hash
  provenance gate.
- `docs/source-lock/tqr_v1_track02_ipl_loader_2026-07-11.md` — IPL/BRK $ff
  IRQ2 dispatch evidence.
- `docs/source-lock/theron-disassembly/theron-us-stage2-huc6280.asm` —
  original stage-two loader disassembly excerpt (lines 163–181 cited for
  the IRQ2 dispatch boundary).
- DMWeb (`dmweb.free.fr`) — community documentation for champion roster,
  creature-to-DM1 type mapping (ChristopheF maps), and TQ savegame format
  notes crediting Sphenx/greatstone/kentaro.k-21.

**Design principle throughout this module family**: every receipt struct
carries explicit boolean gates (`*_verified`, `*_consumed`,
`*_allowed`) rather than a single opaque "ok" flag, so that provenance
claims stay narrow and composable — a downstream consumer must check the
specific claim it needs rather than assuming a broad "this bitmap is
correct" result from an upstream pass.
