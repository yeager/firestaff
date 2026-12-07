# Dungeon Master Nexus — overview with evidence boundaries

Dungeon Master Nexus is a Sega Saturn game with real DGN levels, DMDF/MNS
models, PRS3/UI media, Saturn font data, per-level SLEV/SAL/MAP files, and CD
media. Firestaff's Nexus work is a source-bound bring-up; it has not been
proven that a host rasterizer or DM1-derived gameplay model has parity with the
original SH-2/VDP1/VDP2 runtime.

## Verified local corpus

The user-provided European English ISO and the loose files in
`.firestaff/data/nexus` are hash-verified. The corpus includes 137 manifest
members: 131 loose files and six authenticated ISO members. The mixed runtime
reader uses verified loose files first and the ISO only as a supplementary
source for missing exact members.

## Source status

| Area | Verified | Remaining |
|---|---|---|
| Startup | TITLE/MAPD, LOGOBG, WARNING/GAMEOVER/STABG, FACE and FONT bytes are admitted from retail data. Japanese title-session traces bind the `TITLE.CG` upload, MAPD palette, N,E,X,U,S MAPD transfer order and timing, and NBG0 bitmap producer. Japanese and English Ymir cold boots reach the native menu; the English screenshot replay is pixel-exact with 126 informative retail-byte matches among 137 textured draws. A Japanese cold-boot prompt capture binds one 921-byte NBG0 span to `TITLE.BIN` TITL record 2 and command 171 to DGT2/PP record 21; the selected-layer reconstruction matches all 286,720 screenshot samples within eight levels. | The full title bitmap, other VDP1 commands, mapping transfer timing to visible presentation, text mapping, complete title composition and title-to-menu transition remain unbound; emulator evidence does not make Nexus playable through Firestaff. |
| Menu | `MENU.BPK` decodes all 162 real PRS3 surfaces. Authentic Japanese traces bind its static PALT through the CD-to-WRAM copy, the retail zeroing of word `0x0d`, and the complete 256-word CRAM upload; the frame-535 writes match the final WRAM palette. A separate Japanese title-menu frame binds five VDP1 marker/label commands to `TITLE.BIN`. In the Load panel, one 228x100 BPK base, an 86-byte BPK span, and 103 additional unique BPK row fragments are joined to frame-bounded SH-2/VDP2 writes; all 3,228 nonzero pixels in the new fragments have exact writer and bus matches. The captured NBG0 contribution matches all 43,889 visible pixels against CRAM and the Ymir screenshot. | Title-menu sprites are not sourced from `MENU.BPK`. Remaining NBG0 pixels, menu transitions, input hitboxes and Firestaff production rendering remain gated. See the [authentic PALT transfer receipt](../../parity-evidence/verification/nexus_menu_bpk_palt_cram_transfer_20261201/README.md). |
| HUD | Retail `DM.BIN` binds panel geometry (12 stat bars, 4 inventory slots, 8 equipment slots). In authentic Japanese Ymir frame 300, capture-only VDP1+VDP2 output matches all 71,680 RGB pixels; visible source joins include 431 pixels from `MENU.BPK[144]`/VDP1 row 80 and 60 pixels from a CRAM-colored VDP1 outline at row 79. The scanned `STABG.BIN` pixels/palette have no exact match in this frame's VDP memories. | The two visible items' HUD meaning and live state owner remain unknown; other widgets, champion/party state binding, input consumer behavior, and production presentation remain open. This is emulator-capture evidence, not hardware parity. See [HUD audit](nexus_hud.md). |
| Viewport | Authentic Japanese Ymir frame 1605 joins all 138 SH-2 face/projection observations one-to-one to VDP1 command geometry; all 138 command image spans and 131 indexed CLUTs match hash-verified retail DGN bytes. The capture-only VDP1 replay matches all 71,680 RGB555 pixels and opacity bits in the captured FBS. | 23 runtime face pointers remain unresolved and seven resolved face/material joins disagree (four indexed, three direct-colour). Face-to-pixel ownership, mesh transform, frame-1605 VDP2 output/final RGBX, and Firestaff production admission remain open. Separate frame-300 full-frame VDP1+VDP2 parity is recorded in the HUD row; it does not resolve these frame-1605 or production gates. |
| Runtime | SLEV/SAL/MAP bounded receipts | event/action dispatch and sound selector |

## Sources

- [DMWeb Nexus file-format pages](http://dmweb.free.fr/community/documentation/dungeon-master-nexus/file-formats/) and the [DMN Data File Decoder](http://dmweb.free.fr/community/tools/dungeon-master-nexus-data-file-decoder/) document game-file formats and decoder behavior.
- [Greatstone Swoosh Construction Kit](http://greatstone.free.fr/dm/) is a cross-version extraction and format reference for authentic DM-family assets; use it for asset/format cross-checks, not as evidence of Saturn VDP register behavior or runtime presentation.
- The reviewed page inventory and scope notes are in [DMWeb and Greatstone Reference](../DMWEB_REFERENCE.md).
- [NEXUS_STRICT_FIDELITY_INVENTORY.md](NEXUS_STRICT_FIDELITY_INVENTORY.md).
- [NEXUS_RUNTIME_CAPTURE.md](NEXUS_RUNTIME_CAPTURE.md).

All unproven routes are fail-closed. No synthetic title, roster, HUD, viewport
texture, sound sample, or gameplay semantic may conceal missing Saturn
evidence.
