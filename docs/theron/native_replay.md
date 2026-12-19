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
