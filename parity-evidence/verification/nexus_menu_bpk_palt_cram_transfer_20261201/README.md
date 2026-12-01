# Authentic Japanese `MENU.BPK` PALT transfer

This receipt joins the Japanese retail `MENU.BPK` palette through the Saturn
WRAM load, an intentional runtime clear, and the frame-tagged CRAM upload. All
inputs are authentic retail media or Ymir `--debug` capture artifacts. No
synthetic game data is used.

## Source identity

- Japanese retail CUE SHA-256: `878b3bc223bb56e99626dbaa2946d17fb349a2a67a10cd4423742d8ab30b8699`
- `MENU.BPK` extracted directly from that CUE SHA-256: `740ab2a864f04b89cddb172ce2560044fcc8c6a7f98ae2fe50461aa8da886636`
- `MENU.BPK` PALT payload SHA-256: `8d0ba5e1a88c2ea9c9d546c38f540ab984212393132d4f778281cb2f6c192f92`
- Identical WRAM-L image in the three captures SHA-256: `af206e44b6270d1aebb104e5e67e78930012a8f2a7e0d26514b0ac1ffe84c8cb`

The analyzer extracts `MENU.BPK` from the supplied CUE and checks these
identities. It does not use a loose `MENU.BPK` file.

## Authentic capture evidence

The source-load capture is retained at
`/Volumes/Extern-disk/firestaff-evidence/nexus/nexus_menu_palt_wram_write_trace_20261028/`.
Its complete SH-2 write bundle covers `0x00242358..0x00242564`, has 1,181
rows, and reports zero dropped events. The retail CD copy loop at PC
`0x0601e2ae` writes the full 512-byte PALT payload twice to `0x00242364`; both
passes match the CUE's PALT bytes exactly. The same trace records two zero-word
stores by PC `0x06028744` at `0x0024237e`. The pinned disassembly shows the
loader adding 26 bytes to the PALT payload pointer and storing a word there.
That is PALT word `0x0d`, whose retail value is `0xfc00`.

The source-read and CRAM-write capture is retained at
`/Volumes/Extern-disk/firestaff-evidence/nexus/nexus_menu_palt_cram_write_20261028/`.
Its read bundle contains 23,222 rows and its write bundle contains 8,877 rows;
both report zero dropped events. SH-2 PC `0x060856e8` reads two complete,
ordered 256-word passes from `0x00242364`. The paired copy loop at PC
`0x060856ec` writes two complete, ordered 256-word passes to CRAM beginning
at `0x05f00000`. Both output passes equal the final WRAM-L PALT payload
word-for-word.

The frame-tagged capture is retained at
`/Volumes/Extern-disk/firestaff-evidence/nexus/nexus_authentic_bkr_continue_20261028/load-screen-vdp2-trace-20261029/`.
Its SH-2/VDP2 write bundle contains 78,805 rows with zero drops. At VDP1
frame 535, the same writer PC and caller write all 256 CRAM words in order;
all 256 match the identical WRAM-L PALT snapshot. The final palette therefore
matches 255 of 256 retail words: only word `0x0d` was intentionally cleared.

The read/write captures do not attach VDP1 frame numbers to every individual
SH-2 read event. The separate frame-tagged trace independently confirms the
complete frame-535 write pass and its caller. The captures share the exact same
WRAM-L image hash and the same authenticated Japanese CUE identity.

## Verification

Run the analyzer with the authentic local CUE and the three retained capture
directories:

```sh
python3 scripts/analyze_nexus_menu_bpk_palt_cram_transfer.py \
  --japanese-cue "/path/to/Dungeon Master Nexus (Japan).cue" \
  --source-capture "/path/to/nexus_menu_palt_wram_write_trace_20261028" \
  --transfer-capture "/path/to/nexus_menu_palt_cram_write_20261028" \
  --frame-capture "/path/to/load-screen-vdp2-trace-20261029" \
  --receipt parity-evidence/verification/nexus_menu_bpk_palt_cram_transfer_20261201/receipt.txt
```

The real-input regression test accepts those locations through
`FIRESTAFF_NEXUS_JP_CUE`, `FIRESTAFF_NEXUS_MENU_PALT_SOURCE_CAPTURE`,
`FIRESTAFF_NEXUS_MENU_PALT_TRANSFER_CAPTURE`, and
`FIRESTAFF_NEXUS_MENU_PALT_FRAME_CAPTURE`. Without those authentic inputs, it
skips instead of substituting synthetic traces.

This proves the retail palette source and static CRAM upload path. It does not
prove complete Load-panel bitmap ownership, menu semantics, full-screen
composition, or Firestaff renderer parity; the analyzer keeps
`renderer_permitted=0`.
