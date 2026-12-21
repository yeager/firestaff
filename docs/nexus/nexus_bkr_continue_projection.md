# BKR Continue projection

The bounded projection in `nexus_v1_bkr_continue_projection` consumes the
validated payload receipt from `nexus_v1_saturn_bkr_nexus_payload_probe`.
It provides a candidate native pose and applies the verified health, stamina
and mana pairs and leader slot to a party whose roster order has already been established.

The desktop Load menu now reads the selected internal or cartridge slot through
`nexus_v1_bkr_device_presenter_read_selected`. The reader validates the card
again and checks the entry metadata against the displayed selection before
publishing the payload. A failed read leaves the title session active. Complete
world restoration remains unavailable until the saved world is bound to the
live engine state.

The retail Continue transfer copies payload offsets `+0x10..+0x17` to
WRAM-HI `0x06064544..0x0606454b`. Paired movement traces map `0x8000` to North and `0x4000` to East.
The vector producer at `0x0601ac24` adds sine to the first horizontal
component and cosine to the second. Its fixed multiply shifts the signed
product by 16 bits. The retail trig table gives `0x0000` South and
`0xc000` West using the same coordinate mapping. Noncardinal headings
are rejected. Direct movement captures for South and West remain open.
The pose bounds are checked against the native level and map limits.
`nexus_v1_bkr_continue_resolve_pose` additionally checks the caller's loaded
level index and its DGN cell before returning the pose. The caller must
authenticate the DGN and bind its level index. Failed resolution leaves the
destination unchanged.

The decompiled loader projects each `0xe0`-byte record from payload offset
`0x11c` into a `0x13c`-byte runtime record. Source offsets `+0x3c` and
`+0x3e` become runtime offsets `+0x08` and `+0x0c`. The traced updater
subtracts from and clamps these values as documented in
[the SH-2 analysis](nexus_sh2_startup_decompilation.md). The projection
copies them into the corresponding native stamina fields. The signed
leader slot at payload `+0x61` is checked against the record count at
`+0x62` and applied as a party-slot index.

The caller supplies the existing party in retail record order. The operation
validates every slot before changing any field and rejects duplicate or
out-of-range champion indices. The projection preserves all other fields.
The source `+0x38/+0x3a` and `+0x40/+0x42` pairs project to runtime
`+0/+4` and `+0x10/+0x14`. The New Game initializer fills those
cells from PLRD health and mana respectively, as documented in
[nexus_save_format.md](nexus_save_format.md). The mana updater also
increments the current value toward its maximum. Names, equipment,
inventory, world state, card selection and the full load transition remain
unresolved.

The real-data test uses the four SHA-256-pinned retail-written BKR images under
`FIRESTAFF_NEXUS_DATA_DIR`. It checks the pose against the source tuple,
checks stamina against the raw source records, and verifies atomic rejection
of invalid slots, leader indices, headings and coordinates. Run the
`nexus_v1_bkr_continue_projection_real` test when the corpus is mounted.


Set `FIRESTAFF_NEXUS_BKR_LEVEL_DIR` to the authenticated DGN directory when
running the projection test to exercise the level-cell checks. The test
pins Japanese LEV01.DGN and checks valid saved positions, a mismatched level,
an out-of-bounds coordinate and a blocked cell. The full Continue transition
and other saved world fields remain unbound.

`nexus_v1_bkr_continue_apply_party_pose` validates the card payload,
resolves the saved position against the caller's authenticated level and
applies portraits, vitals and leader selection to the bound party. It
commits both destinations only after every check succeeds. The caller
must establish the roster's retail record order. This helper leaves the
remaining world state and the live Continue transition to the caller.
The real-card test exercises successful projection and unchanged outputs
for a mismatched level, damaged checksum and duplicate party binding.

## Runtime record projection

`nexus_v1_bkr_continue_project_row` applies the documented retail record
copies to an existing Saturn-order runtime row. It validates the payload and
champion index, converts signed halfwords to longwords, and preserves bytes
outside the observed copies. The record includes the Magic composer and saved
sequence fields. The caller must supply the initial row state for unmapped
bytes. The helper does not establish a complete Continue transition or bind
the row to the desktop party. Four authenticated cards exercise the bounded
projection in `nexus_v1_bkr_continue_projection_real`.

## Load-panel slot label

`nexus_v1_saturn_bkr_format_slot_label` formats the parsed directory comment
using the retail callback's trailing difficulty suffix. All four authenticated
cards exercise the observed `N` to ` NORMAL` path. The `E` to ` EASY`
branch is supported by retail decompilation and still lacks an authentic
runtime capture. Unknown suffixes and non-ASCII comments are rejected.
The formatter does not draw the label or admit the Continue transition.

The label encoder follows the uppercase, digit, space and colon branches of
the Japanese retail converter at `0x06039ab8`. The real-card test compares
its complete output with the frame-6 SH-2 writes at `0x06039ba6`,
`0x06039baa` and `0x06039bb6`. Glyph identifiers can contain zero bytes, so
the encoder returns the byte count including the final terminator.
Other characters are rejected until their consumer paths are verified.

## Load-panel glyph raster

The Japanese retail `RLOWFIX.BIN` (SHA-256
`f2686bf3d6b971c5eaa613b2619b7e1bb7958a8045876296a83509f137be18b0`)
contains the 6x12 FONT012 bank at offset `0xc0`. The traced slot callback
writes the label at NBG0 coordinate (26,56), advancing six pixels per glyph.
The source glyph index is the ASCII code minus 32 for the observed label.
The renderer preserves zero pixels and checks the full source identity.

For the authentic `B01  0:06 NORMAL` card, all 397 nonzero pixels match the
frame-6 SH-2 writer trace and the frame-659 Ymir VRAM snapshot. The real-card
test checks the full plane fingerprint. Set `FIRESTAFF_NEXUS_RLOWFIX_FILE`
to the Japanese source file and optionally `FIRESTAFF_NEXUS_LOAD_VRAM_FILE`
to the retained VRAM snapshot. Setting `FIRESTAFF_NEXUS_MENU_BPK_FILE` also
checks the combined source fragments and label against that snapshot.
Other label positions remain unverified. The renderer
does not activate the Continue transition. The independent
`scripts/verify_nexus_bkr_label_raster.py` verifier accepts the original
RLOWFIX, BKR, write trace, trace bundle and VRAM snapshot as arguments.

The first-slot selection outline is drawn by the retail byte writer at
`0x060232b4`. Its frame-6 trace covers the 108x14 outline at (26,56).
The frame-659 snapshot contains index `0x83` on all 240 edge pixels.
Ghidra decompilation of Japanese DM.BIN `FUN_0603242c` and
`FUN_06032162` shows both callers pass `0xffffff83` to the outline writer
`FUN_060232b4`. The index is fixed and its CRAM colour changes. The
source-bound outline adapter uses 0x83 for this observed selection.

## Complete observed Load-panel NBG0 plane

The first-slot compositor combines the authenticated MENU.BPK surfaces,
FONT012 heading and slot label, and the selected-row outline. The heading
background is the opaque 96x18 entry 59 at (107,27). Both the SH-2 and VDP2
bus traces record all 1,728 source pixels. The six Japanese heading glyphs
match 299 writes from FONT012 bank 1 at (111,30). The source glyph order is
bound to this observed heading.

With the retail outline index 0x83, the composed 320x224 NBG0 plane matches
all 71,680 indices in the retained frame-659 VRAM snapshot. The test checks
the entire plane and rejects modified source data atomically. Run
`scripts/verify_nexus_load_heading.py` with the original MENU.BPK, RLOWFIX.BIN
and capture directory to reproduce the heading join. The caller must provide
the authenticated sources and first selected card. Other VDP layers, input
ownership and the live Continue transition remain separate work.

`nexus_v1_bkr_compose_first_load_scene` rebuilds the observed NBG0 plane
and its animated palette, then composes it with the supplied verified VDP
state. The caller supplies the same-frame VDP1 surface, other background
layers and back screen. The supported NBG0 bitmap is at VRAM zero with
zero scroll and palette offset. The real-data regression compares the
result with composition from the authenticated frame-659 VRAM, CRAM and
registers using an empty VDP1 surface. It does not establish a complete
native Load screen or a live Continue transition.

## Observed Load-panel NBG0 palette

`nexus_v1_saturn_bkr_load_nbg0_palette` reads the Japanese MENU.BPK PALT
and replaces index 0x83 with the caller-selected word from RHIFIX.BIN PALT
version 0. Retail `FUN_06038e30` and the SH-2/VDP2 trace establish the
four-frame sequence described in `nexus_startup.md`. The caller supplies the animation index. The adjacent palette clock models
the four active calls between writes and wraps the index modulo 32. It
initializes after a known write and leaves activation and call timing to
the caller. This helper does not reconstruct the complete CRAM.

Set `FIRESTAFF_NEXUS_RHIFIX_FILE` to the authenticated Japanese RHIFIX.BIN
and `FIRESTAFF_NEXUS_LOAD_CRAM_FILE` to the frame-659 CRAM snapshot when
running the real-card test with the MENU.BPK and VRAM variables above.
The test checks all 32 source words and compares every nonzero pixel in the
composed plane with captured CRAM at index 31. Unused palette entries can
differ from the live CRAM. The helper is not yet connected to the live menu.

The outline immediate can be checked against the authenticated Japanese
DM.BIN with `scripts/verify_nexus_load_outline_source.py`. The Ghidra
callers pass the sign-extended immediate to the border writer.

## Observed Load-screen VDP1 icons

`nexus_v1_bkr_rasterize_load_icon` joins the three scaled 16×16
8-bpp sprites at command indices 11–13 to Japanese MENU.BPK entries
90, 96 and 97 respectively. The adapter verifies the archive, decodes
the source image and checks its bytes against the command's VRAM span.
It preserves native VDP1 words and delegates clipping and stepping to
the existing Ymir adapter. The caller supplies verified same-frame
command and coordinate state.

The real-data test can compare the resulting pixels with the frame-559
VDP1 framebuffer. Set `FIRESTAFF_NEXUS_LOAD_DISPLAY_CAPTURE` to the
directory containing the hash-pinned `vdp1-vram.bin` and
`vdp1-fbs.bin` from the paired capture. The later command 14 outline
overwrites the selected icon's border, which is excluded from this
comparison. The outline, other VDP1 commands, full color composition
and live menu dispatch remain to be bound.


The source-only entry point
`nexus_v1_bkr_rasterize_load_icon_source` accepts a caller-owned command
and verified state without requiring a VRAM snapshot. The caller must
establish the command-to-slot binding. The capture adapter additionally
checks the source bytes against VRAM. The real-data test compares both
paths' complete word and ownership surfaces.


The paired display regression also composes the reconstructed first-slot
NBG0 and source-rendered icons with frame-559 VDP2 state. It matches the
reference composition using the captured framebuffer and VDP2 memory.
Other VDP1 commands, including the later outline, are retained from the
capture in this test. The matching palette phase is 3. This comparison
does not establish native ownership of those other commands.
The display capture directory must contain the paired VDP1 and VDP2
VRAM, framebuffer, CRAM and register files used by the test.


## First-slot control composition

`nexus_v1_bkr_draw_first_load_controls` reproduces the observed
frame-559 VDP1 control layout from the three retail images and the
observed flat selection border. The command geometry is fixed to this
layout. The caller must establish that it is active. The helper does
not infer selection changes or emulate the SH-2 command producer.

`nexus_v1_bkr_compose_first_load_controls_scene` combines these
controls with the source-built first-slot NBG0 plane. The paired real-data
test compares all 71,680 visible VDP1 words with the capture and compares
the composed frame against the captured VDP1/VDP2 reference. Other VDP2
layers and the active palette phase remain caller-owned. Live menu
dispatch and other selections still require integration.

## Source-only first-slot display

`nexus_v1_bkr_render_first_load_scene` builds the observed first-slot
display using the retail panel, font, icon and palette sources. Its bounded
VDP2 profile uses the visible NBG0 and VDP1 layers and the black back screen.
The frame-559 comparison checks every output pixel against the paired
capture. The caller supplies the RHIFIX phase and the independent control
color. This profile does not cover other selections or establish live
menu timing.

The control border uses CRAM entry 0x0c. A new 20-frame Ymir replay from the
authentic Load-panel state records the writes at SH-2 PC 0x06038e82.
The values rise from 0x801d to 0x801f and then descend. The decompiled
`FUN_06038e30` updates the low five bits and reverses direction at 0 and
31. `nexus_v1_bkr_load_control_palette_step` models one active call
from an established scalar state. Entry 0x0d is cleared by the separate
retail palette loader.

Run `scripts/verify_nexus_load_control_palette_pulse.py` with the
`sh2-memory-write-trace.csv` and matching bundle from the external
`nexus_load_control_palette_pulse_20261220` evidence directory to
verify the bounded trace.

## Load label placement

The source-bound label raster and 108x14 outline also accept a caller-owned
origin through the `_at_nbg0` helpers. The first-slot wrappers retain the
observed (26,56) origin. Bounds are checked before any writes. The real-media
test compares translated glyphs with the traced first-slot raster and checks
the outline and rejected coordinates. Other slot origins and selection
ownership still require retail evidence.

The active menu control pointer is stored at `0x06079e54`. In the paired
Ymir Load replay it points to `0x0607a0d0`. The record has one column and
one row, selection `(0,0)`, origin `(26,56)` and cell steps `(108,14)`.
`nexus_v1_saturn_bkr_decode_load_grid` reads these fields in bus order.
The grid compositor uses the coordinate calculation in `FUN_0603242c` to
place each supplied label and the selected outline. It validates the complete
grid and publishes the plane after every label succeeds. The caller must bind
the active control and card order. Multi-card layout and live selection still
need a paired retail capture.

`nexus_v1_saturn_bkr_decode_load_cursor` also reads the logical dimensions,
viewport origin and wrap flags. `nexus_v1_saturn_bkr_move_load_cursor` follows
`FUN_06032266` for Up, Right, Down and Left, including the one-step viewport
adjustments after a wrap. The caller handles input repetition, callbacks and
global dirty flags. The captured one-card control remains selected through all
four directions. Unit checks also exercise the decompiled wrap branches with
logical cursor states. A multi-card retail trace is still required to verify
the complete navigation and redraw sequence.

`nexus_v1_saturn_bkr_load_grid_from_cursor` binds the moved cursor to the
control's pixel geometry for composition. It checks the control dimensions
and rejects a selection outside the current viewport. The caller supplies
the corresponding visible cards in row-major order.

`nexus_v1_bkr_render_load_grid_scene` carries the bound grid through the
source-only display compositor using the observed Load control sprites and
palette phases. With the captured one-card grid it produces the same frame
as the first-slot renderer at the tested palette phases. The fixed control
sprites and display profile remain scoped to the observed Load layout.

`Nexus_V1_BkrLoadPresenter` combines the bound control, cursor, RHIFIX clock
and control-color pulse. Initialize it with the active control and established
palette states, then call `nexus_v1_bkr_load_presenter_step` once per active
invocation. The render function selects visible entries from the caller's
logical row-major grid. The real-control test checks four successive steps,
palette rollover and equality with the source-only first-slot renderer.
The host still owns input repeat, card discovery, menu transitions and the
display loop. A selection outside the current viewport cannot be rendered
by this bounded profile.

Set `FIRESTAFF_NEXUS_LOAD_CONTROL_WRAM` to the Ymir `wram-hi.bin` dump to
compare the decoded one-card grid with the existing first-slot composition.
The external `nexus_load_navigation_20261220` evidence includes replay logs,
screenshots and the `right/profile/dumps/wram-hi.bin` capture.

## World context header projection

Retail `FUN_0602eb4c` reads a descriptor at payload offset `0x50`.
The descriptor points to the header at `0x60` and the champion records
at `0x11c`. Its direct stores target the world context at `0x06080090`.
`nexus_v1_bkr_continue_project_context` applies those stores to an existing
Saturn-order context, including signed byte and word widening and the
96-byte table at context offset `0x866`. Unwritten bytes remain unchanged.
The packed-table call and subsequent initialization remain separate from
the direct stores. Full world restoration remains unresolved.

The four retail cards exercise the projection and rejection of short output
buffers. Set `FIRESTAFF_NEXUS_BKR_CONTEXT_WRAM` to the authenticated
`wram-hi.bin` from the external
`nexus-bkr-continue-loader-tuple-20261030` evidence package to compare
stable spans against the two-champion Continue run. The test verifies its
SHA-256 first. Other context fields can change during gameplay, so the final
dump is not used as a full initialization snapshot. This projection does not
yet apply the context to the native game.

The packed table begins at payload offset `0x118`. Retail
`FUN_06027b80` reads a big-endian count and writes pairs of words at
context offset `0x64` (the caller passes decimal 100 before decoding).
An index byte is followed by a value byte when bit 6 of the corresponding
DM.BIN flag at address `0x0604aad3` is clear. Otherwise the value is zero.
`nexus_v1_bkr_continue_project_packed_context` checks the Japanese DM.BIN
fingerprint, bounds the input and destination, and preserves unwritten
words. Call it separately from the direct context projection.

All four authenticated saves have zero packed entries. The nonempty
decode follows the decompiled reader and the inverse writer
`FUN_06027af0`, but still needs a nonempty retail save and a paired WRAM
capture. The payload probe checks the descriptor and section bounds. Set `FIRESTAFF_NEXUS_DM_BIN` to the Japanese DM.BIN when running
the real-data projection test to check the empty table and rejection
paths.

## Saved world and level directory

The outer writer `FUN_0602233a` records the world section at header
offset `0x28`, followed by the global section at `0x2c` and eight
level section pairs beginning at `0x30`. Each pair contains a big-endian
16-bit payload offset and length. The reader `FUN_0602250e` loads the
global section through `FUN_060226f8` and copies the present level sections
to separately allocated storage. The payload receipt exposes these spans
without interpreting their contents.

The probe checks the world descriptor, champion records, timeline size,
contiguous section ordering and declared checksum span. The four authentic
cards each contain one 12-byte global section and one 328-byte level section.
Their remaining directory entries are empty. The writer supports multiple
level sections, but an authentic save containing them is still needed for
runtime verification. The section contents have yet to be applied to the
native world.

The desktop Continue menu also calls
`nexus_v1_bkr_continue_describe_world` after reading the selected slot. This
validates the global section, timeline and each present level layout and object
stream. The result retains offsets into the selected payload, which must remain
available to the caller. The four authenticated cards each exercise one level
section and an empty timeline. Multi-level runtime restoration still needs a
paired retail capture. The descriptor does not modify the live game world.

The menu then checks the saved pose against the canonical installed DGN with
`nexus_v1_launcher_bkr_preflight`. It reads and parses the level without
changing the active engine. Missing or modified level data and blocked cells
reject the pose. The real-card test can exercise this check by setting
`FIRESTAFF_NEXUS_BKR_LEVEL_DIR` to the authenticated retail level directory.
The pose retains the complete saved heading word. Its grid direction uses
the same quadrant rounding as the live Saturn pose binding. The test checks
all 65,536 possible heading words against that binding convention. The
controlled heading sweep establishes the conversion behavior only. The
authentic cards remain the evidence for the saved tuple layout.
The Continue caller at `06021076..06021090` builds a 20-byte stack
argument using the saved X/Y words and bytes from the control record.
The final long is the literal `0x0000e666`. The shared
`nexus_v1_saturn_position_argument` preserves stack bytes 5 through 7.

An isolated Ymir replay from the authenticated title state records five
longword stores in `FUN_0602250e` at `0602254a..0602255a`.
They copy all 20 bytes from payload offset `0x10` to `06064544`.
The saved control therefore includes the fields at offsets 8, 12 and 16.
`nexus_v1_bkr_continue_position_argument` reads the complete saved
control. `nexus_v1_bkr_continue_bind_game_pose` checks the loaded level,
collision cell and game pose, applies the zero-index slot's control-byte
clearing, and binds continuous placement and terrain-derived height.
The caller supplies the stack seed and authenticated DGN.

The trace and WorkRAM are retained outside Git in
`nexus_bkr_control_writers_20261221`. Run
`scripts/verify_nexus_bkr_control_writers.py CARD DUMPS` with that
directory as DUMPS to check the five stores against the original card.
The desktop Continue route still requires full saved-world restoration.

With `FIRESTAFF_NEXUS_BKR_CONTEXT_WRAM` and
`FIRESTAFF_NEXUS_BKR_LEVEL_DIR` set, the real-data test compares the
bound placement against the captured zero-index slot, checks the height
calculation and rejects a mismatched level and invalid offsets atomically.

The bounded SH-2 check in `scripts/verify_nexus_bkr_heading_sh2.py` follows
the retail Continue callback argument through the allocator prefix and into
the slot heading word. It checks the captured heading and four controlled
inputs. Indirect allocator effects are outside the check. The captured actor
word and runtime write context are documented in
`nexus_bkr_continue_initializer_state.md`.

The importer copies the seven statistic triples from record `+0x0c` to
runtime `+0x5a`. The New Game initializer fills those runtime triples
from the PLRD statistics. The native party projection uses the current
byte of each triple for luck, strength, dexterity, wisdom, vitality,
antimagic and antifire. The ordering follows PLRD and the
[ReDMCSB statistic definitions](https://github.com/gondur/ReDMCSB_Release2/blob/master/SOURCE/ENGINE/DEFS.H).
The native model currently retains one value per statistic. Maximum and
minimum values remain available in the projected Saturn row.
The combined party projection also rebuilds the host liveness flag from
loaded health, following the retail leader selector's zero-health check.
The regression includes a checksum-repaired zero-health diagnostic copy.

After the caller allocates the object and resolves the two indirect
destinations, `nexus_v1_bkr_continue_project_object_record` applies the
header and optional pairs, copies the source word at +0x10 through the
first destination and sets bit 0x200 through the second when the source
flag requests an event. The caller handles the event with the allocated
object's flag pointer. Allocation and pointer resolution remain outside
the helper. The diagnostic flag card exercises the indirect write and
failure without a complete destination leaves all buffers unchanged.

The importer expands seven item pairs at record `+0x21` into words
at runtime `+0x110`. A first byte of `0xff` becomes `-1`. The retail
display code at `0x0602b660` uses the first word as an ITEM.IBS
declaration index and reads the second word for item-specific display
state. The native projection maps the seven ordinals to weapon, offhand,
torso, feet, hands, shield and legs. The two hand roles are a host
convention. The remaining armor assignments agree with the carry masks in
the Japanese retail ITEM.IBS declarations and PLRD rows. The projection
recalculates carried weight and rejects nonzero secondary bytes until the
native slot model can retain their state. The remaining native equipment
slots are cleared.

The three further PLRD words are retained in the first three host inventory
positions when they contain byte-sized item IDs. Their original runtime
placement remains unbound. The BKR equipment projection does not restore
the separate inventory object chain.

Set `FIRESTAFF_NEXUS_BKR_ITEM_IBS` to the authenticated Japanese ITEM.IBS
to check the four saved parties against the retail declaration weights.
The test expects the observed four items to weigh 15 in total.

## Saved level section layout

`FUN_06021844` reads nine offset/count pairs from a saved level
section. `nexus_v1_bkr_continue_level_layout` bounds those pairs against
the section's length and checks the record widths used by the traced
consumers. The first four widths are 4, 2, 1 and 1 bytes. The sixth,
seventh and eighth are 8, 44 and 1 bytes. The fifth supplies the function's
returned pointer and the ninth has a separate consumer. Their count
units remain unbound. The layout retains each span including alignment
padding.

The four authentic cards contain the same 328-byte level section.
The real-data projection test checks all nine offsets and counts and
rejects an oversized count. The individual records are not yet applied
to the native world.

## Timeline table projection

The descriptor's end offset at payload `+0x5c` points to the input of
`FUN_0602d5e2`. This routine clears 512 bytes at `0x06079b50` and copies
the declared number of eight-byte records from four bytes after its input.
The bounded projection checks the descriptor offset against the end of the
champion records and limits copies to the declared payload span and table
capacity. The record contents remain opaque.

All four retained retail saves have zero timeline records. The two-champion
WRAM snapshot confirms the cleared table. Nonempty timeline behavior is
supported by the decompiled loop and still needs an authentic runtime capture.

## Portrait indices

Retail `FUN_0602eb4c` copies each saved record's byte `+0x06` to runtime
`+0x32`. The loader calls `FUN_060355c4` for the slot. That routine obtains
the slot through `FUN_06036b58` and uses `+0x32` to index the FACE.BIN
offset table. The two-champion WRAM snapshot confirms the saved indices at
the corresponding runtime record offsets.

`nexus_v1_bkr_continue_apply_portraits` applies these indices to a party
whose record order is already bound. It validates every index before writing.
The indices identify portraits, and do not establish the identity or name of
a champion. The New Game initializer `FUN_0603b014` stores its PLRD ordinal
at the same runtime offset and calls the same face loader, so the native
roster loader now retains the corresponding FACE.BIN index.

## Cartridge slots and multiple rows

Retail `FUN_06021cfc` enumerates `DMNEXUS__01` on internal backup
memory and `DMNEXUS__01` through `DMNEXUS__04` on the cartridge.
`nexus_v1_saturn_bkr_read_nexus_slot` reads an explicitly selected
number and rejects missing or duplicate matching entries. The existing
file reader continues to select slot 1.

An isolated Ymir run used a cartridge directory containing slots 2–4.
The directory names and comments were adjusted to obtain the multi-slot
capture. The payloads were copied unchanged from retail-written saves
and their SHA-256 digests are checked by the real-data test. Selecting
slot 3 and accepting it displayed the four-champion party in gameplay.
The active control in the captured WorkRAM has origin (186, 47),
step (108, 13), four rows and selected row 2. The internal single-row
control has a 14-pixel step. The grid compositor uses the control's
height for the selection border.

The cartridge-active renderer reconstructs both panels, the empty-cell
text, the cartridge heading, the selected row outline and the VDP1
controls from MENU.BPK and RLOWFIX.BIN. The empty text uses FONT012
banks 2 and 1, glyphs 26 and 14. The active heading combines half-width
and full-width glyphs. The active VDP1 controls use MENU.BPK entries
90, 133 and 134. The source-owned scene matched the complete visible
frame composed from the paired Ymir VDP1 and VDP2 capture. Four captures
cover all selected cartridge rows, including the empty first slot.
The source renderer is `nexus_v1_bkr_render_cartridge_load_scene`.

Set `FIRESTAFF_NEXUS_MULTICARD_WRAM` to the selected-slot WorkRAM
capture and `FIRESTAFF_NEXUS_MULTICARD_BKR` to the isolated cartridge
image to exercise slot and geometry checks. Set
`FIRESTAFF_NEXUS_MULTICARD_VRAM` to the paired VDP2 VRAM snapshot
and `FIRESTAFF_NEXUS_MULTICARD_VDP1_FBS` to its VDP1 framebuffer.
For the full scene comparison, set `FIRESTAFF_NEXUS_MULTICARD_DISPLAY`
to a directory containing those files under their standard dump names,
along with `vdp2-cram.bin` and `vdp2-registers.bin`. The usual
MENU.BPK, RLOWFIX.BIN and RHIFIX.BIN variables are also required.
Optional `FIRESTAFF_NEXUS_MULTICARD_ROW0_DISPLAY`,
`FIRESTAFF_NEXUS_MULTICARD_ROW1_DISPLAY` and
`FIRESTAFF_NEXUS_MULTICARD_ROW3_DISPLAY` provide the other selected rows
in the same directory format.
The internal-memory selection is also reconstructed by
`nexus_v1_bkr_render_internal_load_scene`. Its heading and selected
control layout match the paired capture. Set `FIRESTAFF_NEXUS_INTERNAL_DISPLAY`
to the corresponding display directory to compare the complete frame.
The live title and menu dispatch still need to bind this scene.

The device-selection screen is reconstructed by
`nexus_v1_bkr_render_device_selection_scene`. Internal memory, cartridge
and cancel each have a distinct heading and VDP1 control ordering.
Set `FIRESTAFF_NEXUS_DEVICE_INTERNAL_DISPLAY`,
`FIRESTAFF_NEXUS_DEVICE_CARTRIDGE_DISPLAY` and
`FIRESTAFF_NEXUS_DEVICE_CANCEL_DISPLAY` to paired Ymir dump directories
for full-frame comparisons. These captures also verify that neither
load grid's selection border is drawn on the device screen.
The neutral device selection is device 3. It retains the panels and
renders the three small controls without a heading or selection outline.
Set `FIRESTAFF_NEXUS_DEVICE_NEUTRAL_DISPLAY` to its paired dump directory
to verify the complete frame.

The Load navigation reducer models the observed device and slot phases.
Directional input selects internal, cartridge, cancel or neutral in the
device phase. Accept enters the selected slot grid, and Back returns to
the device phase. Accept on an empty slot leaves the grid active.
Accept on an occupied slot returns a load request for the caller to validate
and apply. Back on an active device or Accept on Cancel requests exit.
The caller supplies slot availability and retains the cartridge row when
returning to the device selector. The reducer does not restore world state.

The Nexus_V1_BkrDevicePresenter binds the navigation reducer, independent
palette clocks and source-owned scene renderers. Initialization derives
occupancy from directory entries and checks their slot names. Rendering
rejects changed occupancy until the caller reinitializes the presenter.
A step advances both clocks and returns the navigation result. The caller
owns input repeat and load-request handling. Real-data tests compare all
supported presenter layouts against paired Ymir frames. Live title dispatch
and complete saved-world restoration remain separate integration work.

The presenter also accepts host pointer coordinates in the 320x224 display.
Device hits use the visible VDP1 control centers, with nearest-center
selection where enlarged controls overlap. Slot hits use the observed
panel rectangles. Clicking a slot on the other panel switches to that
device and requests a load only if the slot is occupied. These are host
mouse bindings to the verified pad actions. Pointer events leave the
palette clocks unchanged.

### M11 host presentation

Set FIRESTAFF_NEXUS_INTERNAL_BKR and/or FIRESTAFF_NEXUS_CARTRIDGE_BKR
to explicit Saturn backup image paths to open the Japanese source-bound
Load menu through Continue. The host supports keyboard navigation, mouse
hover and clicks. MENU.BPK, RLOWFIX.BIN and RHIFIX.BIN are read from the
selected game data. The renderer converts verified frames to an exact
indexed palette and rejects frames exceeding 256 colors.

The M11 integration currently keeps the title session active when an
occupied slot is accepted. It validates the selected payload and saved-world
layout, then reports that world restoration is unavailable. Invalid reads
report a save failure. The native quicksave route remains
available when neither card path is configured. The real-media M11 test
exercises menu presentation, navigation, rejected load and return to title.

### Saved level objects

`nexus_v1_bkr_continue_project_level_scratch` applies the direct
stores of `FUN_06021926` for one four-byte part-0 record. The caller
supplies the record ordinal. The helper preserves bytes +2 through +5,
which the retail routine obtains through indirect callbacks.

`nexus_v1_bkr_continue_level_objects` bounds the ninth level part as read by
`FUN_060312cc`. It follows the byte-sized auxiliary offset, handles the
five- and six-byte auxiliary records, and aligns the following object stream
as in `FUN_0602815c`. Each object occupies 0x28 bytes. The four authenticated
retail saves contain four objects and no auxiliary records in the saved
level. This identifies source spans and does not allocate runtime objects.
`nexus_v1_bkr_continue_project_object_header` projects the direct type,
state and coordinate stores into a caller-owned row. It leaves the allocation,
indirect stores and matrix fields to the caller. Set
`FIRESTAFF_NEXUS_BKR_OBJECT_WRAM` to the paired Ymir WorkRAM dump to compare
these fields for the four objects against the live object pool. This capture
was taken after the isolated leader-change save and retains the same level
objects.
`nexus_v1_bkr_continue_project_global` reads the two signed words and six
bytes consumed by `FUN_060226f8` from the 12-byte global section. The same
WorkRAM capture verifies the values at 0x06049b48 and 0x06082cfc.
`nexus_v1_bkr_continue_project_slot_bytes` copies the byte values from
part 7 to offset 2 of 16-byte slots as in `FUN_06021c72`.
The paired WorkRAM verifies all 20 observed slot values at 0x060747a8.

`nexus_v1_bkr_continue_project_entity_pairs` follows `FUN_060219e6`
for level part 1. It scans 20-byte slots for the space marker and writes
the first source byte at +4 and the second as an unsigned word at +6.
The helper checks capacity before writing. The optional WorkRAM test
uses the captured 512-slot table and a retail source pair. The capture
is from later gameplay, so this test checks the projection on real data
and does not establish a same-frame load-time slot assignment.

`nexus_v1_bkr_continue_project_entity_states` follows `FUN_06021a22`
for level part 2. It writes one saved byte to +9 of each type-0x12 slot
or +7 of each type-0x22 slot. The type-0x12 callback remains unbound.
All 46 saved bytes match the corresponding fields in the paired gameplay
WorkRAM. The test verifies the full table remains identical after projection.

`nexus_v1_bkr_continue_project_level_states` follows the part-3 stores
in `FUN_06021ac4`. It updates the high nibble at +2 and the four bytes at +8
in each 16-byte entry, preserving the low nibble. The 0xff terminator
must follow the supplied entries. The 0x60 branch is rejected pending
its indirect callback binding. All eight observed entries agree with
the captured WorkRAM table at 0x060d1b44.

### Frame-409 loader writes

Three bounded Ymir `--debug` replays record the actual Continue writes.
The first records the part-1 pair and all 46 part-2 bytes at the
instructions in `FUN_060219e6` and `FUN_06021a22`. The second records
all eight part-3 writes from `FUN_06021ac4`, including their preserved
low nibbles and four-byte values. The third records the direct scratch
stores for all eight part-0 records. All bundles report zero dropped rows.
These traces establish the direct stores. The indirect callback branches
remain separate work.

A fourth replay watched the 12-byte part-4 span at low WorkRAM
`0x0025dbbc`. It recorded three four-byte CPU reads at frame 409.
The low WorkRAM snapshot matches the saved span byte for byte. The trace
does not identify a gameplay consumer for those words. `FUN_06021844`
returns the span to `FUN_06020fee`, which retains its pointer.

A fifth replay watched the object pool at `0x06080c00..0x06081000`.
It recorded five direct stores for each of the four saved objects in
`FUN_060312cc`. The verifier compares their addresses, widths and values
against the part-8 records, including signed coordinate extension. The
trace establishes these direct stores in the watched range. Allocation,
pointer-mediated writes and matrix initialization still require live runtime
state and are outside the header projection.

`nexus_v1_bkr_continue_project_object_pairs` follows the four unrolled
SH-2 pair branches at `0x060313cc..0x060314d0`. Each source pair at
`+8, +10, +12, +14` writes two unsigned words at the corresponding
runtime offsets starting at `+0x5c`. A first byte of `0xff` skips the pair.
All four original objects take the skip path, as confirmed by the trace.
An isolated diagnostic replay changed the first pair to a pair already present
in the source record. Ymir recorded the two word stores at `0x060313f0` and
`0x06031400`. The other pairs remained skipped. The remaining source bytes
are outside these branches.

`scripts/make_nexus_bkr_object_pair_probe.py` creates the diagnostic card
from the pinned two-champion original. Its output is intended solely for
capturing the retail branch and must remain outside Git. The evidence is in
`nexus_bkr_object_pair_probe_20261220` on the external evidence disk.
Run the same slot-3 replay and frame 405–414 object-pool trace described
below, with the diagnostic card installed as internal backup RAM. Verify
the retained capture with

```sh
python3 scripts/verify_nexus_bkr_object_pair_probe.py /path/to/original.bkr /path/to/evidence
```

Set `FIRESTAFF_NEXUS_BKR_OBJECT_PAIR_PROBE` to the diagnostic card to exercise
the corresponding C projection. The original-card tests remain separate.

The same probe tool accepts `--mode flag` to set the first object's high
flag for a separate diagnostic capture. The retained evidence is in
`nexus_bkr_object_flag_probe_20261220`. The pool trace records the direct
word at object +0x0c changing from 0x0003 to 0x0203. The paired pointer
trace records the pointed-to long changing from 0x21 to 0x221 at
`0x060314f2`. Later callbacks also write that location.

A third replay captures `FUN_0602d650` appending the eight-byte event
`80 00 00 01 06 07 a5 84` to the first free timeline slot. The pointer
is specific to this allocation. `nexus_v1_bkr_continue_append_object_event`
models this callback's event insertion and leaves subsequent dispatch to the
caller. The flag verifier checks the pool, pointer and timeline traces.

`nexus_v1_bkr_continue_project_object_flag` applies the direct word and
returns whether the caller must perform the pointer update and dispatch.
It leaves those operations to the owner of the live allocation. Verify the
capture with `verify_nexus_bkr_object_pair_probe.py --mode flag`, supplying
the original card and flag evidence directory. Set
`FIRESTAFF_NEXUS_BKR_OBJECT_FLAG_PROBE` to its diagnostic card for the C test.

The private evidence is retained on the external evidence disk in
`nexus_bkr_level_tables_trace_20261220`. Its `SHA256SUMS.txt` covers
the trace bundles, CSV files and low WorkRAM snapshot. Verify it with the original two-champion
card using

```sh
python3 scripts/verify_nexus_bkr_level_table_trace.py \
  /path/to/nexus-two-champion-retail-written-20260926.bkr \
  /path/to/nexus_bkr_level_tables_trace_20261220
```

The replays used the Japanese retail disc, IPL and an isolated profile
with the prepared title state in slot 3. The state file SHA-256 was
`5305322a5a329926ad310627c5e98caef77dd177569478486575c1b2dbbdf1cf`.
The pad schedule was `0:down:5 30:a:5 250:left:5 300:a:5 400:a:5`,
passed as separate `--capture-pad-input` arguments. The trace ranges
were `0x06064dd4..0x060675d4`, `0x060d1b44..0x060d1bd4`,
`0x060675d4..0x06067654` and `0x06080c00..0x06081000`.
Use the paired profile and state to reproduce the addresses.

Set `FIRESTAFF_NEXUS_EXTRA_BKR` to the private Ymir-written leader-1 internal
backup image to verify its card and payload hashes, roster and loader tuple.
The image was produced by changing the party leader and saving through the
retail menu in an isolated Ymir profile. Keep the image outside Git.
`FIRESTAFF_NEXUS_MOVED_BKR` optionally selects a second Ymir-written image
whose loader tuple advances from x=20 to x=21 after movement. Both captures
retain the original level and two champions.
`FIRESTAFF_NEXUS_RELOADED_BKR` selects the subsequent retail save after
loading the moved card in Ymir. Its tuple retains x=21 without additional
movement. The three private images are kept outside the repository.

The projection test also imports these cards through the atomic party and
pose helper when their paths are supplied. It checks the changed leader,
the moved and reloaded positions, and the shared saved-level fingerprint.
The saved-level fingerprint differs from the earlier corpus after gameplay.

### Champion word stores

`nexus_v1_bkr_continue_project_champion_words` reproduces the bounded
stores at 0602EE76..0602EED8 into a caller-owned Saturn champion record.
The first six source words are sign-extended to longwords. Two further
longwords and the direct word stores use their respective runtime offsets.
Unwritten bytes remain intact. Later instructions and indirect calls are
outside this projection.

Run `scripts/verify_nexus_bkr_champion_words_sh2.py DM.BIN WRAM CARD
--native-library LIBRARY` to compare the complete destination record with
bounded SH-2 execution for both champions in the pinned retail card.
The four-card C regression also checks the copied words and rejection
without mutation. The native party still needs the remaining saved fields
and the world restoration before Continue can enter gameplay.

### Saved champion names

The six bytes at the start of each saved champion record are copied to
the runtime name slot by the retail loader. The saved FACE.BIN index
remains independent. The authenticated Japanese RLOWFIX TABL maps the
observed bytes `a3 88 96 80 80 00` to codes
`0088 0065 006d 0005 0005 0005`. The latter code terminates the
existing glyph presentation path.

`nexus_v1_bkr_continue_apply_names` retains the six raw indices and
their TABL codes for each bound party member. It clears stale host
labels and rejects out-of-range indices. The caller authenticates
RLOWFIX. `nexus_v1_bkr_continue_apply_party` stages names together
with the supported pose, statistics, equipment and vitals. It preserves
the existing party order and leaves both outputs unchanged on failure.
The four-card regression verifies the Japanese resource hash, name
codes, reversed party bindings and failure atomicity.

### Independent saved party

`nexus_v1_bkr_continue_load_party` initializes the authenticated PLRD
roster and appends one nonselectable native record per saved party slot.
It binds the party in saved order and applies the supported fields and
pose. The original 0xe0-byte records are retained alongside the native
projection. The saved portrait is never used to infer roster identity.
The caller authenticates RLOWFIX and the loaded level.

The native class of an appended record is marked unknown until its
saved class fields are decoded. Further runtime fields and world
restoration remain necessary before the desktop can admit this party
to gameplay. The four-card regression verifies the original roster is
unchanged, each saved record is retained, and failure leaves the
destination unchanged.

### Desktop Continue preparation

The desktop Load menu now calls `nexus_v1_launcher_bkr_prepare`.
It validates the saved world directory, authenticates the installed
RLOWFIX and selected DGN, loads the level for collision checks, and
constructs the independent saved party. The staged result belongs to
the menu. Preparation leaves the running engine unchanged.

The menu continues to report that world loading is unavailable after
successful preparation. Installing the saved level tables and their
runtime consumers is still required before gameplay can begin.
The real-card regression checks preparation and failure atomicity with
the installed Japanese resources.

### Staged level tables

`nexus_v1_bkr_continue_project_level_tables` applies the verified direct
entity, level-state and slot-byte stores to initialized Saturn-order
tables. It stages all three tables before committing them. The receipt
records the remaining parts and the number of entity callbacks requiring
runtime handling. Scratch callbacks, object streams and the other
unresolved parts remain pending. The desktop does not yet admit this
partial projection as a playable world.

The optional `FIRESTAFF_NEXUS_BKR_TABLE_SEED_WRAM` regression uses a
hash-verified Ymir WorkRAM capture to check the composed stores against the
individual projections and the observed level and slot values. It also
checks failure atomicity and rejects overlapping destination tables.

### Prepared source lifetime

The prepared world owns a copy of the validated 20 KiB payload.
`nexus_v1_bkr_continue_world_level` returns a borrowed, bounded level
section from that copy. The pointer remains valid while the prepared
world remains at its current address. This allows later runtime consumers
to read the exact saved bytes after the menu releases its input buffer.
The four-card test checks source equality, section bounds and unchanged
outputs for missing levels.

`nexus_v1_bkr_continue_world_project_level` combines the owned section
lookup with the staged table projection. A missing level leaves the
caller’s tables and receipt unchanged.
