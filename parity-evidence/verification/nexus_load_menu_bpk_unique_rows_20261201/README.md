# Japanese Load-panel MENU.BPK row joins

## Authentic inputs

- Japanese retail CUE SHA-256: `878b3bc223bb56e99626dbaa2946d17fb349a2a67a10cd4423742d8ab30b8699`
- `DM.BIN` SHA-256: `3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124`
- `MENU.BPK` SHA-256: `740ab2a864f04b89cddb172ce2560044fcc8c6a7f98ae2fe50461aa8da886636`
- Retained Ymir frame-659 capture and screenshot: `/Volumes/Extern-disk/firestaff-evidence/nexus/nexus_authentic_bkr_continue_20261028/load-screen-vdp2-trace-20261029/`
- Screenshot SHA-256: `77a4b83a39692c3c3e9789e411452bea82e20ed714f411cf587c0bec60e5de26`

The capture directory's existing SHA-256 manifest verifies the VDP1/VDP2
snapshots, memory traces, register receipts, and WorkRAM images. The analyzer
also checks the Japanese retail executable and MENU.BPK identities, retail
writer instructions in WorkRAM, complete zero-drop traces, and screenshot
pixels. Game data and raw emulator dumps are not copied into this repository.
The full 103-row analyzer report is retained in
[`analyzer-output.txt`](analyzer-output.txt), SHA-256
`9328a4436cd69d2258be019fbfeaf7dfbbdff3bfb85979f6e2c934b78a135bf0`.

## Result

The scan excludes the previously verified 86-byte `MENU.BPK[55]` span and the
228x100 `MENU.BPK[60]` panel base. It finds 103 unique eight-byte-signature
row fragments in surfaces 55, 57, 58, and 72, covering 4,179 NBG0 bytes and
3,228 nonzero pixels. Each fragment has one exact decoded retail BPK source
offset and matches the corresponding byte in the captured NBG0 bitmap.

For every nonzero pixel in the new fragments, the complete frame-536 SH-2
trace records the matching byte at its destination from retail `DM.BIN` PC
`0x060230e8`, through the observed menu blitter call chain. The independent
VDP2 bus trace records the same destination byte. The frame-659 CRAM output
matches all 43,889 visible nonzero NBG0 pixels against the authentic Ymir
screenshot (175,556 doubled subpixels).

Run the analyzer from the repository root:

```sh
python3 scripts/analyze_nexus_load_nbg0_menu_rows.py \
  /path/to/load-screen-vdp2-trace-20261029 \
  --cue "/path/to/Dungeon Master Nexus (Japan).cue" \
  --screenshot /path/to/load-screen.png
```

## Limits

These are partial source-to-producer joins. They do not assign a semantic role
to every fragment, identify the remaining NBG0 bitmap bytes or static palette
upload, or prove full-screen composition. They do not admit Firestaff's
Load-panel renderer.
