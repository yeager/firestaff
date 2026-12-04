# Parity Evidence

> **Theron section reviewed 2026-12-04.** The evidence is cross-game and bounded. A green
> parser or fixture test is not automatically a real-media runtime claim.

## What Are Pass Documents?


The `parity-evidence/` directory contains source-lock evidence documents, each named `pass{NNN}_{description}.md`. Each document anchors a specific behavioral claim to:

1. A reference source location (ReDMCSB function/file/line or skproject symbol)
2. A binary offset or data table in the original executable
3. A runnable verification path (test binary or probe command)

Pass documents are numbered sequentially. The repository currently contains
thousands of checked-in evidence documents; use `git ls-files
parity-evidence/ | wc -l` when an exact local count is needed.

## Purpose

Source-lock evidence serves three functions:

- **Proves parity**: documents that Firestaff's implementation matches the original engine's behavior at a specific decision point
- **Prevents regression**: each pass document names a test that can be re-run to verify the claim still holds
- **Records provenance**: captures exactly which reference source location or binary offset justifies each implementation choice

## Structure of a Pass Document

A typical pass document contains:

```markdown
# pass{NNN}: {title}

## Claim

{What this document proves}

## Source Reference

{ReDMCSB file:line, skproject symbol, or binary offset}

## Evidence

{How the claim was verified — binary analysis, source comparison, test output}

## Verification

{Exact command to re-run the proof}
```

## Categories

### DM1 PC34 Compatibility (`*_pc34_compat.md`)

764 documents covering:
- Viewport wall/door/ornament routing
- Movement completion matrix
- Inventory slot placement and drag/drop
- Combat timelines
- Champion panel material
- Original-transcript capture gates
- Creature info table decode (G0243)

### CSB PC34 Compatibility

Documents covering DSA opcode core, startup presentation, entrance/credits, HUD, viewport geometry, thing/sensor runtime, combat, saves, and media.

The native Atari STX route additionally has a real-media M12→M11 proof for
the 50 Hz `ANIMATE.SCR`/`ANIMATE.DAT` title cadence, FTLCODE handoff and first
runtime HUD/viewport frame. This is bounded startup evidence, not a claim of
full campaign parity.

Its native Enter/Accept command reaches that authenticated FTLCODE handoff;
CSB `--platform pc` instead fails closed before selecting media, since no
original DOS/PC edition exists.

For CSB Amiga, the F0107 wall-ornament route now applies the original MEDIA720
scale selection and resolves type-0/type-7 placement anchors from authentic
Amiga Graphics.DAT item C696. Focused real-data checks confirm the parser and
selected anchors; they do not confirm framebuffer placement, palette/light
parity, inscription readability or the separate floor-trapdoor renderer.
See [the CSB evidence ledger](../../TODO-csb.md) for the exact boundary.

### DM2

Documents covering GDAT material families, G1 record graphs, creature occupancy, combat drops, sound decode.

The authentic Amiga archive route additionally verifies its source-clipped
RAW4 CHARSHEET frame (121×72 to 119×70) through the native GDAT/palette path.
This is bounded inventory evidence, not full Amiga campaign parity.

**Earlier JP bootstrap-follow capture (2026-12-01):** the v6 target trace reached its 8,192-row cap in BIOS code at `$FCC2`, after passing `$4046`. Its 2,081 windows with logical PCs in `$4000-$40E3` match authentic JP Track 02 bytes and MPR2 mapping; the verifiers passed three loops. The 65,536-row bootstrap trace also reached its cap. No `$E209` or `$E11D` was observed, and the wrapper rejected the run at its launch gate before checking scripted-input consumption. This establishes only a longer source-matched bootstrap prefix. See the [v6 capture report](../source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md).

### Theron's Quest

**Authentic JP frame-3800 consumer trace (2026-12-03):** cold run 11
reproduced the earlier surface and PCE device-state payload hashes. Its
main-RAM trace retained 13 reads of `$20C9`; the last was at shared event
4,918,280, 85 event numbers before the frame-3800 snapshot, with no later
`$20C9` read in the retained trace. The `$D365` code window appears at seven
raw Track 02 locations, so loaded-copy identity and `$C9` semantics remain
unknown. The wrapper still reports a missing transition. This is bounded
reference-emulator evidence, not gameplay or native parity. See the [run 11
report](../source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-consumer-run11-20261203.md)
and [exact-frame guide](../theron/THERON_EXACT_FRAME_SNAPSHOT.md).

Authentic cold run 14 used the `$D365` observer to join `$20C9=$02`,
`CMP #$FF`, and the not-taken `$D36B` successor; the wrapper and three
repeated verifier loops passed. The wrapper rejected the full handoff because
BIOS `$E11D`, CD IRQ, game dispatch and loader TII were absent. This is
reference instruction/operand evidence, not gameplay or native-parity
evidence. See the [run 14 report](../source-lock/theron-disassembly/theron-jp-d365-follow-cold-run14-20261203.md)
and [tool contract](../source-lock/theron-disassembly/theron-jp-d365-follow-trace-tool-20261203.md).

**Latest cold D334 consumer trace (2026-12-03):** authentic JP UP run 8 uses the V5 observer and direct-write hook to join the taken `$D52C BNE $D534`, `$D534 STA $C8` fetch with A=`$FF`, the direct BaseRAM receipt at logical `$00C8` / physical `$1F00C8`, and expected `$D536` successor (shared events 1424716–1424719). It ended `d4ec_descriptor_d534_store_dispatched route=bcc_direct`. All 24 inputs were read at following controller polls; this does not prove input causality. BIOS `$E11D`, CD IRQ, complete dynamic CD-to-RAM receipts (256 authenticated receipts were available), and an accepted transition remain absent. The trace does not identify a unique source copy or establish gameplay effect or native parity. A follow-up opcode audit found SET `$F4` directly reads `HU_Page1[HU_X]`; a capture-only hook and fixture now cover that path. Run 12 hit the 1,048,576-read ceiling before its retained `$D534` writes. Run 13 ended before its `$D534` writes. Run 14 used the SET `$F4` hook in a 600-second authentic capture. Its exact-range sidecar retained the initial `$1F00C8` read only, stayed untruncated, and recorded no later read through the final `$D534` write at event 4,539,519. Broad consumer tracing separately truncated at unrelated offset `$0241`. This is bounded negative evidence for this capture and route only. See the [run 14 report](../source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run14-20261203.md), [run 13 report](../source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run13-20261203.md), and [run 12 report](../source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run12-20261203.md). See the [run 8 report](../source-lock/theron-disassembly/theron-jp-d334-cold-up-run8-20261203.md), [D4EC disassembly](../source-lock/theron-disassembly/theron-jp-d4ec-cold-callee-disassembly-20261203.md), and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

**JP directional state-only comparison (2026-12-04):** three UP and three
DOWN-control replays from the same emulator-generated state verified the
scheduled polls at `$44C1`. The UP traces followed the D334 V5 route through
`$D534` and wrote `$C8`; the controls did not. The state remains rejected by
the normal inspector, and the wider consumer stream truncated at `$00D4`.
This input-associated difference does not establish causality, `$C8` meaning,
cold source handoff, visible movement, or native parity. See the
[directional trace report](../source-lock/theron-disassembly/theron-jp-d334-c8-direction-state-only-20261204.md).

**Cold first-person input poll receipt (2026-12-02):** three authentic JP Rev. 1 cold PCE Fast loops verified all 23 scripted events against following controller reads, including four non-System-Card witnesses at `$44C1/$44D2` game-region sites. This verifies polling only, not a complete handoff, gameplay effect, or native parity. The zero-preview state remains rejected by default. See the [poll receipt](../source-lock/theron-disassembly/theron-jp-first-person-cold-input-poll-receipt-20261202.md).

**Authentic JP System Card operand recapture (v2, 2026-12-02):** three verifier loops passed for 1,237 `$E1C2` comparisons and 74 corrected `$E1E8` pointer reads. The full capture wrapper rejected the run after 8 of 11 planned inputs; no game handoff or gameplay is claimed. See the [v2 report](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-v2-capture-20261202.md).

**Map-reader source verifier correction (2026-12-02):** source windows are matched only within hash-authenticated MODE1/2352 user-data payloads, and cross-payload windows are rejected. Three TRV2 loops using authentic JP Track 02 revalidated the reported 7/7/6 candidates. This does not identify a loaded occurrence or prove gameplay. See the [projection report](../source-lock/theron-disassembly/theron-jp-map-reader-payload-projection-verifier-20261202.md).

**State-only pointer/input follow-up (2026-12-02):** three mouse replays and a Button I replay recorded scripted device input against an emulator-generated state. Their pointer sidecars reached the 20,000-event cap; `$D1BE/$D1DD` read streams were identical across the different scripts, and no `$D515->$D530->$D588` path was observed. This does not establish pointer coordinates, click actions, gameplay, or native parity. See the [capture report](../source-lock/theron-disassembly/theron-jp-state-only-pointer-input-follow-up-20261202.md).

The latest System Card operand audit found that opcode `B2 EC` at `$E1E8` is
HuC6280 `LDA ($EC)`, without Y indexing. The 74 scan rows reported in run 2
and callback run 1 used `pointer + Y` and remain invalid. The corrected v2
observer, verifier, and negative fixture use the pointer address. An authentic
recapture passed three verifier loops for 1,237 `$E1C2` comparison joins and
74 `$E1E8` pointer reads. The full capture wrapper rejected that run after 8
of 11 planned inputs; no game handoff or gameplay is established. See the
[v2 capture report](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-v2-capture-20261202.md),
[run 2 report](../source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md),
and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

The 2026-12-02 JP r21 state-only report records passing bounded BIOS-helper and guest-input checks but rejects the package for missing media identity, cold source traces, map-reader context, and paired VDC/VCE frame evidence. It does not establish gameplay or native parity. See the [r21 report](../source-lock/theron-disassembly/theron-jp-state-only-r21-consumer-capture-rejected-20261202.md).

The 2026-12-02 US standard-PCE state-only source-map report records an isolated run summary for three instruction windows. Each 64-byte window has seven repeated raw Track 02 candidates, independently rechecked against the authentic source image. Runtime logs are unavailable locally and both cold-capture packages were rejected; this does not establish gameplay or native parity. See the [source-map report](../source-lock/theron-disassembly/theron-us-map-reader-consumer-instruction-source-map-20261202.md).

Three r22 state-only PCE Fast replay loops passed the then-current opt-in
map-reader consumer-context verifier against hash-authenticated JP Track 02.
Each loop retained `$5999`, `$599D`, and `$C208` without per-PC truncation and
reported the same repeated source candidates; both scripted inputs were read
at `$44C1`. A later source-only check revalidated the reported candidates
inside sector payloads; the original runtime traces were not rerun with the
hardened verifier. The emulator-generated state remains rejected by the
Firestaff inspector, the broader main-RAM trace hit its cap, and no cold-loader,
selected source occurrence, or gameplay semantics are established. See the
[r22 report](../source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md),
[projection report](../source-lock/theron-disassembly/theron-jp-map-reader-payload-projection-verifier-20261202.md),
[capture readiness](../theron/THERON_CAPTURE_READINESS.md), and
[verifier](../../scripts/verify_theron_map_reader_consumer_context.py).
The 2026-12-04 diagnostic re-read additionally located the source span in HuC
CD RAM bank `$74` and recorded unlabelled BaseRAM bytes `$40/$41 = $02/$03`;
it does not establish a loaded source occurrence, pose semantics, or gameplay.
See the [diagnostic note](../source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md#follow-up-diagnostic-state-inspection-2026-12-04).


Documents covering Track 02 IPL/stage-two handoff, the authentic JP Rev 1
MODE1/2352 initial Akutuba runtime handoff, level envelope and multi-level
object tables. The JP runtime proof is bounded; it does not claim later-level
or full gameplay parity.

The same authentic Track 02 data is also bound by a source-only public
consumer to all seven campaign dungeons (34 maps and 2,269 linked source-object
records), including Drator/dungeon 2 (eight maps and 291 records). The separate
world ledger retains 2,266 ground-reference occurrences. The Japanese CUE
projection is byte-matched against its raw BIN source after INDEX 01 and uses
the same JP decoders. This deliberately does not infer transition,
presentation, AI, combat or item-action semantics.

A state-only JP r20 reference replay passed both scripted input reads and
joined all 90 `$AEC0-$AEC2` scratch reads to their latest preceding writes.
Three analyzer invocations produced identical output. The capture package
was rejected because indexed `$40E1` was absent; these bounded joins do not
prove active-map selection, pose, movement, or rendering. See the [r20 report](../source-lock/theron-disassembly/theron-jp-map-reader-caller-scratch-observer-20261202.md).

The December 1 authentic JP cold capture enabled the exact-LBA 3674 filter but
was rejected before `$E11D`; it recorded no matching sector read or
authenticated CD-to-RAM receipt. Its capped System Card trace shows `$90`
recurring between `$C8`/`$D0`; the BIOS `$D0` path copies a queued byte from
`$224C,X` to `$1801`, but the command meaning remains unknown. A new
source-verified `boot-exchange` filter records X and validates the indexed
read/write pair on a cold authentic capture with 122 paired accesses; the
capture still stopped before `$E11D` and a game-owned poll. See
the [cold capture report](../source-lock/theron-disassembly/theron-jp-active-map-cold-capture-20261201.md)
and [exchange analysis](../source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md).

The earlier schema-v2 System Card decision capture hit its 8,192-row cap and
observed `$E206` once, with no `$E209` or `$E11D`. A later schema-v3 trace
completed uncapped at 3,893 rows across 16 PCs. The separate v6 capture had
3,955 decision rows but still lacked `$E209`/`$E11D`; a return-follow package
failed the frame-2,880 guest-input gate.
The logged P field cannot resolve the lazy N/Z outcomes at `$E1C4/$E1EA`. An
opt-in bounded sidecar records actual successors and joins them to
source-checked decisions. Run 7 exercised the narrow scope against authentic
media: its 1,311 decision/successor rows passed their join verifier and all 11
scripted inputs were read by System Card polls. No game-owned poll or `$E209`/
`$E11D` handoff was observed. The earlier capped captures are historical; the current
gate is a game-owned poll plus verified handoff. Separately, a three-loop static
alias audit found candidate-relative JP `$5B62`/`$5B8D`/`$CF7B` and US raw
projections vary across dungeon copies, without binding live helpers. XP-to-rank
remains open; see the [candidate and alias report](../source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md)
and the [v6 capture report](../source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md).

The System Card decision trace includes source-byte checks for the
`$E166/$E168/$E16B` branch, `$E174` return, and service checks through `$E209`.
The earlier schema-v2 capture hit the 8,192-row cap after `$E206`; the later
v6 run passed a separate decision sidecar at 3,955 rows without truncation. It still
observed no `$E209` or `$E11D`, and did not pass guest-input verification. See
the [historical rejection report](../source-lock/theron-disassembly/theron-jp-syscard-decision-v2-cold-capture-20261201.md)
and [decision trace analysis](../source-lock/theron-disassembly/theron-jp-syscard-command-exchange-analysis-20261201.md).

A later 22-event JP cold replay used a clean upstream Mednafen 1.32.1 PCE Fast
build. Its bounded decision, bootstrap, and C852 validators passed; the
bootstrap/target traces reached their 65,536/128-row caps. The input verifier
still found no controller-port read exposing the frame-2,880 mask before the
next event, and the launch verifier found no `$E11D` branch. Later
`$44C1/$44D2` reads expose mask `0001` in the polling window but do not fill
the missing frame-2,880 read or establish a downstream consumer. This attempt
adds no guest-input-consumption or gameplay evidence. See the
[input replay report](../source-lock/theron-disassembly/theron-jp-boot-exchange-input-replay-20261201.md).

The December 1 rank-capture work source-anchors US/JP static evaluator
candidates and adds an opt-in bounded PCE Fast instruction/MPR trace for
those entries. Three JP save-state autoload loops on December 3 observed active
mapped Theron/Stage-2 selector execution and controller polls, but no complete
candidate window and no same-run Track 02 source-occurrence binding. The next
state-only probe should operate the in-game status/skill display and capture
candidate execution, helper returns, and the rank consumer. Native XP-to-rank
derivation remains unimplemented. Two US cold retries stop
before `$E11D`, and the scripted replay does not pass its Button I guest-read
check. See the [candidate analysis](../source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md),
[JP state-autoload capture](../source-lock/theron-disassembly/theron-jp-skill-rank-autoload-state-capture-run1-20261203.md),
[trace-tool contract](../source-lock/theron-disassembly/theron-skill-rank-runtime-trace-tool-20261201.md)
and [capture readiness](../theron/THERON_CAPTURE_READINESS.md).

### Nexus

Documents covering DGN geometry, MNS materials, Structure2/3, PRS3 topology,
SAL/MAP audio, SLEV scripts and retail CUE→BIN CDDA source ownership. The
CDDA evidence binds media only; native decoding/playback remains unproven.

The captured NBG1 receipt proves an enabled 256-colour bitmap layer, BMPNA
palette bank 0 and hardware scroll origin `(0,0)`. It is intentionally not a
retail asset-to-VDP join; STABG stays no-draw until that separate proof exists.
The full 512×256 indexed NBG1 span and its 256-entry CRAM are also decoded
from that authentic capture in native code, but remain capture-only evidence.

The 2026-10-27 English-version cold-boot receipt verifies a Ymir reference
checkpoint at the native three-choice title menu. Replaying the captured
same-frame display state produces an image that matches the screenshot
pixel-for-pixel. The source join has 126 informative byte matches among 137
textured draws; 11 zero-filled spans are excluded. This is partial source
provenance and emulator evidence, not Firestaff menu-rendering, input or
playable-game evidence. See the [English cold-boot receipt](../nexus/nexus_startup.md#english-cold-boot-reaches-the-native-title-menu-2026-10-27).

The 2026-09-04 `nexus-title-end-to-end-r6` session adds one hash-bound execution
window for retail disc identity, the exact 17,408 Track 1 FIFO words belonging
to `TITLE.BIN` LBAs 6039–6055, 7,904 CD-labelled writes into the bounded title
Work-RAM lane, all 31,616 frame-12596 instruction reads, their matching VDP2
writes/writer registers, and ten contiguous frames (12590–12599) containing
VDP1 registers/VRAM/both framebuffers plus VDP2 registers/VRAM/CRAM. Across
those frames the receipt observes five VDP2 register states, two VDP2 VRAM
states, five CRAM states, eight VDP1 VRAM states and four VDP1 framebuffer
states. This closes the observed Work-RAM-to-VDP2 value transport in the same
session. It does not assign that corridor to MAPD: MAPD begins at LBA 6063,
outside the authenticated 6039–6055 producer extent. MAPD transformation and
display ownership therefore remain fail-closed. A separate PC-filtered
producer receipt now proves MAPD/palette CD→RAM ownership: LBAs 6063–6088 map
contiguously to `0x060b7d80–0x060c4d7f`, placing MAPD at `0x060b7ff8` and its
palette at `0x060c0c4c`. Authenticated capture r27 closes the palette half of
the consumer boundary in the same frame: retail PC `0x060856ec` reads those
32 bytes with physical destination `0x25f00400`, and the paired VDP2 trace
writes the exact words to CRAM `0x100400–0x10041e` at absolute frame 12592.
The capture manifest hash-binds the read/register/write sidecars and complete
VDP1/VDP2 hardware state. The follow-up r33 receipt closes the MAPD transfer:
N/E/X/U/S are selected at absolute frames 13294, 13334, 13375, 13415 and
13455, then 17,920 big-endian words match the five real 64×28 planes exactly
at VDP2 VRAM `0x05c000–0x05dbff`. The fail-closed verifier binds the retail
Track 1 member, cached SH-2 selector trace, VDP2 writer trace and raw state to
their manifest hashes. Firestaff's bounded MAPD asset presentation consumes
the same admitted MAPD/TITLE.CG plane and palette corpus; this does not promote
the separate Saturn menu, HUD or dungeon compositors, whose material ownership
remains fail-closed.

## Naming Convention

```
pass{NNN}_{game}_{version}_{feature}_{suffix}.md
```

- `{NNN}`: sequential pass number (e.g., `1101`)
- `{game}`: `dm1`, `csb`, `dm2`, `theron`, `nexus`
- `{version}`: `v1` (V1 compatibility layer)
- `{feature}`: descriptive feature name in snake_case
- `{suffix}`: typically `pc34_compat` for PC 3.4 compatibility claims

## What Pass Documents Are Not

- They are **not** design documents or specifications
- They are **not** test plans (the tests exist independently)
- They do **not** substitute a synthetic capture for original evidence
- They do **not** claim completeness — each document covers one specific point

## Verification

To verify all pass documents' associated tests:

```bash
ctest --test-dir build -j4
```

Individual pass documents name their specific verification command in the `## Verification` section.
