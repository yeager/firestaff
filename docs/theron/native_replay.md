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

Use `--trace-pose-chain` to include bounded pose-chain diagnostics in
the private logs. Ambient world-probe settings are isolated from the replay.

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

## Main initialization and input

The [native main initialization](../THERON_V1_NATIVE_MAIN_INIT.md) owners
check the mapped source and caller state for each supported regional path.
The JP row cleanup and US main-gate tests exercise bounded source operations.
The regional title-click tests compare a short mouse make with the held Run
mapping before gameplay handoff. Inventory tests exercise the native raster
coordinates through both the frontend and SDL pointer paths.

These focused checks do not replace strict replay. A replay that stops before
the expected movement state remains a failed gameplay receipt.

The native PSG mixer uses the integer master tick at or before each host
sample. A register write on the following tick affects the next sample.
The regional native frontend CDDA tests include a fractional sample-boundary
regression alongside the authenticated handoff checks.

## Modern output

Theron Modern uses the native VDC/VCE raster with the host presentation
scaler. The launcher and in-game graphics panel offer 3840x2160 UHD and 4096x2160 DCI 4K,
1920x1200, 2560x1600, 2560x1080, 3440x1440, 3840x1600 and
32:9 output at 3840x1080, 5120x1440 and 7680x2160. Modern supports up to
2160 pixels in height and 32:9. Select 21:9 or 32:9 separately to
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

Modern can present the packed native raster directly at the selected target
resolution when the host canvas has no overlays. This preserves native
scanlines that would otherwise be lost in the intermediate 320x200 canvas.
Host overlays and non-packed rasters use the composited canvas path.
F10 shows FIT and integer scaling as locked in Theron Modern. Global
scale preferences are preserved for other games and presentation modes.
Pointer steering uses the displayed raster pixel before converting it to
standard-pad coordinates, including at the edges of the active image.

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

## Regional scene continuation tests

The JP focused fixture checks the alternate bank at the $B69B target,
the far return mapping and the $A242 subentry route. The US fixture
checks the $C477 bounds reader, its $5147 builder handoff and rejection
of a corrupted outer return frame. The timed US fixture also checks the
nested $C4C0 call and the two-byte transfer from $20A8 to $2036.

These tests use authenticated regional code with controlled CPU and
memory state. They establish the bounded instruction paths and stack
checks. Complete cold-start replay and interactive dungeon movement
remain unverified.

The JP scene fixtures also cover the $B775 return path, the $DB42
projection and the $B02D scan. The row trampoline restores the
temporary bank before resuming the renderer. The US product fixture
checks the distinct $51BA/$C480 return frame at $59BB and rejects
corrupted return bytes.

The JP row fixtures cover the second row, plane transfers and mask loop.
The $B368 fixture covers the distinct descriptor call and its $ADB1 and
inline-clip return frames. The US $B0A8 fixture covers the descriptor
and renderer entry. The timed regression checks that a pending scene-call
boundary cannot preempt the qualified US owner.

The optional `theron_v1_native_zip_recursive_stream_us` test starts from
power-on with a populated original BRAM image supplied through
`FIRESTAFF_THERON_BRAM_RESTART_US`. It checks the recursive stream frame
and rejects corrupted copies. Supply the original US ZIP as for the other
native ZIP tests. The JP source tests use `FIRESTAFF_THERON_TRACK02_JP_RAW`
and verify the track hash before reading code. Missing media skips these
tests. These checks do not establish that Continue or dungeon movement
works end to end.

The JP $B368 render fixture also follows the first zero return and the
second nonzero $ADB1 call through the $CDF4 clip and $CE14 descriptor
to $CE17. It rejects a corrupted saved return byte. The US timed fixture
checks the $AEC0 mapper handoff with its full 39-cycle budget in the US
render phase. These fixtures use controlled state and do not establish
end-to-end gameplay.

The JP $B368 fixture continues through the $CE17 renderer, projection,
output and service paths, then checks the mapped $B392 return and $B028
handoff. Some RAM values are controlled by the fixture. The US renderer
has a separate regional continuation through the $CE17 projection and
divide handoffs. Its inline clip dispatcher saves the previous zero-page
pointer on the stack before entering $C200.

The JP $B431 branch fixture checks the $B025 operand and rejects corrupt
source and stack data. Its branch condition is supplied by the test.
The US $C200 regression checks the live regional descriptor frame.
The US renderer also has bounded owners for the $CE89 bounds, $C321
check, $CECE projection and $C364 output paths. The focused tests
exercise source-qualified transitions with controlled state.

The JP $B501 fixture covers the nonzero $47 branch and the $B525
lookup path when $4D is zero. Its row-transfer completion is supplied by
the fixture. The nonzero lookup and subsequent scan require separate
verification. The US fixtures distinguish the self-patched $B0A8 to
$B3EB descriptor from the original $B322 descriptor and check the
$A225 saved pointer against the authenticated $A223 caller. These
bounded checks do not establish a playable dungeon.

The JP timed scene path also recognizes the authenticated $AF88 copy
frame after the $B69B continuation. The US path checks the $B82C
inline callback and its saved return frame. These owners extend the
bounded scene execution. Strict regional replay still stops later in
the scene code and remains necessary for gameplay verification.

The JP bounded scene path now covers the authenticated $B7B4 far
descriptor for $6525/$15 and the $CC38 resolver continuation. Focused
tests exercise the far mapping and the source-qualified TII path. The US
path also covers the $407A wrapper return and the local $4089 counter
loop through its far-call boundaries. These tests use controlled runtime
state where necessary. Strict original-media replay remains required to
verify the complete scene and interactive dungeon.

When the renderer cannot allocate the requested texture, the indexed
presentation path can upload bounded tiles. Linear filtering first scales the
RGBA surface to the output rectangle. The SDL software tests compare the
result with the normal presentation path using the authenticated dungeon state.
Physical GPU sampling and performance remain unverified.

The JP row owner accepts the $44EE mapper return with dynamic saved
coordinates only when the observed bank and return frames match. The
focused regression rejects altered frames and adjacent unverified banks.
The US joypad owner can hand its no-direction POST to the authenticated
caller continuation with the live IRQ stack frame intact. The direction
regression checks idle and input-call paths and rejects a corrupt frame.
These bounded transitions do not establish full movement parity.

The JP $CD15 regression reads the live indirect operand from mapped
memory and rejects unowned hardware addresses. The US resumed $D342
call is qualified by its bank and saved frame before executing the
existing far trampoline. Its target body remains separately owned.
