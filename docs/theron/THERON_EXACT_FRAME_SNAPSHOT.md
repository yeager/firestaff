# Theron exact-frame reference snapshots

## Purpose and evidence boundary

The live-capture wrapper can request one PCE Fast snapshot at an exact
rendered frame. The observer runs immediately after `VDC_RunFrame` and records
the emulator's VDC, VCE, SAT, and rendered surface state alongside the
scripted-input frame and shared trace event sequence. This lets a later
analysis align display state with CPU, CD, and input traces from the same
session.

These are reference-emulator observations. They do not prove that the game
entered a dungeon, identify tile or object meanings, or establish native
Firestaff parity. Keep the instrumented emulator, authentic media, firmware,
captures, and generated snapshots outside the repository. Never substitute
synthetic maps or guessed tile mappings for missing authentic evidence.

## Requesting a snapshot

Use the existing [live Theron capture wrapper](../../scripts/capture_theron_mednafen_live_trace.sh)
with PCE Fast, a scripted input timeline, and a fresh trace/output prefix. Set
`THERON_CAPTURE_PCE_FAST_FRAME_SNAPSHOT_FRAME` to a decimal frame number from
1 through 10,000,000 before invoking the wrapper:

```bash
export THERON_CAPTURE_PCE_FAST_FRAME_SNAPSHOT_FRAME=3800
scripts/capture_theron_mednafen_live_trace.sh
```

The example assumes the other required wrapper settings are already configured.
Use an authenticated session-specific input plan. The target frame must be
reached by the scripted input timeline. The wrapper rejects this option for
other modules or without scripted input, refuses to overwrite any member of
the snapshot bundle, and checks that the rendered frame equals the input-script
frame.

The selected Mednafen PCE Fast source must first contain the trace shared-event
sequence and scripted-input frame hooks, then be instrumented with:

```bash
python3 scripts/instrument_mednafen_theron_pce_fast_frame_snapshot.py \
  /path/to/mednafen/source
```

The instrumenter is count-checked and idempotent. Build the diagnostic binary
outside the Firestaff checkout and point the capture wrapper at it using its
normal `MEDNAFEN_BIN` setting. This hook is capture tooling only; it does not
change the Firestaff runtime.

## Bundle format

The wrapper writes files beside the trace using the suffix
`.pce-fast.frame-N`:

| Suffix | Contents |
| --- | --- |
| `.vram` | 32,768 little-endian 16-bit VDC VRAM words (65,536 bytes) |
| `.sat` | 256 little-endian 16-bit SAT words (512 bytes) |
| `.vce` | 512 little-endian 16-bit VCE palette words (1,024 bytes) |
| `.vdc-state` | Registers in the existing `FIRESTAFF_THERON_VDC_STATE_V1` format |
| `.surface` | Visible rendered pixels, row-major, without pitch padding |
| `.receipt` | Frame, input-frame, event sequence, CPU timestamp and surface metadata |

The receipt records pixel width, height, pitch in pixels, bytes per pixel,
pixel-format tag, and display rectangle. The `.surface` bytes use the
emulator's native pixel representation; consumers must use the recorded
format metadata rather than assume RGB ordering. The observer creates files
exclusively and writes the receipt last. The wrapper validates artifact
sizes, frame alignment, and required receipt fields, then records SHA-256
hashes in the capture transition receipt. A missing receipt or failed
validation means the bundle is incomplete.

## Verification state

The hook was compiled in an isolated PCE Fast Mednafen build on TRV2. A
successful authentic capture and semantic interpretation are still required
before using any snapshot as game-state evidence. Record the capture ID,
authentic media identity, input plan, wrapper receipt, snapshot hashes, and
all trace joins in a dated source-lock report. Keep negative or unjoined
observations explicitly bounded to that capture.

See the [Theron capture runbook](THERON_MAC_SDL_MEDNAFEN_LOCAL.md),
[capture readiness record](THERON_CAPTURE_READINESS.md), and
[source-locked disassembly reports](../source-lock/theron-disassembly/).
