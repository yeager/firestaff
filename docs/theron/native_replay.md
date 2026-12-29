# Native Theron replay verification

Build `test_theron_v1_native_zip_stage` with CMake and testing enabled.
The executable links a fingerprint of the Theron native C and header sources,
the replay test, and the relevant build files. The runner compares that
fingerprint with the checkout before opening media. Compiler flags and external
libraries are outside this fingerprint.

Set `FIRESTAFF_THERON_SYSCARD3_RAW` to the original System Card 3 file and
`FIRESTAFF_THERON_JP_ZIP` or `FIRESTAFF_THERON_US_ZIP` to the corresponding
original archive. Use a fresh private output directory because logs can contain
runtime state. For example, with `BUILD_DIR` and `REPLAY_DIR` set to the build
and private output paths, run

```sh
cmake --build "$BUILD_DIR" --target test_theron_v1_native_zip_stage
python3 scripts/verify_theron_native_replay.py \
  --executable "$BUILD_DIR/test_theron_v1_native_zip_stage" \
  --output-dir "$REPLAY_DIR" --case jp-control
```

The available cases are `jp-control`, `jp-move`, and `us-replay`. Repeat
`--case` to select several, or omit it to run all cases. `--source-root` can
select a matching checkout when the runner is invoked elsewhere.

The summary records the executable hash, source fingerprint, stop state, and
recent source PCs. An early boundary is a failed replay even when the process
exits successfully. A passing movement receipt requires the expected source
state and input observations through the requested frame. Focused source tests
with scripted device responses do not establish end-to-end gameplay parity.

With trace diagnostics enabled, a replay also records a bounded sequence of
CD phase, interrupt, DMA and selected BIOS instruction transitions. The trace
can stop at its capacity during repeated interrupts. It is diagnostic evidence
and does not establish that the game reached a playable scene.

The diagnostic receipt also records the live VBlank counter, IRQ control and
status, and VDC control and interrupt state. Reading this snapshot does not
acknowledge the guest's VDC interrupt.

The native backup RAM path validates the complete HUBM directory and any
Theron record present. A valid directory containing other games can be opened.
The BIOS write path can append the Theron record when space permits, preserving
other records and writing the directory terminator. Invalid directories and
invalid Theron payloads are rejected without modifying the backing file.

The bounded HuC6280 startup lift covers the authenticated JP Track 02
instructions at $40FA–$411D. It rechecks the live mapped bytes before each
instruction and returns control to the existing cold owner for other code.
The generator accepts the original authenticated track and can reproduce the
checked-in C without a build-time media dependency. Its differential test
compares CPU state, RAM, bus writes and cycle counts against the cold owner.
The native backup RAM latch retains the last validated directory when a later
write fails validation. Slot reads reject truncated payloads before copying.

The US scene-dispatch verifier compares 122 mapped instruction samples
with the authenticated Track 02 image. The optional
`theron_us_scene_dispatch_source` test also replays the captured
$5039 and $5040 calls against the native reference owner. Supply
`FIRESTAFF_THERON_TRACK02_RAW` and
`FIRESTAFF_THERON_US_SCENE_DISPATCH_TRACE` to run it. The trace is
hash-checked before the native test receives it. This bounded receipt
does not establish the full live scene state or interactive movement.

The JP movement visibility body at $6D:$C9C5–$C9EE has a bounded
generated HuC6280 owner. Its custom emitter follows the per-function lift
and differential testing workflow of yeager/pcrecomp, whose existing lifters
target x86. The mapper call remains with the native mapper owner. The timed
caller retains clock and interrupt ownership. The optional
`theron_v1_lift_visibility` test checks regeneration from authenticated
Track 02 and compares instruction state, cycles and memory against the
native visibility owner. The generated C builds without game media.

The timed movement capture test checks the authenticated pre-TII snapshots
and exercises native timing. The index-owner test uses original JP code
with controlled CPU and RAM inputs to check instruction and stack behavior.
These tests do not establish that the cold-start game reaches movement.

The JP index-child lift covers $51C5–$51CE in the timed movement path.
The $7A instruction restores Y and updates N/Z while preserving A.
The native command and main-init owners use the same instruction semantics.
The optional `theron_v1_lift_index_child` test checks regeneration and
compares 256 CPU inputs with the corrected native owner. The actor's
direct $55DA builder call has a separate stack-frame regression.

## Modern output

Theron Modern uses the native VDC/VCE raster with the host presentation
scaler. The launcher and in-game graphics panel offer 3840x2160,
3840x1080, 2560x1080 and 3440x1440 output. Theron Modern limits output
to 3840x2160. Oversized 32:9 selections map to 3840x1080.
Select 21:9 or 32:9 separately to
fit the image to an ultrawide viewport. The host scaler stretches the native
raster to the selected aspect. The game camera retains its original field
of view. The 3840x2160 output with 32:9 uses letterboxing. Pointer input is
mapped through the same viewport and clicks in the bars are rejected.
Modern fits the selected aspect even when global fixed scaling is enabled.
The SDL software regression checks authentic raster output at 4K and 32:9,
including pointer mapping and rejection of clicks in the letterbox bars.
The selector regression also exercises direct menu activation, the F10
presentation controls and inverse mapping on standard and HiDPI drawables.
Physical display and GPU driver behavior still require platform testing.

The JP scene renderer has bounded owners for rectangle projection, the
$CDFB block copy, the $CFC0 nibble expansion and the $CFF7 record
selection. It also covers the $D072 alternating transfers and the patched
jump operand. The timed regression uses the authenticated live scene prefix and
seeds the source return frame when the captured path takes the early clip
branch. It checks both block copies, all 256 expanded bytes and the $D021
zero and nonzero branches through $D61F. It verifies the 8- and 32-byte
transfers, the four bit-plane writes and the coordinate updates. A forced
loop exit additionally checks the palette expansion and 32 VDC reads and
writes. The nonzero multiply branch uses a controlled byte change.
A separate clip-return fixture preserves the source stack and follows the
$CE0B reset and $59B6
indirect dispatch through $AEC6 and the original $B2C9 return. The next
dispatch to $A215 is qualified against the JP subentry source. The projected
fixture does not establish that the full game reaches the projection
during play. A separate forced-exit case exercises the $45DD callback
and coordinate restoration, including the loop and return branches.

For bounded diagnostic observations of the input and coordinate chain, set
`FIRESTAFF_THERON_WORLD_TRACE_POSE_CHAIN=1` with the world probe enabled.
The trace records physical pad changes and mapped source sites $C22E,
$C295, $C297 and $C1FC, including the staged and active coordinates.
Observations occur at frontend step boundaries and may miss instructions
collapsed by a timed owner. Stack word presence is diagnostic context and
does not establish call ownership or movement.
