# Nexus V1 — HUD (Heads-Up Display) Audit

## Sources
- `src/ui/firestaff_hud.c` (Firestaff HUD implementation)
- `src/nexus/nexus_v1_viewport.c` (viewport rendering)
- `src/nexus/nexus_v1_engine.c` (HUD integration in engine)
- `docs/dm2/dm2_hud.md` (DM2 HUD reference)
- `docs/nexus/nexus_features.md` (feature overview)

## Overview

The cross-game `src/ui/firestaff_hud.c` module is not wired to the Nexus V1
engine and must not be presented as a retail Nexus HUD. Its procedural arrows,
compass, warning blocks, and message layout remain an isolated diagnostic
surface. Nexus production currently retains source-owned STABG pixels and
FONT256 data, but VDP2 placement, text/attribute ownership, and runtime HUD
composition remain gated pending Saturn evidence.

## Isolated host diagnostic: FS_HUD

Defined in `src/ui/firestaff_hud.h`. Main struct:

```c
typedef struct {
    int party_dir;          // 0-3 N/E/S/W
    int party_x, party_y;   // dungeon position
    int food_warning;
    int water_warning;
    int msg_count;
    float msg_timer;
    char messages[HUD_MSG_QUEUE][HUD_MSG_MAX_LEN];
    int champ_hp[HUD_MAX_CHAMPS];
    int champ_max_hp[HUD_MAX_CHAMPS];
    int champ_stamina[HUD_MAX_CHAMPS];
    int champ_mana[HUD_MAX_CHAMPS];
} FS_HUD;
```

Message queue: HUD_MSG_QUEUE = 8, HUD_MSG_MAX_LEN = 128. Message duration: 3.0 seconds.

The following elements belong only to the isolated host diagnostic and are not
claims about Saturn coordinates, palette ownership, or retail widget meaning.

## HUD Elements

### 1. Compass (Top-Left, 24x24 px)
- Black background filled rectangle
- 4 direction dots (N/E/S/W) at radius 8 from center
- Active direction: N=light gray, E=yellow, S=brown, W=cyan
- Current direction shown as 3x3 bright block

### 2. Movement Arrows (Bottom of Viewport)
- Left arrow: x=40, y=138, w=12, h=10, color 7 (dark gray)
- Forward arrow: x=100, y=138, w=40, h=10, color 7
- Right arrow: x=190, y=138, w=12, h=10, color 7
- Turn left: x=60, y=150, w=20, h=8, color 7
- Turn right: x=160, y=150, w=20, h=8, color 7
- Back: x=100, y=150, w=40, h=8, color 7

### 3. Message Line (Very Bottom, y=190)
- Full-width black bar (320x10 px)
- Small white dots at (4,194) and (5,194) as message indicator
- Messages queue with 3-second display duration

### 4. Warning Icons (Top-Right)
- Food warning: x=295, y=2, 6x6 px, color 6 (brown)
- Water warning: x=305, y=2, 6x6 px, color 13 (light cyan/blue)

## HUD Update Cycle (diagnostic only)

```c
void fs_hud_init(FS_HUD *hud)       // zero-init, set msg_duration=3.0f
void fs_hud_tick(FS_HUD *h, float dt)  // advance timer, pop expired
void fs_hud_render(const FS_HUD *h, uint8_t *fb)  // blit to 320x200 fb
void fs_hud_message(FS_HUD *h, const char *text)  // enqueue a message
```

Render target: 320x200 8-bit indexed framebuffer with palette system. No Nexus
launcher or engine production path calls these functions.

## DM1 vs Nexus HUD Comparison

| Feature | DM1 | Nexus V1 (Firestaff) |
|---------|-----|-----------------------|
| Health display | Text overlay in right panel | champ_hp[] (not rendered yet) |
| Compass | ASCII directional | Diagnostic-only procedural rose |
| Movement arrows | Sprite bitmap | Diagnostic-only hard-coded rectangles |
| Messages | Bottom text line | Diagnostic queue; no Nexus event owner |
| Food/water warnings | Numeric text | Diagnostic-only icon blocks |
| Champion portraits | FACE.BIN | Retail face indices and per-slot tile staging are bound. Display placement and timing remain open. |
| Stamina/mana bars | Text in DM1 | Tracked (not rendered) |
| Panel system | Right-side dynamic panels | Single HUD overlay |

## Whats Implemented vs Whats Missing

Implemented only in the isolated diagnostic: compass rose, movement arrows,
message queue with timed dismiss, and food/water warning icons.

Nexus production now has authenticated champion-panel geometry from retail
`DM.BIN` (12 stat bars, 4 inventory slots, 8 equipment slots) exposed through
the engine handoff. It still lacks authenticated pixel/CLUT ownership for
stat bars, portraits, spell symbols, inventory art, status effects, VDP2
minimap placement, and Saturn-owned message text binding.

### Authentic frame-300 composition audit

The retained Japanese retail gameplay capture
`nexus_face_vdp2_hud_join_20261030/capture-301` provides one same-frame audit
point (VDP1 frame 300, VDP2 serial 301). All 224 VDP2 row records identify an
enabled NBG0 512x256 8-bit bitmap at byte offset zero. Its rendered 320x224
RGB output matches the corresponding Ymir output at all 71,680 pixels. This
proves output parity for that captured frame, not source ownership or a
general-purpose compositor.

The authenticated source scan decoded 410 retail resources, including
`STABG.BIN` (SHA-256
`7b8e44ffd1249175da1c407993b983a26bc180204e63f9b69274014b336c6913`), and
found no exact NBG0 bitmap source match. The STABG palette also has no exact
match in captured VDP2 CRAM. A raw-byte scan of captured VDP1 VRAM found exact
bytes for only 3 of STABG's 791 8x8 source tiles; one is the all-zero tile.
These are bounded negative byte-join results: they do not rule out decoded,
repacked, or transformed STABG data.

The frame's VDP1 trace contains 68 textured draws, of which 66 have exact
retail DGN image matches and 51 also have palette matches (15 use direct
colour). Two textured commands remain unmatched. This binds many scene draws
to DGN bytes, but does not bind the visible status bars to STABG, HUD widgets,
or live champion state. HUD placement, CLUT ownership, and runtime value
binding therefore remain gated.

The same frame's normal 8bpp sprite at command row 80 is joined to Japanese
retail `MENU.BPK` entry 144: its decoded 16x41 indexed surface matches all 656
captured VDP1 VRAM bytes at offset `0x643c0`, and each nontransparent palette
index used by the sprite matches the same-frame VDP2 CRAM entry. The composed
frame's 431 visible row-80 pixels have inclusive bounds `(64,4)`–`(75,44)`.
The regression checks these bounds using the command-owner plane. This accounts
for the row's 431 visible pixels as a retail menu-archive sprite. A separate,
complete cold-boot SCU-DMA capture records transfer 3303 writing 1,312 bytes
to VDP1 offset `0x643c0`; its first 656 payload bytes match the same retail
entry exactly and the full payload matches that run's final VRAM snapshot.
These DMA and gameplay command observations come from separate emulator runs;
the cold-boot trace has no command reads from CMDSRCA `0xc878`, so timing and
consumption are not joined. The sprite's UI meaning and live champion-state
binding also remain unknown. See
[`../nexus_vdp1_row80_scu_dma_source_join.md`](../nexus_vdp1_row80_scu_dma_source_join.md).
The capture-only regression verifies the source and palette join while
keeping runtime renderer admission closed.

The other 60 previously capture-classified pixels come from command row 79, an
authenticated untextured VDP1 polyline from the Ymir-captured Japanese retail
execution. Its four vertices form a 16x16 outline at `(272,8)`–`(287,23)`;
PMOD is `0x00e0` and CMDCOLR `0x7083` selects VDP2 CRAM entry `0x83` with
priority index 7. That same-frame CRAM word is `0xe73f`. The integer line
replay records 64 edge writes; four corners are written twice, so the command
owns 60 unique pixels in the composed frame. The captured execution binds the
pixels and palette entry to that VDP1 command, but the outline's HUD meaning
and state owner remain unverified.

## Next Steps
1. Bind the remaining HUD widget ownership and placement from authenticated
   Saturn captures, including status values and their original-data sources.
2. Bind FACE.BIN palette/VDP1 command ownership before portrait blit.
3. Bind FONT256/SLEV text and attribute consumers before message rendering.
4. Bind SMAP00-15 VDP2 placement and explored-state writes.

### Native-height host composition

When the source-rendered mesh route is admitted, the host now composes the
viewport and the selected retail STABG panels into a 320×224 RGBA frame.
The independent STABG palette and all 224 viewport rows are preserved.
The source-bound pointer overlay is applied to the same native frame.
The compositor regression checks every output pixel with authentic STABG
panels and a diagnostic viewport colour pattern. The runtime route still
requires its existing scene and material receipts. An end-to-end playable
Nexus frame has not yet been verified.


### Retail leader marker and live selection

The Japanese retail MENU.BPK entry 144 decodes to a 16×41 indexed sprite.
Four native Ymir screenshots show all 431 nontransparent pixels at
`(64 + 64 × slot, 4)` for slots 0 through 3. The slot-2 capture binds the
sprite to VDP1 command `0xcd80`, source `0x643c0`, 8bpp mode and color word
`0x6000`. All 656 source bytes match VRAM, and all 431 visible framebuffer
words match the source indices. The three used palette words match captured
CRAM. The host composites this marker after the STABG panels when the
authenticated Japanese archive and native scene route are available.

The SH-2 leader-selection routine uses the live index at `0x0608009c`,
checks the first longword of each 0x13c-byte champion record for nonzero
health, and updates the old and new record flags and redraw bits. The host
leader cycle shares the selection rule. Its flag writes remain separate from
the host champion model.

Run `scripts/verify_nexus_hud_leader_marker.py` with the retained capture
directory, the three-slot screenshot directory, and the fourth screenshot.
The verifier requires Pillow and checks the original archive, capture hashes,
VDP1 command and framebuffer, palette, and all four screenshots. Original
media and captures remain outside the repository. The English archive
contains the identical entry 144 and used palette words. The French archive
has a localized 16×41 entry with 302 opaque pixels and the same used palette
words. All three retail discs contain the identical DM.BIN, including the
leader-selection routine. The host accepts each authenticated archive with
its own byte fingerprint and decodes its own sprite. Native placement has
been captured for the Japanese version. English and French placement still
await independent emulator captures. Pass `--regions` to the verifier with
the extracted English and French BPK and DM.BIN files to check the regional
source identities and palette words.

### Reusable HUD storage

The gameplay rendering workspace owns a HUD workspace for sequential
marker drawing and composition. It retains the panel, VRAM, CRAM, frame
and scanline buffers across frames. Direct HUD callers can also create
and destroy a workspace explicitly. A workspace must not be used by
concurrent renders.

The retail HUD test compares repeated renders with the independently
composed reference and checks that invalid reservations leave the output
unchanged. The viewport integration test also renders successive frames
using the owned storage.

The HUD workspace also owns the VDP2 gameplay compositor scratch, including
the three decoded background planes, priority planes and VDP1 transfer
buffer. Static and scanline composition reuse the same storage. Each
composition rebuilds the planes from the supplied frame state.

### Captured panels and party changes

When a capture already contains panels, the HUD retains the captured image
while the bound party count and leader remain unchanged. A change rebuilds
the panels from STABG. Removed slots are cleared using the verified transparent
pattern in the first NBG2 column. The rebuild rejects a nontransparent margin
or an overlapping character reservation. The original captured memory remains
unchanged.

When a gameplay session accepts a display capture, it identifies the captured
party count and leader from the STABG pixels and their CRAM colors in the
supported NBG2 page. Empty slots must be transparent. Ambiguous, incomplete
or mismatched panels are rejected. The captured party can differ from the
native party. The next render rebuilds the panels for the native selection.
The frame-300 regression compares removal of a captured second panel against
a separately cleared reference. The gameplay regression identifies four
captured panels with leader slot 2 and renders the native party in their place.
Rebuilt panels use source artwork.
The native presentation draws three bars per party slot from the live
values. The rectangles come from the authenticated DM.BIN action-0x2d
table and the colours from the authenticated STABG palette. The
decompiled fill calculation and a controlled Ymir capture establish
the dynamic raster described below.

The Japanese Ymir stat-bars capture binds the 14x24 group at
`(17 + 64 * slot, 18)` to NBG0 bitmap bytes and CRAM. Each group has
288 opaque pixels in three four-pixel columns. Its stepped top edges use
palette indices `0x11/13`, `0x21/23`, `0x31/33` and `0x41/43` for
slots zero through three. The source palette words match CRAM. All 1,152
opaque pixels also match the screenshot. The capture's VRAM SHA-256 is
`b5f11a21e340e86bc62876994690c76b5c017ffe95e189b8a0cbebd3b5d334ea`
and its screenshot SHA-256 is
`6d44dbe4971c4ad9ec1ed910daf655fd61eb583a625ff087f54b7e4149924345`.
The real-data `nexus_v1_hud_stat_bars_real` test checks the four
rectangle fingerprints and the partial-group guard. Set
`FIRESTAFF_NEXUS_DATA_DIR` to the retail data directory.
The independent capture check can be rerun with
`python3 scripts/verify_nexus_hud_stat_bars_capture.py <STABG.BIN> <capture-directory>`.
The directory must contain the pinned Ymir VRAM and CRAM dumps named
`vdp2-vram.bin` and `vdp2-cram.bin`. It verifies the source palette,
all four indexed rectangles and the RGBA fingerprints used by the C test.
Complete HUD parity remains unverified.

The gameplay profile can set `marker_after_scene` to resolve the leader
marker ordinal after the current scene queue. This handles changes in the
number of scene faces as the player moves. The pinned frame-300 trace has
68 textured scene draws before the marker and no subsequent draws in all
301 recorded frames. Verify it with
`python3 scripts/verify_nexus_hud_marker_order.py <vdp1-command-trace.csv>`.
Other scene profiles may still supply an explicit marker ordinal.

### Updating scanline-bound gameplay sessions

`nexus_v1_gameplay_session_update_from_capture_scanlines` accepts a verified
same-frame VDP2 capture and line-start register snapshots. It validates the
supported register profile and copies the snapshots into the session before
publishing the update. Ordinary updates reject active scanline bindings so a
new frame cannot silently reuse old line state. Pass a null line pointer and
zero metadata to the explicit API to select a verified static frame instead.
The real-data scene test checks static equivalence, snapshot ownership,
invalid-line rejection and the transition back to static composition.

### Stat bars in the gameplay priority stack

The source-bound gameplay HUD inserts the verified stat indices into NBG0
before VDP1/VDP2 priority, color calculation and color offsets. It checks the
active NBG0 profile and compares the used palette entries with the live CRAM
snapshot. A mismatched palette leaves the captured layer unchanged. The
native RGBA presentation uses the same fill calculation and STABG palette.

The real-data regression compares the bar interiors and gaps with the
two-panel frame-300 capture. Its top rows differ from the separately verified
capture because the stat ratios can differ. A priority-stack regression
checks that winning VDP1 pixels survive an NBG0 change.

The stat indices describe bitmap coordinates at VRAM zero in the retail
512x256 NBG0 profile. Composition samples them through the same scroll and
fixed-point increments as the bitmap, including per-line state. A real-data
regression shifts captured pixels and compares both static and scanline
composition with the original pixels restored in VRAM. Other bitmap layouts
remain unbound.

When a captured party loses a slot, the HUD removes the corresponding NBG0
stat group alongside the NBG2 panel. It accepts the observed full and
frame-300 top-edge patterns, or an already empty group, with matching STABG
palette entries. Unknown pixels reject the composition before publication.
The retail regression compares the result with an independently cleared
capture and checks rejection of an unexpected bitmap pixel.

### Independent four-slot HUD capture

The isolated Ymir slot-5 replay produced the same four full-bar raster and
palette fingerprints in a second capture. Its VRAM SHA-256 is
`6aa2ce3dcbdaab7de3146aeb51c46ccc9f7e9412d6c0bd093f66b049a2ad2f81`
and its CRAM SHA-256 is
`5e658eb12a882827a6c37064dac379d8b56b0f42c1ee819557aa6328c1b7a4d4`.
The capture is retained on TRV2 in
`/home/trv2/.codex-scratch/nexus-24h-20261216/ymir-profile-partial-audit-slot5-20261219/dumps`.
Run the verifier with `--profile slot5` and that directory. The profile
establishes full bars only. Its complete write trace does not establish a
controlled decrease in any stat.

### Diagnostic stat probes

`scripts/make_nexus_bkr_stat_probe.py` creates a separate diagnostic
backup image from the pinned four-champion retail save. It changes only one
current stat in one selected slot and refuses to overwrite an existing
output. For example

```sh
python3 scripts/make_nexus_bkr_stat_probe.py \
  nexus-four-champion-retail-written-20260926.bkr health-probe.bkr \
  --slot 0 --stat health --value 20
```

Install the copy as `state/bup-int.bin` in an isolated Ymir profile and
cold boot the retail disc with `--debug`. Loading an emulator state can
restore its own backup RAM, so it cannot establish that the modified
backup was consumed. Compare the resulting WRAM, VRAM and screenshot
against an otherwise identical retail-save control. The modified image is
diagnostic input and does not establish a retail-authored save or a
verified partial-bar raster.

### Diagnostic health decrease in Ymir

A checksummed diagnostic copy of the four-champion retail BKR changed
slot 0's current health from 47 to 20. A cold boot in an isolated Ymir
`--debug` profile loaded the copy through the retail Continue menu.
The captured runtime values were health 21/47, stamina 65/67 and mana 19/20
for slot 0. The other slots retained health 47/47, stamina 66/67 and mana
19/20. The first slot's left column contains 14 rows of index `0x11` and
10 rows of `0x13`. The two adjacent columns and the other slots retain
the near-full edge pattern.

The diagnostic capture is retained on TRV2 at
`/home/trv2/.codex-scratch/nexus-24h-20261216/ymir-health-probe-20261219/dumps`.
The VRAM SHA-256 is
`4c687a6b5e7ef61151ccccfcc5375a920279442c41915f3f7702e6899a3d052b`.
Run `python3 scripts/verify_nexus_hud_partial_health_capture.py <STABG.BIN> <capture-directory>`
to check the pinned RAM, VRAM, CRAM, register identities and all four
groups. The runtime renderer now uses the live health, stamina and mana
values. DM.BIN `FUN_060294e2` reads the three current/maximum pairs
at offsets 0/4, 8/12 and 16/20 of the selected champion record.
`FUN_060236ba` scales each value by the rectangle extent, divides by
the maximum and clamps to the extent. The verified vertical rectangle
is 24 pixels tall and fills from the bottom. Its empty and filled
palette indices are the slot base plus 1 and 3 respectively.

The captured 21/47, 65/67 and 19/20 values produce 10, 23 and 22 filled
rows. The real-data C test can compare the generated indices against
every pixel in the capture by setting
`FIRESTAFF_NEXUS_HUD_PARTIAL_CAPTURE_DIR` to the dump directory.
Pass `--dm <DM.BIN>` to the Python verifier to check the pinned SH-2
instruction sequences and color table as well. The older full-profile
helper remains available for capture compatibility.

### Observed party-stat updates

A 3,000-frame Ymir `--debug` capture loaded the control save state and
recorded all SH-2 writes in `0x0607fba0..0x0607ff6c`. The complete trace
contains 18,066 writes with no dropped rows. Each of the four champion
records has a stride of `0x13c`. For slot 0, stamina changed from 65 to
66 at capture frame 939, then to 63 and 65 at frame 1963, and to 66 at
frame 2987. Mana changed from 19 to 20 at frame 1963. The other slots
show the same sequence starting at stamina 66.

The stamina writes come from `FUN_060360fc` at `0x06036158`, called by
`FUN_060361a8`. The mana write at `0x06036272` follows a clamp to the
maximum. The caller at `0x06036964` is within `FUN_060366b8`.
The 1,024-frame spacing belongs to this captured state. Establishing
the general timing and cost inputs requires further traces before
enabling a native stat tick.

The trace, receipt and before/after Work RAM dumps are retained on TRV2
under `/home/trv2/.codex-scratch/nexus-24h-20261216/ymir-stat-party-complete-20261219/dumps`.
The before dump is from the control capture used to save slot 6. Copy
`wram-hi.bin` from that control capture as `before-wram-hi.bin` alongside
the three trace files. Run
`python3 scripts/verify_nexus_saturn_stat_tick_trace.py <DM.BIN> <capture-directory>`
to verify the source bytes, receipt and replay of all four stat records.

Separate read-register captures at `0x0603614e` and `0x0603625c`
record the inputs to the stamina and mana writes. The observed stamina
costs are -1, 11, -2 and -1 in order. The positive cost is scaled to
3 by `FUN_060360fc`. At frame 1963 the mana recovery amount is 1.
The source arithmetic is available in `nexus_v1_saturn_stamina_step`.
It leaves damage dispatch and subsequent flag updates to the caller.
The normal-mode clock in `nexus_v1_saturn_stat_clock_step` models the
accumulator at `0x06080994`, countdown at `0x0604b8f0`, and phase at
`0x0604b8ec`. In the control capture, the caller supplies delta 1 on each
of 3,000 frames. The accumulator wraps at 128 and the countdown expires
after eight wraps. The resulting events at frames 939, 1963 and 2987
match the stat writes. The phase argument follows the bit permutation in
`06036936..0603694a`. The special mode at context offset `+0x31` remains
outside this helper. Gameplay still needs a source-owned initial clock,
elapsed-time input and per-champion cost inputs before it can use the clock.

The initializer at `06035166` writes zero to the accumulator, countdown and
phase cells. The bounded clock accepts that state. Its first wrap expires the
zero countdown and reloads it to seven for a delta of one. The verifier also
checks direct calls from the conditional reset at `0602e5ac` and `0602e5d2`
and the BKR champion import routine at `0602eb72`. These references establish
use in those paths. New Game timing and subsequent writes still require a
paired trace.

Run the clock verifier with `--timers <directory> --accum <directory>` to
check the two additional complete write traces. They are retained on TRV2
under `ymir-stat-clock-timers-20261219/dumps` and
`ymir-stat-clock-accum-20261219/dumps` in the same scratch directory.
The primary capture is `ymir-stat-clock-20261219/dumps`.

The register CSVs are named `cost-registers.csv` and
`mana-registers.csv` in the copied evidence directory. They come from
`ymir-stat-regs-full-603614e-20261219` and
`ymir-stat-regs-full-603625c-20261219` on TRV2 respectively.
Pass `--cost-registers <file> --mana-registers <file>` to the verifier
to check the pinned snapshots.

## Retail portrait slot staging

Retail `FUN_060355c4` reads the champion slot's runtime face index at
`+0x32`, looks up the FACE.BIN record and stages its decoded pixels in
tile order. It ORs the party slot into the upper two bits of each pixel.
The native `nexus_v1_face_bin_prepare_slot` helper prepares those 49 tiles
and the 64 source palette words. The real-media test checks all 20 portraits
in all four slots against the decoded source and its palette bytes.

This preparation does not establish visible VDP2 pattern references,
clipping, palette upload timing or a complete HUD presentation route.

`nexus_v1_face_bin_upload_slot` writes the prepared tile span into the
byte-addressed VDP2 VRAM view at `0x23c80 + slot * 0xc40` and the source
palette into canonical CRAM at `0x400 + slot * 0x80`. The caller owns CRAM
mirroring and upload timing. The authentic two-champion Ymir capture verifies
all 3,136 bytes of portrait 02 at the first destination and the palettes for
portraits 02 and 03 at the first two destinations. The four-slot layout is
also tested against the decoded source. Resident bytes alone do not establish
visible pattern references or portrait placement. The optional
`FIRESTAFF_NEXUS_FACE_CAPTURE_DIR` test setting points to the capture dump
directory for the byte comparison.

`nexus_v1_hud_scene_upload_party_faces` resolves the current party's
portrait indices from the champion pool. The batch upload prepares every
portrait before writing any destination, so an invalid later slot leaves
both memory views unchanged. The real-roster test checks selection and
failure behavior. The caller supplies the source bytes and owns the timing
and display references. This helper does not yet submit a visible HUD layer.

The HUD scene regression also composes the pinned partial-health capture
through the live party-stat overlay. It removes the original NBG0 bar pixels
and compares the resulting framebuffer in all four bar groups with the
original captured VRAM composition. Set `FIRESTAFF_NEXUS_HUD_PARTIAL_CAPTURE_DIR`
alongside the frame-300 scene test inputs to run this check. The comparison
covers the bar rectangles, and retains the scene test's VDP1 surface.

When live stat geometry is supplied, HUD composition now requires a complete
bar group for each party slot. An invalid value or unsupported palette rejects
the frame without changing the output or receipt, preventing stale captured
bars from being presented as current values. The partial-capture scene test
checks this failure behavior alongside the four-slot pixel comparison.

The live stat-index and RGBA helpers validate every party member's stat
values before writing any pixels. An invalid final slot leaves the entire
output unchanged. The full-profile helpers retain their partial-group
behavior. The real-data test covers both the invalid final slot and the
pinned partial-health capture.

The verified gameplay capture profile reserves the eight STABG stat colors
at CRAM indices `0x11/0x13`, `0x21/0x23`, `0x31/0x33` and
`0x41/0x43`. Session installation and capture refresh restore these words
from the authenticated STABG palette in the session's private CRAM. Other
entries remain owned by the display producer. The reservation is opt-in for
other HUD inputs. The cold-game integration test corrupts the supplied words
and checks restoration on both paths while preserving the supplied capture.

The verified gameplay session now loads and authenticates FACE.BIN and
stages the current party's portraits in the reserved VDP2 spans during HUD
preparation. The HUD workspace caches each decoded slot until its portrait
index or immutable source changes. The real-media test compares all four
slots and palettes with the independent batch uploader, checks cache reuse,
and verifies that an invalid final portrait leaves both memory views intact.
This establishes staging during gameplay. Visible portrait placement and
pattern references still require a matching source-bound display trace.

The decoded portrait RGBA palette follows the same Saturn CRAM channel
order and five-bit expansion as the Ymir VDP2 compositor. The low five bits
are red and the high five color bits are blue. The real-media test checks
all 1,280 palette entries against their source words. Raw palette upload
continues to preserve the original words.

The read-only `scripts/analyze_nexus_face_name_references.py` compares the
four staged tile and palette spans against the authenticated Japanese
FACE.BIN and scans a specified two-word NBG2 name page for references to
those spans. On the frame-300 capture, slots 0 and 1 match portraits 2 and
3 respectively. The page at `0x60000` contains no references to either
staged span. Slots 2 and 3 do not match a complete staged portrait.
A reference alone does not establish visibility. Layer enable, scroll,
priority and window state still need to be checked for the same frame.

The optional `--viewport` check follows the native NBG2 plane, page, scroll,
flip and character addressing for the supported two-word 8bpp profile. It
reports the screen bounds and nonzero pixel count of references into the
staged portrait spans. On the retained frame-300 capture and the cold-game
capture, NBG2 is enabled with zero scroll and neither viewport references
those spans. This rules out that specific placement in these snapshots.
Layer priority, windows, scanline changes and VDP1 composition remain outside
the check, so it cannot establish final visibility. The focused Python tests
exercise a flipped, partially scrolled tile and rejection of a disabled layer.
