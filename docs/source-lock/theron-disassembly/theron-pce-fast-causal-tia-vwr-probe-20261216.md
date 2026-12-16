# Theron PCE Fast causal TIA to VWR probe

The optional Mednafen reference probe records RAM-backed TIA transfers to
HuC6270 data ports and the last observed writer of each source byte. It uses
the shared event sequence to associate the two bytes with a CPU VWR commit.
It is for source investigation only and has no role in the native runtime.

## Build and capture

Build the instrumented Mednafen 1.32.1 reference from an original source tree
with both support flags enabled. The causal patch requires the VRAM commit
trace support. Use a dedicated build directory.

```sh
FIRESTAFF_MEDNAFEN_BUILD_ROOT="$BUILD_ROOT" \
FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_TRACE_SUPPORT=1 \
FIRESTAFF_THERON_PCE_FAST_CAUSAL_TRACE_SUPPORT=1 \
  scripts/build_mednafen_theron_irq2_trace.sh "$MEDNAFEN_SOURCE"
```

The build option installs instrumentation. The following environment
variables enable it at runtime.

- `FIRESTAFF_THERON_CAUSAL_TIA_TRACE` names a new private output file.
- `FIRESTAFF_THERON_CAUSAL_FRAME_WINDOW` specifies inclusive decimal input
  frames as `first:last`.
- `FIRESTAFF_THERON_CAUSAL_RAM_LEAD_FRAMES` optionally extends RAM writer
  tracking before the first frame. The default is 10 frames.
- `FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_TRACE` names the VWR output.
  `FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_START_AT_INPUT` sets the input
  gate as `PC:RAW` in hexadecimal. The verifier expects the V5 VWR header.
- `FIRESTAFF_THERON_PCE_FAST_MOVEMENT_CONTEXT_TRACE` records movement
  context. The verifier requires this file. Set its start frame and sample
  limit using the existing movement-context options.

The causal probe also requires the VWR input gate to open. Without both a
trace path and a valid frame window, normal TIA and VWR tracing remains
unchanged. The causal output is opened exclusively and is capped at 8,192
bytes. Keep original media, BIOS and captures outside Git.

Place the outputs in a private directory as `causal-tia`, `vwr` and
`movement`. Verify the retained window with the same frame bounds.

```sh
python3 scripts/verify_theron_pce_fast_causal_tia_vwr.py \
  "$CAPTURE_DIR" --first 3790 --last 3800
python3 -m unittest -v tests/test_theron_pce_fast_causal_tia_vwr.py
```

The verifier rejects malformed headers, capped streams, incomplete byte
pairs, inconsistent PC mappings, wrong TIA opcodes or destination operands,
and mismatched writer values or event order. Movement rows provide temporal
context only. The writer metadata is recorded inside the emulator at the
source-read boundary and does not independently replay all writes.

## Authentic JP observation

Two cold replays used Japanese Rev. 1 Track 02, raw BIN MD5
`b7afb338ad31be1025b53f9aff12d73a` and System Card v3.0 MD5
`ff1a674273fe3540ccef576376407d1d`. The final opt-in patch reproduced
2,560 matching RAM writer bytes and 1,280 matching VWR words at frame 3796.
The first pair used TIA PC `B9FC` (physical `0E19FC`), RAM bytes
`1F0062/63`, writer PCs `BA21/BA2C`, and VWR word address `6040`.
The frame-3800 VRAM and surface SHA-256 values were respectively
`713ba0fba87655cb8f39cc6a86b283e7867894026f8597ed5e993bb6f774cdef`
and `6a53a6a787782385d177c63048c6ad74877116ff79947d9d2ce10572245c9dd2`.
See the [combined capture](theron-jp-combined-pce-fast-frame3800-cold-capture-run3-20261204.md)
for the cold handoff limitations.

The sampled transport does not establish that the transferred words remain
in VRAM at frame 3800, that the map or pose candidates caused the source
bytes, or that the native world renderer matches the reference. DMA,
non-TIA producers and unobserved RAM writes remain outside this probe.
