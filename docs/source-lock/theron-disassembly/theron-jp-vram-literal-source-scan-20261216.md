# JP frame 3800 visible background pattern source scan

The [scan tool](../../../tools/theron_vram_source_scan.py) searches the
authentic normalized Japanese Rev. 1 Track 02 image for the 32-byte VRAM
patterns addressed by the visible background BAT of the exact frame-3800
capture. It verifies both input SHA-256 hashes before scanning. The frame uses
BXR 0, BYR 200, MWR 0x5a and a 64 × 64 BAT. The 320 × 200 active area is
aligned to 8-pixel tile boundaries.

```sh
python3 tools/theron_vram_source_scan.py "$PRIVATE_FRAME_VRAM" "$JP_TRACK02_ISO"
```

The ISO is the MODE1/2048 user-data projection of authentic Japanese Rev. 1
Track 02. The raw BIN identity is MD5 `b7afb338ad31be1025b53f9aff12d73a`
and SHA-256 `d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`.
The normalized projection has MD5 `62a39bbf43415c9739c41c2481080a49`
and SHA-256 `9af44aa835cc34c06904a7fa09aa21e38df2d92e2577fa112e66b6f1daeab4d5`.
The [exact-frame regression](../theron-jp-frame3800-surface-regression-20261216.md)
records the VRAM identity. The scanner checks the normalized ISO and VRAM
hashes directly. The original media and capture remain private.

The measured counts are 1,000 distinct visible tile IDs, 355 all-zero
patterns, 615 nonzero patterns with no literal match in the ISO, two with
one match and 28 with multiple matches. Distinct IDs can contain identical
bytes. The scan does not identify a source for an individual tile. Even a
unique match can occur by chance. A missing match does not establish
decompression, generation, or a particular rendering algorithm. Sprites and
palette selection are outside this scan.

The [combined capture](theron-jp-combined-pce-fast-frame3800-cold-capture-run3-20261204.md)
reports a 65,536-row VRAM-commit cap and capped movement context. Its
chronology cannot establish causal flow from a RAM byte to VWR or from a map
cell to the visible screen. The [map reader observer](theron-jp-map-reader-caller-scratch-observer-20261202.md)
binds a few addresses to source arrays and scratch bytes in a separate
state-only replay. It does not identify active map or party pose.

A further capture needs a bounded frame-aligned stream of VWR commits and
their CPU writer PCs, source reads for the specific writer instructions
(including block transfers), preceding writes to those physical RAM
addresses, and source-bound map and pose reads in the same execution. The
existing TIA source verifier is scoped to the transfer at $468C. The VDC
port trace has its own sequence and timestamp, so its sequence cannot be
joined directly to the shared-event sequences of other probes. Until those
joins and code paths are verified, the hardware compositor remains a
screen-space reference.

For captures with a shared event sequence, the following diagnostic joins
the existing TIA, RAM writer and VWR commit formats.

```sh
python3 scripts/join_theron_tia_vram_ram.py "$TIA_TRACE" "$RAM_WRITES" "$VWR_COMMITS"
```

It checks adjacent low/high TIA writes against the VWR word and preceding
observed RAM writes. The TIA observer covers only `$4600–$46FF`, and VWR
traces exclude DMA writes. Missing writes, trace caps and unobserved producers
limit the result. A joined byte does not identify a map cell or pose. No
authentic co-captured triplet has yet been verified.
