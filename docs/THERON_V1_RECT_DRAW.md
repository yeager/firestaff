# Theron's Quest V1 rectangle drawing

The native helper in `theron_v1_rect_draw` applies the pixel effect of the
original $B920 rectangle operation to caller-owned VDC words. The five inline
bytes are color, x, y, width and height. Only the low four color bits are used.
The surface entry comes from $4842 + 8 * $07 in the mapped bank $68 window.
Its first byte gives the number of 8-pixel tiles per row. Bytes 2 and 3 give
the little-endian VRAM word base.

For a pixel at x,y, the tile starts at
`base + (y / 8) * row_stride_words + (x / 8) * 16`.
The first eight words contain planes 0 and 1, one word per row. The next eight
contain planes 2 and 3. Bit 7 is the leftmost pixel of each plane byte.
Uncovered pixels retain their previous values.

## Source and capture

The reference is the authentic JP Track 02 raw image with SHA-256
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`.
For source offsets, concatenate bytes 16 through 2063 of each 2352-byte
sector. A mapped bank window starts at
`0x81800 + (bank - 0x68) * 0x2000` in this payload.

- Bank $70 $B920..$B948 reads the inline descriptor and initializes the
  drawing state. $B8C3 and $B8DF calculate the surface stride and tile address.
- $B991 and $B999 contain the start and end masks. $BA05..$BA49
  merges the selected color planes into the tile bytes.
- $B9B9..$BA03 reads and writes VDC data using the scratch buffer at $2062.
  $B9FC transfers 32 bytes to the VDC, covering 16 words per tile.
- The initial cold JP call at bank $6B $C7FE uses descriptor
  `00 00 00 60 28` with surface entry 8 (`0c 04 00 52 50 35 1c 08`).
  Its first 960 observed $B9FC commits cover $5200..$55BF and write zero.
- A later call observed at frame 4235 uses descriptor `01 00 00 46 1d`.
  Surface entry 3 (`09 04 00 48 a4 14 09 00`) matches the 576 observed
  $B9FC commits at event sequences 8252..8827. The source descriptor
  begins at bank $68 $4E50. The check compares the bits covered by the
  rectangle, since the capture alone does not establish all prior values
  of the untouched bits in partial tiles.

The optional cold VWR trace is identified by SHA-256
`55ac2c36b3414355c8c91046586f0849cae6b120de4816d7396578034fc25932`.
Run `tests/test_theron_v1_rect_draw_source.py` with
`FIRESTAFF_THERON_TRACK02_JP_RAW` pointing to the private raw image.
To compare the native output with the capture, also set
`FIRESTAFF_THERON_V1_RECT_VRAM_TRACE` and
`FIRESTAFF_THERON_V1_RECT_TEST_BINARY` to the trace and compiled
`test_theron_v1_rect_draw` executable. Missing media exits with status 77.
Keep original media and captures outside the repository.

## Limits

The helper rejects rectangles outside the supplied buffer or surface row and
rejects VRAM address wrapping before writing. It does not emulate VDC ports,
CPU timing, interrupt handling, register side effects, or the caller's choice
of descriptor and surface. The source test pins JP evidence only. These
rectangles are one drawing primitive. The complete wall and floor scene,
map-to-descriptor generation, and other drawing operations still require
separate integration and verification.
