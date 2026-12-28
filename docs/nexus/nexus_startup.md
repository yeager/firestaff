# Dungeon Master Nexus — startup status

The Japanese title menu's pointer hit testing uses the currently selected
DM.BIN layout. It tests the three label rectangles and excludes the animated
markers. Invalid or overlapping label layouts leave selection unchanged.
The real-data layout test checks each selection and label boundary against
the authenticated Japanese DM.BIN. The English route retains its existing
regional bounds.

This is an evidence report for startup, not a specification for a completed
Nexus startup screen. Updated 2026-10-29: an authentic Japanese retail cold
boot reaches the native `PRESS START BUTTON` title prompt and, with scheduled
retail controller input, the native three-choice title menu in Ymir. The menu
was navigated into its Configuration page from a saved diagnostic state.
Separate captures show New Game selected and Down selecting Continue, with
five TITLE.BIN sprite draws per state compared with the retail screenshots.
The `verify_nexus_title_sprite_screenshot.py` verifier now checks the five-draw
Japanese Continue layout and the English New Game and Continue layouts against
authentic retail source bytes and captured CRAM. Ymir also completed
Continue-to-gameplay with the corpus-retained BKR image whose SHA-256 is
`87d041baecca76a629b18b34e13b47adca1d5995a69bcac769aaca54c8f34035`: the
retail Load screen showed `B01  0:06 NORMAL`, then entered the four-champion
dungeon view. The isolated BKR copy retained its hash after loading. A paired
Up-input replay changed the rendered gameplay view. These captures verify the
retail reference flow in Ymir only. A 2026-10-30 Ymir `--debug` loader trace
now identifies one exact Continue payload transfer: the authentic two-champion BKR tuple (level 1, heading
`0x4000`, X 20, Y 26) is copied into Saturn WRAM-HI at `0x06064544` before
level initialization. The retained SH-2 write trace records the two copy
instructions and the final WRAM dump matches the BKR tuple bytes. This narrows
the earlier unknown payload interpretation; native backup selection, full
runtime loading, and Firestaff engine handoff remain unimplemented or
unverified. A paired Continue movement trace now also maps heading `0x4000`
to Firestaff East: Up moves the authentic start cell from X 20 to X 21, while
the same cold-boot/menu schedule without Up retains X 20. Together with the
New Game `0x8000` North capture, these calibrate two retail headings.
The retail vector producer and trig table establish the remaining
`0x0000` South and `0xc000` West mappings. Direct movement captures
for those headings remain open. See the Continue loader and movement
evidence notes below and [the vector analysis](nexus_sh2_trig.md).
Separate 2026-10-29 cold boots installed
the authentic two-champion retail-written BKR before power-on, reached the
Load panel with `B01  0:06 NORMAL`, accepted that entry, and entered a dungeon
view with two champion HUD panels. The internal backup-RAM image retained its
source hash. These runs prove the retail flow for that BKR in Ymir; they do not
identify payload fields or connect Firestaff's BKR parser to live backup RAM.
Firestaff now renders authenticated English
and Japanese New Game/Continue/Configuration foreground sprites from regional
`TITLE.BIN` data. English Configuration text pixels match its Ymir capture;
final marker RGB remains background-dependent. The shared background,
full-screen composition, Firestaff menu destination execution, Continue loading,
and gameplay HUD/viewport remain unimplemented or unverified.

## Verified initialization order

`nexus_v1_init()` first selects a hash-verified extracted corpus when `DM.BIN`
and the authentic DGN corpus are available as real loose files. Extracted JP,
EN, and FR ownership additionally requires the canonical regional
`RLOWFIX.BIN` hash plus at least two agreeing localized title/menu/font
fingerprints. `LEV00.DGN` is a title/entry resource; the first playable level
is `LEV01.DGN`. A co-located retail ISO/CUE is admitted as a supplementary
source only when its canonical shared `DM.BIN`, regional `RLOWFIX.BIN`, and
localized resources agree with that extracted owner. If only a recognized
full ISO is selected, the ISO reader is used directly. An authentic CUE/BIN
source can also be the selected owner without an extracted or full-image
sibling: M12 authenticates its data track from canonical `DM.BIN`, regional
`RLOWFIX.BIN`, and at least two agreeing localized title/menu/font
fingerprints, validates all declared payloads, and retains the exact CUE
path. An explicitly selected CUE that fails identity checks is rejected
instead of falling back to a neighboring disc. The authentic Japanese
CUE-only regression covers direct CLI and M12 menu handoff, including
rejection of a non-Nexus CUE beside valid Nexus data. Both valid launch routes
still stop at `title-vdp-owner-compositor-capture-required`; source admission
is not a playable title or level handoff. See [the CUE/BIN admission record](../../TODO-nexus.md#2026-10-30--admit-source-bound-saturn-cuebin-media).

After source selection, the engine attempts to read real `RLOWFIX.BIN`, startup
surfaces, `FACE.BIN`, `FONT256.S2D`, sound metadata, and other source files.
Missing or unbound consumers must not be replaced with synthetic surfaces.
Title startup must therefore not report a game position until Saturn's authentic
`LEV01` position and direction have been captured and bound to the same runtime
source.

## Verified startup resources

| Resource | Status |
|---|---|
| `TITLE.CG` + `TITLE.BIN` | MAPD/TIBG decoding and all five real retail images are verified. An authenticated Japanese trace binds their selection and exact word transfer to VDP2 VRAM in N,E,X,U,S order, and separately binds the complete `TITLE.CG` upload and MAPD palette to VDP2/CRAM. The final display consumer, layer placement, full composition and alignment to the cold-boot visual timeline remain unbound. See [title source audit](nexus_title.md#japanese-retail-title-vdp2-receipt). |
| `LOGOBG.DG2` | PP pixels and a 256-entry BGR555 palette are verified. Neither occurs in the measured Japanese title-frame VDP2 memory/CRAM, so it is not admitted as the NBG0 source; no other display role is proven. |
| `WARNING.BIN`, `GAMEOVER.BIN`, `STABG.BIN` | real surfaces are decoded and receive byte provenance; presentation is missing |
| `FACE.BIN` | The JP retail member is verified as 45,104 bytes (`bd9ca16ea68043984e2804067b6cd66f`): 20 variable-length, 56×56 PRS3 portraits with source palettes. Retail New Game and BKR import bind the runtime face index to the FACE.BIN offset table through FUN_060355c4. The complete VDP1 destination/order remains to be verified. |
| `FONT256.S2D` | 242 CG tiles are retained in production source; Saturn page/attribute/glyph mapping is missing |
| `MENU.BPK` | All 162 PRS3 surfaces decode to source-bound bytes. Authentic Japanese `--debug` traces bind the 512-byte PALT from the retail CD into WRAM twice, show the loader zeroing word `0x0d` at `0x0024237e`, and verify two complete ordered source-read/CRAM-write passes. A separate frame-tagged trace confirms the frame-535 256-word write to CRAM; all words match the final WRAM palette, with 255 matching the retail PALT and the cleared word `0x0d` accounting for the difference. In the Japanese Load panel, unique surface 60 is joined row by row to the 228x100 NBG0 base at `(16,112)`, surface 55 contributes a traced partial image span, and all 42 visible NBG0 color indices match captured CRAM output against the Ymir screenshot. Five Y-open Magic-window directional captures each join nine 8bpp VDP1 command sources to entries 99–106 and 144; all 31 nonzero indices in those joined surfaces match both PALT and same-run CRAM. Six paired Magic composer captures additionally bind numeric choices `0xDA`–`0xDF` to selected-state entries 107–112 and command-88 VDP1 sources/coordinates; the glyph names and full-menu coordinate/index table remain unknown. Other Load-panel pixels, complete title/menu composition, full VDP1 dispatch ownership and admitted Firestaff rendering remain open. A separate Japanese title-menu frame has 86 whole surfaces byte-resident in VDP1 VRAM, but none of 137 textured command sources starts in those ranges; see the [menu snapshot join](NEXUS_MENU_BPK_VDP1_SNAPSHOT_JOIN.md) and [the PALT transfer receipt](../../parity-evidence/verification/nexus_menu_bpk_palt_cram_transfer_20261201/README.md). |
| Saturn Backup RAM | `nexus_v1_saturn_bkr_parse` reads hash-pinned 32 KiB card directories and block chains; the payload probe exposes the statically joined level/heading/X/Y loader tuple at `+0x10..+0x17` as a read-only receipt. Retail Continue copies it to WRAM-HI `0x06064544`; selecting saves in Firestaff and applying the tuple to the engine remain missing |
| Mednafen visual baseline | A clean J-BIOS capture against authentic retail shows black boot followed by the original intro FMV without input; menu/LEV01 identity remains missing |

## Continue payload to loader tuple (2026-10-30)

A 17,000-frame Ymir `--debug` run used the authentic Japanese retail disc and
hash-verified two-champion backup RAM. At frame 12931, the master SH-2 executed
stores at PCs `0x0602254a` and `0x0602254e`, writing `0x00014000` and
`0x0014001a` to `0x06064544` and `0x06064548`. The final WRAM-HI bytes at
`0x06064544..0x0606454b` are `00 01 40 00 00 14 00 1a`: level 1, heading
`0x4000`, X 20, Y 26. The BKR used in that profile has SHA-256
`3d60856119df55ffa4937d13b5dc7487157c7c6b131a999a2e61683316679634`.

The first trace did not include source reads. A follow-up 17,500-frame Ymir
`--debug` capture retained both the source-read register snapshots and the
destination writes. The master SH-2 read four bytes at `0x00204010` from PC
`0x06022548`, then four bytes at `0x00204014` from PC `0x0602254c`. The same
run's WRAM-HI instruction bytes are `52 e4 20 22 52 e5 10 21`: opcode
`0x52e4` is `MOV.L @(4,R14),R2`, `0x2022` is `MOV.L R2,@R0`, `0x52e5` is
`MOV.L @(5,R14),R2`, and `0x1021` is `MOV.L R2,@(1,R0)`. The aligned
snapshots show `R14=0x00204000` and `R0=0x06064544`; before the second load,
`R2=0x00014000`. At frame 12931, the two following stores write
`0x00014000` to `0x06064544` and `0x0014001a` to `0x06064548`. The final
WRAM-HI bytes match the authentic BKR payload tuple exactly. Both trace bundles
are complete with zero dropped rows. Run the external evidence verifier with
`python3 scripts/verify_nexus_bkr_source_read_join.py <evidence-directory>`;
the evidence package is
`firestaff-evidence/nexus/nexus_bkr_continue_source_read_20261031` on
`Extern-disk`.

This closes the source-read-to-loader-tuple transfer with dynamic reads,
instruction bytes, stores and final memory. It does not establish Firestaff's
save selection, coordinate conversion, game entry, or gameplay parity.

## Continue heading from retail movement (2026-10-30)

Two isolated Ymir `--debug` cold boots used the same hash-verified Japanese
retail CUE, `DM.BIN`, Japanese IPL, and two-champion BKR. Both ran the same
scheduled menu inputs and a complete filtered SH-2 write trace over
`[0x060746c0,0x06074740)`. One run added only 30 frames of Up at capture frame
17000; the other was the no-up control. Both trace bundles are complete with
zero dropped rows, and the control exited with status 0.

At VDP1 frame 12931, the Continue loader copied the BKR tuple to WRAM-HI
`0x06064544..0x0606454b`: level 1, heading `0x4000`, X 20, Y 26. The body-cell
writer at PC `0x0601896a` initialized `0x060746e8` to `0x0014001a` (X 20, Y 26).
After the scheduled Up hold, PC `0x0601942c` wrote `0x0015001a` (X 21, Y 26)
at VDP1 frame 14145. The no-up control's final WRAM-HI retains X 20, Y 26 and
its complete filtered trace has no later body-cell write. The BKR input hash
is `3d60856119df55ffa4937d13b5dc7487157c7c6b131a999a2e61683316679634`.

The earlier New Game Up/control pair establishes that level-1 heading
`0x8000` moves toward decreasing DGN Y, Firestaff North. The independent
Continue pair establishes that heading `0x4000` moves toward increasing DGN
X, Firestaff East. `nexus_v1_game_parse_retail_start_entry` now resolves those
two headings and continues to leave `0x0000` and `0xc000` unknown. The
authentic Japanese table contains all four angle values, but the other two
still need matching retail movement captures. This does not yet connect BKR
save selection or the Continue tuple to the Firestaff engine. Raw logs,
complete bounded traces, final WRAM-HI images, and hashes are retained in
`firestaff-evidence/nexus/nexus_bkr_continue_heading_move_20261030/` on
`Extern-disk`.

## Deterministic title-state replay (2026-10-26)

The system-wide Ymir 0.4.2-dev capture build on TRV2 was run with `--debug`,
the authenticated Japanese BIOS and retail cue, and the retained title-prompt
state in CLI slot 2. The isolated profile mapped that state to
`savestates/5EA76F972566FE6EB667D092CD494BCF/1.savestate`; it was removed
after the run. One frame after the successful load, the VDP2 outputs matched
the retained title-state reference exactly:

| Output | SHA-256 |
|---|---|
| VDP2 VRAM | `de1a77427dc62457eb4b59fa0424fd25e9768ce229505445311929d3bdae405c` |
| VDP2 CRAM | `db282593790dec4a2bf8f76293c0458a1a140adc3351650bd56a417f0359e0de` |
| VDP2 registers | `79efa616c2db727749aa9018864d1ad32c1583935652fafb16534ba69f8e1f2d` |

The capture build also emitted big-endian VDP1 and VDP2 register files (32 and
512 bytes respectively) and a register snapshot. That tooling is proposed in
[Ymir PR #966](https://github.com/ymir-emu/Ymir/pull/966). This confirms a
repeatable authentic VDP2 title-state checkpoint, not the separate VDP1
title-menu command bundle: the one-frame VDP1 outputs did not match that
bundle's frame-497 hashes. It therefore does not admit the menu compositor,
input dispatch, title-to-menu transition, or Firestaff presentation.

The same system build was subsequently checked after its VDP1 trace was
reattached following save-state loading. The single captured frame produced a
complete `ymir-vdp1-capture-bundle-v1`: capture frame 0 contained 168 command
rows, its snapshot cursor was command 168 at address `0x00000cc0`, and the
bundle reported zero dropped rows. This proves that the Ymir CLI can now retain
frame-aligned VDP1 command evidence across this authentic state load. It still
does not identify the displayed menu, establish source ownership or palette
composition, or authorize a Firestaff renderer.

Ymir PR #966 also contains a bounded VDP2 VRAM/CRAM write tracer and an
export receipt. Its system build and the existing title-state VDP1/VDP2
checkpoint were regression-checked on TRV2. The VDP2 write tracer has not yet
produced a retained source-to-write witness for this menu, so it is tooling for
the next capture rather than an admission signal.

An input-driven retail probe sent the observed Start key route while retaining
the VDP2 trace. It produced 92,288 VRAM-write rows with no trace drops, but its
captured VDP1 cursor had only seven commands rather than the authenticated
title-menu bundle's 178. It is therefore negative routing evidence, not a
title-menu capture; its untracked raw dump was removed after inspection. Do not
use those writes to label a menu resource or relax a presentation gate.

`scripts/verify_nexus_ymir_title_state_checkpoint.py` verifies this narrow
checkpoint from caller-supplied retail CUE, BIOS, title-prompt state, and local
Ymir dump files. It pins every CUE-referenced retail track and validates the
register snapshot schema. The checkpoint pins VDP2 register bytes; it does not
use the emitted VDP1 register file as evidence because this capture record has
no independent VDP1-register digest. Nothing in this receipt establishes menu
or gameplay presentation.

## Deterministic Start-to-menu checkpoint (2026-10-26)

Ymir PR #966 adds a frame-aligned Control Pad 1 Start route for the existing
state/frame/dump capture path. On TRV2, a fresh temporary profile used the
authenticated Japanese retail CUE, BIOS, and title-prompt state in CLI slot 2.
It held Start during capture frames 0 through 59 and captured 120 frames with
`--debug --load-state 2 --capture-frames 120 --dump-memory
--capture-start-frame 0 --capture-start-hold 60`. The profile and raw dumps
were removed after inspection; the displayed title-menu image and VDP1 receipt
are retained in
[`nexus_v1_ymir_deterministic_start_menu_20261026`](../../parity-evidence/verification/nexus_v1_ymir_deterministic_start_menu_20261026/README.md).

The capture completed at VDP1 frame 59 with command cursor 178 and 178 rows
for that frame. Its complete trace had 10,668 rows from frames 0 through 59,
with zero dropped entries. This is the same command count as the retained
retail three-choice title-menu capture, so it is reproducible emulator evidence
for the observed Start route rather than host-window timing evidence. The VDP2
title checkpoint remained byte-identical to the retained title-state reference:

| Output | SHA-256 |
|---|---|
| VDP2 VRAM | `de1a77427dc62457eb4b59fa0424fd25e9768ce229505445311929d3bdae405c` |
| VDP2 CRAM | `db282593790dec4a2bf8f76293c0458a1a140adc3351650bd56a417f0359e0de` |
| VDP2 registers | `79efa616c2db727749aa9018864d1ad32c1583935652fafb16534ba69f8e1f2d` |
| VDP1 capture receipt | `0e5cfa33070e33f24ae0e25ead7ce4fac561ae7c329ef7c59ff12382d3ea519e` |
| VDP1 trace | `b80c7a118e7f9df4f941804cdc045f4024336080504c512bbdf5c4e0df19d8d3` |
| Retained title-menu image | `0ad6bbc433936cd853fef476c8eb14be2c9532efcfcc218a43ca1053500ca55c` |

This makes title-menu capture reproducible without X11 keyboard injection. It
does not bind a retail menu resource to a Saturn consumer, prove the final
displayed pixels, or permit Firestaff to present a host-built menu. Those
production gates remain closed.

## Retail title selection captures (2026-10-27)

A historical Ymir capture at VDP1 frame 59 loaded a retained title-prompt
state before Start and shows `NEW GAME` selected. A source comparison against
the authenticated Japanese `TITLE.BIN` in `.firestaff/data/nexus` reported
1,495 nontransparent matching sprite pixels across five final title draws:
213/213, 213/213, 313/313, 293/293, and 463/463. This is historical
source-comparison evidence, not a cold-boot receipt or a result from the
current verifier, which validates the Japanese Continue layout only. The
retained capture is `ymir_nexus_atomic_menu_20261026` on the external evidence
disk; its screenshot SHA-256 is
`8721cce3354bc20b1cd367fd44be3d4ecc60ca65fa89c7d00654e83f5ad7db23`.

A separate authentic Japanese Ymir capture pressed Down for two emulated
frames and shows `CONTINUE` selected at VDP1 frame 8047. The current verifier
matched 1,441 pixels across five TITLE.BIN draws
(313/313, 186/186, 186/186, 293/293, and 463/463). Its external evidence receipt is
`ymir_nexus_coldboot_menu_20261027/menu_continue_input_20261027`; screenshot
SHA-256 `741c620e945b5ab3e05f6bc5d182fc4ada9439071b79718f67326bcdd56c6118`.
Both checks bind source texture bytes, CRAM colors, sprite priority, and
individual screenshot pixels. They do not yet reconstruct or admit the full
retail frame for Firestaff's live renderer.

The retail Continue flow was separately observed in Ymir with a 32 KiB BKR
image reported as retail-written. Down selected Continue, Accept opened the
native Load panel, and accepting its internal-memory entry reached a four-
champion dungeon view. The image digest was
`87d041baecca76a629b18b34e13b47adca1d5995a69bcac769aaca54c8f34035`; the
capture receipt notes that its transfer/source chain was not retained. This
demonstrates the retail route, not Firestaff's BKR-to-engine handoff. See
[`nexus-continue-real-bup-20261025`](../../parity-evidence/verification/nexus-continue-real-bup-20261025/README.md).

An independent 2,200-frame no-present replay on 2026-10-26 used the same
authenticated Japanese IPL, retail CUE, retained title-prompt state, and the
hash-verified four-champion BKR (`87d041baecca76a629b18b34e13b47adca1d5995a69bcac769aaca54c8f34035`).
It scheduled Start, Down, A, and a second A at emulator-frame boundaries rather
than through X11. The BKR digest was unchanged after the run. Its final native
frame was the Dungeon Master Nexus title image, SHA-256
`1c224b148ec5c107569c1c9b30c5dfab24d8110d3e391b0bcb1089cd582dfb13`.
This is a timing boundary: those inputs occur before the title is receptive and
must not be interpreted as a verified menu or Continue route. The temporary
profile, dump, and screenshot were removed after inspection.

A later 3,400-frame replay moved the same Start/Down/A/A sequence after the
title boundary, but held every control for only eight emulated frames. Its
retail endpoint remained the title image (SHA-256
`8d495ffa4e8a76ab38a48c3c84a6fcc437db1bc4682aec6ac897609ed2307d95`), while
the BKR digest again remained unchanged. This is negative timing evidence: an
eight-frame post-title hold is not sufficient to establish a retail input
transition. It does not authorize a host menu, save route, HUD, or viewport.

A separate 3,400-frame debug replay kept the same post-title frame schedule
but extended each Start, Down, A, and second-A press to 60 emulated frames.
Its endpoint was still the native title screen, with SHA-256
`8d495ffa4e8a76ab38a48c3c84a6fcc437db1bc4682aec6ac897609ed2307d95`; the
four-champion BKR digest remained
`87d041baecca76a629b18b34e13b47adca1d5995a69bcac769aaca54c8f34035`.
Both runs ended with the same final title-screen image hash. Extending the
post-title hold from eight to 60 frames did not change the final endpoint; no
claim is made here about intermediate menu or loading transitions. The
temporary profile, X display, memory dump, and inspection copy were removed
after verification. This remains negative emulator evidence only: it does not
establish menu, save, HUD, or viewport parity.

Ymir PR #966 additionally provides `--capture-screenshot` for the same
capture-owned route. It queues a profile-local framebuffer PNG only after the
requested frames and memory receipt have completed; it requires both a frame
capture and `--dump-memory`. A 60-frame retail boot check produced both the
VDP1 receipt and that PNG. The generated media was discarded after verification
and is not a Firestaff asset or parity admission signal.

Ymir PR #966 now also provides `--capture-no-present` for deterministic runs
where an X11/GLX compositor cannot swap GUI frames reliably. A fresh temporary
profile on TRV2 loaded the same authenticated Japanese BIOS, retail CUE, and
title-prompt state, then completed `--load-state 2 --capture-frames 1
--dump-memory --capture-no-present` under Xvfb. It wrote a complete memory dump
and exited with status 0 in under three seconds. The profile and dump were
removed after the check. This proves the capture transport no longer depends on
a successful GUI presentation for this state; it does not supply a framebuffer,
prove visual parity, or open any Firestaff presentation gate.

The same state was then captured with `--capture-screenshot` in no-present
mode. The completed dump was followed by a 640×448 RGBA PNG with SHA-256
`4b19474395c7192e7e68faf82efe0c240c9da213c4cd36c1ad91f31e68c17d82` before
Ymir exited. The temporary image was removed after its dimensions and digest
were checked. This validates non-present screenshot delivery for future visual
comparisons; it is not itself a pixel-parity admission or a Firestaff asset.

## Boot VDP2 writer anchor (2026-10-26)

Ymir PR #966 was extended with a bounded direct SH-2 VDP2-write trace and a
normal-disc boot capture route. A 60-frame `--debug --capture-boot-frames 60
--dump-memory --trace-vdp2-writes` run against the authenticated Japanese
retail CUE and BIOS recorded one direct master-SH-2 write: PC `0x0602e12e`
wrote the 16-bit value `0x0000` to VDP2 VRAM bus address `0x05e7fffe` at VDP1
frame 21. The current call-site was return address `0x06032c24`, targeting the
generic word-copy routine at `0x0602e120`. The trace had zero dropped entries.
Its CSV and receipt hashes were respectively
`47b98193f1b7615aad2326f5fc8386b502a214c6a244fece30e3a6580a0efc46` and
`7efd6c70e83aea4178fa013ce59dfe7149e05727c26e81b64f736897356646fd`.

This is a real SH-2 routine anchor for subsequent disassembly of a retail VDP2
writer. It does not identify the source resource, establish a complete upload
sequence, or prove title-menu ownership. The temporary memory dump was removed
after the PC, address, width, value, and receipts were checked.

Big-endian SH-2 disassembly of the captured high WRAM identifies the inner
call at `0x06032c20`: the wrapper masks `r4` with `0x0007ffff`, maps it into
the uncached Saturn bus (`0x25e00000 | r4`), and calls `0x0602e120` with a
one-word count. A static cross-reference at `0x060282d4` calls that wrapper
with destination `0x25e7fffe`. This explains the recorded address, but its
source is a stack temporary. It therefore remains an initialization anchor,
not source-resource provenance or permission to draw a host menu.

## Delayed title-menu confirm observation (2026-10-26)

An authenticated Japanese retail title-prompt state was replayed in Ymir with
the deterministic capture route for 360 frames. Start was held for frames
`0..59`; Control Pad 1 A was held for frames `240..249`. The captured final
frame was VDP1 frame 231 with 112 command records, rather than the earlier
title-menu capture's 139 records. A window capture made immediately after the
dump showed the retail door-opening transition; its SHA-256 was
`abdd1e9f65c0999d967fced4dad456856751cd9afcb46080616f617470ffc55a`.

This is an observed response to a delayed input schedule, not sufficient
proof that A semantically confirms New Game. A matching no-A control was then
run from the same retained state with Start held for `0..59` and no other
scheduled input through the same requested 360-frame capture. Its final
profile-local framebuffer was the native three-choice title menu, with
SHA-256 `20801648c86a5cbbe2a0e6c9cc90e625579fb52ba41f0b2234a51d3b0b17ecfe`.
The control capture produced an undropped VDP1 trace (32,028 rows), but its
bounded trace buffer ended at frame 179; it therefore cannot be used to
compare a final VDP1 command stream to the delayed-A capture. The framebuffer
is nevertheless emitted after the requested capture-owned frame loop, so this
is evidence that the observed door transition depends on the delayed A
schedule rather than on the Start-only title timeline.

This still does not establish which retail menu item A confirms, the next
stable game state, source-resource joins, or palette/compositor evidence. Do
not enable a host menu, gameplay, HUD, or synthetic confirmation rule from this
observation. The temporary screenshots, dumps, profile, and emulator process
were removed after their hashes and receipt limits were checked.

The same real state and input schedule was also captured for 600 requested
frames. Its final framebuffer showed the retail `Now Loading` screen (SHA-256
`07a6f3a612ca75209cd6308852a7cf25b3d1f35943ce2f5774e720376ef7c61c`), and
the VDP1 receipt retained 48,380 undropped trace rows through frame 391. This
extends the observed route from the door transition to the native loading
state. It does not yet reach or bind a stable playable level, the party pose,
viewport, HUD, level source, or palette/compositor route; it must not be used
to synthesize any of those Firestaff states.

After the no-present capture path was added to Ymir PR #966, the same
authenticated state and input schedule was repeated under Xvfb without GUI
presentation. The 600-frame run exited with status 0, wrote its memory dump,
and saved a 640×448 RGBA screenshot with the same `Now Loading` SHA-256
`07a6f3a612ca75209cd6308852a7cf25b3d1f35943ce2f5774e720376ef7c61c`.
Its VDP1 trace and receipt digests were respectively
`d529f883b686b7c3fc83db929e3e1b476527799ca3fbda35ba41a4ef48a1079e` and
`45d384f8b6d8c4a5ab48941bcea462cbe1624ea57f8679ebfe4f8c8c1baf3a22`.
The temporary profile, dump, screenshot, process, and result receipt were
removed after verification. This independently reproduces the observed loading
checkpoint but does not extend its presentation admission.

Ymir PR #966 also adds `--capture-save-state N`. A real title-prompt capture
saved slot 3 after its dump, and a second isolated Ymir process loaded slot 3
and completed a further one-frame dump. This makes long retail transitions
inspectable through short, repeatable follow-up captures. The temporary state
and both profiles were removed after the round trip; a saved emulator state is
diagnostic transport, not a Firestaff asset or an admission signal.

An authenticated 900-frame Start/A capture saved such a checkpoint and reached
a 640×448 first-person dungeon viewport with SHA-256
`8ede95f1fd777eda69ebcfc91d0268194e501f145306eb1fc2971ed0113a2274`.
Reloading slot 3 in a fresh isolated process and capturing one frame reproduced
the same digest exactly. The image has no party HUD, so it is evidence for this
narrow rendered viewport checkpoint only. It does not identify the level or
room source, establish input semantics, authorize a host compositor, or prove
the HUD route.

On 2026-10-26, the system-wide Ymir build on TRV2 reproduced that route from
the retained Japanese title-prompt state: Start held for capture frames `0..59`,
then A for `240..249`, over 900 `--debug` frames. The framebuffer again hashed
to `8ede95f1fd777eda69ebcfc91d0268194e501f145306eb1fc2971ed0113a2274`; the
isolated four-champion BKR remained
`87d041baecca76a629b18b34e13b47adca1d5995a69bcac769aaca54c8f34035`.
Saving that endpoint in CLI slot 3 and reloading it in a second isolated
profile reproduced the framebuffer hash after one frame. Both temporary
profiles, dumps, screenshots, and X displays were removed. This verifies the
current Ymir capture tooling and the bounded retail viewport route, not a
Firestaff renderer, menu consumer, or HUD admission.

## Bounded candidate-state-window SH-2 read witness (2026-10-26)

Using the same hash-pinned Japanese retail CUE, BIOS, title-prompt state, and
four-champion BKR, an isolated system-wide Ymir run advanced the observed
Start/Down/A route, saved a fresh slot-3 checkpoint, and replayed one debug
frame from that checkpoint. The source BKR remained
`87d041baecca76a629b18b34e13b47adca1d5995a69bcac769aaca54c8f34035`
before and after both captures. A bounded SH-2 data-read trace over
`0x060476d0..0x06048000` recorded twelve master-SH-2 16-bit reads, all in the
`0x06047ca0..0x06047cb6` range, without dropped rows. The captured checkpoint
has SHA-256 `48ca0feb12432dde6748124a9e639ad4e466efc307520268356a16c00fd5b2ce`;
the retained CSV has SHA-256
`e45ad64fa89ce263b51c0579167a35fcfacdce840a438854b48b8df5100dd9ee`.

Disassembly against the retained high-WRAM image identifies two real 16-bit
field reads at offsets `+4` and `+6` from the observed eight-byte records, and
the caller dereferences a table entry in the same address range. For example,
the trace reads the `0x0124` and `0x00b0` fields from the record beginning at
`0x06047cb0`; the next observed records have the same packed layout. This is
evidence of structured runtime state, not evidence of a particular UI role.
The high-WRAM image used for this disassembly has SHA-256
`344b6a15bdac95a8e698c9a9ccc336f6f225fb3a4c60eec9788102c57b2e197d`.

The raw CSV, its completed Ymir bundle, VDP1 command trace, VDP register
snapshot, VDP2 registers, high-WRAM image, and checkpoint are retained in the
TRV2 verification store as `nexus_v1_ymir_sh2_read_trace_hud_20261026`. This
is an authentic execution witness for the specified RAM window. It is not an
ownership join from a Firestaff source resource to a HUD element, does not
label those reads semantically, and does not permit a host HUD, viewport
compositor, save route, or input implementation.

## SH-2 to VDP1 command handoff (2026-10-26)

Ymir PR #966 now exposes a bounded SH-2 data-write trace independently of the
older VDP2-only trace. A two-frame replay from the same authentic checkpoint
traced physical VDP1 RAM at `0x05c00000..0x05c80000`. It retained 176
master-SH-2 writes with no drops. In frame 0, the master SH-2 completed the
command at physical address `0x05c000a0` by writing `0x5000` to offset zero
and `0x0018` to offset two. In frame 1, the VDP1 command trace executed the
command at VDP1 address `0x00a0` with word 0 `0x5000` and word 1 `0x0018`.

This is a same-checkpoint, temporal CPU-to-VDP1 handoff: it proves that the
retail SH-2 authored the VDP1 command consumed on the next captured frame. The
two-frame SH-2 write trace and VDP1 command trace have SHA-256
`58c9d41740a75063543c70b6cb11e336268cfb47486df1ffdcbe19718f12bc66` and
`c93f3a8f86263ded3b79d081f15771bce4331ab31ec6a0ce37d3b4691b628f32`
respectively. The corresponding completed receipts are retained with the
checkpoint. This does not identify the source resource, texture, palette, or
semantic role of that command, so it does not by itself admit a Firestaff HUD,
viewport, or renderer.

## Title-menu VDP1 source-span join (2026-10-19 capture; analyzed 2026-10-26)

A read-only source-join analysis on TRV2 used the retained Ymir v0.4.0
Japanese title-menu VDP1 capture (VRAM SHA-256
`0f484877f5c5ef300fcbcaec6948b50c8b7aed7945e448a9f8281b2da46a2f21`) and
read the Japanese retail CUE/ISO members directly from the authentic Nexus
media root. The analysis identified 137 active texture draws: 124 indexed
image/CLUT pairs exactly matched to `LEV00.DGN`, eight direct-color spans
matched to `LEV00.DGN`, and five spans matched to `TITLE.BIN`. No active draw
was left byte-unbound. Of the 124 indexed DGN draws, 108 had a matching
static FACE selector; 16 did not.

This narrows source-byte provenance for that single Ymir menu frame. It does
not establish SH-2 upload ownership, the semantic use of the 16 draws without
static FACE selectors, menu input progression, complete pixel composition,
or production renderer permission. It is a different capture from the 2026-10-25
VDP command bundle above. Keep Nexus startup gated until a same-session source,
input, command, palette, and displayed-frame route is bound; do not infer that
`MENU.BPK` owns these observed draws or that it is unused in other frames.

The five matched `TITLE.BIN` source spans fall within the verified `TITL`
resource-directory entry with class-local id 3 (record beginning at file
offset `0x0d068`, before the `MAPD` record at `0x0e278`). This adds record-level
ownership only. The exact subresource role, upload path, and menu label/pixel
association remain unbound. The 16 `LEV00.DGN` draws without static FACE
selectors likewise have byte and material matches, but no evidenced semantic
owner; do not label them from dimensions or geometry alone.

The BKR parser has been checked against all four hash-pinned images in the
private corpus, which are reported as retail-written. It reproduces each
20,480-byte payload hash from the existing read-only Python reader. These
images use 64-byte card blocks (512 blocks per 32 KiB image); each game entry
claims 354 blocks. The parser deliberately returns payload bytes without
interpreting game fields. This supports container-level Continue work but is
not yet a save-load path into the Nexus engine. The opaque Saturn capture
receipt remains a separate API and is not a BKR parser. The BUP used in the
Ymir Continue run has no retained transfer chain, so its retail provenance is
reported rather than independently established.

## Retail title-menu evidence (2026-10-25)

An isolated Ymir `--debug` run with the authenticated Japanese BIOS and retail
disc reaches the native Nexus title menu. The retained 2026-10-25 screenshot
shows the three actual choices: `NEW GAME`, `CONTINUE`, and `CONFIGURATION`,
with New Game selected. Its SHA-256 is
`d1ec79c6b1e3abcd16837781a1212eedb3cb157562356593ab3ce069b18f2ab4`.
The 2026-10-24 keyboard run records Start opening the menu and confirming
`NEW GAME` entering the dungeon. In a separate fresh-profile attempt, selecting
Continue left the screen unchanged because no save was present; that attempt
did not verify save loading.
Together, these are retail startup/input observations, not Firestaff parity.
The capture environment, key mapping, and per-action limitations are recorded
in [`parity-evidence/verification/keyboard-mouse-debug-20261024/README.md`](../../parity-evidence/verification/keyboard-mouse-debug-20261024/README.md).

## Firestaff title-menu keyboard state (2026-10-27)

M11 now has a separate state for the observed Japanese retail title menu. The
ready title prompt accepts the configured Action input to open the retail menu
with New Game selected. Up/Down and W/S now
navigate between the three choices. An authentic English retail Ymir replay
shows Down selecting Continue; a subsequent Up returns to the original New
Game screenshot pixel-for-pixel. F matches the observed Ymir desktop binding
for Saturn Start; Enter, keypad Enter, and Space are Firestaff keyboard aliases. These keys
feed Action only while the Nexus title is active. At this stage, the menu choice
was not drawn; subsequent capture-backed work added regional foreground sprites
for selected menu states, while the shared background and full-screen composition
remain unbound. Accepting New Game, Continue, or Configuration still does not
execute a production destination. Continue execution remains unavailable until
Firestaff reads authentic Saturn BKR media;
the generic Firestaff save-file mask is deliberately not reused. This is an
input-state increment, not title-menu or gameplay parity. See the
[Nexus input status](nexus_input.md#firestaff-title-keyboard-ingress) and
[menu audit](nexus_menus.md).
The paired emulator screenshot hashes and exact replay schedule are in the
[vertical navigation capture receipt](../../parity-evidence/verification/nexus_menu_vertical_navigation_20261027/README.md).

## Retail Continue with an authentic save (2026-10-25)

A second isolated Ymir `--debug` run used a reported retail-written 32 KiB
Saturn backup image (SHA-256
`87d041baecca76a629b18b34e13b47adca1d5995a69bcac769aaca54c8f34035`) with the
same hash-verified Japanese retail disc and BIOS. The title menu showed
`NEW GAME`, `CONTINUE`, and `CONFIGURATION`. Selecting `CONTINUE` opened the
retail `LOAD` panel, which listed the internal-memory entry `B01  0:06 NORMAL`.
Confirming it displayed `Now Loading`, then entered the dungeon with the
four-champion HUD. The BUP image retained its original SHA-256 after loading.

The isolated profile was `/dev/shm/ymir-nexus-real-bup-menu-20261025`; the
source/transfer chain was not retained, so the save's retail provenance is
reported rather than independently established. The source BUP was copied into
that profile and was not edited directly. Ymir 0.4.1
ran with `--debug` on TRV2 against the Japanese retail cue (SHA-256
`878b3bc223bb56e99626dbaa2946d17fb349a2a67a10cd4423742d8ab30b8699`). The
retained screenshots and their hashes are in
[`parity-evidence/verification/nexus-continue-real-bup-20261025/README.md`](../../parity-evidence/verification/nexus-continue-real-bup-20261025/README.md).
This demonstrates the retail save-load route under Ymir with a BUP reported as
retail-written. Because its transfer chain was not retained, the save's retail
provenance is not independently established. It does not prove Firestaff
implements that title menu or save selection; the production startup route
remains blocked by the consumer-evidence gates described below.

On 2026-10-26, a fresh TRV2 Ymir profile copied the same hash-verified
four-champion BKR and replayed the retained Japanese title-prompt state with
Start at frames `0..59`, Down at `180..189`, and A at `240..249`. At frame 900,
the authentic framebuffer showed the native Japanese `LOAD` panel and its
`B01  0:06 NORMAL` internal-memory row (SHA-256
`b95cdc24ae30705648533dba1e1a1a304196a8fbb449bd069df513be85c0928b`). A
saved checkpoint was loaded into a second isolated profile; A at frames
`0..9` then reached a four-character HUD plus first-person viewport at frame
900 (SHA-256
`68de1c7898d79d70d7f3b9fd8f220485fd5ffa75b8aefad9f491eeb3d16a2a76`). Both
profiles retained the BKR SHA-256
`87d041baecca76a629b18b34e13b47adca1d5995a69bcac769aaca54c8f34035`.
This authentic two-stage route binds a real UI checkpoint and HUD witness for
future capture consumers; it does not yet admit a Firestaff menu compositor,
HUD compositor, or save-format implementation. The profiles, dumps,
screenshots, and X displays were removed after verification.

Firestaff's source-level startup helpers do not implement the retail title
menu. `nexus_v1_startup_boot_handle_input` uses the synthetic warning/title
schedule and selects a host save or champion action from the available slot
mask. That helper logic is not proof of a reachable production menu: the
authentic launch route remains blocked by its menu-surface and consumer
evidence gates, as described below. The retail title instead opens its three-choice menu
before New Game or Continue proceeds. Configuration behavior and the Saturn
consumer that draws the retail menu have not yet been bound to a same-session
VDP1/VDP2 capture. Do not treat the existing host save/champion panels as
equivalent to the retail title menu, and do not synthesize the missing choices
or Saturn presentation from decoded MENU.BPK surfaces alone.

## Runtime boundary

`firestaff_nexus` must not present a host-built title, champion menu,
portrait placement or a text footer as though it were Saturn output. M11 handoff
and viewport remain fail-closed until authenticated Saturn captures bind the
relevant resource, palette, destination, input action, and timing. Startup has
separate gates for title presentation, title-to-menu dispatch, menu surface
presentation, New Game/Continue selection, and start-pose/level handoff. Passing
a decoder or later handoff gate does not prove the earlier transitions.

Retail New Game and BKR import bind the runtime face index to FACE.BIN.
Champion-select presentation still requires the VDP1 command destination,
palette/CRAM state and displayed frame timing. Presence or hash of FACE.BIN
alone cannot establish that presentation.

## Title-menu evidence (2026-10-25)

An isolated Ymir 0.4.1 `--debug` run with the authenticated Japanese BIOS and
retail disc shows the native title menu after holding Start. The screen contains
`NEW GAME`, `CONTINUE`, and `CONFIGURATION`; New Game is initially selected.
Down selects Continue, and A confirms New Game into the dungeon. A fresh profile
with no game save leaves Continue on the same menu and does not prove a save-load
route. This establishes retail behavior only; it is not Firestaff parity.
Capture details and screenshots are recorded in
[`parity-evidence/verification/keyboard-mouse-debug-20261024/README.md`](../../parity-evidence/verification/keyboard-mouse-debug-20261024/README.md).

The historical direct-CLI probe in
[`parity-evidence/verification/nexus_cli_direct_start_block_20261024/README.md`](../../parity-evidence/verification/nexus_cli_direct_start_block_20261024/README.md)
reached the ready title frame but reported `menu=0` and `levelLoaded=0` after
one scripted Return. It did not start Nexus. That receipt names a MENU.BPK PRS3
capture blocker for that build; it should not be read as proof that decoding
MENU.BPK alone implements the title-menu transition.

An inspection of the hash-verified Japanese retail `MENU.BPK` confirms that its
162 PRS3 surfaces decode, and visually identifies save/load panels, Japanese
configuration panels, labels, and small button glyphs. The inspected contact
sheets did not identify the three English title-menu choices shown by Ymir.
This is a content observation, not proof those assets are absent from the game
or that MENU.BPK is unrelated to the title menu. Surface ordering, CLUT,
consumer, placement, and input-to-action dispatch still require a same-session
Saturn trace.

## Native title-menu command/source observation (2026-10-27; startup provenance limited)

A retained Ymir menu-state capture has a frame-aligned VDP1 VRAM snapshot and
a complete command trace. The available record does not establish that its
three-choice screen followed a fresh cold boot in the same run; treat it as a
native menu-state reference, not cold-boot-to-menu proof. In that captured
menu frame, five textured VDP1 commands reference byte spans that each match
exactly once in the authentic Japanese `TITLE.BIN`: two 24×24 spans at file
offset `0x15f6` and three 4bpp text-sized spans at offsets `0x0446`, `0x0576`,
and `0x07d6`. The screenshot shows paired selector graphics and three menu
labels, making these strong candidate source spans for those visible elements.
This observation does not establish each source span's semantic identity, the
Saturn upload route, or the palette's source owner.

The same capture's VDP1 VRAM was checked against every decoded surface in the
hash-pinned Japanese `MENU.BPK` (SHA-256
`740ab2a864f04b89cddb172ce2560044fcc8c6a7f98ae2fe50461aa8da886636`). Although
162 PRS3 surfaces decode, none of the captured textured command source starts
falls within an exact matched MENU.BPK surface range. This narrows the current
menu asset lead toward `TITLE.BIN`; it does not prove MENU.BPK is unrelated or
that Firestaff can yet compose the menu. The captured data and trace remain
external at
`/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_coldboot_menu_20261027/`.

The four distinct 32-byte VDP1 CLUT blocks used by these commands were also
compared directly and word-swapped against all 126 hash-accepted Japanese
retail files in the local corpus. None matched; five files with unaccepted
hashes were excluded. A full VDP1-window SH-2 write trace hit its 250,000-row
limit and dropped 45,183,915 master-SH-2 rows, so it cannot establish upload
ownership. A second cold boot narrowed tracing to `0x05c29000..0x05c48000` and
completed 205,300 rows with zero drops. The final VDP1 VRAM hash matched the
visual capture, but the trace values do not reconstruct the final texture
spans and the trace has no per-frame markers. Thus the SH-2 writer path and
CLUT source remain open.

The narrowed trace provides disassembly anchors in authentic Japanese
`DM.BIN` (SHA-256
`3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124`) under
the historical static code mapping `0x06010040`: its call-target field is
`0x0602623c` (file offset
`0x161fc`), and its caller-return field is `0x06027064` (offset `0x17024`).
The trace labels write rows with PCs `0x0602625c` and `0x0602626c` (offsets
`0x1621c` and `0x1622c`), but static SH-2 disassembly exposes an attribution
mismatch: `0x0602625c` is `tst r0,r0`, while `0x0602626c` is `mov.b r5,@r4`
inside a loop that advances `r4` by 16. The trace reports four-byte writes at
both PCs, despite the latter instruction being a byte store. Therefore these
PCs and call fields identify a candidate routine for further tracing; they do
not yet identify the exact store instruction or authenticate a graphics
upload routine. The function also copies a 256-byte block through a helper
before modifying its local buffer, but the trace does not join that buffer to
the observed texture spans. The separate frame-correlated SCU DMA evidence
below joins `TITLE.BIN` ranges to final VDP1 memory and command reads; it does
not resolve this SH-2 trace's PC attribution or rule out later CPU writes.
The four captured 32-byte CLUTs also have no direct or word-swapped exact
match in the 126 hash-accepted Japanese retail files, so their palette source
remains unbound.

### Raw DM.BIN placement in the later Ymir capture

A separate authentic JP Ymir debug capture reached VDP1 capture frame 13,096.
Its 1 MiB `wram-hi.bin` is the raw WorkRAMH image at `0x06000000`; the first
256 bytes at `0x06010000` exactly equal bytes `0x0000`--`0x00ff` of the
hash-verified retail `DM.BIN`. The initial SH-2 instructions at that address
load the stack pointer and jump to `0x06010014`, so this is a concrete raw
image placement and entry-vector observation, not a synthetic fixture.

Static SH-2 decoding of the authenticated bytes gives a concrete early boot
sequence. The vector at `0x06010000` loads SP=`0x060ffffc` and jumps to
`0x06010014`. That entry calls a byte-clear helper at `0x06010026`; the helper
reads its start and end pointers from `0x060465b0` and `0x060465b4` and writes
zero bytes up to the end pointer. The entry then clears the word at
`0x06082ea8` and calls the function pointer stored at `0x0601005c`, whose
retail value is `0x06010f44`. If that call returns, the entry branches to a
self-loop at `0x06010022`. This establishes the static boot path in authentic
code; this no-render memory capture does not by itself prove which initializer
branches run or what the display shows.

The same image matches `DM.BIN` at `0x0602623c`, `0x0608ba34`, and `0x0608b940`
when offsets are calculated from `0x06010000`. At `0x0608ba46`, the matching
retail instruction is `mov.l r5,@r4`; the complete 2,447-row trace records
2,446 four-byte zero writes from that PC into VDP1 CLUT addresses
`0x05c01000` and `0x05c01010`, plus one earlier two-byte `0x8000` write. The
trace has zero dropped rows. In the matched retail body at `0x0608ba34`, the
routine masks its start pointer with `0x1ffffff0`, ORs in `0x40000000`, sets
the store value to zero, then writes one longword and
advances the pointer by 16 bytes until it reaches the computed end. This is a
strided initialization clear, not evidence of a palette upload or palette
ownership.

This raw image placement must not be conflated with the older frame-12596
title-copy receipt's static `0x06010040` code mapping. The newer snapshot has
different bytes at runtime PCs `0x0602312c`, `0x0602625c`, and `0x0602626c`;
thus the old mapping and instruction attribution are capture-specific and do
not establish a global `DM.BIN` executable base. The older SH-2 trace still
does not identify its exact store instruction or prove a texture upload.
Selected raw evidence is retained at
`/Volumes/Extern-disk/firestaff-data/nexus-menu-clut-writer-trace-20261027/`.

FONT256's authenticated Character Generator bytes now remain in the engine's
source object for the future Saturn consumer. This does not admit glyph coding,
page/PND attributes, layer placement, or text writing; `font_loaded` remains
closed until those parts are bound by the same runtime witness.

## Debug boot memory receipt (2026-10-26)

A system-built Ymir 0.4.2-dev run on TRV2 booted the hash-verified Japanese
retail cue for 600 deterministic frames with `--debug`. It used the verified
Japanese BIOS (SHA-256
`dcfef4b99605f872b6c3b6d05c045385cdea3d1b702906a0ed930df7bcb7deac`) and
recorded bounded SH-2 writes to `0x05c00000..0x05c80000`. The resulting VDP1
VRAM dump is SHA-256
`0e0a67c1eec3c0bf61e7358ded889d3df343a5cb7bd1154b6422636d57bf1d74`.

The capture used Ymir's explicit no-render mode so that it could retain real
emulated memory and CPU-write evidence without producing a synthetic host
frame. It must not be used for visual parity, title/menu placement, or HUD
claims. The raw dump and write trace are retained outside the repository on
the external evidence volume; only their reproducible receipt is recorded
here.

## Long boot memory trace (2026-10-26)

A separate Ymir `--debug --capture-boot-frames 13000` run retained a full
memory snapshot after normal disc boot. The final VDP1 counter was 12947; its
complete command trace had four terminal records and no VDP1 trace drops. The
bounded source scanner found no supported textured draw commands in that
final frame. VDP2 had NBG0, NBG1, and NBG2 enabled (`BGON=0x0007`,
`CHCTLA=0x1212`). The SH-2 write trace reached its 250,000-row cap and reports
420,006 dropped master-SH-2 rows, so it cannot establish complete writer
provenance.

Both NBG0 and NBG1 were 8bpp bitmap layers at VRAM offsets `0x00000` and
`0x20000`. Comparison with the authentic retail `TITLE.BIN` and `MENU.BPK`
data found no exact pixel-span or palette joins. The largest partial byte
matches were 118 bytes to `TITLE.BIN` map 4, 99 bytes to a repeated
`MENU.BPK` surface sequence, and 35 bytes to `TITLE.BIN` maps 1 and 3; these
do not prove asset ownership. A diagnostic decode of the captured NBG0 bytes
and CRAM shows Japanese date/time settings, the date 2026-10-26, and Cancel
/ Confirm labels. This looks like a system date/time page and is not evidence
that Nexus reached its title menu.

This capture used `--capture-no-render`: both VDP1 framebuffers are zeroed and
there is no screenshot. It is useful as a register and memory checkpoint only;
it does not identify what appeared on screen or prove that Nexus reached a
particular game menu. The raw files, SHA-256 list, and clearly labelled layer
diagnostic previews are retained off-repository.

## Captured title-menu frame reconstruction (2026-10-26)

The atomic frame-59 Ymir capture loaded a previously saved Japanese retail
title-prompt state, held Start for 60 of 120 capture frames, and dumped memory
and the VDP1 trace in the same run. It was not a cold boot. A bounded C replay
combines the retained VDP1 display framebuffer, NBG0 8bpp bitmap, CRAM,
registers, and verified zero back-screen table. Its output matches all 286,720
pixels of the hash-pinned 640×448 Ymir screenshot exactly. This confirms static
composition for the captured menu frame; the screenshot was saved after the
memory dump, so exact frame identity is still unproven.

The replay remains capture-only and does not feed the Firestaff viewport or
establish cold-boot-to-menu behavior, title-to-menu input handling, or gameplay
HUD. Separately, a 13,000-loop cold boot with `--capture-no-render` stopped on
a Japanese date/time settings page. That run has no screenshot and incomplete
SH-2 write tracing; it does not prove that Nexus reached the game title. See
the boot-dump receipt on the external evidence disk and
[full capture receipt and SHA-256 identities](NEXUS_MENU_BPK_VDP1_SNAPSHOT_JOIN.md#full-ymir-title-frame-capture-replay)
for the menu-state reproduction command and exact scope.

## Deterministic cold boot reaches the native title prompt (2026-10-27)

Ymir 0.4.2-dev was built on TRV2 with the repeatable
`--capture-pad-input FRAME:BUTTON:HOLD` option (submitted to the Yeager Ymir
fork in [PR #1](https://github.com/yeager/Ymir/pull/1)). A fresh isolated Ymir
profile used the authenticated Japanese Saturn BIOS
(SHA-256
`dcfef4b99605f872b6c3b6d05c045385cdea3d1b702906a0ed930df7bcb7deac`)
and the real Japanese retail cue
`/home/trv2/.firestaff/data/nexus/Dungeon Master Nexus (Japan).cue`. The
isolated profile was marked onboarded to bypass Ymir's first-run UI; no game
state or saved game was loaded.

The deterministic boot schedule pressed Right at frames 700, 720, 740, 760,
780, and 800, then A at frame 830 to confirm the Japanese BIOS date/time
screen. It sent Start for 2 frames at frame 7000 to advance past the opening
intro, then held Start for 60 frames at frame 9000 on the title prompt. The
9,120-frame rendered capture shows the native `PRESS START BUTTON` title
prompt. It does not show the three-choice `NEW GAME` / `CONTINUE` /
`CONFIGURATION` menu. The run loaded no emulator state and no game save, so it
verifies cold boot to the title prompt only.

The emulator was Ymir 0.4.2-dev with `--debug`, built on TRV2 from the branch
that adds repeatable `--capture-pad-input FRAME:BUTTON:HOLD` scheduling. The
authentic Japanese cue SHA-256 is
`878b3bc223bb56e99626dbaa2946d17fb349a2a67a10cd4423742d8ab30b8699`. The
controller-scheduler change is submitted to the Yeager Ymir fork in
[PR #1](https://github.com/yeager/Ymir/pull/1).

The rendered title-prompt screenshot, complete raw memory dump, source-join
report, and bounded SH-2 write traces are retained on the external evidence
volume. `SHA256SUMS.txt` covers the screenshot, all 30 dump files, the Japanese
`MENU.BPK`, the source-join report, and both write-trace captures. The separate
three-choice menu screenshot is a retained menu-state reference whose clean
cold-boot provenance is not established.

| Artifact | Location | SHA-256 |
|---|---|---|
| Native three-choice menu-state reference (not cold-boot evidence) | `/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_coldboot_menu_20261027/title-menu.png` | `8721cce3354bc20b1cd367fd44be3d4ecc60ca65fa89c7d00654e83f5ad7db23` |
| Source-join report | `/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_coldboot_menu_20261027/vdp1-source-join.txt` | `5df73daf4a37f187e0f3e4805d68d7f4870703839e5fb9b2d4c26f8cf12dc3a3` |
| Complete narrowed SH-2 write trace | `/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_coldboot_menu_20261027/sh2-write-narrow/sh2-memory-write-trace.csv` | `53502102c1dcdc0c511983bfaf0ce7e017fe711f26a393e353eea162a82f001d` |
| Trace receipt | `/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_coldboot_menu_20261027/sh2-write-narrow/sh2-memory-write-trace-bundle.txt` | `c463f5d77a57c7883fd2e22ae3bf69aa41823264ad25f804f0535b634b560166` |
| Dump and screenshot manifest | `/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_coldboot_menu_20261027/SHA256SUMS.txt` | `30d4c019f5dccf090553a1e9328b185c1e90305d5c89f50a2f554fef87bc403b` |

The exact command was:

```sh
ymir-sdl3 --debug --capture-boot-frames 9120 --dump-memory --capture-screenshot \
  --capture-pad-input 700:right:2 --capture-pad-input 720:right:2 \
  --capture-pad-input 740:right:2 --capture-pad-input 760:right:2 \
  --capture-pad-input 780:right:2 --capture-pad-input 800:right:2 \
  --capture-pad-input 830:a:2 --capture-pad-input 7000:start:2 \
  --capture-pad-input 9000:start:60 \
  "/home/trv2/.firestaff/data/nexus/Dungeon Master Nexus (Japan).cue"
```

This closes the Ymir cold-boot-to-native-menu evidence gap. The separate
New Game replay also reaches a native 3D viewport, as recorded below. These
emulator results do not establish Firestaff menu rendering or control, a stable
interactive gameplay route, real-save loading through Continue, or HUD parity.
Those remain separate production-parity gates.

The Yeager Ymir fork at `472794e` reproduced the same menu screenshot on
2026-12-19 using the system installation on TRV2. Repeated capture flags
are now collected in argument order. The SMPC trace confirms the scheduled
Right, A and Start inputs. The screenshot SHA-256 is
`8721cce3354bc20b1cd367fd44be3d4ecc60ca65fa89c7d00654e83f5ad7db23`,
matching the earlier reference. This run ended at VDP1 frame 8050 with
178 commands and no dropped command-trace rows. The frame number differs
from the earlier frame-8037 scene capture.

The system binary SHA-256 is
`a5051b202dd45a444bc3e53820a3b4f6c8352df8766bac95e30312087e13f4da`.
The screenshot, memory dumps and input trace are retained on the external
volume at `/Volumes/Extern-disk/firestaff-evidence/nexus/ymir-menu-fixed-20261219.tar.gz`.
Its SHA-256 is
`4dc55d329f188e194248530dc72284413c407d1daf9cf88a587d7bfe7c3dcfab`.
The isolated profile used the Japanese IPL and retained BIOS setup state.
The capture used the command above with `--debug --capture-no-present
--capture-no-instruction-trace` and explicit profile and disc paths.

## Cold-boot follow-up: exact retail FMV frame match (2026-10-27)

A rendered 19,000-frame Ymir run used the authentic Japanese retail disc and
Japanese IPL in the isolated TRV2 profile. It loaded no emulator save state or
game save; the profile retained its BIOS setup configuration. With `--debug
--fast-forward`, Start was held for two frames at capture-loop frames 9,000,
13,000, and 15,000.

The endpoint screenshot is an exact match to zero-based frame 626 of the
authentic Japanese retail `DMV0.AVI` video. The AVI SHA-256 is
`eafb4c638db9ffada9e929d82299562e0a9d3eb73fb2a47858c0de0dc0fa57bb`; it is
RIFF AVI using TrueMotion 1.0 at 320×180 and approximately 15 fps. The native
Ymir screenshot is 640×448. Its centered crop `image[42:402:2, ::2]` matches
all 57,600 decoded frame pixels after Saturn RGB5 quantization (`& 0xF8`),
with zero mismatches.

The final VDP1 capture is frame 15,907, with four command rows and 785,986
retained trace rows with zero drops. The video draw at command offset `0x40`
uses PMOD `0x0028` (colour mode 5), SRCA `0x8f80` (VRAM byte offset
`0x47c00`), and SIZE `0x28b4` (320×180), placing the image at y=21–200.
Capture-loop frame 19,000 and VDP1 frame 15,907 are separate counters. The
SCU DMA trace retained 16,384 rows but dropped 4,485
(`trace_data_complete=0`), so it cannot provide complete transfer provenance.

This confirms authentic full-screen video output, likely the opening FMV in
this boot sequence. It does not prove which input selected or started the
video, the three-choice menu transition, a stable playable level, gameplay,
or HUD.

The Ymir executable SHA-256 is
`f5d94ee84762d81e97f950d6cfc4253b4f72c61dc5c4f376b4296235ed46dcc3`. At
inspection, its source worktree was based on commit
`534ed10c6f7f13a3ba752476eea191be3ab553b4` with tracked-diff SHA-256
`2442944df961bf0079f61a032b2ca09f3252be4416a28471aee72573b49e4d5d`. These
identify the observed executable and source worktree state; they do not
independently prove the binary was built from that exact source snapshot.

The screenshot, raw Ymir dumps, run log, reproducible RGB5 comparison, and
retail TM.BIN disassembly receipts are retained at
`/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_coldboot_rendered_20261027/rendered_menu_candidate_19000/`.
The screenshot SHA-256 is
`903e710b455df66a1df79adcdf1e1a9a6c8fdc257833f0eed9e80def840d541a`; the run
log SHA-256 is
`caf636e378d9888b4c97e01b12ddd864b0564e292fceb6f5ffc97b14f442d282`; the
`DMV0_FRAME_MATCH.txt` SHA-256 is
`51081a26e28878ac6f90a102fe79c76a51c519d3aba5c23f7e9b4612364d298f`; the
`TM_BIN_AVI_DISPATCH.txt` SHA-256 is
`884a62d68879edec2239fcafb0addec581c3e27ae252ddc606c4240303658d40`;
`README.md` SHA-256 is
`42ee176d4a06c539864fbcd4e68a176ea1ea579627be31ea0699faa5d0ade67a`; and
`SHA256SUMS.txt` SHA-256 is
`6d831e2f30bbf32031ae0586f152a5ee0aef80d67cec0183a76fba8a7ed27ae1`. All 37
listed bundle files passed checksum verification. This is diagnostic evidence;
it is not a Firestaff asset or a parity admission.

## Retail TM.BIN video dispatcher disassembly (2026-10-27)

The authentic Japanese retail `TM.BIN` is 160,044 bytes with SHA-256
`d87485fe6eba1f6e9fbbf487f5fcdd994911136905e6172e5bb5bc0122407eb6`.
With load base `0x06010000`, the three embedded video-name strings map to:
`DMV0.AVI` at file offset `0x1968c` / runtime `0x0602968c`,
`DMV1.AVI` at `0x19698` / `0x06029698`, and `DMV2.AVI` at `0x196a4` /
`0x060296a4`.

The module entry routine at file offset `0x00` reads the selector at SH-2
address `0x00200000` at PC `0x0601006c`. It branches on values 0, 1, or 2 and
loads the corresponding AVI pointer from its literal pool at offsets
`0x260`, `0x264`, and `0x268`. It calls the shared playback routine at
`0x06010eec`; the DMV0 branch passes `0x000a0000` in `r5`. After the shared
playback call returns, the routine makes further calls and reads the word at
`0x06029978`. If it is not 2, control branches to `0x060100e0`. If it is 2,
the code tests the word addressed by `r14`: when nonzero, it clears byte
`0x0020000b` and branches to `0x060100e0`; when zero, it loads a call target
from `0x0600026c` and calls through that pointer. These are static control-flow
observations, not proof of the values used during cold boot or the following
menu transition.

The retained excerpt was produced with GNU objdump's `-m sh4` decoder setting.
The retail Saturn CPU is SH-2; this evidence claims only the displayed opcode
bytes and their compatible control flow, not an SH-4 execution target. The
reproducible command and raw output are retained at
`/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_coldboot_rendered_20261027/rendered_menu_candidate_19000/TM_BIN_AVI_DISPATCH.txt`.

This is high-confidence static evidence of a retail three-video dispatcher and
shared playback call. Together with the exact DMV0 frame-626 pixel match above,
it connects the rendered screenshot to the authentic video path. It does not
show which caller sets selector `0x00200000` during cold boot, establish
selector 0 as the startup default, identify the Start skip behavior, or prove
how the three-choice menu is entered. The load base is supported by the AVI
pointer arithmetic and the documented TM overlay mapping at file offset
`0x4500` to runtime `0x06014500`; it remains a disassembly load hypothesis.

`DM.BIN` contains resource-string anchors for `MENU.BPK`, `yam\menu.c`,
`FONT256.S2D`, and `STABG.BIN` at offsets `0x373b4–0x373d8`, and
`TITLE.CG` / `TITLE.BIN` at `0x38e6c` / `0x38e78`. These strings do not
identify the title-menu entry routine. The next useful dynamic trace should
capture SH-2 call/branch edges and selector/return globals around cold-boot
loop frames 6,900–7,100 and 8,900–9,120, then correlate them with Start reads
and frame-indexed VDP1 commands.

## Complete cold-boot SCU DMA trace (2026-10-27)

A follow-up run used Ymir's explicit SCU DMA trace route with the same
hash-verified Japanese retail cue, BIOS, and deterministic cold-boot pad
schedule described above. Ymir was run with `--debug --capture-boot-frames
9120 --dump-memory --capture-no-present --capture-no-render --trace-scu-dma`.
The emulator loaded no save state or game save. Input timing was recorded in
the retained run log. The full capture retained 8,399 SCU DMA transfers in an
8,400-line CSV including its header; the manifest reports a 16,384-row
capacity, zero dropped rows, no overflow, and complete trace data.

The retained SCU DMA table records transfer metadata; it does not contain the
transferred payload bytes. The listed source addresses were compared with the
final captured high-WRAM image, final VDP1 VRAM, and the authentic Japanese
`TITLE.BIN` (SHA-256
`51f1f18b68acf5993b00ffcb458ef2a7372b21595656f3ed5b95520c9a305fc3`,
112,216 bytes). Several final high-WRAM spans at the recorded source addresses
match exactly:

| Transfer | Captured WRAM source | VDP1 destination | Size | Exact `TITLE.BIN` offset |
|---:|---:|---:|---:|---:|
| 3777 | `0x060ab376` | `0x05c44060` | 288 bytes | `0x15f6` |
| 3764 | `0x060aa1c6` | `0x05c47de0` | 256 bytes | `0x0446` |
| 3765 | `0x060aa2f6` | `0x05c479e0` | 256 bytes | `0x0576` |
| 3767 | `0x060aa556` | `0x05c46f60` | 416 bytes | `0x07d6` |

The 288-byte source address of transfer 3778 (`0x060ab4c6`) corresponds to
VDP1 VRAM address `0x05c43be0` in the trace, but its final WRAM bytes do not
match the cited `TITLE.BIN` span; its source ownership remains unassigned. The
SCU trace records transfer order, source/destination addresses, and counts,
not payload bytes or a per-transfer frame number. These comparisons are
final-state byte/address evidence from one deterministic run. They do not
prove that a DMA payload matched `TITLE.BIN` or timestamp a transfer to the
VDP1 menu frame.

The external evidence bundle is retained at
`/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_coldboot_menu_20261027/scu_dma_complete_20261027/`.
Its manifest SHA-256 is
`5b2ede0748d3a4b009f4d6d781e1fbc9897c114be270e69a567daf277cefed36`; the
trace CSV SHA-256 is
`718f10d71fcae26437224362abf245f594fdb07d15cb3732ddebbd4d7322039c`. The
bundle's `SHA256SUMS.txt` was checked against every retained artifact. The
same trace functionality is proposed in [Yeager Ymir PR
#2](https://github.com/yeager/Ymir/pull/2), stacked on its deterministic input
capture PR #1.

The retained README does not record the Ymir source revision used to build this
capture. The TRV2 worktree inspected during this follow-up has base commit
`bf68a2fdb13e533e7b6c6c9a511701ec52609220` and an uncommitted tracked diff
whose SHA-256 is
`ec59cfa728cb73f032836eaa5d8782bdfdf1bc1702d906af6b3ef627a2e95082`. This
identifies the inspected worktree state, but the retained capture does not
bind that state to the executable; the exact build revision is therefore
unverified.

This adds reproducible evidence linking recorded DMA source addresses to
matching bytes in the final WRAM snapshot for the authentic cold boot. It does
not prove the payload bytes transferred, label the exact semantic role of
each texture, bind the palette source, prove transfer-to-frame timing, or
admit a Firestaff title-menu renderer. The existing production gates remain in
force.

## SCU DMA transfers indexed by deterministic capture frame (2026-10-27)

A follow-up authentic cold-boot run added a zero-based CLI capture-loop frame
to every SCU DMA transfer row. It used the same hash-verified Japanese retail
disc and BIOS, with no save state or game save. The capture ran 9,120 frames
with `--debug --capture-no-present --capture-no-render --trace-scu-dma` and the
same deterministic date/time, intro-skip, and title-prompt inputs documented
above. The no-render run has no screenshot and cannot establish displayed
pixels.

The SCU manifest reports 7,986 retained transfers, zero dropped rows, and
complete trace data. The CSV has 7,987 lines including its header. Transfer
rows 3347, 3348, 3350, and 3360 are each indexed to capture-loop frame 7564.
At each listed source address in the final high-WRAM snapshot and destination
range in the final VDP1 VRAM snapshot, the bytes independently match the
corresponding authentic Japanese `TITLE.BIN` span. The metadata row counts and
addresses align these snapshots; the trace itself does not contain transfer
payload bytes:

| Transfer | Capture-loop frame | WRAM source | VDP1 destination | Bytes | `TITLE.BIN` offset |
|---:|---:|---:|---:|---:|---:|
| 3347 | 7564 | `0x060aa1c6` | `0x05c47de0` | 1,024 | `0x0446` |
| 3348 | 7564 | `0x060aa2f6` | `0x05c479e0` | 1,024 | `0x0576` |
| 3350 | 7564 | `0x060aa556` | `0x05c46f60` | 1,664 | `0x07d6` |
| 3360 | 7564 | `0x060ab376` | `0x05c44060` | 1,152 | `0x15f6` |

These values are capture-loop frames, not VDP1 frame numbers. The VDP1 receipt
for this dump ends at VDP1 frame 8037 with 178 commands for that frame; the
run does not provide an exact mapping between the two counters. The data
therefore strengthens byte provenance and deterministic timing, but does not
assign semantic labels to texture spans, identify palette ownership, or prove
a transfer-to-displayed-frame relation.

The raw dump bundle and reproducible receipt are retained at
`/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_coldboot_menu_20261027/scu_dma_frame_index_20261027/`.
Its README SHA-256 is
`65c2fe206b937c3dc2a4e09cb1626389db458c9b9f5ca89a01b678a044a07c7d`, its
checksum-list SHA-256 is
`e9716f9f444789cba25613cab128e8a92a1400a49888f0948e3ac315e359f849`, and the
SCU CSV SHA-256 is
`77e3e2e1e667956092e1fd75b183e5e0929f1dd698d22364171be90561e4a4bb`. All 31
dump files were verified after transfer to the external evidence disk.

This capture uses the frame-indexed exporter proposed in [Yeager Ymir PR
#2](https://github.com/yeager/Ymir/pull/2). It remains diagnostic evidence;
the Firestaff title-menu rendering and interaction gates stay closed.

## SCU DMA to VDP1 frame correlation (2026-10-27)

A subsequent run used Ymir's trace-bundle v4, which records the VDP1 frame
index immediately before and after each deterministic capture-loop frame. Four
SCU DMA transfers at capture-loop frame 7564 all have VDP1 frame 6890 both
before and after the emulated frame. This pins the transfers to VDP1 frame
6890, rather than estimating their VDP1 time from the overall capture length.

The final high-WRAM source spans and final VDP1 VRAM destination spans for
transfers 3347, 3348, 3350, and 3360 independently match authentic Japanese
`TITLE.BIN` offsets `0x0446`, `0x0576`, `0x07d6`, and `0x15f6`. The trace records
addresses, counts, and timing metadata, not the bytes on the DMA bus.

The same run's final VDP1 frame is 8037. Its 178-command trace has five
textured draws at indices 171–175 reading from those four VDP1 destinations:
two 192×3 draws at `0x44060`, then 64×8 at `0x47de0`, 64×8 at `0x479e0`,
and 64×13 at `0x46f60`. The source byte counts and addresses match the
transfer destinations and `TITLE.BIN` joins. A check of the SCU trace found
no later SCU DMA writes overlapping these four destination ranges. This correlates the final snapshot bytes with VDP1 command reads in one
cold-boot run. It does not prove that the SCU DMA bus transferred those exact
bytes, because the trace is metadata-only and later CPU writes are not
excluded. CLUT ownership also remains unresolved.

The five corresponding command records in the earlier rendered native-menu
capture at VDP1 frame 8050 match these draw words, geometry, and source
addresses; only their VDP1 link word differs. That separate rendered capture
has the retained menu screenshot at
`/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_coldboot_menu_20261027/title-menu.png`,
SHA-256
`8721cce3354bc20b1cd367fd44be3d4ecc60ca65fa89c7d00654e83f5ad7db23`.
The current trace-v4 run used no-render mode and has no screenshot, so it
cannot establish its own displayed pixels.

The complete raw capture and receipt are retained at
`/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_coldboot_menu_20261027/scu_dma_vdp1_frame_map_20261027/`.
Its README SHA-256 is
`5fb18214931b5837b9e7fcaf02d933cc91f7f741d45d59c4fffce6a0033875bb`, the
checksum-list SHA-256 is
`ccb38a615a5ae0f5d1dbf514431a2ad17e77f0b21877852e213140b30ac21a18`, and
the SCU trace CSV SHA-256 is
`2b008715262da43fb9d675a87cc92695a36eb64a26a3e014af3dda89a6e7b6e8`.
All 32 dump files were verified after copying to the external evidence disk.
The supporting exporter update is in [Yeager Ymir PR
#2](https://github.com/yeager/Ymir/pull/2).

This is stronger source-to-command evidence for the native menu path, but it
still does not provide CLUT source ownership or admit a Firestaff renderer.

## Sources

- DMWeb Nexus file formats and DMN Data File Decoder.
- `src/nexus/nexus_v1_engine.c` and `src/nexus/nexus_v1_title.c`.
- `docs/nexus/NEXUS_RUNTIME_CAPTURE.md`.
- [NEXUS_STRICT_FIDELITY_INVENTORY.md](NEXUS_STRICT_FIDELITY_INVENTORY.md).

## Cold-boot title menu and retail menu navigation (2026-10-27)

A rendered Ymir 0.4.2-dev run on TRV2 used the authentic Japanese retail
disc and BIOS in an isolated profile. It loaded no emulator state or game
save. After confirming the BIOS date/time screen, the deterministic schedule
sent Start for two frames at capture-loop frames 9,000 and 13,000, then one
frame at 15,000. At 16,000 capture-loop frames, the rendered retail screen is
the native three-choice menu: `NEW GAME`, `CONTINUE`, and
`CONFIGURATION`. This extends the clean-boot evidence beyond the title
prompt; it remains an emulator capture, not a Firestaff menu implementation.

The endpoint was saved as diagnostic emulator slot 3. Reloading that state
and advancing two frames with no input leaves the main menu visible. From the
same state, one frame of Down moves the selection from `NEW GAME` to
`CONTINUE`. Two one-frame Down pulses followed by a one-frame A pulse open
the native `CONFIGURATION` page, which displays Music, Sound, Game level,
Monster gauge, and Exit. These short replay captures establish that Ymir's
frame-indexed input route drives these visible menu transitions from this
authentic retail state. The saved emulator state contains no game save.

The final capture receipt reports VDP1 frame 13,108 and command cursor 168.
These are distinct from the 16,000-loop-frame capture counter. The evidence
bundle, screenshots, run log, VDP dumps, and saved state are retained on the
external evidence disk at
`/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_coldboot_rendered_20261027/`.
The cold-boot menu screenshot SHA-256 is
`2b64c0baeb8f006f68176eb1f70bc7e4c626db9ec77f2157a1d20daef89387ec`;
the no-input replay is
`4476cc68722372b9f57b237374801a12bcfdac6d2e8aa068f575aa8bc87960c4`;
the Down replay is
`70ef5517ba73309fb63722a2af3c553e7863e02ab10ebf1414bc19a1cf9548a1`;
and the Configuration replay is
`dffac2f786b92b543ddfed7b6eb969d50b5f2b7e115a5e1a2423537c01e18427`.
All 24 retained files in the new bundle pass its SHA-256 manifest.

The original run used `--debug --capture-boot-frames 16000
--dump-memory --capture-screenshot --capture-save-state 3` with deterministic
Start pulses at frames 9,000, 13,000, and 15,000. The navigation replays used
`--load-state 3 --capture-frames` with no input, Down, or Down/Down/A
respectively. The full commands and hashes are recorded in the external
bundle README.

This establishes a native retail menu and a narrow menu-navigation route in
Ymir after a no-save cold boot. It does not prove the semantic purpose of
every input across regions, a stable New Game transition to a playable level,
Continue behavior with real save data, Firestaff menu input or destination
execution, or gameplay HUD/viewport parity. The English foreground sprite
rendering is implemented as described below; the background and full-screen
composition remain open.

## New Game reaches the native 3D viewport (2026-10-27)

A short Ymir replay loaded diagnostic slot 3 from the no-save cold-boot menu
capture, where `NEW GAME` was selected. It pressed Control Pad 1 A for two
capture frames and advanced 1,200 frames with `--debug --fast-forward
--capture-no-present`. The final 640×448 image is the native first-person
corridor viewport. Its SHA-256 is
`8ede95f1fd777eda69ebcfc91d0268194e501f145306eb1fc2971ed0113a2274`,
matching the previously retained retail viewport checkpoint.

The complete VDP1 trace retained 137,849 rows with zero drops. The final
capture is VDP1 frame 1,005 with 151 command rows; the 1,200-frame Ymir
capture-loop counter is separate. The screenshot shows no party HUD. The
diagnostic profile was isolated under TRV2 `/dev/shm`; no retail save or
Firestaff data was modified.

The screenshot, VDP1 register/trace receipts, run log, and checksum manifest
are retained at
`/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_coldboot_rendered_20261027/replay_new_game_from_menu/`.
The screenshot SHA-256 is
`8ede95f1fd777eda69ebcfc91d0268194e501f145306eb1fc2971ed0113a2274`;
the checksum manifest SHA-256 is
`c10afefda0c76e2786a321b40942939bd252c31dee6bcdfb11f2c8978ee5b845`.
Every listed artifact passed verification.

This verifies that selecting `NEW GAME` from the native retail menu reached a
native 3D viewport in this run. It does not establish a stable or fully
interactive level, exact room/resource identity, the full gameplay input
route, the party HUD, or Firestaff presentation parity. Those remain separate
gates.

## Additional menu-candidate VDP1 source join (2026-10-27)

A separate Ymir debug dump from the authentic Japanese retail corpus records
178 VDP1 commands at frame 8050 with no dropped rows. Its command records are
175/178 identical to the retained title-menu capture at frame 497 when live
local-coordinate fields are excluded. The three differences occur at command
indices 171, 172, and 177. Because this dump has no paired screenshot or input
schedule receipt, it remains a menu candidate rather than a new menu-state
admission.

Against the hash-verified Japanese retail corpus, 121 of 137 textured VDP1
commands have informative exact-byte joins, including `LEV00.DGN` Structure2
spans; 16 command spans remain ambiguous across repeated retail bytes. The
real Japanese `MENU.BPK` decodes to 162 PRS3 surfaces, of which 86 exact whole
surface byte sequences are resident in the captured VDP1 VRAM. None of the 137
textured commands starts inside those matched surface ranges. This establishes
byte residency and command-source observations only; it does not prove that
the menu draws `MENU.BPK`, identify the remaining command owners, or authorize
Firestaff rendering.

Raw capture bytes remain outside Git under
`/Volumes/Extern-disk/firestaff-data/`. Hashes, analyzer output, and
reproduction commands are recorded in
[`nexus_v1_menu_candidate_source_join_20261027`](../../parity-evidence/verification/nexus_v1_menu_candidate_source_join_20261027/README.md).

## English-version boot attempt and menu-asset residency (2026-10-27)

A separate run used the authenticated English-version ISO and the installed system
Ymir executable on TRV2. The earlier empty-profile attempt stalled before
reading the game startup file. A follow-up profile reused the Japanese
profile's saved SMPC persistence bytes as emulator setup state, with the
English disc and USA 1.01a BIOS. This changed no disc or game-save data.

Ymir logged a read of authentic `0DMSTRT.BIN` (SHA-256
`8a026f155af27cfd43a33b29f7da5b75ee7b09b2c4f016fc3be1ebb4787d20b6`) followed
by a CD Block soft reset. It did not log a `DM.BIN` read. The resulting VDP1
snapshot is frame 12467 with 168 command rows, but the trace ends before the
last command's CMDLINK target and has no END command. The complete-command
source join therefore rejects it.

The installed English `MENU.BPK` matches the authentic retail SHA-256
`f2f78dddfe37a5ff414775ae888f164624e987059934b034ba36299cc769d2ca`. Of its
162 bounded PRS3 surfaces, 86 have exact byte matches in the captured VDP1
VRAM using direct or word-swapped comparisons; all 86 include a direct match,
and none matches only after word swapping. In that frame, 132 commands are
textured sprites and none starts inside the matched surface ranges. This proves
only that those retail bytes are resident in VDP1 VRAM; it does not prove that
the title menu is displayed or that those surfaces are drawn. The regional
snapshot analyzer now accepts the authenticated Japanese, English, and French
`MENU.BPK` hashes; its English report records these counts and keeps
`semantic_admission=blocked`. All three authentic regional packages decode all
162 PRS3 surfaces with this analyzer.
The VDP2 write trace dropped 1,376,570 rows, and the SCU DMA trace reports
unknown overflow, so neither trace establishes complete transfer provenance.

The full capture and analysis are retained on the external evidence volume at
`/Volumes/Extern-disk/firestaff-data/nexus-english-boot-20261027/english-us-smem-13310/`.
A later controlled run supersedes that conclusion. Its full VDP1 command list
and native English menu are documented below; the earlier run remains useful
only as an incomplete capture receipt.

## English cold boot reaches the native title menu (2026-10-27)

A fresh controlled run used the authenticated English-version disc image, USA 1.01a IPL
ROM, and the installed Ymir 0.4.2-dev executable on TRV2 with debug tracing
enabled. The ISO SHA-256 is
`16786e6165d8cbf7f6394dd9bc7171fbb561c1ba40b77ad7cba3c275fde2804e`, the CUE
SHA-256 is
`b96f01e2f8ce3ab9c8e4a33d5a0c7076cdc1bfd247a85a1454e6c36c8a616f33`, and the
IPL ROM SHA-256 is
`96e106f740ab448cf89f0dd49dfbac7fe5391cb6bd6e14ad5e3061c13330266f`. The
emulator profile reused Japanese SMPC persistence bytes for setup; no emulator
save state was loaded and no game save was present. No disc or save data was
modified.

The retained screenshot shows the English-version title screen and all three
native choices: `NEW GAME`, `CONTINUE`, and `CONFIGURATION`. Its SHA-256 is
`341cb38191bfbb563912d6ef0c6e2989d51eb6136d48fcffee197cafd7264810`. A
read-only replay of the same-frame VDP1 display framebuffer, NBG0 bitmap, VDP2
CRAM, and registers reconstructs a 320×224 image that matches every RGB pixel
when scaled 2× to the screenshot. The registers enable only NBG0 as an 8bpp
bitmap (`BGON=0x0001`, `CHCTLA=0x0013`). This verifies same-frame composition
but does not identify the bitmap's retail source or admit the capture-only
replay as a production renderer. The frame-aligned VDP1 bundle is frame 13106
with 178 command rows, a complete trace, and zero dropped rows. The retail
source join binds nonzero texture bytes for
126 of 137 textured draws; the other 11 source spans are all zero and are
excluded as uninformative padding. This is partial byte provenance, not
complete surface, palette, order, or consumer ownership.

The authentic English `MENU.BPK` still has 86 of 162 decoded PRS3 surfaces
whose bytes occur in VDP1 VRAM, but none of the 137 textured command source
starts falls inside those matched surface ranges. The capture therefore does
not establish that `MENU.BPK` supplies the visible menu. The native screen is
visible in Ymir, while Firestaff's production title/menu composition and
presentation remain unimplemented or unadmitted by the existing evidence
gates.

Ymir's log records `0DMSTRT.BIN` and a CD Block soft reset, but no
`DM.BIN` file-read event. Independently, the captured `wram-hi.bin` contains an
exact 230,669-byte prefix of the authenticated 555,144-byte English `DM.BIN`
at raw dump offset `0x10000`; this proves that this prefix was resident in WRAM,
not that the full file was loaded or that the log's read path is understood.
The retained evidence is stored outside Git in the local external capture
bundle.
This establishes the English-version emulator's cold-boot-to-menu path. It does
not establish complete Firestaff menu composition or input, Continue/save
loading, or playable-level, viewport, or HUD parity. See the
[English cold-boot evidence receipt](../../parity-evidence/verification/nexus_english_coldboot_menu_20261027/README.md)
for hashes and reproduction commands.

## English retail title-menu sprite ownership (2026-10-27)

Firestaff now has a bounded renderer for the authenticated English `NEW GAME`
and `CONTINUE` VDP1 sprites described below. It accepts only the exact
hash-pinned English retail `TITLE.BIN`, retains that source buffer with the
loaded title, and draws the five captured sprites and their captured palette
colors at the verified positions over the existing title framebuffer. This
implements those foreground sprites only. The background bitmap remains
unbound, and the renderer does not claim full-screen composition, Japanese New
Game, Configuration, or destination execution. The runtime menu reducer
remains responsible for selection; an unsupported selection is left to the
existing title renderer.

A follow-up used a copy of the authentic English menu savestate
(`a997636cb5b40745e1065827361d3653c07475e716c8397542f36c372514f62b`) in a
separate Ymir profile on TRV2. The copied savestate, English retail ISO and CUE,
and USA 1.01a IPL hashes are recorded in the [sprite source receipt](../../parity-evidence/verification/nexus_english_title_menu_sprite_join_20261027/README.md).
One 12-frame run held no input and retained New Game. A second run held Down
for four frames beginning at capture frame 4 and retained Continue. Both
frame-aligned VDP1 bundles identify frame 5, contain all 178 command rows, and
report zero dropped rows.

The retail `TITLE.BIN` SHA-256 is
`a634e8daf2a581df154b454919ee2ed44e937371668219d7cdf6d0983a613e44`. For New
Game, the five visible VDP1 draws read retail offsets `0x14a6`, `0x14a6`,
`0x0446`, `0x0576`, and `0x07d6`. For Continue, they read `0x0316`, `0x14a6`,
`0x14a6`, `0x06a6`, and `0x07d6`. Their two distinct 16-color palettes match
captured CRAM bytes to `TITLE.BIN`: the icon palette matches uniquely at
`0x1486`, while the identical text palette occurs at `0x02f6`, `0x0426`,
`0x0556`, `0x0686`, `0x07b6`, `0x0986`, and `0x1f06`. The capture cannot
distinguish which identical text-palette copy was uploaded. Captured dimensions,
VDP1 placement, sprite priority, CRAM colors, and VDP2 back-screen composition
reproduce all 1,451 visible pixels in each screenshot. The external captures and extracted retail
`TITLE.BIN` are retained at
`/Volumes/Extern-disk/firestaff-evidence/nexus/nexus_english_menu_source_join_20261027/`.

This binds the five English menu sprites and both palette tables to authentic
`TITLE.BIN` data and the captured display colors. Firestaff renders the two
verified foreground layouts, but this does not bind the background bitmap,
full-screen composition, upload timing, the Configuration page, or the complete
menu interaction route. The wider English VDP1 source join remains
partial at 126 of 137 informative draws; its remaining 11 spans are zero
padding. A byte-for-byte pair comparison of the separate New Game and
Continue savestate replays shows identical full VDP2 VRAM, CRAM, and register
snapshots at capture frame 5. Their NBG0 bitmap is unchanged (SHA-256
`b802a3196a9d2183b336ab5c770028670ed658e8ed9ba582046096fc01d23f91`); only
the compared VDP1 VRAM, framebuffer, and command trace differ. This isolates
the observed selection change to VDP1 state without identifying the shared
background's retail producer. Exact VDP2 hashes and changed-byte counts are in the
[English sprite receipt](../../parity-evidence/verification/nexus_english_title_menu_sprite_join_20261027/README.md).
The bounded retail-source scan reports zero exact NBG0 matches across 410
decoded sources from the authenticated English disc members; its result remains
`source_join=unbound` and `semantic_admission=blocked`.
An additional raw-byte scan finds one sparse 1,603-byte overlap between
`TITLE.BIN` (`0xa2b6`) and NBG0 (`0x102b0`); the same bytes appear once in the
captured SH-2 WRAM-high snapshot. Only 23 bytes are nonzero, and no VDP2 write
trace links that buffer to the bitmap, so the overlap remains an unproven
producer candidate. Details and hashes are in the
[English sprite receipt](../../parity-evidence/verification/nexus_english_title_menu_sprite_join_20261027/README.md).

## Japanese New Game and Continue foreground rendering (2026-10-28)

The Japanese New Game and Continue layouts are admitted only for the
authenticated Japanese retail `TITLE.BIN` (SHA-256
`51f1f18b68acf5993b00ffcb458ef2a7372b21595656f3ed5b95520c9a305fc3`, FNV-1a64
`064414f722d0409c`). Firestaff draws five source-bound foreground sprites
for both observed Japanese menu selections. The New Game frame 8,050 markers
use source offset `0x15f6`, with their palette uniquely at `0x15d6`; Continue
frame 8,047 uses marker source `0x1b36`, with its palette uniquely at
`0x1b16`. Text CRAM palette bytes match seven identical copies in `TITLE.BIN`
(`0x02f6`, `0x0426`, `0x0556`, `0x0686`, `0x07b6`, `0x0986`, and `0x1f06`).
The renderer uses those regional palette bytes and the captured 31/32 blend
over the verified black back-screen. It does not substitute English art or
color.

`verify_nexus_title_sprite_screenshot.py` confirms all five source spans,
regional palette bytes, and all 1,495 visible New Game texels and 1,441 visible
Continue texels against their retained Japanese screenshots. The screenshot's
exact acquisition-frame identity remains unproven. The background,
full-screen composition, Configuration page controls, Continue loading, and
gameplay HUD/viewport remain open. Both regional Configuration renderers and
all three regional title-row mouse selections are source-bound. See the
[Japanese sprite evidence receipt](../../parity-evidence/verification/nexus_japanese_title_menu_sprite_join_20261028/README.md).

The two captures have byte-identical first 128 KiB of VDP2 VRAM (NBG0),
SHA-256 `0a3b8b5ba0bd9e9c4b549d136961b44439d2534cbb7060c5bcbdca6da9c53d08`,
with 18,513 nonzero bytes. No complete decoded Japanese retail source matches
that bitmap. A separate, complete frame-tagged VDP2 trace joins a 921-byte raw
span from Japanese `TITLE.BIN` `TITL` record 2 (`0xb438 + 0x46a`) to NBG0
offset `0xd404`. Retail
frame 6,869 clears that span; frame 7,729 writes 608 matching byte lanes, and
replaying the intervening writes reconstructs all 921 source bytes. The bound
snapshot is frame 8,060. Its 295 nonzero pixels occupy native NBG0 coordinates
`x=13..307, y=106`, the blue divider below the logo in the paired Ymir
screenshot. This verifies a partial source-to-VRAM transport, not the full
bitmap decode, layer meaning, or presentation. See the
[NBG0 source-trace receipt](../../parity-evidence/verification/nexus_japanese_title_menu_sprite_join_20261028/README.md#frame-bound-nbg0-source-span).

## Authentic Japanese title-menu Down selection (2026-10-27)

A fresh isolated Ymir profile cold-booted the hash-verified Japanese retail
disc with the authenticated Japanese IPL. After the established BIOS date/time
and title-prompt input schedule, Control Pad 1 Down was held for two frames at
capture frame 9,100. The native screenshot shows `CONTINUE` selected. The run
loaded no emulator state or game save; Ymir created a new internal backup-RAM
image in the fresh profile. No retail data was modified.

The 8,047 VDP1 frame contains 178 commands, and the command trace is complete
with no dropped rows. The final five active texture draws have exact byte
matches in the authentic Japanese `TITLE.BIN`: command 171 at VDP1 source
`0x481e0` reads 256 bytes matching offset `0x0316`; commands 172 and 173 at
`0x42e60` each read 288 bytes matching offset `0x1b36`; command 174 at
`0x475e0` reads 256 bytes matching offset `0x06a6`; and command 175 at
`0x46f60` reads 416 bytes matching offset `0x07d6`. The command table relocates
between runs, so the screenshot verifier selects roles by retail source offset,
dimensions, screen position and visible-pixel count rather than command
address. The earlier retained cold-boot image with `NEW GAME` selected has a
separate four-draw source-offset observation at `TITLE.BIN` offsets `0x15f6`,
`0x0446`, `0x0576`, and `0x07d6`; this verifier does not claim to validate that
capture.

The verifier reads `TITLE.BIN` from the authentic CUE/BIN in memory and checks
the Japanese `CONTINUE` layout plus English `NEW GAME` and `CONTINUE` layouts.
For each it requires the captured retail offsets, dimensions, positions, and
visible-pixel counts, then checks the 4bpp CRAM lookup, priority 5, and 31/32
top-screen ratio over the captured VDP2 back screen. The English layouts each
match 1,451 visible pixels. These remain sprite-level source and color joins;
whole-screen composition and screenshot-to-dump frame identity remain
unproven.

A repeated cold boot with the same schedule retained VDP1 frame 8,060. The
frame-aligned VDP1 receipt again contains 178 commands with no dropped rows,
and the screenshot has the same SHA-256 as the earlier Continue capture
(`741c620e945b5ab3e05f6bc5d182fc4ada9439071b79718f67326bcdd56c6118`). The
current screenshot verifier passes all five sprite roles and all 1,441 visible
pixels for this repeat capture. A snapshot-only bitmap-source analysis found
zero exact retail-source matches for NBG0's 131,072-byte bitmap, despite its
enabled 8bpp bitmap mode and 1,024 title-palette CRAM word matches. It reports
`source_join=unbound` and `semantic_admission=blocked`.

The accompanying VDP2 memory-write trace is not complete at the displayed
endpoint: its 250,000 retained rows stop at VDP1 frame 7,729 and it reports
1,309,722 dropped rows before frame 8,060. The SH-2 VDP2-write trace also
reports 1,046,883 dropped rows. The SCU DMA trace reached its 1,024-row cap
without an overflow receipt, so it cannot be treated as complete. These traces
do not identify the NBG0 bitmap producer or authorize semantic/display
admission. Raw capture files and reports are kept outside Git in the
`ymir_nexus_menu_vdp2_provenance_20261027` external evidence bundle; its
`SHA256SUMS.txt` validates the retained files.

A follow-up authentic Japanese capture retained a complete SH-2 trace
(`796,230` rows, capacity `1,000,000`, zero dropped) and a VDP2 trace window
covering frames `7,550`–`7,716`. An exploratory offline scan reported that the
`15,264` width-one VDP2 writes below address `0x20000` at frame `7,716` appear
as one ordered sequence in the SH-2 master trace, starting at row `780,966`,
with one call context (PC `0x06023128`, caller return `0x06023176`, target
`0x06023108`). This is a candidate sequence match, not a frame-scoped producer
join: SH-2 rows have no frame tags and the retained SH-2 receipt contains no
frame bounds. The final VDP2 VRAM snapshot is frame `8,047`, after the VDP2
trace ends, so its byte agreement cannot establish which frame produced the
SH-2 sequence. The committed analyzer therefore fails closed on this retained
bundle instead of reproducing the exploratory attribution.

Read-only Ghidra decompilation of hash-verified Japanese `DM.BIN`
(`3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124`) shows
`FUN_06023108` as a byte-wise row copier that advances the destination by a
runtime pitch; `FUN_06023144` dispatches to it for the observed call path. This
identifies a plausible retail copy routine but does not prove it generated the
frame-`7,716` writes, recover the source asset ownership, cover the full
131,072-byte bitmap, or establish renderer semantics. The independent bitmap
comparison remains `source_join=unbound` and `semantic_admission=blocked`.
The analyzer's rejection is reproducible with
`scripts/analyze_nexus_vdp2_sh2_write_join.py`; raw captures, the exploratory
report, and Ghidra output are retained in
`/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_nbg0_sh2_complete_20261027/`.
The frame-bounded capture below supplies the missing SH-2 bounds. It also
checks for a later but byte-equivalent VDP2 VRAM snapshot by requiring a
complete zero-drop VRAM write trace through the snapshot frame.

A frame-filtered repeat capture now records SH-2 writes only during VDP1
frame `7,716`. The Ymir receipt reports exact frame bounds `7,716..7,716`,
3,866 master rows, and zero dropped rows; the VDP2 trace and VRAM/register
snapshot identify the same frame. The analyzer confirms one contiguous ordered
match across all 3,866 writes, all 3,866 final byte values agree with the
selected-frame VRAM snapshot, and there are zero mismatches. The call chain is
`0x06023108|0x06023144|0x06040150`. This removes timing ambiguity in the
earlier unfiltered SH-2 trace. The raw capture is retained in
`/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_frame_aligned_20261027/`.

A repeat capture added four nested call targets to each SH-2 write row. Its
frame-7716 match has the single chain
`0x06023108|0x06023144|0x06040150`, identifying `FUN_06040150` as the active
outer caller. Read-only Ghidra xrefs show `FUN_06040150` is reached by a
computed call in `FUN_0601128e` at `0x0601153a`; the latter is a per-frame
runtime loop. This establishes the caller path seen during the capture, but
does not assign a title-menu semantic name or identify the copy source. The
repeat screenshot is pixel-identical to the prior Continue capture, and the
current verifier again matches all 1,441 TITLE.BIN sprite pixels. The extended
trace and xref output are retained in
`/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_callstack_20261027/`.

A matched cold-boot menu capture keeps the SH-2 trace filtered to frame
`7,716` while continuing to the complete native menu frame `8,047`. The
bounded VDP2 VRAM-write trace covers the frame window `7,000`–`8,049`, retains
`41,443` rows with zero drops, and records no VRAM writes after frame `7,716`.
The trace contains VRAM writes only, so it does not establish CRAM stability.
The final VRAM, CRAM, and register snapshots are from frame `8,047`; the
complete VRAM write trace therefore establishes that the observed memory bytes
remain unchanged through that snapshot. It does not independently bind the
PNG to frame `8,047`. The SH-2 frame receipt
contains `15,264` master rows with exact bounds `7,716..7,716`, zero drops,
and one contiguous ordered match for all `15,264` byte writes. All `14,784`
distinct written VRAM bytes agree with the later, unchanged snapshot. The
matching call chain is
`0x06023108|0x06023144|0x06040150`. The VDP1 receipt identifies menu frame
`8,047`, with `178` commands and zero dropped rows; the authentic screenshot
matches the five verified Japanese `TITLE.BIN` sprite roles at `1,441/1,441`
nontransparent pixels. The screenshot verifier conservatively reports timing
as unproven because its PNG does not carry an independent frame number. Raw
files, verifier output, trace analysis, and hashes are retained in
`/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_menu_sh2_bound_20261027/`.

This is authentic input-correlated source evidence for the Japanese menu
selection state. It does not establish complete `TITLE.BIN` decoding, mouse
hit regions, Firestaff input handling, or full-menu renderer admission. The
Japanese Continue foreground sprites have since been admitted and rendered as
described above.
The full external capture,
hashes, and reproduction command are in the
[Japanese Down-selection capture receipt](../../parity-evidence/verification/nexus_japanese_menu_down_selection_20261027/README.md).

A fresh repeat cold boot on the frame-tracing Ymir fork captured the Continue
screenshot and VDP1 receipt in one run. The retained image is pixel-identical
to the earlier screenshot, and the complete VDP1 receipt identifies frame
`8,047` with 178 commands and zero dropped rows. Its SH-2 trace is byte-for-byte
identical to the frame-7716 trace in the paired VDP2 analysis. The screenshot
was saved to an ephemeral `/dev/shm` path recorded in `run.log`, then retained
under the external evidence bundle. Because that retained copy is no longer at
the logged full path, `verify_nexus_title_sprite_screenshot.py --run-log`
rejects it; verification without `--run-log` matches all five authentic
Japanese sprites and reports `timing=unproven`. The log does not bind the
screenshot save event to frame 8,047, so exact screenshot-frame identity is
unproven. This repeat confirms the menu image and source-write sequence, but it
does not replace the paired VDP2 trace or admit a Firestaff renderer. The
capture and hashes are retained in
`/Volumes/Extern-disk/firestaff-evidence/ymir_nexus_menu_frame_windowed_sh2_20261027/`.

## Full Japanese title-menu capture replay (2026-10-27)

The retained frame-8047 Ymir run now reproduces the complete 320×224 display
from its captured VDP1 framebuffer, VDP2 VRAM, CRAM and registers. The C replay
matches every pixel in the same-run 640×448 screenshot (286,720 subpixels)
after 2× scaling. Its VDP1 trace contains 178 frame-8047 commands and reports
zero dropped rows. The VDP1 register receipt also names frame 8047. Five
Japanese `TITLE.BIN` menu-sprite roles account for 1,441 visible texels; the
remaining output is accounted for by captured VDP1 direct pixels, captured
VDP1 palette pixels and NBG0 overlays. The pixel counts and input digests are
recorded in
[`NEXUS_MENU_BPK_VDP1_SNAPSHOT_JOIN.md`](NEXUS_MENU_BPK_VDP1_SNAPSHOT_JOIN.md).

## Japanese New Game marker animation frame (2026-12-01)

A Ymir 0.4.2-dev `--debug` replay of the authenticated Japanese retail disc
captured the title menu with New Game selected at VDP1 frame 8390. The VDP1
trace and register receipts bind that frame, the retained screenshot, and the
full 178-command display list. `scripts/verify_nexus_title_sprite_screenshot.py`
now accepts this authentic animation frame alongside the previously retained
New Game marker frame. Both 24x24 markers join to `TITLE.BIN` offset `0x1746`
and the 32-byte palette at offset `0x1726`; all 192 nontransparent pixels at
each marker's screenshot position match. The three text draws join to offsets
`0x0446`, `0x0576`, and `0x07d6`, with 313, 293, and 463 matching pixels.
The paired run log reports `timing=same_capture_run`.

This verifies the captured New Game selection animation frame and its five
foreground sprites. It does not bind the screenshot save time to VDP1 frame
8390, identify the background's complete retail source, or admit the Nexus
renderer for production.

## Japanese Configuration selection rendering (2026-10-28)

A `--debug` Ymir replay loaded the authenticated Japanese retail title-menu
state in an isolated TRV2 profile and captured the main menu with Configuration
selected. The same-run VDP1 receipt records 168 traced commands and zero
dropped rows. Its next command cursor is 168, so the following VDP1 display
list begins at `168 * 32 = 0x1500`. Five menu sprite records at `0x1560` through
`0x15e0` join byte-for-byte to the Japanese retail `TITLE.BIN`:

| Role | `TITLE.BIN` offset | Position | Screenshot texels |
| --- | ---: | ---: | ---: |
| New Game, inactive | `0x0316` | `(129,153)` | 313/313 |
| Continue, inactive | `0x0576` | `(128,165)` | 293/293 |
| Configuration marker, left | `0x1746` | `(85,168)` | 192/192 |
| Configuration marker, right, flipped | `0x1746` | `(211,168)` | 192/192 |
| Configuration, selected | `0x09a6` | `(109,177)` | 463/463 |

The two marker palettes match the retail palette at `TITLE.BIN` offset
`0x1726`. Text CRAM palette bytes match the identical retail palette copies
at `0x02f6`, `0x0426`, `0x0556`, `0x0686`, `0x07b6`, `0x0986`, and `0x1f06`.
The verifier
`scripts/verify_nexus_japanese_configuration_capture.py` checks command bytes,
source spans, palettes, sprite priority, blend ratio, placement, horizontal
flip, and all 1,453 nontransparent pixels against the retained 640×448 image.
An isolated C probe ran Firestaff's production renderer against the authentic
Japanese `TITLE.BIN`; all 1,453 emitted sprite pixels match the Ymir screenshot.

Firestaff renders the five Japanese Configuration-selected foreground sprites
and accepts mouse clicks in the source-bound native row rectangle
`(109,177,104,8)`. The screenshot, complete VDP1/VDP2 dumps, logs, and hashes
are retained under
`/Volumes/Extern-disk/firestaff-evidence/nexus/nexus_jp_config_selection_preaccept_20261028/`.
The English Configuration capture and production-renderer check are documented
below. The shared title background, full-screen composition, menu destination
execution, Continue/save loading, and gameplay viewport/HUD parity remain open.

## English Configuration selection rendering (2026-10-28)

A Ymir 0.4.2-dev `--debug` replay used the authentic English retail Saturn disc,
USA 1.01a IPL, and a copied diagnostic profile. The loaded Ymir state opens the
native title menu with Continue selected. One Control Pad 1 Up pulse at capture
frame 30 selects Configuration. This is a menu-state replay, not cold-boot
evidence. The paired screenshot SHA-256 is
`725fdfb6ef795606ffeebb34d734dccfc9e813aff9c23a4628149ce61dc76304`.

The same-run trace ends at VDP1 frame 59 and contains 178 commands with zero
dropped rows. Five commands join to the hash-verified English retail
`TITLE.BIN` (SHA-256
`a634e8daf2a581df154b454919ee2ed44e937371668219d7cdf6d0983a613e44`):

| Role | `TITLE.BIN` offset | Position | Visible texels | Screenshot check |
| --- | ---: | ---: | ---: | ---: |
| New Game, inactive | `0x0316` | `(129,153)` | 313 | 313/313 |
| Continue, inactive | `0x0576` | `(128,165)` | 293 | 293/293 |
| Configuration marker, left | `0x1dd6` | `(85,168)` | 195 | Background-dependent |
| Configuration marker, right, flipped | `0x1dd6` | `(211,168)` | 195 | Background-dependent |
| Configuration, selected | `0x09a6` | `(109,177)` | 463 | 463/463 |

The marker palettes match the retail palette at `TITLE.BIN` offset `0x1db6`.
The text palettes match the seven identical retail copies at `0x02f6`,
`0x0426`, `0x0556`, `0x0686`, `0x07b6`, `0x0986`, and `0x1f06`. The marker
source, palette, position, horizontal flip, VDP2 priority and 31/32 color
calculation are verified. The screenshot's marker RGB also includes the
underlying NBG0 image, whose full source and composition remain unbound.

`scripts/verify_nexus_english_configuration_capture.py` checks the complete
VDP1 frame trace, exact source spans, CRAM palettes, registers and all 1,069
visible text pixels. A separate C probe compiled Firestaff's production
renderer against authentic English `TITLE.BIN`; its 320x224 framebuffer index
map matches all 1,459 source-visible sprite texels from the Ymir commands with
zero differing pixels. English Configuration row selection and foreground
rendering are now enabled. The complete screenshot, dumps, log, reproduction
command and hashes are retained under
`/Volumes/Extern-disk/firestaff-evidence/nexus/nexus_english_config_menu_20261028/`.

These capture-backed renderer checks do not establish the NBG0 title
background, full-screen composition, or gameplay viewport/HUD parity. The
following section records the later M11 New Game loader receipt; reaching that
receipt still does not pass the presentation gate. Continue/save loading also
remains open.

## Retail New Game input reaches the authenticated level loader (2026-10-28)

The authenticated retail menu reducer returns
`NEXUS_V1_RETAIL_TITLE_MENU_RESULT_START_NEW_GAME` when Accept is pressed on
New Game. M11 now sends that result to the retail start path for both
keyboard/controller Accept and the retail mouse row. The path authenticates
the supplied `DM.BIN`, parses its level-1 record, loads the selected
hash-verified `LEV01.DGN`, validates the retail start cell, and asks the
existing source-gated runtime handoff to prepare the viewport and HUD.

The older Firestaff startup-action path is not used as a substitute: its
`NEXUS_V1_STARTUP_ACTION_NEW_GAME` execution opens Firestaff's champion-select
mode. The retail path retains the parser's authenticated level-start receipt
and does not open champion selection. If downstream DGN, viewport, or HUD
receipts still block presentation, M11 restores the observed title menu and
reports the source-backed blocker; a repeated New Game action can retry the
handoff without reloading or inventing a start pose. The parser and launcher
probes pass with authentic media. The M11 retail-menu regression also starts
the launcher from the real extracted corpus, accepts New Game once through
keyboard input and once through the mouse row, and verifies the committed
level-1 receipt and `(29,47,North)` engine pose in both cases. Both paths pass
locally with the authentic retail corpus. There is still no Ymir capture of
the M11 handoff, and this test establishes the loader route rather than a
playable viewport or complete gameplay parity.

## Retail Up input changes the first viewport (2026-10-28)

Ymir 0.4.2-dev was replayed on TRV2 from the authenticated Japanese retail
New Game menu state, with no retail save loaded. Two runs loaded the same
state, accepted New Game for two frames, and advanced 1,800 capture frames to
VDP1 frame 1,605. The control run had no further input. The paired run asserted
Control Pad 1 Up for one frame at capture frame 1,500.

The control screenshot is byte-identical to the earlier A-only viewport
capture (`8ede95f1fd777eda69ebcfc91d0268194e501f145306eb1fc2971ed0113a2274`).
The Up screenshot differs (`f1dd18e6aec0560c5144739d17adfdde4c5d67dc9796db0890b9ceac57dc8657`).
Both selected-frame VDP1 traces contain 151 ordered commands with zero drops;
106 command records have changed words after Up, mainly vertex coordinates.
The VDP1 framebuffer differs at 136,598 bytes, and WRAM-HI differs at 956
bytes. This confirms that the retail game reacts to Up after New Game. It does
not establish a stable room, exact party coordinates, HUD behavior, or a
Firestaff gameplay route.

The DGN join matches 78 of 138 textured draws, with 55 face-owner matches;
semantic admission remains blocked. The complete trace also contains
pre-frame records after an earlier END command, so whole-file trace auditing
rejects it; the selected frame's extracted command chain passes. Full logs,
screenshots, memory dumps, frame audits, and the reproduction command are
retained at
`/Volumes/Extern-disk/firestaff-evidence/nexus/nexus_new_game_capture_20261028/`.

Follow-up timing probes show that Up at capture frame 100 is too early: at
frame 120 the screenshot is still in the transition and is pixel-identical to
the control; only three WRAM-HI bytes differ. Up at frame 400 also leaves the
frame-600 screenshot identical to control. Up at frame 1,000 produces the
same final screenshot as the frame-1,500 Up run. These probes bound the
observed response to after frame 400 and by frame 1,000, but do not identify
the exact transition frame. The paired captures are retained in the
`paired-up-120/`, `paired-up-400-600/`, and `paired-up-1000-1800/`
subdirectories. The frame-120 SH-2 trace dropped records and is not used.

A separate complete ten-frame high-WRAM SH-2 trace contains 174,354 writes
with no drops, but its final screenshot still shows the title menu. Ghidra
maps its frequent writers to buffer clearing, entity-grid/list setup, fixed-
point transforms, and polygon emission. In the later 1,800-frame dumps, four
active type-`0x0f` rows in the 20-entry entity pool have object tile
coordinates `(9,24)`, `(7,26)`, `(38,25)`, and `(36,27)`; these remain
unchanged between control and Up. No source evidence binds those rows to the
controlled player or identifies a New Game writer for player position and
facing. The captured transition therefore still does not provide a safe
Firestaff start pose. The complete short trace and the timing-probe notes are
retained in `startup-sh2-trace-10frames/` and the paired subdirectories above.

## New Game loads the retail per-level start record (2026-10-28)

A follow-up Ymir `--debug` replay traced SH-2 reads and writes in
`[0x06064000,0x06065000)` for 1,800 frames. The accepted run loaded the same
New Game-selected state, held A for two frames at capture frame 0, and held Up
for one frame at frame 1,000. Its complete trace recorded 61,982 reads and
5,850 writes with zero dropped rows. A no-input replay of the same state and
duration recorded 40,295 reads and 3,007 writes, also with zero drops.

Only the accepted run recorded the one-time parser writes to the structure at
`0x06064544`: words `1`, `0x8000`, `29`, and `47` at offsets `+0`, `+2`, `+4`,
and `+6`, followed by zeroed dwords at `+0x0c` and `+0x10`. Ghidra on the
hash-verified `DM.BIN` maps those stores to `FUN_0602022c`; the function copies
the fields from an input record. `FUN_06020fee` later reads offsets `+4` and
`+6` and passes them, along with other fields, to an indirect initializer. Its
caller chain reaches `FUN_060110ac` from `FUN_06010f44`. These trace and
decompilation receipts bind the values to the accepted New Game execution and
the generic level-loader path.

Follow-up static analysis found the source table at `DM.BIN+0x39550`
(`0x06049550` at the analyzed load base). It contains 16 eight-byte entries.
`FUN_06011984` checks the selected entry's word at `+2`, then copies its level,
coordinates and angle into the loader structure; it is called from
`FUN_0601128e`. The level-1 bytes are `00 01 00 01 1d 2f 80 00`, yielding
level 1, enabled flag 1, `(29,47)`, and angle word `0x8000`. This agrees with
the accepted New Game trace through `FUN_0602022c`. The `(29,47)` LEV01 cell
is passable in the hash-verified retail DGN, confirming a source-authored
level-1 loader coordinate. A separate `FUN_060110ac` branch writes `(32,39)`
for a zero argument; those stores did not appear in the accepted New Game
trace and are not substituted for the selected table entry.

Enabled table entries use angle words `0x0000`, `0x4000`, `0x8000`, and
`0xc000`, consistent with quarter-turns in a 16-bit angle field.
`FUN_0601f584` stores the value in an object field. Static analysis alone does
not name its axis. Paired retail input captures now map `0x8000` to North and
`0x4000` to East. At this stage the `0x0000` and `0xc000` rows
were unmapped. The later [vector analysis](nexus_sh2_trig.md) establishes
South and West from the retail arithmetic.
Raw Ymir traces and Ghidra exports are retained externally in
`nexus_new_game_capture_20261028/config-struct-sh2-trace-1800/` with the
no-input control beside it.

## Paired left/right input from the New Game scene (2026-10-28)

Two isolated Ymir `--debug --fast-forward` replays loaded the same retained
New Game savestate and scheduled the same A press at frame 0. One pressed left
for one frame at frame 1,500; the other pressed right for one frame at the same
point. Both captured frame 1,800. The screenshots differ at 216,860 pixels,
WRAM-HI at 3,011 bytes, VDP1 framebuffer at 209,996 bytes, and VDP1 VRAM at
3,808 bytes; WRAM-LO and VDP2 VRAM are byte-identical. The generic loader
record at `0x06064544..0x0606456f` is identical and retains level 1, angle
`0x8000`, and `(29,47)`. The angle word at WRAM-HI offsets `0x746d0`,
`0x792be`, and `0x9705e` is `0x8000` in the no-turn baseline, `0x8064` after
left, and `0x7f9c` after right. The companion word at `0x746ca` changes to
`+100` and `-100`. The frame-10 SH-2 trace records PC `0x06010cfa`
initializing `0x060792be` to `0x8000` in `FUN_06010cf4`, with object base
`0x060792b0`. An Up/control pair changes the big-endian 32-bit field at object
offset `+8` (`0x060792b8`) from `0x003b6000` to `0x003b5c00` while the angle remains
`0x8000`; the `+0` position field remains `0x0024e000`. These are 16.16
coordinates: the retail table cell center `(29,47)` maps exactly to
`((29+0.5)*1.25, (47+0.5)*1.25) = (0x0024e000, 0x003b6000)`. The Up
input moves only Y by `-0x400`, with angle unchanged. In this captured level-1
start, Up therefore moves toward decreasing DGN Y, which is Firestaff North;
the retail heading `0x8000` maps to North. The one-frame left/right angle
changes (`+100`/`-100`) are consistent with that mapping. A later paired
Continue capture separately maps `0x4000` to East by observing an Up-driven
cell change from `(20,26)` to `(21,26)` with an unchanged no-up control. The
other two headings are now derived from the retail vector producer.
Their direct movement captures and the complete gameplay ownership path
remain open.

The launcher now parses the selected eight-byte record from hash-verified
`DM.BIN` and admits only this calibrated level-1 heading to a New Game start.
It loads the hash-verified `LEV01.DGN`, checks `(29,47)` against the loaded
cell geometry, and creates the dungeon-start receipt before producing the
runtime handoff. The New Game table uses heading `0x8000`, which resolves to
North. The independently calibrated `0x4000` heading resolves to East, but
the BKR Continue flow is not wired to this start parser. The source vector
also maps `0x0000` to South and `0xc000` to West. Noncardinal headings
remain rejected. The viewport, material, and HUD
routes retain their independent evidence gates; this loader change does not
establish complete playability. The `firestaff` target compiled successfully
on TRV2. The real-data
`nexus_v1_launch_smoke_probe` passed 22/22 checks, including this launcher
start receipt. It does not exercise the interactive M11 route or provide a
Ymir capture of that handoff.

A read-only pass through the existing DGN parser on authentic LEV01 shows an
open chamber at `(29,47)` and a single square-type-8 passage at `(29,48)`,
bounded by walls at `(28,48)` and `(30,48)`. The frame-1800 scene shows a
narrow opening ahead, visually consistent with facing toward the single
passage. A 164-frame left hold instead ends at angle `0x293d` and a close wall
view, not at the simple expected quarter-turn value; an immediate frame-1665
capture reproduces that result. The long-hold comparison remains confounded and
is not used to establish the heading mapping; the paired one-frame input plus exact fixed-point start
coordinates provide the level-1 direction evidence. Screenshots,
complete memory dumps, reproduction details, and artifact hashes are retained
in external evidence at
`nexus_start_heading_turn_20261028/`.

This is a full captured-frame composition check, not a renderer admission. The
replay consumes Ymir display and VDP snapshots, not a Firestaff runtime upload
from retail assets. The screenshot has no embedded frame number, so exact
acquisition-frame identity remains unproven. The Japanese SH-2 read receipt
observes a full 31,616-address source pass at frame 6,893 but records no values
and dropped 860,856 unrelated master rows; the NBG0 storage join remains
  partial. Full runtime menu composition, keyboard behavior beyond verified
  selection, Configuration page controls, save loading, and playable-level/HUD
  parity remain open. New Game, Continue, and Configuration foregrounds and
  mouse rows are source-bound for both authenticated regions as described above.

## English Configuration page foreground (2026-10-28)

An isolated Ymir 0.4.2-dev `--debug` run used the authenticated English retail
disc and USA 1.01a IPL. A copied diagnostic profile entered the native
Configuration page, saved deterministic state slots, and replayed each input
from the same menu state. The retail `TITLE.BIN` SHA-256 is
`a634e8daf2a581df154b454919ee2ed44e937371668219d7cdf6d0983a613e44`.
The reproduction captures and raw data are retained in
`/Volumes/Extern-disk/firestaff-evidence/nexus/nexus-english-configuration-page-evidence-20261028/`.

The page defaults are Music ON, Sound STEREO, Game Level NORMAL, and Monster
Gauge ON, with Music focused. Up/down changes the focused row; A/Right changes
the selected value; A on Exit and B return to the title menu. The captured
Ymir foreground has 189 VDP1 commands and zero dropped rows. Its text, values,
and animated focus markers join to authentic `TITLE.BIN`; the production C
renderer probe reproduces the complete 320x224 RGBA foreground over black
for seven captured states. Run
`python3 scripts/verify_nexus_english_configuration_page.py <evidence-dir> <TITLE.BIN>`
to repeat the byte-level checks.

M11 initializes these reducer defaults when it initializes the game view. While
Configuration is active, the renderer leaves the back-screen clear instead of
reusing the five-plane title image. The authentic capture shows a different
scene behind this page, and its DGN/VDP2 background composition is still
unbound.

M11 forwards music changes from both keyboard and pointer input to the Nexus
sound engine's music setting. This updates the engine flag. Saturn CD audio
still requires the verified decoder handoff before host playback is available.

Firestaff's English- and Japanese-region reducer and renderer draw that
authentic page foreground, animate its source-bound focus marker, route
keyboard and mouse selection, and return to the title menu on Exit/B. The
Japanese configuration foreground uses the hash-verified Japanese retail
`TITLE.BIN`; all 71 retained text, palette, and marker spans used by the page
are byte-identical to their English-file counterparts. Its 14 visible text
sprites match all 12,518 pixels in the authentic Japanese Ymir screenshot. Run
`python3 scripts/verify_nexus_japanese_configuration_page.py <japanese-TITLE.BIN>
<configuration.png> --english-title <english-TITLE.BIN>` to repeat the
production-renderer, screenshot, and 71-span comparison checks.
The captured Japanese page is only the initial state; it does not establish
Japanese input interaction captures, marker-animation pixels, the 3D/DGN page
background, setting persistence across cold boot, audio switching, difficulty
effects, HUD effects, or full startup composition. New Game/Continue destination
execution also remains open. Evidence uses authentic retail data; no synthetic
game assets are used.

## English Configuration scene texture-source receipt (2026-10-28)

A source scan of the authentic English Ymir page capture at frame 119 examined
148 textured VDP1 draws. Exact DGN Structure2 image spans bind 121 informative
draws; 11 other draws are transparent all-zero textures. The broader join
matches 137 informative spans across all hash-admitted retail resources, and
113 image spans also occur byte-for-byte in `LEV00.DGN`. Sixteen informative
draws have no exact DGN Structure2 match. This advances texture-source
identification for the scene visible behind the Configuration UI.

Repeated image bytes across the level files leave some joins ambiguous. The
receipt does not yet bind the active level instance, map-cell and face ownership,
CLUT, palette, geometry placement, camera, complete composition, or Firestaff
output. It does not admit a guessed DGN scene as a runtime background. See the
[source-join receipt](../../parity-evidence/verification/nexus_english_configuration_scene_dgn_join_20261028/README.md)
and its retained external capture bundle.

A second pass joins the Ymir command chain's indexed source bytes and CLUTs, as
well as direct-color pixels, against authentic DGN Structure2 materials. Of
132 textured draws, 11 are transparent all-zero textures; all remaining 121
informative draws match (113 indexed image/CLUT pairs and 8 direct-color
spans). Of those matched draws, 105 have one or more Structure3 face-owner
rows, while 16 have none. Because material bytes are reused across levels and
face rows, these are candidate owners rather than active-instance assignments.
See the expanded [source-join receipt](../../parity-evidence/verification/nexus_english_configuration_scene_dgn_join_20261028/README.md).

## English Configuration floor-map numeric-pattern correlation (2026-10-31)

A hash-gated analyzer compares the 16 unowned indexed floor quads in the
complete English frame-119 Ymir trace with their authentic `LEV00.DGN`
Structure1B values. Their four command-space Y bands carry the
sequences `2,2,2`, `2,1,2`, `2,3,1,3,2`, and `1,1,1,5,4`. The exact same
sequences occur together at one unique location in the retail 64×64 map:
rows 26–29, spanning x=30–34. Each quad's Structure2 bytes and CLUT also match
the retail file, and none of these five selectors has a raw Structure3 face
owner.

This establishes a unique numeric-pattern correlation only. No explicit
mapping between the Structure2 image IDs and Structure1B values has been
established, so it does not prove that the candidate map cells supplied these
draws. It also does not identify the active cell-selection routine,
selected-cell projection, camera transform, culling, display origin, VDP2
composition, or Firestaff output. Reproduce the correlation
with `scripts/analyze_nexus_vdp1_structure1b_floor_map_join.py`; the
[frame-119 floor-map receipt](../../parity-evidence/verification/nexus_english_configuration_floor_map_join_20261031/README.md)
records the input hashes and output boundaries. Semantic admission remains
blocked.

The Japanese menu capture at VDP1 frame 8050 repeats all four Y bands and
the same 16 material IDs. The analyzer authenticates its 178-command list
and finds the same unique numeric map occurrence at x=30–34, y=26–29.
The [capture archive](/Volumes/Extern-disk/firestaff-evidence/nexus/ymir-menu-fixed-20261219.tar.gz)
contains the dump. Its DGN join reports 121 informative textured draws,
105 with candidate Structure3 owners. The remaining 16 match Structure2
images and CLUTs. The numeric correlation still leaves active cell selection
and projection unproven.

An independent Ymir run captured the SH-2 data read at `0608f0c2` for
frame 8050. The complete trace has 183 master and 141 slave reads with
zero dropped rows. All 324 read addresses agree with the captured registers,
and their first vertex indices agree with high work RAM. Of these, 59
point into the generated grid and 265 into retail Structure3 face rows.
The first ten bytes of every retail row match LEV00 at a uniquely determined
RAM-to-file offset of `0xaf564`. The final selector word is excluded from
that comparison because it is relocated.

The [read capture archive](/Volumes/Extern-disk/firestaff-evidence/nexus/ymir-menu-face-order-20261219.tar.gz)
has SHA-256 `05de912075a9587c8cc37b8ed4c9f691e41da72da0e5f4653ec08727162c4937`.
Extract it and run

```sh
python3 -B scripts/analyze_nexus_menu_sh2_face_reads.py \
  <extracted-dumps> <retail-data>/LEV00.DGN
```

Ymir writes the master and slave traces separately. The capture does not
establish a total order across CPUs or distinguish instances sharing a mesh.
The run used `--debug --capture-screenshot` with
`--trace-sh2-reads-pc 0x0608f0c2 --trace-sh2-read-registers
--trace-sh2-reads-frame-range 8050:8051` and the menu input schedule.

The separate `nexus_menu_scene_packets_real` test projects the scene from
the authenticated frame-8050 RAM and retail data. All 132 distorted sprites
match texture source, size, corners, control, draw mode and colour. Their
eight-byte Gouraud table entries also match when read from captured VRAM.
The source and captured table addresses differ by 0x1870 in this capture.
The earlier single-pass queue matched 124 of 132 in order, with 32 inverted
pairs inside buckets. The source now submits the first half of each mesh
before the second half, retaining that order within each bucket.
The frame-8037 SH-2 staging trace verifies the split and bucket assignment.
All 132 packets match in order at frame 8037. The frame-8050 test retains
its earlier ordering floor until that capture is available for verification.
Other command types and final composition remain open.

Set `FIRESTAFF_NEXUS_MENU_CAPTURE_DIR` to the extracted dumps and
`FIRESTAFF_NEXUS_MENU_RETAIL_DIR` to the directory containing `LEV00.DGN`
and `DM.BIN` when running the CTest. The test verifies input hashes and
skips when these paths are not configured.

With the retained high work RAM, all 121 generated face selectors match a
unique 11×11 window at x=27, z=26. The 16 candidate cells also match the
captured texture descriptors, and their inferred colour base agrees with
the live palette pointer. Establishing which projected face produced each
draw still requires a geometry and culling comparison.

```sh
python3 -B scripts/analyze_nexus_vdp1_structure1b_floor_map_join.py \
  <extracted-dumps> --data-dir <retail-data> --frame 8050 \
  --work-ram <extracted-dumps>/wram-hi.bin
```

## Japanese Configuration scene trace prefix (2026-10-28)

An authentic Japanese retail capture at frame 599 shows the Configuration page
over its dungeon scene. Its complete Ymir trace file contains 168 executed
commands and no dropped rows, but the observed frame prefix ends before VDP1
END. A new analyzer mode validates the trace receipt and captured command
cursor without treating that prefix as a completed display list.

Of the 132 textured draws in the observed prefix, 11 use transparent
all-zero textures and contain no visible texels. The other 121 draws join
exact image/CLUT or direct-colour spans to the 16 canonical retail DGN files;
105 matches have at least one candidate Structure3 face owner, while 16 have
none. Those 16 are early distorted-sprite quads using five 48x48 materials
from `LEV00.DGN`; their vertices form a receding tiled plane in the lower
scene, consistent with a floor or menu backdrop. The active level/map selector
and geometry owner remain unproven. Camera transform, culling, display origin,
VDP2 composition and other settings states also remain unproven, so renderer
admission stays blocked. See the [trace-prefix receipt](../../parity-evidence/verification/nexus_japanese_configuration_dgn_trace_prefix_20261028/README.md)
and the authentic Japanese retail capture retained in operator-managed
external evidence storage.

## Continue reaches gameplay with the retained authentic BKR (2026-10-28)

### Save-slot comment and difficulty label

Earlier visual readings of the retained Load-panel captures transcribed the
minute field as `0:16`. Enlarged inspection of the authentic 2025 and 2028
captures shows `B01  0:06 NORMAL`. The 2025 screenshot SHA-256 is
`5e20c31980926e599343b25dbdc1bc75b945ee382e9c313439996fc08b633444`; the
2028 screenshot SHA-256 is
`2b86fe32898e79009ac2cc5cf33f961e0ebcd61489c9f93a9717f9e0c13ea8fb`. A
2026-10-29 Ymir replay and SH-2 trace independently confirm the same row: the
retail slot callback copies the BKR
comment `B01  0:06N`, strips its final `N`, appends ` NORMAL`, and sends that
string through the glyph converter and text draw routine. The callback writes
the original comment bytes at stack address `0x060ffedc`; the authentic BKR
file and internal BUP image both contain those exact bytes. Thus the BKR
comment supplies the row prefix and difficulty. Details, trace hashes, and the
retained replay state are in the external evidence folder's
`nexus_load_slot_detail_trace_20261029/` directory.

The two- and four-champion real-media cold boots independently establish
retail Continue-to-gameplay in Ymir; their earlier `0:16` text transcriptions
were visual misreads, not evidence of different save times or BKR mutation.
These captures still do not identify the remaining payload fields or connect
Firestaff's BKR parser to live backup RAM.

Ymir `0.4.2-dev` was run on TRV2 with the hash-verified Japanese retail disc,
Japanese IPL and an isolated profile. The profile's internal backup RAM was a
byte-for-byte copy of
`nexus-four-champion-retail-written-20260926.bkr` from the authentic Nexus data
corpus (SHA-256
`87d041baecca76a629b18b34e13b47adca1d5995a69bcac769aaca54c8f34035`). No
emulator save state or game save was loaded during the cold boot. After the
retail title menu appeared, Down and A opened Continue's Load screen, which
listed the internal-memory entry `B01  0:06 NORMAL`. A second A accepted that
entry. The next capture shows a dungeon view with four champion HUD panels.
The BKR source and isolated profile copy retained the same SHA-256 after the
load.

From the accepted-save emulator state, equal 300-frame replays were captured
with no input and with Control Pad Up held for 60 frames. The two 640x448
images differ at 239,180 pixels. This confirms that the loaded retail view
responds visibly to the scheduled input; it does not identify the complete
movement mapping or prove Firestaff input parity.

A repeated Load-screen capture at VDP1 frame 559 has 17 command rows and zero
dropped rows. All three textured VDP1 source starts fall in exact-resident
Japanese `MENU.BPK` PRS3 surfaces: entries 90, 96, and 97, each 16x16. This
binds those image bytes to the Load-screen display list, but not their CLUT
palette, visible role, save-row text, or complete panel composition. A bounded
SH-2 read trace started from the saved title-menu state recorded zero BUP
reads; the save list had already been discovered before that state was saved.

A same-run coldboot trace on TRV2 now covers frames 0–11,999 with the authentic
BKR installed. It records 10,849 one-byte reads in bus range
`0x180000..0x200000`, 1,328 distinct addresses, and zero dropped rows. The
trace's most frequent PCs are `0x06003d68` and `0x0600289c` (2,550 reads each),
`0x060034b0` (2,040), and `0x060028f2`/`0x06002900` (1,770 each). Same-run
WRAM-HI disassembly and `pcrecomp` Ghidra decompilation identify the hot
`0x060034b0` and `0x06003d68` sites as backup-directory name matching and
allocation-bitmap counting. Other hot readers inside `FUN_06002672` also walk
configured records and apply the allocation bitmap, but their exact startup
role is unresolved. PCs `0x06002a12` and `0x06002a2a` compare against the
literal `BackUpRam Format` signature. These findings establish format probing
and directory/space metadata handling, not save-payload parsing. The trace
records no read values and identifies no Nexus payload field. See the
[BUP and directory decompilation receipts](nexus_sh2_startup_decompilation.md#bup-directory-scan-routines-2026-10-29)
and the external evidence folder's
`coldboot-readtrace-boot12000/pcrecomp-ghidra-analysis-20261029/` directory.

A second coldboot run captured SH-2 writes only in WRAM-HI code window
`0x06002800..0x06004000`, alongside the same BUP-read window. The write
receipt is complete: 9,761 rows, zero dropped rows on either CPU, spanning
frames 209–6,096. Every retained write is from the master SH-2. The dominant
writer PCs are low addresses `0x000002b0` (1,536 rows), `0x00001fe4` and
`0x00001ffe` (1,644 each), and `0x00002364` (2,844); these are in the
firmware/vector region of the same-run WRAM-HI snapshot, before the captured
game routines. They account for initial writes over the selected range and
must not be mistaken for writes by the BUP enumeration routines. Runtime game
PCs in the selected window contribute only a small tail, including
`0x06002f54` (48 rows) and four rows each at `0x06002fd6`, `0x06003056`, and
`0x0600306a`. This trace does not establish the code-copy source or identify
save-payload fields. The per-write values, receipt, same-run memory image and
log are preserved in the external evidence folder's
`coldboot-targeted-write-trace-20261029/` directory.

A later checkpoint at boot frame 14,900 shows the Japanese title logo. A
replay from that checkpoint with Start, Down and A reaches the authentic Load
screen row `B01  0:06 NORMAL`, but records zero new BUP-window reads. This
narrowly places this boot trace's BUP read activity earlier in startup than
the checkpoint. A separate cold-boot Continue trace binds the accepted payload
read to `DMNEXUS__01`, its WRAM-L destination, and checksum gate; it does not
identify payload fields or the later game-state consumer. See the
[Continue payload transfer receipt](nexus_sh2_startup_decompilation.md#continue-payload-transfer-2026-10-29).
Full trace, disassembly and checkpoint receipts are recorded in the external
evidence folder's `coldboot-readtrace-boot12000/` and
`coldboot-title-checkpoint/` subdirectories.

A same-run coldboot trace on TRV2 now covers frames 0–11,999 with the authentic
BKR installed. It records 10,849 one-byte reads in bus range
`0x180000..0x200000`, 1,328 distinct addresses, and zero dropped rows. The
trace's most frequent PCs are `0x06003d68` and `0x0600289c` (2,550 reads each),
`0x060034b0` (2,040), and `0x060028f2`/`0x06002900` (1,770 each). The
decompiled `0x060034b0` and `0x06003d68` sites process backup-directory names
and allocation metadata; the other hot sites in `FUN_06002672` walk records
and apply an allocation bitmap. The exact role of those other sites remains
unresolved. The trace records no read values and does not identify any Nexus
save-payload field; see the [decompilation receipts](nexus_sh2_startup_decompilation.md#bup-directory-scan-routines-2026-10-29).

A second coldboot run captured SH-2 writes only to WRAM-HI window
`0x06002800..0x06004000`, alongside the same BUP-read window. The write
receipt is complete: 9,761 rows, zero dropped rows on either CPU, spanning
frames 209–6,096. Every retained write is from the master SH-2. The dominant
writer PCs are low addresses `0x000002b0` (1,536 rows), `0x00001fe4` and
`0x00001ffe` (1,644 each), and `0x00002364` (2,844); these are in the
same-run Japanese Saturn BIOS image (SHA-256
`dcfef4b99605f872b6c3b6d05c045385cdea3d1b702906a0ed930df7bcb7deac`), not
WRAM-HI. BIOS disassembly identifies `0x000002b0` as a longword store,
`0x00001fe4` and `0x00001ffe` as byte stores in a helper path, and
`0x00002364` as a byte-copy loop (`mov.b @r0+,r1; mov.b r1,@r7`) writing to
the destination pointer in `r7`. The trace shows these BIOS PCs writing into
the selected WRAM-HI window, but does not by itself identify the call site's
purpose or prove that copied bytes are BKR payload. Runtime game PCs in the
selected window contribute a small tail, including `0x06002f54` (48 rows) and
four rows each at `0x06002fd6`, `0x06003056`, and `0x0600306a`. Save-payload
fields remain unidentified. The per-write values, receipt, same-run memory
image and log are preserved in the external evidence folder's
`coldboot-targeted-write-trace-20261029/` directory.

A later checkpoint at boot frame 14,900 shows the Japanese title logo. A
replay from that checkpoint with Start, Down and A reaches the authentic Load
screen row `B01  0:06 NORMAL`, but records zero new BUP-window reads. This
narrowly places this trace's BUP read activity earlier in startup than the
checkpoint. A separate cold-boot Continue trace binds the accepted payload
read to `DMNEXUS__01`, its WRAM-L destination, and checksum gate; it does not
identify payload fields or the later game-state consumer. See the
[Continue payload transfer receipt](nexus_sh2_startup_decompilation.md#continue-payload-transfer-2026-10-29).
Full trace, disassembly and checkpoint receipts are recorded in the external
evidence folder's `coldboot-readtrace-boot12000/` and
`coldboot-title-checkpoint/` subdirectories.

The accepted-save capture's VDP1 snapshot is frame 2,173 with 83 commands. Its
complete command trace contains 175,042 rows with zero dropped rows. The
capture commands, logs, screenshots, memory/VDP dumps, hashes and scope limits
are recorded at
`/Volumes/Extern-disk/firestaff-evidence/nexus/nexus_authentic_bkr_continue_20261028/README.md`;
the Load-screen source-start receipt is in `load-screen-menu-bpk-source-join.md`
within that evidence folder.

For the same-frame Load-screen VDP2 snapshot (frame 559), a bounded exact-byte
scan checked 410 verified retail bitmap candidates from `MENU.BPK`,
`FONT256.S2D`, `TITLE.BIN`/`TITLE.CG`, and `STABG.BIN` against the active NBG0
bitmap span. It found no exact source span. A separate scan parsed 1,266
Structure2 palettes from all 16 authenticated DGN levels and found no exact raw
or word-swapped match in captured CRAM; the `MENU.BPK` palette also had no
exact match. This leaves the retail source owners for NBG0's producer and
palette unresolved. The broader
partial-byte scan exceeded its 10-minute limit, so no negative conclusion is
drawn from partial matches. The bounded-scan results are recorded in the
external evidence folder's `load-screen-menu-bpk-source-join.md`.

The bundle contains no BKR payload. This establishes the retail game's
Continue-to-gameplay behavior in Ymir with the retained corpus save; it does
not establish that Firestaff loads the BKR, executes Continue, or renders the
captured viewport and HUD. Those production routes remain gated on their own
source-bound parsing, composition and input evidence.

### Two-champion BKR cold boot (2026-10-29)

A separate Ymir `0.4.2-dev` run on TRV2 started from BIOS power-on with the
authentic Japanese retail CUE and IPL. Before launch, the isolated profile's
internal backup RAM was replaced with the authentic two-champion,
retail-written 32 KiB image from `.firestaff/data/nexus`. The retail flow
advanced through BIOS date/time and the opening sequence, opened the native
title menu, selected Continue, and reached the native Load panel. The panel
displayed `B01  0:06 NORMAL`. The source image and profile's `state/bup-int.bin`
both retained SHA-256
`3d60856119df55ffa4937d13b5dc7487157c7c6b131a999a2e61683316679634` after the
run. A second cold boot accepted the selected row and entered a dungeon view
with two champion HUD panels; its 640×448 screenshot SHA-256 is
`5597829327a0a95a60393658289c742a18a5a6beaa7a846fa94728996000d9d5`.

This is a real-media cold-boot observation of the retail save-list row. It
does not prove the BKR payload schema, which payload bytes the retail game
consumes, or Firestaff's Continue/loading behavior. An earlier comparison that
changed the profile BKR and then loaded a title savestate was invalid for
comparing BKR content: the savestate restored emulated state, and its two
screenshots were byte-identical. Those captures are retained separately as a
method check and are not used as BKR evidence. Full command, hashes, log and
screenshot are in the external evidence folder's
`coldboot-two-champion-20261029/` directory.

### Load-panel VDP2 longword writer join (2026-10-29)

A replay from the authentic BIOS title-logo checkpoint reached the retail Load
panel with the real `B01  0:06 NORMAL` row. At VDP1 frame 659, the complete Ymir
VDP2 trace contains 352 VRAM halfword events. The same-frame SH-2 trace contains
176 32-bit stores at PC `0x06023640`; expanding each big-endian longword into
its upper and lower halfwords reproduces all 352 VDP2 events in exact order,
with identical byte addresses and values. The read-only check is:

```sh
python3 scripts/analyze_nexus_vdp2_sh2_long_write_join.py \
  /path/to/load-screen-vdp2-trace-20261029 \
  --frame 659 --pc 0x06023640 --inspect-nbg1-map
```

The captured WRAM-HI bytes disassemble at `0x06023640` to `mov.l r13,@r6`,
followed by a four-byte address increment and a loop branch. The frame register
snapshot has `BGON=0x0007`, `CHCTLA=0x0013`, `PNCN1=0`, `PLSZ=0`, `MPOFN=0`, and
`MAP1A/MAP1B=0x1717`; this selects the NBG1 name-table base at `0x5c000` for
the bounded decoder. All 176 PND writes land in visible cells x=1..16 and
y=6..16. They contain the same raw pair `0x2000/0x1100`; the corresponding
32-byte character pattern at VRAM `0x22000` is all zero in the captured
snapshot. This binds the writer to a visible NBG1 name-table region, but does
not show that this tile contributes visible pixels or identify any source
asset, palette, or text consumer. The screenshot, complete zero-drop traces,
WRAM-HI image, disassembly excerpt, analyzer output and hashes are retained in
`/Volumes/Extern-disk/firestaff-evidence/nexus/nexus_authentic_bkr_continue_20261028/load-screen-vdp2-trace-20261029/`.

The same frame's 8bpp NBG0 bitmap was checked separately against 410 decoded
and hash-verified retail candidates from `MENU.BPK`, `FONT256.S2D`,
`TITLE.BIN`/`TITLE.CG`, and `STABG.BIN`. None is an exact byte span in the
131,072-byte bitmap. The `TITLE.BIN` palette is present in CRAM at byte offset
1024, but the `MENU.BPK` and `STABG.BIN` palettes and all 1,266 parsed DGN
Structure2 palettes have no exact raw or word-swapped CRAM match. This exact
resource scan does not identify the NBG0 producer or the retail resource that
supplied its palette. A separate same-state screenshot join verifies the
captured CRAM output for every visible nonzero NBG0 index. The bounded check
skips the analyzer's expensive partial-span ranking with `--exact-only`;
its complete output is retained as `nbg0-bitmap-exact-source-scan.txt` in the
same external evidence directory.

### Frame-bounded MENU.BPK-to-NBG0 source span (2026-10-29)

The authentic Japanese `MENU.BPK` (SHA-256
`740ab2a864f04b89cddb172ce2560044fcc8c6a7f98ae2fe50461aa8da886636`) contains
an 86-byte span in decoded surface 55, beginning at source offset `0x4a`. It
matches NBG0 VRAM offset `0xe6f` in the frame-659 Load-panel snapshot. All 57
nonzero source pixels have matching writes in both independent frame-536
traces: the SH-2 writer at `0x060230e8` and the VDP2 VRAM bus trace. The
captured writer call stack reaches `FUN_06029188`. Ghidra decompilation of the
hash-verified Japanese `DM.BIN` shows that this menu-image routine resolves
the image surface and dispatches through `0x060292c8` to `FUN_060230d2`, whose
row copier skips zero pixels. The writer opcode and loaded WorkRAM-HI bytes
match the retail executable. The pseudocode export used Ghidra 12.2 with the
`SuperH:BE:32:SH-2` language, importing `DM.BIN` at `0x06010000` and running
[pcrecomp's `DecompAddrs.java`](https://github.com/yeager/pcrecomp/blob/main/tools/ghidra/DecompAddrs.java).
The analysis used pcrecomp revision
`a85ea970f9e0640ab6546d2ca7a01fccb132973d`; its address-based helper resolves
each supplied address to the containing Ghidra function. Addresses came from
the frame-bounded SH-2 trace and retail dispatch table, and the decompilation
was checked against captured code bytes.
Reproduce the Firestaff trace join with
`scripts/analyze_nexus_load_nbg0_menu_trace.py`.

This binds a small source-pixel span to the active NBG0 bitmap transport. The
span has six distinct byte values. Its full visible palette join is recorded
below; the surface's visual role, the remaining retail bitmap source, and
full-screen composition remain unbound. It does not admit a Firestaff
Load-panel renderer. The analyzer output
and Ghidra decompilation are retained in the external trace bundle's
`nbg0-menu-source-trace.txt` and
`nbg0-writers-ghidra-decompilation.log` files.

### Additional unique MENU.BPK row joins (2026-12-01)

The frame-659 capture now has a reproducible scan for unique eight-byte
signatures across all 162 decoded Japanese `MENU.BPK` surfaces. Outside the
previously joined surface-60 panel base and 86-byte surface-55 span, the scan
finds 103 non-overlapping NBG0 row fragments in surfaces 55, 57, 58 and 72.
They cover 4,179 source bytes, including 3,228 nonzero pixels. Every nonzero
pixel is present both in the authenticated surface and the retained NBG0
bitmap, and has the matching frame-536 SH-2 write through retail `DM.BIN`
writer PC `0x060230e8` plus its paired VDP2 bus write. The source-owned
fragments also sit within a capture whose CRAM output matches all 43,889
visible NBG0 pixels (175,556 screenshot subpixels) in the authentic Load
screenshot.

Reproduce the row joins against the Japanese CUE and retained frame-659
capture with:

```sh
python3 scripts/analyze_nexus_load_nbg0_menu_rows.py \
  /path/to/load-screen-vdp2-trace-20261029 \
  --cue "/path/to/Dungeon Master Nexus (Japan).cue" \
  --screenshot /path/to/load-screen.png
```

The recorded hashes and scope limits are in the
[row-join receipt](../../parity-evidence/verification/nexus_load_menu_bpk_unique_rows_20261201/README.md).

This adds exact producer evidence for a subset of the visible NBG0 bitmap; it
does not identify the semantic role of every fragment, bind the remaining
bitmap bytes or static palette upload, or complete screen composition. The
Load-panel renderer remains unadmitted.

### Load-panel MENU.BPK[60] panel-base join (2026-10-29)

The same Japanese `MENU.BPK` contains a unique 228x100 decoded PRS3 surface
at entry 60. Its complete row-major pixel plane matches the frame-659 NBG0
rectangle at `(16,112)` row by row. The frame-536 SH-2 trace records all
22,800 byte writes from PC `0x06023128`, with the call stack reaching the
retail menu-image routine at `0x06029188`; every value matches the same source
pixel. Independent VDP2 bus writes resolve to the same 22,800 source bytes,
and the final frame-659 VRAM rows remain identical. Ghidra identifies
`FUN_06023108` as the row copier and `FUN_06023144` as its wrapper, reached
through the `0x060292cc` dispatch entry. This joins the large lower Load-panel
base to authentic retail data, while leaving the other NBG0 rectangles,
generated text and borders, zero-index layers, and full-screen composition
unresolved. The reproducible analyzer reports
`opaque_menu_surface_source_to_nbg0=verified`; its receipt and Ghidra
decompilation are in the external trace bundle.

The C adapter `nexus_v1_bpk_load_panel_base` now decodes the hash-pinned
Japanese archive's entry 60 directly into the 320x224 NBG0 index plane at
(16,112). It preserves pixels outside the proven spans and follows the retail
zero-index skip. It also applies the traced 86-byte span from entry 55 at
NBG0 offset 0xE6F. Entries 55, 57 and 58 are also checked in full against
both retail writer traces. The coordinate table retains their pixels that
survive later drawing, plus the repeated entry-72 fragments. The coordinate table can be regenerated with
`scripts/generate_nexus_load_nbg0_rows.py` using the pinned Japanese archive
and retained capture directory. The real-data test compares the composed plane
against an independent PRS3 decoder's fingerprint and every nonzero output
pixel against the retained VRAM when supplied. It also checks rejection of a
modified archive. Set `FIRESTAFF_NEXUS_LOAD_VRAM_FILE` to the retained frame-659
VDP2 VRAM image to compare the rectangle against Ymir as well. Set
`FIRESTAFF_NEXUS_MENU_BPK_FILE` to the Japanese
`MENU.BPK` when running `test_nexus_v1_bpk_capture_compositor`. The adapter
provides the panel base only. Text, animated CRAM, other layers and the live
Continue transition still require their own source bindings.

### Load-panel frame-536 CRAM writer identification (2026-10-29)

Ghidra decompilation of Japanese retail `DM.BIN` at `0x06038e30` identifies
the frame-536 CRAM-writing routine as a frame-driven color animation. It
updates one of four 32-color rows from a WRAM table and advances per-row
counters; additional branches update a separate color component and an
independent scalar animation. The trace's CRAM writes at `0x05f00100` through
`0x05f00106` therefore belong to this animation routine. No source join ties
its WRAM table to `MENU.BPK[55]` or to the six observed NBG0 pixel values.
The routine is useful retail-code context for animated CRAM entries. Its
input/runtime provenance is retained in the external Load-panel trace evidence
directory; the analysis used pcrecomp's `DecompAddrs.java` with SH-2 big-endian
code at the retail address map.

### Load-panel NBG0 palette-to-screenshot join (2026-10-29)

The frame-659 Ymir screenshot is an exact 2x match for all 43,889 nonzero
NBG0 pixels in the visible 320x224 viewport after direct 8bpp CRAM lookup and
the captured 31/32 color-calculation ratio: 175,556 screenshot pixels across
the four 2x output samples per source pixel. The check covers all 42 distinct
visible palette indices. Forty-one used indices match the same-index words in
the authentic `MENU.BPK` PALT palette exactly. The one exception, index
`0x83`, has PALT value `0x0000`; the retail animation at `0x06038e30` writes
`0xffff` to CRAM address `0x106` at frame 655, and the frame-659 screenshot
uses that animated value. The same routine animates all four entries
`0x80`–`0x83`; only `0x83` appears among the visible indices. Across all 256
entries, 250 same-index PALT words match captured CRAM; the two other
differences, at indices `0x0c` and `0x0d`, are not explained by this animation.
The frame-659 WorkRAM-HI snapshot also contains the live `RES*` menu archive
at `0x060c6ab8`. It matches hash-verified Japanese `RHIFIX.BIN` byte for byte
except the version byte at offset `0x0b` (`0` in the file and `1` in runtime
WRAM). Its PALT version 0 record resolves to `0x060c7bf8`, the pointer held by
animation table slot `0x06079b08`; Ghidra dataflow shows the frame-driven CRAM
writer reads through that slot. The 512-byte runtime PALT v0 table has SHA-256
`1c81908014b51fc25f52a6400048b4449f723a2a807b83842231b09d676bbf5a` and
matches `RHIFIX.BIN` exactly at offset `0x1140`. It contains `0xffff`, the
value observed in the frame-655 CRAM write. Nine SH-2 and VDP2 CRAM writes at
address `0x106`, from frames 623 through 655 at four-frame intervals, match
PALT v0 indices 23 through 31 in order. The decompiled routine increments its
table counter modulo 32, so this sequence identifies frame 655's source index
as 31; index 0 also contains `0xffff`, but does not match the preceding ramp.
This runtime table is not byte-identical to the trailing `MENU.BPK` PALT. The
analyzer verifies the archive records, single version-byte change, pointer
slot, source table bytes, and traced index sequence against the authentic
capture and file.
This binds the visible CRAM output and identifies
the static MENU.BPK palette values for 41 used indices, while leaving direct
bulk palette-transfer ownership, zero-index pixels, and other screen layers
outside this join. Reproduce it with
`scripts/analyze_nexus_load_nbg0_menu_trace.py --screenshot
/path/to/load-screen.png` against the authenticated Japanese retail data and
complete trace bundle. The analyzer output is retained as
`nbg0-palette-screenshot-join.txt` in the external evidence directory.

## Source-backed scene projection and depth ordering

The Nexus scene helpers load Structure2 images and CLUTs from the verified
DGN, using the palette and material bases from the caller's resource header.
The loader updates the caller's free list on success and leaves its outputs
unchanged on failure. The original LEV00 header was overwritten in the captured session.
The regression reconstructs its two base words from retained loader globals,
then checks all 82 descriptors, 80 palettes, image bytes, and the final
allocator head against captured VRAM and WRAM. The header producer and the
initial free-list configuration remain to be established.

The projected-face depth helper gathers the four camera Z words and applies
the SH-2 visibility, depth selection and bucket rules. Negative camera depths
are admitted and nonnegative maximum depth is rejected. Bucket insertion
retains source order within each bucket. The retail title projection test
queues 469 textured faces with explicit test sort state. This does not
establish live scene sort state or authorize a complete frame.

The `nexus_scene_depth_selection_real` test compares 138 SH-2 selections
and bucket addresses across matching Ymir captures. Set
`FIRESTAFF_NEXUS_DEPTH_SELECTED_BUNDLE` to the dump directory for PC
`0x0608f304`, `FIRESTAFF_NEXUS_DEPTH_BOUNDS_BUNDLE` to the dump directory
for PC `0x0608f1e4`, and `FIRESTAFF_NEXUS_FACE_SELECTION_BUNDLE` to the
`0x0608f364` dump directory. The test checks the capture hashes. Run
`ctest -R nexus_scene_depth_selection_real --output-on-failure -V` from
the configured build directory. It skips when the evidence is not configured.

The live viewport still requires ownership of the complete scene state,
ordered VDP1 submission, and same-frame VDP2 composition. Source-backed
projection and capture comparisons alone do not establish gameplay parity.

The source-bound VDP1 rasterizer also accepts a sequence of draws in
caller-supplied submission order. It commits the word surface only after every
draw passes its source and VRAM checks. The retail title projection test compares
two draws against individual submissions, including a failed second draw that
must leave the output and receipt unchanged. The caller still owns ordering and
same-frame state; this batch path does not infer either from the title test.

The gameplay frame entry point combines the ordered VDP1 batch with the
bounded VDP2 compositor. It starts from the caller's VDP1 display surface and
publishes the composed frame only when both stages succeed. A zero-draw call
composes an already populated surface. The frame-300 retail capture test checks
that route against all 71,680 reference pixels. The title projection test
checks that a valid source batch cannot publish when VDP2 state is missing.
The live engine still needs to supply a complete ordered draw list and
same-frame VDP2 state.

The frame-1605 Ymir capture exposes 13,031 pixels with no foreground layer.
The compositor reads the VDP2 back-screen table for those pixels. BKTA selects
the word address and its high mode bit selects a separate word per scanline,
following Ymir's `VDP2DrawLineColorAndBackScreens`. The pinned frame test
compares all 71,680 RGB pixels and changes the captured back table in memory
to check scanline addressing and foreground preservation. Nonzero color
offsets and back-screen shadows remain outside this bounded profile. Set
`FIRESTAFF_NEXUS_FRAME1605_COMPOSITION_DIR` to the capture directory containing
`snapshots` and `rendered` to run `nexus_v1_vdp2_scene_frame1605_real`.

### Japanese title menu layout admission

The Japanese title menu requires the authenticated DM.BIN layout before
rendering its selection rows or accepting pointer clicks. Missing or invalid
layout state leaves the framebuffer and selection unchanged. Configuration
uses its separate source-bound page. The real-media title layout test checks
the missing-layout rejection and all three selections across the 15 marker
frames.

The Japanese renderer resolves each label and animated marker directly from
the admitted layout's sprite IDs. It checks the selected label, dimensions
and control flags before drawing. The real-media test also verifies that an
invalid control flag leaves the framebuffer unchanged.

Pointer selection checks both marker sprites for matching frame IDs,
24-by-24 dimensions and complementary control flags. The retail layout
test covers all three selections across all 15 marker frames and rejects
damaged marker pairs. The title pointer cannot change the underlying
selection while Configuration is active.

### Committed retail start and runtime handoff

A loaded New Game with a ready dungeon-start receipt proceeds to the DGN
handoff checks independently of the legacy champion-menu and startup-audio
asset route. The loaded level must match the committed start level. All
subsequent DGN provenance, material, viewport and presentation checks remain
in force.

The M11 retail input test checks this handoff after both keyboard and mouse
activation. Passing this check establishes entry to DGN evaluation. The test
also reports the remaining presentation blocker when the viewport is not ready.

## Title menu VRAM retirement

The Japanese title-menu allocator reserves 16-bit pixel storage rounded to
32-byte blocks. The descriptor addresses a packed 4bpp image within that
reservation. The release helper returns the full reservation to the VRAM
free list after the caller retires the descriptor references. The authenticated
layout test checks allocation and release for all menu sprite IDs and rejects
an unverified descriptor and a second release.

The title-menu layout builder can allocate and upload all five sprites in
emission order using the live colour-bank words. Layout retirement releases
all five reservations in reverse order. Both operations stage their changes
and preserve the caller's buffers on failure. The Ymir capture test checks
assembled commands and pixels, failed builds, and failed retirement.

### Structure2 image span validation

The level loader checks indexed image sizes using byte-aligned rows and
calculates direct-color spans with 64-bit arithmetic. Indexed descriptors
with a zero palette offset must resolve a preceding palette ID, following
the DMWeb DGN format. These checks establish bounded source spans only.
They do not authorize a VDP1 draw or establish scene composition.

The geometry readiness test exercises missing and reused palettes, odd-width
rows and oversized direct-color dimensions. The retail texture decoder test
covers the sixteen original levels.

### Active Structure2 texture decoding

The engine-facing texture decoder checks the active canonical LEV identity and
the bounded Structure2 descriptors before decoding a requested image into
caller-owned storage. The receipt records the level and source fingerprint.
Indexed images return their resolved palette, while direct-color images retain
big-endian pixel words. This route establishes source identity and decoded
format. Scene placement, animation timing, VDP1 state and presentation still
require independent verification.

The real-media test compares all 1,596 textures in playable LEV01 through
LEV15 against the byte-format decoder and checks rejection of modified source
bytes and insufficient output capacity.

### Japanese title background admission

The Japanese title menu requires its decoded NBG0 bitmap before the layout is
admitted or rendered. A missing bitmap leaves the framebuffer unchanged. The
retail layout test compares all three selections and 15 marker frames against
an independently assembled reference from the packed TITLE.BIN sprites and
the NBG0 source. The optional Ymir snapshot checks also verify the title
command, texture and palette joins.

### Host title palette presentation

The M11 title callback uploads the composed eight-bit RGB channels directly.
The retail M11 input test compares the host pixels and all palette entries
for each Japanese menu selection with the source-bound renderer. This
checks the host handoff and does not establish gameplay viewport parity.

### Native Japanese menu presentation

The Japanese menu and Configuration foreground are presented at 320x224
through the RGBA host path. Mouse and touch coordinates use the presented
native dimensions. Other title phases retain their existing route. The
retail host test compares every RGBA pixel across menu selections and
Configuration rows, including insufficient output capacity. The native
route preserves the current source-bound composition limits.

The source-bound MAPD boot title also uses the native 320x224 RGBA
presentation during title frames. Warning frames and incomplete MAPD
sources are rejected by this route. The retail host test checks all five
letter transitions against the loaded title renderer.

### Native English menu presentation

The English menu uses the native 320x224 host presentation and native
pointer coordinates. The ordinary menu composes the regional NBG0 source
and decoded shared menu geometry. Configuration hides NBG0 and uses the
host underlay with its source-bound foreground.
The retail test can check every output pixel for all menu selections and
Configuration rows with `FIRESTAFF_NEXUS_ENGLISH_TITLE_DIR` pointing to the
original English TITLE.BIN and TITLE.CG. This check covers host composition
without establishing the missing dungeon background.

The MAPD decoder binds the complete catalogued TITLE.CG buffer before
marking title maps source-bound. The retail test changes one byte of the
original buffer and checks rejection and retirement of the previous maps.

Both title loading paths also require a catalogued regional TITLE.BIN before
binding its MAPD maps. The retail test checks admission of the original file
and rejection after a one-byte alteration. The low-level MAPD decoder remains
available for bounded format diagnostics.

### French retail title menu

The French and English discs contain identical `0DMSTRT.BIN` and `DM.BIN`
files. Their `TITLE.BIN` files have the same size, with localized text pixels
in the shared sprite slots. The French route binds the French file and reads
its own pixels using the Western sprite layout. The optional native menu test
accepts `FIRESTAFF_NEXUS_FRENCH_TITLE_DIR` with the original title members.
This verifies host composition. An independent French Saturn capture is still
needed to establish pixel parity with the original display.

### Viewport palette presentation

The host route for an admitted rendered mesh now preserves all eight bits of
each framebuffer colour channel when setting the indexed display palette.
The viewport palette test covers all 256 entries and the host-route test checks
the palette handoff. This does not admit a blocked scene or supply HUD pixels.

### Retail status-panel maps

The STABG decoder can now decode each of the eleven directory maps, including the
eight 64x48 champion-panel variants. Set `FIRESTAFF_NEXUS_STABG_FILE` to the
catalogued retail member when running `nexus_v1_stabg_capture_compositor` to
check all eleven decoded maps against independent pixel hashes.

The pinned Japanese Ymir frame 300 contains STABG map 1 at NBG2 cell (1,0)
and map 6 at (9,0). A second four-panel capture also matches maps 7 and 8 at
(17,0) and (25,0). All 48 tiles of each panel match, including the source
palette words used by each panel. Reproduce the join with
`python3 scripts/verify_nexus_stabg_nbg2_maps.py <STABG.BIN> <capture-301/dumps>`.
Pass `--four-panel-dumps <dumps>` for the second capture. The script checks
the source and capture hashes. The decoder now consumes the directory
terminator before reading map cells, correcting the previous two-word shift.
The observed placements do not establish live champion-slot selection or
other HUD states.

Loading STABG also retains the eight decoded panel maps in the UI manager.
`nexus_ui_stabg_panel_pixels` exposes each 64x48 indexed map alongside the
STABG surface palette. The retail test compares each cached map with a fresh
decode and checks that freeing the surface invalidates the cache.
The cache is restricted to the catalogued retail STABG byte fingerprint.
`nexus_ui_stabg_composite_panel_rgba` draws a selected map at an explicit
position using its source palette and transparent index zero. It checks the
destination bounds before writing. The helper does not select live HUD state.
`nexus_ui_stabg_composite_slots_rgba` draws one to four caller-selected maps at
the captured NBG2 panel positions, starting at pixel (8,0) with a 64-pixel
stride. It validates every map and the destination before drawing. The retail
test checks the four-panel selection against source palette values and checks
that invalid selections leave the destination untouched. The four observed
leader-to-panel combinations are checked against the native capture results.

`nexus_v1_stabg_nbg2_build` converts the cached retail panels into
8bpp character tiles, two-word pattern names and Saturn-order CRAM bytes.
The caller supplies the character VRAM address and owns the map placement,
palette reservation and display registers. The builder does not establish
live slot selection or upload timing.

`nexus_v1_stabg_nbg2_upload` copies the generated data into a reserved
64x64 name page and character span. It updates only the CRAM entries used
by nontransparent panel pixels, preserving other layers' palette entries. It checks
address bounds, name consistency and overlap before changing memory.
The caller supplies the page offset and first cell and configures the
matching registers. The reserved memory must belong to this upload.

The `nexus_v1_stabg_nbg2_real` test checks all four generated panels and
compares the first two with the authentic frame-300 NBG2 pixels using
independently allocated character data. Set `FIRESTAFF_NEXUS_STABG_FILE`
and `FIRESTAFF_NEXUS_FRAME300_EVIDENCE_DIR` to the retail member and
`nexus_face_vdp2_hud_join_20261030` evidence directory respectively.

For additional captures, run
`python3 scripts/inspect_nexus_stabg_nbg2_panels.py <STABG.BIN> <dumps>`.
This searches the captured 64x64 NBG2 name table for exact panel tile and
palette matches. It rejects layouts outside the verified register configuration.
Matches identify source maps and positions in that dump. The inspector does not
infer which gameplay state selected them or authenticate an unpinned capture.

The retained leader-cycle screenshots also identify the panel variants. Run
`python3 scripts/verify_nexus_stabg_leader_screenshots.py <STABG.BIN> <screenshot-directory>`
with Pillow installed. The first and fourth slots switch between their gold
and silver variants when the leader changes.

For native 640x448 Ymir screenshots, use
`python3 scripts/verify_nexus_stabg_native_screenshot.py <STABG.BIN> <screenshot.png> --sha256 <hash> --maps 1,6,7,8`.
The verifier compares source palette colours at each panel position and rejects
ambiguous matches. The supplied hash must come from the retained capture record.

A cold boot using the authentic leader-index-3 BKR produced the native
frame-17000 screenshot with SHA-256
`1ecf797c1bd81363f875def852d2340822ac30635ddf4e07ef3403cd30c08a05`.
The source comparison identifies maps 5, 6, 7 and 4 in slot order.
The retained capture and reproduction details are in the external evidence
archive. This independently confirms the fourth leader selection.

Loading a Ymir state captured from that authentic BKR and sending L or R
produced three further native screenshots. The observed maps by leader slot
are 1,6,7,8 for slot 0, 5,2,7,8 for slot 1, 5,6,3,8 for slot 2, and
5,6,7,4 for slot 3. Run
`python3 scripts/verify_nexus_stabg_native_leaders.py <STABG.BIN> <slots-directory> <fourth.png>`
with the retained screenshots in slot0, slot1 and slot2 subdirectories.
The verifier pins their hashes. The captures establish panel selection for
these states. A subsequent SH-2 write trace identifies the live leader
index at `0x0608009c` and the selection routine. See
`nexus_sh2_startup_decompilation.md` for the bounded native implementation
and remaining integration work.

The gameplay scene can now render directly from the 16-byte Saturn placement
record with `nexus_v1_game_scene_render_placement`. It checks that the
record's grid coordinates agree with the game state and derives world X/Z
using the source placement conversion. Height and angles remain separately
supplied. The Up and turn capture regressions check both VDP1 banks against
the original. Invalid placement records leave the published frame, camera,
window and receipt unchanged.

The rendered-mesh host route now composites the selected retail panel maps
when every party member is alive and the exact colours fit the indexed host
palette. Existing framebuffer colours are preserved. The compositor leaves the
frame and palette unchanged when space is insufficient. Names, the LEADER
marker, portraits, inventory and other HUD layers remain separate work.

### New Game frame composition

The retail LEV01 New Game scene test can dump its composed frame with
`FIRESTAFF_NEXUS_NEW_GAME_FRAME_PPM` set to an output path. With the
same captured VDP2 state and retail inputs used by the New Game test, compare
the dump against the retained Ymir screenshot using
`python3 scripts/verify_nexus_gameplay_frame.py <frame.ppm> <screenshot.png>`.
The script checks the screenshot SHA-256 and compares all 286,720 RGB
subpixels after nearest-neighbour scaling from 320x224 to 640x448.

The retained frame matches all 286,720 subpixels. This verifies the source
scene and bounded compositor with captured display state. It does not establish
that the live game independently produces that VDP2 state or that other frames
and HUD states match. Original media and captures remain external to Git.

The paired Up capture can also be supplied as
`FIRESTAFF_NEXUS_MOVED_CAPTURE_DIR` alongside the New Game capture directory.
It uses the captured continuous camera pose and checks all 71,680 VDP1 words
in both banks. Set `FIRESTAFF_NEXUS_MOVED_FRAME_PPM` to dump the composed
frame. The same comparison script accepts the retained Up screenshot and
matches all 286,720 RGB subpixels. This checks rendering from the captured pose.
The live input and movement simulation still need to produce that pose.

The game-scene interface also accepts a continuous entity pose through
`nexus_v1_game_scene_render_pose`. It validates the playable level and
party cell, then selects the scene window from the supplied world position.
This allows the window to follow the pose during a step. The paired Up
capture exercises this entry point and checks both VDP1 banks. The caller
must still supply the movement-owned position, angles and display state.

The source placement adapter `nexus_v1_saturn_placement_position` reads
the 16-byte Saturn placement record consumed by SH-2 routine `0x0601abc0`.
It converts the signed grid and offset fields through the existing fixed-point
X/Z calculation. The height is supplied separately. The paired Up test
resolves the record pointer in captured WRAM and checks the resulting X/Z
against the captured camera origin. The movement producer and height owner
remain to be connected to the live game.

For a further diagnostic, pass `--vdp1-words <native.words>` to the
gameplay frame verifier. Set `FIRESTAFF_NEXUS_NEW_GAME_WORDS` or
`FIRESTAFF_NEXUS_MOVED_WORDS` to obtain the corresponding word dump.
The verifier compares direct RGB555 words over black with the retained
screenshot. New Game has 58,649 direct and 13,031 transparent pixels;
the paired Up frame has 57,005 direct and 14,675 transparent pixels.
Both match all screenshot subpixels with zero mismatches. Transparent
pixels match black in these captures. Other display states still require
independent VDP2 priority and layer verification.

### Placement rebasing across a cell boundary

The SH-2 block at `0x060194b8..0x060194f0` takes the previous
placement's offset high words and adds 80 times the signed difference
between the old and next grid coordinates. The word stores wrap. The
native `nexus_v1_saturn_rebase_offset_high` implements this preparation
for the next movement step. It leaves movement timing and collision
resolution to the caller.

The paired 100-frame Up capture is retained outside Git in
`firestaff-evidence/nexus/nexus_placement_rebase_20261217` on Extern-disk.
Both write traces completed with zero dropped rows. The placement trace
contains 99 consecutive records, and the entity trace independently confirms
the native X/Z conversion on all 99 frames. At VDP1 frame 1347, the grid
changes from (29,47) to (29,46). The previous Z offset high word is -40,
which rebases to 40. The next observed high word is 39. Across the 98
transitions, 97 have a Z delta of -1 after rebasing and one has -2.

Compile the position source as a shared library and run
`python3 scripts/analyze_nexus_placement_rebase.py <placement-dump> --position-library <library>`.
The analyzer checks the native rebase against the SH-2 word arithmetic,
checks world-position preservation, and reports the observed movement
deltas. The paired traces come from separate deterministic emulator runs.

Pass `--dm-bin <retail-DM.BIN>` and link
`src/nexus/nexus_v1_sh2_trig.c` into the same shared library to check the
native movement vector as well. The analyzer reads the captured heading and
infers each signed scale from the recorded displacement. All 98 transitions
match the native cardinal vector, with 97 inferred scales of 65,536 and one
of 131,072. This verifies the arithmetic for the observed steps. The source
of the scale, the input schedule and collision decisions still require
separate binding.

The source normalizer at `0x060197d6..0x06019872` moves the grid by one
cell when an offset leaves the interval [-0x280000, 0x280000). It adjusts
the offset by 0x500000 in the opposite direction. The native
`nexus_v1_saturn_normalize_placement` checks the map bounds and publishes
its 16-byte result only on success. A paired stack trace identifies the
pre-normalization writes at `0x060197aa` and `0x060197b0`.

Add `--stack-dump <stack-dump> --stack-read-dump <read-dump>` to the
placement rebase analyzer to compare the native normalizer with the
captured placement output. The read-register snapshots identify the
temporary used to join the stack writes. Ten
consecutive frames match, including the Z cell transition at frame 1347.
The associated read trace identifies the temporary at 0x060ffeb4.
The external evidence directory includes the stack and read receipts.
The captured transition exercises the lower Z boundary. Other boundaries
are derived from the SH-2 instructions and need additional captures.

The analyzer also applies the native vector to the preceding placement and
normalizes the result. All 98 transitions match the captured grid and both
offset longs. The separate middle placement word has its own source path.

The paired turn initialization and active-step checks are described in
[the Saturn turn-step notes](../nexus_saturn_turn_step.md).

### Continuous turn viewport

The paired eight-frame left hold ends with entity and camera angle
`0x8389`. A separate Ymir viewport capture at the resulting pose
matches all 71,680 words in each VDP1 bank using the native scene
renderer. Set `FIRESTAFF_NEXUS_TURN_CAPTURE_DIR` to the retained
capture directory when running the New Game scene test. The test
authenticates the six capture files and checks the angle before using
the continuous-pose route.

The test derives the camera yaw from the native speed accumulator,
turn initialization and turn step, using the observed eight left inputs,
increment and tick values. The computed yaw is checked against the
captured camera and used to render both banks. Position, tilt and VDP2
state still come from the capture. The production viewport still needs
the live input, camera and display state connected.

The native `nexus_v1_saturn_move_placement` combines horizontal movement
and placement normalization. It preserves the separate middle long and
publishes the updated record only on success. Link
`nexus_v1_saturn_motion.c` with the position and SH-2 trigonometry sources
and add `--composed-move` to the analyzer to verify the entry point against
all 98 transitions. The movement scale remains supplied by the caller.

### Source-scaled placement movement

The player placement routine at SH-2 0x0601974e receives a scale in r5.
Its fixed multiply extracts the product before the three two-bit shifts
at 0x0601978a..0x060197a6. The intermediate rounding matters for
non-cardinal headings. `nexus_v1_sh2_move_scaled_horizontal` preserves
that order, and `nexus_v1_saturn_move_scaled_placement` applies the
vector and normalizes the source record.

Paired deterministic Ymir runs retained 594 scale/vector calls and
register snapshots, including 99 calls from the player placement
caller. All 594 native vectors match the source stores. The composed
placement matches all 98 consecutive player transitions, including the
cell crossing. The observed player scale is 0x400 for 98 calls and
0x800 for one. The other callers use different scales. The source of
the scale and the collision and input decisions remain to be bound.

The external evidence is in
`firestaff-evidence/nexus/nexus_move_vector_20261217` on Extern-disk.
Verify its SHA-256 manifest and run
`scripts/verify_nexus_scaled_motion.py --help` for the paired trace
and native-library arguments. The placement trace comes from the
separate `nexus_placement_rebase_20261217` capture.

The source consumes the travel scale at 0x06018c4c..0x06018c64.
The rate is multiplied by the tick count using the low 32 bits. The
signed remaining distance limits the step, and completion clears the
travel flag. The native `nexus_v1_saturn_travel_step` exposes the
selected scale, remaining distance and completion result.

A third deterministic capture records the source rate and distance
stores, the multiply register snapshot and the consumed distance.
All 99 player frames match the scale passed to the placement vector.
In this capture the movement command reinitializes the distance each
frame and the step completes immediately. Other tick schedules and
collision decisions still need independent capture verification.

The combined `nexus_v1_saturn_travel_placement` applies the consumed
scale to the source vector and normalizes the record. It publishes the
travel result and placement only on success. The verifier checks the
combined entry point against the separate operations and the captured
player records.

### Source travel in the viewport comparison

The native game pose can advance using the source travel calculation and
five collision probes through `nexus_v1_game_advance_saturn_pose`. A clear
step commits the normalized placement and terrain-derived height together.
A hit returns the source response and preserves the previous pose. The
caller supplies timing, probe scale, vertical offset and retained collision
scratch words. The retail LEV01 test checks 64 directions and a 30-step
forward sequence. The mechanics command path now advances one source step
per movement command when a live pose is bound. It authenticates and caches
DM.BIN on first use and preserves the subcell placement on cardinal turns.
Turn commands now advance the captured Saturn angle and speed accumulator.
Idle or movement input resets the accumulator. The desktop loop samples held
movement at the existing V1 55 ms tick and suppresses SDL autorepeat copies.
The host tick cadence remains a V1 scheduling choice. Collision sliding and
special-square transitions still require their full source-owned routing.
The command regression exercises the cache and the 30-step sequence through
the mechanics dispatcher using the retail files.

The paired Up viewport test now starts with the New Game placement
record and applies 30 native travel steps at the observed rate 0x400.
It checks the resulting grid and offsets against the moved capture,
converts the record to the camera position, and uses that position to
render the scene. Both VDP1 banks match all 71,680 words. The turn
capture continues to derive yaw from the native turn path.

Set `FIRESTAFF_NEXUS_MOVED_CAPTURE_DIR` to the retained
`nexus_travel_viewport_20261217` directory on Extern-disk. The
test wrapper authenticates its six files. Camera height, the prior
camera state and display registers remain capture inputs. Live
collision, input scheduling and display-state production remain open.

### Native movement on the retail level

`test_nexus_v1_dungeon_start_provenance` accepts the Japanese `DM.BIN`
and `LEV01.DGN` paths as two arguments. It verifies both file identities,
then exercises the native mechanics queue from each floor cell in all four
directions. The comparison covers floor and wall destinations, including
forward, backward and lateral commands. On the retail level, 58,464 moves
were allowed and 3,048 blocked. Special-square events, continuous motion,
and Saturn input timing require separate evidence.

A third argument supplies the directory containing `LEV01.DGN` through
`LEV15.DGN`. The test checks each file against the retail identity registry
and repeats the movement comparison across all fifteen playable levels.

### Saturn cell bounds

The SH-2 routine at `0x0601b1d2` tests Structure1B byte 4 bit 3 and the
low 12 bits of bytes 6–7. The bit or a zero reference selects the
no-bounds return. Reference `0xfff` produces bounds of −40 to 40 on
both axes. Other references select four signed bytes from Structure1C
at `reference * 4`. `nexus_v1_saturn_cell_bounds` reproduces this
selection with bounded input and leaves the output unchanged on failure
or the no-bounds path.

A Ymir `--debug` backward-movement capture from the retail LEV01 state
records 595 visits across records 3 and 5. The first three signed
values match the captured registers, and the complete 52-byte table matches
the retained WRAM and retail DGN. The source routine copies the fourth byte
as well. The native helper is exercised against all cells in the fifteen
retail levels. The collision intersection and movement timing remain open.

```sh
python3 scripts/verify_nexus_saturn_cell_bounds.py \
  /path/to/nexus_cell_bounds_20261218 /path/to/LEV01.DGN
```

The capture directory contains the trace, register snapshots, bundle
metadata and WRAM dump. The verifier checks their SHA-256 identities.

The DGN loader retains the bounded Structure1C table and the cell's
selector bit in memory. `nexus_v1_level_saturn_cell_bounds` resolves a
loaded cell through the same source routine. The retail-level test compares
the loaded query with the original cell and table for every cell.

### Signed point comparisons

The retail routine at `0x06017724` compares signed 16-bit X and Z
coordinates against inclusive lower and upper bounds. The native
`nexus_v1_saturn_point_in_bounds` implements this comparison for coordinates
already expressed in the same space. Its use in movement remains unbound
until the caller's coordinate conversion and collision decisions are verified.

A Ymir debug capture of four frames from the Japanese retail save recorded
15 accepted comparisons. The register trace exposes the X bounds and lower
Z bound and the caller records the return value. The upper Z value is
consumed before the next traced read, so its value is not independently
recovered from this capture. The retained trace can be checked with
`python3 scripts/verify_nexus_saturn_point_bounds.py register-snapshots.csv`.
Original traces and game data remain outside the repository.

### Saturn segment comparisons

The routine at `0x060178b6` first checks inclusive overlap of the two
segments' X and Z projections. It then compares the signed cross products
of the second segment's endpoints against the first segment's line.
The source stores coordinate differences as signed words. A zero cross
product rejects the comparison, so exchanging the segments can change
the result for touching endpoints.

`nexus_v1_saturn_segments_cross` reproduces this decision. Its use for
movement remains unbound pending verification of the caller's coordinate
conversion and collision response.

A four-frame Ymir debug capture contains 36 calls. Twelve reject before
the cross products, twelve return one, and twelve return zero after the
cross products. The retained register snapshots reconstruct both cross
products for the latter 24 calls. The verification script can also
compare the native implementation against those 24 returns.

### Saturn bounds entry

The native `nexus_v1_saturn_bounds_entry` reproduces the edge order and
angle returns of SH-2 `0x06017802`. It checks the final point, then
tests the four edges in source order. The return is -1 for an outside
endpoint or when no edge comparison succeeds. The coordinate space and
the movement response still require caller verification.

The four-frame Ymir capture records 15 returns. Twelve return `0x8000`
and three return -1. The native implementation matched all 15 when
checked against the retained register snapshots with
`scripts/verify_nexus_saturn_bounds_entry.py`.

### Bounded-cell motion

The branch at `0x06019686..0x0601973c` selects bounds for the normalized
destination cell, rebases the origin into that cell, and checks the reverse
path. The native `nexus_v1_level_saturn_bounded_motion_collision`
combines the loaded-level selector and this calculation. The caller still
owns the other collision branches and the response to the returned angle.
The source also selects a circular comparison when the low byte of the
last bound is `0x80`. This branch is covered by arithmetic unit tests
and awaits an observed retail capture.

For the four-frame Ymir capture, the bounds-entry verifier reconstructs
the placements and matches all 15 native results. With `--level`, it
also checks the selected bounds against hash-verified LEV01. Supply
`--motion-trace`, `--library` and `--level` together to reproduce that
check. The retained trace exposes the high words used by this branch.

A separate Ymir capture around frames 1376–1380 verifies 25 returns against
the native calculation, including eight zero-angle hits and 17 no-hit
returns. A paired read trace at `0x0601947c` identifies the selected cell.
The verifier checks its address and bytes against the high-WRAM snapshot
and authenticated Japanese LEV01. This covers the rectangular bounds in
those cells. It does not establish the circular branch or the response
after a hit.

Run `scripts/verify_nexus_ymir_collision.py <capture> <cell-capture>
--level <LEV01.DGN> --library <native-library>` with the write, return
and cell-lookup traces and the first capture's high-WRAM snapshot.
The write trace SHA-256 is
`d91061e8e403173b9efcd3810f2862cbc41a9535ee1b811d191d5db29c3ff7e1`.
The return and lookup snapshot SHA-256 values are
`6cb628b56b799f0706901ed4130db64cec5bdc6984713473852633e54d096cea`
and `6ca954a99da433da768594e2d13a0c18de25f1d23558089d1c12c83ad78b0fd3`.
The raw captures remain outside Git.

The paired player-write capture can be supplied with `--player-writes`.
In this sample, frame 1376 commits four placement words at
`0x0601942c..0x06019438`. Frames 1377–1380 report hits and contain no
player placement writes. The verifier checks the committed spatial words
against the next origin. Other collision responses remain unverified.
The evidence is stored outside Git in `nexus_collision_20261218`.
The optional `--masks` capture checks the five-probe hit mask against
SH-2 `0x06019400`. Four captured frames produce `0x0c`, with probe
indices 2 and 3 reporting the zero-angle hit. The native mask preserves
zero as a hit. The mask snapshot SHA-256 is
`9b2bdd28c48cdf20033855ab7bc27df375abe7799f7ac7fb3758fa32d3b2b314`.
The paired `--responses` capture records the return at `0x06019442`.
The clear frame returns zero and the four hit frames return `0x22`.
The caller at `0x06018d7c..0x06018d94` enters its angle retry when
bits 1 and 4 are set and actor byte 1 is zero. The observed `0x22`
does not enter that retry. Other response paths still require verification.
The response snapshot SHA-256 is
`642a20eca882986663bcb000116e61ece0961b1a82bf00edc4d4e6c629bf4c78`.

The retry parameter helper follows `0x06018d94..0x06018dd4`. It selects
the nearer edge angle and scales the movement step with the source's
signed 16.16 multiply by `0x0000d999`. The output is unchanged when the
retry condition is absent.

The optional source interpreter compares the native helper with the
captured SH-2 instructions, including the multiply at `0x060873b0`.
It checks 19,008 input combinations and requires Capstone and a native
library containing `nexus_v1_saturn_position.c`.

```sh
python3 -B scripts/verify_nexus_saturn_collision_retry.py \
  <capture>/wram-hi.bin <native-library>
```

The high-WRAM snapshot SHA-256 is
`343fe9d7cc597aa6011943cd191d0a16970e15831e833101933afea7286a73d7`.

A second Ymir run observed 155 live retries. The response was `0x3a`,
the original step was `0x400`, and the retry step was `0x366`. The
native helper matches the angle and scale passed to the source caller in
all 155 cases. This capture covers one edge angle. The source interpreter
checks the wider range of angle and scale inputs.

`nexus_v1_saturn_collision_retry_call` also reads the source actor's
heading, heading offset, mode and probe scale. The retry uses the original
actor placement at offset 40. The paired output trace verifies that pointer
and the probe scale in all 155 calls. The helper prepares the call only.
Collision resolution and any further response remain with the caller.

`nexus_v1_game_retry_saturn_pose` performs that single retry against the
bound level pose. The actor record must contain the same placement at byte
40. A collision or invalid input leaves the pose unchanged. The live input
route still needs an authenticated owner for the actor record and collision
scratch before it can enable this path. The retail-level regression checks
the composed retry against the direct movement call using the captured actor
header and response with a retail placement.

Run `scripts/verify_nexus_ymir_collision_retry.py <response> <input>
<output> <native-library>` against the paired trace directories. The
captures and checksum manifest are retained outside Git in
`nexus_collision_slide_20261218`.

### Retail New Game placement

The launcher binds the initial 16-byte placement to the start receipt after
verifying DM.BIN and LEV01. The grid comes from the retail start table.
The control words and zero offsets follow the observed New Game initialization
at SH-2 `0x0601896a..0x06018990`. This receipt records the initial pose only.
It does not track subsequent movement.
Scene transforms retain this placement while the party remains in the initial
cell, including idle ticks and turns. The runtime pose synchronizer marks it
departed when the party changes cells or levels, so returning to that cell does
not revive the initial offsets. FNXS resumes use their saved grid pose without
inheriting a previous New Game placement. Continuous movement remains a
separate pose owner.
The first transform uses the vertical offset `0xe666` stored by the
retail initialization at `0x06021088..0x06021090`. The source copies it
through the placement setup at `0x0601f5d0`. The cell height remains
derived from the loaded DGN.

A Ymir boot from the menu recorded six writes to the placement at frame 270.
The reconstructed bytes match the final WRAM placement. The camera origin
in the same frame independently matches the converted X and Z coordinates
and the retail heading. The external capture
can be checked with `scripts/verify_nexus_new_game_placement.py` using its
capture directory and the retail DM.BIN. Supplying `--level` also checks
the camera's vertical origin against the retail LEV01 cell height and
the source offset. Later camera motion and display state remain separately
owned.

The authentic-media `test_nexus_v1_dungeon_start_provenance` test also
compares the native startup camera with the captured camera when
`FIRESTAFF_NEXUS_NEW_GAME_PLACEMENT_WRAM` points to the retained
hash-verified WRAM image. All three origin coordinates, angles and camera
order are compared.

A separate Ymir run retained the complete camera-write trace. Its last
eight writes at VDP1 frame 1605 agree with final WRAM and with the
source-derived start geometry. Earlier trace rows include title and
transition values. Verify this evidence with
`python3 scripts/verify_nexus_new_game_camera.py CAPTURE DM.BIN LEV01.DGN`.
The verifier checks the trace bundle, writer PCs, values and retail media
identities.

### Paired movement display composition

The control and Up captures in
`nexus_movement_writer_capture_20261030` each match the native VDP2
compositor at all 71,680 RGB pixels. Both use the captured VDP1 display
banks and VDP2 state. This verifies composition of these two states,
including the changed viewport. It does not establish a native producer
for the VDP1 commands or VDP2 state.

Set `FIRESTAFF_NEXUS_MOVEMENT_WRITER_CAPTURE_DIR` to the external
capture directory and run `nexus_v1_vdp2_scene_movement_pair_real`
with CTest. The test checks the screenshot and memory hashes, decodes
the exact 2x PNG pixels, and compares both frames.

A separate Ymir debug run captured a 30-frame forward input and a
30-frame left input at frame 1605. Both screenshots match the native
compositor at all 71,680 RGB pixels. The forward screenshot also matches
the earlier Up capture. The turn screenshot provides a distinct viewport
comparison. These checks use the captured VDP1 and VDP2 state and do not
establish native ownership of that state.

Set `FIRESTAFF_NEXUS_VIEWPORT_SCREENSHOT_DIR` to the external directory
`nexus_viewport_screenshots_20261218` and run
`nexus_v1_vdp2_scene_viewport_real` with CTest. The test checks the
screenshot and memory hashes before comparing the frames.

### Source-bound leader marker in VDP1

`nexus_v1_hud_leader_marker_draw_words` rasterizes the retail MENU.BPK
marker as an 8bpp normal sprite using the observed frame-300 command
profile. The caller supplies the current local coordinates, system clip
and VDP2 sprite palette mapping. Every used palette entry is checked against
CRAM before the VDP1 surface changes. Live command ordering and display
state remain the caller's responsibility.

The `nexus_v1_hud_marker_words_real` test compares the first position
against the captured VDP1 framebuffer and checks all four slot positions.
Set `FIRESTAFF_NEXUS_JAPANESE_MENU_BPK_FILE` and
`FIRESTAFF_NEXUS_FRAME300_EVIDENCE_DIR` to the Japanese retail member
and the `nexus_face_vdp2_hud_join_20261030` evidence directory.

### Source HUD composition

`nexus_v1_hud_scene_compose` combines the STABG NBG2 panel upload and
the MENU.BPK VDP1 marker before composing the gameplay display. It checks
the bounded NBG2 page and scroll profile and preserves the supplied
memories. The caller owns the live party selection, command order, clip
state and VRAM reservations. The base must exclude the previous marker
and contain no stale panels in the reserved slots.

The `nexus_v1_hud_scene_real` test reconstructs the frame-300 HUD from
retail assets and compares every composed pixel with the captured display.
It uses the same evidence variables as the marker and STABG tests.
The live game still needs to supply the matching VDP state and reservations.

`nexus_v1_gameplay_scene_render_hud` also binds the HUD to the VDP1
surface produced by the source scene queue. The title-scene projection
test exercises this route with authentic assets and an independent captured
display fixture, comparing it with explicit two-stage composition.
Rejected HUD state leaves the frame and receipts unchanged. This test
checks the pipeline binding and does not establish same-frame scene parity.

The party-cell and continuous-pose game scene entry points also expose HUD
composition through `nexus_v1_game_scene_render_hud` and
`nexus_v1_game_scene_render_pose_hud`. Both derive the scene transforms
before composing the caller's HUD state. The retail LEV01 integration test
compares both routes against separate scene and HUD composition and checks
that rejected HUD state preserves the published outputs. Its display state
is an independent fixture. Live VDP state ownership remains open.

`nexus_v1_hud_scene_bind_party` binds the HUD slot count and leader slot
from a validated native champion pool. Call it for each frame after party
or leader changes. Invalid party membership leaves the HUD input unchanged.
The display resources and VRAM reservations remain caller-owned.

The source HUD marker is inserted into the VDP1 draw queue at the caller's
command ordinal. Subsequent scene draws see its framebuffer words, including
when their pixel calculation reads the destination. The ordinal must fall
within the queue's command range, including the position after its last draw.
The queue receipt counts scene draws and the HUD receipt records the marker.
The caller still establishes the actual retail command order and live state.
The retail scene regression checks insertion at the middle of the queue and
compares the composed result with an independently submitted marker.

### Collision probe arguments

The five collision probes at `0x06019100` start at the requested
angle minus `0x2aaa` and advance by `0x1555` per probe. The outer
probes multiply the nonnegative step by `0x11999` in 16.16 fixed
point. The native `nexus_v1_saturn_collision_probe_parameters` helper
preserves the source's 16-bit angle wrapping and fixed-point scaling.
The Ymir register capture at `0x0601975e` verifies 484 complete groups
of five calls. The capture is retained outside Git in
`nexus_collision_probes_20261218`.

Run the comparison with the native helper library and the capture directory.

```sh
python3 -B scripts/verify_nexus_ymir_collision_probes.py <capture> <library>
```

The helper does not yet execute the complete collision response or commit
a movement. Those operations still require the source's other branches.

The native `nexus_v1_saturn_collision_probe_placement` combines these
arguments with the source's scaled placement vector and normalization.
Each probe starts from the same placement. The caller still owns collision
lookup and response handling.

A paired Ymir write capture verifies the grid and offset fields of 25
normalized probe placements against the original retail DM.BIN. The
capture and checksums are retained outside Git in
`nexus_collision_vector_20261218`. Run the comparison with the native
library and the original DM.BIN.

```sh
python3 -B scripts/verify_nexus_ymir_collision_probe_placements.py \
  <capture> <dm-bin> <native-library>
```

### Last-probe collision response

For the single-hit mask `0x10`, the source at
`0x060192b2..0x06019300` compares the hit angle and its perpendicular
with the requested angle adjusted by `0x1555`. The native
`nexus_v1_saturn_collision_last_probe_response` reproduces this branch
and preserves the secondary-word flag. Other masks remain unhandled.

The paired Ymir dispatch writes and response registers verify 153 live
`0x10` cases. The capture is retained outside Git in
`nexus_collision_response_20261218`. Run the check with the native library.

```sh
python3 -B scripts/verify_nexus_ymir_last_probe_response.py \
  <capture>/dispatch <capture>/9442 <native-library>
```

### Fixed collision responses

The default mask branch at `0x06019400` tests three source scratch
words and returns `0x02` or `0x22`. The native
`nexus_v1_saturn_collision_fixed_response` accepts those words explicitly.
They can retain values from earlier calls, so callers must establish
their source state. The special angle branches remain separate.

Paired Ymir dispatch writes and response registers verify 150 live
`0x0c` cases. The evidence is retained outside Git in
`nexus_collision_default_20261218`.

```sh
python3 -B scripts/verify_nexus_ymir_fixed_response.py \
  <capture>/dispatch <capture>/response <native-library>
```

### Collision angle responses

`nexus_v1_saturn_collision_angle_response` covers the source's six angle
masks at `0x060192b2..0x060193fc`. It uses the five hit and secondary
words in source order. The `scratch` input is the source word at stack
offset 34, read by the mask-`0x08` branch. Its value must come from the
source state. The helper does not establish that state's runtime owner.

The paired Ymir traces verify 463 live responses for masks `0x08` and
`0x10`. The remaining angle masks are covered by an optional SH-2
instruction comparison using the authenticated high-WRAM capture.
That comparison generates inputs to exercise the captured instructions.
It requires Capstone.

```sh
python3 -B scripts/verify_nexus_ymir_angle_responses.py \
  <capture>/dispatch <capture>/9442 <capture>/angles <native-library>
python3 -B scripts/verify_nexus_saturn_collision_angles.py \
  <capture>/wram-hi.bin <native-library>
```

### Collision response composition

`nexus_v1_saturn_collision_response` combines the five probe results,
the source scratch words and the initial placement status. It dispatches
the fixed and angle responses and preserves the source's clear-path
status. The caller must supply the actual source scratch state and retain
the appropriate placement. Collision lookup and movement timing remain
separate.

The paired Ymir captures verify 658 complete response values, including
clear, fixed and angle paths. The two captures are retained in
`nexus_collision_response_20261218` and
`nexus_collision_default_20261218`. Run the check for each capture.

```sh
python3 -B scripts/verify_nexus_ymir_collision_responses.py \
  <capture>/dispatch <capture>/9442 <native-library> --angles <capture>/angles
python3 -B scripts/verify_nexus_ymir_collision_responses.py \
  <default-capture>/dispatch <default-capture>/response <native-library>
```

The level loader retains the initial eight bytes of each Structure1B cell.
`nexus_v1_level_saturn_source_cell` returns those bytes for a bounded
coordinate. They provide the original selectors for subsequent collision
dispatch work. The snapshot describes the loaded DGN and does not model
mutations to Saturn's live cell grid. The retail regression compares all
65,536 cells across the 16 authenticated levels with the original file bytes.

The initial collision-cell rejection at SH-2 `0601947c..06019518` uses
cell byte 1 and the origin and destination placements. The native helper
returns an early no-hit decision or leaves the remaining source processing
pending. `scripts/verify_nexus_saturn_collision_cell.py` compares it with
8,192 executions of the captured SH-2 instructions using generated inputs.
The paired retail collision trace also checks that any early rejection agrees
with the observed return. Its 25 samples do not exercise an early rejection.

The level's bounded-motion query now applies that initial source rejection
before testing the bounded path. A retail-data regression covers both
early-return conditions across the bounded cells of all 16 levels.

The level probe query builds the initial placement and then applies each of
the five source-order probes to that placement. It combines them with the
retained Structure1B cells and their bounds. It returns the five collision
angles, the source's secondary words for hits, and the initial placement's
normalization status. The initial and probe scales are separate inputs.
Negative scales, an unavailable cell,
invalid input or a map-boundary crossing leave the output unchanged.
The response owner updates secondary words only for hits and retains the
source's earlier words for other entries. A hit can also have a `0xffff`
secondary word. The query does not mutate
the live cell grid.
The authentic LEV01 regression compares the composed query with the
individual source primitives over two captured origins and 64 headings.
The paired Ymir write and return traces can also be checked against the
native provenance test executable. The receipts and traces are retained
outside Git in `nexus_probe_paired_20261218` and `nexus_probe_turn_20261218`.
The latter checks 75 calls and 375 probe returns, including collision hits.

```sh
python3 -B scripts/verify_nexus_ymir_level_probes.py \
  <capture-directory> <test_nexus_v1_dungeon_start_provenance> <DM.BIN> <LEV01.DGN>
```

`nexus_v1_level_saturn_collision_response` combines the level probes with
the retained secondary words and the dispatch scratch word. It updates
secondary words for hits and passes the resulting state to the source
response branches. The caller supplies the source scratch state.
The game movement path and the level response query share
`nexus_v1_saturn_resolve_level_probes`. It also exposes the resolved secondary
words for callers that own the source scratch state. It publishes the words
and response together after a successful dispatch. The host movement caller
still supplies fixed initial words, so their lifetime across calls remains
unverified.
The paired response capture in `nexus_probe_response_20261218` verifies
75 complete responses for masks 8 and 16. The other response branches have
separate source and Ymir checks above.

```sh
python3 -B scripts/verify_nexus_ymir_level_responses.py \
  <capture-directory> <test_nexus_v1_dungeon_start_provenance> <DM.BIN> <LEV01.DGN>
```

## Mouse movement comparison

A paired Japanese retail Ymir run used the same saved state and initial
A and Right inputs. Pad Up at capture frame 1560 produced 2,420 SH-2 reads
at `0601947c` in the selected VDP1 frame range. A mouse connected at
capture frame 1500 with a stationary left click at frame 1560 produced
zero reads in that range. Both traces completed without dropped rows.

This comparison covers that click and device timing only. The cursor
position and mouse packet consumption remain unbound. The receipts are
kept outside Git in `nexus_mouse_movement_aligned_20261218`.
Run `scripts/verify_nexus_ymir_mouse_movement.py <capture-directory>` to
check the paired trace receipts and read counts.

### Player placement route in the Down capture

The paired Ymir Down captures show the player body initialized with mode 0
at `06018944`. The placement trace contains 92 writes whose caller
returns to `06018d2c` from `06019100`. This is the direct placement
call in the branch guarded by the global at `060494e0`. Both retained
WRAM snapshots contain 1 at that address. The write-history capture
contains one write to the mode byte, setting it to zero during initialization.

The collision retry helper remains available for source-level tests. Its
integration into player movement requires evidence of the player entering
the collision-enabled branch. The direct placement trace does not establish
that behavior. The native collision model remains a separate implementation.

Run `python3 -B scripts/verify_nexus_ymir_player_body_route.py <evidence>`
against `player-profile-evidence-20261218` on Extern-disk.

Native movement resume initializes mechanics from the saved party pose and
restores the tick count. FNXW version 4 also retains the validated Saturn
turn accumulator for movement quicksaves. Earlier versions initialize it
to the source starting value. Cooldowns, action selections and pending
events are cleared. The regression checks the next turn against an
uninterrupted source calculation.

The desktop quickload filename can be resolved even when the current
movement pose is unbound. Quicksave still validates the live session
before writing. The launcher validates the saved destination before
installing it, allowing a valid quicksave to recover a missing live pose.

## Source-bound viewport presentation

The viewport accepts an explicit gameplay scene binding through
`nexus_viewport_bind_gameplay_scene`. The binding references caller-owned
scene resources, render workspace, camera state and HUD state. The viewport
checks the active level bytes and their source receipt before rendering.
Changing or closing the magic ring requests a new gameplay frame even when
the player pose and party statistics are unchanged. The request preserves
depth history and cannot reactivate a retired level binding.
The host presentation path retains the full 320 by 224 RGBA frame and the
HUD composed by the scene renderer. A failed bound render is unavailable
for presentation. The RGBA composition API leaves its output unchanged in
that case, and the packed-pixel API clears its output. The desktop presents
a black frame until the bound scene becomes available again.

The binding can obtain canonical DM.BIN from the engine's shared motion
and scene cache. An explicitly supplied DM.BIN is verified at binding time.
The binding does not initialize the Saturn display state or texture bank.
The caller must establish their ownership and refresh them when the scene
changes. No automatic binding is currently installed at startup.

`nexus_v1_scene_projection_axes` reproduces the projection setup at SH-2
060896a0 for independent X and Y arguments. The routine stores the unsigned
words as dividends and, when the signed mode at 060970e0 is at least two,
divides the literal at 06089774 by each word after its signed 16-bit shift
into the division register. Lower modes retain the previous scales. The native
helper rejects zero divisors on the scale-writing path. The title initializer
uses the helper, and the real-data gameplay test compares both scales with
the captured globals at 060970f4 and 060970f8. The caller still owns the
mode and axis arguments for a live startup.
Gameplay installation and refresh now decode the projection mode from Work
RAM. For modes of at least two, they verify both captured scales against
the authenticated division routine before publishing the scene. Lower modes
retain their supplied scales. A rejected update preserves the existing
scene and frame. The real-data regression checks corrupted X and Y scales
at installation and refresh respectively.
The mode setter at 06089644 zero-extends its word argument, clears both
scales and installs the supplied depth limits for modes of at least one.
Mode zero uses the signed 32-bit extremes. Modes of at least two then
recalculate the scales from the retained dividends. The title initializer
at 060116ba calls this setter with mode two in the delay slot before
supplying the title root to 060896a0. The native title initializer obtains
the mode from that instruction. The bounded SH-2 regression checks the
setter for modes zero, one, two and 65535.
It also executes the title caller from 060116ba through the projection
update with an explicit root and checks the resulting mode and depth limits.
An independent Ymir cold boot with initialized Japanese SMPC settings
recorded 67 writes to the mode word with zero dropped rows. At VDP1 frames
6895 and 11514, the master SH-2 wrote mode two through 06089644, first
from 06089038 and then from 060116b0. The trace also records 57 zero writes
at the instruction boundary following the store at 060125d0. The final
captured Work RAM contains mode two and both scales equal to -256000.
These observations establish the title writes and intervening resets for
this boot.
The trace SHA-256 is
`c0dde05e3a57d5389ef2814e38ed4d81de8099d0d28989e824b58dbaedfd282e`.
Set `FIRESTAFF_NEXUS_PROJECTION_MODE_TRACE` to the trace CSV and run
`ctest -R nexus_projection_mode_trace` to verify its identity and writers.
`nexus_v1_gameplay_projection_initial` also reproduces the gameplay setup at
06025226 through 06025254. It reads the center and dimensions from the
authenticated instructions and literals, derives the root from the width and
initializes both projection axes. The retail scene regression compares every
stored viewport word and both scales with the captured Work RAM. The caller
still establishes the active mode and execution of this setup.
`scripts/verify_nexus_gameplay_projection_sh2.py DM.BIN wram-hi.bin` executes
the bounded viewport and projection instructions from authenticated inputs.
It compares the stored words with the capture and exercises retained scales
and signed divisor boundaries. The SH-2 division unit is modeled at its
register boundary. Earlier caller execution remains unverified.
The `nexus_gameplay_projection_sh2` CTest uses
`FIRESTAFF_NEXUS_JAPANESE_DM_BIN` and
`FIRESTAFF_NEXUS_GAMEPLAY_PROJECTION_RAM` for the pinned inputs.

A separate initialized-SMPC Ymir cold boot records the gameplay viewport
stores at VDP1 frame 13134. The master SH-2 entered 06025200 from
0602e598 and wrote the center, origin, dimensions and root at
06049af8 through 06049b04. The complete bounded trace contains 163 rows
with zero drops. Its SHA-256 is
`89a3d461bfe5c1c2b5352fc0bf9ebc491f7689c33c3c7402b82c38a833f52e55`.
Set `FIRESTAFF_NEXUS_GAMEPLAY_VIEWPORT_TRACE` to the trace CSV and run
`ctest -R nexus_gameplay_viewport_trace` to check the writer and values.
The same boot's final Work RAM has SHA-256
`4142765782b892dec258901be95a7648bf9bc76ffff753421ee15a2c93812f9c`.
It contains mode two, both dividends at 256 and both scales at -256000.
Set `FIRESTAFF_NEXUS_GAMEPLAY_COLD_PROJECTION_RAM` to this RAM capture
and run `ctest -R nexus_gameplay_projection_cold_sh2` for the independent
bounded SH-2 comparison against the cold-boot state.

Another cold boot traced the read at 060896b4. At VDP1 frame 13134,
the caller was 06025200, returning to 0602e5ee, with both axis arguments
at 256. The register snapshot records the state before the read and
therefore does not directly record the loaded mode value. The final RAM
capture and the separate mode-write trace provide the corresponding state
and writer evidence. Set `FIRESTAFF_NEXUS_PROJECTION_READ_TRACE_DIR` to
the directory containing the read trace and register snapshots, then run
`ctest -R nexus_projection_read_trace`.
An additional boot traced the next ordinary RAM read at 060896c0.
The preceding comparison leaves the loaded mode in R2. At frame 13134,
R2 and the threshold in R3 both equal two, while R4 and R5 both equal
256. The trace identifies the same gameplay caller. The read trace
SHA-256 is
`cffc962cc4d9092e9b1589d80731d7e4846c7e2021101163de5fa70cf2793d25`
and the register snapshot SHA-256 is
`001efe45256edece6828ddeadfb565d3bb33d1de7962e2ec2ed2f058d632fd96`.
Set `FIRESTAFF_NEXUS_PROJECTION_VALUE_TRACE_DIR` to the evidence
directory and run `ctest -R nexus_projection_value_trace`.

The scene texture resource owner can copy an initialized VDP1 allocator state,
load a verified DGN bank and replace it on a level transition. It stages the
release and upload before publishing the new descriptors, VRAM and grid flags.
The binding helper supplies texture-owned fields to the candidate resolver and
rasterizer. The caller still supplies the live resource header, palette base
and other display state. Previously obtained views expire after a successful
load. The retail regression compares the initial and next-level allocations
with the existing loader and checks that a failed upload preserves the old bank.

Level replacement, failed-load cleanup and shutdown retire the viewport's
scene before freeing the DGN. A retired binding stays unavailable until it is
explicitly rebound, including when a new allocation reuses the same address.

The bound viewport calculates the face-sort direction for the current camera
pose. The two SH-2 transforms use the CPU
trigonometry table for light rotation and the scene camera transform for the
final direction. The retail regression compares the result with Ymir's
0x06097070 vector in the initial and turned views. The gameplay profile uses
the source pitch 0x2000, zero roll and the player heading. A caller can supply
an explicit light state for other source profiles. The regression checks both
the default profile and the override against the captured light inputs.

`nexus_v1_gameplay_workspace_create` owns the projection buffers, draw queue,
VDP1 surfaces, texture scratch, scene transforms and output frame. The caller
chooses capacities for the source scene and can retain the workspace across
frames. The retail viewport regression uses this workspace and compares its
output with the independently allocated reference workspace.

### Desktop frame scheduling

The Japanese placement trace contains 99 consecutive player calls at VDP1
frames 1307 through 1405. The desktop scheduler now uses a nominal 60 Hz
Saturn frame clock for Nexus, with fractional milliseconds carried between
ticks. Held movement uses the same cadence. The host speed setting scales
the clock. This is a nominal NTSC host schedule. The trace establishes the
per-frame call sequence and does not establish exact wall-clock timing.

The frame clock regression checks cumulative timing at four speed settings
and verifies the remainder across successive frames.

### Capture-only Gouraud interpolation

The RGBA capture sequence accepts hash-verified VDP1 Gouraud tables.
After validating the source image and palette joins, commands use the shared
Ymir integer scanline stepper and the captured Gouraud table when enabled.
The caller supplies verified single-density state from VDP1 FBCR and VDP2
TVMD. Unsupported stepper state is rejected atomically. The sequence
continues to return `renderer_permitted=0`. Pixel-exact parity for a complete
scene still requires an independent framebuffer comparison.

### Publishing the scene texture bank

`nexus_v1_title_scene_publish_graph` constructs the radius-five title traversal
pool, relocates the retail Structure3 directory and binds the static root in
high work RAM. The caller supplies the allocated addresses and the two
initialized built-in meshes. The real-data test compares the root and all 61
traversal records with Ymir. The directory loader also applies the SH-2 mesh
word and conditional face material relocations. All 19 retail mesh headers
and their face rows are compared with the captured RAM. Built-in mesh
construction remains a separate initialization step.

`nexus_v1_title_scene_publish_grid_meshes` generates the two built-in mesh
headers, floor vertices, face material words and normals from the live grid
and loaded material flags. It emits selected ceiling faces with reversed
winding and normals into the caller's ceiling allocations. The initial title
window has no ceiling faces. The real-data test compares both headers,
484 vertices, 121 faces and 121 normals against Ymir. Set
`FIRESTAFF_NEXUS_CEILING_LEVEL` to the authenticated retail LEV02.DGN to
also verify the 121 ceiling faces and normals from its live grid data.

`nexus_v1_title_scene_publish_live_graph` combines the mesh and traversal
publication in one transaction. It derives the radius-five window from the
live position at `06097088` and checks the supplied allocation ranges for
overlap. The material state and allocation addresses must already be present.

`nexus_v1_scene_load_work_ram` loads the verified DGN texture bank using the
live header, palette base and initialized VDP1 free list. It publishes the
descriptors, the first 32 grid flags, the source counts and the allocator head
to work RAM. The caller establishes the scene boundary and owns both memory
images. Failure leaves both images unchanged.

The title real-data test reconstructs the allocation boundary from the first
captured descriptor and compares all 82 generated descriptors, the counts and
the grid flags against Ymir. The preceding VRAM allocations still require their
own source initialization.

`nexus_v1_title_scene_bootstrap_loaded` composes the initial pose, texture
load and live graph publication in a single transaction. The caller supplies
the preceding allocator state, descriptor prefix, grid flags, VDP1 VRAM and
scene allocation addresses. The program copy covers the descriptor table and
resource counters, so the composition restores the caller's live loader
state before loading the level bank. Failure preserves both memory images.
The real-data test compares the full result with the independently executed
stages. Its initial pose differs from the later captured graph position, so
the graph is checked at the position produced by the bootstrap. This entry
point still requires earlier title allocations.

### VDP1 scene pool initialization

The retail initializer at SH-2 `060830d4..06083198` derives the pool
words and four eight-byte-stride pointer slots from the caller's header and
the VDP1 base at `06095200`. The reset at `06083476..06083492` sets
the free-list head and writes its null link and block count into VDP1 VRAM.
`nexus_v1_scene_pool_layout` computes those fields and
`nexus_v1_scene_pool_initialize` performs the bounded VRAM write.
The caller still owns the active header and reserved VRAM state.

`nexus_v1_scene_texture_resources_create_from_pool` initializes a private
copy of VRAM and derives the palette address from the same layout. A test
loads the retail LEV00 texture bank using the reconstructed title pool header
and checks the resulting palette base and descriptor count. The caller must
establish the active header and reserved VRAM before using this path.
Gameplay installation still uses the verified captured allocator state.

The pinned title work-RAM snapshot verifies all seven pool words, four
pointers and the free head. The title caller at `0601166e..06011674` passes
the header at `060494e8` to the initializer at `060830a8`. The verifier uses
those original bytes. `nexus_v1_scene_title_pool_header` resolves this source
from an already verified `DM.BIN` and checks the caller instructions and
literals. The pointer in R4 is transient. `06095204` is initialized
as a buffer selector and later toggled, so it cannot identify the header.
This title comparison does not establish a gameplay header owner.

`nexus_v1_scene_title_pool_layout_initialize` reproduces the title caller's
work-RAM stores from the retail header. It requires the VDP1 bus base at
`06095200` and preserves the intervening pointer slots. The title bootstrap
sets that platform address and initializes the layout before staging the
terrain. The real-data test compares the resulting fields with the Ymir
snapshot. VRAM allocation and subsequent texture uploads remain separate.
The initializer also restores the header pointer globals and the four table
indices at `0609522c`, `06095234`, `0609523c` and `06095244`. These indices
are checked against the title snapshot in the real-data test.

The bootstrap also initializes the depth accumulator and derives the bucket
shift from the pool count at `060951bc`. `nexus_v1_scene_depth_begin` follows
the word shifts at `060890ac..060890da`. The title test checks the resulting
count and shift against the Ymir snapshot. Traversal must subsequently update
the depth bounds before the renderer context is initialized.
The SH-2 verifier also compares the complete native initialization result for
six pool counts, including the zero and high-bit cases.

`nexus_v1_scene_context_initialize` resets the depth accumulator after
the caller has copied the completed bounds to `060970C8/CC`, calculates
the shift and publishes the renderer pointers. The
`verify_nexus_title_render_context_sh2.py` verifier runs the bounded retail
instructions and compares the complete native RAM result for four depth
inputs. The caller still owns traversal and the bounds-copy boundary.
`nexus_v1_scene_depth_store_endpoints` reproduces the signed lower and
upper selections at `06089E32..06089E8C`. The same verifier checks both
stores against SH-2 using captured bounds and signed edge cases. The live
traversal still supplies the four candidate endpoints.
The verifier also replays the unmodified retail snapshot's two node records
and compares the complete resulting RAM with the native node-endpoint
operation when a native library is supplied.
`nexus_v1_scene_bounds_prepare` implements the local bounds record stores at
`06089EAC..06089FE4`, including the auxiliary metadata and optional base
pointer. The SH-2 verifier compares the stores against three snapshot nodes
and exercises the null-base branch. It relocates output buffers into test
workspace and preserves the source node bytes. Face-group processing and the
subsequent transforms remain separate traversal steps.
`verify_nexus_ymir_bounds_prepare.py` additionally replays all 61 live
source addresses from a hash-pinned Ymir read trace. It compares native and
SH-2 stores using the captured RAM image and register values. The capture
provides source addresses and arguments, while the RAM image is the final
snapshot of the run.

The face flag path applies the matrix rotation without its translation
before calculating the normal code. The selected vertex depth markers zero
and one both produce `0xffff0000`. The
`verify_nexus_scene_normal_code_sh2.py` verifier compares the integrated
operation against `0608EEf0..0608EF94` using 73 index pairs and matrix,
vector and vertex data from the authenticated work RAM snapshot. Index
buffers and output addresses are relocated into test workspace.

`nexus_v1_scene_bounds_transform` executes the point and normal batches
used by the retail traversal. The normal batch sees the transformed camera
vertices, including when its vertex base aliases the point output. The
`verify_nexus_scene_bounds_transform_sh2.py` verifier runs the retail
point loop and normal dispatcher against relocated snapshot records and
compares the complete resulting RAM outside the SH-2 stack. It also checks
the unused second-index path and rejects an invalid selected index without
changing RAM. Matrix-stack composition remains a separate traversal step.
`nexus_v1_scene_context_finalize` copies the completed endpoints or the
saved override pair at `060970B8/BC` into the renderer bounds. The verifier
compares both paths against the retail instructions. Invalid depth bounds
or a shift base outside the supported range leave RAM unchanged.

A separate Ymir `--debug` capture from the Japanese retail save state
records 61 lower and upper endpoint stores. Run
`python3 scripts/verify_nexus_ymir_depth_endpoints.py CAPTURE_DUMPS` to
check the pinned trace files. The read snapshots establish the lower
selection and the first upper candidate. The second upper candidate is
covered by the bounded SH-2 verifier. The capture is retained on trv2 at
`/home/trv2/.codex-scratch/nexus-bound-read-20261221/dumps`.

The bootstrap also executes the bounded viewport stores at
`06010FB8..06010FF6`. The right and bottom bounds are reduced by six
before the signed center calculation. The real-data test compares the
resulting viewport words with the retained title snapshot. The subsequent
viewport mode setup remains a separate operation.
The dispatcher stores its two startup flags at `06011008` and
`0601100A`. The bootstrap also installs the caller's entry state at
`0604BE2C`, which the following branch reads. The SH-2 verifier checks
the flag stores and the captured viewport values.

Source-only title presentation now reconstructs the display layers for
scene presentation as well as the prompt. The retail regression compares
the source-only scene against the corresponding bound display. A separate
host regression changes the live light offset and compares the published
menu with an explicitly bound render.

```sh
python3 -B scripts/verify_nexus_saturn_scene_pool_layout.py \
  <DM.BIN> <title-work-ram-high> <native-library> \
  --relocated-work-ram <scene-combined-work-ram-high>
```

The work-RAM SHA-256 is
`f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39`.
The relocated-code snapshot SHA-256 is
`58fe3672bf632710c980f17615672ef265ebd67f388c89769e377e2100d87fda`.

### Command-buffer flush observations

`scripts/verify_nexus_command_flush_capture.py <evidence-root> <native-library>`
checks the pinned retail instructions and two observed count increments at
`06083f10..06083f22`. It also checks the buffer-reset stores and 146 executed
VDP1 jump/call links from a separate capture. The 132 native texture-command
field checks use inputs normalized from observed stores. The stack link store
was outside the write trace, so its arithmetic is checked using the captured
base only. The captures do not establish independent material selection or
shared command ordering between sessions.

`nexus_v1_scene_flush_plan` projects the bounded command-buffer writes from
`06083ee4..06083f32`. The verifier also checks its address and count arithmetic
using the observed counts and the snapshot's buffer globals. Previous command
control and link values remain caller-supplied. The plan does not submit commands.
`scripts/verify_nexus_scene_flush_sh2.py` executes the bounded retail SH-2
instructions and compares all six writes with the native plan. Two cases use
traced count sums and snapshot globals. One additional case exercises nonzero
pending counts. Previous control and register values are explicit test inputs.
`nexus_v1_scene_flush_apply` writes the three VRAM words to a bus-order image
after checking the prior control word. It leaves the count and stack-link
stores to the caller and does not submit the command list.
`scripts/verify_nexus_post_flush_reset.py` checks the next retail routine and
the observed master-SH-2 count stores from zero through three. Its VDP1 writes
are derived from code because the trace contains work-RAM writes only.

### Native title presentation

The optional title host binding connects a caller-owned verified scene to the
native title RGBA entry points. It checks the Japanese level and DM.BIN
identities and keeps the existing route when no binding is installed. The
caller owns the scene, pose, menu publication and workspace and must detach
the binding before freeing them. The title menu uses the published snapshot.

The prompt adapter overlays the Start sprite on the composed title scene.
The title VDP2 compositor already supplies NBG0. A real-data regression
checks the host menu against the captured title frame and checks prompt
composition against the scene and sprite stages. The prompt comparison
verifies stage integration. It does not establish independent prompt parity.
No live title session is created automatically from game assets alone.

The bounded title VDP2 compositor resolves type-6 sprite priorities through
the priority registers. Sprites win ties with NBG0. Priority 5 uses the sprite
color calculation selector in bits 10–11 and blends against the unmodified
second-screen color. Other priorities use the corresponding opaque or NBG0
color calculation path. Normal shadows use SDCTL and sprite priority, and
the selected signed color offsets are applied after composition. The frame-8037
regression compares the original frame with both Ymir passes and exercises
all eight priority indices, four color selectors, shadows and signed offsets on modified inputs derived
from the captured bitmap. Those modified pixels have no independent emulator
frame reference.

`nexus_v1_title_scene_state_decode` reads the verified title root, camera,
lighting, projection, clipping, depth and material fields from active work
RAM and authentic DM.BIN. It checks the source root and bounded values.
`nexus_v1_title_scene_binding_prepare` checks the light transform and the
descriptor bank against that state, then owns copies of the remap and
descriptors. Call `nexus_v1_title_scene_binding_apply` after moving a binding.
The host helper `nexus_v1_title_host_bind_from_work_ram` connects this storage
to the native presentation path. The caller supplies the live pose and
publication, and keeps borrowed scene resources and work RAM alive. A changed
scene requires a new preparation. The decoder does not establish that an
arbitrary RAM image is the active title scene.

Gameplay session refresh retains the viewport's preceding grid depth when
the source projection parameters are unchanged. A change to the source depth,
projection scales or clipping bounds invalidates that history and the next
render starts from the supplied source state. The owned viewport regression
exercises a repeated refresh and an independently captured movement state.
Refreshing the camera pitch also adjusts the live vertical step by the signed
pitch difference. The source camera Y translation changes by eight times that
difference. The pitched-capture regression checks the translation, repeated
refresh and restoration of the original step. An out-of-range step rejects
the refresh before changing the session.

A pitch or depth change marks the owned viewport frame as pending until it
has been rendered again. Retired bindings reject further view steps. The
viewport depth-step regression covers changes, stationary input and retirement.

With `native_menu` enabled, the host binding stages the reducer's selection
and marker using the authenticated layout and verified descriptor table.
It advances the retained publication and camera after a successful render.
The host renderer does not model a hardware framebuffer swap here. For the
Japanese source, Configuration uses the verified scene with a blank NBG0 layer
and the existing Configuration sprite overlay. The integration test checks
the host and direct presentation paths against each other. Independent
frame-by-frame Configuration parity remains to be established.

`nexus_v1_title_initial_projection_from_dm` reads the initial projection root
word from authenticated DM.BIN. The captured title state confirms this initial
value for the tested session. Runtime writes can supersede it.
`nexus_v1_title_initial_pose_pointers` resolves the initial pose, angle target,
source slot and height pointer from the authenticated zero-index setup path.
The caller establishes that setup ran. Source-object contents remain owned by
the initializer and its caller.
`nexus_v1_title_initial_pose_pointers_apply` performs the four stores after
the allocator returns. It takes the actual allocated slot and checks its
alignment and RAM bounds. The real-data test compares the complete RAM image
after restoring the stores and checks a relocated slot. The allocator and
slot initialization remain separate operations.
`nexus_v1_title_slot_initialize_prefix` performs the bounded stores before
the initializer's first external call. It preserves untouched bytes and uses
the caller's low index byte and angle word. The setup verifier accepts
`--native-library <library>` to compare the complete native RAM image with
the SH-2 slot stores for three caller inputs. Stack writes and external
allocator calls remain outside the native prefix.
The zero-index preparation operation checks the active allocator code and
literals against DM.BIN, resolves the slot and applies the prefix. It leaves
the subsequent external calls and pose-pointer publication to the caller.
The setup verifier compares the resulting RAM with the bounded SH-2 execution
for three angles on two authenticated title captures.
`nexus_v1_title_slot_copy_position` copies the five longwords following the
prefix from the caller's live source into the allocated slot at offset 40.
It requires disjoint source and destination ranges. The SH-2 verifier checks
this copy up to the call at 0601897E. The called routine and its effects
remain separate.
`nexus_v1_title_slot_resolve_height` implements the supported terrain
height call at that boundary. It follows the active level and grid pointers,
checks the selected live height and direction fields against retail LEV00,
and writes the result at slot +56. Other live grid flags may differ from
the disk image. The initial title session applies this operation to its
staged RAM before initializing the camera. The real-data test checks the
captured flat title grid, changed unrelated flags and rejected height changes.
`nexus_v1_title_slot_finish_zero` reproduces the stores after the height
call returns. The SH-2 verifier checks this branch on both title captures.
`nexus_v1_title_slot_initialize_zero` stages allocation, position copying,
height resolution and the final stores as one operation. It requires the
live position source and level, and leaves pose-pointer publication separate.
A Ymir Continue trace observes the shared zero-index initializer at frame 409,
including the terrain-height call and the stores after it. Run
`scripts/verify_nexus_slot_continue_trace.py CAPTURE DM.BIN LEV01.DGN
--native-library LIBRARY` with the retained capture and a native library
containing the title initialization and grid functions. The verifier uses the
observed position words as the caller input and compares the native stores
and terrain result with the trace. A paired Ymir read trace and register
snapshots identify the live source address for the slot. The verifier restores
the observed words at that address for the native comparison. This witnesses
the Continue call path.

`nexus_v1_title_initial_boot_program` loads the authenticated DM.BIN at
`0x06010000` and applies the entry-time BSS clear.
`nexus_v1_title_initial_stage_terrain` stages the complete LEV00 work
section at a caller-owned address. It relocates the header pointers,
reconstructs the 34 S1F slots and their sorted row links, marks the
corresponding grid cells and binds the current-level pointer for the
pose initializer. The model and placement records retain their source
bytes. The real-data test compares the header, grid, row links and slots
with Ymir, checks the source records and runs the pose and scene initializers.
Scene publication rejects allocations overlapping the whole work section.
The live title graph reads floor decorations from the S1F slots, row links
and current grid. It validates link order and rejects corrupt chains before
publishing. The real-data test changes one slot and checks the corresponding
scene node, then checks that a cyclic link leaves RAM unchanged. Other
placement families still use their source decoders.
Title terrain vertices, face normals, material selectors and ceiling admission
now read the live grid and level header. The real-data test changes a live
height and material and verifies their published mesh values. It also checks
that invalid ceiling textures and overlapping allocations prevent publication.
The bound title renderer projects both surfaces from the current work-RAM
grid and ceiling IDs. The source and live projectors are compared using
LEV00 and, with `FIRESTAFF_NEXUS_CEILING_LEVEL`, retail LEV02. A changed
live height is also checked in the projection workspace.

`nexus_v1_title_initial_control` projects the title-mode-zero control
record from 060110E2..0601111E. The record starts at grid coordinates
32,39 with the heading word from DM.BIN. The later camera can move away
from this initial cell. `nexus_v1_title_initial_position` reproduces the
position argument assembled at 06021076..06021090, including the vertical
constant at 06021128. Unwritten stack bytes remain caller-owned.
Run `scripts/verify_nexus_title_start_sh2.py DM.BIN WRAM
--native-library LIBRARY` to compare both operations against bounded SH-2
execution with three retained-byte inputs.
`nexus_v1_title_initial_pose_publish` executes the zero-flag publication
path at 0601F5A0..0601F602, including the coordinate conversion at
0601ABC0 and fixed multiplication at 060873B0. The slot initializer
can overwrite the height and other position bytes before publication.
The original position supplies the vertical coordinate. The caller
supplies the angle and owns the active work RAM.
Run `scripts/verify_nexus_title_publish_sh2.py DM.BIN WRAM
--native-library LIBRARY` to compare the publication stores against
SH-2 execution. The verifier includes the captured title position.
`nexus_v1_title_initial_pose_setup` composes the control, stack
position, zero-index slot initialization and pose publication.
Its caller supplies the live stack address and initialized level.
The function stages all writes and leaves RAM unchanged on failure.
 `nexus_v1_title_scene_initialize_from_start` also applies the title
projection and camera replacement after this setup. It requires the
established scene resources and previous camera translation. The
zero-mode path is checked before any writes are published.
The established title-session path still uses its existing source state
until the startup owner can supply those inputs.
`nexus_v1_title_session_install_start_from_source` exposes the new
zero-mode path to a session owner. The real-data integration test checks
that it renders visible output and preserves the previous session on an
invalid stack address. The initial image has no independently captured
pixel reference yet.
`nexus_v1_title_camera_seed` follows the active pose, height and angle-source
pointers and preserves the previous camera's first translation. It requires
the two pose destinations to alias and the source to be separate. The first
two angles come from the source object at offsets 6 and 16. The third is
retained from the pose. The caller must establish that the supplied work RAM
belongs to the active title scene.
`nexus_v1_title_pose_apply` writes the two pose angles and the intermediate
position into owned work RAM. It rejects overlapping live inputs for the
supported path. The camera setter remains a separate step. The SH-2 verifier
accepts `--native-library <library>` to compare the complete RAM result of
the pose-copy stores against the native implementation.
`nexus_v1_title_camera_apply` executes the replacement path of the camera
setter, retaining the first translation and updating the origin, angles and
order. The same verifier checks the complete RAM result after poisoning the
replaced fields. Other setter paths remain outside this operation.
`nexus_v1_title_scene_initialize` combines projection initialization, pose
copy and camera replacement at the admitted zero-mode boundary. It stages
the changes and checks the resulting camera before publishing RAM. The caller
still supplies the established allocator and loader state. The real-data test
restores the captured image and checks that rejected calls preserve it.
`nexus_v1_title_session_install_initial_from_source` stages this initialization
before installing the owned source scene. The integration test checks the
rendered menu against the authenticated reference and verifies that a failed
initialization preserves the prior session. The caller still supplies matching
hardware and the loader-boundary RAM.
When VDP1 VRAM is omitted, `nexus_v1_title_texture_build` reconstructs the
title bank and shading tables from the retail DGN, DM.BIN and pool layout.
The first descriptor determines the reserved suffix above the bank. Every
generated descriptor must match RAM. Contents of earlier allocations and
command lists remain outside this reconstruction. The integration test renders
the menu using the rebuilt bank and rejects a changed descriptor.
`nexus_v1_title_session_install_initial_from_engine` loads the retail sources
through the active engine file owner and runs the same initialization and
installation path. Its integration test exercises source reconstruction and
preservation of the previous session on an unsupported entry state.
`nexus_v1_title_host_pose_from_work_ram` applies this pose to an admitted host
binding. It rejects the path when the later camera replacement is pending.
The caller also establishes that the earlier pose path executed. The real-data
test compares the resulting pose with the captured camera and tests rejection.
`scripts/verify_nexus_title_camera_sh2.py <DM.BIN> <wram-hi.bin>` executes
the bounded retail pose and camera setter instructions and checks both gate
outcomes against a pinned capture. The replacement argument is an explicit
seed. The external call and historical execution
remain outside this verification.
The separate [Ymir write witness](../../parity-evidence/verification/nexus_title_camera_pose_ymir_20261219/README.md)
observes the title pose caller writing the camera over eight frames. It also
records the source-object read and the earlier title setup store of its
pointer. The bounded setup verifier covers the zero-index allocator path and
the initial pointer stores. A further Ymir capture observes the initial
state read at `0601100E` and the angle store at `060110FC` on frame 6884.
The source branch selects mode 3 for state 2 and mode 0 otherwise.
`nexus_v1_title_host_initial_pose` checks the completed zero-mode setup
against the retail pointers and angle before applying the pose. Its caller
supplies the state from the initial branch and establishes snapshot timing.
Other modes and the live startup state producer remain unimplemented.
The bounded writer trace identifies `0601160A` storing 1 at `0604BE2C`
on frame 6826, before the state read on frame 6884. The value comes from
`06017E30`. The bounded loader tail at `0601F138` checks the low RAM
header and reads its longword at offset eight. The helper
`nexus_v1_title_entry_state_from_loader` resolves this path from a supplied
snapshot. A state of two requires the span addressed by the pointer
reloaded from `060792AC` after the external call.
An invalid header enters a separate unmodeled call. The preceding loader
calls and the live snapshot timing remain unverified.

The state-two call at `06041F6C` is a bytewise memmove. The caller
passes destination `00204000`, source `0020C004` and the length at
`0020C000`, then reloads the state at `00200008`. The bounded
`nexus_v1_title_entry_state_apply_loader` executes this copy within a
complete low RAM image. It rejects lengths that cross the image boundary.
The real-data test uses the captured state-one image and a derived
state-two control to exercise overlap and rejection. The state-two control
does not establish that this path ran during boot.
The independent SH-2 interpreter compares four derived copy lengths with
the native helper using the pinned source and low RAM snapshot.

```sh
python3 -B scripts/verify_nexus_title_loader_copy_sh2.py \
  <DM.BIN> <low-ram.bin> <native-library>
```

The real-data test accepts `FIRESTAFF_NEXUS_TITLE_LOW_RAM` and
`FIRESTAFF_NEXUS_JAPANESE_DM_BIN`. The low RAM snapshot is pinned to the
capture described in the [low RAM witness](../../parity-evidence/verification/nexus_title_lowram_init_ymir_20261219/README.md).
Its final contents do not establish the historical title-read timing.
`nexus_v1_title_host_initial_pose_from_loader` connects the bounded
loader result to the admitted host pose. The caller still owns the
snapshot timing. The real scene projection test exercises this binding
when the low RAM path is supplied.
`nexus_v1_title_host_bind_initial_from_loader` stages scene preparation and
pose initialization together. It publishes the host and scene only after
both succeed. The integration test checks the rejected header and the
authenticated snapshot. The caller must establish the snapshot timing.

The title loader retains the authenticated `TITLE.CG` member alongside the
regional `TITLE.BIN`. Both cached and uncached load paths own and release
their copy. The host menu and Configuration renderers use it when the
caller has supplied no separate `TITLE.CG` span. The real-data loader test
accepts `FIRESTAFF_NEXUS_JAPANESE_TITLE_DATA_DIR` pointing to the Japanese
extracted files.

The real-data state and binding tests accept `FIRESTAFF_NEXUS_TITLE_WORK_RAM`
and `FIRESTAFF_NEXUS_JAPANESE_DM_BIN`. They skip when these inputs are absent.

`nexus_v1_title_scene_initial_constants` reads the initial clipping rectangle,
light vector and depth-bias literal from authenticated DM.BIN.
`nexus_v1_title_initial_projection` reproduces the title caller's projection
setup using the runtime root word at `06049b04`. The original code supplies
the depth limits and scale numerator. Camera, light heading, palette and
command-buffer state remain runtime-owned. The real-data test compares the
initial projection with the captured title state.

Title scene binding checks the active projection mode and, for modes of at
least two, recomputes both scales from the source division before publishing
the scene. Lower modes retain their preceding scales in the SH-2 routine.
The authenticated title binding test rejects altered scales and invalid mode
words without changing the existing binding.

At the initial loader boundary, the host also checks the mode, both dividends,
both scales and both depth limits against the title caller's initialization.
The root word comes from the supplied RAM at that boundary. The real-data test
checks each altered global independently. Later scene updates use the active
projection binding.

`nexus_v1_title_initial_projection_apply` writes those globals into an owned
high work RAM image using the authenticated source and the runtime root word.
The caller establishes the initialization boundary and supplies a separate
immutable DM.BIN buffer. The real-data test restores deliberately overwritten
globals and compares the entire RAM image with the capture. Loader scheduling
and the remaining hardware initialization still require a native owner.

### Capturing Configuration setting writes

The host Configuration controls select the visible left and right options
with the corresponding keyboard directions. Repeated direction input is
idempotent. The reducer tests compare these selections with pointer clicks on
the source-bound option rectangles. The host input mapping still needs a
paired Saturn controller trace for independent timing verification.

Use the Ymir fork with bounded SH-2 memory tracing and an isolated profile
containing the authentic IPL. Prepare and verify a save state with the
Configuration page open and Music selected. The slot and input below are
examples and must match the prepared state.

```sh
"$YMIR" --profile "$PROFILE" --disc "$CUE" --debug \
  --load-state 2 --capture-frames 120 --dump-memory \
  --capture-pad-input 30:a:2 \
  --trace-sh2-writes-begin 0x06000000 --trace-sh2-writes-end 0x06100000 \
  --trace-sh2-writes-frame-range 20:90 --trace-sh2-writes-max-rows 1000000
```

Repeat with an identical profile copy and state, omitting the input for the
control. Retain the dumps separately. Check the trace receipt for dropped rows
and compare CPU and DMA writes. Verify the toggle in a separate screenshot
capture. Repeat with a read trace narrowed to any candidate address.
For persistence, change the setting in an isolated profile, exit cleanly,
and compare its configured backup image against the control. Cold boot the
same profile without loading a state and verify the setting and read path.
SH-2 write traces do not establish backup-bus ownership or setting encoding.

### Owned title render session

`nexus_v1_title_session_install` prepares a title-owned workspace, copies the
verified high work RAM and parent transforms, binds the source scene, and
validates a native menu render before publishing the session. Validation
preserves the initial camera and publication so the first displayed frame
uses the same pose. Failed installation leaves the existing session intact.
The title releases its session in `nexus_title_free`, or it can be detached
with `nexus_v1_title_session_clear`.

The session restores the complete texture bank from the authenticated DGN,
DM.BIN, active descriptors and VDP1 VRAM. It verifies source uploads and
the shading tables against the supplied hardware state. The session copies
the raster, packet and display and owns the restored grid flags.
The scene's source assets and level, DM.BIN, and menu assets remain borrowed
and must outlive the session. The caller must establish the authentic
RAM boundary and supply the matching scene and menu. This interface does not
yet acquire or advance the loader state automatically. The real-data title
scene test checks the session against the authenticated Ymir composition and
checks that rejected installation preserves the active binding.


`nexus_v1_title_texture_restore` returns caller-owned texture resources after
checking the active title state, canonical source identity, descriptor count,
source uploads, free-list ownership and shading tables. The real-data test
rejects modified descriptors, texture bytes and shading tables.

`nexus_v1_title_session_install_from_source` loads and owns LEV00.DGN and
DM.BIN, builds the scene and menu inputs, and installs the validated session.
It requires the verified active RAM, matching VDP1 VRAM, scene and menu raster
state, VDP2 display state, renderer controls and parent transforms. The title
continues to own its loaded menu assets. The real-data test checks the resulting
menu against Ymir and renders after temporarily changing the caller's source
buffers. The debug launcher can install the pinned title capture described below.
A native producer for the changing hardware and loader state remains open.

`nexus_v1_platform_bootstrap_create_ready` runs the owned platform bootstrap
with synchronous software display, local media availability and a software
VBlank. It returns an owner only after the platform view is available. The
retail platform-session test compares both RAM banks, both VRAM banks, the
palette aperture and the VDP1 registers against the stepped bootstrap. The
title scene still requires its traversal bounds and remaining hardware facts
before it can be installed.

`nexus_v1_launcher_platform_bootstrap_ready` reads the three authenticated
resources from the active engine and returns the completed owner. Set
`FIRESTAFF_NEXUS_TITLE_ENGINE_FIXTURE_DIR` in the retail platform-session
test to exercise the engine-backed bootstrap and title installation together.
The test releases the platform owner before rendering the installed title.

### VDP1 raster geometry from command prefixes

`nexus_v1_vdp1_raster_state_from_commands` reconstructs local coordinates,
system and user clipping, and the supported display mode for a contiguous draw
range. It follows command links in the verified prefix and rejects changes in
geometry within the requested range. Initial clipping must come from the same
hardware history when the prefix does not set it. Palette and VRAM ownership
remain unset until source texture restoration verifies them.

The real-data regression uses the Ymir title frame 8043 prefix and the last
preceding system-clip command in the complete trace. It checks the resulting
160,112 origin and 319,223 system clip, and rejects altered links and
interlaced or incompatible display modes. The bounded decoder uses the
[VDP1 register definitions](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p08_10.htm)
and [VDP2 register definitions](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p16_11.htm).

The source scene regression also renders with the command-derived geometry.
Its VDP1 words and composed pixels match the existing source-scene rendering
for the same state. Command ownership indices reflect the traced prefix.

`nexus_v1_title_raster_from_viewport` derives the centered 320×224 title
profile from the authenticated initial bounds and supplied display register
words. The integration test compares the geometry with the recorded title
profile and renders with it. User clipping and command ordering remain
separately supplied. Other viewport and display modes are rejected.

`nexus_v1_title_vdp1_registers_initialize` reproduces the initial VDP1
register stores at 0608D3A6–0608D3D6 and the TVMR shadow update at
0608D41C–0608D42C from authenticated Japanese DM.BIN. It writes the two
shadows in owned high RAM and emits bus-order register bytes. The initial
PTMR value is 2. This models the state after the setup call returns with the
FBCR shadow unchanged. Later framebuffer-control writes still need their own
source-backed transitions before this state can represent a live frame.
The `nexus_title_vdp1_setup_sh2` test executes the bounded register
prefixes against the authenticated code for four mode arguments. Set
`FIRESTAFF_NEXUS_TITLE_NATIVE_LIBRARY` to a shared library exporting the
initializer to compare its register and shadow outputs directly. The
test models the remainder of the setup call as preserving the FBCR shadow.

`nexus_v1_title_framebuffer_transition` follows the mode-two path at
06086FFC with the alternate display path disabled. It uses the pending
operation and the FBCR shadow in owned RAM. When required, the caller's
verified EDSR word determines whether the operation waits or writes FBCR.
The result reports whether the status was read and whether an FBCR write
must be applied. The same SH-2 regression checks six pending/status cases
against the native transition when the native library is configured.
The alternate display path and other modes remain outside this transition.

The staged title initializer also applies the stores at 060116CE–060116DE.
These set the title angle word to 2000, clear the word at 0604BE34 and
clear the scene gate at 0606460C. The intervening word at 0604BE32 is
preserved. The bounded title-angle SH-2 regression checks the stores.
The initializer also binds the five scene pointers copied by
06089052–06089076 from the title's static structure at 0604950C. The
source structure must match the authenticated DM.BIN bytes. The SH-2
regression checks the pointer order.

`nexus_v1_title_session_install_from_engine` reads LEV00.DGN through the
engine's active media source and uses its authenticated DM.BIN cache. It
installs the same owned session from the verified hardware and RAM inputs.
The real-data regression exercises the extracted-file route.

`nexus_v1_title_session_update_from_work_ram` stages a verified active title
snapshot against the installed source and hardware. It requires the same
palette, shading table and root, and the binding verifies the material
descriptors. The supplied menu is rendered before the new RAM and pose are
published. A rejected update preserves the previous session. The real-data
test compares an update from the Ymir camera capture to the first-frame capture
with a fresh installation from that first-frame capture. Earlier captures
without the required menu descriptors are rejected.

### Debug title capture

Set `FIRESTAFF_NEXUS_TITLE_CAPTURE_DIR` to a directory containing the pinned
Japanese `wram-hi.bin` and `vdp1-vram.bin`, and launch with `--debug`.
The RAM is from the title camera evidence and the VRAM is from the verified
title texture evidence. The loader checks both identities and the title
session validates the texture and shading joins before publishing the scene.
The capture installer derives the scene clipping and local coordinates from
the authenticated program and captured work RAM. The platform regression can
also exercise this path with `FIRESTAFF_NEXUS_TITLE_CAPTURE_DIR` set alongside
`FIRESTAFF_NEXUS_TITLE_ENGINE_FIXTURE_DIR`.
An invalid configured capture rejects startup. Normal launches do not read it.

The debug session reconstructs title layers from retail assets and supports
the native menu, selection marker, configuration and prompt. The source
camera is held at the captured pose. Automatic camera animation and native
loader timing remain unimplemented.

The owned session caches the last native menu or configuration frame while
the input camera, visible settings and marker frame remain unchanged. Cache
hits restore the resulting camera, window and menu publication alongside the
pixels. A successful work RAM update invalidates the cache. Borrowed source assets must remain
immutable for the session's lifetime. The retail M11 integration test compares
cached output with direct source rendering before and after a RAM update and
checks that an inactive menu cannot reuse a cached frame.

The real-data title scene test compares the installed capture source against
the existing source-rendered reference across the complete RGBA frame.
The M11 integration test exercises the menu, configuration, pointer selection
and New Game when this directory is configured.

### Debug gameplay handoff through M11

With `FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR` pointing to the pinned
`new-game-control` capture and `FIRESTAFF_NEXUS_DATA_DIR` pointing to retail
media, `nexus_v1_m11_retail_title_menu` exercises the debug launcher through
both keyboard and mouse New Game input. It checks source-scene readiness
and camera movement after entering the dungeon. This validates the captured
first-level handoff. Normal startup still requires a live scene producer.

### Cold-boot New Game view cross-check

A separate Japanese retail cold boot on TRV2 scheduled the BIOS date inputs,
Start at capture frames 7000, 9000, 13000 and 15000, and A at 15505. The
16000-frame run saved Ymir slot 7. A rendered 60-frame replay of that slot
produced a PNG byte-identical to the retained `new-game.png` reference
(`8ede95f1fd777eda69ebcfc91d0268194e501f145306eb1fc2971ed0113a2274`).
The profile and trace remain on TRV2 under
`/home/trv2/.codex-scratch/nexus-24h-20261216/ymir-cold-new-game-stat-v2-20261219`.
The saved state SHA-256 is
`07afb3c93c67fb503c02d494814f8f9729da2873508c793222aa01e3421a865f`.

The bounded write trace reports 2,218 rows and zero drops. Its selected
window contains clock increments, but no champion records or clock reset.
The saved Work RAM has party count zero. This confirms the initial view and
leaves party initialization and the normal-mode stat clock handoff unverified.

A second replay of slot 7 runs 2,200 frames. The retained write trace
contains one increment of the elapsed clock at 06080958 per frame, from
the call at 06010D7C. The party count is zero, so the party-stat branch
at 060366F8 is skipped. The accumulator and countdown remain zero. This
checks the empty-party startup state and does not establish timing after
champions are selected.

The replay is retained on TRV2 in
`ymir-cold-clock-replay-20261219/dumps` under the scratch directory above.
Run `ctest -R nexus_cold_game_clock` with
`FIRESTAFF_NEXUS_COLD_CLOCK_DUMP_DIR` pointing to that directory and
`FIRESTAFF_NEXUS_DATA_DIR` pointing to the retail corpus.

### Independent execution of the initial VDP2 setup

`scripts/verify_nexus_title_vdp2_init_sh2.py` executes the authenticated
Japanese retail DM.BIN initialization on a big-endian SH-4 user emulator.
It requires QEMU's `qemu-sh4eb` and the SH-4 GNU assembler and linker. Supply
the private DM.BIN and a writable scratch directory with sufficient space.
For comparison, optionally supply the authenticated title HUD work RAM.

```sh
python3 scripts/verify_nexus_title_vdp2_init_sh2.py /path/to/DM.BIN \
  --scratch /path/to/private/scratch --compare-ram /path/to/title-hud-wram.bin
```

The harness uses ordinary mapped memory for hardware and a live stack for
the original memory and VDP2 initializers. It skips asset loading and VDP1
synchronization and replaces the VBlank wait with a NOP. The temporary
executable contains retail data and is removed after execution. Keep the
scratch directory private. The comparison covers only the four transferred
register banks and reports eleven differing words at the retained title
witness. These differences require later title setup. The check cannot
establish hardware timing, resource loading, or a complete boot sequence.

The harness also executes the original normal-background enable and disable
functions for all four layers. It checks the resulting BGON and priority
words against the source configuration at 0604B94C. The native
`nexus_v1_vdp2_scene_project_normal_display` projects these two fields into
a register image. It leaves other screen configuration and work-RAM
bookkeeping to the caller. It is not yet a complete title initialization
path. The paired real-data shadow test checks the native projection on four
authenticated captures.

The same harness executes the NBG0 format setup with both the initialized
configuration and deliberately varied diagnostic inputs. The native
`nexus_v1_vdp2_scene_project_nbg0_format` projects CHCTLA, PNCN0 and the
NBG0 portion of PLSZ from the live configuration at 06080AF8. It preserves
other fields. This projection covers the format fields only, and still
requires the remaining map, scroll, cycle and display state.

`scripts/verify_nexus_vdp2_nbg0_format_sh2.py` additionally compares 444
NBG0 format projections with retail execution, including individual source
bits, mixed configurations and mode flags. Run it through the
`nexus_vdp2_nbg0_format_sh2` CTest with the retail DM and QEMU configured.

The corresponding `nexus_v1_vdp2_scene_project_nbg1_format` projects the
high byte of CHCTLA, PNCN1 and the NBG1 plane-size bits from the live
configuration at `06080b44`. It preserves the other register fields.
`scripts/verify_nexus_vdp2_nbg1_format_sh2.py` compares the native projection
with the retail formatter executed under QEMU for 444 cases, including
individual source bits, mixed configurations and mode flags. All four layer
verifiers share `scripts/verify_nexus_vdp2_format_sh2.py`. The CTest
`nexus_vdp2_nbg1_format_sh2` accepts
`FIRESTAFF_NEXUS_JAPANESE_DM_BIN` and optionally `FIRESTAFF_NEXUS_SH_QEMU`.
The projection does not initialize the map addresses or display timing.

`nexus_v1_vdp2_scene_project_nbg01_maps` supplies the NBG0 and NBG1
map bank and plane addresses. The title normal-display handler uses the same
projection when updating its owned register shadow. The SH-2 verifier
`scripts/verify_nexus_vdp2_nbg01_maps_sh2.py` checks 480 combinations of
configuration fields and register seeds. Its CTest is named
`nexus_vdp2_nbg01_maps_sh2`.

`nexus_v1_vdp2_scene_project_nbg2_format` projects CHCTLB, PNCN2,
the NBG2 plane size and map bank fields, and the four map registers from
the live configuration at `06080b90`. The map selection follows the retail
configuration's bitmap and pattern conditions. The SH-2 verifier
`scripts/verify_nexus_vdp2_nbg2_format_sh2.py` compares 444 cases, including
individual source bits, mixed values and mode flags. The CTest
`nexus_vdp2_nbg2_format_sh2` uses the same retail data and QEMU settings.

`nexus_v1_vdp2_scene_project_nbg3_format` projects the corresponding NBG3
fields and map registers from `06080bdc`. Its SH-2 verifier covers 444
cases with independent source bits, mixed values and mode flags. The CTest
is named `nexus_vdp2_nbg3_format_sh2`. These format projections still require
the live display state and source-owned VRAM for composition.
The title normal-display handler shares the format projection code for
NBG0, NBG1 and NBG2 and publishes the resulting fields to its owned shadow.
The retail title-display verifier compares the complete work-RAM result for
both enable states and three register seeds per layer.

The initial mode-zero title call at 06040150 supplies the scale at 06040384
to both NBG0 axes. `nexus_v1_title_initial_nbg0_zoom` reads that value from
authenticated DM.BIN and projects the reciprocal and associated control bit
into a bus-order register image. The SH harness executes the original caller's
zoom operation with seeded registers. Its division helper is replaced with a
checked calculation for this specific input because Linux user mode does
not provide the Saturn's SH-2 division unit. The title witness represents a
later zoom state. The caller must establish the initial mode and timing
before applying this projection.

The title compositor samples NBG0 using the hardware's 8.8 zoom increments
with zero scroll. Its real-frame test checks the initial reciprocal and an
asymmetric diagnostic against the independent NBG0 bitmap decoder using
authenticated Ymir VRAM and sprites. The zoom values are deliberately
varied for this test. The retained frame itself uses unity zoom.

The title zoom tick at `0604087A..060408D4` writes the reciprocal zoom
and centered NBG0 scroll using the incoming scale, then subtracts 48 times
the tick count and clamps the scale to 1.0. The bounded implementation
accepts scales from `0x10000` through the retail initial `0x18200`.
`scripts/verify_nexus_title_zoom_tick_sh2.py` executes the original
instructions under QEMU with a checked replacement for the Saturn division
helper. It checks initial, intermediate, unity and clamp cases. The title
compositor now samples the resulting scroll as well as zoom using the
hardware's 8.8 precision. Its real-frame test also exercises a diagnostic
fractional scroll across the bitmap boundary.

The tick can also be applied to an owned high-work-RAM image with
`nexus_v1_title_zoom_tick_apply`. This updates the source scale, VDP2
shadows and display dirty state for the existing shadow-based renderer. The
QEMU harness checks the write range and display control values, including
pre-existing dirty values. The caller still establishes the active title
state and tick count.

The original camera gate at `0604085A..06040860` is checked before the tick.
The signed word at offset two of the object pointed to by `06064564`
skips the zoom when it exceeds 36. QEMU checks 36, 37 and a negative
word as well as the zoom arithmetic. The caller establishes the initialized
display flag.

The following title transition at 060408D6..060408F8 reads the same
camera word and tests it against 32 and the gate at 06082D18 against one.
On the supported zero-R13 path it selects state 2 and clears the two source counters.
`nexus_v1_title_zoom_step_apply` combines this with the preceding zoom
write. The original instructions are checked by
`scripts/verify_nexus_title_zoom_transition_sh2.py` at both input and
gate boundaries. The subsequent state processing remains unimplemented
by this helper.

The bounded state-two step at 060408FA..060409B8 reproduces the source
countdown, counter, state and word stores. It returns an ordered plan of
external display and sound calls. The caller must execute these effects and
ensure their state dependencies are satisfied. The plan does not emulate
those routines. `scripts/verify_nexus_title_state2_sh2.py` runs the original
branch code with call-recording stubs and checks both RAM stores and call
arguments. Cases cover pending and expired timers, state changes, word wrap
and signed sound arguments.

The original state-two display calls include sprite priority reset and
clear operations. `scripts/verify_nexus_title_sprite_priorities_sh2.py`
checks their shadow writes under QEMU. The reset uses the source order
1, 2, 3, 0, 5, 4, 7, 6 in bus byte order.

The state-two sprite priority and normal display operations have bounded
native implementations. The normal display helper accepts the two verified
retail layer configurations with VRAM mode zero and priorities through seven.
It updates the display shadows and dirty flags. Other configurations are
rejected before any writes.
`scripts/verify_nexus_title_normal_display_sh2.py` checks the original
enable and disable routines against seeded work-RAM images for both layers.
The caller must still execute the remaining planned effects in source order.

The state-two fade initializer supports the two observed calls, mode 3 for
32 ticks and mode 4 for 8 ticks. It writes the initial fade descriptor and
color-offset A shadows. The original routines were executed under QEMU
with two different seeded shadow images by
`scripts/verify_nexus_title_fade_sh2.py`. The fade tick and audio call remain
separate.

The active fade descriptor advances in steps of minus 32, minus 4 or plus 8
for the observed profiles. The native helper updates the color-offset shadows and
clears the mode at the target. It requires the other fade controls to be
inactive. The following sprite update at 0603EBF0 remains a separate effect.
`scripts/verify_nexus_title_fade_tick_sh2.py` checks the original descriptor
path with that sprite call stubbed, including both completion boundaries.

`nexus_v1_title_state2_apply` stages the state-two stores and supported
display operations together. It publishes the work RAM only after every
operation succeeds. The result carries a pending MAPD index for the caller
to upload to NBG1 VRAM. The active fade can subsequently be advanced with
`nexus_v1_title_fade_advance`.

The map transfer resolver follows the loaded pointer table at 06082D08.
For the five observed indices it validates the 64x28 dimensions and returns
the borrowed 7168-byte tilemap and VDP2 destination 25E5C000. The SH verifier
checks the original transfer arguments against the captured RAM for all
five indices.

The owned title session applies the map upload when stepping state two.
The remaining map bytes are preserved. A rejected callback or failed render
leaves both the work RAM and the map unchanged. The real-data tests exercise
the upload and the fade transition.

State three waits while the fade descriptor has a nonzero mode. When the
fade completes, `nexus_v1_title_state3_step` stages state 12 and returns
the three TITL resource regions followed by the source calls in order. The
caller must complete the resource loads and other effects before publishing
the staged RAM. The SH verifier checks the original call order and arguments
with external routines stubbed. The final fade uses mode 3 for 4 ticks,
which is also covered by the fade initializer and advance verifiers.

State twelve advances the signed 32-bit timer and requests outer state eight
when the timer exceeds 1800. Before timeout, confirmation bit 0800 selects
state four. When the pending longword is zero, the source probes the input
service and conditionally calls its companion before the two final calls.
The native step returns these effects in source order. The caller supplies
the probe result and must deliver the effects. The SH verifier checks the
timer, branch, stores and call order with external routines stubbed.

State four also advances the signed timer and requests outer state eight
after 1800. It retains the inner state. The SH verifier covers the gate,
timeout and signed wrap cases. Both steps can publish their RAM through the
owned title session after render validation. The real-data M11 test exercises
confirmation followed by timeout. The source effects and host input loop
still require runtime integration.

The owned frame dispatcher reports `outer_handoff` when the source writes
outer state eight at 06064634. Further frame calls preserve RAM and report
the pending handoff until the host supplies the next source state. The
platform session regression checks the timeout and repeated dispatch.

The NBG0 title bitmap builder now resolves the four TITL records through
the authenticated TITLE.BIN directory. Each transfer uses the PP dimensions,
skips the 512-byte prefix and copies packed rows to the source region's
coordinates at a 512-byte destination stride. The incremental
`nexus_v1_title_nbg0_copy_titl` entry point preserves other bitmap bytes and
rejects invalid regions before writing. The full builder uses the same
resolution and copy path. The real-data test compares both paths against all
131072 NBG0 bytes in the Japanese Ymir endpoint, including the later
921-byte transfer. The state-three resource events can use this operation once
the live display state is wired to the title dispatcher. Transfer timing and
the remaining external calls still need that integration.

The owned title session now retains its NBG0 bitmap. State three applies
the three TITL transfers to a staged copy and validates the resulting render
before publishing the bitmap and work RAM. The remaining ten external calls
are returned in source order for the caller to execute. The M11 real-data
test exercises the transition and checks its state and remaining calls.
The host input loop and the remaining external effects still need wiring.

State three's first sound call fills the 24-byte descriptor at 06082D3C
and queues an eight-byte command in the first free of 64 entries at
060792EC. The owned session performs this operation after the TITL copies.
A full queue retains the descriptor and returns the original error log call
before the remaining effects. The SH verifier checks the first, middle,
last and full queue cases, including the error log arguments. Queue
consumption and audio playback remain separate.

State three also applies the sprite-priority reset, NBG0 enable, NBG1
disable and unit NBG0 zoom in source order. The normal-display projection
checks the captured map addresses and uses the live title configuration.
The SH verifier accepts the authenticated work-RAM capture through
`--work-ram`. The VDP2 verifier covers the unit zoom through
`--unit-zoom`. Five external calls remain in the returned plan, with an
additional diagnostic call when the sound queue is full.

The following state-three scroll reset writes zero to the two NBG0
scroll coordinates and selects register bank four. The SH verifier checks
the complete work-RAM effects with four dirty-word values. Four external
calls remain, plus the optional sound-queue diagnostic.

State three initializes the NBG1 map at VRAM 0x5C000 with 4096
big-endian pattern names and clears 64 bytes at 0x20000. The owned
session publishes the map with its bitmap after render validation.
The SH verifier checks both written regions and the untouched gap and
boundaries. Three external calls remain, plus the optional sound diagnostic.

The state-three VDP2 color-control call now updates the control word,
ratio byte and transfer flags in the owned session. The SH verifier checks
all work-RAM stores for three initial register patterns. Two external
calls remain, with the optional sound diagnostic.

The state-three sound cancellation clears the matching command byte in
each of the 64 active sound entries. The SH verifier checks matching and
nonmatching entries. The session also applies the final mode-three,
four-tick fade initializer. All state-three effects are now applied, with
only the optional sound-queue diagnostic returned to the caller.

The owned session exposes one fade frame through
`nexus_v1_title_session_advance_fade`. It stages the four sprite animation
descriptors and the fade update before validating the rendered scene.
The sprite verifier executes the original instructions with active, delayed,
inactive and completed descriptors. Frame pointers are restricted to aligned
work-RAM ranges outside the descriptor table. The caller still schedules
this operation and delivers audio transport effects.

The owned session advances an existing fade and its sprite animation when
stepping states two, four and twelve. State three advances them while waiting
for its fade to finish. A fade initialized by a state handler begins
advancing on the next step. Callers must avoid separately advancing the same
frame. The real-data M11 test checks the state transitions and fade values
with diagnostic counter values. Live runtime scheduling and audio transport
still require integration.

The owned session can resolve a title map index with
`nexus_v1_title_session_map_transfer`. The returned tilemap borrows the
current work RAM and expires on the next session update. M11 verifies the
source address, length, destination and rejection of an unsupported index
against the retained retail data.

The title compositor now accepts the NBG1-only interval with cleared
sprite priorities and the title background priorities. It uses the existing
VDP2 priority, color calculation and offset implementation with the
source-owned tile map and character bytes. The session rejects an enabled
NBG1 layer when its map has not been supplied.

M11 checks the state-two switch using the initial map and after state three
publishes it again, and verifies the resulting back-screen color. The frame-8037 real-data test
projects the title registers over captured VRAM and checks visible
characters against the independent NBG1 decoder. It also checks rejection
of unsupported sprite priorities. This projection is a diagnostic test.
The retail VDP2 initializer at 06037BD8 calls 060380BC for layer one before
the title state machine. The owned session now initializes the NBG1 map at
installation. The SH verifier `verify_nexus_title_initial_nbg1_sh2.py`
seeds dirty VRAM and checks the original routine's 4096 pattern names and
64-byte character clear. Full cold-start scheduling and audio delivery
remain integration work.

### Initial memory arenas

The retail memory initializer at 060281C2 writes the two low-work-RAM
arena headers and the high-work-RAM allocator globals before its file
loading calls. `nexus_v1_memory_arenas_initialize` reproduces this prefix
with bounded, separate memory images. The source stores arena sizes in
eight-byte units. The later allocation and file-loading calls remain
separate integration work.

`scripts/verify_nexus_memory_arenas_sh2.py` executes the original prefix
with dirty headers and globals and compares the native result for two
layouts, including a size that is not a multiple of eight. It also checks
that overlapping arenas leave both images unchanged.

The allocation routine at 060281F4 now walks the source circular free list,
splits from the end of a block and retains the arena cursor. The node's
eight-byte header is included in the requested allocation. The native
implementation rejects malformed lists and invalid requests before writes.
The SH comparison covers both arenas, rounding, an exhausted request and an
exact fit. The free routine at 0602825A reinserts nodes and coalesces adjacent
blocks. The comparison frees allocations in both arenas and verifies the
resulting lists and subsequent allocations. The file loader remains to be
connected to these operations.

### Owned title scene and zoom

The owned title session can render its source scene without menu sprites.
It reconstructs VDP2 memory from the retained title bitmap, character data,
palette, back table and NBG1 map, then renders the VDP1 scene into that
display. The live work-RAM shadows control the display registers.

`nexus_v1_title_session_step_zoom` applies the verified zoom and transition
to staged work RAM and publishes it after scene validation. Input above 36
skips the zoom. M11 exercises the skip, zoom, transition and failure path
using diagnostic input on the retained retail scene. The caller still owns
the active source state and frame scheduling. The retained bitmap represents
the frame-8037 endpoint, so this does not establish cold-start timing or
pixel parity for the earlier zoom frames.

The owned session also dispatches source states 2, 3, 4 and 12 through
`nexus_v1_title_session_step_frame`. The original checks these handlers in
reverse order. The dispatcher therefore handles a transition to a higher
state on the next frame. It returns pending sound and external effects to
the caller. The M11 retail test exercises the dispatch for each supported
state, including a fade wait. Zoom, other states and delivery of external
effects still require scheduling by the caller.

`nexus_v1_title_session_step_zoom_frame` combines the admitted zoom branch
and the immediately following state-two check in one staged update. The
state-two check also runs when the camera gate skips zoom. The M11 test
checks a transition that executes the first state-two display effects in
the same frame. The caller must establish the active branch and deliver the
returned sound command.

The source dispatcher loads its state word from 06082D18. The word at
06082D0C holds the menu selection. The owned session and the SH comparisons
use these separate locations. State zero now exposes its direct stores and
nine ordered external calls through `nexus_v1_title_state0_step`. The caller
still needs to execute those calls and establish their effects before
publishing the staged state.

The fade implementation also supports the observed mode-one, duration-two
profile. Its signed color offset advances toward zero. The SH tick comparison
checks the first step and completion, and the native test checks the
corresponding RAM writes.

The first state-zero call, 06024248, resets the event queue cursor and count.
Its pending pointer and associated owner are cleared only when the pointer
is nonzero. `nexus_v1_title_event_queue_reset` applies these direct stores.
The caller still owns the subsequent 06023CD8 call with stack argument
06046CA8. The SH comparison covers both pending-pointer branches.

`nexus_v1_title_state0_apply` executes the state-zero stores and call
callbacks in source order on staged RAM. The SH comparison checks the RAM
at each call boundary and verifies that a failed callback leaves the
original RAM unchanged. Callbacks still own the resource and hardware
effects and must keep their changes within the staged image.

The owned session dispatches state zero through
`nexus_v1_title_session_step_frame_with_calls`. It applies the fade, normal
background configuration, initial zoom and color ratios locally. The caller supplies the
remaining resource, queue, sound and hardware operations. The M11 test uses
retained resources and records those calls as diagnostic inputs.
The SH comparison for 06085E94 checks the selected ratio and dirty-flag
stores against three initial shadow values.

The session also prepares the six-word title sound record at 06082D3C
before requesting dispatch 21 through 0602075C. The SH comparison verifies
the record stores with the dispatch stubbed. The owned session now executes
the admitted dispatch and queues its packet in the transport table.
For dispatch 21, `nexus_v1_title_initial_sound_packet` reconstructs the
eight-byte packet passed to 0601FB3A. The SH comparison checks the packet
against the original handler with the transport stubbed. Invalid records
leave the output unchanged.
`nexus_v1_title_initial_sound_enqueue` writes the first free FFFF slot at
060792EC. The SH-4 diagnostic also executes the retail queue routine for
slots 0, 17 and 63 and a full queue. The session returns the source error
report to the host when the queue is full. Audio device delivery remains
separate from this work-RAM operation.

The native `nexus_v1_title_transport_pack` reproduces the 06021582 scan of
the 64 transport slots. It omits FFFF words and records with byte two equal
to 09, preserving the order of the remaining eight-byte records. The
SH-4 comparison executes the retail routine with empty, initial, mixed and
full queues and checks its descriptor count, byte length and output bytes.
The host interface rejects insufficient capacity without changing outputs.
Delivery and subsequent queue ownership remain outside this helper.

The title compositor now admits the initial simultaneous NBG0 bitmap and NBG1
tilemap, with source sprite priorities. It accepts sign-extended color-offset
words and ignores the low eight bits of the NBG0 fractional scroll registers
when sampling. The frame-8037 test checks the dual-layer profile and equivalent
signed offsets using a diagnostic projection over captured data. Full cold-start
pixel parity still requires the resource calls and a matching emulator capture.

The separate VDP2 clear helper reconstructs 06023080 from the active
060795B0 descriptor. It clears width bytes per row using the descriptor stride
and signed offsets. The source loop includes the final row. The SH comparison
checks the captured profile, a displaced rectangle and a single longword
against the complete VRAM image. Invalid descriptors are rejected before any
write. Session integration still requires staged ownership of VRAM effects.

The first 0603F644 transfer now has a native implementation for the active
512-byte NBG0 descriptor. It resolves the authenticated TITL zero record and
uses the descriptor's signed offsets with the source coordinates of eight.
The retail routine overwrites the allocator return before calculating the
destination. The SH verifier varies the stubbed allocator return and descriptor
offsets and compares the entire VRAM image. The allocator's side effects
remain caller-owned. The helper is available for staged session integration.

The owned state-zero session now stages the observed NBG0 clear and initial
TITL transfer in a separate VRAM image. It publishes the retained bitmap only
after render validation succeeds. The callback still receives both boundaries
and owns allocator bookkeeping, queue and sound effects. The session admits
the captured 512-byte-stride clear descriptor. Other clear profiles require
a persistent owner for the affected VRAM regions. M11 exercises this path.

State zero also applies the queue cursor, count and pending-pointer reset.
The retained start image has the sound-service flag at 0604BE24 cleared.
The retail 06023CD8 returns immediately in this case, as checked by the SH
comparison without a stub. An enabled service still invokes the caller's
queue callback. M11 checks the reset and rejection of a failed transfer before
the session publishes its staged RAM.

The frame dispatcher accepts the signed camera word alongside the button
mask. It schedules state one through the zoom gate and the immediately
following state-two check. Other admitted states use the existing dispatcher.
M11 covers the skipped zoom, transition and next frame. The host still
delivers external effects and button and probe results.

`nexus_v1_title_session_step_frame_from_work_ram` resolves the camera word
from owned WRAM. The source loads the pointer at `06064564` and reads its
second word at both gates. Invalid or unaligned pointers reject the frame
without publishing changes. The platform-session regression compares the
owned dispatch with the explicit-word dispatch on the complete RAM image.
The SH-2 transition verifier checks the original pointer and gate opcodes.

The source sound request table at 06079B50 has 64 eight-byte entries.
The native query and append helpers reproduce 0602DAE0 and the supported
16-bit-value path of 0602D650. The SH verifier checks first, middle, last
and full table cases, including the query return and all table bytes.

The configuration handler now covers title states 9 and 11. State 9 follows
the retail sound-queue guards, timer, editing flag and option row. State 11
handles the sprite priority change, queued sound requests and the transition
to state 4. The caller supplies the 06034EBA rendering operation before the
staged RAM is published. The SH verifier compares the full non-stack RAM
image across timer, queue and option cases. M11 covers the session transition
and callback failure rollback.

State 10 now waits for command 86 to leave the sound queue, clears the
option and sprite priority, queues command 85 and selects state 9. The
renderer callback receives command 19's selected record. The SH verifier
also checks the timer reset and the waiting path. M11 checks callback
failure before publication.

The title compositor now uses the live NBG0 priority register, including
priority zero during state 10. The captured frame test varies all eight
priority values against a retail bitmap pixel and a sprite of priority three.
The original frame still matches all 71,680 Ymir pixels.

State 5 waits for the fade word to clear and stages the transition to state
6. Its callback owns the two sound initialization calls. The native path
restores sprite priorities, enables NBG0–2 and initializes the fade. The
disabled sound-service profile is required for queue scheduling. The SH
verifier checks the complete work-RAM transition with the sound calls stubbed.
M11 checks callback order and rollback.

`scripts/verify_nexus_title_display_sh2.py` compares enabling and disabling
each of the three backgrounds with the retail routines using three shadow
register seeds. NBG2 priority uses PRINB. The NBG0 bank selection also
reproduces the retail division diagnostic and VDP dirty flag. The title
composition path accepts the three enabled normal backgrounds and reports
NBG2 pixels separately. Full title-frame parity still requires matching VDP1
and VRAM ownership.

NBG1 and NBG2 plane decoding now accepts all priority values. Composition
applies the live priority separately. The authenticated Ymir frame-300
probe verifies that changing NBG1 and NBG2 priorities leaves their decoded
pixels intact.

State 7 waits for the fade to complete, then returns to state 0 and queues
the retail sound packet for command 32, argument 39. The native path
requires the original sound routines and an available packet slot.
The SH comparison executes the original sound dispatch and queue copy,
including the last free slot. A full queue is rejected atomically.

State 6 waits for at least two sound-transition entries and a completed
fade, resets the event queue and initializes fade mode 2 before state 7.
The SH comparison covers signed counts, fade waits and the outer-state
variation with the original fade routine executing. Fade initialization
also covers mode 1 with duration 4.

The normal-background map initializer now models the retail 060380BC writes
to VDP2 VRAM. NBG0 clears 256 character bytes and 0x1000 map bytes. NBG1
and NBG2 each clear 64 character bytes and fill 0x4000 map bytes with
big-endian longwords. The title session retains the NBG2 map and supplies it
to both scene and menu composition. The default session starts the map from
zeroed storage, so preceding VRAM contents still need independent validation
for full boot parity.

`scripts/verify_nexus_title_normal_map_sh2.py` compares the entire 512 KiB
VRAM image against the original routine for all three layers and three initial
patterns. Supply the authenticated Japanese DM.BIN, a scratch directory,
QEMU SH-4, SH binutils and a C compiler. M11 exercises the retail title,
menu and New Game path with the retained map.

The same verifier also compares the complete 06038108 initialization. Its
fourth map fills 0x1000 bytes with 0x0f00 words and clears 32 bytes at
0x7e000. The complete initializer is available for future VRAM reconstruction.
The current title session retains the first two tile maps and reconstructs
the back screen separately.

NBG0 composition now follows Ymir's per-character priority rule. SFPRMD
selects the mode, PRINA supplies the upper priority bits, and BMPNA supplies
the low bit. The bitmap decoder accepts all PRINA values. The frame-300
probe checks equal output for priority pairs when BMPNA bit 5 is clear, and
the frame-8037 test still matches all 71,680 reference pixels.

Title composition also accepts normal-layer masks 0, 4, 5 and 6 through
the priority stack. The frame-300 test checks each enabled layer against
the authenticated capture, and M11 exercises the corresponding session
dispatch. The stack accepts live priority registers for all eight masks.
Other VDP2 modes remain subject to the existing profile checks.

For NBG0-only frames, the title scene first tries the bounded bitmap path.
If its fixed sprite or back-screen constraints reject the state, the title
scene can use the validated priority stack. Both paths match every pixel of
the authenticated frame-8037 reference. A changed sprite priority is also
checked for admission by the stack.

Configuration rendering now receives the session's NBG1 and NBG2 name
tables. It validates their sizes before rendering. M11 checks the configuration
transition and rejects malformed map spans without publishing pixels.
Callers without retained maps reconstruct the initial tables from the
authenticated retail initialization. M11 compares that reconstruction with
the retained session maps at the tested configuration boundary.
The prompt adapter also initializes the retail maps when it reconstructs
display memory without a supplied VRAM image. M11 exercises this path.

Complete map initialization validates the retail DM identity and all three
normal-layer configurations before writing VRAM. It performs the same ordered
writes without allocating a second VRAM image. The real-data regression checks
that corruption of any layer configuration leaves VRAM unchanged. The SH-2
comparison checks the complete VRAM result with three initial byte patterns.
Source-only scene, menu and configuration rendering now start from that
complete initialized VRAM state before applying the retained title data.
The retail M11 startup and menu regression passes with this reconstruction.

The session advances an active fade while states 5, 6 and 7 wait. It retains
each intermediate frame before dispatching the state handler. The fade tick
also supports the mode-1 duration-4 and mode-2 duration-8 descriptors used by
these transitions. The SH-2 tick verifier covers initial and completion steps
for both profiles. M11 checks the waiting frame and the state 6 and 7 exits.
Sound queue consumption remains dependent on the audio service.

State 12 can execute its ordered effects through the frame dispatcher when a
callback is supplied. The selection store for argument 18 and the queue reset
with the sound service disabled are applied locally. Other effects are passed
to the callback on staged RAM. Without a callback the dispatcher returns the
original effect plan. The SH-2 verifier
`scripts/verify_nexus_title_state12_effects_sh2.py` compares the two local
operations with the retail instructions. M11 checks callback failure rollback
and successful publication of the selection and queue stores.

The frame dispatcher accepts state-two map uploads and the state-three
full-queue diagnostic through its optional callback. Both run against staged
RAM. A rejected callback leaves the owned session unchanged. Without a callback,
the state-two map upload is applied locally and the state-three diagnostic
plan remains available to callers. The map callback observes the subtracted timer and
previous selection, as in the retail SH-2 routine.

The state-two and state-three SH-2 verifiers compare native control stores and
ordered requests with execution of the authenticated DM.BIN. State three
represents each three-call TITL operation as a single resource request. The
verifiers exercise bounded paths and do not establish full hardware parity.

The state-four verifier also compares the native timer and timeout stores
against the retail SH-2 execution, including signed and wrapping timer values.
The state-three diagnostic callback marks both R4 and R5 as known in the
argument mask. M11 covers acceptance and rollback for that callback.

### Retail movement with an unbound pose

All six retail movement commands require a bound Saturn pose, including
before the first binding. An unbound pose cannot dispatch through the
cardinal-grid compatibility path. The cold-game integration test exercises
both values of the pose-required flag with the live retail session and checks
that position and direction remain unchanged.

A pending video-depth frame is rendered on the next gameplay tick even
when collision prevents a pose change. The long backward Ymir comparison
covers this stationary edge and checks the resulting camera state.

### Contact with the southern LEV01 cell

A Japanese retail Ymir run loaded state 7 and held Down from frame 0 for
160 frames, then captured at frame 162. The input trace and high WRAM are
pinned by the `nexus_cold_game_down_contact` regression. The final placement
is `001d002f00c0ffff0000000000170000`, at cell (29,47). The adjacent
LEV01 Structure1B cell (29,48) contains `c20100008009f002` and has its
low flag bit set. The native 48-tick comparison matches the captured
placement, camera and depth. This observation establishes the stopping
position for this approach. The cell flag's interaction semantics and any
door-opening action remain unverified.

Set `FIRESTAFF_NEXUS_COLD_GAME_DOWN_CONTACT_DUMP_DIR` to the capture dump
directory to run the regression with the other cold-game data settings.

### Title light initialization

The title scene initializer now executes the direct angle-copy path at
`06089240` and reconstructs the light matrix and vector from the live
`0604BE30` angle record and the retail vector at `06097440`.
The real-data regression compares the control record, angle words, matrix
and transformed vector with the retained title capture. The camera-space
direction remains the responsibility of the scene renderer. The per-frame
update at `060114D0` derives the second angle from the live slot word and
the offset at `060494E4`. The regression checks this addition, word
wrapping and rejection of an invalid slot. The title bootstrap applies
the update after initializing the pose. The title host also derives the
second light angle from the current pose and scene offset on each render.
The regression compares the resulting camera-space direction with the
retained title capture and exercises a changed offset.

### Mesh descriptor reads

The Ymir debug capture of the call at `06089EAC` records 61 reads of
the descriptor word at `06089EC4`. The register snapshots identify 18
distinct LEV00 Structure3 entries and two additional descriptors outside
that directory. Entry 4 was not observed in this run.

`scripts/verify_nexus_ymir_mesh_descriptor_reads.py DUMP LEV00.DGN`
checks the pinned trace and high WRAM, the call and read addresses, all
19 relocated headers, and their vertex streams against the retail file.
The trace establishes descriptor identity and relocation. It does not
establish that every entry was rendered or explain the two additional
descriptors. The retained capture is on trv2 under
`~/.codex-scratch/nexus-bound-source-20261221/dumps`.

The verifier also checks the face geometry and derives the common material
offset from the captured faces. Pass `--native-library PATH` to compare
the native directory relocation against the captured headers, vertex streams
and faces. The comparison excludes unused trailing payload space, which the
game has reused for other allocations by capture time.

### Title resource lookup

The native lookup for SH-2 `060285DC` scans the selected high-WRAM
resource table through its `LAST` marker. It returns the table base plus
the record offset and eight. The helper rejects tables outside the
supplied high-WRAM image and leaves the output unchanged on failure.

`scripts/verify_nexus_title_resource_lookup_sh2.py` executes the captured
routine under QEMU and compares the native result for four TITL entries,
palette entries and missing records. The verifier also compares each
resolved TITL payload with the authenticated retail TITLE.BIN. It requires
the retained high-WRAM capture, the retail file, SH binutils and QEMU.
The allocator and sound transport remain separate operations.

Title bitmap transfers now find each TITL record by scanning the
authenticated RES* directory and checking its LAST marker. The record's
range comes from the adjacent directory entry. The Japanese frame-8037
regression checks all 131,072 NBG0 bytes against Ymir, and the SH-2
transfer comparison checks the first TITL copy.

The owned title session resolves each TITL through the live resource table
before transferring it. It compares the complete record with the
authenticated regional TITLE.BIN and rejects changed or truncated records.
State zero checks the record again after the allocator callback. The M11
test accepts `--title-session-only` for the title session regression with
the retail launcher fixture and title capture configured. The full test
continues into the gameplay startup path.

For the full M11 regression, point `FIRESTAFF_NEXUS_LAUNCHER_FIXTURE_DIR`
at a complete extracted retail directory, including `STABG.BIN` and
`FACE.BIN`. A reduced title-only directory can pass the title regression
while failing HUD binding at New Game. Set `FIRESTAFF_NEXUS_TITLE_CAPTURE_DIR`
to the pinned title capture and `FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR` to
the verified gameplay capture. The full regression passed on trv2 with the
complete Japanese retail directory. This exercises the debug capture-backed
path and does not establish a capture-independent cold boot.

### Installing the initialized title scene

`nexus_v1_title_session_install_bootstrap_loaded` stages the source program,
level texture loader and live graph before installing an owned title session.
It loads the Gouraud tables from DM.BIN, finalizes the renderer context from
the supplied traversal bounds and publishes the camera-space light direction.
The caller supplies the earlier allocator state, allocation addresses,
initialized VDP2 shadows and hardware state for the same title boundary.
The input images remain unchanged and a failed installation preserves the
previous session.

The retail scene regression exercises installation and rejection with source
assets and retained VDP2 and depth inputs. The reconstructed initial pose
differs from the retained traversal pose, so this test establishes composition
and session ownership. Computing live traversal bounds and initializing VDP2
from the platform startup path remain necessary for capture-independent boot.

### VDP2 shadow initialization

The native `nexus_v1_vdp2_scene_init_shadow` implements the work-RAM
writes of retail SH-2 routine 06085060. It initializes the primary
register shadow and its hardware pointer, preserves the untouched words
and sets the dirty flag only when it was zero. The SH-2 comparison runs
the original routine after the retail memory initializer and checks all
256 bytes around the shadow plus the dirty word. Two diagnostic seeds
exercise reserved bytes and dirty flag preservation.

The platform bootstrap now calls this initializer after copying and
clearing the retail program image. This establishes the VDP2 hardware
address before the platform updates the register shadow. The retail
handoff regression checks the primary and secondary hardware addresses.
The title session still requires the later title display configuration
and traversal bounds from the caller.

The native color RAM control projection also implements 060858C8.
The platform initializer calls it with mode 6, offset 1 and entry 1.
The SH-2 comparison covers that call, individual input bits, and
preservation of the surrounding work RAM and dirty flags.

The allocation-mask helper implements 060859CC across the eight VRAM
allocation longwords and the following accumulator. Its SH-2 regression
checks all 32 individual mask bits and several combined masks against
original execution. The caller still supplies the mask and owns the
subsequent allocation decisions.

The native VRAM bank allocator now follows 060859F6 for the single
allocation masks and the platform's combined 4013C mask. It updates the
register shadows through the effects of 0608D904. The SH-2 comparison
covers 108 allocation cases across three display modes, including
occupied slots and the combined platform request. Exhaustion is exposed
as a zero address by the native API. The retail function can leave a
small slot offset in its return register on exhaustion.

The priority helper implements the writes of 06085B04. The title normal
background operation uses it to update the selected priority byte and
dirty flags. The SH-2 comparison covers 105 cases, including individual
selector bits and overlapping masks.

The platform video helper executes the display-mode selection and
subsequent allocation, sprite priorities and color RAM setup from
06037C2A through 06037C74. The display-only helper starts at 06037C30.
Both require the work-RAM state at the corresponding retail boundary.
The SH-2 regression compares the complete work-RAM effects in 18 cases,
covering three input display modes and three allocation states. The
priority sequence is also checked independently.

The remaining platform configuration calls before 06037C2A and the
later title transitions still need to be joined into a source-only
startup path. The current title session continues to accept the
initialized state described above.

The platform startup helper extends the video sequence back to 06037C0C.
It applies the configuration clear and the layout writes through 06084274
before selecting the display mode. Four SH-2 comparisons cover the layout
and 27 comparisons cover the combined startup and its component sequences.
The preceding 060840B4 setup remains a separate startup dependency.

The platform startup helper now starts at 06037C02 and includes
060840B4 with zero arguments. The helper requires the callback vector
at 06000324 to be empty and rejects other states. Four additional SH-2
comparisons cover the TV mode shadow and dirty flag. Earlier calls
at 06037BEE and 06037BFC remain to be reconstructed.

The platform calls preceding 06037C02 now have independent projections.
The VDP2 VRAM initializer at 06038108 checks the retail address and
value tables before applying the fills. Four SH-2 comparisons check
the complete 512 KiB VRAM image. The 06086ECC(1) projection updates
system state and returns the hardware word for 25D00002. Four SH-2
comparisons check work RAM and that word. The remaining platform
setup and transfer sequencing still need integration at the title boundary.

The platform scene initializer now joins the verified block from
06037BEE through 06037C74. It applies the VDP2 VRAM fills, initial
work-RAM stores, system control projection and VDP2 setup in source
order. Four SH-2 comparisons check work RAM, the full VDP2 VRAM image
and the hardware control word. The caller must supply the state at
the entry boundary. The preceding 06037BD8 prologue and subsequent
hardware transfers remain separate.

The next block, 06037C76..06037D06, prepares four normal-background
configuration records and updates the color mode shadow. Four SH-2
comparisons cover the complete work-RAM effects, including preservation
of byte 9 in each record. The format calls and subsequent hardware
transfers remain to be joined.

The first background setup now projects 060846F2, the priority call and
the VDP2 clear through 06037D90. Four SH-2 comparisons check work RAM
and the entire VDP2 image. The framebuffer synchronization at 06037D92
is still a separate boundary.

The framebuffer request exposes the retail wait as a pending result.
The second and third background setup projections cover the format,
priority and VRAM map fills through 06037DE4 and 06037E38 respectively.
Their SH-2 comparisons bypass the interrupt wait with the system disabled.
The fourth background and subsequent transfer setup remain separate.

The fourth background setup is projected through 06037EDC, including
its VRAM clears, priority and cycle-pattern table copy. Four SH-2
comparisons cover the combined second through fourth setup. The remaining
color, display and transfer calls follow this boundary.

The platform color selections and interrupt initialization have separate
SH-2 comparisons. The color projection preserves unrelated ratio bytes.
The interrupt projection initializes the bookkeeping and the VDP2 command
area. The intervening command-table initialization remains to be joined.

The platform palette entry clears display enable and marks the VDP2
shadow dirty before the framebuffer wait. After that wait, the native
projection enumerates nonzero entries in the retail palette table in
source order. A SH-2 comparison checks the shadow and upload requests
with the original table and two additional table patterns. The upload
function is intercepted in this comparison. Palette hardware writes
and the remainder of 0603851C remain separate integration work.

The platform palette uploader now projects 06085928 into a raw bus
aperture beginning at 25F00000. Five SH-2 comparisons cover color modes
and sprite palette banks. The 32-bit mode case uses aligned source
entries. The comparison uses ordinary mapped memory, so hardware
mirroring and the transfer into the runtime CRAM image remain separate
integration steps.

The command-buffer initializer projects 06038C02 and 06084034.
The configured 224-word buffer is cleared and uploaded to VDP2 VRAM
when the configured width matches. The address shadow stores the
word-addressed offset with its dirty bit. Three SH-2 comparisons cover
matching and mismatching widths and pre-existing dirty state.

The platform advance helper sequences the verified setup through palette
uploads and exposes each framebuffer wait to its caller. The caller
must service the interrupt flags before resuming. A sequencing test
uses the retail program tables and compares the resulting state with
the individual projections. PRS3 loading and command-buffer setup
follow the palette boundary and remain separate.

The mode-zero platform framebuffer interrupt projection services pending
requests and reports any VDP1 framebuffer control write. Three SH-2
comparisons cover the control-register and EDSR branches. The platform
sequence test uses this projection to resume each pending wait. Runtime
integration still needs to deliver the emulated VBlank event and apply
the reported hardware write.

The embedded platform PRS3 resource at 060488F4 is decoded into a
4 KiB VDP2 texture. The loader checks the source fingerprint before
writing the texture and initializing the back table. The SH-2 comparison
runs the retail decoder and checks the full VDP2 VRAM image and work
RAM effects. The platform advance sequence now includes this load,
the display-enable wait and the command-buffer upload. It stops before
the remaining instructions at 06037F60.

The post-VBlank platform color selection at 06037F94..06037FD6 is
projected separately. Four retail SH-2 comparisons cover the sprite
color control, ratio and dirty flags with differing initial values.

The platform tail now prepares the VDP1 register shadow, clears the
associated work areas and waits for VBlank before applying the color
selection. Four retail SH-2 comparisons verify the preparation. The
advance sequence stops after 06037FD6, before the resource requests.

Resource lookup now accepts both high and low work RAM. The platform
requests PALT index zero from category one and index one from category
zero. Category one can reside in low work RAM. The lookup scans the
selected directory after its 12-byte header and bounds the returned
address to its bank. Eight SH-2 comparisons use hash-verified Ymir work
RAM captures. Set FIRESTAFF_NEXUS_SCENE_LOOKUP_HIGH and
FIRESTAFF_NEXUS_SCENE_LOOKUP_LOW to those captures for the regression.
The captured game state establishes lookup behavior. The platform
startup still needs the original resource loading and ownership.

The separate platform palette binding resolves both PALT records and
projects the stores and 12-byte clear through 06038012. The comparison
runs the original instructions on captured RAM and checks rejection of
a missing table. The advance sequence still stops before binding because
the cold-start resource tables have yet to be loaded and owned.

The fixed-resource loader now copies the authentic Japanese RHIFIX.BIN
and RLOWFIX.BIN into caller-owned allocations and registers categories
zero and one. The retail startup calls at 060281E2..060281F2 select
allocation flags one and zero. The first file's header flag is updated
accordingly. A regression compares both entire allocations against
captured Ymir RAM and rejects a modified source. The allocation addresses
in the regression come from that capture. The allocator and CD transfer
timing remain separate. The loader can supply the two PALT records to
the platform binding once the owning runtime provides both RAM banks.

The work RAM allocator now supports both physical RAM banks. The
Japanese startup uses the high bank for RHIFIX and the low bank for
RLOWFIX. The SH regression includes a mixed-bank layout and checks
allocation, freeing and the high-bank contents against the retail code.

The fixed-resource bootstrap now allocates RHIFIX from arena one and
RLOWFIX from arena zero before copying the verified files. A staged
transaction preserves both RAM images on failure. The captured
allocations and both bound PALT pointers match the Japanese Ymir
snapshot when initialized with its corresponding arena layout.

The bootstrap API joins the authenticated Japanese DM program, work RAM
arenas, fixed resource allocations, platform sequence and PALT binding.
The caller supplies the low arena base and services each framebuffer
request. The regression uses the captured arena layout, checks nine
interrupt waits and verifies both allocated files and PALT addresses.
It rejects a modified DM program. The bootstrap then disables NBG3 at 060388A0 and exposes a sixth
framebuffer wait. Four SH-2 comparisons verify the register shadow and
priority changes using the platform's NBG3 configuration. The sequence continues through text binding and background transitions.
Subsequent title rendering and runtime integration remain open.

The caller at 06011646 invokes resource initialization and the CD
status check before restoring NBG3 at 06038848. The standalone NBG3
restore projection uses the configured priority at 0604B958. Eight SH-2
comparisons cover enabling and disabling with the platform configuration.
The restore is called after the bootstrap receives the CD status results.

The caller also disables NBG0, NBG1 and NBG2 through 060388A0
after restoring NBG3. The background-disable projection preserves the
NBG0 bitmap control writes. Twelve SH-2 comparisons cover the three
layers with different initial register shadows. Each call requests a
framebuffer wait. The bootstrap advances these calls across framebuffer waits.

The text initialization at 06039378 resolves TEXT records zero through
four and TABL zero from category one. The binding projection initializes
the display descriptor and preserves its unused word. Four SH-2
comparisons use the authenticated RLOWFIX directory relocated into
work RAM. The bootstrap invokes the binding before the CD status check.

The CD status caller at 0601E780 reports the first driver error and
classifies the second result. Status values six, seven and ten clear
the retry flag. Six SH-2 comparisons exercise the caller with supplied
driver results. The driver calls are stubbed in this regression, and
their hardware behavior remains the responsibility of the CD runtime.

The bootstrap now binds TEXT and TABL after the sixth wait. It returns
three when the caller must supply the two CD status results. The
completion API records their classification, restores NBG3 and disables
NBG0 through NBG2 across three further waits. The bootstrap regression
uses an accepted status from the SH-2 caller test and checks the real
resource addresses and final layer selection. CD hardware operations,
CPU interrupt vector setup and the title renderer still require runtime
integration.

After the ninth wait, the bootstrap projects 06038A24(0,0,0).
The sprite window reset sets the control fields, clears the paired fields
and marks the sprite shadow dirty. Four SH-2 comparisons verify the
result with different initial register values.


After the sprite window reset, the bootstrap requests the authenticated
DM program for the title pool layout. The pool initializer writes the
retail dimensions and pointer slots using the VDP1 bus base. The
bootstrap regression checks the dimensions against the program header.
The bootstrap also prepares the title work records and the VDP1 free
head. The first word of each ten-byte record is cleared and the two
associated byte arrays are filled with FF. The caller supplies the VDP1
VRAM image. The SH-2 regression compares the work tables and free head
with the retail routines using poisoned initial records.

The pool transition also projects the VDP1 reset at 0608D388 and the
following 0608329C(8000). It initializes the command terminator, register
image, framebuffer bounds and end-flag wait. The SH-2 regression compares
the resulting RAM, VDP1 VRAM and register image. Its user-mode harness
replaces privileged interrupt-mask instructions. The runtime scheduler
still owns interrupt delivery.

The title pool is followed by the counter clear and interrupt wait at
06011676..06011680. The bootstrap exposes this as result five. The
scheduler supplies its observed counter through the VBlank API. The
regression checks that a zero counter leaves the wait pending and that
the supplied counter is recorded.

The next bootstrap transition projects the title video setup at
06011682. It applies the TVMR clock selection, erase bounds and
framebuffer control writes, clears the two title globals and disables
NBG3. Result six requests the transition. The caller supplies the VDP1
register image and services the framebuffer wait before bootstrap
becomes ready. The bootstrap regression now covers ten framebuffer waits.

The TVMR, title video and framebuffer interrupt regressions compare
work RAM and VDP1 writes against the authenticated retail SH-2 program.
The interrupt projection handles the mode-two end flag and preserves
the pending state when the flag is clear. Hardware scheduling, CD
operations and the subsequent title renderer still require runtime
integration.


The completed platform state can now be passed to
`nexus_v1_title_scene_bootstrap_loaded_from_platform`. This path retains
the initialized work RAM and VDP1 allocations while loading the retail
level, textures and title graph. The matching session installer is
`nexus_v1_title_session_install_from_platform`. It accepts the same
hardware and traversal bounds as the existing bootstrap installer.

The retail handoff regression checks the video shadows, fixed resources,
title graph and VDP1 texture data. It also checks that a damaged level
and an incomplete platform phase leave the seed images unchanged.
The caller still supplies the hardware state and traversal bounds.

The title priority compositor also accepts sprite type six with the
sprite-window enable bit clear. The platform handoff retains this value
until the title changes the register. The retail session regression
installs and renders from the completed platform state and checks that
failed installation preserves both seeds and the previous session.
Its retained depth bounds and raster profile exercise composition.
Pixel parity for the newly bootstrapped pose remains unverified.

The title raster prefix can be derived from the live work RAM with
`nexus_v1_title_raster_from_work_ram`. It checks the viewport against
the retail DM and applies the user clip record at 0604B95C through
the same control-packet writer used by the title scene. Invalid clip
coordinates leave the output unchanged. The retail session regression
uses this path and checks rejection of a damaged clip. Register values
and traversal bounds still come from the caller.

The endpoint selector also accepts the transformed records in live work
RAM through `nexus_v1_scene_depth_store_node_endpoints`. It reads the
signed values at offsets 12 and 16 of records 06096924 and 06096954.
The SH-2 regression compares the complete RAM result for varied signed
values. Producing these transformed records during title traversal is
still required before the session can derive its own depth bounds.

The shared point transform now exposes the fixed-point matrix operation
used by the title bounds routines and vertex projection. It includes
translation with Saturn word wrapping and supports in-place output.
`verify_nexus_scene_transform_point_sh2.py` compares the native result
with the retail instructions using captured matrix and point words.
The traversal must still populate the bounds records before selection.

`nexus_v1_scene_node_publish_bounds` publishes a source node's world
matrix and camera-space composition to the alternating traversal slots.
It also updates the current node, slot and busy flag. The camera matrix
comes from 060969D4 in work RAM. `verify_nexus_bounds_node_publish_sh2.py`
compares the matrix composition, copy and global stores against retail SH-2
using matrices from the pinned Ymir snapshot. The caller still owns the
hardware scheduling and the traversal's current world matrix.

At 06089D7C..06089DA6 the retail code registers the second prepared
node as a callback, calls the first node directly, and waits for the
hardware boundary. It repeats this sequence for the face-flag pass.
`nexus_v1_scene_bounds_register_batch` reproduces the callback stores and
returns the notification for address 21000000. The scheduler can execute
either call through `nexus_v1_scene_bounds_execute_batch` at the appropriate
time. It must service the hardware wait before registering the next pass.
`nexus_v1_scene_bounds_begin` and `nexus_v1_scene_bounds_service` now own
that sequence for one source node. The scheduler reports direct calls,
callbacks and completed waits. Phase 2 indicates both passes have finished.
`nexus_v1_scene_bounds_wait` checks the observed status bit at FFFFFE11
and returns the writes required at FFFFFE11 and FFFFFE92. The scheduler
applies those writes before reporting the completed wait. The SH-2 verifier
checks the polling and writes with a controlled hardware response.
`nexus_v1_scene_bounds_begin_from_work_ram` also resolves the source node
and matrix-stack arguments from the live traversal globals at 06097110
and 060971D7. The two retail call sites use the same signed-byte stack
offset calculation. The SH-2 verifier checks both sites across all byte
values and compares the live entry against the captured call arguments.
`verify_nexus_bounds_batch_sh2.py` checks the call setup and registration
against retail instructions. With `--trace` it also compares both native
passes with the individual operations on all 61 pinned Ymir nodes in both
callback orders. The
test does not establish interrupt timing or the enclosing traversal.

`nexus_v1_scene_bounds_begin_node` publishes a world transform and begins
the live bounds operation as one transaction. It checks that the traversal
node still owns the expected mesh. Failed publication or preparation leaves
the RAM image and traversal unchanged. The Ymir trace regression compares
the handoff with the separate operations using captured matrices and mesh
data. Its diagnostic setup redirects the traversal node's mesh pointer to
each traced bounds input. The title scheduler still needs to supply the
corresponding hardware events.
After both passes and any source-directed face submission,
`nexus_v1_scene_bounds_finish_node` selects the transformed endpoints and
advances the traversal to phase 3. Premature and repeated calls are rejected.
The trace regression checks the selected RAM against the endpoint operation
for both callback orders. The caller remains responsible for the optional
face submission before finishing.
`nexus_v1_scene_bounds_face_dispatch` resolves that optional call from the
live traversal node, frame at 060969AC and saved stack argument. Its trace
regression exercises both argument modes and the skipped-call paths.

`nexus_v1_fixed_compose_sh2` reproduces the wrapped MAC.L and XTRCT
composition at 06088C72..06088DAA. Traversal publication and camera-space
composition use this operation. The checked composition remains available to
callers that require overflow rejection. The SH-2 regression compares 32
controlled edge and full-width operand pairs with the retail instructions,
including aliased output, alongside the captured matrix publication cases.

The point transform also accepts consecutive XYZ records through
`nexus_v1_scene_transform_points`. The SH-2 regression checks the
three-record in-place path against captured work RAM. The native API
rejects partial overlaps before changing the destination.

The title bootstrap and session installer accept a null grid layout to
derive the fixed geometry addresses from authenticated DM.BIN. The
literal words at 06017264..06017278 supply the floor header and geometry
arrays, and the retail code places the ceiling header 40 bytes after the
floor header. The platform session regression uses this path and checks
the extracted addresses and rejection of a modified program image.

A zero pool base resolves the static title traversal pool from the
authenticated program literal at 0601697C. Scene publication also
protects the live level header and grid from overlapping pool, directory
or geometry writes. The platform session regression rejects a directory
placed inside the live grid and verifies that the previous session remains
usable. The directory allocation address is still supplied by the caller.

A zero directory base now resolves the Structure3 directory immediately
after the DGN work-RAM section. The section length is the longword at
DGN header offset 0x10. The retail capture places the level at 060C8000
and the directory at 060D0564. The graph regression checks the resolved
address and every relocated directory entry against that capture.

The Continue position argument copy is also checked against the bounded
SH-2 instruction sequence at 06021076..06021090. The regression uses
the authenticated Continue work-RAM capture and verifies the active
instructions and vertical literal against DM.BIN. It compares all 20
destination bytes with the native implementation for the captured stack
and three additional stack seeds. Bytes 5 through 7 remain owned by
the caller. This check establishes the copy semantics, while the
control producer is identified by the later Continue write trace in
`nexus_bkr_continue_projection.md`.

### Title menu publication against captured WorkRAM

Set `FIRESTAFF_NEXUS_TITLE_MENU_WRAM` to the Japanese title-menu
WorkRAM snapshot with SHA-256
`ef2f5b6a35488d092ba9e2dbc5f74633ea8f60946f3f2f00628b13e6546d7a48`.
The publication regression checks each published descriptor against the
captured bytes and verifies that the published snapshot survives
subsequent changes to the source buffer. The capture remains outside Git.

### Japanese retail M11 regression resources

The Japanese extraction used for the title test can be missing
`STABG.BIN` and `FACE.BIN`. The HUD files have canonical hashes shared
with the complete retail extraction. Prepare a private directory of
symlinks with the following command, using a new output directory.

```sh
python3 scripts/prepare_nexus_japanese_test_overlay.py \
  /path/to/japanese-extraction /path/to/complete-retail-extraction \
  /path/to/new-private-test-directory
```

The script verifies the Japanese DM, TITLE and RLOWFIX resources and
both HUD resources before creating the directory. It links the
Japanese files and supplies the verified HUD files. No game assets
are written to the repository.

Run the M11 retail startup regression with
`FIRESTAFF_NEXUS_LAUNCHER_FIXTURE_DIR` pointing to the new directory,
and configure the title and gameplay capture directories as described
above. The title-session and full New Game tests passed on TRV2 with
this resource combination. These tests exercise the debug capture-backed
path. Cold boot without captures remains a separate parity requirement.

### Platform bootstrap to title rendering

The title platform session regression now also starts with empty work RAM.
It runs the native platform bootstrap using the authenticated Japanese
DM, RHIFIX and RLOWFIX files, services the framebuffer waits and supplies
the accepted CD status used by the platform test. It then installs the
title scene from the resulting RAM and VDP1 state with LEV00, TITLE.BIN
and TITLE.CG. The test checks that the scene renders and that failed
installation preserves the previous session and input buffers.

The existing `nexus_title_platform_session` test runs both the platform
handoff and the full bootstrap mode when its real-data inputs are set.
This establishes a source-driven platform-to-scene path. The test still
supplies traversal depth bounds and hardware configuration. It does not
establish pixel parity or a complete interactive cold boot.

The platform sequence is now also available as an owned
`Nexus_V1_PlatformBootstrap`. Creation loads the authenticated fixed
resources and retains the program image. Advance reports framebuffer,
CD and title VBlank boundaries. The host supplies the corresponding
hardware responses through the service functions. The completed view
borrows the two RAM banks, VRAM banks, aperture and VDP1 registers from
the bootstrap owner.

The title handoff regression compares both complete RAM banks with the
existing platform sequence and renders the title from the owned view.
It also checks rejected resources and out-of-order hardware responses.
The desktop startup still needs to own and schedule this platform state
and derive traversal depth and display state for interactive use.

The title installer also accepts a completed platform owner through
`nexus_v1_title_session_install_from_bootstrap`. It resolves the scene
raster from the owned work RAM and binds the matching VDP1 image, VDP2
memory and color aperture. It reconstructs the register image from the
platform's validated VDP2 shadows. The supplied display fields are replaced.
The regression destroys the bootstrap after installation and renders
the independently owned title session. Traversal bounds and the remaining
hardware facts still come from the caller.

The launcher can create the owned platform bootstrap with
`nexus_v1_launcher_platform_bootstrap`. It reads and authenticates the
program and both fixed resources from the engine's active source.
The real-resource regression checks that creation reaches the first
framebuffer boundary without loading a level into the active engine.

The separate `verify_nexus_ymir_node_endpoints.py` compares 61 lower and
upper selections against register snapshots and writes from three pinned
Ymir runs. The upper capture at 06089E8E records both candidates and the
selected value. The script checks agreement between the runs before
comparing the native endpoint helpers with the observed stores.

The optional bounds callback at 06089DFE..06089E2C is decoded by
`nexus_v1_scene_bounds_dispatch`. It preserves the four callback arguments
and distinguishes the frame record, stack word, and skipped call paths.
`verify_nexus_bounds_dispatch_sh2.py` compares these paths against the
retail instructions using the pinned Ymir work RAM image. Conditional
cases change only the callback and mode fields. The helper resolves the
call and does not execute the callback or establish the enclosing traversal.

`nexus_v1_scene_bounds_project_vertices` reads the point batch and projection
parameters from the node and context passed by 0608A308. It stages the packed
screen and camera writes, preserving untouched words and rejecting overlapping
buffers or unsupported divisions without changing RAM. The batch helper
does not run the remaining 0608A308 or 0608A376 calls.

`verify_nexus_bounds_project_batch.py` checks the batch wiring against the
individually verified vertex helper using 247 captured register inputs and
the final Ymir RAM image. The test checks buffer preservation and rejection
paths. Its RAM operands are from the final snapshot and may differ from
their values at the original instruction.
The projection call's register and stack argument layout is checked by
`verify_nexus_bounds_projection_call_sh2.py` against the retail 0608A308
instructions. Camera output uses node +24 and packed screen output uses
node +28. The verifier executes the call setup and its delay slot.

The separate `nexus_v1_scene_bounds_face_flags` entry reproduces 0608A376
using the existing camera vertices and leaves node +40 untouched. The
composed `nexus_v1_scene_bounds_transform` remains available for callers
that explicitly need the preceding point transform. The SH-2 verifier
checks both forms against the retail dispatcher and the point loop.

The separate normal-lighting batch at 0608EFB8 transforms each source
normal and writes its 0..31 shade bucket. The caller supplies the live R7
direction pointer. `verify_nexus_bounds_normal_shades_sh2.py` compares 121
normals from the pinned retail mesh with the SH-2 loop, using relocated
output storage and the captured matrix and direction. The test verifies
the arithmetic and buffer wiring. It does not establish the historical
direction argument at every call site.

`nexus_v1_scene_bounds_project` composes the 0608A308 projection,
optional normal lighting and optional point transformation in retail order.
The lighting call uses the R7 left by the projection loop, which points to
the final packed screen record. The operation stages all writes before
publishing them. The face-only 0608A376 path remains separate.

`verify_nexus_bounds_project_sh2.py` executes the complete retail call
path for four combinations of optional batches. It uses retail vertices,
normals and matrices, with depth limits set to exercise the clipped path
without a hardware divider. Unclipped vertex arithmetic is covered
separately by the Ymir screen-write comparison.

`verify_nexus_geometry_face_flags.py` compares the typed geometry projection
with the bounds-memory implementation using 484 vertices and 121 face rows
from the pinned retail WRAM snapshot. It also checks face flags independently
with transformed camera vertices. The projection comparison forces the clipped
branch and initializes both output workspaces with sentinel values to check
preservation of unwritten fields. It does not establish traversal ownership
or validate the hardware divider path.

The optional `--capture` argument to `verify_nexus_geometry_face_flags.py`
replays the two distinct projection parameter sets from the pinned
scene-combined capture against the same retail mesh. The typed and bounds
paths agree on 242 screen writes across those sets. This is a wiring test
using captured parameters with a different mesh. It does not establish
that the mesh was submitted with those parameters in the original game.

The typed mesh projector stages each vertex result once before publishing
camera and screen writes. This preserves partial-write behavior and leaves
all workspaces unchanged if a later vertex requires an unsupported division.
The focused regression covers a zero-depth division after a valid vertex.
The retail projection comparisons and platform handoff test also exercise
this path under undefined-behavior sanitization. Frame-time improvement has
not been benchmarked.

The retail title reducer requires an active Configuration page to belong
to an active title menu with Configuration selected. Invalid combinations
are rejected before keyboard or pointer input can alter the state. The
focused reducer test covers the inconsistent selection and inactive menu.

Pointer selection also checks the retail label dimensions for each
descriptor. The Japanese DM.BIN regression exercises all selections and
marker frames and rejects altered label widths and heights.

The bootstrap-to-title installer can resolve DM.BIN and LEV00.DGN from
the active engine. It installs owned source copies, allowing the engine
and bootstrap to be destroyed afterward. Set
`FIRESTAFF_NEXUS_TITLE_ENGINE_FIXTURE_DIR` to the Japanese retail directory
when running the platform-session regression to exercise this handoff.
The caller still supplies traversal bounds and independently verified
hardware state.

The general title frame dispatcher now resolves the state-one camera word
from owned work RAM. When zoom enters state two in the same frame, its
map callback runs at the same staged boundary as a direct state-two
dispatch. A rejected callback preserves the previous session. The platform
regression checks both the general zoom path and callback acceptance using
the retail normal-layer descriptors.

The NBG1 display operation now admits byte five of the descriptor as
initialized by 06037D98 and observed in the retail work-RAM captures.
The platform-to-title test uses the bootstrap's own descriptors when
exercising the immediate zoom-to-map transition.

The bootstrap-backed title installer allocates the authenticated TITLE.BIN
in the high work-RAM arena and registers its category-four resource pointer.
The allocation is checked against the level, directory, scene pool and
position storage before the session is published. The original loader sets
the resource header flag at offset ten to one. The installer also supplies
the NBG0 rectangle and pointer from 0602273E when the platform has no active
descriptor. State zero resolves TITL through the live directory and checks
the first record's palette against the retained CRAM bank.
The source startup call at 060210B2 initializes the sound queue through
0601FB20. The bootstrap-backed installer applies its 64 first-word stores
before the first title event. The regression checks the resulting command
in the first slot and the empty marker in the following slot.

The platform regression exercises the resource lookups and state-zero
transition using the bootstrapped work RAM. It also checks that rejecting
the resource boundary leaves the owned RAM unchanged. Clear and resource
callbacks can observe the staged operations. Sound diagnostics and other
external services still require a host callback when reached.

The placement X/Z helper reproduces the two stores at 0601ABFC and
0601AC02 using the live placement pointer. It preserves the vertical
coordinate and angles and checks the corresponding program instructions.
The platform test optionally accepts the pinned Ymir placement-up work-RAM
capture through FIRESTAFF_NEXUS_TITLE_PLACEMENT_CAPTURE. It poisons the two
coordinates and compares the entire restored RAM image with that capture.
Movement scheduling and collision resolution remain separate from this helper.

The owned title session can now apply a movement step through
`nexus_v1_title_session_move`. It probes the loaded level, resolves the
retained collision words, and publishes the placement, terrain height,
pose and camera together when movement is allowed. A collision returns its
response without changing the session. Invalid inputs and failed publication
leave the response and session unchanged.

The caller still supplies the travel and probe scales and schedules input
and collision retries. The platform integration test compares the staged
result with the individual source-backed operations using retail level data.
This test establishes the movement publication path and does not establish
frame-by-frame visual parity.

The owned session also exposes `nexus_v1_title_session_retry_move`.
It reads the actor header from the same slot as the placement and applies
the conditional retry parameters from the source routine. A response that
does not request a retry leaves the response and session unchanged.
The platform test compares the retry against a direct movement call using
the observed Ymir response 0x3a and scale 0x400. The live input scheduler
still needs to route the initial collision result to this entry point.

`nexus_v1_title_session_travel` consumes the source travel accumulator
before attempting the owned movement. It returns the travel result and
collision response for a valid attempt, including a blocked attempt.
Invalid movement or failed publication leaves both outputs unchanged.
The platform regression compares the composed path with the individual
movement operation and checks invalid travel inputs.

The composed `nexus_v1_scene_bounds_walk_node` now executes the two bounds
passes, resolves the optional face dispatch, and selects the endpoints on a
private RAM image. A requested face call must be handled by the supplied
callback. Rejection leaves the original RAM unchanged. The callback must
confine its effects to the staged image.

Renderer context initialization also copies the depth accumulators and
the two sets of pool pointers into the face-work records at
`06096924` and `06096954`, following `06089A42..06089A78`.
The SH-2 replay checks both records. A TRV2 diagnostic using the retail
title graph processed all 22 nodes with this initialization. The diagnostic
still uses a provisional renderer context and does not establish title
pixel parity or the original depth-pass ordering.

`nexus_v1_scene_bounds_walk_render` applies the node operation in
traversal order to a private RAM image. The platform test compares it
with individual node walks over the retail title graph using a provisional
renderer context. The title callback helper handles the zero gate at
`06064608`, which returns immediately from `0601484A`. The active drawing
path remains unsupported. The SH-2 replay checks both gate outcomes and
rollback on a stale mesh binding.
The scene walk also publishes both work counts to `060951DC` and
`060951E8` after traversal, following `06089558..06089562`. The replay
compares these stores with the retail instructions.
`nexus_v1_scene_camera_publish_bounds` publishes the computed camera matrix
at `060969D4` for the node walk. The platform test checks its output against
the camera transform and rejects an unverified call without changing RAM.
`nexus_v1_scene_bounds_render_frame` composes the conditional camera and
context update, matrix-stack reset and ordered scene walk. It requires the
scene's depth accumulator to be initialized. The platform test compares
the complete RAM image with the individual operations and checks rollback
for an invalid root. The test uses a provisional depth context and does not
establish title pixel parity.
The platform bootstrap session accepts a NULL depth argument to derive
its bounds from a staged walk of the initialized retail title graph.
The active callback path is rejected. The existing session compositor
still consumes the resulting bounds and does not render these packets.

The pinned Ymir bounds trace checks 61 composed walks against the individual
operations. The captured final RAM has no active callbacks at the traversal
node in these replays. The test additionally sets the callback fields for
the two source modes and the skipped mode, checking dispatch and rollback.
The test callback records the request without rendering faces. Actual face
submission remains the host's responsibility.

The dispatch reads the callback from the traversal node held in R14 at
06089D4E. The mesh pointer at node offset 24 is passed to the bounds
preparation routine. Reading callback fields from that mesh interpreted
geometry words as function addresses. The corrected traversal retains the
original node for the call at 06089E2A.

`nexus_v1_scene_face_material_apply` resolves the material step at 0608F1E4
directly from the live node, face and remap table in high work RAM. It
applies the conditional face word stores in source order. The caller must
establish the visibility and clipping gates first. Invalid spans and
overlapping write-back inputs leave RAM and the result unchanged.

The SH-2 replay verifier uses node and face pointers from the pinned Ymir
read trace with the retained final RAM image. It compares 431 distinct
pointer pairs against the retail instructions. Three additional cases
derive override and remap paths from the captured table, including the
conditional write-back. These derived cases establish branch behavior
and do not establish that the paths occurred in the captured frame.

```sh
python3 -B scripts/verify_nexus_scene_face_material_sh2.py <capture-directory> <native-library>
```

The directory must contain DM.BIN, wram-hi.bin and the pinned
sh2-memory-read-register-snapshots.csv. The library must include
`nexus_v1_scene_face_material.c`.

`nexus_v1_scene_face_prepare_live` reads the node's face and visibility
arrays and the renderer's projected screen and camera records. It applies
the visibility, screen and depth gates before invoking the material step.
A culled face returns its stopping stage. Invalid inputs leave RAM and the
result unchanged. The caller supplies the vertex array length and remains
responsible for command construction and bucket insertion.

The gate replay compares 351 operand sets from the pinned Ymir register
trace and final RAM with the retail SH-2 instructions. Another 92 distinct
sets lack valid spans in the retained final RAM and are skipped. The sample
covers screen rejection, depth rejection and admission. Additional controlled
changes to an admitted sample exercise visibility rejection and both other
rejection paths. The trace and final RAM are separate captures of state,
so this replay does not establish frame-by-frame rendering parity.

```sh
python3 -B scripts/verify_nexus_scene_face_live_sh2.py <capture-directory> <native-library>
```

The library must include `nexus_v1_scene_face_live.c` and
`nexus_v1_scene_face_material.c`. The capture directory uses the same
three files as the material replay above.

The live face operation marks the visibility word with -1 on screen and
depth rejection. The same store follows a zero result from the material
remap. Direct materials bypass the source's zero test. A subsequent
`nexus_v1_scene_face_bucket_live` call resolves the bucket from the live node
mode and renderer depth state, including face flags after material write-back.
It returns a bucket number and leaves command allocation and insertion to the
caller. The renderer must have a valid nonzero bucket count.

The replay checks material continuation and rejection stores, then compares
the bucket with the SH-2 depth selection for admitted faces. Controlled
variants cover the four depth modes, face flag choices and the zero-material
remap exit. The depth range used by the bucket comparison is derived from
each captured face.

The live bucket operation also updates the node's signed minimum and maximum
depth fields at 0608F2F4..0608F302. `nexus_v1_scene_face_command_allocate`
then advances the command count and appends the command index to the selected
bucket. It returns the existing 32-byte slot address for packet stores.
The SH-2 replay checks both empty and populated bucket links. Invalid spans
and inconsistent indices leave RAM unchanged.

`nexus_v1_scene_face_texture_live` resolves the textured command fields
from a live bucket result and its renderer context. The source selects this
paths when the material mode is 1 and the renderer mode bits are 0 or 0x100.
It clips and reorders the corners, resolves the descriptor through the live
table pointer and assembles the five texture command words. Other paths
return `textured == 0`. The mode-zero path omits the forced PMOD bit and
leaves Gouraud at zero. The caller must handle palette and lighting side
effects, command allocation, linking and submission separately.

The gate replay also checks the texture selection and command words against
the SH-2 instructions using controlled mode changes to a captured face.
The clipping operation has its own Ymir store comparison. The texture replay
uses the source path with the renderer's optional palette workspace disabled.
The unlit branch is also replayed against the retail instructions. The
production bank candidate follows its PMOD mask when the renderer mode is zero.

`nexus_v1_scene_face_palette_live` handles the textured path's optional
palette workspace at 0608F4F2..0608F522. With a workspace it advances the
node's destination pointer and count and stores four copies of the selected
palette word. Without one it returns the source's fallback Gouraud word.
The caller supplies the lighting index held in R11 and places the returned
word at command offset 28. Invalid or overlapping spans leave RAM unchanged.
The SH-2 replay compares both workspace paths using controlled pointers into
the captured RAM and its retained lookup table.

`nexus_v1_scene_shade_index` returns the raw lighting index used in R11
before the palette workspace step. It applies the source's visibility-byte
reversal for accepted backfaces. The existing shade-table helper adds the
table base when the result fits a VDP1 address. The gate replay compares the
raw index to the SH-2 multiply and extraction instructions, including
controlled backface cases.

`nexus_v1_scene_face_packet_live` composes the textured command and palette
workspace operation. It places the derived Gouraud word at offset 28 and
retains the caller's link and final reserved word. It restores the palette
stores if command resolution fails. The caller still supplies the live bucket,
lighting index and link state and owns command allocation and submission.

`nexus_v1_scene_face_flat_fields` resolves flat polygon fields for renderer
modes zero, 0x100 and 0x200. The unlit path uses the material colour directly.
The lit path follows the indexed colour path for material mode 2 and the
RGB lighting calculation for the other flat modes in renderer mode 0x100.
Mode 0x200 uses the material colour and a separate per-vertex Gouraud table.
The renderer's high mode bits select the control word. The replay compares
144 controlled combinations with the retail SH-2 instructions. This helper
leaves corner handling and command allocation to the caller.

`nexus_v1_scene_face_gouraud_live` implements the mode-0x200 per-vertex
palette stores. It reads the live vertex lighting values and selects the
front or back lookup from the visibility sign. It advances the node's
destination and count and returns the command's Gouraud word. It supports
work-RAM destinations and rejects overlapping input and output spans.
The textured packet composer also uses this operation in mode 0x200.
The replay checks both visibility directions with the default and supplied
lookup tables against the SH-2 stores.

`nexus_v1_scene_face_flat_packet_live` composes the flat fields, clipped
corners and optional per-vertex Gouraud stores into a command template.
It preserves the link, unused texture words and final reserved word.
The caller supplies the template and owns command allocation and linking.
The replay compares all 32 bytes with the retail command stores for renderer
modes zero, 0x100 and 0x200.

`nexus_v1_scene_face_submit_staged` combines the live face gates, bucket
selection, lighting index, command allocation and packet composition on a
caller-owned RAM image. A culled face succeeds without submitting a command.
On failure the caller must discard the staging image because earlier stores
may have occurred. Renderer mode 0x300 is unsupported. The helper requires
verified work RAM and does not yet schedule faces in the startup renderer.
The composed path is tested against its individual operations for flat and
textured faces in modes zero, 0x100 and 0x200.

`nexus_v1_scene_node_submit_staged` walks the processing node's face records
in source order, advancing the face and visibility indices as at
0608F8CE..0608F8D6. It reports processed and submitted counts. An empty node
succeeds without accessing its arrays. The caller must discard the staging
image on failure. The test compares the loop with individual submissions of
relocated captured faces and checks empty and overlapping nodes.

`nexus_v1_scene_projection_workspace_load` imports the camera, screen and
visibility arrays referenced by a verified renderer processing node.
Load before projecting so partially written vertices retain their prior values.
The corresponding store checks the face indices and unwritten components,
then writes only the projected components indicated by the masks and the
computed visibility words. The caller must establish the relationship between
the scene graph node and the renderer processing node. The binding does not
establish that relationship or schedule rendering.

`scripts/verify_nexus_projection_workspace.py` checks the binding with
relocated rows from the pinned Ymir capture. Controlled changes exercise masked
stores and rejection without modifying the image. This checks serialization,
not the correctness of the projection or a complete frame.

`nexus_v1_scene_project_bound_workspace` loads the renderer workspace, binds
the source mesh through the relocated directory, projects it and writes back
the masked results. The caller supplies the scene-to-processing-node mapping
and expected vertex and face counts. The source and destination may share an
image. A failed projection or mismatched face index leaves renderer RAM and
the receipt unchanged. Host scratch may change.

The bound projection probe compares this path with direct projection for 59
uniquely bound nodes and 532 faces from the pinned title capture. It relocates
the destination workspace and checks the serialized values and rejection of
a changed face index. This does not establish the live node mapping or frame
scheduling.

### Live node pointer traces

Three Ymir `--debug` runs loaded the same authenticated Japanese state in
CLI slot 3, then pressed A at capture frame 1 for two frames. Each captured
four frames. The read filters were 0608F07C, 0608F080 and 0608F0C2, with
register snapshots and no dropped rows. The [operator evidence](
/Volumes/Extern-disk/firestaff-evidence/nexus/ymir-live-node-20261221/)
contains the separate receipts, register traces and final high-RAM images.

The 244 entry reads and 244 pointer reads agree in CPU/frame order on the
node and projection pointers. Paired write captures contain 244 node
initializations. Their face and visibility pointers match the pointer reads
in order for each node and frame. The recorded face counts bound the gate
indices. The write trace also contains 320 command-count increments, each
advancing its node's count by one. The 648 gate reads admit source-ordered
correspondences using the 12-byte face and 4-byte visibility strides. Of
these, 580 have one candidate entry under the ordering constraint, 64 have
three and four have five. The runs have different final RAM hashes and
cannot establish a unique live association for the ambiguous entries or
cross-CPU order. These traces do not establish frame parity.

The paired captures trace writes to 06096924..06096983 with a row limit of
100000 while reading 0608F080 or 0608F0C2. Their register and write CSV hashes
match the corresponding separate captures. The analyzer checks these hashes
and the complete, zero-drop write receipts.

```sh
python3 -B scripts/analyze_nexus_live_node_trace.py <evidence-directory>
```

### SH-2 command stores and VDP1 records

The paired [command-write capture](
/Volumes/Extern-disk/firestaff-evidence/nexus/ymir-live-node-20261221/packet-writes/)
records SH-2 writes to the command pool and the VDP1 command trace in the
same Ymir run. The SH-2 trace has 8,866 rows and no dropped rows. For each
of frames 0 and 1, all 132 textured and 28 flat face commands have a unique
VDP1 match on their control, colour, drawing mode, corners and applicable
texture fields. Link and reserved words are excluded because the transfer
can rewrite them. Within the same numbered frame the textured Gouraud word
differs by +0x1870 in frame 0 and -0x1870 in frame 1. Comparing the SH-2
stores with the other frame's VDP1 records gives an exact Gouraud match for
all 160 commands in each direction. This is consistent with alternating
command buffers and a display consuming an earlier submission. The sample
does not establish the full scheduling or buffer ownership. Command ordering,
texture ownership and final pixel composition remain open.

```sh
python3 -B scripts/analyze_nexus_command_transfer_trace.py <packet-writes-directory>
```

### Scene traversal and renderer mesh initialization

The [paired Ymir trace](
/Volumes/Extern-disk/firestaff-evidence/nexus/ymir-live-projection-join-20261221/)
records the scene-node stores at 06089CD8 and the renderer's mesh-header
reads at 06089EC4 in the same run. In frames 0 and 1, each traversal stores
62 nodes. The first is the root. The following 61 nodes match the 61 renderer
initializations in order through their mesh pointers at scene offset 24.
They reference 20 distinct meshes and 653 faces across instances per frame.
Both traces are complete with zero dropped rows. The analyzer checks their
identities and bounded source spans. The paired renderer slots are reused,
so this establishes initialization order and mesh identity for this sample.
It does not establish a general live association for every face or prove
the final frame composition.

```sh
python3 -B scripts/analyze_nexus_live_mesh_initialization.py <capture-directory>
```

The [slot trace](
/Volumes/Extern-disk/firestaff-evidence/nexus/ymir-live-projection-slots-20261221/)
also records the six stores that initialize the two face-processing slots.
For all 122 initializations, the first slot receives half the faces rounded
down and the second receives the remainder. Face pointers advance by 12 bytes
per face and visibility pointers by four bytes. The native pair binding checks
these ranges against the scene mesh. The paired projection workspace uses the
validated slots to load and publish the shared projection results.

The slot verifier replays the observed stores into a RAM image and checks
binding and rejection of an altered pointer. The bound projection probe also
compares paired workspace results with direct projection on 59 retail meshes.
The runtime still needs to supply the active scene transform and renderer
context at the correct point in the frame.

```sh
python3 -B scripts/verify_nexus_processing_pair.py <capture-directory> <native-library>
```

The title bootstrap also publishes the bounds work context at 060969AC.
The SH-2 block at 06089190 copies five live scene pointers and writes five
fixed work-record addresses. The bounds batch verifier compares every RAM
byte after this block against SH-2 execution, including altered pointer values.
The initialization alone does not establish a valid projected title frame.

```sh
python3 -B scripts/verify_nexus_bounds_batch_sh2.py \
  <DM.BIN> <cell-bounds-capture>/wram-hi.bin <native-library> --context-only
```

The title graph publishes the first allocated node's callback from the
retail literal at 06012CC0. The store at 06012BD6 writes it at node offset
44. The title Ymir capture independently contains 0601484A at that offset
on the first child of the static root. Other freshly allocated nodes retain
their initial zero callback. Executing this callback remains a separate
requirement for native title traversal.

After the two bounds passes, the traversal publishes the face-work modes and
callback addresses at 06096924 and 06096954. The SH-2 block at
06089DA8..06089DE6 derives both from the node's word at offset 10 and the
live callback table. The context-only verifier compares complete RAM images
for signed flag cases and distinct callback-table entries.

The rendered bounds walk registers the face work at 06096924 and 06096954
and executes both through the live node submission path. The caller supplies
the live renderer context and handles any additional node callback. A replay
of the pinned cell-bounds capture processes 121 faces and submits zero commands
with the captured renderer state. The replay compares the composed walk with
the individual operations and checks that callback rejection preserves RAM.

```sh
python3 -B scripts/verify_nexus_bounds_batch_sh2.py \
  <DM.BIN> <cell-bounds-capture>/wram-hi.bin <native-library> --render-walk-only
```

### Scene packet order

`nexus_v1_scene_bucket_sequence` reads the two worker bucket tables and
returns high work RAM packet addresses in the order used by the retail
linker at `0608D678`. It validates the packet counts and rejects cycles,
duplicate indices and out-of-range links. It leaves the source links
unchanged and does not submit VDP1 commands.

The title platform test checks the sequence against the staged retail
scene walk. The SH-2 verifier compares the order with the original linker
for 26 controlled bucket layouts using the pinned retail program and Ymir
snapshot. These layouts exercise the linker and do not represent captured
game frames.

```sh
python3 -B scripts/verify_nexus_scene_bucket_sequence_sh2.py <DM.BIN> <wram-hi.bin> <native-library>
```

### Scene packet link stores

`nexus_v1_scene_bucket_link` applies the full-range retail 0608D678 link
stores to a verified high-work-RAM image. It clears bucket heads and writes
VDP1 link words into the preceding source packets. The returned last packet
retains its original link until the caller closes the command list. The
implementation rejects overlapping pools and tables before changing RAM.
It preserves the full SH-2 first-link register value and stores the low word
in packet links. This operation does not transfer packets to
VDP1 or establish pixel parity.

The SH-2 verifier compares the resulting RAM, first link and last packet
against the retail routine for 30 controlled layouts using pinned retail code
and a Ymir RAM snapshot. The title platform test also exercises the linker on
the bootstrapped scene.

### Host command-list materialization

`nexus_v1_scene_bucket_materialize` links the source pools and copies their
32-byte packets into a separate host VDP1 VRAM image. The destination follows
the published bus base and command count. It checks the link base against the
bus offset and rejects out-of-range destinations before changing either image.
The physical pool order is preserved and the link words select execution order.

This is a host replay of the command layout. The hardware transfer mechanism,
framebuffer scheduling and final list termination remain separate. The focused
unit test checks placement and rejection without modifying either image.

### Live packet origins

`nexus_v1_scene_bounds_render_frame_recorded` runs the same frame walk while
recording the scene node, processing node, face index and address, packet address
and bucket for every submitted face. The ledger is published with the RAM
image only on success. A capacity failure leaves the image and outputs intact.

The retail title integration test compares the recorded and unrecorded RAM
images and checks that every packet in the linked bucket sequence has exactly
one origin. These addresses describe live work RAM. Resolving them to unique
DGN face and material owners remains a separate verification step.

### Resolve live packet faces to Structure3

`nexus_v1_relocated_scene_face_bind` resolves a recorded scene node and live
face address through the authenticated Structure3 directory. The directory
binding checks mesh headers, vertices and face indices. The selected face is
then checked against the complete source row and the supplied material
relocation base. The result identifies the directory entry, face index and
byte offset within the source payload. External meshes and changed rows are
not assigned a Structure3 owner.

The retail title integration test resolves recorded packet origins, rejects
misaligned face addresses and checks that an incorrect material base fails
for relocated faces. This establishes source-face identity for accepted rows.
Texture bank ownership, remapped faces and final raster admission still need
separate checks.

### Rasterizing source-bound packet bytes

The VDP1 packet decoder preserves the bus-order command words, corners, link,
Gouraud address and reserved word. Its descriptor index is supplied separately
because the packet does not contain that index. The bank-packet raster entry
point derives the index from the authenticated static face and bank base, then
checks the descriptor, texture bytes and active palette through the existing
source-bound raster path. It rejects unsupported packet types and mismatched
bank data.

The retail projection test compares the packet entry point with the typed
command path and checks rejection after a source-word mutation. This provides
a checked route for individual recorded packets. A complete live frame still
requires source ownership for every admitted command and ordered composition.

### Ordered packet ownership plan

`nexus_v1_scene_packet_plan` combines the recorded origins with the retail
bucket order and resolves each packet to its Structure3 source row. It rejects
missing or duplicate packet origins and publishes the plan only on success.
External and invalid rows retain their explicit ownership status. The packet
bytes are copied before link rewriting and do not authorize rasterization.

The bootstrapped title test with provisional depth reports 119 bound packets
and 24 external packets, with zero changed or invalid rows. The external
meshes require their own source binding. The test also rejects duplicate
origins. The frame remains subject to texture-bank and raster-state checks.

### Procedural grid face ownership

`nexus_v1_title_scene_grid_face_bind` resolves a live floor or ceiling face
through the authenticated title grid layout. It regenerates the grid into
private RAM from the current level and camera cell, compares the mesh header,
vertices and selected face, and returns the generating cell and material words.
Ceiling faces use the original cell's vertex group after compaction. A changed
face, misaligned address or non-grid mesh is rejected.

All 24 external packets in the provisional title walk bind to this grid in
the platform test. Together with the 119 Structure3 rows this accounts for all
143 packet origins in that test. Texture-bank binding and raster state remain
separate requirements for drawing.

### Rasterize the recorded title packet sequence

`nexus_v1_title_rasterize_recorded_packets` consumes the recorded work-RAM
origins in retail bucket order. It resolves Structure3 and generated grid
faces, checks their source texture against the active bank, and draws into a
private scratch surface. The indexed CLUT relocation checks the original
command colour against the live renderer colour base before selecting the
host bank's palette allocation. The source packet remains unchanged.

The current path supports indexed textured packets with relocatable CLUTs.
Unsupported command types, missing ownership and failed bank joins reject the
frame without publishing the output or receipt. The caller supplies verified
clip and raster state. The scratch surface and texture workspace may change
on failure.

The bootstrapped title test draws all 143 packets in its provisional-depth
walk. Its 137,699 pixel writes match individual checked draws and the complete
word and owner surfaces compare equal. A changed face address rejects the
frame without publishing. This test does not establish parity with a specific
retail display frame or advance the title session.

### Owned title session packet preview

`nexus_v1_title_session_render_recorded_packets` provides an opt-in preview
of the current owned title RAM. It stages the depth and scene walk, records
packet origins and invokes the checked ordered raster path. It leaves the
session and caller output unchanged on failure. The caller initializes the
VDP1 word surface before drawing.

The platform integration test compares the preview with the independently
assembled packet draws. The preview uses provisional depth bounds and the
session's supplied raster state. The existing presentation path remains in
place while frame timing, display composition and pixel parity are verified.

### Recorded title preview

The owned title session exposes an opt-in RGBA preview using the recorded
packet walk and the title display inputs. It does not advance the session
on its own. The preview has not established
hardware frame parity. In particular, the startup seed precedes the normal
layer enable operations, and the renderer's lighting context and the
relationship between submitted and displayed command buffers still require
verification. The platform handoff test checks deterministic output and
atomic rejection of an undersized destination.

The state-three color-control operation also clears the NBG0 ratio byte.
Leaving it at the initial value of 31 makes the bitmap transparent in the
compositor. The SH-2 comparison now covers both the initial ratio and the
state-three zero-ratio transition using `verify_nexus_title_color_ratio_sh2.py
--state3`. The platform session test advances the source fade and checks the
recorded preview after the transition. The preview still lacks pixel-level
comparison with a matching hardware frame.

The recorded preview also applies the pending shade setup from SH-2
`060894D0..06089514` before walking the scene. The selected pool word
provides the command colour base and the two shade cursors. The helper
rejects selectors outside the two known pools before modifying RAM.

`verify_nexus_scene_prepare_shade_sh2.py` compares the complete work RAM
with execution of the retail prefix for the idle case and both selected
pools. The harness supplies controlled pending flags and cursor values to
exercise the branches. This verifies the setup routine, and leaves the
producer of the pending flag and display timing to be verified separately.

The bounded pool switch at `06083572..060835D8` toggles the selector,
publishes the selected record, marks shade setup pending and writes the
command-buffer terminator. `nexus_v1_scene_select_render_pool` applies
these stores to caller-owned work RAM and VDP1 VRAM after checking the
selected bus address. It rejects invalid selectors and overlapping images.

`verify_nexus_scene_select_pool_sh2.py` compares the complete work RAM
(excluding the harness stack) and VDP1 VRAM against the retail routine for
both selector values and three arguments. The harness supplies controlled
pool records. The helper is independent of the title bootstrap until its
call timing and ownership are established.

The title bootstrap now fills both reserved Gouraud buffers from the
retail luminance levels. Their addresses come from the two pool records
at `06095234` and `06095244`. Both 256-byte tables match the Ymir title
VRAM capture at address units `1814` and `3084`. The loader rejects
overlapping ranges before writing either table. The platform session
regression checks both tables after bank restoration.

The composed diagnostic preview stages the frame-start pool switch and shade
setup on private memory before recording packets. The source main loop calls
`0601128E` from `06011076`, before the title update. The packet-only API
retains its existing snapshot semantics. The preview does not advance the
owned session. The owned scene presentation uses its output when the
recorded composition succeeds, with the host rendering retained as a fallback.
The menu presentation also attempts the recorded composition with the
published menu sprites, retaining the host result on failure.

The pinned bootstrap preview now has 48,710 nonblack pixels in the host
regression. This count detects a regression in the diagnostic path. It
does not establish pixel parity with an emulated display frame. In
particular, frame timing and the displayed command-buffer selection still
require a matched Ymir capture.

The scene presentation retains the host render to publish the next camera
and window state, then uses the recorded composition for the owned frame.
The platform regression compares the presented scene with the recorded
composition after the source fade. This path currently performs both renders.

The owned menu renderer now composites the published source sprites over
the recorded scene using their source palettes. The configuration page
continues to use its existing renderer. The platform test optionally
reads the pinned title capture from `FIRESTAFF_NEXUS_TITLE_CAPTURE_DIR`
and joins its authenticated menu descriptors to the bootstrapped scene.
It checks both selection changes and equality with the presented menu.
This mixed-state test verifies composition and ownership without claiming
a matching hardware frame.

## Source bootstrap title route

The ordinary launcher can install the Japanese title scene from the
hash-verified DM.BIN, RHIFIX.BIN, RLOWFIX.BIN and LEV00.DGN platform
bootstrap. It keeps the capture verification flag separate. The source
menu currently overlays authenticated TITLE.BIN sprites on the scene
because the bootstrap does not publish the runtime menu descriptor table.
This is a bounded presentation path and does not establish frame-by-frame
Saturn parity. Other regions retain the existing route.

The `m11_nexus_source_title_real` test starts M11 without a title capture
and exercises the prompt, menu selection and configuration page with
the real Japanese files. Set `FIRESTAFF_NEXUS_LAUNCHER_FIXTURE_DIR`
to the extracted retail directory to run it. The launcher can still
report blocked startup surfaces for other required assets.


The platform integration test also executes state zero from the installed
bootstrap. The first state-one camera word is 39 for this retail fixture,
so the zoom transition remains pending until camera motion is published
to work RAM. A controlled real-level test now applies northward movement
through the collision and placement routines until the camera word reaches
32, then verifies the state-one zoom and state-two map upload. The test
supplies movement inputs. The launcher does not yet schedule the original
title movement.

The title map transfer table is embedded in the MAPD record of TITLE.BIN.
The five longwords at record offset 0x28 are relative to the table itself.
In the retained title frame, the loaded record begins at 060B7FF8, the
table is at 060B8020, and 06082D08 points to the table. The complete loaded
record differs from the source only in these five relocated pointers.

`nexus_v1_title_mapd_load_transfer_table` copies the authenticated record
to a caller-owned work-RAM allocation, relocates the pointers and publishes
the table address. The platform session test checks the complete record
against the retained frame's hash and resolves all five tilemaps.

The source bootstrap applies this relocation inside its existing TITLE.BIN
allocation. The retained MAPD address agrees with the record's offset within
that allocation. The bootstrapped title test crosses the zoom gate, verifies
all five map uploads and advances through the prompt acceptance. The owned
session publishes each NBG1 upload with the corresponding work-RAM frame.

The source scene compositor now copies the MAPD palette to CRAM bank two
alongside the NBG0 palette. The 32 bytes match the retained Ymir title
capture at CRAM offset 0x400. The platform test verifies this hash and
checks that adjacent CRAM bytes remain unchanged.

The source bootstrap regression also checks the state-four timeout after
prompt acceptance. Once the outer handoff is requested, subsequent title
steps preserve the work RAM until the outer owner handles the transition.


The title normal-display operation accepts both NBG1 character formats seen
in the retail platform setup and the title tile path. The native operation
is checked against the original SH-2 instructions for all three normal
backgrounds using the authenticated title HUD work-RAM capture. The
verification also exercises enable and disable with different register seeds.

The independent bootstrap test includes the bounds-context initialization
after the depth setup. This publishes the live scene pointers and bounds
records at 060969AC and 060969C0. The optional real-DGN test compares the
composed bootstrap against the independently executed stages. The test
passes with the Japanese DM.BIN, LEV00.DGN and retained title work RAM.


The outer title frame prefix at 06040150 adds the caller's tick count to
06082D58 using a wrapping long addition. The signed comparison uses the
retail word 0x0528. At or above that threshold, a clear 06082D54 latch
causes the 0601EC24 probe, an optional 0601EBCE call, and the latch store.
A pending service at 06080C8C runs first. The projection leaves the
subsequent title-state dispatch separate.

The SH-2 verifier compares the original prefix with the native projection
at the threshold, with a pending service, with a set latch and across
signed overflow. It also checks rollback on callback failure.


The owned title session can run the outer prefix and the state dispatcher
as one frame through `nexus_v1_title_session_step_outer_frame`.
The session retains its previous RAM and presentation state until both
steps succeed. Tests exercise failure in the prefix and in the following
state-zero transfer using the retail bootstrap. External callbacks remain
responsible for their hardware effects. The main host idle loop still needs
to schedule this source frame path with the original camera motion.

The session also exposes `nexus_v1_title_session_step_outer_idle_frame`
for frames whose sound service requires no hardware call. The source probe
returns zero when its service flag is clear. The session handles the
VRAM clear and TITL palette operation internally and rejects external
services it cannot execute. Retail bootstrap tests cover the first frame
and the timing threshold through this entry point.

While state one remains above the source zoom gate, a frame with no service
calls updates the timer in place. The scene and cached presentation stay
valid. Frames that need a service or enter the zoom path use the full
transactional dispatcher.

The outer dispatcher at 0601107E selects 060319A0 for state four.
States three, five and eight select 0601F3F8 with arguments two, three
and one respectively. The return from 060319A0 replaces the state before
the remaining tests. The session reports the state-eight call in
`outer_call` when it reaches the handoff. The SH-2 verifier compares the
branch sequence for nine states and checks the state-four return path.

The reported 0601F3F8 call enters the outer loader. Its mode-two prefix
copies the block at 00204000 to 0020C000, including the four-byte length
header. The bounded `nexus_v1_title_outer_loader_copy` applies this
overlapping copy to a supplied low RAM image. Other modes skip the copy.
The following header check and hardware initialization remain separate.
The SH-2 verifier compares the copy arguments and bytes against the
retail instructions using a pinned low RAM capture and derived lengths,
including wrapping addition.

`nexus_v1_title_outer_loader_prepare` stages both work RAM images through
the copy, header check and initializer. The caller handles the source
error routine and hardware initialization through the callback. The
pointer at 060792AC is reloaded after initialization, then the mode is
stored at header offset eight. The function publishes the target
00200010 for the host to handle. Callback rejection or an invalid pointer
leaves both images and the target unchanged.

The loader verifier uses pinned high and low RAM captures. It compares
the header and mode stores with the source instructions while modeling
the hardware callback, and checks rollback and pointer replacement.

The 0601F2D8 initializer calls 28 system services in order. The
`nexus_v1_title_outer_loader_system_calls` projection supplies their
vector addresses and defined arguments from the live high RAM image.
The host can use this plan inside the loader callback. It owns the
interrupt mask, vector registration and final system operation.
The verifier executes the retail instruction sequence with caller-saved
registers clobbered after each service and compares every call.
The [Saturn system manual](https://www.infochunk.com/saturn/segahtml_en/prgg/sysg/prog/hon/p02_11.htm)
describes the interrupt vector registration service.

`nexus_v1_title_outer_loader_prepare_system` executes the service sequence
through a caller-supplied callback. Handler pointers and the final mask are
reloaded before each corresponding call, matching the source instruction
order. Rejection rolls back the staged work RAM and leaves the target
unpublished. The callback must stage or roll back any external effects.
The verifier exercises live handler replacement and failures at several
positions in the sequence. Host interrupt dispatch remains to be connected.

The bounded `nexus_v1_title_system_apply` callback records master interrupt
handler registrations and the SCU mask in caller-owned state. It implements
the loader's SYS_SETSINT, SYS_CHGSCUIM and SYS_SETSCUIM operations using
the [system manual](https://www.infochunk.com/saturn/segahtml_en/prgg/sysg/prog/hon/p02_11.htm).
Callers must stage this state alongside the RAM and publish it only after
successful preparation. Register side effects, interrupt delivery and execution
remain host responsibilities. The verifier checks the registrations, mask
calculation and rejection of invalid calls.

`nexus_v1_title_outer_loader_prepare_with_state` stages the registration
state with both RAM images. It publishes the state only after the loader
successfully validates the reloaded header pointer. Existing registrations
outside the loader's writes are preserved. The verifier checks successful
publication and rejection after the system calls have run.

After the error handler's reporting calls, the source reloads the header
pointer and writes the `Ld` signature and two zero longwords.
`nexus_v1_title_outer_loader_reset_header` implements these final stores
on bounded work RAM, preserving bytes six and seven. The caller can invoke
it from the loader error callback after reporting. The verifier compares
the stores with SH-2 execution at several derived pointer positions and
checks rejection of an invalid pointer.

The tail jump to 00200010 enters a second dispatcher in low work RAM.
`nexus_v1_title_low_dispatch` models its index store, signed range check
and live function table lookup. The captured dispatcher accepts indices
0 through 25 and rejects empty entries. It returns the indirect target
and the caller's R5 argument for host execution. A rejected index still
updates 002007F4. The code identity check excludes the mutable table.

The SH-2 verifier compares all indices and rejection paths against the
captured dispatcher, including a changed table entry. The loader's final
R5 value requires evidence from the system service return before a
downstream routine that uses it can be executed.

The index-three low routine initializes the descriptor at 002007F8 and
calls through the trampoline at 002004B2. The captured master vector
at 0020000C leads to 0602075C, whose live table selects 06020798 for
command three. `nexus_v1_title_low_mode3_prepare` applies the descriptor
stores. `nexus_v1_title_low_mode3_sound` builds the eight-byte packet
from the descriptor's low bytes and inserts it into the first free
060792EC queue slot. A full queue returns slot -1 for the caller to handle
through the source error path at 06024084. The verifier compares packet
construction with SH-2 execution and tests both free and full queues.

Index one at 002000C2 makes two ordered command-six calls through
002004B2. `nexus_v1_title_low_mode1_prepare` applies each descriptor
phase separately, allowing the host to handle a failed first call before
the second stores. The second phase replaces the first longword of the
eight-byte packet at 002007FC and clears the following longword.
`nexus_v1_title_low_mode1_sound` checks the live command-six handler and
queues that packet using the source's free-slot convention. A full queue
returns slot -1 for source error handling. The SH-2 verifier compares both
descriptor phases and both packet contents with the retail instructions.

`nexus_v1_title_low_mode1_execute` stages both work RAM images and executes
the two descriptor and queue operations in source order. A full queue
invokes the source error call before the next phase. The callback receives
the live error target and arguments and can modify the staged images.
Callback rejection or a later failure leaves the original images unchanged.
The verifier exercises normal insertion, recovery that frees a slot between
the calls, and rejection with rollback.

The complete index-three path sends a second packet at 060207E2.
Its first four bytes are replaced and its last four retain the first
packet's values. `nexus_v1_title_low_mode3_execute` stages both packets,
handles the first queue failure through the source error call, and applies
the 06024248 event queue reset. The second enqueue's return is ignored by
the source. An enabled sound service is delegated to the host after the
reset. Callback rejection rolls back both work RAM images. The verifier
checks the second packet against SH-2 instructions and exercises queue-full
recovery and service rejection.

`nexus_v1_title_outer_execute` connects loader preparation, master system
state, the live low RAM dispatch table and the admitted mode-one and
mode-three routines. It stages the work RAM and system state until the
whole operation succeeds. Empty or out-of-range entries retain the source
rejection behavior. Other target routines remain unavailable. The caller
supplies the live low RAM image and handles external callbacks. The verifier
covers both admitted modes, a changed table entry, rejection and rollback.
The title session still needs a source-owned low RAM image and a connection
to this entry point for automatic handoff.

The authentic SLEV00.BIN contains the low RAM program beginning at
00200010. Its 2,388 bytes match the captured image outside the writable
descriptor area. `nexus_v1_title_low_load_slev00` installs the verified
source bytes at that address and preserves the preceding 16 bytes and
remaining RAM. It does not import the capture's runtime pointer changes.
The caller owns initialization of the header and master vector at
0020000C and any subsequent source writes.

The loader verifier accepts `--slev00 <SLEV00.BIN>` to check the source
identity, placement against the pinned capture, preservation of surrounding
RAM and rejection of altered or truncated files. The source placement is
established by the matching code and absolute addresses. The original
disc-read timing remains to be traced.

## Cold-start overlay and header

The authentic 0DMSTRT.BIN initializes the low RAM header before entering
the overlay at 00200010. Its instructions at 060100A2 through 060100BC
write the Ld signature and mode one, preserving bytes six and seven and the
vector at 0020000C. The boot image also stores 00200000 in its own global
at 060135BC. `nexus_v1_title_low_boot_header` applies the low RAM writes.
The boot image's filename literal selects SWTCHR.BIN. The SLEV00.BIN
placement above describes a later overlay and must not be used as evidence
of the cold-start entry sequence.

`nexus_v1_title_low_load_swtchr` installs the verified SWTCHR.BIN bytes at
00200010. The verifier accepts `--boot <0DMSTRT.BIN>` and
`--swtchr <SWTCHR.BIN>` to check source identities, the filename, the header
stores against SH-2 execution and overlay placement.
`nexus_v1_title_swtchr_entry` executes the overlay's entry through the
device selection and first nested call. The host executes 00203504 and
any required error handler on staged RAM. The next call is 00200064.
After that call returns its descriptor pointer,
`nexus_v1_title_swtchr_resume` applies the mode store, checks the live
descriptor and resolves the call to 06010000. When the error handler
intervenes, the returned R4 is unspecified and represented as zero.
The verifier compares both boundaries with retail SH-2 execution.
The nested routines and the boot-image call still require host execution
before startup parity can be claimed.

`nexus_v1_title_swtchr_irq_check` models the 002001E6 check used by
the descriptor code. It reads the supplied 25890008 status word and
delegates an asserted bit-five error to the live vector at 0600026C.
The verifier executes the retail routine with clear and asserted status
bits and compares its return value and error transfer.

The descriptor path at 00200064 initializes the owner and status globals
after the interrupt check. `nexus_v1_title_swtchr_descriptor_begin`
resolves the call to 002036BC. The resolver reads the live table at
0020961C, checks the type and callback, and returns either the service
call at 00205076 or the -8 error transfer to 00204660.
After the service returns, the descriptor resume resolves the status
call with -9 for a negative result or zero for success.

`nexus_v1_title_swtchr_status` applies the source's status remapping,
stores the status in the live descriptor and invokes its callback when
present. Both RAM images are staged. The SH-2 verifier checks these
boundaries with low and high RAM tables and different status values.
The host still needs to execute the service at 00205076 and the rest of
the descriptor routine before returning a descriptor to the overlay entry.
`nexus_v1_title_swtchr_descriptor_finish` resolves the following
0020385A call from the service and status returns. The verifier checks
both signed return paths against the retail instructions.

The following 0020385A routine validates the live descriptor index when
its callback is present, then scans the record pool at base plus 0C60
with a stride of 00A8. `nexus_v1_title_swtchr_record_prepare` claims
the first free record and resolves the call to 00204774. An invalid
index or full pool resolves the corresponding error call to 00204660.
The verifier compares both RAM images and call arguments with SH-2
execution for free, occupied, full and invalid cases.

`nexus_v1_title_swtchr_record_init` initializes the allocated record
using the stores at 002058EC, preserving the field at offset 48.
It resolves the call to 0020621A with the record payload and the
preceding offset and argument. `nexus_v1_title_swtchr_record_finish`
clears the two callback fields on a successful return and returns the
record address, or returns zero on failure. The verifier compares the
initialization and return stores with retail SH-2 execution in both
work RAM regions. Execution of 0020621A remains a separate requirement.

`nexus_v1_title_swtchr_record_execute` connects validation, allocation,
initialization and the 0020621A service call. The host supplies that
service through a callback operating on staged work RAM. The function
returns the next status call and the record address used by the
enclosing routine. Rejected callbacks leave both original RAM images
and output arguments unchanged. The verifier checks the combined
sequence against the source instructions, including service failure,
pool exhaustion and callback rejection.

`nexus_v1_title_swtchr_service_execute` executes the nonzero descriptor
path at 0020621A. It applies the source's alignment, format selection,
page count and record stores, then invokes 002069E0 on staged RAM.
The zero descriptor path reads low addresses outside work RAM and
remains unavailable. The SH-2 verifier compares the supported path
across format flags and service results.

`nexus_v1_title_swtchr_record_execute_native` connects this service to
record allocation and initialization. The remaining 002069E0 operation
is supplied by the host. The verifier checks the combined sequence and
rollback on callback rejection.

`nexus_v1_title_swtchr_object_execute` models the 002069E0 object
initialization and both 24-entry pools. It forwards the remaining calls
to the host on staged RAM. The six-byte source stack packet is passed
explicitly to the 00207320 callback. The verifier compares pool allocation,
stores, call order and failure paths against the retail SH-2 code using
both work RAM regions.

`nexus_v1_title_swtchr_record_execute_objects` connects the record,
descriptor service and object initialization. The hardware-facing calls
at 00207320, 00207866, 00207C06 and 00206BCC still require host
implementations. The descriptor service's zero-pointer path remains
unavailable.

`nexus_v1_title_swtchr_flush_execute` models 00207C06, including the
temporary timer value, repeated 00207A5C calls and timer reset through the
live global pointer. The caller supplies a call budget. Callback rejection
or budget exhaustion leaves the original RAM unchanged. The verifier
compares the loop against retail SH-2 execution with low and high RAM
pointers. The 00207A5C work remains delegated.

`nexus_v1_title_swtchr_tick_expire` executes the expiry branch at
00207A5C when decrementing the live timer produces a signed value of zero
or less. It stores the decremented value before calling 00208598 and returns
three. Continuing timers and the zero-timer path remain outside this
function. Retail SH-2 comparisons cover expiry and signed wraparound.

`nexus_v1_title_swtchr_reset` implements the 00208598 work-area reset.
It preserves the two bytes skipped by the source loop and resets the
scattered fields at their source offsets. The verifier compares the
entire work RAM images against retail SH-2 execution.
`nexus_v1_title_swtchr_tick_expire_native` connects this reset to the
supported timer-expiry branch and verifies the combined execution.

`nexus_v1_title_swtchr_flush_native` connects the flush loop to native
timer expiry and work-area reset. The host callback handles continuing
and zero-timer paths. The combined verifier uses a controlled callback
to reach expiry on a subsequent iteration and compares both RAM images
with the retail instruction execution.

`nexus_v1_title_swtchr_prepare_execute` models 0020763E, including
the live guard flag, cleanup calls, status test and descriptor type errors.
The host supplies the remaining subroutine results on staged RAM.
The 002087AA callback receives the four-byte zero stack packet.
The verifier compares call routing, status and both work RAM images
against retail SH-2 execution across guard, type and status cases.

`nexus_v1_title_swtchr_tick_error_native` connects the timer-expiry
and preparation-error paths of 00207A5C. A successful preparation
continues into the remaining tick routine and is rejected without
publishing state. Retail SH-2 comparisons cover timer and error cases.

`nexus_v1_title_swtchr_tick_execute` covers the complete 00207A5C
control flow, including preparation, expiry, callback dispatch and the
eight-entry loop. The host supplies the remaining subroutine results.
The 00207BA0 callback receives a mutable stack counter and 002087AA
receives the four-byte packet. The verifier compares the source's
routing, counter updates, return values and work RAM across the tested
paths. The host implementations of the delegated routines remain required.

`nexus_v1_title_swtchr_slot_ready` reads the live slot fields selected
by 00207B28. `nexus_v1_title_swtchr_tick_execute_native` uses that
check and implements the 00208572 status-mask test around the delegated
002032EA status read. The verifier compares all slot indices and the
composed tick against retail SH-2 execution. Other tick services remain
host callbacks.

The native tick bridge also resolves the 00207BA0 dispatch to the
selected handler at 00207C26 through 0020821C. The host receives the
handler target and mutable source counter. The verifier checks the
dispatch against the retail branch instructions.

`nexus_v1_title_swtchr_slot_one` executes the 00207DA0 handler.
The native tick bridge uses it for slot one and resolves its status-mask
check through 002032EA. The verifier exercises both callback outcomes
and compares the state transitions and counter with retail SH-2 execution.
The native bridge also models 00208808 packet construction and 00208610
status-byte storage. It delegates 00208FCC and the 00204D12 byte read.

`nexus_v1_title_swtchr_slot_two` models the 00207E02 state machine,
including the remaining-length calculation, transfer state and completion
stores. The host supplies 00208B2E, 00208B72 and 00208BA0. For the first
call the counter argument points to two writable source stack words.
For the last call it points to the second word. The verifier compares
the state paths and work RAM against retail SH-2 execution. The native
tick bridge dispatches slot two through this implementation.

`nexus_v1_title_swtchr_slot_three` models 00207F56 and is used by
the native tick bridge for slot three. The host supplies the transfer
and completion calls at 00208D0E and 00204F70. Retail SH-2 comparisons
cover the state transitions, callback outcomes and source counter.

`nexus_v1_title_swtchr_slot_four` models 00207FE4, including the
transfer, status masks, error transfer and counter updates. The native
tick bridge dispatches slot four through it. Retail SH-2 comparisons
cover the tested state and callback outcomes.

`nexus_v1_title_swtchr_slot_five` models 002080F8 and connects the
native tick bridge to its state transitions. The verifier compares
the state, counter, callback routing and both work RAM images against
retail SH-2 execution. Transfer services remain delegated to the host.

`nexus_v1_title_swtchr_command_execute` builds the five-byte
00208A28 and eight-byte 00208AAA command packets for 00208FCC.
The callback receives the packet for the duration of the call.
Retail SH-2 comparisons cover byte truncation and the returned value.

`nexus_v1_title_swtchr_slot_six` models the 002083F4 queue handler
and connects it to native tick dispatch. It emits the source command
packet, records the status byte, compacts the remaining records and
updates the queue flag after the status check. The implementation rejects
queues larger than 255 entries. Retail SH-2 comparisons cover empty queues,
sentinel fields and stopping at each tested entry.

The command helper also models 00208E70 and 00208E98, including the
512 status selector and the three low bytes of the second argument.
The verifier compares both packets with retail SH-2 execution.

`nexus_v1_title_swtchr_slot_seven` models 0020821C and is connected
to native tick dispatch. Retail SH-2 comparisons cover state transitions,
status checks, command errors and preparation errors. The query at
00208EC0 is implemented by `nexus_v1_title_swtchr_query_execute`.
Its 00203392 callback receives the eight-byte command packet, two writable
words containing the device response and R6 set to one for the source
transfer mode. The helper decodes the three output values in source order.
The device service remains a host callback.

The composed native tick verifier also enables all eight dispatch entries
in the same iteration, with the work area placed in each WRAM bank.
It compares the return value, callback order and both RAM images with
retail SH-2 execution. Individual state and error paths remain covered by
the separate slot comparisons.

`nexus_v1_title_swtchr_start_execute` composes the cold overlay entry,
descriptor resolution, status updates and record initialization through the
002001E6 interrupt check after the null-record initializer. The source overlay
must be installed first. Host callbacks
provide device services, including the low-RAM-only entry and status calls.
The verifier compares the invalid-descriptor path with retail SH-2 execution
and checks the successful object call sequence and rollback. The successful
composition uses a controlled device response. Integration with the complete
game startup and real device services remains unverified.

The second interrupt sample can return through the 06010000 boot handoff.
On the normal path the record result is discarded and the interrupt result
becomes R4 at 00203AA6. The null-record initializer executes the two status
updates at 00203AB6 and 00203AF2. Its verifier compares the resulting RAM,
status and callback order with retail SH-2 execution, including rollback.

`nexus_v1_title_swtchr_start_finish` continues from the third interrupt
check through the return at 00200186. The caller supplies the two source
stack words. The helper applies the source counter and address updates,
checks the mapped copy spans and returns the address of the status word.
The verifier executes the retail continuation with explicit stack values
and compares both RAM banks, the frame and return address. The later boot
handoff still needs the actual runtime stack and device services.

`nexus_v1_title_swtchr_start_boot` composes the cold entry, interrupt checks,
stack continuation and return to 06010000. It accepts four interrupt samples
and the two live stack words. Retail SH-2 comparisons cover the composed
handoff for both modes and the tested error path. Device callbacks and stack
contents must come from the host runtime. The platform title bootstrap does
not yet supply these inputs or execute this entry point.

`nexus_v1_title_swtchr_work_initialize` implements the internal 002044C0
work-table initialization and its 00204480 callback table setup. It writes
the source function addresses and clears the source fields and record flags.
The SH-2 verifier covers both WRAM banks, the cold descriptor address, and
zero, positive and negative counts. Device initialization around this routine
remains delegated to the host.

`nexus_v1_title_swtchr_work_clear` executes the null-argument branch of
00203678 and the following status service. The source branch delay slot
also clears the word at table offset 009C. Retail SH-2 comparisons cover
both WRAM banks, the cold table address and the occupied callback path.

`nexus_v1_title_swtchr_device_enable` executes 00206190 around the
00206F68 device transfer. It updates the live enable flag and translates
the source response codes. Retail SH-2 comparisons cover the flag writes,
transfer arguments and response mapping for both WRAM banks. The transfer
itself remains a host service.

`nexus_v1_title_swtchr_open` composes 00203504 with work-table initialization
and device enable. `nexus_v1_title_swtchr_start_boot_native` uses it at the
cold entry. The host supplies the interrupt-mask vector and device services.
The verifier compares the open path with retail SH-2
execution and checks the composed boot and rollback with controlled device
responses. The platform title bootstrap still needs the remaining setup
and live device inputs before this path can replace its current entry.

`nexus_v1_title_swtchr_device_setup` executes the 002043E0 routing and
both work-binding branches. The native open and boot paths call it
internally. The remaining host calls include 00206F40, 0020510E, 00204914,
and 002035EC. Retail SH-2 comparisons cover
both values of the device-state flag and the tested probe outcomes.

`nexus_v1_title_swtchr_work_bind` copies the three control fields into the
live work table and scans the record flag through the source's 12-byte or
24-byte accessor. It updates the count and executes the status service.
Retail SH-2 comparisons cover both RAM banks, both record layouts, early
termination, exhaustion and a negative count. The setup and boot comparisons
use controlled host device responses. Live device integration remains open.

`nexus_v1_title_swtchr_device_mark` implements the 00207BFE store through
the live device pointer. `nexus_v1_title_swtchr_device_close` executes
00207C06 with the initial marker, repeated 00207A5C service calls and the
final marker. The host supplies the service result. The call budget bounds
busy responses and failure preserves both RAM images. Retail SH-2 comparisons
cover both RAM banks, immediate and repeated responses, and bounded rollback.
The object path still delegates its close call to the host.

`nexus_v1_title_swtchr_device_probe` executes the 00205112 routing used
by the 0020510E entry and the device initialization path. It marks the device,
submits the eight-byte source stack packet and handles the service results,
including the native close path. The caller supplies the first stack word
and the argument stored in the second word. The 0020510E entry supplies
FFFFFFFF as its argument. Retail SH-2 comparisons cover error mapping,
retry and close paths. The caller must provide the live stack word and
device services before this can replace the setup host call. The budget
limits retries and close polling.

`nexus_v1_title_swtchr_device_setup_native` uses that probe for the
0020510E setup call. `nexus_v1_title_swtchr_open_with_probe` and
`nexus_v1_title_swtchr_start_boot_with_probe` carry the explicit stack word
and call budget through the open and cold boot paths. The verifier compares
these compositions with the separately executed probe, including both
startup modes. The platform bootstrap still needs live device services and
the source stack word before it can call the new boot entry.
