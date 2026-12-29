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
