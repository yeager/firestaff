# Theron JP frame 3800 surface regression

The optional regression compares Firestaff's VDC screen compositor with a
private Mednafen PCE Fast capture of the Japanese edition at rendered frame
3800. The capture was taken at `after_VDC_RunFrame`, with input script frame
3800. VRAM, VCE, SAT, VDC registers, receipt and surface were captured at the
same boundary. The original capture belongs to the private Theron evidence
set. No game data or capture bytes are stored in Git.

The receipt reports a 512 × 242 surface with a 512-pixel pitch and a
341 × 232 display rectangle. The active 320 × 200 image occupies surface
coordinates (10, 23) through (329, 222). The crop was established by matching
the rendered active area against the captured surface and is specific to this
capture. The captured surface format tag is `0004208208600210`. The test
compares the low 24 RGB bits of each little-endian surface pixel, ignoring
the unused high byte. It checks the framebuffer's host palette mapping and
the loaded VCE colors as well as the composed pixels.

The Python runner requires the six files with a common prefix and verifies
their SHA-256 hashes before launching the C test. The pinned hashes are in
`tests/test_theron_v1_frame3800_surface.py`. The C test supplies the
hash-verified VDC state's BXR, BYR, CR and MWR values and the corresponding
64 × 64 BAT geometry. It exercises the raw loader and compositor directly.
The test does not exercise capture acquisition or the file admission path.

## Running privately

The CTest target `theron_v1_frame3800_surface` reads the capture prefix from
`FIRESTAFF_THERON_FRAME3800_PREFIX`. It reports a skip when the variable is
unset and fails on missing or changed files. Build the corresponding
`test_theron_v1_frame3800_surface` target before running CTest.

Build the standalone test on macOS from the repository root, using a
task-specific build directory.

```sh
mkdir -p .codex-scratch/frame3800-build
cc -std=c11 -O2 -Wall -Wextra -ffunction-sections -fdata-sections -Iinclude \
  tests/test_theron_v1_frame3800_surface.c \
  src/theron/theron_v1_vram_trace_loader.c \
  src/theron/theron_v1_palette.c \
  src/theron/theron_v1_mednafen_vdc_io_trace.c \
  -Wl,-dead_strip -o .codex-scratch/frame3800-build/frame3800_surface
python3 tests/test_theron_v1_frame3800_surface.py \
  /private/path/jp-frame3800 .codex-scratch/frame3800-build/frame3800_surface
```

On Linux use `-Wl,--gc-sections` instead of `-Wl,-dead_strip`. The prefix
must have `.receipt`, `.vdc-state`, `.vram`, `.vce`, `.sat` and
`.surface` files. Missing or changed files fail verification. A successful
run reports zero differing pixels out of 64,000. Keep the fixtures outside
the repository and do not upload them.

This is evidence for one captured JP screen and register configuration.
It does not establish native world rendering, map-to-tile provenance,
other frames, mid-frame VDC changes, US behavior, or gameplay parity.
