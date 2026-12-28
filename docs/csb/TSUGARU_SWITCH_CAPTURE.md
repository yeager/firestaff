# FM Towns switch-menu capture comparison

The optional comparison checks the existing source-backed SWITCHTW renderer
against a locally supplied, lossless Tsugaru screenshot. Build the
`test_csb_v1_fmtowns_switch` target first, then run

```sh
python3 tools/compare_csb_fmtowns_switch.py \
  --probe /path/to/build/test_csb_v1_fmtowns_switch \
  --executable /path/to/local/SWITCHTW.EXP \
  --reference /path/to/local/capture.png --language ja --button 2
```

Python requires Pillow. The probe emits a PPM on stdout and does not write
game data to disk. Select the language and button state visible in the
capture. Use `--button none` for the initial page. The default crop starts
at (0, 40) and uses integer 2x scaling of the 320x200 source image. Override
with `--origin X Y` and `--scale N` for a differently positioned capture.
The comparison checks every physical sample in each source pixel block.
Exit 0 means an exact match, 1 means a mismatch, and 2 means invalid input
or a failed probe. Bounds are in source pixels with exclusive right and
bottom edges.

The local Japanese Tsugaru capture used for verification was 640x480,
with the third button drawn. The 640x400 crop matched all 64,000 source
pixels after expansion of the source palette to RGB8. Comparing the same
capture with the unselected page produced 1,038 mismatching source pixels
inside the third button. Neither the capture nor the executable is tracked.

ReDMCSB SWITCH.C F2279 registers the button images and F2280 draws the
selected image. The test composes the page and draws the requested button
from SWITCHTW.EXP. This verifies that particular menu image and palette
against the supplied capture. It does not establish emulator timing,
interactive behavior, other pages or complete CSB parity.
