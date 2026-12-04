# Theron reference-capture runbook

This page records the supported boundaries for local Theron reference
captures. Firestaff itself runs Theron in its native C/SDL runtime; Mednafen
and disassembly tools are diagnostic references only. Keep authentic game
media, System Card firmware, save states, captures, emulator builds and trace
sidecars outside the repository.

## Current status

The 2026-12-04 evidence update includes three-loop native real-media
regressions for regional Track 02 loading and selected JP/US input routes, in
addition to the delayed-door target identity regression. It also includes JP
PCE Fast cold traces and state-only skill-memory observations. The latter
remain reference evidence:
the cold wrapper has not accepted a game handoff, the observed TAI transfer
buffer has no established semantic meaning, and the skill reads are not joined
to XP or a rank consumer. The native start pose is also still a fallback and
is not admitted as retail provenance. Use the linked reports below only for
their stated scope.

A separate 2026-12-04 generated-state direction probe also verified three UP
and three DOWN controller polls. Only the UP traces reached the observed
`$D334`/`$D534` route and wrote `$C8`; this does not establish input causality,
memory meaning, cold-loader provenance, or native parity. See the
[directional trace report](../source-lock/theron-disassembly/theron-jp-d334-c8-direction-state-only-20261204.md).

Use the [capture-readiness record](THERON_CAPTURE_READINESS.md) for the
current native/runtime boundary and source-locked capture evidence. The
[real-data inventory](THERON_REALDATA_INVENTORY.md) lists the verified Track
02/19 identities and loader constraints. The
[input guide](theron_input.md) documents Firestaff's native keyboard and
mouse controls.

For frame-aligned PCE Fast VDC/VCE/SAT and rendered-surface snapshots, follow
the [exact-frame snapshot guide](THERON_EXACT_FRAME_SNAPSHOT.md). It documents
the instrumenter, wrapper option, bundle format, and evidence limits.
The latest aligned Japanese Rev. 1 cold capture visibly contains a
corridor-like scene and status/control graphics in the PCE display rectangle;
its wrapper rejected the game handoff, so its gameplay meaning remains
unverified. See the [run 1 source-lock report](../source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-cold-capture-run1-20261203.md).
Follow-up cold run 11 reproduced the same frame data and retained the main-RAM
consumer stream through a later event boundary. It narrows the observed
`$20C9` read window but does not bind the field to a unique Track 02 source
copy or establish gameplay semantics; see the [run 11 report](../source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-consumer-run11-20261203.md).

Cold run 14's opt-in `$D365` follow trace joins `$20C9=$02` to the
`CMP #$FF` flags and not-taken `$D36B` successor in one shared event stream;
the wrapper and three repeated verifier loops passed that join. Handoff was
rejected because BIOS `$E11D`, CD IRQ, game dispatch and loader TII were
absent. See the [run 14 report](../source-lock/theron-disassembly/theron-jp-d365-follow-cold-run14-20261203.md)
and [tool contract](../source-lock/theron-disassembly/theron-jp-d365-follow-trace-tool-20261203.md).

State-only probe 17 pairs an authentic JP skill-screen frame at frame 350 with
a frame-340 instruction trace. The image shows four Apprentice labels; the
trace records the `$D588` helper twice and `$D534` storing `$06` to `$C8`.
Neither the captured instructions nor the display establish XP linkage,
memory transaction provenance, a cold handoff, or native parity. See the
[probe 17 source-lock report](../source-lock/theron-disassembly/theron-jp-skill-display-state-probe-20261203.md#follow-up-same-run-frame-and-instruction-window-probe-17).

Probe 18 adds a complete targeted read stream for physical BaseRAM
`$1F0E1C-$1F0E7A`, paired with the same frame-350 snapshot and a bounded
frame-340 instruction window. It joins two `$D588` reads at `$2E7A` and two
`$D59F` reads at `$2E1C` to their instruction fetches. The full RAM stream
still caps at an unrelated offset, and the state-only result does not identify
XP fields, code-copy ownership, or cold handoff. See the [probe 18 report](../source-lock/theron-disassembly/theron-jp-skill-display-memory-trace-probe18-20261203.md)
and its [verifier](../../scripts/verify_theron_skill_display_memory_trace.py).

The authentic USA standard-PCE save-state map comparison is documented in the
[US state-map source lock](../source-lock/theron-us-authentic-standard-pce-state-map-binding-20261101.md).
It verifies saved CD-RAM page mapping only; it does not replace a cold capture
or prove the active map and tile consumer.

The cold JP reference route needed a four-second RUN hold at the System Card
prompt. A separate authentic capture confirms four-second Button I holds on
NEW GAME and FILE 1 enter the Akutuba story. Its `.mc0` snapshot is not in-game
BRAM; the captured 2 KiB BRAM remains identical to the known empty JP slot.
Firestaff applies a verified three-second host-side hold for native title
accept/action inputs; whether that timing matches retail remains unverified.
US title-action timing and positive JP progress saving also remain unverified.
See the
[source-locked title-action capture](../source-lock/theron-jp-four-second-title-action-capture-20261031.md)
and [empty-BRAM boundary](../source-lock/theron-original-backup-ram-body-layout-2026-09-23.md).

The latest PID-bound cold JP diagnostic reached only the System Card poll: all
15 requested host presses were observed, including active-low RUN and Button I
masks, but no game-owned poll, verified `$E11D` handoff, CD IRQ, or authenticated
CD-to-RAM receipt was captured. Its exact-LBA 3674 sidecar contained only a
header, and the wrapper rejected the run at timeout. This does not establish
that the sector is absent from a successful load. See the
[capture report](../source-lock/theron-jp-lba3674-pid-input-cold-capture-20261101.md).

## Capture requirements

- Start from authentic, hash-verified regional media and retain the CUE/BIN
  ownership and sector mapping used by the capture.
- Use an isolated emulator profile and output directory. Never point captures
  at Firestaff's save directory or modify source media.
- Record whether the run is cold or loaded from a save state. State loading
  bypasses the CD-to-RAM transfer that populated data already present in the
  saved state. Assess any later observed transfer separately.
- Keep input scripts, guest reads, RAM/VRAM/VDC/VCE observations and presented
  frames in one session when making an action or renderer claim. Label an
  unjoined observation as a boundary, not parity evidence.
- When a visual observation must align with CPU or input traces, request an
  exact-frame snapshot using the [snapshot guide](THERON_EXACT_FRAME_SNAPSHOT.md).
  The snapshot remains emulator evidence and does not by itself establish
  gameplay semantics or native parity.
- Do not derive production tile mappings, hitboxes, movement semantics or
  screenshots from synthetic fixtures or a blocked-wall state.

## Diagnostic tooling

Capture tooling may build instrumented Mednafen outside the repository and
run bounded trace verifiers. The resulting binary and traces are not runtime
dependencies and do not prove game semantics by themselves. Consult the
dated reports linked from [capture readiness](THERON_CAPTURE_READINESS.md)
for exact options, hashes and result scope; machine-specific retired paths
are intentionally not reproduced here.

The live-capture wrapper enforces an aggregate output budget of 1 GiB by
default. `THERON_CAPTURE_MAX_OUTPUT_BYTES` can set a positive limit from 1 MiB
through 1 TiB. The watchdog totals regular files with the configured trace
prefix and any separately configured `$23AD` trace; if the budget is exceeded,
it stops only that capture process group, leaves a `.output-budget-exceeded`
receipt, and rejects the package. This byte cap complements the wall-clock and
per-trace row limits; it does not make a truncated capture admissible.

Greatstone's Theron material concerns CSBWin custom-dungeon conversion and is
not PC Engine retail game data. DMWeb supplies edition and manual context.
Neither reference substitutes for authentic PCE input, state or display
evidence.
