# DM2 V1 Real-Media Runtime Audit

Audit date: 2026-08-31
Scope: native DM2 V1 routes using the supplied archive data in memory.  This
audit excludes the explicitly unsupported Macintosh First Chapter demo.

## Verified real-media routes

The following CTest selection passed serially on the supplied media.  The
tests consume archive members directly; they do not require an emulator, BIOS,
or extracted game directory.

The selection was rebuilt and rerun on 2026-08-31: all 44 selected routes
passed. This includes the native CLI/start-menu entries, the archive `SKSAVE`
resume matrix, Mac resource/movie/audio/input paths, Amiga LZX/New Game,
FM Towns M12/M11/title paths, and focused DOS pit/WIELD/spell routes.

The same build audit found and corrected a host-memory boundary defect in the
world-state weather initializer: the destination has the source model's 30
world-state slots, while the previous loop used the unrelated 64-entry dungeon
loader limit. Initialization now uses `DM2_WORLD_STATE_MAX_LEVELS`; the native
minimap/level-transition regression passes with the corrected bound.

The complete labelled DM2 regression suite was then rerun on the same build:
all 87 tests passed. That broader result includes focused source-contract and
fixture isolation tests in addition to the real-media rows catalogued below;
it is not a claim of complete campaign or capture parity.

### FM Towns animation timing (2026-09-16)

The native HME-242 `TWANIM` presenter now preserves the `EN`/`DL` record's
stored Timer-A duration exactly.  Earlier code imposed a five-tick minimum on
every frame, which made short source frames visibly too slow and changed zero
duration records into artificial holds.  The correction follows the
`TWANIM` loop in [SKProject](https://github.com/gbsphenx/skproject), where
the record attribute is decremented directly before the next source record is
decoded.  It does not introduce an external runtime dependency.

The native `dm2_v1_fmtowns_native_cli_boot` matrix was rerun against the
supplied FM Towns archive after this change.  It verified start-menu admission,
New Game, and the observed directional, strafe, and action input routes while
continuing to read the archive in memory and leaving its hash unchanged.

| Platform / route | Verified boundary | Test |
|---|---|---|
| DOS English | archive identity, native menu, MVE → SKULL → New Game, observed directional/action input matrix, and retail-GDAT formation pickup/drop | `dm2_v1_real_media_hash_lock`, `dm2_v1_dos_native_cli_boot`, `dm2_v1_dos_m11_new_game_real_media` |
| DOS French | native CLI/start-menu admission | `dm2_v1_dos_fr_native_cli_boot` |
| Amiga | native CLI/start-menu, LZX admission, boot, and New Game | `dm2_v1_amiga_native_cli_boot`, `test_dm2_v1_amiga_lzx_real_media`, `test_dm2_v1_amiga_boot_real_media`, `test_dm2_v1_amiga_new_game_real_media` |
| FM Towns | native CLI/start-menu and runtime admission | `dm2_v1_fmtowns_native_cli_boot` |
| Cross-platform | admitted real-media catalogue and G1 world-model handoff | `dm2_v1_four_platform_catalog_real_media`, `dm2_v1_world_model_g1_handoff_real_data` |
| DOS runtime | authentic pit transition, all available archive `SKSAVE` resumes, restored `GAME_LOAD` clock/RNG/serialized weather state, source WIELD miss fail-closed behaviour, and M11 spell cast after resume | `test_dm2_v1_dos_pit_runtime_real_media`, `test_dm2_v1_dos_sksave_archive_resume_real_media`, `dm2_v1_save_load_real_data`, `test_dm2_v1_dos_sksave1_wield_drop_real_media`, `test_dm2_v1_dos_m11_spell_cast_real_media` |

### DM2 WIELD dexterity and luck gate (source review)

The active runtime now preserves the source order for a failed dexterity check:
it draws `RANDDIR`, admits immediately on zero, and otherwise runs
`c_hero::use_luck` with its conditional `RANDBIT`, `RAND16(100)`, luck-aura,
and adjusted-luck draws. A normal luck result updates current luck by two;
the shortcut return does not. The damage receipt accepts this source-owned
admission flag. Focused helper and receipt tests pass, but the available real
DOS SKSave1 WIELD fixture still exercises only a miss. A successful attack,
luck-stat mutation, resulting creature damage, and XP award are not yet
verified against original media, so this change does not close the WIELD
parity row.

The next source comparison also corrected the admitted-attack pre-damage
rolls: Firestaff now draws `RAND16(strength / 2 + 1)`, subtracts AI
`ArmorClass + 2 * map_difficulty + (RAND() & 0x1f)`, then adds the next
`RAND() & 0x1f`. A deterministic receipt vector and the authentic DOS miss
fixture pass with this order. The source-owned combat bridge now applies the
raw-damage fallback, final randomization and skill check in source order. The
bounded random helper now applies `RAND16` to the truncated 16-bit source
value before its modulus. The runtime now adjusts skill XP, then applies the
source success/miss stamina cost before the CAII event. Focused helper, drops
and real-media miss tests pass; the fixture does not exercise a successful-hit
branch. The final AI `w24` bit 12 damage shift is now applied after stamina
and only when CMDSTR field 16 is not 1. Successful original-media damage,
stamina depletion wounds and resulting creature HP/XP changes still need
runtime verification. The SKSave1 fixture now confirms that its authentic
miss reaches a valid damage calculation. Runtime publishes that calculation
receipt before handling the later CAII outcome; previously an unaccepted
CAII event hid the already completed miss calculation. This improves the
accuracy of the diagnostic gate and does not establish a successful hit.

Undestroyable targets (`Defense == 0xff`) and nonmaterial targets without
WIELD field 15 set are rejected before the hit and dexterity RNG draws. The
runtime now queries that variant field before drawing and shares the same
eligibility predicate with the damage receipt. The helper regression and the
real-media miss fixture pass; that fixture does not currently exercise either
early rejection or prove the session RNG state afterward.

### DOS PC formation pointer actions (2026-11-02)

The live DOS pointer route dispatches SKProject's source formation events
125–128 to the authenticated `GAME_LOAD` party. A first click on an occupied
slot records the pending source row; a second click moves its champion into an
empty slot or swaps with the occupied champion. Relative rows are resolved
using the current party facing, and the party snapshot is updated with the
source party. The source maps left-button release to event 129, which follows
`DM2_CHAMPION_SQUAD_RECOMPUTE_POSITION`: it clears a pending drag at its
original slot and suppresses a facing update. M11 now sends SDL mouse-up
through that source route. The DM2 DOS real-media New Game test exercises
retail GDAT hitboxes, pickup, mouse-up recompute, and an empty-slot drop. This
evidence covers the DOS PC route only; Amiga, FM Towns, and Macintosh formation
pointer routes remain open.

### Amiga HUD movement-arrow pointer input (2026-11-02)

SKProject `SKWINSPX/src/v4/skguidrw.cpp::DRAW_ARROW_PANEL` draws the six
movement controls through `RECT_040..RECT_045`. M11 now resolves those native
Amiga rectangles before the viewport input owner and maps each click to the
same movement pipeline used by keyboard input. The authentic Amiga archive
CLI regression clicks the center of the forward arrow and verifies the party
moves from map 0 `(1,8)` to `(1,7)` while retaining direction 0. The complete
`dm2_v1_amiga_native_cli_boot` CTest passed with the original archive, including
this pointer route. This evidence covers movement arrows only; Amiga formation
pointer actions and other Amiga HUD interactions remain open.

### Moneybox input and edition coverage (2026-11-27)

The current M11 moneybox renderer resolves the active action-hand container,
parses the selected edition's GDAT container entry `0x40`, orders currency
items from `LOAD_MISCITEM`, counts the source DB10 coin charges, and paints
with the source frame, denomination images, scatter offsets, and clipping.
The shared runtime click transaction is also implemented with rollback-safe
record and party publication. M11 binds the click events for the authenticated
PC English/French shared geometry and the FM Towns inventory rectangles.

The supported-edition gap is now the native display/input coordinate contract
for Amiga English and large-retail Macintosh English. Original Amiga SKUL.FTL
and Macintosh CODE(8)/DATA(0) independently map events 228–233 to RAW4
rectangles 0xDD–0xE2 and moneybox slots 0–5. Both authentic M11 profiles
resolve these six rectangles at y=220, below the current 320x200 surface, so
the routes must remain disabled until that native surface/input contract is
implemented. The Mac resource and Amiga LZX regressions lock these binary
owners, while platform M11 real-media checks lock the rectangle placement.
A direct comparison of the authentic DOS English and DOS French
`GRAPHICS.DAT` files found identical complete `INTERFACE_GENERAL/0 RAW4`
records: 17,588 bytes, SHA-256
`6dfdb85a7c9cafb51d8add900d1ccb4775658d63888443b1c6da6827aff33573`. The
shared PC route owner now admits both scanner-authenticated graphics hashes,
and the real-media owner regression verifies source viewport, movement, and
moneybox event 228 against both archives. Amiga and Macintosh use separate
native UI/input owners; the PC matrix cannot establish their routes.

To close the remaining gap, recover and implement the original Mac and Amiga
display/input coordinate contract, then bind events 228–233 only after the
active moneybox panel is established. Verify held-coin deposit, denomination
withdrawal, redraw, leader hand, and weight updates against each edition's
runtime. Until then, retain `PARTIAL` for all
`GET_ITEM_ORDER_IN_CONTAINER`, `DRAW_MONEYBOX`, and `CLICK_MONEYBOX` source
rows. PC JewelCase, localized Macintosh editions, and Mega CD remain outside
the current DM2 support matrix.

## Interpretation boundary

These results prove the listed boot, handoff, save, and focused runtime paths.
They do not prove a complete campaign, full timing/audio parity, or original
pixel-overlay parity.  DM2 behaviour must continue to cite DM2-specific
SKULL.ASM, SKWin, or skproject evidence; ReDMCSB is authoritative for DM1 and
CSB only.

`dm2_v1_m11_launcher_handoff_boundary` remains a source-contract regression,
not a real-media result in this run: it correctly skipped its corpus-specific
assertion because no explicit DM2 corpus was selected for that standalone test.

## DMWeb and Greatstone source cross-checks

DMWeb and Greatstone are supporting references for all three games, with
edition- and asset-specific claims. For DM2, `DM2_PC10_EN_GREATSTONE_CROSSCHECK.md`
locks the local PC English GDAT identity against Greatstone's catalogue and
uses DMWeb's data-file notes to distinguish heterogeneous GDAT records from
presentational exports. This is a format/corpus cross-check; it does not close
feature parity or platform coverage. The companion DM1 and CSB parity matrices
and source-reference ledgers carry their respective Greatstone asset anchors
and DMWeb format/edition references. ReDMCSB remains primary for DM1/CSB
behavior, and SKProject remains primary for DM2 behavior.

## Remaining evidence work

### Dynamic c_light platform coverage (2026-10-31)

The supplied DOS `DUNGEON.DAT` descriptor scan reports dynamic-light maps 1–43; map 0 is static. `dm2_v1_runtime.c:dm2_runtime_try_light_mode8` now attempts the source mode-8/mode-7 walks at any position on an authenticated dynamic-light map. A commit still requires complete source-walk receipts; any unsupported tile or record branch blocks the transaction. Mode-7 flags-3 class-0 nodes now follow the source no-op branch at `c_light.cpp:233-243`, covered by a data-free regression. A new real-media regression targets FM Towns map 3 at `(8,4)`, outside the former four-position whitelist, but it could not be executed locally because `FIRESTAFF_DM2_FMTOWNS_ROOT` and local original-game media are absent. Existing original-media coverage remains limited to FM Towns maps 3/38 routes. DOS, Amiga, and Macintosh dynamic-runtime behavior is still unverified; the DOS New Game route reaches static-light map 0 at `(1,8)`. This remains a platform-coverage gap for skproject `SKULLWIN/c_light.cpp::DM2_ADD_BACKGROUND_LIGHT_FROM_TILE` and `DM2_CHECK_RECOMPUTE_LIGHT`.

### DBE/DBF darkness terms in dynamic c_light (2026-10-31)

The skproject `SKULLWIN/c_light.cpp:386-405, 470-481` scan contributes
selector-qualified DBE/DBF record values to `v1e0978`, then applies the
`table1d673d` distance loss with the source minimum of two. Firestaff now
decodes DBE `FF80` byte-4 terms and DBF selector `2`/`30` high-byte terms,
walks the live record chain with edition byte order and a 256-link bound, and
feeds the result to the darkness accumulator independently of creature F8.
The class-5 source receipt admits only DBE/DBF tails after the authenticated
DB1/DB3/DB4 prefix. Unit regressions cover selector decoding and the separate
distance accumulator; the existing FM Towns real-media M11 gameplay test and
DOS descriptor receipt test pass. The FM Towns test proves its established
map-3/map-38 runtime route, but does not claim that a retail cell with a
nonzero DBE/DBF term was encountered. DOS, Amiga, and Macintosh dynamic
runtime starts and DBE/DBF original-media encounters remain open.

### Original DOS capture intake (2026-08-31)

The external DOSBox capture harness now accepts the supplied
`Dungeon-Master-II-Skullkeep_DOS_EN.zip` directly, uses its retail
`DM2.BAT -> EREGCARD -> IBMIOP -> SKULL.EXE` start chain, and records the
archive stage hash before capture.  The Linux path also handles DOSBox 0.74's
program-derived screenshot names (`splash_*.png`, `ftl_*.png`, and
`intro_*.png`) instead of assuming a host-generated `image*.png` prefix.
The locally inspected output is a genuine original FTL/intro sequence.

The original startup route is now validated through the real menu: after the
intro, `Down` then `Enter` selects the source NEW option and reaches the
original 320x200 dungeon viewport. The locally retained raw frame has
SHA-256 `ec27c77d2a8171b0f30a7067887bb3c883dfd261ccf46d462848b1484949d1d6`.
The capture remains outside version control because it contains copyrighted
game imagery.

Firestaff was separately launched from the same untouched ZIP through M12,
the native PC title/startup route, and source NEW GAME. Its boot receipt was
`phase=dm2-runtime`, `levelLoaded=1`, `party=1,8,0`,
`dm2RealAssets=1`, `dm2NoCoreFallbacks=1`, and `dm2FallbackDraws=0`; the
indexed 320x200 capture SHA-256 was
`57c1195ae270110856e356b673b758e3e04b8deca7d4b0743b21bc180bfb3e1a`.
The corresponding native scene receipt is pinned as `map=0`,
`party=(1,8,0)`, `runtimeTick=15000`, `GRAPHICSSET=2`,
`sceneHash=2792835211`, `sceneColorKey=9`, `sceneFlags=11`, and
`interfacePaletteHash=3200579677`. The boot-probe now prints these fields so
future capture rows can bind the exact source material transaction rather than
only a human menu sequence.

Visual inspection found that this native frame's material composition is not
visually equivalent to the retained original dungeon frame: the Firestaff
frame contains repeated bright/green bands where the original frame contains
the brown dungeon corridor. This is an actionable renderer-parity gap, not a
missing-media or generic palette fallback: the native receipt records real
GDAT assets and zero core fallbacks, while the renderer's local palette
translation is source-owned. It must be resolved by binding a same-state
capture (tuple, tick, map graphics set, local material palettes, and scene
rect plan) and comparing that pair; changing a global presenter palette alone
would not address this material/scenography discrepancy.

Source review subsequently repaired two concrete presentation primitives in
the c_gfx_main compatibility layer. `DM2_DRAWINGS_COMPLETED` now resolves
expanded screen rectangle 7 before it presents the 224x136 backbuffer, rather
than reusing the backbuffer-local rectangle at `(0,0)`. `_specialblit` now
matches the original bit-15 transition flag: the normal `0x0008` completion
call is a direct blit and only `0x8008` requests the progressive stretch.
`dm2_v1_gfx_main_pc34_compat` covers both rules. These repairs remove known
source divergences, but they do not by themselves establish the missing
same-state frame pair or a full visual-parity claim.

### RAW4 viewport-aperture decoding (corrected 2026-08-31)

The live boot profile's compressed-rectangle decoder contained a second,
independent presentation defect.  The retail `GRAPHICS.DAT` RAW4 record for
rectangle 7 is the simple source root-to-marker form: its root anchors the
screen destination at `(0,40)` and marker 3 supplies the `224x136`
backbuffer dimensions.  The prior decoder applied that root offset again when
it encountered the marker and reported `(0,80,224,136)`.

`dm2_v1_boot_expand_hud_rect` now follows the original
`DM2_QUERY_BLIT_RECT` ownership for that form and reports `(0,40,224,136)`.
`test_dm2_v1_boot_profile_smoke` queries the real archive-backed profile and
asserts the rectangle plus its RAW4 provenance receipt (current archive proof:
`raw4=67fa6c8c`, receipt `4140d3d5`).  Archive virtual members remain in
memory during that test; a renamed-loose-file regression is explicitly skipped
for an archive member rather than copying or extracting it to disk.

This is still not a same-state pair. The original tuple/tick and its exact
viewport/palette state have not yet been captured and bound to the Firestaff
tuple. The frames are therefore not promoted to an overlay baseline or a
pixel-parity claim.

### Runtime viewport compositor boundary (confirmed 2026-08-31)

The source implementation makes the remaining renderer work concrete. In
`SKULLWIN/c_gui_vp.cpp::DM2_DISPLAY_VIEWPORT`, `DM2_INIT_BACKBUFF()` creates a
separate `224x136` dungeon surface before the source calls
`DM2_DRAW_DUNGEON_GRAPHIC` for ceiling (`GRAPHICSSET/1`, rectangle `0x2bc`) and
floor (`GRAPHICSSET/0`, rectangle `0x2bd`), then executes environment, tiles,
and player passes. `SKULLWIN/c_gfx_main.cpp::DM2_DRAWINGS_COMPLETED` presents
that surface through expanded `RECT_7`; the normal source call is
`_specialblit(..., 0x0008)`, while bit 15 selects the transition stretch.

Firestaff now matches the `RECT_7` decode and the `0x0008`/`0x8008` decision in
its isolated `c_gfx_main` compatibility layer. The active indoor M11 runtime
now follows that boundary: it renders dungeon passes to a separate `224x136`
surface, copies its indexed bytes without stretch to the RAW4-owned `(0,40)`
`RECT_7` aperture, and then renders the source HUD on the 320x200 screen.
The retained pre-fix authentic DOS new-game capture recorded repeated banding
when the backbuffer boundary was absent. That was a compositor/geometry gap,
not permission to replace the frame with generated art or to relabel it as
palette-only.

The authenticated `GRAPHICSSET` plane route now submits each decoded
`RECT_700`/`RECT_701` image once to its source-owned destination, instead of
repeating IMG3 rows as a host texture. The archive-backed plan test compares
every resulting plane pixel (including its source local palette and initial
source flip) to the selected retail GDAT bytes. This removes the known striped
plane failure, but it does not claim that the remaining dungeon, HUD, or
`RECT_7` presentation passes have reached frame parity.

The remaining implementation must bind outdoor's distinct source composition,
transition stretching and the remaining `DM2_DISPLAY_VIEWPORT` passes to the
same surface boundary. It must retain the current in-memory GDAT ownership
checks and verify the same new-game tuple against an original capture before
promoting a visual-parity result.

- Real long-route captures for combat resolution, creature drops, weather,
  audio and level transitions on each admitted platform.
- Representative original-frame overlays for dungeon, HUD, doors and
  outdoor rendering.
- Long-route capture evidence for the non-serialized weather globals
  (`v1e146e`, cloud timer and transient command gates). Resume now restores
  every weather field serialized by `s_savegamebuffer`, derives `v1e1472`
  and the fixed `v1e1438` day offset from their source GDAT queries, and
  keeps the remaining fields unavailable rather than inventing them.
- Source-bound consumption of the restored delayed-movement fields. Resume
  now retains serialized `v1e026e`, `v1e025e`, and `v1e0274`, and applies
  the source tick's documented decrements and direction-specific
  `c_input.cpp` admission formula. A committed step now calculates the
  maximum `DM2_CALC_PLAYER_WALK_DELAY` across the loaded party, includes the
  event hero's source-record/GDAT-resolved carried item weight, consumes the
  matching strength-enchantment `c_random` draw, clears `v1e025e`, and adds
  the source half-delay to `v1e026e`. The unbound `v1e025c` delayed-pose term
  remains explicitly false: Firestaff does not synthesize a pose or viewport
  interpolation without the original owner.

No synthetic fixture may be promoted as evidence for these remaining items.
