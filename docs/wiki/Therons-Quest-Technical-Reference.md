# Theron's Quest Technical Reference

## Native delayed-door target integrity (2026-12-03)

Queued remote door events now require the live door's complete provenance and
raw bytes to match an authenticated category-door source-ledger record. The
authentic US real-media regression rejects sixteen altered target fields and
then confirms the restored four-tick transition; it passed three TRV2 loops
with both US and JP Track 02 supplied. This is a data-integrity guard, not
evidence that the retail actuator semantics or all door behavior are
reproduced. See the [source-lock note](../source-lock/theron-delayed-door-target-provenance-20261203.md),
[real-data inventory](../theron/THERON_REALDATA_INVENTORY.md), and
[remaining Theron work](../../TODO-theron.md).

## Current evidence boundary (2026-12-04)

Cold JP PCE Fast run 6 records a frame-5400 dungeon-like display and 15/15
scripted controller-poll receipts from authentic JP Rev. 1 media. The wrapper
rejects the cold handoff: `$E11D`, CD IRQ, game `$E009`, and a complete dynamic
CD-to-RAM receipt chain are absent. The display is not admitted as verified
gameplay and does not resolve active-map selection, initial party pose, input
effect, or native rendering. See the [run 6 report](../source-lock/theron-disassembly/theron-jp-pce-fast-frame5400-cold-capture-run6-20261203.md)
and [exact-frame guide](../theron/THERON_EXACT_FRAME_SNAPSHOT.md).

Cold JP run 20 repeats the source copy to `$1F1809–$1F1810` and uses a focused
TII observer, but the copied instructions are TAI (`$F3`), so this observer
does not determine whether they execute. The broad candidate stream hit its
cap. The separate `$3836` TII has no runtime source-occurrence join. The
wrapper rejected the D365 join because the reduced consumer quota did not
retain the `$20C9` read. This remains reference instrumentation
evidence, not a game handoff, gameplay, or parity result. See the [run 20
report](../source-lock/theron-disassembly/theron-jp-ram-code-tii-window-run20-20261203.md).

Cold JP run 18 additionally binds an eight-byte authentic Track 02 LBA 3740
window to sequential BaseRAM writes at `$1F1809–$1F1810`. The window decodes as
two `TAI` instructions, but the observation does not prove that either
transfer executes or identify the buffer contents. The same run's `$D365`
comparison is separately observed; its loaded source copy is unresolved. The
capture still lacks the BIOS launch branch, CD IRQ, game dispatch and loader
TII, so it does not establish handoff, gameplay, or native parity. See the
[run 18 source report](../source-lock/theron-disassembly/theron-jp-ram-code-source-window-run18-20261203.md).

Separate cold consumer traces from runs 17 and 18 also repeat the same
candidate BaseRAM `$2040/$2041` reader contexts: 18 of 20 distinct contexts
match recurring authentic Track 02 code windows in each capture. Neither
trace binds the loaded source copy or establishes field semantics, and both
have unresolved global truncation markers. See the [candidate-reader
analysis](../source-lock/theron-disassembly/theron-jp-candidate-2040-2041-readers-run18-20261203.md).

The later run 25 separately joins TAI execution to 4,570 destination writes,
but its CD-port trace did not record the LBA 3740 window, so that execution is
not bound to run 18's copy. Run 26's attempted follow-up used LBA 3964 due to
a raw/ISO offset mistake; it retained no matching CD reads and is rejected as
a source capture. The unique window maps to raw user-data offset `0x71009`,
ISO projection offset `0x1009`, raw BIN offset `0x81C79`, and LBA 3740 user
offset 9. See the [run 25 report](../source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run25-20261203.md)
and [run 26 rejection](../source-lock/theron-disassembly/theron-jp-ram-code-source-window-run26-rejected-20261203.md).

Authentic JP PCE Fast run 11 repeats the frame-3800 surface and device-state
hashes and extends the main-RAM consumer window. Cold run 14 joins
`$20C9=$02` to the `$D365` comparison and not-taken `$D36B` successor; the
wrapper and three verifier loops passed. The full wrapper rejected handoff
because BIOS `$E11D`, CD IRQ, game dispatch and loader TII were absent. `$C9` still has no verified
gameplay meaning or unique loaded source identity. D334 run 14 independently records the final bounded
`$1F00C8` write with no later read in that sidecar. These are reference
emulator observations, not proof of a retail handoff, native rendering, or
gameplay parity. See the [run 14 D365 report](../source-lock/theron-disassembly/theron-jp-d365-follow-cold-run14-20261203.md),
[run 11 frame consumer report](../source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-consumer-run11-20261203.md),
[run 14 consumer report](../source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run14-20261203.md),
and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

> **Native item-use boundary (2026-12-02):** in-dungeon `USE_ITEM` routes
> through the Theron boot runtime to `THERON_CMD_USE` on the facing cell. The
> current mechanic only attempts a door action; its retail actuator and the
> T900 held-item consumer remain unbound. Normal Theron dispatch bypasses the
> shared M11 DM1 potion/food/water routine, though a direct call with a Theron
> state could still reach those unsupported branches. The authentic JP
> wooden-shield route proves pickup/select/drop only. See the [routing
> boundary report](../source-lock/theron-native-use-item-routing-boundary-20261202.md)
> and [JP item transaction](../source-lock/theron-native-jp-sdl-item-transaction-20261202.md).

> **Latest cold input poll receipt (2026-12-02):** three authentic JP Rev. 1
> cold PCE Fast replay loops passed the 23-event verifier using 100-frame
> Button I holds. All events were followed by matching controller reads,
> including four non-System-Card poll witnesses at `$44C1/$44D2` game-region
> candidates. This does not establish a complete handoff or gameplay effect;
> the zero-preview state remains rejected by default. See the [poll
> receipt](../source-lock/theron-disassembly/theron-jp-first-person-cold-input-poll-receipt-20261202.md).

> **Cold JP first-person checkpoint (2026-12-02):** authentic JP Rev. 1 media
> produced a first-person Akutuba screenshot and a zero-preview Mednafen state.
> The default Firestaff inspector rejects the state. Its explicit
> `--diagnostic-empty-preview` mode exposes named sections for source analysis
> while retaining an admission-rejected label. The source span appears in HuC
> CD RAM page `$74` at `$0E891D`, mapped by saved MPR slot 3; this does not
> identify the loader writer or active map. The initial input trace hit its
> cap before event frame 3300; a later cold replay passed a scoped poll check.
> See the [source-bind report](../source-lock/theron-disassembly/theron-jp-first-person-empty-preview-state-source-bind-20261202.md).

> **JP Map 3 source decoder (2026-12-02):** the native Track 02 source layer
> exposes the source-matched `$AE66` indexed lookup as three opaque bytes.
> Its real-media regression verifies both observed X inputs (`$07/$09`),
> computed index `$1F`, and outputs `$3C/$63/$18`, with variant, mode, bounds,
> and truncation checks. This narrow decoder is not connected to active-map
> selection, movement, collision, or rendering. See the [source and decoder
> report](../source-lock/theron-disassembly/theron-jp-ae66-map3-lookup-correlation-20261202.md)
> and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

> **Status reviewed 2026-12-02:** Firestaff runs Theron's Quest in its native C/SDL runtime. Native US Continue preserves the original-BRAM-verified vitals, attributes, and skill-experience fields across the Track 02 stage roster rebuild; the authentic stage-2 regression passed three TRV2 loops. Native class-level derivation and positive JP progress restoration remain open. Static US/JP rank-evaluator candidates and an opt-in bounded instruction/MPR trace are documented, but no authentic gameplay capture has reached a rank window.
>
> The opt-in cold-capture wrapper exposes the bounded `$E206 → $EC05` return-follow trace; its retained 45-row authentic sidecar joins `$EC05 → $2CCA → $2CD1 → $4000`. Callback run 1's 74 historical `$E1E8` scan rows are invalid: opcode `B2 EC` is `LDA ($EC)`, without Y indexing. Only 1,237 `$E1C2` compare joins retain scoped evidence. The v2 observer/verifier now use the pointer address; CI passed for the corrected implementation at its code-tested revision; an authentic v2 capture now verifies 1,237 compare joins and 74 pointer reads in three loops. The full wrapper rejected that run after only 8 of 11 inputs, and game handoff remains open. See the [v2 capture report](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-v2-capture-20261202.md).
>
> The scoped branch trace observed `$E166 → $E168`, `$E16B → $E16D`, and `$E166 → $E176`; a separate source check matched 2,081 target-fetch windows in `$4000-$40E3` to authentic JP Track 02. All 11 inputs ended at System Card polls; no game-owned poll, `$E209`, `$E11D`, or CD IRQ was observed. BIOS input consumption is not game input or gameplay. See the [run 1 report](../source-lock/theron-disassembly/theron-jp-syscard-callback-branches-run1-20261202.md), [run 2 operand report](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md), [capture readiness](../theron/THERON_CAPTURE_READINESS.md), the [rank candidate analysis](../source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md), and the [JP replay report](../source-lock/theron-disassembly/theron-jp-boot-exchange-input-replay-20261201.md).

> **JP state-only consumer replay r21 (2026-12-02):** the A1A9, A1B7, and scripted-input checks pass, but media identity, CD-to-RAM provenance, map-reader contexts, VDC-I/O, and a paired frame are missing. Mednafen logged an SBI open attempt, though the local authentic CUE/archive does not reference or contain SBI; its role is unverified. No gameplay or native-parity result follows. See the [r21 report](../source-lock/theron-disassembly/theron-jp-state-only-r21-consumer-capture-rejected-20261202.md).

> **Latest JP map-reader consumer-context capture (r22, 2026-12-02; diagnostic re-read 2026-12-04):** three 45-second state-only loops verified bounded `$5999`, `$599D`, and `$C208` instruction windows against authenticated JP Track 02; both scripted events were read at `$44C1`. A later inspector re-read located the source span in HuC CD RAM bank `$74` and observed BaseRAM `$40/$41 = $02/$03`, without confirming party-coordinate meaning. The zero-preview save remains rejected, and the broader trace hit its cap. No cold-loader provenance, active-map/pose binding, VDC-I/O join, paired frame, gameplay, or native parity is established. See the [r22 report](../source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md).

> **JP D334/C8 directional state-only trace (2026-12-04):** three UP and three DOWN controls from the same generated state verify guest polls at `$44C1`. The UP traces reach the observed `$D334`/`$D534` route and write `$C8`; the controls do not. This repeatable association does not establish input causality or `$C8` semantics. The save remains rejected, and no cold handoff, rendered movement, or native parity is shown. See the [trace report](../source-lock/theron-disassembly/theron-jp-d334-c8-direction-state-only-20261204.md).

> **JP candidate-reader target-copy audit (2026-12-04):** authentic Track 02 contains six static `$C5AE` caller candidates targeting `$5D5C` and a seventh targeting `$5D5F`; `$C5DC` candidates target `$C160`, with a variant seventh target body. These projection-level matches do not identify a runtime MPR/source copy or assign meaning to `$40/$41/$3F`. Keep the native first-floor fallback gated. See the [audit](../source-lock/theron-disassembly/theron-jp-candidate-reader-static-target-copies-20261204.md).

> Candidate projection sector 59 maps to source LBA candidates 3649, 3777, 3905, 4033, 4161, 4289, and 4417. The verifier also prints each raw BIN byte offset using JP Track 02 geometry. These remain static source locations, not runtime-copy evidence.

> The audit's authentic raw-BIN projection and 21 static target windows are reproducibly checked by [`verify_theron_jp_static_reader_target_copies.py`](../../scripts/verify_theron_jp_static_reader_target_copies.py).

> **JP pose-candidate context observer (2026-12-04):** movement-context V5 adds bounded physical-PC/MPR, register, code-window and raw stack-byte rows at ten candidate reader/callee sites. The observer source compiled on TRV2, but no capture has used the new rows; runtime source ownership and candidate-field semantics remain unproved. An offline verifier now checks captured 64-byte windows against authenticated JP Track 02 and preserves repeated matches as ambiguous. See the [observer contract](../source-lock/theron-disassembly/theron-jp-pose-candidate-instruction-context-tool-20261204.md) and [source-window verifier](../../scripts/verify_theron_jp_pose_candidate_context_source.py).

> The follow-up source verifier projects each hash-authenticated MODE1/2352
> sector to its 2048-byte payload and rejects candidate windows crossing a
> payload boundary. The 7/7/6 static source candidates were rechecked against
> authentic JP Track 02 in three TRV2 loops. Source occurrence selection is
> still unresolved; see the [projection report](../source-lock/theron-disassembly/theron-jp-map-reader-payload-projection-verifier-20261202.md).

> **US standard-PCE state-only source map (2026-12-02):** an isolated run summary reports contexts at `$5999`, `$599D`, and `$C208`; each has seven repeated source candidates verified against authentic US Track 02. The trace logs are unavailable locally and both packages were rejected for missing cold-route provenance. Runtime mappings remain provisional; no gameplay or native parity is established. See the [US source-map report](../source-lock/theron-disassembly/theron-us-map-reader-consumer-instruction-source-map-20261202.md).

> **Earlier caller/scratch byte-flow follow-up (r20, 2026-12-02):** 90 scratch
> reads at `$AEC0-$AEC2` match their latest preceding writes; three analyzer
> invocations produced identical output. The full package was rejected because
> indexed `$40E1` was absent. The byte-flow join does not establish consumer
> semantics, active-map selection, pose, or renderer behavior. See the [r20
> report](../source-lock/theron-disassembly/theron-jp-map-reader-caller-scratch-observer-20261202.md).

**Earlier JP bootstrap-follow capture (2026-12-01):** the v6 target trace reached its 8,192-row cap in BIOS code at `$FCC2`, after passing `$4046`. All 2,081 fetched windows with logical PCs in `$4000-$40E3` match authentic JP Track 02 bytes and MPR2 mapping; the verifiers passed three loops. The 65,536-row bootstrap stream also reached its cap. No `$E209` or `$E11D` was observed, and the wrapper rejected the run at the launch gate before checking scripted-input consumption. This establishes only a longer source-matched bootstrap prefix. See the [v6 capture report](../source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md).

> **System Card decision-trace boundary (2026-12-01):** schema v3 completed
> uncapped at 3,893 rows across 16 PCs. The separate v6 capture recorded
> 3,955 decision rows and source-matched target windows through `$40E3`; the
> return-follow trace joined `$EC05 → $2CCA → $2CD1 → $4000`. `$E209` and
> `$E11D` remain unobserved. Lazy N/Z flags mean the logged P field does not
> resolve BNE outcomes at `$E1C4/$E1EA`. Run 7 exercised the opt-in successor
> sidecar against authentic media: 1,311 rows joined to source-checked
> decisions, and all 11 scripted events were read at System Card polls. No
> game-owned poll or handoff was observed.
> See the [earlier report](../source-lock/theron-disassembly/theron-jp-syscard-decision-v2-cold-capture-20261201.md),
> [v6 report](../source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md)
> and [exchange analysis](../source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md).

> **Current renderer/audio boundary (2026-11-01):** the accepted latest PCE
> Fast reference capture is a bounded JP state-only UP/control replay. A
> rebuilt isolated instrumenter now includes the `$0E8B14` target-write
> address, but no cold loader capture has yet exercised it. Presenting an authenticated
> captured screen is not a state-driven dungeon renderer. Authentic square or
> material records are not yet joined to retail tile selection, active map,
> party pose, BAT/VRAM, VCE/VDC state, and a paired retail frame. Do not infer
> or synthesize the missing tile mapping. Production CDDA currently covers
> title Track 01; although authentic JP tracks 03–18 can be decoded by bounded
> tests, gameplay events are not joined to the original track-selection
> commands. Static `$E03F` candidates do not prove that route. See the maintained
> [capture readiness](../theron/THERON_CAPTURE_READINESS.md) and
> [Theron TODO](../../TODO-theron.md).

> **Initial JP first-person state-only input traces, r4/r5 (2026-12-02):** authentic
> emulator-created save-state replays passed the scripted-input guest-read
> verifier at `$44C1`. Their map-reader context reached its 4,096-row cap and
> produced no movement-command or movement-state write. The state inspector
> rejects this save's zero preview dimensions. The traces establish neither
> movement nor an active-map/pose/tile/render join. See the [bounded report](../source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md).

> The original three-loop follow-up (r7–r9) captures `$50E4/$50E7/$50E9` and repeatedly observes
> a candidate A:X output matching a nearby map-array address in 682/902
> bounded pairs. This advances the reader-output join; it does not identify an
> active map or party pose. All three contexts cap at 4,096 rows. See the
> [expanded trace report](../source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md#expanded-reader-context-follow-up-three-loops).

> Three follow-up loops with per-PC quotas retain 1,005–1,013 rows at each of
> six reader/store PCs without truncation. Each repeats 238 exact A:X matches
> among 314 nearby output/read pairs during frames 175–301. Active map, pose,
> movement, and rendering remain unresolved; see the [three-loop report](../source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md#per-pc-context-quota-follow-up-r11r13).

> The state-mapped `$4FA7` callee disassembles to an 11-byte A/Y normalization
> loop. Its entry occurs at seven offsets in the authentic JP Track 02
> projection, so the load/copy occurrence is not unique and data semantics
> remain unknown. See the [callee report](../source-lock/theron-disassembly/theron-jp-state-mapped-4fa7-callee-20261202.md).

> A caller-filtered `$44E7` trace derives MPR3=`$74` from A=`$0C` plus Page1
> `$00`=`$68`; the next map-array read uses that bank in all three loops.
> Since all four maps reside there, active-map selection remains unresolved.
> See the [MPR3 report](../source-lock/theron-disassembly/theron-jp-state-mapped-44e7-mpr3-helper-20261202.md).

> The later r17–r19 report attributes 64 distinct Map 3 reads per loop to
> `$AE66`, whose 64-byte instruction prefix uniquely matches the authentic JP
> Track 02 projection. The full runtime window is not an exact source match.
> These reads are separate from `$44E7`'s immediate Map 0 path and do not
> establish active-map, pose, or render semantics. See the
> [`$AE66` report](../source-lock/theron-disassembly/theron-jp-state-mapped-ae66-map3-read-20261202.md)
> and [combined trace](../source-lock/theron-disassembly/theron-jp-first-person-state-only-input-traces-20261202.md#caller-filtered-mpr3-helper-follow-up-r17r19).

> Current evidence overview: [Theron capture readiness](../theron/THERON_CAPTURE_READINESS.md).
> The latest authentic cold JP map-byte capture was rejected: `$E11D` handoff and LBA 3674 reads were absent, and the corrected input verifier still found an event interval without a matching guest controller read. See the [cold JP map-byte capture](../source-lock/theron-disassembly/theron-jp-cold-map-byte-writer-capture-20261101.md). This is not loader-provenance or gameplay-input evidence.
> The latest v4 map-reader evidence is a state-only UP/control replay, not a
> cold load: [capture details](../source-lock/theron-disassembly/theron-jp-state-only-map-index-context-capture-20261101.md).
> The capture reports `$BC` at `$0E8B14` against source `$B4`; an audit found
> the original writer allowlist excluded that address, making its zero-row
> result inconclusive. A rebuilt isolated instrumenter includes the target,
> with no cold loader capture yet: [writer-trace audit](../source-lock/theron-disassembly/theron-jp-map-byte-writer-trace-audit-20261101.md).
> This page is a technical reference; dated capture notes retain their
> historical scope and do not supersede the current project-status page.

> **System Card exchange (2026-12-01):** the capped cold JP status trace shows
> `$90` recurring between `$C8`/`$D0` phases. Authentic BIOS disassembly shows
> `$D0` reading a queued byte from `$224C,X` and writing it to `$1801`; the
> command meaning remains unknown. The source-verified `boot-exchange` filter
> passed on a cold authentic capture with 122 paired accesses after the trace
> hook was corrected to snapshot instruction-local X. RUN reached BIOS poll
> `$E4C5`, then execution entered `$E176`/`$CC17` status polling without
> `$E11D`, CD IRQ, or a game-owned poll. See the
> [exchange analysis](../source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md).

> **Native title input (2026-11-01):** Firestaff gates Theron title
> accept/action inputs from keyboard, left mouse and mapped gamepad until the
> input has remained held for at least 3,000 ms; the action dispatches on
> release. The focused regression covers short holds, the exact threshold and
> millisecond-counter wrap, and the Linux, macOS and Windows CI CTest jobs
> passed for PR #248. This is host-side behavior; it does not reproduce or
> establish the original JP game's captured four-second hold. See the
> [verified implementation record](../../DONE-theron.md#2026-11-01--gate-native-title-actions-on-a-three-second-hold)
> and [native input guide](../theron/theron_input.md).

> **Pointer/click boundary (2026-11-01):** an authentic JP state-only trace
> enters `$D515` but branches around the `$D530` call to `$D588`; it records
> no mouse-coordinate receipt and is not joined to cold CD-to-RAM loading.
> This is a branch observation only and does not establish pointer-table,
> hitbox, Button-I, or world-click semantics. See the
> [source-locked report](../source-lock/theron-disassembly/theron-jp-d515-alternate-branch-boundary-20261101.md).

> **Earlier state-only pointer/input follow-up (2026-12-02):** three mouse
> replays and a Button I replay use an emulator-generated state; the pointer
> sidecars hit their 20,000-event cap, and the retained `$D1BE/$D1DD` reads do
> not vary with scripted input. No `$D515->$D530->$D588` path was observed.
> `$D1E0` branches to `$D220`, motivating the bounded trace expansion below.
> No pointer-coordinate or click semantics are established. See the [capture
> report](../source-lock/theron-disassembly/theron-jp-state-only-pointer-input-follow-up-20261202.md).

> **Pointer trace tooling update (2026-12-02):** optional Mednafen tracing now
> covers `$D220-$D25F` and allows at most 100,000 pointer rows. Its opt-in
> `THERON_CAPTURE_POINTER_TRACE_D220_ONLY=1` mode samples every 64th instruction
> entry in that window and requires PCE Fast plus C1DF tracing. Instrumenter and
> capture-contract checks passed, and the TRV2 PCE Fast build includes the hook.
> A retained state-only replay completed 41 scripted mouse-device updates and
> captured 2,472 D220-only pointer rows without truncation. Its four watched
> pointer-RAM writes matched earlier replays, and it has no cold CD/RAM handoff;
> pointer/click semantics remain unestablished. See the [sampled capture report](../source-lock/theron-disassembly/theron-jp-state-only-d220-sampled-mouse-capture-20261202.md)
> and [tooling report](../source-lock/theron-disassembly/theron-jp-pointer-trace-window-extension-20261202.md).

> **Initial `$D220` state-only pointer recapture (2026-12-02):** three bounded
> loops retained 1,342, 1,769, and 1,342 `$D220` register rows without a
> sidecar truncation marker. They ended during neutral input before any mouse
> delta or button sample, with zero watched pointer-RAM writes and no cold
> CD/RAM provenance. See the [capture report](../source-lock/theron-disassembly/theron-jp-state-only-d220-pointer-capture-20261202.md).

> **Subsequent sampled `$D220` replay (2026-12-02):** the 45-second state-only
> run applied all 41 scripted mouse-device updates and retained 2,472 sampled
> instruction rows without truncation. Four watched pointer-RAM writes matched
> earlier runs; there was no cold CD/RAM handoff and `transition=missing`.
> This improves input coverage of the trace only; pointer or click semantics
> remain unknown. See the [capture report](../source-lock/theron-disassembly/theron-jp-state-only-d220-sampled-mouse-capture-20261202.md).

> **Skill-rank capture update (2026-12-01):** a three-loop static alias audit disassembled candidate-relative JP `$5B62`, `$5B8D` and `$CF7B` windows across all seven dungeon copies. JP projections vary by copy, as do the US projections; these offsets do not bind live MPR/source pages or establish helper semantics. Three JP save-state autoload loops (2026-12-03) observed active mapped Theron/Stage-2 selector execution and controller polls, but no complete rank window; same-run Track 02 source-occurrence binding remains absent. The next state-only diagnostic should operate the in-game status/skill display. Separate US cold retries stopped in the System Card route before `$E11D` and game-owned polling; the scripted replay failed its Button I guest-read check. See the [JP autoload capture](../source-lock/theron-disassembly/theron-jp-skill-rank-autoload-state-capture-run1-20261203.md), [rank candidate report](../source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md), [trace contract](../source-lock/theron-disassembly/theron-skill-rank-runtime-trace-tool-20261201.md), and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).
> **Status reviewed 2026-12-04.** Firestaff runs Theron's Quest in native
> C/SDL using authentic PC Engine CD Track 02 data through bounded Japanese
> and US routes. An earlier Japanese fresh-start diagnostic reached a loaded
> dungeon, but its `FIRST_FLOOR_FALLBACK` pose does not satisfy the current
> source-bound playable-entry gate: the retail start coordinate and heading
> remain unbound. See the [start-pose audit](../source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).
> The US authentic BRAM Continue route reaches dungeon 2 and has bounded native
> movement and inventory transactions. Source-only loaders cover all seven
> dungeons in both regions, but do not establish their retail runtime
> semantics. Native US stage entry preserves the original-BRAM-verified
> vitals, attributes and skill-experience pairs through the Track 02 roster
> rebuild; the authentic real-media stage-2 regression passed three TRV2
> loops. Static US/JP XP-rank candidates are documented, but runtime helper
> returns and rank consumption remain open. Native
> M11 rejects the authentic empty JP BRAM as Continue;
> positive JP progress restoration remains unverified because no authentic
> progressed JP BRAM is available. A cold Japanese emulator route visibly
> reaches the Akutuba dungeon after a four-second System Card RUN hold. A
> separate authentic JP capture confirms that four-second Button I holds on
> NEW GAME and FILE 1 advance into the story. Its `.mc0` snapshot is an
> emulator state rather than BRAM; the capture does not join input to an
> authenticated CD-to-RAM transition or establish native parity. A separate US save-state replay
> records mouse reads and a candidate command consumer, but has no runtime CD
> provenance and proves no semantic action, movement, pose, or viewport
> change. Original presentation, later campaign progression, broader save
> behavior, and full gameplay remain evidence-gated. A 2026-10-31 authentic US
> Drator follow-up joins generated-row writes and reads for offsets 6–8 and a
> later ten-byte TII copy to a work buffer. The first five 512-byte runtime
> `$C852` windows exactly match US Track 02 raw offset `$A3AD2`. The runtime
> source is mapped, while direct generated-row consumer attribution and
> downstream row semantics remain open; the associated BIOS trace was
> explicitly truncated and fails closed. A subsequent authentic JP state-only `$3879` trace reached its 8,192-row cap before `$C852`, recorded JP `$C85E` opcode `$A6` at physical `$0D285E`, and did not observe `$5039`; this does not validate the US call candidate. See [capture readiness](../theron/THERON_CAPTURE_READINESS.md).
> **US ordered runtime call window (2026-11-01):** a later authentic cold
> Drator capture records `$C852` → `$C85E` `JSR $5039` → `$5039` dispatch
> under MPR2 `$68`. The target bytes `44 05 86` differ from the static
> stage-two candidate. The capture wrapper rejected the package because live
> `$45C3` bytes did not match retail Track 02 and multiple traces reached
> their caps. This is bounded disassembly evidence, not an accepted capture
> package or a gameplay claim. Three identity-checked searches found no
> contiguous 8 KiB page in raw US Track 02 or Track 19 matching the 102 unique
> MPR2 `$68` instruction windows. Decoded, relocated, mixed-source, or
> runtime-written code remains possible. A separate authentic `$23AD` output
> matched 0/102 windows in a cross-capture comparison. The reference wrapper
> already has an all-writer hook for physical `$0D0000–$0D1FFF`. C852 schema
> v3 and the writer trace share a wrapper-generated capture ID; the wrapper
> receipt binds both sidecar hashes, the full address range, and completeness
> counts. The verifier checks each fetched byte against its latest preceding
> write, but has only fixture coverage: no authentic same-session capture has
> exercised it, and it does not identify the writer's source data. A new
> accepted capture remains necessary for causal/source attribution. See the
> [runtime-page scan](../source-lock/theron-disassembly/theron-us-mpr2-68-runtime-page-source-scan-20261101.md)
> and the
> [runtime call-window report](../source-lock/theron-disassembly/theron-us-c852-runtime-call-capture-20261101.md).
> **JP spawn-consumer probe (2026-11-01):** an authenticated JP state-only
> replay consumed five scripted controller events, but recorded no `$B0E5`
> spawn entry, spawn-register sample, RNG sample, or dungeon transition. The
> events cannot be treated as movement evidence. This negative observation
> does not define runtime spawn semantics; see the
> [spawn capture report](../source-lock/theron-disassembly/theron-runtime-spawn-capture.md).
> **JP candidate map-index reader (2026-11-01):** a 256-byte `$50D2` code
> window from the authentic JP state matches one raw Track 02 occurrence. A bounded trace observes reads from a candidate four-list structure at
> the end of the unclassified `thing_list` region. Its relation to an active
> map or tile consumer remains unproven. See the
> [disassembly report](../source-lock/theron-disassembly/theron-jp-akutuba-map-index-reader-20261101.md).
> **JP UP/control data-read comparison (2026-11-01):** a later matched
> state-only pair verifies the scripted UP read at `$44C1` and records 256
> identical authentic-source-matched data reads in each run. The addresses
> are before the map arrays; the fields are unidentified and neither trace
> records a movement-command write. This does not establish movement, map
> selection, rendering, cold handoff or parity. See the
> [matched trace report](../source-lock/theron-disassembly/theron-jp-state-only-up-control-data-read-20261101.md).
> **US standard-PCE state mapping (2026-11-01):** a read-only join matches all
> four US Akutuba source arrays in `HuC.SysCardRAM`; saved MPR3 selects their
> physical page `$74` in the `$6000–$7fff` CPU window. The arrays are all
> resident, and no active-map or pose-bound tile consumer is identified. See
> the [US state-map report](../source-lock/theron-us-authentic-standard-pce-state-map-binding-20261101.md).
> Three JP PCE Fast
> reference UP runs bind scripted `up@61:120` to the same-frame guest read at
> `$44C1` and the shared event order through `$D334` read, `$D349` write, and
> `$D334` reread of `$2912`, absent in three neutral controls. A separate
> single UP/neutral pair from the wall-facing F5 state also reproduces this
> order; it is not part of those three-UP/three-neutral event-sequence runs.
> The order does not prove causality; the byte's meaning and game effect remain
> unidentified. A later cold UP trace fills an 8,192-row D349 window at `$5145`
> before the `$D334` reader and ends `status=row_limit`. The corrected Dec. 3
> cold UP capture then joined a `$D349` write of `$10` to physical `$1F0912`,
> a `$D334` read of `$10`, lazy `HuCPU.ZNFlags=0` at `$D337`, and the immediate
> `$D339` fetch. The full wrapper still lacks BIOS `$E11D`, CD IRQ, and a
> complete CD-to-game handoff. The loaded Track 02 copy, `$2912` gameplay
> semantics, input causality, and native parity remain unproven. See the
> [D334 cold run report](../source-lock/theron-disassembly/theron-jp-d334-cold-up-run2-20261203.md),
> [D334 observer contract](../source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md),
> [run 4 report](../source-lock/theron-disassembly/theron-jp-d349-up-cold-run4-20261202.md),
> and [cold read-correlation report](../source-lock/theron-disassembly/theron-jp-d349-input-consumer-read-20261202.md).
> The later authentic run 3 follows the same branch through `$D341` with
> carry clear, `$D343 → $D3BC`, and the `$D4EC` call entry. Its package still
> lacks the `$E11D` BIOS handoff and CD IRQ, so this is not gameplay evidence.
> See the [run 3 report](../source-lock/theron-disassembly/theron-jp-d334-cold-up-run3-20261203.md).
> Authentic cold run 8 continues the source-checked route through `$D515` and
> joins the taken `$D52C BNE $D534`, `$D534 STA $C8` fetch with A=`$FF`, direct
> BaseRAM write receipt at physical `$1F00C8`, and expected `$D536` successor
> in shared events 1424716–1424719. The V5 terminal is
> `d4ec_descriptor_d534_store_dispatched route=bcc_direct`. All 24 scheduled
> inputs were read by following controller polls; this does not prove input
> causality. BIOS `$E11D`, CD IRQ, complete dynamic CD-to-RAM receipts (256
> authenticated receipts were available), and an accepted transition remain
> absent. Loaded-source identity, gameplay meaning, and native parity remain
> unproven. See the [run 8 report](../source-lock/theron-disassembly/theron-jp-d334-cold-up-run8-20261203.md),
> [V5 observer contract](../source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md),
> and [D4EC disassembly](../source-lock/theron-disassembly/theron-jp-d4ec-cold-callee-disassembly-20261203.md).
> Authentic run 13 used the 2,097,152-read limit and recorded the D334 dispatch plus `$1F00C8` writes of `$FF` at events 4,508,848–4,508,849. The consumer stream ended at event 4,507,679 before those writes, with only the initial `$1F00C8` read retained. The capture-only observer covers the SET `$F4` direct read. In run 14 the exact `$1F00C8` filter remained untruncated and recorded no post-store read through the final write; broad tracing truncated at an unrelated offset. See the [run 14 report](../source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run14-20261203.md).
> A separate cold JP PCE Fast run reached a first-person dungeon view after
> twenty Button I taps, but its input trace capped at frame 2752 and it has no
> accepted save state, rank window, game-owned loader join, or matched Firestaff
> frame. See the [visual checkpoint report](../source-lock/theron-disassembly/theron-jp-first-person-visual-checkpoint-20261201.md).
> The native Firestaff snapshot is nonblack but has no
> paired retail frame. Capture tools are research instruments only and are
> never a Firestaff runtime dependency. See the
> [current platform status](../PLATFORM_STATUS.md#therons-quest),
> [capture readiness](../theron/THERON_CAPTURE_READINESS.md) and
> [input notes](../theron/theron_input.md). A cold System Card RUN capture
> binds the `$1800=$C8` / `$1801=$04` callback to `$2259=$04` and branch
> `$E166->$E176`; no confirmed game-owned handoff was observed. See the
> [dated source-lock supplement](../source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md#2026-10-31-r5-callback-and-transfer-boundary).

> **Drator capture tooling (2026-11-01):** an opt-in PCE Fast filter now
> records only the observed US reads of generated-row offsets 6–8 at logical
> PCs `$CBC9` and `$45C3` with physical data `$1F093B-$1F093D`. The parser
> validates the versioned address receipt but assigns no row semantics. Its
> focused tooling checks passed three loops. A later authentic run used the
> filter; its package remained rejected at trace caps and live `$45C3` source
> verification. See [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

> **JP Akutuba source maps (2026-11-01):** the identity-checked planner maps
> the 68-byte descriptor and four opaque tile arrays to raw MODE1 sector 308
> (Track 02 LBA 84, disc LBA 3674). Its `--dump-grids` option prints the
> authenticated descriptor values and raw bytes in coordinate order. The
> fields named `unknown_1` and `unknown_2`, tile meanings, active-map selector,
> and party-coordinate mapping remain unresolved. An offline scan found the
> complete descriptor-and-map source span in an authentic JP `.mc0` state.
> The source-locked [Mednafen 1.32.1 state inspector](../../tools/inspect_theron_mednafen_pce_fast_state.py)
> maps it to HuC CD-RAM page `$74` (physical `$0E891D`); the saved MPRs do not
> select that page. All four arrays are resident, so active selection and the
> pose-bound tile consumer remain unknown. The capture wrapper supports an
> exact-LBA 3674 gate for CD data-port rows and FIFO-origin RAM receipts before
> their quotas. The December 1 cold run enabled the gate but recorded zero
> matching rows and was rejected before game handoff. No accepted authentic
> capture has proved the end-to-end media-byte-authenticated consumer join.
> Filtering after capture
> cannot prevent trace-cap truncation. This is a
> source-analysis aid only; it does not authorize runtime rendering. See the [source-sector
> report](../source-lock/theron-disassembly/theron-jp-akutuba-map-source-sector-20261101.md)
> and [capture acceptance chain](../../TODO-theron.md#2026-11-01--define-the-jp-active-map-capture-acceptance-chain).

> **Exact source-sector capture filter:** set
> `THERON_CAPTURE_PCE_FAST_EXACT_SOURCE_LBA=3674` to gate the PCE Fast
> CD-data-port and FIFO-origin RAM receipt sidecars before their row quotas.
> The FIFO origin queue continues tracking all bytes, preserving attribution
> across unrelated sectors. The capture summary records the selected LBA.
> This reduces diagnostic volume but does not prove a retail-byte match, map
> selection, a pose-bound consumer, or a rendered response. See the
> [implementation note](../source-lock/theron-jp-akutuba-exact-lba-capture-tool-20261101.md).

> **Matched PCE Fast control-flow trace (2026-10-31):** three state-only runs
> record the same 128-instruction path into `$C1FC`, including `$C1D6`
> call/return and conditional fall-through. Since `$C1FC` is also associated
> with Track 02 teleporter destination copying, the repeated context does not
> prove player movement or identify the active-map input object. See the
> [control-flow report](../source-lock/theron-disassembly/theron-pce-fast-tii-control-flow-20261031.md).

> **Native direct launch (2026-10-31):** Firestaff enters Theron's native
> title/startup path without its Run menu or a System Card. The US Debug
> boot-probe receipt remains at `levelLoaded=0`; this does not add a dungeon
> or gameplay claim. See the [direct-launch evidence note](../source-lock/theron-native-debug-direct-launch-20261031.md).

> **JP movement capture limit (2026-10-31):** A same-state UP, neutral and
> DOWN reference check faces a wall in all three captures. The bounded
> position observer sees neither a `$C1FC` TII candidate nor writes through
> `$2040/$2041`; the separate `$2912` input/RAM event ordering is not causal
> proof. This is not successful movement or rendering evidence. See the
> [blocked-wall report](../source-lock/theron-disassembly/theron-jp-up-input-latch-blocked-wall-probe-20261031.md).

> **Matched JP state-only comparison (2026-10-31):** Three Button II+UP runs
> repeat TII transfers into candidate `$2040/$2041` bytes after guest reads;
> three Button II-only controls retain the prior values. This is a
> repeatable input-conditioned state transfer, not yet verified coordinates,
> passability, visible movement, cold CD handoff or parity. See the
> [comparison bundle](../../parity-evidence/verification/theron_v1_jp_state_movement_input_compare_20261031/README.md).

> **TII control-flow boundary (2026-10-31):** three state-only replays now
> record an identical 128-instruction context into `$C1FC`, including a
> `$C1D6` call/return and conditional fall-through. This bounds the dynamic
> instruction path but does not source-bind the tested fields, establish the
> routine's gameplay purpose, or identify the active-map object. Since the
> same TII is associated with teleporter destination copying, its transfer
> cannot yet be assigned to player movement. See the
> [control-flow capture](../source-lock/theron-disassembly/theron-pce-fast-tii-control-flow-20261031.md).

> **Input-gated VRAM trace (2026-10-31):** a corrected PCE Fast callback
> gates the bounded VRAM trace on the guest-visible controller value. An
> authentic JP state-only run records the scripted `$44C1` read at shared
> event 58758, followed by 4,096 contiguous commit rows beginning at event
> 58761. The run reports `transition=missing`; it verifies the trace gate and
> ordering only. It does not prove input causality, VRAM semantics, visible
> gameplay, cold media handoff, or parity. See the [source-locked report](../source-lock/theron-disassembly/theron-jp-pce-fast-input-gated-vram-trace-20261031.md).

> **Track 02 spawn source records (2026-11-01):** authenticated US and JP full
> ISO projections decode the same creature-pointer and regular-spawn zone
> records as their raw BINs, and native ISO dungeon startup binds those source
> records. In both regions the first five pointer offsets (`$0058`, `$00D7`,
> `$0102`, `$0129`, `$0150`) resolve in order to the five zone records; the
> remaining three offsets are zero. This static source-table join does not
> establish runtime pointer selection, category semantics, RNG, creature
> generation or combat. See the
> [ISO projection source lock](../source-lock/theron-track02-spawn-record-iso-projection-20261101.md).

> **Native spawn-source debug receipt (2026-11-01):** Firestaff's bounded
> `--debug` output includes authenticated Track 02 pointer and zone source
> records. The engine and decoder translation units compiled in an isolated
> TRV2 Debug configuration, and the full application linked in the successful
> Linux, macOS, and Windows CI builds for PR #243. Three headless native TRV2
> launches against hash-verified JP Rev. 1 Track 02 each emitted 14 receipt
> lines; independent MODE1/2352 extraction reproduced all values in each
> loop. An authentic DM1 control emitted no Theron receipt. This verifies
> source metadata reporting, not original runtime selection or spawning. See the
> [receipt contract and verification state](../source-lock/theron-track02-spawn-debug-receipt-20261101.md).

> **Drator reader source-window verifier (2026-11-01):** the strict verifier
> accepts 512-byte windows at `$CBC6` and `$45C3` built from the hash-verified
> US retail BIN and reports four and three matching raw offsets, respectively.
> This exercises the real-media byte matcher with constructed rows; it is not
> a new emulator capture and does not bind the live fetched instructions to a
> unique runtime LBA/source occurrence. A later authentic capture emitted live
> windows: `$CBC6` matched retail candidates, while `$45C3` did not match the
> retail image and caused wrapper rejection. Keep row fields and native spawn
> behavior unassigned. See the [source-map report](../source-lock/theron-disassembly/theron-us-drator-row-reader-source-map-20261101.md)
> and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

> **System Card trace tooling (2026-11-01):** the reference capture wrapper
> can restrict BIOS I/O/RAM rows to the source-locked run-path PCs `$EA4D`,
> `$EA50`, `$E162`, and callback `$2259`. Focused instrumentation, verifier
> and wrapper checks passed three loops. The later authentic US cold capture
> used this filter; the package remained rejected at trace caps, and the tool
> does not change runtime support. See [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

## Door movement boundary


Movement does not implicitly open a closed or locked door. Firestaff accepts
a USE command for a facing door, but authentic Track 02 door effects remain
fail-closed because the original T900 button/actuator consumer is not yet
bound. Host-fixture state transitions and key validation do not establish
retail behavior. A stair query likewise returns `STAIRS` only when the
destination level is resident.

## Turn input receipt boundary

Left and right turn inputs share one receipt path. If the bounded
source-actuator event queue cannot reserve the turn's events, the runtime
returns `BLOCKED`, preserves the party pose, and requests no redraw. A focused
full-queue regression covers all four turn bindings. This proves error
reporting and transactional failure handling only; it does not establish
retail actuator timing, queue capacity, or broader turn parity. See the
[input notes](../theron/theron_input.md) and [verified work log](../../DONE-theron.md).

## r30 emulator/capture boundary

The 2026-08-14 r30 state replay retained 65,756 spawn-register rows, 256
`$B0E5` address hits, 2,213 RNG-window samples, 65,536 main-RAM consumer
reads and 4,096 target-write rows. The `$B0E5` register values remained
`A=$2C/$85`, so there were no valid `A=0..3` spawn entries; the same session
had no authenticated CD→RAM receipt and `transition=missing`. It remains
negative overlay evidence and does not open spawn, RNG, AI, combat or record
semantics.

Mednafen also logged a missing optional `palettes/pce.pal` file. The emulator
falls back to its built-in PCE palette; this warning is not evidence of a
Track 02 graphics failure. VDC/VCE captures remain screen-space diagnostics
until a source-owned consumer join is proven.

## r31 scripted replay boundary

The 2026-08-14 r31 replay used the authenticated US Track 02/System Card, the
late Mednafen state and seven scripted PCE inputs. It retained 21,786
spawn-register rows and 12 physical `$B0E5` overlay hits, all with
`A=$2C/$85`; there were no valid `A=0..3` entries, no `$4644/$4667` samples,
no authenticated CD→RAM receipt and `transition=missing`. This is negative
runtime evidence, not a source-owned spawn or level consumer. The capture
sidecars remain local on the external disk.

## JP screen-space replay check

The authenticated JP snapshot pair (`VRAM 8ae1e419`, `VCE 4e48c361`) passes
the production `theron_v1_vram_trace_real_capture` test. This admits only
the captured BAT/tile/palette screen route; JP level/object publication and
the HuC6280 consumer remain fail-closed.

## Historical scripted replay transport boundary (2026-08-13)

This dated authenticated external-disk replay used the US Track 02/System
Card identity and the scripted PCE sequence `run@1:1,run@480:30,i@900:30`.
It proves CD transport and initialization: 240 raw-sector spans, 25 CD IRQ
callbacks, 256 authenticated CD-RAM receipts, 32 game-owned `$E009`
dispatches, and a parser-approved transition receipt.

In that replay, the Main-RAM consumer sidecar was init-only. It had 65,536
reads and 512 reads in `$2600-$27FF`, all zero-valued reads from `$CB22`; it
had no runtime
reads, no `$C3A0` reader, and no dynamic level/object publication. Therefore
this replay does not open square/tile/HUD/T700/T900 semantics or production
dungeon admission. The raw sidecars and instrumented emulator remain local on
the external disk.

## r26 cold-start transport receipt

A fresh cold-start run against the same authenticated US Track 02 and System
Card produced 161 raw-sector spans, 25 CD IRQ callbacks, two authenticated
CD→RAM receipts, 32 game-owned `$E009` dispatches and an observed transition.
The 65,536-row main-RAM sidecar contains 512 reads in `$2600-$27FF`, all zero
valued and owned by the `$CB22` initialization reader. This proves the
same-session transport boundary, but not the dynamic level/object consumer;
runtime `$2600` and `$C3A0` evidence comes only from the separate state-replay
witness below. Capture sidecars and the instrumented binary remain on the
external disk.

## r26 state-replay consumer boundary

An authenticated r26 state replay now has a stronger main-RAM consumer
witness: 65,536 reads, 311 reads in `$2600-$27FF`, 128 non-zero values, 311
runtime reads, 47 `$C3A0-$C429` reads and six distinct reader PCs. The receipt
still fails the `$2c54-$2c69` code-window check and its transition sidecar has
no CD-origin receipts or game-owned `$E009` dispatches. It is therefore
runtime-address evidence only; level/object, square/tile, VRAM/VCE, HUD, T700
and T900 publication remain fail-closed. The exact capture identity and
boundary are recorded in
`docs/source-lock/theron-disassembly/theron-runtime-spawn-capture.md`.

The extended bounded state trace (1,048,576 main-RAM rows) independently
retains 427 runtime `$2600-$27FF` reads, 147 non-zero values and 84
`$C3A0-$C429` reads across six reader PCs. Its sidecar MD5 is
`cae9aa15aef10bc9c88b7de891d34d8e`. The code-window check and same-session
CD-origin join are still absent, so this remains diagnostic runtime-address
evidence and does not authorize semantic publication.

## Runtime record-table witness

An authentic Mednafen savestate execution-window capture now identifies a
mutable ten-byte runtime record table. `$C9BD` derives a table base from
`$6000,X`; `$CB89` scans records at `$611D` in ten-byte steps; and `$CBCC`
copies `$2935–$293E` into `$611D–$6126`. `$CC4C` also reaches the existing
`$4667` helper during this path.

This is runtime consumer evidence, not a level/object claim. The savestate
does not contain a same-session CD-origin receipt, source LBA, or proven role
for the table. The production level/object, VRAM, and HuC6280-RAM gates remain
closed until one authenticated session joins Track 02 bytes, post-CD RAM,
executing PC/bank state, table mutation, and a reproducible gameplay
transaction. Full provenance is recorded in
`docs/source-lock/theron-disassembly/theron-runtime-record-table-consumer-20260814.md`.

The bounded receipt replay emits 4,096 rows. One recurring raw row,
`4080007098a8c8700020`, occurs byte-exactly at seven offsets in authenticated
US `TQUS02.bin`: `0x0b0eed`, `0x0faa0d`, `0x144a03`, `0x18da0d`, `0x1d7b7d`,
`0x2206ed`, and `0x26a85c`. This is raw source-byte overlap only: the
savestate replay has no same-session CD-origin receipt, so no level/object or
gameplay semantics are admitted.

## Track 02 map-directory boundary

The world handoff validates the complete authenticated Track 02 map directory
before replacing a dungeon bank. A zero or oversized map count, or a map whose
`x_dim + 1` / `y_dim + 1` exceeds Firestaff's fixed square grid, is rejected
without changing the previous bank. This protects the source-bound state
boundary; it does not claim the unresolved post-CD level/object consumer.

## Door state boundary

The runtime treats `LOCKED=6` as a sentinel state, not as a later opening
animation frame. The bounded passability range is
`QUARTER_OPEN..DESTROYED`; movement queries, movement mutation and
`door_open()` share that predicate. This prevents a locked door from becoming
passable through numeric state ordering. Source-authenticated key/object
consumption remains capture-gated.

## Teleporter failure boundary

`theron_v1_teleporter_resolve()` is transactional: an absent endpoint, cyclic
chain, unloaded destination or invalid coordinate returns `-1` without
publishing party or transition state. Movement now propagates that failure as
`THERON_MOVE_BLOCKED` and does not apply per-move effects. Only the verified
object-ID and Track 02 coordinate routes may publish a teleport destination;
this guard does not infer new dungeon semantics.

> **Status reviewed 2026-08-13.** The missing-endpoint regression is covered by
> the mechanics-hardening probe. Source-owned level/object consumers remain
> capture-gated.

## Stairs failure boundary

Movement queries and execution require the stairs destination level to be
loaded. If transition setup or execution fails, the result is
`THERON_MOVE_BLOCKED`; no party position, transition state or per-move effect
is published. This preserves the fail-closed boundary while dynamic
source-owned level loading and the original stairs consumer remain unresolved.

## Dungeon exit failure boundary

An exit is actionable only when `dungeon_complete` is true and transition
execution succeeds. Queries and movement both report `THERON_MOVE_BLOCKED`
otherwise, without applying per-move effects. This keeps quest completion and
next-dungeon source consumers behind their existing evidence gates.

## Pit failure boundary

On a source-authenticated level, a pit does not use the host fixture's damage
or stamina rules. Query, movement and the public pit handler remain blocked
until the original T700 pit consumer is joined to the source level/object
receipt. Synthetic fixture levels retain the existing probe-only behavior.

> **Historical status note (2026-08-13).** JP/US Track 02 identity and several loader
> receipts are real-data verified. Game-owned dungeon handoff, object/level
> semantics and bitmap/palette binding remain open. The verified startup
> boundary does not establish the Firestaff `$2600` consumer or gameplay
> semantics.

## Scope

**2026-10-31 capture boundary:** An isolated authentic JP
cold capture confirms that a four-second Button I hold on NEW GAME opens file
selection and a second four-second hold on FILE 1 enters the Akutuba story.
The later dungeon `.mc0` is an emulator snapshot, not BRAM. This visible result
does not join guest input to a game-owned CD loader or establish native
Firestaff timing/parity. The separate cold System Card RUN trace remains
System Card-only: it records the device callback byte and BIOS branch
`$E166->$E176`, but no confirmed game-owned handoff. See the
[source-locked title-action capture](../source-lock/theron-jp-four-second-title-action-capture-20261031.md),
[capture readiness](../theron/THERON_CAPTURE_READINESS.md), and
[input notes](../theron/theron_input.md). DMWeb provides retail edition and
manual references. Greatstone's Theron material covers a CSBWin
custom-dungeon conversion, not retail PC Engine data.

Theron's Quest is a PC Engine CD target. Firestaff accepts original Track 02
media through a strict CUE/BIN handoff and verifies known media identities. It
does not assume ISO-9660 files or create a directory from a disc image.

## Record-Based CD Layout

System Card access is record-based relative to a CD base. Official Hu7 layouts
compile record constants into the executable, so the final disc has no runtime
file directory to enumerate. Firestaff follows observed loader record handoffs
rather than filename scans.

The verified JP/US Track 02 chain is:

* `CD_EXEC` record `0x0003e7` into local RAM at `$4000`;
* a traced stage-two one-sector `CD_READ` into local RAM at `$3800`;
* record `0x0004df` for JP and `0x0004e0` for US;
* a payload beginning `BRK $ff` with a bounded `$0308` envelope.

The resulting 218-entry manifest is structural provenance only. It has no
object, level, palette, bitmap, or text meaning until loader control flow
proves that meaning.

## Startup, Levels, and Saves

M12-to-M11 receipts preserve CUE declarations, raw-sector form, known hash,
IPL, stage-two record, user-data span, header, and payload hash. Incomplete
bitmap or object-table evidence blocks title, Soul Room, Continue, and dungeon
entry rather than producing a synthetic route.

Level/object candidates are staged and committed atomically only when every
original-data receipt validates. Descriptor proximity and repeated byte shapes
are not semantic evidence.

The JP Track 02 champion cluster has a separate source receipt at raw offset
`0x0B3D98`. It validates eight newline/NUL-framed records against the JP BIN
identity and decodes the A–P nibble fields for HP, stamina, mana, attributes
and skill levels. This is data-format evidence only: the US BIN has no proven
equivalent text consumer, and portraits or live gameplay ownership are not
inferred from the JP records.

SRM discovery validates gzip framing, optional header fields, CRC32, and ISIZE.
Opaque original bodies remain unavailable until their layout is correlated with
evidence. Firestaff-native export is no-replace atomic, protecting original
Save Disk artifacts. Continue itself is transactional and carries the consumed
media route mask, checksum, and selected level bank.

## Multi-Level Object Table and Progression

Track 02 object-table decode has been extended from level-0/32x27-only to
every level of a dungeon: `theron_v1_track02_read_object_table()` bounds
records against the real per-dungeon level count
(`0..THERON_MAX_LEVELS_PER_DUNGEON-1`), and
`theron_v1_track02_decode_dungeon_level_object_table()` extracts one level's
records from a full-dungeon buffer.
`theron_v1_world_apply_track02_object_table_for_dungeon()` routes decoded
records to every loaded level of a dungeon. Two object kinds carry decoded
fields: `THERON_OBJTYPE_SOUND` (ambient sound ID) and `THERON_OBJTYPE_PIT`
(pit records own their grid position). The authenticated stream does not yet
bind stairs direction, target level or target coordinates, so source-loaded
stairs remain blocked rather than using the former host `+/-1`/same-cell
model. Only separately proven teleporter and quest-complete transitions may
publish a destination.

## Verification

```bash
cmake --build build --target firestaff_theron_v1_track02_ipl_loader_probe \
  firestaff_theron_v1_track02_level_handoff_probe \
  test_theron_v1_startup_save_resume_pc34 --parallel

FIRESTAFF_THERON_TRACK02_US_BIN="/path/to/us-track02.bin" \
FIRESTAFF_THERON_TRACK02_JP_BIN="/path/to/jp-track02.bin" \
  ./build/firestaff_theron_v1_track02_level_handoff_probe
```

Open technical work remains semantic binding for later loader records, object
tables, non-startup levels, original SRM bodies, and packaged-app capture.

## Dungeon Text Boundary

The seven US Track 02 dungeon-text spans are retained directly from the real
disc data. Firestaff verifies their source word counts and diagnostic
terminator counts in a release-build-safe regression, but publishes none as
world or UI text: every span has unresolved five-bit control glyphs. A
cross-check against DMBuilder's source confirms the same offsets and sizes,
not the PC Engine renderer or its control-code semantics. A future text
route requires an executing HuC6280 consumer plus a source payload join; host
text and guessed scroll markup are deliberately excluded.

For strict CUE/record handling and Stage 2/3 receipts, see [Theron's Quest
Track 02 Internals](Therons-Quest-Track02-Internals.md).
