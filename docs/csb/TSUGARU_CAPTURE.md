# Preparing a Tsugaru viewport

The paired capture tool expects canonical dimensions. For a nearest-neighbor
scaled Tsugaru screenshot, prepare the viewport in a private directory.

```sh
python3 tools/csb_tsugaru_capture.py \
  --capture /private/tsugaru.png --crop 0,106,448,272 --scale 2 \
  --out-dir /private/csb-viewport
```

The example coordinates apply to the tested 2× capture layout. Inspect
the actual capture before selecting a crop. The tool rejects nonuniform
scaled blocks and invalid bounds. It writes `viewport.png` and a receipt
containing the source and normalized hashes, crop and scale. Existing
outputs are never overwritten. Pillow is required.

For comparison, follow [the paired capture contract](../parity/PAIRED_CAPTURE_DIFF.md).
Bind the normalized image hash to the reference state evidence and retain
the normalization receipt alongside the private manifest. The receipt does
not establish camera pose, game state or frame timing. Verify those from
the emulator and Firestaff runtime separately.

For a native indexed viewport comparison, use
`tools/compare_csb_fmtowns_viewport.py` with the matching executable,
indexed buffer and capture. The comparison checks every capture pixel
within each scaled native pixel. A nonuniform block counts as one
different native pixel even when its first pixel matches. The reported
nonuniform count helps distinguish capture scaling problems from
rendering differences. Match the light row, language layout and source
pose before interpreting the result.

## Matched F31 routes

The tested English and Japanese routes each cover 30 poses in map 0.
The local Tsugaru memory dumps placed the direction, X and Y words at
0x90306 for F31E and 0x904E6 for F31J, relative to the dumped RAM
origin. These offsets are specific to the tested loaded executables.
Confirm the pose against movement before reusing them.

The 2× captures use viewport origins (0,106) for F31E and (0,102)
for F31J. The Japanese movement controls are lower on the screen.
Capture the language-selected game, and crop the native Firestaff
frame at its edition's viewport origin before comparing. Both routes
matched all 913,920 logical pixels each, with no nonuniform 2× blocks.
These comparisons cover the recorded lighting and route only.
