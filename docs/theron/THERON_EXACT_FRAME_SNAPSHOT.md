# Theron exact-frame reference snapshots

## Purpose and evidence boundary

The live-capture wrapper can request one PCE Fast snapshot at an exact
rendered frame. The observer runs immediately after `VDC_RunFrame` and records
the emulator's VDC, VCE, SAT, and rendered surface state alongside the
scripted-input frame and shared trace event sequence. This lets a later
analysis align display state with CPU, CD, and input traces from the same
session.

These are reference-emulator observations. They do not prove that the game
completed its retail handoff, identify active-map or party-pose state, establish
tile or object meanings, or prove native Firestaff parity. A dungeon-like
scene in a frame is a visual observation, not a substitute for those joins.
Keep the instrumented emulator, authentic media, firmware, captures, and
generated snapshots outside the repository. Never substitute synthetic maps
or guessed tile mappings for missing authentic evidence.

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
sequence and scripted-input frame hooks. The standard
`scripts/build_mednafen_theron_irq2_trace.sh` builder applies the one-shot frame
snapshot instrumenter automatically when building PCE Fast with snapshot or
trace support enabled. The instrumenter is count-checked and idempotent. For a
standalone build outside that standard builder, apply it manually:

```bash
python3 scripts/instrument_mednafen_theron_pce_fast_frame_snapshot.py \
  /path/to/mednafen/source
```

Build the diagnostic binary outside the Firestaff checkout and point the
capture wrapper at it using its normal `MEDNAFEN_BIN` setting. This hook is
capture tooling only; it does not change the Firestaff runtime.

## Bundle format

The wrapper writes files beside the trace using the suffix
`.pce-fast.frame-N`:

| Suffix | Contents |
| --- | --- |
| `.vram` | 32,768 little-endian 16-bit VDC VRAM words (65,536 bytes) |
| `.sat` | 256 little-endian 16-bit SAT words (512 bytes) |
| `.vce` | 512 little-endian 16-bit VCE palette words (1,024 bytes) |
| `.vdc-state` | Registers in the existing `FIRESTAFF_THERON_VDC_STATE_V1` format |
| `.surface` | Full surface rows, row-major, without pitch padding |
| `.receipt` | Frame, input-frame, event sequence, CPU timestamp and surface metadata |

The receipt records pixel width, height, pitch in pixels, bytes per pixel,
pixel-format tag, and display rectangle. The `.surface` bytes use the
emulator's native pixel representation; consumers must use the recorded
format metadata rather than assume RGB ordering. Treat only the recorded
display rectangle as active PCE output; pixels outside it are not evidence of
game display content. The observer creates files
exclusively and writes the receipt last. The wrapper validates artifact
sizes, frame alignment, and its required receipt fields, then records SHA-256
hashes in the capture transition receipt. Consumers should also check the
recorded pixel-format and display-rectangle metadata before interpreting the
surface. A missing receipt or failed wrapper validation means the bundle is
incomplete.

## Verification state

The hook was compiled in an isolated Mednafen build with both PCE and PCE Fast
enabled on TRV2. Authentic run 1 produced a size-checked, frame-aligned bundle
from Japanese Rev. 1 media. Its display rectangle contains a corridor-like
scene and status/control graphics, but the wrapper rejected the game handoff
because `$E11D`, CD IRQ, and complete dynamic CD-to-RAM receipts were absent.
The image is therefore not accepted retail gameplay or native-parity evidence.
See the [run 1 capture report](../source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-cold-capture-run1-20261203.md)
for the capture ID, media identities, input plan, receipt, hashes, and limits.

A later cold run 11 reproduced the same frame payload hashes and extended the
main-RAM consumer trace past the frame event. It recorded 13 `$20C9` reads;
the last was 85 shared events before the snapshot. The wrapper still rejected
the handoff, and neither those reads nor the display frame identify a loaded
source copy or gameplay meaning. See the [run 11 consumer report](../source-lock/theron-disassembly/theron-jp-pce-fast-frame3800-consumer-run11-20261203.md).

Combined cold run 3 used the standard-builder snapshot hook together with the
V5 movement-context and VRAM-commit observers. It captured a complete,
frame-aligned bundle at frame 3800 and verified all 23 scripted events with
matching controller reads. The wrapper still rejected the run: BIOS `$E11D`
and CD IRQ callbacks were absent, only 256 authenticated CD-to-RAM receipts
were present, and the V5 candidate-context stream reached per-PC sample caps.
The frame, VRAM commits, and input reads therefore do not establish gameplay,
map or pose ownership, or native parity. See the [combined run report](../source-lock/theron-disassembly/theron-jp-combined-pce-fast-frame3800-cold-capture-run3-20261204.md).

Cold run 14 used a separate `$D365` observer to join the same `$20C9` read to
its comparison and immediate branch successor. The wrapper and three verifier
loops passed the join; the full wrapper rejected handoff because BIOS `$E11D`,
CD IRQ, game dispatch and loader TII were absent. The D365 result does not
identify a loaded source copy or validate gameplay. See the [run 14 report](../source-lock/theron-disassembly/theron-jp-d365-follow-cold-run14-20261203.md)
and [observer contract](../source-lock/theron-disassembly/theron-jp-d365-follow-trace-tool-20261203.md).

State-only probe 17 adds a separate exact-frame result: frame 350 displays the
four Apprentice skill labels while the same replay's bounded frame-340
instruction window records two visits through `$D588` and the subsequent
`$D534` store of `$06` to `$C8`. This is a visual/instruction correlation from
an authentic JP save state, not a cold boot or a rank-to-XP proof. The
instruction window does not independently record data transactions, and the
wrapper does not establish a game handoff. Do not assign game meaning to `$C8`
or `$06`. See the [probe 17 report](../source-lock/theron-disassembly/theron-jp-skill-display-state-probe-20261203.md#follow-up-same-run-frame-and-instruction-window-probe-17).

Probe 18 repeated the same frame and input route with a targeted physical
BaseRAM consumer range. Its independent read sidecar joins two `$D588` fetches
to `$2E7A=$45` reads and two `$D59F` fetches to `$2E1C=$00` reads. The targeted
range remained complete; the wider consumer stream separately capped at
`$00B4`. The rank sidecar remains header-only, the read values are not linked
to XP, and no `$C8` write receipt or cold handoff is present. See the
[probe 18 report](../source-lock/theron-disassembly/theron-jp-skill-display-memory-trace-probe18-20261203.md)
and [bounded verifier](../../scripts/verify_theron_skill_display_memory_trace.py).

Cold run 6 captured frame 5400 from authentic JP Rev. 1 media. The declared
341×232 display rectangle shows a first-person dungeon-like scene and status
graphics. All 15 long-hold input events were followed by matching controller
and scripted-mask reads, but only one witness was outside System Card code.
The wrapper rejected handoff without BIOS `$E11D`, CD IRQ, game `$E009`, and a
complete dynamic CD-to-RAM receipt chain. The frame does not establish a
retail gameplay scene, active map, party pose, input effect, or native parity.
See the [run 6 report](../source-lock/theron-disassembly/theron-jp-pce-fast-frame5400-cold-capture-run6-20261203.md)
for the exact receipt and hashes.

Cold run 9 captured frame 2880 from authentic JP Rev. 1 media after moving the
RUN hold to frame 480. The active display rectangle shows a Japanese
story-card screen. Its receipt aligns the rendered and scripted-input frames,
but the wrapper rejected the package: no `$E11D`, CD IRQ, game `$E009`, or
accepted transition was recorded. The `run-path` filter also retained only
2 of the verifier's 30 required I/O/RAM addresses, and the decision trace
reached its row cap. The frame is a display observation, not verified gameplay
or evidence that input caused the screen. See the [run 9 report](../source-lock/theron-disassembly/theron-jp-title-frame-cold-capture-run9-20261203.md).

Keep negative or unjoined observations explicitly bounded to that capture.

See the [Theron capture runbook](THERON_MAC_SDL_MEDNAFEN_LOCAL.md),
[capture readiness record](THERON_CAPTURE_READINESS.md), and
[source-locked disassembly reports](../source-lock/theron-disassembly/).

## Native title comparison

A separate private PCE Fast replay used original JP and US media, the
Japanese System Card 3 firmware, and `run@400:240` with no other input.
The reference snapshot at rendered frame 800 matched the native live
frontend at frame 270 in both regions. The native session used direct start,
held Run for the first 240 game frames, then released it. These are
independently timed sessions with a matching title image.

The comparison uses the reference display rectangle (0,4,256,232) and
native rows 1 through 232 inclusive. Both regions had 0 mismatches of
59,392 pixels. Each image contained 13 colors and 11,025 nonblack pixels.
The normalized RGB SHA-256 values were

- US `9c8ad69a371a1fbe070fbef92b84ab902b1766361be6b9d6796a77c0ae9843a1`
- JP `9e7df7c20ce1503228a24b786f351a628b7b07c5bbb2a037c4a6c0bfeb463c51`

The native raster is 256×240 and the reference surface is 512×242.
The crop aligns the visible title for this comparison. It does not
establish identical boot timing, border output, later menu behavior,
dungeon rendering, or input response.

With a privately built PCE Fast binary containing the scripted-input and
frame-snapshot hooks described above, set `MEDNAFEN_BIN`, `SYSTEM_CARD`,
`CUE`, and `PRIVATE_DIR` to local paths. Use a fresh private directory and
the authentic CUE for the selected region. For example, on Linux

```bash
mkdir -p "$PRIVATE_DIR/mednafen-home"
HOME="$PRIVATE_DIR/mednafen-home" MEDNAFEN_HOME="$PRIVATE_DIR/mednafen-home" \
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
FIRESTAFF_THERON_REPLAY_INPUT_SCRIPT=run@400:240 \
FIRESTAFF_THERON_REPLAY_INPUT_PORT=0 \
FIRESTAFF_THERON_PCE_FAST_FRAME_SNAPSHOT_FRAME=800 \
FIRESTAFF_THERON_PCE_FAST_FRAME_SNAPSHOT_PREFIX="$PRIVATE_DIR/title" \
timeout -s TERM 25 "$MEDNAFEN_BIN" -autosave 0 -force_module pce_fast \
  -sound 0 -video.driver softfb -pce.input.multitap 0 -pce_fast.arcadecard 0 \
  -pce_fast.cdbios "$SYSTEM_CARD" -pce_fast.input.port1 gamepad "$CUE"
```

A timeout exit is expected after the snapshot. Confirm the receipt exists
and its frame and format fields match. Set up the authentic-media test
environment as for `run_theron_v1_cd_drive_test.py`. With
`NATIVE_TEST` pointing to the built `test_theron_v1_native_frontend`
executable, export and compare the selected region

```bash
FIRESTAFF_THERON_NATIVE_TITLE_PPM="$PRIVATE_DIR/native.ppm" \
  python3 scripts/run_theron_v1_cd_drive_test.py --kind handoff-us \
  --test "$NATIVE_TEST" --scratch "$PRIVATE_DIR/scratch"
python3 scripts/compare_theron_title_scanout.py --region US \
  --reference-prefix "$PRIVATE_DIR/title" --native-ppm "$PRIVATE_DIR/native.ppm"
```

Use `--kind handoff` and `--region JP` for Japanese media. The exporter
creates its output exclusively. The comparator checks the reference receipt,
format, frame and region-specific RGB identity before comparing pixels.
The private capture and native export are not required by CI. A changed
reference format or title image requires a fresh evidence review.

### Selected NEW GAME

The same private reference procedure can compare the selected NEW GAME
image after an actual I input. Use `run@400:240,i@810:20` for the
reference replay and frame 815 for the snapshot. The native export uses
direct start, Run for the first 240 game frames, then I starting after game
frame 270, and exports at native frame 301. Both regions matched all
59,392 pixels with the crop above. The normalized RGB SHA-256 values were

- US `68cf1de6272140adacabbf321d8c728ea81d1cbda5dedccf7823bac2ccc485bb`
- JP `685a2cfb7e111197105764e3d69c8fe4a889527791f0103a176eb9ecbda3f232`

Repeat the reference command above with the changed script and frame,
using a fresh prefix such as `$PRIVATE_DIR/selected`. Then run

```bash
FIRESTAFF_THERON_NATIVE_TITLE_PPM="$PRIVATE_DIR/native-selected.ppm" \
FIRESTAFF_THERON_NATIVE_TITLE_STAGE=selected \
  python3 scripts/run_theron_v1_cd_drive_test.py --kind handoff-us \
  --test "$NATIVE_TEST" --scratch "$PRIVATE_DIR/scratch"
python3 scripts/compare_theron_title_scanout.py --stage selected --region US \
  --reference-prefix "$PRIVATE_DIR/selected" \
  --native-ppm "$PRIVATE_DIR/native-selected.ppm"
```

For JP use `--kind handoff` and `--region JP`. The selection image
establishes a matching visual state after I, with independently timed
sessions. It does not establish input latency, a shared CPU boundary,
successful entry into the dungeon, or parity during the subsequent fade.
