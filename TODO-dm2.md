## DM2 Modern door composition

The opt-in world-leaf path binds full source images to depth-tested door
geometry for horizontal splits and vertical lifts. Verify reprojection and
door dimensions against matched DOS poses. Physical frames, continuous
motion and noncentral door coverage remain open.

The experimental GPU preview supports source-bound doors and creatures
together in eligible indoor frames. Partial and closed panels have an optional
beveled PBR volume using the source projection and visibility mask. Continue with
physical frames, source-depth composition for
other overlays, and continuous opening-motion verification. Validate against matched DOS executable captures before
claiming visual parity. Greatstone's DM2 gallery is a visual reference only.
Keep game assets sourced from the installed original media.
Use `tools/compare_greatstone_dm2.py` to identify candidate cross-platform
matches by label. Verify local pixels, palettes and pose before reusing a
model or texture across editions. Matching catalogue labels alone do not
establish identical assets.


## Left from the comparison of whole screens (findings 215 to 249, 2027-01)

- The first page of the save menu, SAVE, QUIT, RESTART or RESUME (menu 0x1b),
  and its warning (menu 0x0c, `c_savegame.cpp:2106-2153`). Savegame work is
  deferred.
- Pause with "GAME PAUSED" on a black view (`c_input.cpp:421-448`). Firestaff
  uses Esc for its own menu.
- "GAME LOADED, READY TO PLAY" with an OK button after loading.
- Modern's 3D view does not show the black sleep screen yet (not checked).
- The Mac edition of the map 24 item test has the same new expectation as the
  Amiga one, but has not been run: it needs the retail Mac archive.

## Remaining work after the 2026-12 audit

PC DOS can be played from New Game to the closing movie. `DONE-dm2.md`
("From New Game to the ending") says which parts were played with ordinary
clicks and steps, which with endless health, and which only started by a test.
The DOS viewport has been compared with the original program in an emulator
(`DONE-dm2.md`, "Viewport compared with the original program"); the known
differences are item 11. Most important first:

1. Play the castle in one sitting without endless health. New Game to the castle
   gate has been played so (`DONE-dm2.md`, "From New Game to the castle gate
   with fresh champions"), and an ordinary party has walked the castle in 57
   separate stretches ("The castle with an ordinary party"), with its puzzles
   already solved by a party with endless health.
2. Play Macintosh, Amiga and FM Towns past the village. All three share the
   PC rules, interface and mouse table now (`DONE-dm2.md`, "The Macintosh,
   Amiga and FM Towns editions"), but only the first maps have been played
   there. Their puzzles and endings were triggered one by one, not reached by
   walking. FM Towns has its own puzzles on several levels.
   A scripted search from New Game reaches Dragoth's level in all three, with
   endless health and not by ordinary play.
   `test_dm2_v1_mac_m11_new_game_real_media` follows the shared panel layout
   now, but its music check has not been run with the retail media.
3. Settled, see `DONE-dm2.md`, "The French and German editions".
4. Creatures that finish these commands in play have not been seen: jumping
   (0x05), putting down, taking and trading items (0x0B-0x0D, 0x15, 0x16,
   0x19, 0x29-0x2E), wall switches (0x2F-0x31), ladders (0x35-0x3A),
   and summoning (0x3E-0x40).
5. The corrections listed in `DONE-dm2.md`, "Combat, missiles and sound
   against the DOS source", come from differences found in side by side runs
   and in the source. Thrown items, spells by runes, moving and sleeping
   have not been measured side by side, nor the final form of items 45-51, and
   nobody has listened to the new sound
   reach. When a pool of scrolls or containers is full, the source clears a
   record without unlinking it, and so does Firestaff.
6. Presentation: Modern does not show the rain seen through a cave mouth.
7. A champion's items that a creature carries off can only be recovered by
   killing it or finding its hoard. This follows the source and has been seen in
   play with a thief, but was not compared with the original program.
8. SKSAVE0-3 hold records of type 0 and 2 on plain floor tiles. Their pools
   have no free slot, so each load recycles the same door or text record and
   several tile chains end in it. A creature appended there is then listed on
   all those tiles. Find out what the original loader does with these records
   (`SKULLWIN/c_savegame.cpp` DM2_READ_RECORD_CHECKCODE).
9. Settled, see `DONE-dm2.md`, "Buttons that look pressed".
10. Settled, see the same section.
11. Viewport differences that are left against the original program: the
   light level of the first square after some map changes (maps 14, 17, 30, 38,
   39, 41 and 42; probably from how the pictures were taken), and black
   pixels in the wood behind the action icons, which are treated as
   transparent.
12. The icons of worn, charged and filled things follow the source now
   (`DONE-dm2.md`, "Item icons"), but have not been compared picture by picture
   with the original program.
13. The views of the Macintosh, Amiga and FM Towns editions have not been
   compared with the original programs, only with the PC edition and the
   readable source. The front wall ornaments are mirrored differently from PC.
14. Saved games written by the original Macintosh and Amiga programs have not
   been tried. Firestaff's own saves work in all editions.
15. Compare the creature rules with the DOS original again after the
   corrections in `DONE-dm2.md` ("Creature rules measured against the DOS
   original"), and also with creatures that see the party, combat, spells,
   doors, traps, food, light and sleep. Creatures that get their slot from a
   hit or by moving onto the party's level still start without the first
   animation step of DM2_CREATURE_SOMETHING.
16. `dm2_fmtowns_m11_gameplay_real_media` and `dm2_fmtowns_real_media_corpus`
    fail 61 checks. They expect the separate FM Towns panel that the game no
    longer uses; it draws the same panel as on PC. Port the checks to that
    panel, and look at why the test's own casts of Invisibility and Fireball
    are refused.

## DOS HMP playback

The inspector respects subtrack end markers. All 30 locally inspected retail
streams contain nonstandard controller values. Resolve their HMI semantics,
track ordering and timing before enabling a native scheduler. Verify audible
playback on each supported backend.

## DOS lethal defeat remaining parity

The live transaction and equipped-save regression cover source-ordered drops,
DB10 bones, leader selection, allocation rollback, and a frozen all-dead tick.
SKProject `dm2byb.cpp:360-365` calls `SKW_END_GAME(true)` after all heroes die;
`dm2byc.cpp:1388-1397` clears the page and prepares exit before the static
picture and 0xEF wait used by the nonfatal path. The DOS fatal branch first
offers Restart Game or Quit Game using GDAT menu 0x10. Restart reuses the
last selected numbered slot without a picker. The DOS menu now uses source viewport, palette, font and choice rectangles.
Verify the last-session save variant, in-game save ownership, natural lethal
gameplay, hover and fade behavior, and matched DOS presentation. Other platforms retain
the provisional host wait and Back escape pending source review.

## DOS character-sheet option state

The first option derives its pressed state from source UI modes v1d26a0/2.
The DOS sound dialog now changes both modes from its retail picture controls.
Verify matched DOS dialog composition, keyboard handling, SFX attenuation and audible music transitions.
The effects-level confirmation request follows the source queue, which rejects
the sample on the tested restored map. Verify registration and playback on a
map that owns 3/8b/6c, and establish the source interaction coordinates.
The runtime owns the v1e100c option mask and selection reset. Bind
the source event scripts and their delays to that owner, and implement
v1e101c incremental redraw tracking before claiming pressed-state and
modal parity for all five options.
The DOS New Game character-sheet Sleep and dungeon Wake pointer route now
passes a linked original-media regression. Disk operations, the other
option modes, pressed pictures and a matched DOS executable trace remain
open; this pointer result does not establish those state transitions.

## Native damage indicator ownership

SKProject skhero.cpp:2790–2829 schedules the five-tick 0x0C hero
damage indicator after distributing pending damage. Firestaff now owns the
nonlethal live pending-damage, HP, displayed-wound and 0x0C timer lifecycle
for CCM, cloud and poison callbacks. The DOS M11 HUD now draws the mounted
GDAT damage icon and RAW7 number while the live 0x0C timer is active, then
omits the icon after expiry. The original-media startup gate verifies the
icon pixels and one-digit glyph shape in its in-memory poison fixture.
This does not establish a natural gameplay hit, an original-executable
matched frame, or the other platform HUD routes.
The eight bundled DOS SKSAVE0–3 `.dat`/`.bak` entries contain no hero with
an active `timeridx` or nonzero `damagesuffered`, so they do not supply a
saved live-indicator frame. The source timer queue allocates a reusable
16-bit slot separately from its ticket, and the live runtime now stores
that slot in `c_hero.timeridx` for surviving wounds (DONE-dm2.md).
The DOS source keeps pending wounds in `v1e0bb0[hero]`, separate from
`c_hero::damagesuffered` (`SKWINDOS/dm2bya.cpp:3019-3060`). Its loop calls
`SKW_PROCESS_PLAYERS_DAMAGE` after input and sound queueing
(`SKWINDOS/dm2byf.cpp:6250-6253`): a surviving hero loses HP, receives the
displayed wound amount, and gets a new or refreshed type-0x0C timer due in
five ticks. The original-media startup gate seeds an authenticated New Game
party with two poison wounds and verifies HP loss, displayed damage, source
slot identity, refresh and expiry. It is an in-memory fixture, not a
natural gameplay hit or an original-executable matched scene. The lethal
transaction and equipped-save fixture are recorded in DONE-dm2.md. Natural
lethal gameplay and the original DOS game-over presentation remain open.
The live pass now consumes a queued wound for an already defeated hero,
matching the source's clear-before-HP-check order at
`SKWINDOS/dm2bya.cpp:3037-3041`. This is a source-order correction only;
the original-media lethal-defeat fixture now also seeds an already defeated
hero and verifies that the pending wound is consumed without changing the
displayed wound or triggering a party wipe. Natural revival remains unverified.
Natural lethal gameplay and matched DOS presentation remain unverified.
Delayed PROCESS_SOUND class order now follows the DOS source and the private
candidate gate passes. Verify audible replay and live 0x15 timer processing
against the original executable before claiming full sound parity.

The DM2 opaque floor/ceiling light transform now follows SKProject without
excluding a scene color key. A focused DOS original-media palette oracle
passed for six styles and light levels 0–50. Matched-pose RGB comparison
remains open.

The IMG3 overlay decoder now respects packed even row stride and forward
spill order. All 425 odd-width Amiga overlay records passed an original-data
source-command pixel check. The focused trv2 test passed. Native Amiga aura
asset geometry was verified, while complete original-frame comparison remains open.

DM2 Amiga sleeping-squad overlay now follows the SKProject source pass.
Original GDAT geometry and palette were checked and the focused raster
test passed on trv2. Full live frame comparison remains open.

DM2 FM Towns sleeping-squad overlay: source geometry and palette were
checked against original GDAT, and the focused raster test passed on trv2.
The live M11 New Game test now passes against the local original FM Towns
archive: it checks masked and preserved pixels across sleep and wake draws.
An aligned original-executable frame comparison remains open.

DM2 Mega CD native stairs: the source-bounded Japanese map block contains
four stairs, all in graphics set 3. Original GRAPHICS.DAT lacks several
front direct fields but supplies their SKProject temporary-picture
alternatives. The shared renderer now selects and mirrors the fallback when
the direct entry is unavailable. All four original stairs passed an isolated
render-dispatch probe. The binding requires BE GDAT v5 and the source-bound
0x3093 map block. Full launch and original-frame comparison remain open.

2026-12-19 DM2 DOS inventory-slot ownership: the slot swap now changes only
the clicked hero slot and the cursor, including rollback. An authentic
SKSAVE1 test covers an unrelated hero slot and a round-trip of the active
action-hand slot; the corrected-save WIELD calculation and positive HP/XP
fixtures pass. Full inventory click routing,
other editions, and save/reload persistence remain open. Floor placement and
alcove and keyhole transfers now have separate DOS cursor-ownership tests.
DOS EN/FR authentic floor-placement tests now cover pre-mutation rejection
at a floor/wall boundary. Rollback after a partially applied append and
other editions still need direct evidence.

2026-12-19 DM2 new-game map ownership: Amiga NEW GAME had a world candidate
without an SKSAVE mutable-map owner. Runtime incorrectly treated any candidate
as saved tile data, so pit and stair movement looked up tiles in an empty map
and failed with `NO_TARGET_TILE`. Saved-map selection now requires a valid
SKSAVE map owner; NEW GAME continues reading the mounted dungeon map. Verified
with the authentic Amiga NEW GAME transition test (including open pit, stairs,
creature movement and DB1 route), DOS pit runtime real-media test and DOS
SKSAVE archive Resume real-media test. The shared pit/stairs/door/creature
runtime also passes against Amiga, FM Towns and Macintosh media. These checks
cover the reported owner selection regression across the tested editions;
broader platform and gameplay parity remains open.

2026-12-19 DM2 mobile creature goal handoff: the production
`dm2_runtime_ccm_ai_goal` previously accepted only strategies marked static,
discarding the source selector's successful mobile `CREATURE_GO_THERE`
branch even though its callback had already queued the normal
`MOVE_RECORD_TO` timer and written `WALK_NOW`. Runtime now preserves and
admits that successful mobile handoff; unsuccessful mobile paths and missing
XACT callbacks still fail closed. The focused strategy regression verifies
that the admitted mobile branch keeps command `0x01` and bypasses XACT. The
authentic Amiga NEW GAME test now passes its open-pit transition
`4,6,4 -> 7,7,10`, stairs transition `8,12,1 -> 11,14,1`, DB1 route, and
dynamic creature-movement checks (63 path attempts, 24 admissions, 26 move
queues, 27 consumed timers, 26 successful moves). Verified with
`ctest --test-dir .codex-scratch/build-combat-check -V -R
'^test_dm2_v1_amiga_new_game_real_media$'` against the local retail archive.
This closes those tested transitions and the mobile-goal handoff path, not
complete Amiga movement parity. Source: SKProject `c_ai.cpp::DM2_14cd_09e2` and
`c_creature.cpp::MOVE_RECORD_TO`.

2026-12-22 DM2 DOS push/pull fixture correction: the corrected SKSAVE0 decoder
has an end marker at map 11 `(7,10)`, where the old test expected a DB4 body.
The earlier arrow, delayed-move, failed-lift and chain assertions were based
on the invalid save decode and no longer establish original-media behavior.
Their CTests now explicitly skip at the absent-body gate. The source C080 and
movement-arrow code remains implemented. A separate New Game original-media
test now verifies one mounted type-22 DB4 at map 11 `(8,10)`, a center-zone
viewport click, arrow-5 move, stamina decrease, decoded/raw tile-chain
postconditions, and two-cell handle conservation after one runtime tick.
The same pose rejects arrows 0–4 at preview without party, body or hero-0
stamina changes. It uses an in-memory party pose;
natural campaign access and original-executable timing remain open. A probe
that copied a retail mounted DB4 into the saved map in memory rendered its side click zone
only; it did not arm a source push/pull and was not retained as a test.
An independent mounted map-3 DB4 fixture now verifies a successful command-4
pull through an opaque center click and arrow 2, including party/body moves,
stamina and two-cell chain conservation. Natural campaign access, unchanged
retail RNG outcomes for the successful pull, original-executable timing, and
cross-platform behavior remain open.
References: SKProject `skevents.cpp::DM2_PUSH_PULL_RIGID_BODY`,
`skmove.cpp::DM2_move_12b4_099e` and `skguivwp.cpp::DM2_CHANCE_TABLE_OPERATION`.
The failed-lift hero-noise request now passes the source's one-tick delay,
`0x69` priority and `0xc8` volume to the compatibility queue in its actual
parameter order. The old original-media push/pull gameplay fixture is now
skipped. A separate New Game map-20 weight-95 fixture verifies immediate
failed lift with retail hero stats/RNG, five stamina spent, an advancing RNG,
and unchanged party/body chains from an in-memory pose. Audible sound sample
playback remains unverified.
A temporary live probe of that map-20 failed lift reached GEN2, but the
source `c_sfx.cpp:156-163` audible-map gate rejected its one-tick request
(`rejected_map_gate=1`); the next tick dispatched no type-`0x15` sound timer.
That probe preceded the party-transition sound-map fix below. A fresh
temporary probe now reaches sound lookup with current and audible map 20,
then returns `rejected_query_miss=1` for the retail New Game hero type 14.
The 15 mounted sound entries cover hero types 0–13 and 15, with no type 14
entry. A direct read-only query of the mounted original GDAT also finds no
sound entry for category `0x16`, hero index 14, field `0x82`. No delayed sound
timer is admitted by this fixture. Check the original executable's fallback
before calling the silence parity;
actual sample playback remains unverified.
The runtime binds GAME_LOAD's SOUND9 entries once at session commit
(`dm2_v1_runtime.c:6981-6990`); no later map-change rebuild is present.
SKProject DOS `dm2byd.cpp:1105-1132` marks map and creature resources and
calls `SKW_LOAD_DYN4`. Compare live sound keys and source DYN4 selections
across an authentic pit or stairs transition before changing runtime reload
behavior. The type-14 miss above cannot establish this gap because its tuple
is absent from the mounted GDAT itself.
Fixed-delay wall interaction and thrown-item sound requests now use the same
wrapper ordering. The three ornate animator calls now pass source class
ordering (`category, 0x88, 0xfe, decoration`). The authentic map-22
fixture admits a positional queue entry from an in-memory pose on the
animator tile after party-map sound ownership is refreshed. Actual playback
and a natural campaign route remain unverified. Cloud and merchant callers still need
source-by-source argument and playback verification.

2026-12-19 DM2 WIELD miss evidence: the DOS-English SKSave1 integration now
requires a valid source damage-calculation receipt before it classifies the
attack as a miss. Runtime had returned early on a declined CAII event before
copying that receipt, so the real-media test could report a miss without
proving that the calculator ran. The receipt is now copied before the CAII
completion result is handled. The authentic SKSave1 path passes and confirms
a valid miss; that test added no successful-hit, creature-HP, or XP proof.
Local verification used the
original SKSAVE1 and DOS-English GRAPHICS.DAT without modifying either.
The separate strengthened SKSAVE1 fixture in DONE-dm2.md now proves a
positive hit with creature HP and hero XP postconditions. A second fixture
keeps the saved hero stats and RNG seed, and proves the same HP/XP outcome
after in-memory CAII activation, hero selection, hand swap and party pose.
The saved-state examples in this paragraph were decoded with the old DOS
hero mask and are superseded. With the corrected mask, the authentic
SKSAVE1 WIELD test verifies a damage-calculation hit but no applied HP;
the separate retail-stat and strengthened fixtures hit already-active
DB4 `0x1000` and verify HP/XP after only the party pose is moved in memory.
Natural CAII activation and a continuous retail input/RNG trace remain open.

2026-12-18 DM2 DOS inventory eye: mouse-down holds the source
v1e0228-equivalent state until release, and the eye uses original CHARSHEET/0
fields 0x20/0x21 at RAW4 rectangle 0x222. The input hit test uses the same
decoded placement as the eye image. The original-media M11 flow now passes
the source press/release state and the active GDAT image checks. A release
ordering bug let the generic squad recompute consume the mouse-up; it is
fixed by handling the held eye before that recompute. The full DOS-English
M11 real-media test passes the eye press/release, active image, clipped
CHARSHEET frame comparison and close route. It masks only foreground pixels
from skill and ability text overlays; full dynamic status-value comparison is
still open.
The DOS empty-hand skill panel now draws source GDAT labels, class names,
levels and abilities at RAW4 anchors. A focused original-GDAT probe with
injected panel values checked 99 label pixels without mismatches. The
source's transient skill-change highlighting and random enchantment bonus
are not represented by this read-only presentation query. The full runtime
framebuffer test now passes its clipped frame comparison; a complete pixel
oracle for changing skill labels and values remains open.
2026-12-18 DM2 DOS item survey: the live eye-held path now resolves a named
leader-hand item through its admitted record pool and GDAT receipt, then draws
the source CHARSHEET frame, available static item image and source-font name at
SKProject RAW4 anchors. Empty-hand eye hold still uses the skill panel. The
image blitter validates a complete 4bpp crop before changing the framebuffer.
The weight template preserves decoded SKSTR tokens and displays the source
whole/tenths weight at RAW4 `0x22c`; weight evaluation reads item charges from
a local W2 copy, and moneybox currency uses its six-bit count at W2 bits 8..13.
Item-icon selection now calls the DOS `2405_014a` source helper with survey
slot `0x26`, including its tick, random, direction, charge and charge-phase
branches; its charge query is read-only. Focused tests cover every animation
mode and the zero-charge fallback.
The source DOS-English real-media test passed an authentic hand pickup, eye
press/release, pixel checks for GDAT frame `0x19`, name and weight, and item
ownership roundtrip, alongside the existing new-game/resume checks. Direct
GDAT text and SKProject helper tests also pass. This verifies the named-item
name, weight and selected animation frame on the tested save, not every
rendered item frame or the full survey. The DOS-English bones survey now
keeps its source GDAT label and owner index; its authentic-media pixel proof
is documented below. Container contents, French DOS and other platform
routes remain open. The narrower DOS-English scroll-text and item-stat-bar
paths are documented below. References:
SKWINDOS/dm2bya.cpp:1995-2058 SKW_24a5_1532 and
SKWINDOS/dm2byf.cpp:716-810 SKW_DRAW_ITEM_SURVEY,
SKWINDOS/dm2byb.cpp:948-965
SKW_CLICK_INVENTORY_EYE and dm2bye.cpp:1095-1129
SKW_DRAW_PLAYER_STAT_DISP.

2026-12-18 DM2 spell mode hand sentinel: SKWIN uses `curactmode == 2` for
spell mode, so `dm2_v1_runtime_get_active_hand()` correctly returns -1 while
the spell champion and rune tail are active. M11 had treated that sentinel as
an unavailable physical hand, making click-to-cast fail before the source
owner and preventing the spell panel from reopening after a rejected cast.
The runtime now admits -1 only for the selected hero in source spell mode;
normal action-hand calls still require 0 or 1. Authentic DOS tests cover
event 101 then event 108 for a rejected incantation, the 0x20 rune-clear
result, and reopening spell mode after a rejected Fireball. Source references:
SKProject `SKWINSPX/src/v5/skhero.cpp:2973-2997` and
`SKWINSPX/src/v5/skevents.cpp:2738-2786`. Non-DOS spell mode remains open.

2026-12-17 DM2 DOS inventory food/water panel (updated 2026-12-18): production
M11 binds the source inventory-eye champion and draws category-7 labels and
RAW4-scaled bars. The earlier conclusion that DOS omits the poison bar was
incorrect: the retail RAW4 table contains rect `0x1f3`. The source uses
`hero.poisoned` to gate both poison label and bar, then scales `hero.poison`
from 0 to `0x0c00`; the M11 path now follows those fields and draws the bar
with source color 8. `dm2_v1_dos_m11_poison_hud_real_media` passes against the
retail DOS-English archive with two read-only in-memory SKSAVE candidates:
zero count verifies the poison label remains at its real panel underlay, and
positive count verifies label pixels, transparency and the RAW4 poison bar.
Remaining UI gaps include French DOS, other platform routes, same-pose
original-executable comparison, food consumption when the save has no edible
item, HP/stamina/mana text, and item names.
References: SKProject `SKWINSPX/src/v4/skguidrw.cpp` (`DRAW_FOOD_WATER_POISON_PANEL`,
`DRAW_POWER_STAT_BAR`), `skbltgfx.cpp` (`SCALE_RECT`), and
`c_xrect.cpp`/Firestaff's translated RAW4 query path.

2026-12-17 DM2 shop flow source correction: the wall panel selects merchandise
and displays prices, but purchase/sale occurs through the merchant creature
and the two barter tables. The retail manual describes placing payment or an
item on the appropriate table and waiting for the merchant to exchange it.
Firestaff already routes CCM `0x17/0x18` to source-bound merchant merchandise
handlers; those handlers have focused compatibility coverage but not an
end-to-end retail test. A source comparison found the callbacks were using the
merchant's current tile instead of CAII `w24`, the `Ax3` barter target read by
`PROCEED_CCM`. The runtime now decodes that target and uses it for accepted
item placement/retrieval, with invalid or cross-map `Ax3` rejected before the
transaction. The focused Ax3 test passes and the DM2 library builds. The fixed-catalog
`buy_from_shop`/`sell_to_shop` API stubs are not original-game interactions.
Next verify actual player movement, table ownership, merchant AI transfer,
payment/change, rejected items, and save/runtime ownership on authentic
campaign data. References: SKProject `dme.h::Ax3`,
`skcrture.cpp::PROCEED_CCM`/`PLACE_MERCHANDISE`/`TAKE_MERCHANDISE`,
`skguidrw.cpp::_32cb_0f82_SHOP_GLASS`, `skcore.cpp::_48ae_05ae_CREATURE`,
`skgame.cpp::MOVE_RECORD_AT_WALL`; MOCAGH retail manual, “On Shopkeepers,”
pp. 50–51.

Follow-up runtime audit: XACT 82 has a source algorithm and compatibility
handler, but there is no production call site. The live `THINK_CREATURE`
body enters the CCM message loop; it does not dispatch creature XACT actions
or construct `DM2_V1_SkprojectXactContext`. The standalone XACT 82 algorithm
now checks the DOS accepted/rejected item-mask branches, but this proves
neither a live merchant turn nor a completed sale. Binding the edition-owned
record, CAII, item-mask, GDAT-price, and wallet callbacks to the authentic
creature action path is still required before purchase, sale, change, or
rejection can be called playable.

Source correction for the merchant path: SKProject `c_ai.cpp::DM2_14cd_09e2`
does not treat mode flag `0x40` as an idle/static creature. For mode index 31,
the merchant's selected `p1d4be8` table is neither special pointer
`u1d439d` nor `u1d4396`; with flag `0x40`, the source jumps to `L_fin`, runs
`DM2_14cd_0684`, then enters the `DECIDE_NEXT_XACT`/`PROCEED_XACT` loop.
Firestaff `dm2_v1_creature_strategy_select()` recognizes that flag as
`is_static`. It previously wrote command zero without entering the loop; a
focused correction now rejects merchant mode 31 with fail-closed reason 5
before changing CAII byte `0x1a`. The existing XACT callback does not include
the required preceding action-table selection, so it is intentionally not
called. The remaining port must connect the selected
mode's behavior table, action-table selection, path/target callbacks, and XACT
loop against the live creature record and CAII slot; the selected XACT opcode
still depends on that source state and has not been proved. References:
SKProject `c_ai.cpp` (`DM2_14cd_09e2`, `DM2_14cd_0684`,
`DM2_DECIDE_NEXT_XACT`), `mdata.c` (`table1d607e[31]`,
`table1d6190[31]`, `p1d4be8`, `u1d439d`, `u1d4396`).

2026-12-19 DM2 merchant source trace: a read-only GDB query of authentic retail
DOS-English `graphics.dat` resolves merchant creature type 33's GDAT word 1
to 31. SKProject `mdata.c::table1d607e[31]` begins with `0x60`; the source
`DM2_14cd_09e2` checks its `0x40` bit when selecting creature action state.
`table1d6190[31]` points at `p1d4be8`, whose branches reference
`u1d437a`, `r1d4bb0`, and `r1d4334`. This narrows the source path, but does
not identify which branch or XACT opcode a live merchant turn chooses. The
runtime action-table dispatcher remains a fail-closed stub; do not bind XACT
82 by merchant type alone. References: SKProject `SKULLWIN/c_ai.cpp`
(`DM2_SELECT_CREATURE_37FC`, `DM2_14cd_09e2`) and `SKULLWIN/mdata.c`
(`table1d607e`, `table1d6190`, `p1d4be8`). The retail archive was read in place;
no original data was copied or changed.

2026-12-17 DM2 DOS merchant fixture census: the opt-in authentic-data CAII
owner test now also walks the admitted DOS EN map record chains and reports
only source AI type 33 and KAI AI type 12 (TRADING TABLE). Running it against
the local retail ZIP found four merchant records: two on map 5 and two on map
23. The scan found no AI-12 records in the admitted static map chains. This
establishes merchant records and exact map tiles in authenticated campaign
data, but does not establish how the original shop tables are represented or
exercise CAII allocation, the merchant timer/CCM loop, either barter table,
or an exchange. The retail manual describes the real sale/purchase loop; its
shop terms must not be inferred from static AI type census alone. The archive's
eight bundled save slots resume on maps 8, 11, and 24, so a supported save
route does not yet start near these merchants. Keep commerce end-to-end open
until a source-faithful, in-memory play route reaches one and verifies item
ownership through purchase, sale, change, and rejection.

2026-12-17 DM2 shop input: corrected GDAT mask loading to decode compressed
text and to ignore separator characters the same way SKWIN does. Authentic
DOS masks now resolve for all eight type-2 `SHOP_GLASS` panels. The DOS
real-media test uses the rendered navigation board, temporarily clears and
restores the leader hand as required by the source wall-action guard, and
verifies both upper/forward and lower/backward clicks advance the live shop
stock. All eight DOS panels still start at stock item 0, whose merchandise
image is absent from GDAT; the navigation board remains rendered and usable.
Generic full-wall click rectangles are removed for shop panels; merchandise
targets follow the actual rendered source image, crop, mirror, scale, and
transparency. The Macintosh retail data has no type-2 `SHOP_GLASS` surface,
so this specific stock-navigation path cannot be exercised there. The FM
Towns real-media census now also resolves masks for all eight type-2 panels;
all eight panels' live click paths are verified in DONE-dm2.md with
in-memory adjacent retail floor poses. Natural campaign arrival at those
panels, purchase and sale transactions, and merchant handoff remain
unverified. DOS retail door, wall-control, key-hole,
and alcove checks pass. A full Mac census run still fails its existing DB1
stair-transition assertion.

2026-12-17 DM2 shop actuator coordinates: SKWIN `SkWinCore.cpp` resolves the
wall panel from the rendered wall tile, then follows `Actuator::Xcoord()` /
`Ycoord()` (W6 bits 6–10 and 11–15) to the floor shop actuator. Those
coordinates can point at a different map cell. Firestaff now resolves the
0x3f panel and 0x30 floor actuator separately, and uses the embedded floor
coordinates for stock presence and flagged-item materialization. The
authentic Macintosh retail census confirms that all eight panel records link
to a floor shop actuator at a different tile. That structural pairing does
not establish a rendered shop: the Mac WALL_GFX type-2 source gate does not
match these panels, so the former generic wall click was not valid shop
interaction evidence.
Build, 6/6 shop ownership checks, 10/10 runtime provenance checks, and the
shop/NPC compatibility suite pass. This does not yet verify a rendered shop
selection/stock advance, purchase, or sale. The earlier 2026-10-31 same-tile
description below is superseded by this coordinate rule. References:
SKWIN `SkWinCore.cpp::_32cb_0f82_SHOP_GLASS` and `DME.h::Actuator::Xcoord`,
`Ycoord`.

2026-12-16 DM2 DOS food input: M11 resolves event 70's mouth rectangle from
the PC inventory page before the shared DM1/CSB hit table. Dungeon-view event
70 remains forward movement. The
14-case `dm2_v1_input_pc34_compat` test passes. The real-media square-chain
census found 55 edible records across 44 maps, including `e80b` at map 0
`(4,4)`. The New Game party has no edible inventory object; the authentic Resume party
inventories exercise the path using retail GDAT objects. The transaction now
uses the source `PROCESS_ITEM_BONUS` mode-2 weight refresh and skips authenticated
non-item database roots outside DB5..DB10, matching the SKSAVE weight pass.
The retail real-media integration passes food consumption in three Resume
sessions and verifies the signed GDAT food delta, `0x800` cap, hand clearing,
record deallocation, and ownership-preserving test setup. A retail DOS
floor-pickup test also passes for an accessible DB10 item on map 9 and returns
it to the floor. A later original-media diagnostic established that the sole
map-0 edible record `e80b` sits on a wall cell (raw tile `16`, passage false).
All four adjacent cells are passable, but none publishes `e80b` as a viewport
item target. The older assumption that `(4,4)` was a floor square was wrong.
Thus generic floor pickup works, while natural pickup of this wall-owned food
record is unsupported by the observed geometry. A separate original-media
New Game test now proves map-16 DB10 `2878` is visible and pickable from a
test-selected pose at `(4,4)` facing north, leaves its square owner, and raises
food from 1592 to 1842 through event 70. Keep this `PARTIAL`; natural campaign
navigation to that food, food animation, potion/scroll routes, water
beyond the bounded DOS path, and FM Towns mouth-event binding remain open.
The DOS mouth transactions now set the source hero's `0x3800` status redraw
bits after food or charged water. The source consumption sound request now
attempts the owned queue, but queue acceptance, audible playback and exact
frame timing remain unverified by the original-media test.
An isolated original-DOS square census found two charged DB10 water objects,
`0x2835` and `0xe83e`, on passable map 19 `(2,4)`. Before the large-pile
change, M11 published neither as
an item click from passable adjacent `(3,4)` facing west or `(1,4)` facing
east. The square has 42 DB5..DB10 records and the water objects are after
the first eight rendered items. The DOS corpus reaches 89 items on map 24
`(2,1)`. Firestaff now has a bounded 256-item viewport and per-direction
floor hit path separate from its 13 source click zones. An original DOS
NEW GAME fixture proves water pickup from a test-selected adjacent pose.
The map-24 pile exposed a separate 16-slot GDAT cache lifetime bug: 86
borrowed item pixel pointers were invalidated while the list was built,
blocking the M11 frame. Frame-owned copies now let a test-selected party
enter map 24 through its original map-41 teleporter, walk toward the pile,
render all 86 materials and pick up original DB8 `0x201e` through M11.
After source-positioned M11 action-hand selection and inventory-panel
opening, the original kind-8 potion reaches the M11 mouth event, raises
hero HP from 830 to 893 and becomes an empty flask in the cursor. Other
potion kinds and natural campaign arrival at map 41 remain unverified.
The map-24 real-media test now continues through the passable pile square
from `(3,1,W)` to `(2,1,E)`, where the original DB8 `0x201e` is exposed to
the viewport click raster. The complete pickup, inventory and mouth-event
assertions pass again. The earlier `(3,1,W)` view exposes other items instead;
its precise source draw-order parity remains open. The route is selected from
an authenticated New Game state, not proof of natural campaign arrival.
An original Macintosh test takes the same teleporter, presents 85 item
materials at map-24 `(5,1)`, and picks up original kind-8 DB8 `0xa01d`
through M11 at `(3,1)` with floor-chain detachment. Mac potion consumption
now passes for the original uninjured kind-8 potion: after test-side action-
hand selection, F1 opens CHARSHEET and its source event 70 yields an empty
big-endian flask with pool/raw agreement. HP starts and ends at max, so the
numerical gain and Mac clamp remain unseparated by this test. Injured heroes,
other Mac potion kinds, food/water mouth use and hand-pointer selection remain
open. Original Amiga and FM Towns tests also reach map-24 `(5,1)`
through the party teleporter and present 86 item materials without blocked
draws. The Amiga test now continues to `(3,1)` and picks up original DB8
`0x601e` through an M11 viewport click, checking cursor, floor-chain detach
and session snapshot. The Amiga kind-8 mouth route and full-HP flask
postconditions are now verified below. The FM Towns
test now follows the same pose and picks up original
DB8 `0x601e` through M11 at `(115,125)`, checking cursor, floor-chain detach
and snapshot. The authenticated SKULL.EXP event-80 Rect 7 is already in the
320x200 viewport coordinate space; a bounded input route now uses it directly
with the source left-button bit 2. Other FM Towns event rectangles retain
their existing coordinate treatment. An original event-118 hand click at
`(282,45)` selects hero 0/hand 0 from formation-relative position 1, and the
CHARSHEET toggle then exposes event 70 at masked Rect `0x8221`;
its M11 mouth click consumes the kind-8 potion, raises full-HP hero 0 by
`maxHP / 13` without a Mac clamp, and creates a little-endian empty flask
with pool/raw agreement. FM Towns injury RNG, other potion kinds, other hand
positions, other floor cells and broader input geometry remain unverified.
Amiga floor placement now covers a source Rect 760 empty point on map 24:
the held original-media potion becomes an empty flask after mouth use, and
M11 places that flask in the party tile at painted `(64,155)`. FC0D expansion
resolves rectangles 760-763 to viewport-local `(24,115,88,21)`,
`(112,115,88,21)`, `(112,89,72,26)`, `(40,89,72,26)`; Rect 7 offsets the
painted viewport by `(0,40)`. The test checks a blocked boundary, cursor and
snapshot clearance, floor-chain presence, pool/raw agreement and cell
orientation. A second original-media fixture now verifies placement of the
original held potion into cells 1, 2 and 3, each from an independent New Game
session, with destination tile, orientation, cursor/snapshot and pool/raw
agreement. The cell-2 fixture now also places through an opaque c_rwbb hit
on original DB9 map container `0x6405` (type 1), after the non-chest zone
declines the held item. A separate original DB9 chest `0x2402` validates the
chest guard, but chest interaction, other occupied object classes, other map
poses and item classes remain unverified.
An exploratory redraw after placing the new empty flask in map 24 `(3,1)`
found its DB8 `0x201e` in the source material delivery plans and item draw
trace, but a full 224x136 viewport click scan found no target for that handle.
Nearby opaque hits selected original `0x603e`, `0x603f`, `0x6405` and
`0x540a`. A diagnostic pose at `(2,1)` facing east also found no flask
target. SPX v4 `skguidrw.cpp:4745-4800` admits ordinary item zones in party
cell 0 and front cell 3 for relative directions 2/3, so direction alone does
not explain the missing repick. Determine whether source opaque-pixel
precedence intentionally hides the flask in these crowded poses or whether
Firestaff drops its click mask; then verify a visible original-media
placement and pickup round trip.
The authentic Amiga New Game dungeon has DB9 chest `0x2402` on map 7 at
`(14,11)`, but a private source-frame probe found no rendered c_rwbb target
from four adjacent and four same-tile poses. A broader bounded scan found a
rendered target for original DB9 chest `0x240e` on map 14 at `(6,13)`: the
accepted frame from party pose `(5,13,1)` selects it at painted `(94,129)`.
That diagnostic used an empty cursor. Use this original-media pose to verify
the source closed/open chest state and held-item postconditions before
implementing the chest branch.
SPX v4
`skuievnt.cpp:519-539,602-613` gives c_rwbb zones priority over the
rectangle fallback, and `skcore.cpp:3361-3550` applies opaque-pixel and
container rules there. Verify the chest branch separately before widening
Amiga placement coverage beyond the tested map-24 pose.
The same authentic map-24 pickup fixture has one champion. The M11 action
hand pointer now selects that hero through the source `RECTZONE_075` draw
placement, as verified in DONE-dm2.md. Amiga F1 now selects the native
CHARSHEET owner and a second F1 closes it in the original-media fixture.
The host inventory toggle remains unbound on Amiga. The leader-inventory
command now follows source event `0x52`, while the general host toggle has
no verified SPX v4 event owner.
The original kind-8 potion's Amiga mouth event now consumes it through the
source `0x8221` input record; HP remains at its original maximum and the
cursor holds an empty flask with pool/raw agreement. SPX v4 event `0x46`
is distinct from RAW4 rectangle `0x46`, which is an action hand. The original
hero starts at full HP. A separate original-media in-memory fixture now
proves numerical healing and the maximum-HP clamp for that kind-8 potion;
its direct runtime consume does not prove a naturally injured M11 click.
Injury RNG, food/water and other potion kinds remain unverified. The SPX v4
inventory slot range is now bound using source blit placement. Hand slot 0
and all 16 backpack slots pass potion round trips on original Amiga media;
the other 13 slots remain unverified. The original potion icon appears in
hand slot 0 after placement and its pixels return to the empty state after
retrieval;
other Amiga item icon classes, inventory positions and pixel-perfect
comparison with an original Amiga capture remain unverified.
An untracked, temporary Mac candidate fixture lowered only hero 0's HP from
830 to 730 before NEW GAME commit, then reused the original DB8 and M11
pickup/mouth route. HP rose to 793, matching `730 + 830 / 13`. This proves
positive healing for that private candidate, not an unmodified injured
original-media pose or the full-HP clamp. The baseline test remains unchanged.
Natural campaign navigation to map 19's water square, exact source zone
admission across all view cells, multiple dense visible squares that exceed
the global 256-item bound, and other platform cases remain open. SKProject
`SKULLWIN/c_gui_vp.cpp:3935-4066` and `c_events.cpp:~785-900` walk record
links beyond eight items. Verify exact source click-zone activation and
16-position wrapping across other maps and editions. In particular,
`DM2_DRAW_PUT_DOWN_ITEM` (`c_gui_vp.cpp:3961-4056`) draws an ordinary item
before it conditionally emits a click zone: source cell 0 is eligible after
the creature occupancy check, while source cell 3 additionally requires
the selected direction above 1; creature-associated items use a separate
AI-specification mask. Firestaff now suppresses source-cell-3 static floor
clicks for relative record directions 0 and 1 while retaining their draw.
SKProject `c_gui_vp.cpp:4315-4333,3943-3954` proves that a drawn ordinary
item's 5x5 draw-slot direction equals its relative record direction. The
original-media DOS/Mac fixtures cover source cell 3 with both blocked and
accepted directions, plus source-cell-0 pickup. The creature occupancy gate,
creature-associated AI mask, other source cells and editions, and exact
zone activation across them remain open.
For DOS DB10 `0x2831` on map 9 `(1,6)`, a local original-dungeon probe
found source-gate-compatible adjacent poses `(1,5)` and `(0,6)` to be
type-0 squares. The existing `(1,7)` facing-north pickup fixture therefore
cannot simply move to another adjacent pose. A separate original-DOS fixture
now proves source-cell-0 rendering and pickup at `(1,6)` facing north. The
source `skip00967` tile gate, creature occupancy gate, other orientations and
editions remain open. The older DOS/Mac front-square fixtures now explicitly
reject their source-blocked directions and use same-square pickup or an
admitted adjacent pose for the positive transaction.
The original DOS SKSAVE0 passes the viewport session identity gate and its
map-19 fixture confirms rendered items and opaque floor clicks. Its decoded
pool and base dungeon chain differ on that nonactive map, so this test-selected
SKSAVE0 pose does not establish a valid pickup transaction there.
References: SKProject DOS `dm2byb.cpp:136-138`, `dm2byh.cpp:2512+`,
`PROCESS_ITEM_BONUS`; SPX v5 `uiinput.cpp:406-407`, `skhero.cpp:3064-3106`.

2026-12-16 DM2 DOS Resume list integration: the PC Resume chooser now keeps
all discovered numbered slots in one source-geometry list, uses the
authenticated `RECT_451` and source font/palette, and draws selection with
palette 15 versus 11 for other populated rows. It is composed over the
source-owned startup panel and keeps the existing exact `.DAT`/`.BAK` load
selection. Reference: SKProject `SKW_SELECT_LOAD_GAME` and
`SKW_2066_398a` (`c_savegame.cpp:96-140`, `dm2bya.cpp:1622-1637`), with the
v5 equivalents in `sksvgame.cpp:744-786` and `uidialog.cpp:454-482`.
`test_dm2_v1_dialogue_box_viewport_real_data` passes against the local DOS
archive, including all ten rows and selected/unselected source-font colors.
The M11 real-media integration test now passes against the original DOS
English ZIP. It opens title Resume, advances through the populated slots,
selects slot 3 inside `RECT_451`, and verifies restoration to map 8 at
(8,21), facing north. The existing slot-0 resume and direct/M12 Quick Resume
regression also passes against the same archive. The archive SHA-256 remains
`d9ef03aff70dfe432cfc9906397bd992cb5cb6e23407d51fbc7f5b3b6ba7f929`.
Empty rows, other DOS locales, non-PC save formats, screenshot comparison,
and native display/input remain unverified.

2026-12-16 DM2 DOS inventory frame: the DOS-English M11 route now admits the
authenticated 16-colour `INTERFACE_CHARSHEET/0/1` image, its local palette,
and the clipped `RECT_1EE` placement. The real-media New Game regression
compares every displayed destination pixel against that source image. This
proves only the panel base frame and close action; source item names, slot
icons and selection, food/water/stat details, and the original frame-level
palette comparison are still open.

2026-12-16 DM2 DOS inventory icons: correcting an indexing error in the first
implementation, M11 now reads the active source hero's item slots 0–29 and
maps them to SKProject rectangle table entries 8–37 (RAW4 IDs 0x1FB–0x218).
It uses `GET_ITEM_ICON_ANIM_FRAME` with the hero item number and draws available
16-colour IMG3/U4 assets with transparent index 0x0C. The DOS real-media test
opens retail SKSAVE0 and compares opaque icon pixels against original GDAT
images and local palettes; 14 populated icon routes passed. Shared squad hand
slots 0–7 use the separate `DRAW_HAND_ACTION_ICONS` route, not the character
inventory icon loop. The production HUD path resolves the authentic
`INTERFACE_GENERAL/4` hand image, RAW4 placement, cooldown/death state, and held
item wood-panel image; source mapping is in `dm2_v1_runtime.c` and consumption
in `dm2_v1_viewport_renderer.c`. Existing media checks cover source receipts
and isolated material rendering, but do not compare a complete presented M11
HUD frame against an original capture. Per-slot CHARSHEET/0/0 backdrops are
restored from their expanded rectangle crops before icons, following SKProject
`DRAW_ITEM_ICON` (`skguidrw.cpp:2445-2462`). The DOS test compares late-slot
background texels against that image and palette and passes four in the resumed
save. Food/water labels and bars are now verified for the DOS-English
inventory view (see the 2026-12-17 entry at the top). Item names and HP,
stamina, and mana detail remain open; assets without an admitted palette
receipt are skipped, and non-DOS M11 inventory routes remain unverified.
Earlier notes describing hero slots 8–29 as the inventory range were
incorrect and are superseded by this correction.

2026-12-16 current-source startup/runtime verification: commit `218b6edeb`
was built as Firestaff v3.0.430 on TRV2 and tested locally against the original
DOS archive without copying game media to TRV2. The DOS test verified the
intro RGB digest, visible title menu, New Game handoff, first dungeon frame,
viewport/floor/top HUD/right panel, AUTO discovery, and the observed input
matrix. The runtime probe reports map 0 at `(1,8)`, direction 0, one active
champion, complete floor/ceiling and wall-ornament consumption, 8 HUD blits,
and zero fallback draws. `tests/test_m12_main_menu_dm2_only_real_media.sh`
also passed for the original FM Towns archive: automatic DM2 discovery,
platform selection, New Game, and Back/reselect all reached the first
FM Towns runtime. A real 320x200 DOS runtime screenshot was inspected locally
from `/dev/shm`; no game screenshot or source media was added to the repository.
An original startup frame and Firestaff runtime frame now exist locally, but
the original route does not certify its map/pose transition, so this is not a
same-pose comparison. The viewport crops differ at 26,785 of 30,464 pixels
(mean absolute RGB difference 33.9/29.2/10.8), but the Firestaff crop is an
indexed PNG whose embedded palette maps color 13 to bright green. The saved
raw indexed frame and its palette-expanded PNG are not proof of the SDL
presentation colors; `m11_game_view_draw_source` installs the DOS interface
RGB6 palette before the DM2 frame. Firestaff also shows two distant sprites
absent from the original capture.
The top-left HUD differs (Firestaff portrait vs retail compact name/status)
and the right panel differs (mostly black vs retail texture/item area). Do not
claim parity from this pair. SKProject traces ceiling draw through
`SKULLWIN/c_gui_vp.cpp:793-820`: use the local palette when present, otherwise
apply scene light and `DM2_query_B073`; local palette lookup rejects
non-4bpp mismatches (`SKULLWIN/c_querydb.cpp:228-257`). Trace the actual
ceiling image/format, local-palette availability, and light parameter before
changing that material's palette branch. Keep HUD and scene palette ownership
separate; do not replace the shared interface palette globally.
SKProject `SKWINSPX/src/v5/skguidr5.cpp` confirms
the expanded detail pane draws current/max HP, stamina and mana in rects
`0x226–0x228` (`DM2_DRAW_PLAYER_3STAT_TEXT`); source text is current/max and
stamina is divided by ten. The live DOS RAW4 profile expands those three text
rectangles to `(3,4,95,115)`, `(3,4,95,123)`, and `(3,4,95,131)` under the
same `INTERFACE_GENERAL/0` RAW4 hash `67fa6c8c`. A diagnostic
`QUERY_BLIT_RECT` for a 30x7 string returns `(66,109,30,7)`, `(66,117,30,7)`,
and `(66,125,30,7)` respectively; 30x7 is only a probe size, not yet the
measured source font metric for the formatted value. Follow-up against the
retail DOS `INTERFACE_GENERAL/0 RAW7` font (hash `a4ae36ab`) confirmed five
visible digit columns and the `DM2_QUERY_STR_METRICS` receipt's `6*n-1` width,
five-pixel height. The exact `41x5` `QUERY_BLIT_RECT` results for the seven
characters in `000/000` are `(55,111,41,5)`, `(55,119,41,5)`, and
`(55,127,41,5)`. M11 carries source `v1e0976` into `status_hero_index` and uses
it to select the status-panel image state. Rectangle 549
`(104,222,45,25)` is an image-blit query outside the `224x136`
`INTERFACE_CHARSHEET/0/0` image and is not the placement owner for
`DM2_DRAW_LOCAL_TEXT`; do not crop that image or put the values into the
compact HUD. M11 now binds the authenticated font and source text metrics to
the selected status pane on its PC DOS English/French route. The DOS-English
M11 real-media test selects the source status pane, checks that all 21 source
glyphs are consumed, and confirms pixels change in the queried RAW4 text
region. This is local runtime coverage, not an original same-state screenshot
comparison; DOS-French and the other native platform font/display routes
remain unverified.

2026-12-16 H2313 DOS capture retry: two additional DOSBox-X attempts against
the local English retail archive were rejected by the raw-frame health gate.
Those attempts contained the DOSBox console, repeated publisher frames, blank
frames and intro-movie frames; neither reached a distinct gameplay image.
This does not supersede the earlier DOSBox-X capture that reached the original
menu, or the separate legacy Firestaff runtime test above. The H2312
title-to-first-dungeon event list remains unvalidated for this DOSBox-X boot
route. No failed capture was promoted; a same-pose original/Firestaff capture
pair is still required.

2026-12-15 DOS zero-scale HUD follow-up: Retail tests verify the source
pane remains visible for empty bars. Additional poses and platforms remain
unverified.

2026-12-15 DOS HUD text follow-up: Retail tests check the rendered name
glyphs and shadows in the resumed squad. Other poses, lighting levels and
platforms still need visual verification.

2026-12-15 DOS startup follow-up: English and French presented SKULL
frames match the source image and palette. This covers the static menu;
physical display, input and audio parity remain unverified.

2026-12-15 HUD follow-up: Generic DOS champion portraits now use the
source crop. Retail framebuffer tests cover the three status bars. Full HUD
and platform parity remain unverified.

2026-12-15 DOS scout-map follow-up: Ladder searches now accept saved
tile roots and the vertical click path checks upward pit landings. The
root override test and English/French retail fixtures pass. Full scout
behavior and other platforms remain unverified.

2026-12-15 DOS scout-map vertical clicks: Current-destination stair and open-pit
links use source level coordinates. Retail English and French fixtures pass.
Ladder-based links, upper-pit fallback and the remaining scout behavior
still need source and runtime verification.

2026-12-16 DOS magic maps source recheck: `source_v1e0b6c` controls whether the
selected hand panel is visible; it is not a dirty flag, so do not set it to
imitate `UPDATE_RIGHT_PANEL`. Successful clicks update the minion destination
record and the next runtime frame redraws the map. The source's conditional
marker override uses the stored down/up ladder destinations from
`DM2_query_29ee_18eb`; it is not a party-teleporter redirect. The runtime has
DOS ladder, stair and pit routing, but matching the source marker-state
conditions and the source creature-cache release still need implementation
and authenticated regression coverage.

2026-12-15 DOS magic maps: linked teleporter destinations now use the
source creature marker rule. Retail English and French fixtures verify the
marker. Scout click redirection through the source's ladder, stair and pit
rules, and invisibility markers still require verification and implementation.

2026-12-15 DOS magic map: the PC panel now draws GDAT map artwork and
bounded terrain chips, and routes event 150 to scout-map destination handling.
The English and French retail-data tests use an in-memory map fixture to verify
opening, mana debit, visible map pixels, rune toggling and rejection after
leaving the panel. Earlier statements below about there being no live map
renderer or event 150 handler describe the previous state.

Remaining map work includes additional dynamic tile and stationary overlays,
complete dynamic tile summaries, exact ladder-marker override conditions,
source creature-cache release and full scout behavior. DOS command slots now
draw eligible CMDSTR icons, and click dispatch resolves the compacted source
action list. Unsupported action types and
platform-specific input and presentation beyond PC English and French remain
open. An in-memory scout fixture verifies destination clicks and marker
changes with retail data. The grid collector can return incomplete summaries,
so a rendered panel does not establish parity.

2026-12-15 Amiga HUD: The original-media title regression passes after
native squad evidence is admitted. Continue with full inventory interaction
and physical presentation verification. Mac retail M11 passes with the
original disc, including the music route after movement.

2026-12-15 FM Towns: Native squad HUD commands now admit the original
viewport frame. The original-media M11 regression passes. Continue with
full inventory interaction and physical presentation verification.

2026-12-15 DOS champion facing: the active right panel now routes its
turn buttons ahead of overlapping squad-hand rectangles. English DOS
original-media input checks both turns and preserves party facing. English
and French GDAT route tests pass. Other platforms and physical presentation
remain unverified.

2026-12-15 DOS HUD: portrait clicks now select and toggle the source
status owner. The original-media M11 test checks the selected GDAT image
and closing. Continue with the remaining right-panel interactions and
viewport coverage, including live creature and inventory ownership. DOS
spell panel clicks now reach events 101–108. French DOS New Game also
verifies mana debit, recanting and rejected casting. Verify other platforms
separately. DOS English and French floor
pickup and placement pass with original data. Verify moneybox transfers
separately.

2026-12-15 French DOS startup: the original French IBMIOP intro now plays through the M11 presenter using edition-specific authenticated media. The real-media tests cover 217 native intro frames and 600 END display ticks, including 12 holds. Physical display and audio and full gameplay parity remain unverified.

2026-12-09 SKProject map-click event variants: focused helper tests cover the
DOS/SPX v5 event `0x55` and SKWIN/SPX v4 event `0x96`, with cross-variant
rejection. The DOS production path now owns rect 99 composition and scout
clicks: it resolves map cells, validates the live minion missile, applies
stairs and pit destination lookup, and writes the minion destination.
`source_v1e0b6c` is the hand-panel visibility flag, not a dirty flag; do not
imitate `UPDATE_RIGHT_PANEL(0)` by setting it. The source's conditional
destination override uses the stored down/up ladder results from
`DM2_query_29ee_18eb`, not a party teleporter target. The source also flushes
the creature cache through `DM2_1c9a_0247`; Firestaff's current runtime has no
preserved GFX cache entries for this map path, so this call has no modeled
effect yet. Retail English and French fixtures cover rendered GDAT map panels,
rune controls, dynamic markers, map clicks and vertical destination changes.
The live map renderer and input route are DOS-specific. SPX v4/v5, Amiga,
Macintosh and FM Towns routes, complete dynamic tile summaries and full
gameplay parity remain open. Source comparison:
`SKWINSPX/src/v4/skuievnt.cpp::CLICK_MAGICAL_MAP_AT`,
`SKWINSPX/src/v5/SK1031.cpp::DM2_CLICK_MAGICAL_MAP_AT`, and
`SKWINSPX/src/v5/skguidrw.cpp` map marker state and draw owner. The retail
[DM2 manual](https://www.mocagh.org/ftl/dm2-manual.pdf#page=21) and
[hintbook](https://www.mocagh.org/ftl/dm2-hintbook.pdf#page=9) describe scout
map destination selection and stair/pit routing. DMWeb full-level maps and
Greatstone's original-resource catalogues provide topology and asset identity
cross-checks, not runtime behavior authority.

2026-12-09 DM2 map-reference cross-check: DMWeb publishes full-level DM2
maps generated with DMDC2 and alternate maps by Miriam Egas/Daniel Dekkers
and Tobias Rebele
(`http://dmweb.free.fr/games/dungeon-master-ii/solutions/maps-dmdc2/`,
`http://dmweb.free.fr/games/dungeon-master-ii/solutions/maps-miriam-egas-and-daniel-dekkers/`,
`http://dmweb.free.fr/games/dungeon-master-ii/solutions/maps-tobias-rebele/`).
The DMDC2 page identifies its maps as exports from the PC edition's World
Atlas and lists levels 1-8 and 10, with no level 9 entry; it therefore is a
partial PC topology cross-check, not a complete level or edition oracle.
Greatstone's Swoosh Construction Kit documents extracting maps and game
resources from original dungeon data (`http://greatstone.free.fr/dm/`), and its
DM2 catalogue lists `graphics.dat` resources for Amiga, FM-Towns, IBM PS/V,
Macintosh, MegaCD, PC-9801, PC-9821, PC, and SegaCD. Use the published full-level
diagrams to cross-check authenticated PC `DUNGEON.DAT` topology and
coordinates, and Greatstone's catalogue to guide platform/resource identity
checks. Neither substitutes for each installed edition's game content or
proves that the runtime's moving 7x7 minion-map view and GDAT-backed tile
composition are implemented. Keep the renderer and click transaction gated
on authenticated runtime output and source-owned state.

2026-12-09 SKProject command-slot source variants: `dm2_v1_draw_cmd_slot`
now requires an explicit DOS/SPX-v4/SPX-v5 variant. The callback renderer
uses the DOS `QUERY_CMDSTR_NAME(b0, b2, b1)` tuple order and keeps SPX v4/v5's
stored tuple order. It retains SPX v4's source expression for its magical-map
icon index; after the source byte-sized GDAT index conversion this is
equivalent to the DOS/v5 expression. Focused callback tests check the source
arguments and queried GDAT indices for all three variants. This fixes the
helper-level DOS name-query mismatch only. SKProject's v5 draw loop uses the
count in `ddat.v1e0b7a`, reads each command tuple from `ddat.v1e0b40`, and
draws those command slots before the direction controls; the command rows are
distinct from the four rune-filter buttons described in the retail manual for
advanced magic maps. Do not bind the command-row callback to the rune-button
count. The DOS panel now collects the active map hand's eligible actions and
draws their container-GDAT icons in the source rectangles for slots 0..2.
DOS slot clicks use that compacted action list. Keep unsupported command
types fail-closed, and verify map-specific commands plus Amiga, FM Towns,
Macintosh, SPX v4 and SPX v5 draw variants. Source:
`SKWINSPX/src/v5/skguidrw.cpp:659-675,3869-3887`,
`SKWINSPX/src/v5/skguidrw.cpp:5016-5036`,
`SKWINDOS/dm2bya.cpp:2589-2604`,
`SKWINSPX/src/v4/skguidrw.cpp:766-780`,
`SKWINSPX/src/v5/skguidr5.cpp:694-711`; UI behavior cross-check:
`Dungeon Master II — The Legend of Skullkeep` manual, “Magick Map”.

2026-12-09 source-native HUD startup receipt: DOS and Macintosh static M11
plans contain six authenticated `INTERFACE_GENERAL/3` movement-arrow commands,
not the four generic chrome commands. The boot receipt now validates all six
source ids, rectangle ids, dimensions, pixels, palettes and material receipts
before marking that platform route ready. The authentic DOS EN/FR GDAT test
renders all six arrows and exercises its RAW4 hand-action path; the Mac real
media M11 test checks the same receipt before New Game. FM Towns and Amiga
retain their separate receipt/runtime checks. This closes the false-negative
receipt only; it does not claim complete HUD or gameplay parity.

2026-12-04 saved magic-map empty-chain summary seam: the committed saved-grid
collector now admits the existing source-bounded summaries for classes 0, 1,
2, 5, 6, and 7 only when the candidate-owned `c_map` root is
`OBJECT_END_MARKER` and its saved tile byte equals the mounted tile byte. The
existing helpers therefore still validate the matching immutable tile and
record view before their words are attached. Candidate roots with records,
changed saved tiles, class-3/4 summaries, and all other unowned paths remain
missing/fail-closed. An authentic DOS_EN Resume regression now checks the
class-7 fallback cell's saved selector and empty-chain summary words. This is
input-summary coverage only; it does not bind saved record chains, summary
classes with record-dependent behavior, or render map pixels. Source:
SKULLWIN/c_gui_vp.cpp::DM2_SUMMARIZE_STONE_ROOM and
SKULLWIN/c_gui_draw.cpp::DRAW_MAP_CHIP.

2026-12-03 authentic SKSAVE map-cell coverage clarification: rebuilt
`test_dm2_v1_save_load_real_data` locally and ran it against the original
`Dungeon-Master-II-Skullkeep_DOS_EN.zip` under `~/.firestaff/data/dm2/`;
all 446 checks passed. The first original save accepted by the live Resume
route has zero selector-bearing cells in its unmodified party view. The test
then injects one selector-bearing class-1 cell into the candidate-owned memory
copy and verifies that the retained saved selector reaches the grid receipt.
The test now reports authentic selector cells separately from verified
selectors. This remains source-input evidence only; it does not prove a
naturally visible saved selector cell, tile-summary parity, GDAT pixels, or a
production M11 magic-map renderer.

2026-12-03 saved magic-map selector receipt: the bounded SKSAVE owner now
resolves the class-1 level selector through the saved map-0 tile chain to its
first DB2 Text record, requires TextMode 0, and decodes `dunTextData` from the
authenticated saved text span using the save's byte order. The map-0 start
pose comes from saved File_header `w8` at byte 8; selector count uses each
saved map descriptor's `w8 & 0x3f`, not the mounted `DUNGEON.DAT` values. Six
focused checks passed for DOS little-endian and Mac big-endian paths,
saved-vs-static pose/level differences, TextMode rejection, and text-hash
rejection. The authentic DOS_EN SKSAVE corpus also passes the selector receipt
checks. Local DMWeb/Greatstone references do not establish these byte-level
SKSAVE semantics; keep SKProject and edition-matched original media as
authority for this DM2 path.

2026-12-03 SKSAVE magic-map grid input: after source GAME_LOAD commit,
`dm2_v1_runtime_collect_magic_map_grid` now reads in-bounds tile bytes from
the retained mutable SKSAVE `c_map` owner and uses its optional saved selector
receipt for class-1/raw-bit-0x08 cells. It rejects geometry disagreement and
counts saved-map edge cells outside the retained map bounds as missing rather
than borrowing mounted DUNGEON.DAT tile bytes. This is only an input seam:
map-overlap and teleporter selection plus all tile-summary helpers still use
the mounted `DungeonData`/record view. An authentic DOS_EN Resume regression
now proves the committed grid reads candidate-owned saved tile bytes by
temporarily changing one candidate-owned center tile, observing it in the
grid, and restoring it; 35 in-bounds cells matched and 9 edge cells remained
explicitly missing. That save pose exposed no selector-bearing grid cells, so
the same regression injects a temporary class-1/raw-bit-0x08 tile only into the
candidate-owned copy and verifies its selector against the authentic saved
selector receipt; the original save pose still makes no claim about seeing
that tile. Keep this pixel-independent input proof separate from source
visuals. Keep saved-map summaries, full map overlap/teleporter selection and
M11 pixel output unclaimed until their record owners are bound.

2026-12-03 saved-state locator inputs: the shared runtime map-descriptor
builder now binds Resume candidates to the saved File_header map origins,
saved level/geometry, mutable c_map tile byte, and saved ground-stack root.
For saved teleporter tiles it resolves the active DB1 detail only through the
committed runtime record pools; a missing saved root/record stays fail-closed
and cannot fall back to the mounted static dungeon record graph. Fresh-game
routes retain the existing mounted DungeonData path. The DOS_EN Resume
regression exercises the authentic same-level map-2/map-3 overlap: changing
only saved map 2's tile from void to passage makes center-cell location select
saved map 2 at (5,14), where a static tile lookup would have selected map 3.
It also rewires only the private map-2 saved root to an authentic active DB1
teleporter while the mounted map-2 root is inactive; the locator rejects map 2
and selects map 3 at (19,3). The root rewire is a controlled test mutation,
while both tile maps, DB1 records, and contrasting active bits come from the
original save and mounted record owner. This proves the saved root/detail seam
but not every saved teleporter chain or source map-transition/pit landing
behavior. Keep the broader transition contract partial until those owners have
focused coverage.

2026-12-03 authentic Japanese Mega CD media and loader verification: the
original mixed-mode CUE/BIN set under `~/.firestaff/data/dm2/megacd/disc/` now
feeds the dungeon, big-endian GDAT, CD.DAT, and cross-platform GDAT tests
directly from Track 1's ISO filesystem. All four focused tests pass against
the installed original: `DUNGEON.DAT` is 37,957 bytes and loads 44 maps with
map 0 outdoor; `GRAPHICS.DAT` is a 1,534,293-byte big-endian v5 file, its
typed graph and loader verification pass, and its 3,163 raw records / 7,964
entries agree with the platform comparison; `CD.DAT` parses ten music
triggers. `dm2_v1_asset_loader_verify()` now uses the same 1 MiB lower bound
as initialization for big-endian v5 data instead of incorrectly applying the
FM Towns 2 MiB lower bound.

Static inspection of the original boot program confirms it loads
`DRVRBIOS.ABS` and then calls `PRIM.ABS` at its user entry point. Greatstone's
Mega CD JP resource catalog identifies `SWSH.DAT` as the FTL logo animation,
`TITL.DAT` as the title animation, and `ENDA.DAT` as the ending animation;
DMWeb documents separate data and audio-track archives. This does not prove
the Japanese title/menu order, New Game input, or transition to gameplay.
Mega CD remains unsupported as a Firestaff launch route: CUE/BIN media
admission, startup animation ownership, title-menu input, CDDA track binding,
and the first-map handoff still need source/runtime proof. The BIOS/PRIM and
animation findings are recorded separately from those open behaviors.

2026-12-03 authentic DM2 startup-route recheck: the real-media CLI diagnostic
passed explicit Macintosh startup, PC and FM Towns AUTO selection, and mixed
roots selecting PC, FM Towns, and Amiga editions. The no-game M12 route also
selected the original Amiga package, reached its native New Game screen, and
entered the first dungeon/HUD runtime; the test checks the authentic squad
panel source plan and preserves the archive. The longer
`m12_main_menu_dm2_fmtowns_default_with_mac_real_media` test passed with both
original FM Towns and Macintosh media installed: AUTO chose FM Towns, the M12
route reached New Game and the dungeon runtime, and Back/reselect repeated the
same correct edition handoff. DM1/CSB/DM2 unsupported platform-pair checks
passed for direct CLI and menu routes. These are SDL-headless
admission/runtime checks, not native display, physical input, or visual-parity
evidence.

2026-12-03 authentic DM2 PC edition routes: the no-game M12 tests for English
DOS and German jewel-case originals both reached their native first runtime.
The French DOS test passed both no-game M12 selection and bare `--game dm2
--platform pc` startup, reached the French runtime, and moved in memory with
the authentic HUD assets. Original archive hashes were checked around the
sessions. This closes those tested startup routes only; it does not establish
visual parity.

2026-12-03 authentic alternate-platform startup recheck: the original Amiga
ZIP passed both direct CLI and M12 menu launches through the native title and
into a presented dungeon/HUD frame. The runtime receipt accepted only original
Amiga assets, and the script exercised keyboard movement, pointer movement,
and Back. The Macintosh original ZIP also passed direct CLI and M12 menu paths
through Title.MooV, mirror selection, and post-launch movement. On macOS, AUTO
selected FM Towns when Macintosh and DOS media were also installed, while an
explicit Macintosh selection remained stable. Source archive hashes were
checked after the runs. These are scripted SDL-headless startup/input checks;
they do not establish native display/audio timing or complete platform parity.

2026-12-03 authentic missing-dungeon launch gate: added the
`dm2_v1_missing_dungeon_real_media` CTest using the installed DOS English and
Macintosh English originals. It stages the byte-identical PC `GRAPHICS.DAT`
alone, then with the authentic Macintosh `DUNGEON.DAT` as an incompatible
edition. In both cases the no-game menu marks DM2 unavailable, the inventory
reports graphics matched and dungeon missing, and direct `--game dm2
--platform pc` startup rejects before runtime. Both source archive hashes are
checked after the run. This confirms the PC missing-companion gate and rejection
of Macintosh byte order; it does not establish other DM2 edition launch or
gameplay parity.

2026-12-02 authentic missing-graphics launch gate: added the
`dm2_v1_missing_graphics_real_media` CTest using the installed DOS English
original. It extracts only the archive's byte-identical `DUNGEON.DAT` into an
isolated test root and leaves `GRAPHICS.DAT` absent. The real M12 scanner marks
the PC edition unavailable, the menu names only the missing graphics file,
and the direct CLI rejects the launch before runtime. The test hashes the
original ZIP before and after. This confirms the incomplete-media gate for
this DOS route only; it does not establish parity for other DM2 editions.

2026-12-02 authentic dungeon-header test correction: installed DOS English,
FM Towns Japanese, and Macintosh English `DUNGEON.DAT` files all declare 44
maps in `File_header::nMaps` at byte 4. Earlier platform tests incorrectly
expected 28, and Macintosh test paths pointed at an English payload extracted
under a French label. The corrected tests use `~/.firestaff/data/dm2` originals,
compare the parsed count with the source header, and report absent optional
media as CTest skips. Authentic DOS, FM Towns and Macintosh dungeon checks,
plus the three-edition GDAT comparison and Macintosh music-map checks, pass.
At that checkpoint, Amiga loose-file and Mega CD dungeon tests remained
unverified. The French-labelled Macintosh SIT remains English-identical and
is not French-edition evidence. That December 2 change corrected test evidence
only and did not change the loader.

2026-12-02 title Resume policy: the M11 D9 route now rejects DOS SKSAVE slots
for Amiga and FM Towns instead of routing those platform selections through
the DOS importer. Original-binary inspection now shows that Amiga `SKUL.FTL`
(SHA-256 `6511445e72a9d49abf2b3c818b4e4fdf34949ca2bc17690448495542a6f1c0f2`),
FM Towns `SKULL.EXP` (`068218bb31a7ed3700974394cbf11cb51c9a9da694511e748114b5dd7ee07671`),
and DOS `SKULL.EXE` contain the same `SKSAVE*.DAT`/`.BAK` filename templates.
The Amiga retail LZX also contains `save/NOOP.DAT` (four bytes), and its
installer script creates the `save` directory. This confirms a shared slot
naming convention, not a shared serialized format or load path: no authentic
Amiga/FM Towns save payload is installed here, and their native load callers
remain unbound. Keep foreign DOS saves rejected until platform-specific
headers, stream byte order and runtime commit behavior are proven. Mac
continues to use its separate native Open Game route.

2026-11-03 SKProject helper regression update: the full
`dm2_v1_skproject_core` CTest now passes after correcting source-alignment
fixtures for map-click vector order, XACT82 callback preconditions, temporary
cache-hash consumption, lift RNG outcomes, and SPX v4 diagonal coordinates.
This is helper-level evidence only; source inventory and live platform owners
remain open.

2026-11-03 SKProject `SKWIN/SkWinCore.cpp:24955-25049` cross-check: Windows
uses the same full map-click transaction as SPX v4, with UI event `0x96` and
expanded rect 99. Firestaff’s authenticated PC matrix supplies rect `0x63`, and
its M11 event switch has no event-150 transaction. Keep the source variants
separate until each native rect and caller route is bound.

2026-11-27 moneybox click dispatch audit correction: SKProject's live M11
caller binds events 228–233 for PC English and routes authenticated FM Towns
RAW4 inventory rectangles through the same rollback-capable transaction. A
direct comparison of authentic DOS-English and DOS-French GRAPHICS.DAT files
found their complete interface RAW4 records identical: 17,588 bytes, SHA-256
`6dfdb85a7c9cafb51d8add900d1ccb4775658d63888443b1c6da6827aff33573` for both.
The shared PC route is now admitted for both scanner-authenticated PC variants;
the real-media test verifies viewport, movement arrow, and moneybox event 228
against both archives. Amiga and large-retail Macintosh English native
event/rectangle owners are now authenticated, but their hitboxes resolve below
the current M11 surface. Recover their native display/input coordinate
contract before enabling those routes. The renderer already consumes edition
GDAT container ordering; see the moneybox entry below and the real-media audit.

2026-11-03 DM2 FM Towns M11 movement controls:
Authentic Towns GDAT stores the six 29x23 movement-arrow placements in its
RAW4 `QUERY_BLIT_RECT` table; they are not present in the expanded-rectangle
receipt list. The HUD builder now resolves each placement from that source
table, binds the table identity through authenticated `RECT_A1`, and appends
all six arrows to the Towns squad plan. The authentic FM Towns NEW GAME test
now checks the 11-command plan, exact F5 backdrop pixels and consumed source
materials. A `--debug` run using the installed Towns archive reports an
accepted frame, 11 complete HUD commands, zero blocked materials, three
source-bound portraits and non-empty viewport/HUD regions. DOS, Macintosh and
Amiga real-media M11/boot checks also pass; their existing arrow receipts are
left unchanged. Other HUD bindings and full platform parity remain open.

2026-11-02 SKProject `DRAW_ITEM_IN_HAND`:
DOS and SPX v4/v5 resolve the hand item frame, copy its local palette and
blit a 4-bpp icon into the hand record's bitmap using source dimensions. DOS
uses a different GDAT parameter order from SPX v4/v5. Firestaff now issues
the source palette/blit operations through item-record callbacks with an
optional edition-aware image resolver. No production DM2 caller binds the
helper to live hand-record targets; all four variant rows remain PARTIAL.

2026-11-27 SKProject moneybox edition coverage:
The live M11 renderer reads edition GDAT container entry 0x40, orders source
currency items, counts DB10 coin charges and paints the moneybox. Its shared
click transaction commits deposit/withdraw record changes with rollback-safe
publication. M11 binds authenticated PC-English, PC-French, and FM-Towns
hitboxes. The DOS-English and DOS-French PC GDAT interface RAW4 records are
byte-identical (17,588 bytes; SHA-256
`6dfdb85a7c9cafb51d8add900d1ccb4775658d63888443b1c6da6827aff33573`), and
the real-media input-owner regression admits the common SKWIN event table for
both original archives. Amiga English and large-retail Macintosh English have
authenticated native event/rectangle owners, but their RAW4 zones resolve to
y=220 below M11's 320x200 surface. Recover their native display/input
coordinate contract. Verify deposit, withdrawal, redraw, leader hand and
weight updates on all admitted routes. Keep
`GET_ITEM_ORDER_IN_CONTAINER`, `DRAW_MONEYBOX`, and `CLICK_MONEYBOX` rows
PARTIAL. See
`docs/parity/DM2_V1_REAL_MEDIA_RUNTIME_AUDIT.md`.

2026-11-02 SKProject `DRAW_CONTAINER_PANEL` item slots:
Firestaff's callback now obtains each occupied slot's item ID through an
explicit callback, queries that item's animation frame and cls1/cls2, and
blits the inventory frame into occupied slots relative to rect 0x5c, as
DOS `dm2bya.cpp:2680-2705`, SPX v4 `skguidrw.cpp:487-515`, and SPX v5
`skguidr5.cpp:1541-1570` do. The eight-slot hand-container state and this draw
callback still have no production DM2 renderer binding. Missing class/GDAT
queries now fail closed instead of drawing placeholder item graphics, while
the static container frames retain their source class-0 fallback when the
container class callback is absent. Inventory and right-panel parity remain
incomplete across supported platforms.

2026-11-02 skproject DOS/SPX v4/v5 `SKW_DRAW_DOOR` / `DRAW_DOOR`:
The active source renderers select the DB0 door material from map DoorType and
record state, then apply source stretch/light/color-key geometry. DOS and SPX
v4 also have destroyed and see-through overlay branches; the horizontal
opening state renders two independently placed door halves. SPX v5 keeps the
animated split but omits the v4 extended overlays. Firestaff's live M11 route
does render source-bound door panels. Its material plan applies the source RAW4
placement for intermediate vertical openings and submits the two source half
panels at their separate RAW4 positions for intermediate horizontal openings;
the panel's decoded palette and color key are also bound from GDAT. Remaining
gaps include proving that the authenticated DB0 DoorType-to-GDAT mapping
covers every supported edition, the complete DOS/v4 ornate, destroyed and
see-through layer gates and ordering, and exact source frame geometry and
platform binding. The source-shaped `DRAW_DOOR` callback wrapper is still not
the production M11 consumer. Keep the three source rows `PARTIAL` until those
gaps are closed.

2026-11-02 skproject DOS/SPX v4/v5 `SET_SPELLING_CHAMPION`:
All three source variants reject a dead champion, publish the selected
champion and spell-mode state, clear the magical-map mask, recompute the squad
position, and update the right panel. Firestaff's live M11 rune panel restores
the selected champion's rune buffer and resets its composed cost/mask, while
keeping the physical hand in the cast owner. It also stores source spell-mode
and panel-refresh fields, but no source-state reader or right-panel update
consumes those fields, so they currently have no observable source-state
effect. The source hand sentinel and M11 physical-hand split need one bound
owner that supports both spell selection and subsequent casts. Keep all three
variant rows `PARTIAL`; native panel, hand-state and supported-platform routes
remain incomplete.

2026-11-02 skproject DOS/SPX v4/v5 `DELETE_CREATURE_RECORD`:
The three source implementations share the AI-spec and CREATURES word/table
gates, tile-record removal, possession handling and deallocation. SPX v4
alone suppresses the cross-map trigger-message operation while
`SkCodeParam::bDM1Mode` is set; DOS and v5 do not have this compatibility-mode
gate. Firestaff has no corresponding DM1Mode owner in its DM2 delete
composition, which always considers the trigger branch from AI/GDAT state.
The live lethal-damage route covers one caller, but the broader source API
still lacks the source moverec `3CE7D` side effects and preserved-GFX cache
cleanup, plus platform caller coverage. Keep all three rows `PARTIAL` and
track SPX-v4 compatibility mode separately from the shared mechanics.

2026-11-02 skproject DOS/v5 `COMPACT_TIMERLIST` save-path review:
Both save writers call the operation after writing record arrays and running
`1c9a_3bab`/`DM2_1c9a_3bab`, then serialize the compacted timer array and its
count. The Firestaff orchestrator extracts timer links for record-checkcode
handling but never mutates the live timer array or invokes this helper; its
load-side sort/rearrange routines are not a substitute for the save-time
compact, sort and `3a15_020f` sequence. The helper also scans forward without
a caller-provided capacity until a nonempty source entry appears, matching
the source's valid-empty-tail assumption but leaving corrupt/missing sentinel
behavior unbounded. Keep DOS and v5 partial until a transactional live-save
owner binds the ordered operation and bounds its source array.

2026-11-26 SKProject `COMPACT_TIMERLIST` bounds: the standalone Firestaff
helper now takes caller capacity, validates active count and type offset, and
preserves an empty tail without scanning beyond `num_timers`, matching the
source's valid nonempty compaction order while containing its empty-tail
assumption (`SKWINDOS/src/c_savegame.cpp:1098-1120`,
`SKULLWIN/c_savegame.cpp:1715-1737`). Unit regressions cover ordinary gaps,
empty tails and count greater than capacity. The helper remains outside a
transactional live-save owner; DOS/v5 save parity remains `PARTIAL`.

2026-11-01 skproject `PROCEED_COMMAND_SLOT` / `events_30DEA`: M11 events
113-115 now track per-hero/hand command counters, apply the DOS/SPX v5
field-14/RAND16 charge gate, consume CMDSTR field-8 charges, and remove plus
deallocate exhausted important items when DBSPEC0 has bit 0x0800. DOS and SPX
v5 both return true when charge reaches zero; the Firestaff `events_30dea`
helper now matches that return so the caller resets the slot state. Event 112
retains its profile-specific PC-English DOS reset and FM Towns SPX v5 XOR/mask
behavior. SPX v4 `PROCEED_COMMAND_SLOT` has no probability gate, so its runtime
entry point now applies its unconditional field-8 charge handling, but no live
M11 caller selects that source family. Periodic command repeats,
source-native panel rendering, and complete input/source ownership on every
supported platform remain open; all reviewed variant rows stay partial.

2026-11-01 skproject DOS/SPX v4/v5 `FIND_HAND_WITH_EMPTY_FLASK`: implemented
the generic query owner with the source slot order (action hand 1, then ready
hand 0), item type 8 gate, and record cls2 0x14 check from DOS
`dm2bya.cpp:2332`, SPX v4 `skchamp.cpp:819`, and SPX v5
`skgdtqdb.cpp:1511`. Missing hero/record callbacks fail closed. The DOS/v5 DM2 runtime now passes live flask state and transforms the held record
with the source itemtype and power roll before committing mana, cooldown, and
rune clearing. Its record/RNG transaction fails closed and rolls back on
admission failure. SPX v4 cast routing and platform-specific hand/record
ownership still need end-to-end source binding; all source variants remain
partial.

2026-11-01 skproject `SKWINDOS/dm2D.cpp` DOS keyboard driver review:
`driver_keyboardint_T1`, `driver_kbdqueue_pop`, `driver_forceint2d`, and
`driver_requestkeycode` (840-882) were compared with Firestaff's bounded
SPX-v4 keyboard helper. Queue capacity and shifted/Ctrl table selection have
nearby helpers, but Firestaff translates a different input stream, lacks the
timer-1/interrupt-2D state gate, and returns safely on an empty queue where DOS
decrements its raw counter. It also misses the source 0x1000 forced-zero
request flag. All four DOS definitions are now `PARTIAL`; no DOS keyboard
driver owner binds those semantics into the live SDL/M11 input path.

2026-11-01 skproject `SKWINDOS/dm2D.cpp` DOS mouse path review:
`driver_restoremousebackground`, `sub_min`/`sub_max`, `driver_drawmouse`,
`driver_mouseblit`, `driver_drawmouse_clipped`, `driver_force_restoremousebkg`,
and `driver_execmouseentry_T1` (569-671, 710-828, 887-1009) maintain and
restore the software cursor, composite masked pixels during framebuffer blits,
serialize cursor redraw, and dispatch source mouse-button transitions.
Firestaff delegates cursor drawing to SDL/window-system paths and handles input
through M11/UI owners; these do not reproduce the DOS framebuffer overlay,
restore-counter, or interrupt-state contract. Eight DOS definitions are now
`PARTIAL`; the source mouse compositor and exact event transition contract
remain unmatched.

2026-11-01 skproject `DM2_CREATURE_CAST_SPELL` source review:
SKULLWIN and SPX v5 share direction/AI admission, item-ID-specific strength
multipliers, projectile dispatch and conditional WOUND_CREATURE recoil; SPX v4
has its own AI shoot-strength and consume-HP rules. Firestaff's helper uses an
item-parity multiplier and no-recoil flag, has no production caller, and omits
those source branches. V4/v5 and SKULLWIN entries remain `PARTIAL`.

2026-11-01 skproject `DM2_CONFUSE_CREATURE` source review:
DOS, SPX v4, SPX v5 and SKULLWIN use the AI-spec resistance nibble plus
RAND16, then dispatch a special ATTACK_CREATURE command on success. The scalar
receipt matches the decision, but Firestaff has no production caller or
authoritative selected-creature owner, and nested attack behavior remains
partial. All reviewed variants are marked `PARTIAL`.

2026-11-01 skproject `DM2_CREATURE_ATTACKS_CREATURE` source review:
A source-shaped combat receipt exists, but it has no production caller. The
older narrow helper identified by the named audit uses a different hit/damage
formula. DOS, SPX v4, SPX v5 and SKULLWIN rows now remain `PARTIAL`; live target
lookup, RNG ownership and nested attack/wound effects are not integrated.

2026-11-01 skproject `DM2_ATTACK_CREATURE` source review:
DOS, SPX v4, SPX v5 and SKULLWIN definitions were checked against
`dm2_v1_attack_creature`. The helper currently applies armor subtraction and
random variance only; source also consumes attack flags, allocates and updates
CAII damage, runs threshold/RNG response branches, and delegates to
source-specific creature-wound behavior. The helper has no production caller,
so all reviewed variants are `PARTIAL`.

2026-11-01 skproject `DM2_WOUND_CREATURE` source review:
DOS, SPX v4, SPX v5 and SKULLWIN definitions were compared with Firestaff's
HP helper. The source routines also invoke GDAT/map trigger messages, branch
between minion command changes and generated-creature deletion, and apply
variant-specific flee, debug and random-noise behavior. Firestaff has no
production caller for `dm2_v1_wound_creature`; all reviewed rows remain
`PARTIAL`.

2026-11-01 skproject `DM2_CREATURE_ATTACKS_PLAYER` source review:
The source attack roll is represented by a receipt, but the live WOUND_PLAYER
callback ignores both wound type and attack type and accumulates raw damage.
Runtime hit noise, poison, adjusted-ability and wake callbacks are also unset.
SPX v4 has a separate difficulty/light/parry-XP formula. DOS, SPX v4, SPX v5
and SKULLWIN review rows remain `PARTIAL`.

2026-11-01 skproject `DM2_CREATURE_ATTACKS_PARTY` source review:
DOS, SPX v4, SPX v5 and SKULLWIN definitions were compared with the full
Firestaff receipt and active CCM caller. The runtime wrapper omits source
off-map door and creature attacks, weight-gated party pushing, and writeback of
the receipt's creature target and champion hit direction/damage fields. Its
nested WOUND_PLAYER call also depends on incomplete source behavior. All reviewed
variant rows now remain `PARTIAL`.

2026-11-01 skproject `DM2_ATTACK_PARTY` source review:
DOS, SPX v4, SPX v5 and SKULLWIN use the same damage-spread formula, per-hero
RAND16 roll, minimum-one clamp and wounded-hero mask. Firestaff's
`dm2_v1_hero_attack_party` matches that arithmetic and is bound to selected
door-collision paths. Overall behavior remains `PARTIAL` because its nested
`WOUND_PLAYER` behavior is not source-equivalent and generic per-platform
callers/RNG ownership are still incomplete.

2026-11-01 skproject `DM2_PROCESS_PLAYERS_DAMAGE` source review:
DOS, SPX v4, SPX v5 and SKULLWIN definitions were compared with
`dm2_v1_process_players_damage`. The helper models queued body-status and damage
application, defeated-hero dispatch, and the five-tick damage timer, but no
production caller binds authoritative party, pending-array, timer, or map/tick
state. SPX v4 additionally has a champion-immunity early exit that Firestaff
does not model. The named-symbol and per-source audit rows now remain `PARTIAL`.

2026-11-01 skproject `DM2_WOUND_PLAYER` source review:
The DM2 wound routine is now compared across DOS `dm2byf.cpp:880-1022`, SPX v4
`skchamp.cpp:2091-2177`, SPX v5 `skhero.cpp:1498-1740`, and SKULLWIN
`c_hero.cpp:1496-1740`. DOS and SKULLWIN share the multi-stage body-defense,
hand-defense, skill-mitigation, wound-status and wake flow; SPX v4 has its own
attack-type cases; SPX v5 follows the SKULLWIN-style cases. Firestaff's
`dm2_v1_wound_player` collapses defense into one aggregate callback and does not
preserve these source-specific branches, RNG order, or all pending-injury and
wake state. The named-symbol and active-source audits mark the reviewed rows
`PARTIAL`; platform-specific player-wound parity remains open.
2026-11-02 DM2 DOS PC formation pointer route: the live M11 path admits
source events 125–128 into the authenticated GAME_LOAD party. The first click
records an occupied source slot; the next click moves its champion into an
empty slot or swaps the two party positions, using current party facing.
Source event 129 is generated by left-button release and follows a separate
`DM2_CHAMPION_SQUAD_RECOMPUTE_POSITION` path: it clears an active drag at its
original slot and suppresses the facing update. The runtime now handles the
SDL mouse-up in that path separately from movement events. The authentic DOS
archive test verifies retail hitboxes, non-mutating pickup, mouse-up recompute,
and the committed empty-slot drop. Amiga, FM Towns, and Macintosh
formation hit-testing and original-media runtime evidence remain open.

2026-11-01 authentic Macintosh music-resource ownership: retail `CODE(22)` at
offsets `$1a28-$1a72` and `$1b3a-$1b84` resolves `SONG(track)`, reads its
big-endian MIDI resource ID, then looks up `cmid`, `Midi`, or `MIDI`. Firestaff
now follows this indirection and checks every original `SONG(1000..1027)` with
the authentic application resource fork; all 28 mapped MIDI streams pass the
SMF scheduler test. The original resource fork also contains 136 `INST` and
139 `snd ` resources, and `CODE(14)` at `$09d6-$09fe` probes `snd `. Firestaff
still sends MIDI events to the host MIDI backend and does not yet consume the
original instrument/sample bank. Native Mac output and original timbre parity
remain unverified; trace the `INST`/`snd ` lookup and SoundMusicSys playback
path before choosing how to bind that bank.

After the lookup change, `dm2_v1_mac_midi_real`,
`dm2_v1_mac_m11_movie_runtime_real`, and `dm2_v1_mac_native_cli_boot` passed
against installed original Macintosh media. The latter reached the first
runtime from direct CLI and M12 menu paths and verified movement; its SDL dummy
audio route does not establish audible Mac output.

2026-11-01 authentic Macintosh embedded SND resource coverage: the original
English application Resource Manager fork contains 139 non-contiguous format-2
`snd ` resources in the 6000–6540 ID range. The real-media sound test now
resolves every source ID in that range and verifies its format, embedded PCM
bounds, sample rate, and uncompressed encoding against the original ZIP.
`dm2_v1_mac_sound_real` passes using the installed original game data. This
proves resource parsing only: gameplay sound-event-to-resource mapping and
native output from those gameplay events remain open.

2026-11-01 skproject source inventory and legacy DOS shooter review:
The active-source inventory generator now includes all C/C++ definitions in
legacy top-level `SKWINDOS/` as well as `SKWINDOS/src` and `SKWINSPX/src`.
The locked checkout yields 3,932 active definitions (2,725 SPX, 1,205 DOS and
2 SKULLWIN); the generated open backlog currently has 3,964 rows (3,656
unreviewed, 355 partial, and 2 partial source-owner rows). Active-source review
overrides currently identify 255 partial and 21 implemented-parity definitions;
these definition statuses do not establish whole-feature platform parity.

2026-11-01 skproject SPX v4 audio initialization:
`ALLOC_AUDIO_TABLES` creates the source sound shelf, GDAT short-info table, 20 active-sound structures, zeroed eight-entry sound list and six additional structures; it then calls `ALLOC_AUDIO_RAM_BUFFER`. Firestaff loads bounded sound/sample bindings and has SDL3 U8/6000 Hz playback with up to 16 voices, but initializes the device lazily on first playback and does not reproduce those tables or the source RAM buffer/card gates. Both source functions remain partial. Current backlog: 3,964 rows (3,585 unreviewed, 377 partial, 2 partial source-owner rows).

2026-11-01 skproject `ALLOC_NEW_PICT` and button-group picture initialization:
SKWIN and SPX v4 allocate CPX heap bytes, write width/height/bpp headers before the pixel pointer, and return the picture buffer. DOS also masks the size product to 16 bits and uses its own pre-buffer header. Firestaff only produces a sizing/header receipt; it has no backing pixel allocation or cache ownership. The SKWIN `ALLOC_NEW_PICT` and `_0b36_0c52` dispositions are now partial, as are the SPX-v4 and DOS source variants and their button-group initializer paths. The open backlog is 3,964 rows (3,585 unreviewed, 377 partial, 2 partial source-owner rows).

2026-11-01 skproject `ALLOC_NEW_DBITEM` source variants:
DOS and SPX v4/v5 resolve the source DB and item type from item-spec bits, preserve the 0x8000 allocation flag, then initialize the fresh DB record. Their deep variants first try `RECYCLE_A_RECORD_FROM_THE_WORLD`, allocate on miss, clear the DB-sized record, write the end marker and initialize type. Firestaff has the direct bounded pool helper and partial world-recycler coverage for selected ground/creature candidates plus DB7/DB9 direct-return cases. Full source scanning and generic deep-allocation runtime ownership remain open; all six rows are partial. Current open backlog: 3,964 rows (3,585 unreviewed, 377 partial, 2 partial source-owner rows).

2026-11-01 skproject SKWINSPX v6 `ADD_PARTY_CHAMPION` review:
The command selects a requested GDAT champion, revives it at the current party, sets alive flag 0x4000, assigns party-facing position/direction, and selects slot 0 as leader. Its selector rejects a held hand item or full roster, but the outer function ignores selection failure. Firestaff has bounded source-mirror, revival, and leader helpers without a production owner for the v6 roster/UI mutation. The function remains partial; the open backlog now has 3,964 rows (3,585 unreviewed, 366 partial, and 2 partial source-owner rows).

2026-11-01 skproject creature allocator variants:
DOS `SKW_ALLOC_NEW_CREATURE`, SPX v4 `ALLOC_NEW_CREATURE`, SPX v5 and SKULLWIN `DM2_ALLOC_NEW_CREATURE`, and older SKWIN `ALLOC_NEW_CREATURE` now have separate source records. They initialize DB4 creature records, derive randomized HP from AI BaseHP, optionally append a DB14 missile for the high-bit minion form, and move the creature onto the requested tile. DOS/v5/SKULLWIN scale with `(min(multiplier, 31) + 1)`; SPX v4/SKWIN omit that increment. Firestaff only owns timer 0x5e fixed-input creation in production; the general spawn helper is test-only. All five variants remain partial because generic invocation, source-specific failure cleanup, and runtime ownership across DOS, Amiga, FM Towns, and Macintosh remain open. The combined open backlog is 3,964 rows (3,585 unreviewed, 377 partial, 2 partial source-owner rows).

2026-11-01 skproject combat skill-XP source trace:
`SKULLWIN/c_hero.cpp::DM2_CALC_PLAYER_ATTACK_DAMAGE` awards skill XP only on
the successful positive-damage path, using damage after poison-resistance
adjustment. The
gain uses the attacker's AI-spec word `w22` at offset `0x16`, taking its
high byte's low nibble, multiplying by final damage, shifting right four,
then adding three; it calls
`DM2_ADJUST_SKILLS` for the wielding hero and selected skill. Firestaff now
reads the source `w22` factor in its receipt. On 2026-12-03, the live WIELD
route was corrected to read optional weapon DBSpec word 13 and apply the
source poison-resistance adjustment from AI-spec word 0x18, with conditional
RAND/RANDDIR draws in the source combat bridge. `--debug` now reports the
poison adjustment and calculated skill-XP amount. At the time of this
2026-11-01 review, the runtime did not apply the receipt through
`dm2_v1_adjust_skills`; the live WIELD XP adjustment was subsequently
implemented and is documented in the 2026-12-18 combat audit. A strengthened
SKSAVE1 original-media fixture now verifies one positive hit, while unmodified
retail XP and level-up behavior remain unverified.
Skproject's `ddat.v1d26a4` starts at `0xffffff38`, is restored from save field
`l_16`, and is advanced by creature AI paths; its combat-window halving and
doubling affect skill IDs 4-11. Firestaff now restores the experience-window
tick from GAME_LOAD, advances it in the bound creature attack paths, reads the
map descriptor's XP scale, and calls `dm2_v1_adjust_skills` from the live WIELD
epilogue with session RNG and mutable hero skills. These owners are implemented.
The separate strengthened fixture checks CAII pending damage, the next
source-scheduled think tick's DB4 HP transfer, and before/after raw hero skill
XP. It does not establish an unmodified retail input/RNG trace, natural CAII
activation, level-up RNG, or UI postconditions. Keep full combat XP parity open.

2026-12-19 CAII activation boundary: a read-only survey of all four DOS save
slots found no active, damageable CAII owner immediately after resume; SKSAVE1
has 205 DB4 materials with no active slot, and SKSAVE3 has two active
high-defense records. Scheduling a think timer alone does not allocate CAII.
The authentic SKSAVE0 push/pull body at map 11 `(7,10)` is not an activation
witness: its AI flags are `0x0045` (bit 0 set), and its CAII byte stays `0xff`
after arrow-1 movement, matching the `c_moverec.cpp:980-984` allocation gate.
The earlier map-25 positive-hit and SKSAVE1 `0x1106` CAII-allocation
fixtures used an incorrectly decoded save and are superseded by the
corrected-mask evidence at the end of this file. The revised WIELD fixture
hits an already-active authentic DB4 on map 3 with both retail and
strengthened hero statistics. An injected source `0x3c` timer moves that
already-active DB4 from `(8,11)` to `(8,10)` and retains its CAII slot.
Find an authentic inactive nonstatic creature and a natural campaign timer
producer to prove allocation. Level-up and UI postconditions remain open.

Source anchors:
`SKULLWIN/c_hero.cpp:232-430,1166-1360`,
`SKULLWIN/c_creature.cpp:34-56,1088,1880`, `SKULLWIN/dm2data.cpp:1105`, and
`SKULLWIN/c_savegame.cpp:1494`.

2026-11-01 skproject `DM2_ENGAGE_COMMAND` hand-action epilogue:
The M11 hand-action route consumes CMDSTR field 4 plus the source RANDBIT,
spends that stamina through `DM2_ADJUST_STAMINA`, and applies CMDSTR field 3
through `DM2_ADJUST_HAND_COOLDOWN`; the field-5 attack timer stays separate.
Ordinary source action failures still run the common cooldown/stamina epilogue,
while attack timer/counter state is restored if route admission rejects the
dispatch. Missing action owners remain fail-closed without gameplay side effects.
Skill adjustment, throw and remaining action callers, source sound and hand-table
updates, SPX v4 formula selection, and DOS/Amiga/FM Towns/Macintosh runtime
evidence remain open.

2026-11-01 skproject `RELEASE_MINION` source review:
DOS `SKW_RELEASE_MINION`, SPX v4 `RELEASE_MINION`, and SPX v5/SKULLWIN
`DM2_RELEASE_MINION` were compared. All resolve the minion's missile reference,
switch to the missile map, dispatch the source destroy-command update at the
missile position, and restore the previous map. Firestaff now binds case 47 in the live hand-command owner, resolves the DB14
missile through the endian-aware record chain, and dispatches
`ai_13e4_0360` at the missile map and coordinates. It preserves the source
no-op for missing CAII slots and stopping/dying guards. DOS, Amiga, FM Towns,
and Macintosh runtime/data lanes still lack independent evidence, so the
named-symbol and active-source rows remain `PARTIAL`.

2026-11-01 skproject `CREATE_MINION` source review:
DOS `SKW_CREATE_MINION`, SPX v4 `CREATE_MINION`, SPX v5
`DM2_CREATE_MINION`, and SKULLWIN `DM2_CREATE_MINION` all search the requested
tile plus up to four source-selected neighbors, allocate a creature, and
optionally attach a missile association. Firestaff's only helper returns -1
with `blocked_missing_state`; the live hand-command route has no create-minion
owner and rejects the source create cases. The four source rows now remain
`PARTIAL`.

2026-11-01 skproject `DM2_CREATURE_CAN_HANDLE_IT` source review:
`dm2_v1_creature_can_handle_it` now reads the class selector from flags,
applies skproject's flag-0x80 inversion and 0x3e/0x3f behavior, and keeps
the SPX v4 opened-moneybox shortcut separate from the v5 mask check. These
scalar branches operate over the supplied mask. The source function still obtains the creature-specific
item mask from GDAT and decodes class-specific object fields before mask
membership. Those live source owners do not yet join current creature state,
mask selection, record decoding and moneybox state into CCM `SHOOT_ITEM`, so
this symbol remains `PARTIAL` in the named audit and contributes one row to
the 3,983-row open backlog.
The DOS and SPX v4/v5 shooter definitions have now been compared individually:
actuator selection, directional item cutting, single-shot random direction,
launch offset, DB14 payload/tile append, noise, and 0x1d/0x1e continuation timer
fields are recorded in the active-source audit. DOS, SPX v4/v5, and SKULLWIN
move an ordinary object with MOVE_RECORD_TO when DB14 allocation fails; Firestaff
now follows that fallback and leaves DB15 cloud objects in place. Creature shooter
binding and platform runtime/data coverage remain open, so the rows stay partial.
2026-11-01 skproject `ACTIVATE_ITEM_TELEPORT` possession-chain review:
DOS and SPX v4/v5 recurse into DB4 creature possession lists when recycler mode is off, preserving each next-link before item mutation. Their `MOVE_ITEM_TO` path applies the actuator charge mode and relocates through the source tile to the destination; the champion-item cut/deallocate/revive case has variant-specific gating. Firestaff visits tile DB5-DB10 records and applies source `ActionType` charge modes 0/1/2 to DB5/DB6/DB10 records using platform byte order and the live session RNG; modes above 2 leave charges unchanged. It applies source `RAND16(4)` when the destination tile value selects randomized direction, reads item direction from ObjectID bits 14-15, and moves items through a source cut followed by a destination append and synchronizes changed record-link words into the live pool view. Non-recycler teleporters now recursively traverse bounded DB4 possession chains, cut matching items from the owning creature list, and append them to the destination tile while synchronizing link words across the live pool and dungeon views. The matching champion-token branch now cuts/deallocates the token and invokes the skproject `bring_to_life` owner through the live wall/floor mecha paths, including party/inventory rollback on rejected transactions. Source comparison confirms the same once-only-clear gate in DOS (`dm2byg.cpp:3390`), SPX v4 (`skevent.cpp:1435`) and SPX v5 (`bitem.cpp:862`); independent supported-platform runtime/data evidence remains open. All three source rows stay `PARTIAL`.

The DOS `SKW_IS_REBIRTH_ALTAR` predicate maps to a Firestaff helper, while authenticated header decoding and platform caller parity remain open. The DOS and SPX v5 door-strength field-0x11/fallback sequence and neighboring fields are source-mapped; Firestaff receipt queries were corrected to those fields. SPX v4 differs: strength reads field 0x0f, resistance reads 0x0e, and door graphics come from the map header. Firestaff already resolves map door sets through header enable flags and door-record type, but the v4 `0xff` no-door caller behavior, complete consumer coverage, and per-platform runtime/data checks remain open. DOS/SPX v5 `ATTACK_DOOR` cloud callers now use the skproject spell flag, altar-derived field-0x0e threshold, and closed-to-destroyed tile transition in both active and GAME_LOAD candidate owners. Ordinary move/creature callers, delayed timer dispatch, SPX v4's weak-door and resistance behavior, and per-platform evidence remain incomplete. The DOS `SKW_ADD_COIN_TO_WALLET`/`SKW_TAKE_COIN_FROM_WALLET` and SPX v4/v5 variants are now tracked separately: Firestaff keeps the DOS non-currency return and exposes an SPX/SKULLWIN helper that returns zero, while live platform callback binding remains open. The combined skproject backlog is 3,964 rows (3,626 unreviewed, 355 partial and 2 partial owners). SPX-v4 `ADD_ITEM_TO_PLAYER` tries inventory slots 2–5 and 10 for any item, slots 0–1 for DB types 5 then 6, and slots 13–29 for any item, taking the first empty slot accepted by `IS_ITEM_FIT_FOR_EQUIP(..., 0)`; a dedicated Firestaff adapter now supplies the exact source groups to the matching generic helper, but it has no live runtime caller. `PUT_ITEM_TO_PLAYER` moves the held object to the first empty backpack slot 13–29 for a living champion. Firestaff has the matching narrow helper and input-event dispatcher, but the supported runtime owner remains unverified. DOS, SPX v4 and SPX v5 `SELECT_CHAMPION_LEADER` match Firestaff's leader-state helper for dead-target rejection, the old/new flags, and the `v1e0288` last-hero exclusion; live platform owner binding remains open. SPX-v4 `ADD_MINION_ASSOC`/`RECOVER_MINION_ASSOC` save and rebuild temporary DB9/DB14 object links; Firestaff's persistent original-minion table is a different feature and does not yet restore those serialized links. DOS, SPX v4 and SPX v5 `APPEND_RECORD_TO` share the parent-list, existing-tile tail and new ground-root insertion paths; Firestaff has separate bounded pool and dungeon-data helpers, but runtime ownership and source failure semantics are not complete. DOS and SPX shooter behavior is source-compared: actuator types 7/8/14 fire one projectile; 9/A/F fire two, with item variants cutting direction-matched records from the shooter tile and random direction when only one projectile remains. Both source families launch one tile along timer direction with energy 100. The live wall-mecha path now selects/cuts source items, randomizes a single projectile through session RNG, creates DB14 records and queues 0x1E continuation timers. Wall-shooter noise is requested before missile publication when audio is available; sound admission is best-effort and does not suppress the projectile. When DB14 allocation fails, the live wall-mecha shooter now applies the source MOVE_RECORD_TO fallback for ordinary objects and preserves the DB15-cloud no-fallback branch; the standalone creature shooter owner and platform runtime/data evidence remain open. The authentic DOS `dm2/dos_extract/data/dungeon.dat` regression finds the retail missile shooter at map 3, tile `(13,0)`, and verifies that its 0x1E continuation timer uses the activated tile and launch offset rather than `Actuator::w6` payload bytes; the test also requires the shot to publish without a sound callback. This covers one DOS record-graph case only. Keep all DOS, Amiga, FM Towns, and Macintosh platform rows open until each runtime/data lane is independently evidenced.

2026-10-31 skproject `STEP_DOOR` timer direction source:
The direct GAME_LOAD world-owner no longer treats the timer actor byte as a
door direction or rejects values outside 0/1. Both GAME_LOAD owners derive
movement from the door record DoorBit09, matching SKWINDOS `SKW_STEP_DOOR`
and SPX `STEP_DOOR`. This closes that timer-field mismatch only; the direct
world-owner and transactional candidate now follow the source's
destroyed/inactive and reached-endpoint exits before collision handling. The
direct owner does not incorrectly block opening steps for occupied cells.
Closing steps that would damage the party or a creature remain blocked in the
structural owner; the live runtime and transactional candidate own those
collision effects.
Supported-platform source mapping remains open.

2026-11-01 authenticated live door-record regression in the source 0x01 step:
the door actuator updates DoorBit09/10 in the runtime record pool, while the
timer had read and written the separate parsed DUNGEON.DAT record copy. The
step owner now validates the source record chain, then reads, mutates and rolls
back those bits through the live record-pool entry. Before the fix, the
authentic pit/stairs/door/creature runtime probe failed at the door step on DOS
EN, Amiga EN, FM Towns JA and Macintosh English; it passed on all four after
the fix. Optional CTest entries now run the same probe for each installed
original edition. Macintosh uses the existing authentic extracted `DMFiles`
from the original `.sit`, since its canonical ZIP is not staged. The separate
M11 Mac wall census still exits earlier at its CHARSHEET slot-selection check;
that UI path is not covered by this direct door-runtime probe.

2026-10-31 skproject `SKWINDOS/dm2byf.cpp::SKW_STEP_DOOR` ordinary step sound:
Both live and GAME_LOAD candidate door-step paths now queue source sound 0x8f
only when the resulting door state is 4; every other state queues 0x8e before
scheduling the continuation. The dungeon loader retains map descriptor bytes
2/3 and word E, and both owners
resolve the source altar selector through
`dm2_v1_skproject_is_rebirth_altar`. Sound lookup failure does not block a door
step; failed live and candidate enqueues restore their sound/timer state. The
party and creature collision calls now pass GEN2 fields in source order:
category, sound id, 0xfe, and alternate class. Exact platform-specific source
resource edges and supported-edition mapping remain open.

2026-11-01 DM2 PC reported viewport/HUD and intro-palette issue: Rechecked
with the authentic DOS EN ZIP. `test_dm2_v1_dos_native_cli_boot.sh` passed the
first presented INTRO frame's source RGB digest
`d0c0fa5670a63c09c8a8ee81e6ee8d1cf827cba708794754d8e0f93e49b706d4`, the
M12-to-runtime launch, and the input/debug matrix. The runtime receipt at the
authentic start pose `(1,8,north)` reports the frame accepted, real assets,
zero core fallbacks or blocked materials, 11 walls, eight items and all eight
HUD commands consumed. Its pixel gate establishes visible regions only; the
intro digest checks the first frame only, and neither is a same-pose comparison
with the DOS executable. Cross-platform checks also passed the authentic DM2
Amiga native CLI route (CTest, 116.95 s), FM Towns native CLI route (CTest,
288.89 s), and a Mac CLI runtime route using the already extracted original
English `DMFiles` (map 0, party `(3,8)`, east; 14 walls, eight HUD commands,
zero fallbacks or blocked materials). Mac's archive-based CTest skipped because
the canonical retail ZIP is not staged, and no original DOS/Mac screenshot was
available for visual comparison. Keep the reported PC viewport/HUD and full
intro-palette symptoms open until a same-state original capture and the reported
MacBook Pro M5 display are checked; these tests do not prove pixel parity.

2026-12-20 DOS intro follow-up: The reported moving-film palette corruption
was reproduced at ten seconds on the local `--game dm2` path. The indexed MVE
page was retained between source presentations while M11 reset the DAC to the
SKULL interface palette on each host draw. The held-page path now reapplies
the MVE palette, with an original-media redraw regression. The first captured
frame had passed its RGB digest before this fix, so that gate did not cover
held frames. Dungeon artwork artifacts reported on the same DOS path remain
open pending a same-pose screenshot and source comparison.

2026-12-21 original DOS moving-film comparison supersedes the earlier lack
of same-frame evidence: presentation indices 34, 60, 86 and 112 match
Firestaff's M11 RGB output byte for byte (see DONE-dm2.md and the native CLI
digest regression). Complete intro timing, audio, every frame and other
editions are still unverified. The later dungeon photos are a separate gap.

2026-12-20 DOS start-corridor wall/object follow-up: The supplied screenshots
and a local map-0 `(1,7,north)` capture exposed distant source objects over a
nearer cave wall. The renderer now restores the pre-object composited frame
through opaque pixels of source-keyed nearer wall panels after each object
pass, and the original-media RGB crop regression covers that pose.
This closes the demonstrated wall/object layering defect at the captured pose.
The next authentic-media capture at the start pose `(1,8,north)` exposed a
second overdraw: a distant blue wall ornament covered the nearer cave wall.
The ornament pass now sorts source cells by tile pass and restores nearer
opaque wall pixels after each ornament. The start and one-step-forward RGB
crop regressions pass with accepted frames and zero fallback draws. A local
DOSBox-X original entry capture shows the cave layout without the large
ornament, but its source map coordinate was not instrumented; this is visual
corroboration, not a certified pixel-parity pair. Doors and legacy projectiles
still run in separate whole-frame passes; source teleporter fields and current
live missiles now enter the static-object tile walk. The complete
`DM2_DRAW_DUNGEON_TILES` painter order and original-executable pixel parity
remain open.
At `93220c5221`, fresh local DOS-English 320x200 captures at map 0
`(1,8,north)` and `(1,7,north)` showed none of the large blue foreground
objects in the user photos; the original-media full-viewport regression passed.
The photographed save, map position, direction and build are unknown, so
these captures do not establish that the exact reported scene is fixed.

2026-12-21 wall-tile item follow-up: the remaining small blue/brown corridor
objects traced to 13 DB5..DB10 records on original map-0 type-0 wall tiles at
`(0,5)`, `(2,5)` and `(3,5)`. SKProject's wall-tile branch does not call
`DM2_DRAW_STATIC_OBJECT`; Firestaff now excludes those records from floor
art. At `(1,8,north)` and `(1,7,north)`, the authenticated item material
trace count is zero and the accepted presented viewport crops are updated.
A grey wall ornament remains visible at the left edge. A read-only trace
identifies WALL_GFX 91 on map-0 wall `(0,5)`, source cells 12 and 7; the
source `DM2_DRAW_WALL_TILE` admits ornaments for both cells. The local
DOSBox-X entry crop contains a narrow grey sliver. Firestaff previously
exposed a wider one because the D2/D3 side-wall ornament plan used screen
lane +/-2 or +/-3 as the source face value. SKProject `table1d6afe` passes
face +/-1 for these cells; the larger values wrongly selected the special
wide outer-lane stretch. Corrected source-face values narrow the Firestaff
shape at both authenticated poses. Establish an instrumented original pose
before claiming complete corridor pixel parity.

A local RGB diagnostic restricted to near-neutral pixels in the left cave
region bounded the original entry sliver at viewport x=79..84 and the
Firestaff entry shape at x=78..93. After one forward move, the bounds were
x=63..72 and x=63..82 respectively. This is corroborating image evidence,
not an original-coordinate assertion. The DOS GRAPHICSSET scene color key is
9, whereas SKProject `DM2_DRAW_WALL` supplies alpha mask 0 at rest through
`QUERY_TEMP_PICST`; a temporary renderer candidate that used raw index 0
for wall drawing and replay removed valid cave-wall pixels in both authentic
Firestaff poses and was reverted. Trace the decoded wall bitmap and source
alpha transform before changing that key. After the face-value correction,
the corresponding Firestaff bounds are x=79..86 and x=63..72. The remaining
pixel differences and exact original-coordinate identity are unverified.

The corridor regression now covers the full 224×136 dungeon viewport at
both poses. The next visual parity check needs an original DOS capture with
instrumented map coordinate and direction; compare corresponding full
viewports, then isolate any mismatch by source pass.

Outer-lane wall ornaments now have six dedicated source calls for cells 9,
10, 14 and 15, with front-before-side ordering for 14/15. SKProject v5
`skguivwp.cpp:6119-6139,6703-6739` converts the lateral
argument to summary slot 4, 5 or 6 before indexing the current cell's
ornament words. For cell 14 it calls lateral 0 (slot 5, relative side 2),
then lateral -2 (slot 4, relative side 1). The prior fixture at wall `(2,5)`
and party `(4,8,north)` found WALL_GFX 91 on relative side 0 (slot 3), which
neither call selects. The authentic fixture now explicitly checks that
slots 4 and 5 are empty. At the same floor pose, wall `(6,6)` projects to
source cell 10, whose lateral +2 call selects relative side 3 and WALL_GFX
91 field 1. The accepted DOS frame consumes that material, but the final
indexed image is unchanged when outer calls are removed: nearer walls hide
it. At `(4,5,north)`, source cell 15 selects a right-side ornament from
wall `(6,2)`; the accepted indexed viewport does change when outer calls
are removed. This is a Firestaff regression baseline, not a match to an
instrumented original DOS frame. Compare that same original pose and other
outer-wall cases before claiming pixel parity or cross-platform coverage.

2026-11-01 DM2 Amiga no-game M12 runtime retest at `93c644549`: the local
`m12_main_menu_runtime_real_media` test passed with
`FIRESTAFF_MAIN_MENU_GAME=dm2-amiga` (90.80 s) against the installed original
Amiga archive. It selected Amiga from the launcher, completed the native
startup menu, and verified first-runtime state plus the Amiga GDAT squad panel
at RECT_47. The test checked that the original archive remained unchanged.
This is SDL dummy-driver startup evidence, not native display/input or complete
DM2 parity.

2026-10-31 skproject `DM2_query_0cee_1a46` DB2 text animation cases:
The extended query now walks DB2 text and DB3 actuator records in list order.
DB2 TextMode-1 static extensions stay on the static path; ext-usage 1/2 and
visibility-gated 4/5/7/8/13 query WALL_GFX animation field 0x0d at the source
game tick. A zero word-value correctly falls through to dtText before the
frame-one fallback. Big-endian DB2 ext-usage-2 regressions cover the animated
frame and the absent-animation fallback. Full actuator animation variants and
viewport integration remain open.

The source orientation mask is now preserved for DB2 ext-usage 14 and active,
once-only DB3 actuator 0x7e records. A regression verifies that a later
same-facing DB2 ornament cannot overwrite an ext-usage-14 side clear. This
closes those visited-orientation cases only. Additional no-animation regressions
cover inactive/type-state paths and selected animated frames for actuator
types 0x17, 0x1a, 0x1b, 0x2c, and 0x32, including actuator tick and phase
offset inputs. Full animation sequences, other actuator variants, viewport
integration, source captures, and all-platform behavior remain open.

2026-10-31 skproject `DRAW_WALL_ORNATE` SeeThruWalls gate:
`SKWIN/SkWinCore.cpp:22967-22980` suppresses the D1 front-wall ornament at
source cell 3 while the extended SeeThruWalls effect is active. The DM2 runtime
now reads active type-0x49 timers and omits that cell's ornament metadata;
regressions verify type-0x49 timer detection, suppression, and that other cells
and the inactive case are unchanged. This does not implement the rest of DRAW_WALL_ORNATE's window,
overlay, alcove, and Cryocell presentation branches.

2026-10-31 skproject `DM2_query_0cee_1a46` packed output parity:
`dm2_v1_skproject_query_0cee_1a46_ext_summary` now exposes the source's
in-place `s_8wordarray[3..7]` updates while preserving the simpler renderer
wrapper. Its ordered text path writes packed decoration/frame values and the
usage-14 clear/record marker; actuator shop/resurrection branches write word 7.
Actuator type `0x41` now returns its source actuator-data word in the packed
frame bits rather than zero (`c_querydb.cpp:3529-3533`, `3703-3723`). Synthetic
big-endian regression coverage checks the type-`0x41` value and packed array
write, plus type-`0x3f` word-7 mutation. The renderer-facing actuator field is
normalized to the source image-entry base plus the packed frame offset, so an
inactive actuator's packed offset zero still draws base entry 1 (front) or 0
(side); active offsets and type `0x41` use the same rule. Runtime composition
still uses direct wall index/field output, and other actuator, source-capture,
and all-platform cases remain open.

2026-10-31 runtime integration for `DM2_query_0cee_1a46`: the DM2 door metadata
path now consumes the ordered, GDAT-aware query with the current game tick,
map wall-GFX list, and authenticated asset loader. This makes the supported
static/animated DB2 and state-dependent DB3 result available to the viewport's
door-button renderer instead of relying on the old static text/ordinal helpers.
The executable builds and `dm2_v1_skproject_core` passes. Full wall-side
decoration integration, source-case runtime captures, and all-platform
actuator/text behavior remain open.

2026-10-31 SKProject `QUERY_BLIT_RECT` containment anchor 6: the wall-ornament
rectangle helper now sets the vertical offset to the parent height, matching
`SKWINSPX/src/v4/skbltgfx.cpp::QUERY_BLIT_RECT` case 6, where `di` remains the
parent rectangle height. The regression covers a deferred mode-6 containment
chain; the dedicated wall-ornament test and authentic DOS class-2 scan pass
(51/51). This closes the uninitialized vertical-offset case only; authentic
wall-ornament placement/render comparisons across platforms remain open.

2026-10-31 skproject `DM2_QUERY_ORNATE_ANIM_FRAME` missing-entry fallback:
When GDAT field 0x0d has a zero word value, skproject falls through to dtText;
when neither has animation data, it returns frame 1 (`c_querydb.cpp:471-517`).
Firestaff now
returns an accepted length-one/frame-one receipt for that source fallback; the
GDAT receipt regression covers the absent-animation case. Malformed
unterminated sequences still fail closed.

2026-10-31 skproject `DM2_query_0cee_1a46` actuator type 0x4a:
The side-decoration query now implements the source's actuator 0x4a field as
`active_status ^ once_only` (c_querydb.cpp:3553-3565). Big-endian regression
cases cover all four status-bit combinations. The remaining actuator categories,
ornate-animation behavior, and viewport integration remain open.

2026-10-31 skproject `DM2_query_0cee_1a46` actuator type 0x7f:
The source has a special branch for type 0x7e only; type 0x7f falls through to
the default wall-GFX field zero (`c_querydb.cpp:3524`). Firestaff no longer
requests ornate animation for type 0x7f. A big-endian DB3 regression verifies
the static field with no GDAT animation loader.

2026-10-31 skproject `DM2_query_0cee_1a46` query result and endian handling:
The actuator side-decoration query now uses the Dungeon record-word accessor for
DB3 words, so Mac/Amiga big-endian actuator type, status, and animation fields
are decoded in source byte order. The wrapper now interprets
`dm2_v1_dungeon_find_text_wall_gfx` correctly: its return value is zero for a
static text match and negative when the walk finds no match or cannot traverse.
A synthetic big-endian DB3 wall switch regression verifies it reaches the
actuator branch and returns its wall-GFX index/field. Full query integration into
the viewport renderer and the complete actuator animation cases remain open.

# Firestaff TODO — DM2

2026-12-19 DM2 delayed push/pull (historical fixture invalidated 2026-12-22):
The original-media assertions described below used an absent SKSAVE0 DB4 at
map 11 `(7,10)` and no longer count as current verification. The data-free
pending-state test remains valid. See the correction at the top of this file.
SKProject DOS and v5 preserve a pending creature, command, party pose and
countdown when `PERFORM_MOVE` delays a heavy party step. Firestaff now stores
that transaction independently of the click preview, revalidates the party
and DB4 creature at tick reentry, and runs command 3's pre-move or commands
4–6's post-move body transfer. Immediate movement reuses the first walk-delay
calculation, while delayed reentry performs a new source delay pass and retains
the source's minimum one-tick movement clock while the countdown is one. A
new party-map transition clears the pending countdown before reentry, following
both source game loops. Timer handlers may temporarily change Firestaff's
active record map; pending reentry restores the saved party map as
`DM2_PROCEED_TIMERS` does before returning to the game loop. The local
app and DM2 integration target build. The new data-free pending-state test
checks countdown and stale map, pose, facing and creature; six other focused
DM2 tests, including the movement collision gate and shared runtime weather
test, pass. With the local original DOS archive, all six authentic push/pull
tests pass: arrow 1 moves both party and DB4 body, while arrows 0, 2, 3, 4,
and 5 reject blocked destinations without changing party, body, or stamina.
The arrow-1 transaction completes on exactly the eighth runtime tick in the
fixed SKSAVE0 in-memory pose and hero fixture, with no partial earlier move.
An additional authentic test changes the party pose while the transaction is
pending; after 16 ticks, the party stays at the new pose and the DB4 body
stays at its source. Add original-media tests for other countdown branches,
stale creature, command 3 versus 4–6 ordering, stamina/RNG, turning and
DB4 ownership before calling the handoff fully verified.
An isolated SKSAVE0 Aura of Speed spell fixture now verifies arrow 1's
immediate move with zero runtime ticks; natural spell availability and other
immediate branches remain unverified.
The authentic arrow-1 fixture now verifies the decoded and raw next links
from both affected dungeon tile roots before and after relocation. The
decoded DB4 pool ends this SKSAVE0 chain in NULL,
while the mounted dungeon uses END; both are terminal in Firestaff's bounded
creature lookup. The live mirror check now admits that terminal equivalence,
and the fixture checks body membership plus conservation of every record
handle across the two cells. It rejects a temporary in-memory nonterminal
link mismatch and restores the original bytes before input. The alternate
`(8,10,W)` command-4 pose has no
opaque front-body hit; `(7,9,S)` renders the body but rejects arrow 2 at
preview. A diagnostic `(7,11,N)` pose also has no admitted opaque front-body
hit in the authentic SKSAVE0 viewport. That historical save fixture never
established command-4 success; the separate mounted New Game map-3 fixture
now does. Other record chains and source-to-runtime save persistence remain
open.

2026-12-19 DM2 movement RNG order (source-backed, original-media check open):
SKProject v5 `skmove.cpp::DM2_PERFORM_MOVE` calls
`DM2_CALC_PLAYER_WALK_DELAY` only for living heroes, then calls
`get_max_load` again in the movement stamina pass. The delay helper returns
before `get_max_load` while Aura of Speed is active.
DOS `SKWINDOS/dm2byf.cpp::SKW_PERFORM_MOVE` confirms the two call sites, but
`dm2bya.cpp::SKW_GET_PLAYER_ABILITY` changes the aura byte during the first
current-ability query. The second DOS load query therefore does not repeat
the strength-enchantment draw in the ordinary path. Firestaff previously
queried dead heroes and reused the delay pass's max load for stamina. Runtime
now makes both source calls and applies the DOS aura mutation; Aura of Speed
skips the delay-pass query. The DOS helper has a data-free regression, and the
local app and DM2 integration target build. The local DM2 archive is now
available; the specific enchanted-hero and Aura of Speed cases have not been
run against it for RNG and stamina receipts. An isolated SKSAVE0 spell fixture
does verify Aura of Speed's immediate push/pull movement, without those
receipts. Verify live RNG,
stamina and movement receipts with a strength-enchanted hero and Aura of Speed
before calling gameplay parity for these branches.

2026-12-19 SKProject v5 push/pull live transaction (partial):
`skguivwp.cpp::DM2_CHANCE_TABLE_OPERATION` tests the candidate party step and
`DM2_IS_CREATURE_MOVABLE_THERE`, then highlights a valid arrow. It does not
test whether the party can lift the creature. On the following viewport
click, `skevents.cpp::DM2_CLICK_VWPT` calls
`DM2_PUSH_PULL_RIGID_BODY`; that function resolves the selected direction,
checks the creature destination, runs `DM2_move_12b4_099e` (including its
stamina effects), publishes the displacement context, then enters
`DM2_PERFORM_MOVE`. Firestaff now wires the PC C080 click to a runtime
transaction that revalidates the preview pose and creature identity, runs the
click-time lift check, and applies the source failed-lift RANDDIR/noise followup.
It carries the pending creature through party movement, moves it before
command-3 movement or after accepted command-4/5/6 movement, and applies the
source turn mode. DB4/timer/dungeon rollback is limited to technical partial
record-move failure. The six pointer zones map to push direction offsets
`[0,+1,+2,+2,+2,-1]`, movement parameters `[3,3,4,5,6,3]`, and squad turn modes
`[0,2,1,0,2,1]`, all relative to the party's facing. The current build and
focused `dm2_v1_skproject_core`, `dm2_v1_event_handlers_pc34_compat`, and
authentic DOS new-game startup tests pass. The authentic SKSAVE0 C080/HUD
fixture now covers one successful delayed transaction, five blocked arrow
previews, and stale-party-pose cancellation. Success/failure RNG receipts,
command 4–6 movement, rejected party movement, stale creature cancellation,
and DB4 chain integrity remain unverified. Keep the feature partial until
those scenarios pass. Do not gate
preview arrows on party strength. References: SKWINSPX v5
`skguivwp.cpp::DM2_CHANCE_TABLE_OPERATION`,
`skevents.cpp::DM2_CLICK_VWPT` and `DM2_PUSH_PULL_RIGID_BODY`,
`skmove.cpp::DM2_move_12b4_099e` and `DM2_PERFORM_MOVE`.

2026-12-17 DM2 push/pull HUD materials: the source-native HUD plan can now
rebuild all six arrows from INTERFACE_GENERAL/3 fields 14, 16, 18, 20, 22,
and 24, and use the following field for the selected arrow. Renderer
validation admits this plan only when its mode and command hash agree. The
authentic DOS-English real-media test checks those source fields and renders
selected and unselected arrows without fallback. The PC-English/French M11 path now arms on an
opaque center hit of the live front creature, updates the preview on pointer
motion only when `IS_CREATURE_MOVABLE_THERE` accepts the candidate, and passes
the transient state into the source-native HUD plan. The next click currently
dispatches through the runtime transaction described in the 2026-12-19 entry;
live creature movement remains unverified. References: SKProject
`skguidrw.cpp` (`DRAW_ARROW_PANEL`,
`HIGHLIGHT_ARROW_PANEL`), `skguivwp.cpp` (`DM2_CHANCE_TABLE_OPERATION`), and
`skevents.cpp` (`DM2_CLICK_VWPT`, `DM2_PUSH_PULL_RIGID_BODY`). Source arming
starts from an opaque center hit on the front creature when AI flag bit 0 is
set and weight is not `0xff`; pointer preview checks the proposed creature
destination before highlighting an arrow. On click, the source runs
`DM2_move_12b4_099e` to determine whether the party can lift the creature and
applies stamina effects before entering `PERFORM_MOVE`. That lift check is a
click-time gate, not a preview gate. The remaining gap is authentic-media
runtime evidence for the selected arrow transaction and all source
`PERFORM_MOVE` consequences.

2026-12-17 DM2 push/pull pointer zones: added a source-shaped geometry helper
for `CHANCE_TABLE_OPERATION`, including the 20-pixel horizontal and 15-pixel
vertical boundaries, mode 0 upper-region fallthrough, mode 6 center/outside
behavior, and source viewport-origin clipping. Boundary cases compile and
pass in an isolated runtime check. That classifier is now integrated with the
active-mode/front-creature gates (`v1e12ce`, `v1d4000`), destination validation,
source arrow highlight and commit transaction. Keep push/pull gameplay PARTIAL
until authentic-media transaction coverage passes. Reference: SKProject
`SKWINSPX/src/v5/skguivwp.cpp`,
`DM2_CHANCE_TABLE_OPERATION` (6989–7128).

2026-12-07 SKProject item-consumption and input-dispatch gap: DOS
`SKW_PLAYER_CONSUME_OBJECT` (`SKWINDOS/dm2byf.cpp:7045`), SPX v4
`PLAYER_CONSUME_OBJECT` (`SKWINSPX/src/v4/skchamp.cpp:1323`), and SPX v5
`DM2_PLAYER_CONSUME_OBJECT` (`SKWINSPX/src/v5/skhero.cpp:3000`) route food,
water, potions, drinks, scrolls and other items to distinct source behaviors.
For food, DOS `SKW_2759_222e` (`SKWINDOS/dm2byh.cpp:2512`), SPX v4
`USE_ITEM_FROM_HAND` (`skchamp.cpp:1359`), and SPX v5
`DM2_USE_ITEM_FROM_HAND` (`skhero.cpp:3064`) query DBSPEC field 3 through
`QUERY_GDAT_FOOD_VALUE_FROM_RECORD`. A nonzero value raises the selected
hero's food to at most `0x800`, processes item bonus mode 2, deallocates the
consumed record, and clears its hand/inventory owner. AI food-value callers
remain separate from player item use. The source UI reaches the
cursor-held item through DOS `dm2byh.cpp:4232+`, SPX v4 mouth event `0x46` in
`skuievnt.cpp:855`, and SPX v5 event `70` in `uiinput.cpp:407`.
Firestaff's source-save loader does retain this cursor-hand object: the direct
root parser takes the final root after the hero inventory roots, publishes it as
`leader_hand_record`, and `GAME_LOAD` transfers it to `leader_hand_object`; the
M11 inventory swap uses that same owner. This matches the SKProject v5
`savegamewpc.w_00` root (`SKULLWIN/c_savegame.cpp:1185-1200`) and the SPX v4
`glbLeaderHandPossession.object` root (`skcore.cpp:9223-9242`). DOS PC M11 now
dispatches inventory event 70 through the source hitbox and a transactional
food-consumption owner: it validates a living active leader and a DB5–DB10
held item, applies the signed GDAT food delta with the 0x800 cap, runs source
item-bonus mode 2, deallocates the record, and clears both hand ownership
views. The authentic DOS English M11 regression verifies an active edible
hand item in three Resume saves and rejects food held by a dead leader; it
also confirms that the New Game party has no edible inventory item. The v5
`DM2_HANDLE_UI_EVENT` (`uiinput.cpp:290`) gates events on movement, blocked
state, viewport generation, and game-end state before dispatching event 70 and
event 129 position recompute; M11 does not use this common dispatcher. The
registered French DOS New Game input test passes the local retail food and
charged-water mouth path, including charge exhaustion. French Resume and
other platform routes still need runtime evidence. The source
mouse-capture transition (`vcapture2` in v5) has no corresponding runtime
state/route. `DM2_EXEC_EVENT` (`uiinput.cpp:574`) and `DM2_EVENT_LOOP`
(`uiinput.cpp:919`) remain callback-only helpers without the source
event-memory, mouse, queue, render, and refresh owners. Continue edition-
specific item-use, mouth/capture, and input-dispatch parity, retaining
`PARTIAL` until all supported platform routes are covered. References:
SKWINDOS
`dm2byb.cpp:136-138`, `dm2byh.cpp:2512+,4232+`; SPX v4 `skitem.cpp:420-423`,
`skchamp.cpp:1359+`, `skuievnt.cpp:855`; SPX v5 `skgdtqdb.cpp:1040-1044`,
`skhero.cpp:3064+`, `uiinput.cpp:407`.

2026-12-19 DOS water mouth follow-up: the M11 event-70 path now supports the
source charged-water branch. Original DOS English map 0 has a charged DB10
record (`a8be`, class 21/1) on a non-passable wall cell (raw tile `16`)
whose DBSPEC field 0 carries the drink flag.
The original-media test cuts that source record from its original wall-square
chain into the in-memory hand and checks that its square owner is gone. It proves
water gain, three charges spent, retained hand ownership,
and exhausted-charge rejection. The registered French DOS New Game input
test passes the same path against the local French archive. These checks do
not prove natural pickup from tile (0,0), saved-game water availability,
source noise/HUD dirty flags, or non-DOS routes. New Game reaches the same
GAME_LOAD-ready state as Resume;
its bounded map-16 same-square floor pickup-to-mouth food route is verified.
The earlier adjacent `(4,4)` pose draws the direction-zero item but source
cell 3 does not admit its click. Natural campaign navigation to the item
remains open.
DOS mouth event 70 now accepts cursor-only GDAT food and charged-water items;
the former clears only the cursor while the latter keeps it and spends one
charge. Separate SKSAVE2 candidate fixtures prove hero food/water, record
state and unchanged equipped slot/snapshot. Viewport floor pickup now places
the detached item only in the cursor; the authenticated map-16 New Game food
path checks the equipped slot through pickup and mouth consumption. Campaign
navigation to that tile, food animation and other editions remain open.
DOS potion kinds 0–9 now use a source-shaped consumption transaction. These
cover abilities, antidote, stamina, aura, mana, HP and injury clearing,
and water. A source audit corrected the kind field: SKWINDOS
`ulrshift(W2, 1, 9) - 6` reads W2 bits 8–14, whereas Firestaff previously
read bits 9–15. Original SKSAVE2.BAK DB8 `0x2000` has W2 `0x1400`, source
class-2 value 20: it is an empty flask, not an antidote potion. The earlier
kind-4 interpretation and fixture encoding were incorrect. Direct runtime
tests re-encode that record only in private candidate memory, transfer it
from its decoded hero-0 hand slot to the cursor, consume it,
and check the empty DB8 flask type `0x14`. Separate M11 retail mouth pointer
tests pass for kinds 4 and 6. The other kinds have direct runtime tests only.
The former hero-1/slot-9 fixture assumption was invalid after the corrected
save decode; all twelve affected tests now detach hero-0/slot-0 and pass
against the local DOS archive. These are private candidate states; natural
acquisition and matched original-executable potion timing remain open.
A separate in-memory poisoned
fixture checks cure amount 8 across two timers in source-slot order despite
opposite tick order, leaving poison 2 and one timer of value 2. The original
empty flask is rejected as source kind 14 without changing hand, hero,
timers or records. An independent SKSAVE2 private-candidate M11 event-70
mouth test also rejects that unmodified W2 with IGNORED and preserves cursor,
hero/snapshot and each original DB8 owner. A separate
in-memory kind-9 variant checks +1600 water and saturation at 2048 with the
same flask replacement. Both original archives and the baseline save remain
unchanged. A distinct in-memory DB8 variant tests kinds 0–3 at power 0 and
255 and checks the four source ability indices, the 220 cap, and flask state.
The source computes a shared signed divisor before dispatch; power 35
would divide by zero, so Firestaff rejects it before mutation for all kinds.
The kind-5 test includes the DOS/x86 negative-divisor outcome at power 36;
its broader campaign behavior remains unverified. Kind 8 now uses the live
source RNG for injury clearing; its in-memory fixture verifies zero, one,
two and ten draws, but natural campaign paths and post-RNG transaction
failure remain unverified.
The Amiga New Game original-media kind-8 power-15 candidate now verifies
injury clearing at seed 0 and retention after nine draws at seed 227, matching
SPX v4's zero-draw first pass. Natural injury and M11 mouth-click coverage for
an injured hero, other powers, and Mac/Towns injury handling remain open.
Kind 6 has constructed DOS evidence for a new aura-2 timer, shared timer-mask
overlap, 16-bit power accumulation above 255, and full-queue rollback.
An independent live-runtime tick test verifies that the aura remains at
power 12 through tick 143 and expires on tick 144, with type-0x48 dispatch.
Equal-tick source-slot ordering, multiple overlapping timers, expiry through
the M11 presentation loop, natural acquisition, save/reload, non-DOS routes
and other item-use branches remain open.
DOS event 70 consumes the cursor-held DB8 and returns the empty flask to that
cursor without replacing the selected hero's equipped hand slot. A separate
SKSAVE2 in-memory candidate and M11 retail mouth test exercises this ownership
split. The other nine focused DOS potion fixtures now also put the original
DB8 only in the candidate cursor and check the equipped slot remains unchanged.
These constructed states do not prove natural acquisition.

2026-12-04 FM Towns TEMP_PICST rectangle contract: added a separate
`dm2_v1_boot_query_temp_picst_rect` path for SKProject's
`DRAW_FLYING_ITEM` rectangle query. It preserves generic `QUERY_BLIT_RECT`,
applies `query2=0`, uses already-stretched dimensions, interprets
`rect|0x8000` as the anchor-offset path, and returns the clipped source crop.
The authentic FM Towns gameplay test passes source-derived vectors for a
signed vertical offset and nested viewport clipping, including the rejected
unsigned-rectangle case. HME Fireball framebuffer rendering remains open: the
M11 path still needs an inline source-slot merge and the complete dynamic
light/palette consumer. This primitive does not establish a rendered Fireball
or visual parity. References: SKProject `DM2_DRAW_FLYING_ITEM`,
`QUERY_BLIT_RECT`, `QUERY_PICST_IT`, and `DRAW_PICST`.

2026-10-31 SKProject `STEP_DOOR` GAME_LOAD collision follow-up: the runtime
session candidate now resolves the active map's G1 door graphic and handles
party-first closing-door damage/noise plus threshold-admitted non-immune DB4
attacks, state changes, delayed sound timers, and the source extra door tick.
Candidate timer, sound, party/RNG, record-pool, CAII, tile, and door-record
mutations roll back together on rejected effects. Source-variant review found
a material difference: SKULLWIN/c_tim_proc.cpp halves the door-strength HP
delta and clamps it to at least one when AIDef w24 bit 12 is set, while
SKWINSPX/skevent.cpp and SKWIN/SkWinCore.cpp set the delta to zero. The live
and candidate paths now follow the SKWINDOS branch. Map this behavior to
every supported DM2 edition before claiming platform parity. The direct
world-owner receipt is still structural, live runtime cannot resolve active
G1 mapping for off-current maps, and exact audio edge behavior remains
unverified.

2026-10-31 shop-glass viewport routing: the wall-ornament source plan now
retains the live DB3 wall-panel/floor-shop actuator pair and current floor
item from the visible source tile, including source byte order on
Macintosh/Amiga records. A validated pair routes the shop alcove away from
the generic ornament material requirement, matching `DRAW_WALL_ORNATE`'s
dispatch to `_32cb_0f82_SHOP_GLASS`. The selected item's GDAT image and the
shop navigation board are resolved with their own palettes, source offsets
and clipped destinations. When the whitelist is absent and the selected item
is not already on the shop tile or in a creature's possession there, the
source sold-out icon is drawn between the merchandise and navigation images.
The missing-name/price/high-bit list in this dated entry is superseded by the
2026-12-17 DOS work above: those panel assets and values now render, and
flagged stock uses the source allocation path. Party ownership
still cannot resolve the eight hand containers because the separate
`ddat.v1d67bc` owner is not connected; an otherwise-unmatched subtype-filtered
candidate fails closed. No DM2 platform has full shop parity.

2026-10-31 skproject `DRAW_WALL_ORNATE` generic overlay: the runtime render
plan now resolves optional `WALL_GFX` image field `0x0f` for non-shop alcoves,
uses the source rectangle, scale, flip, and local palette, and draws it after
the base ornament. Shop-glass alcove type `2` is kept out of this generic path
because source calls `_32cb_0f82_SHOP_GLASS` there; its selected merchandise
image now has a separate source-bound draw path. The material-gate regression verifies that an
overlay plan cannot draw without authenticated GDAT data. Original-media
visual confirmation and shop glass dynamics remain open. The refetched
`SKWIN/data_dm2_dm/graphics.dat`
contains no loadable generic overlay for a pixel comparison, so the optional
real-media render case skips for that asset set.

2026-10-31 skproject shop interaction remains partial. The source path begins
at `SKWIN/SkWinCore.cpp::DRAW_WALL_ORNATE` and
`::_32cb_0f82_SHOP_GLASS`, which resolves the active wall actuator, a floor
shop actuator (type `0x30`), DB14 item state, creature item masks, and
`WALL_GFX` artwork. Preserve the complete source order from
`SkWinCore.cpp:22703-22874`: resolve the first same-tile floor actuator `0x30`
and wall-panel actuator `0x3f`; when the wall actuator is inactive or
once-only, load its CREATURES item mask from index `ActuatorData` and text
field `(Delay * 3) + 0x10`; cycle candidates in the `WALL_GFX/dt08/0x13`
whitelist order (or modulo 512 when that list is absent); filter the mask,
shop subtype word bit `0x1000`, wall/floor stock presence, and current party
inventory/containers/hands via `_2fcf_16ff`/`_2fcf_164e`; then clear once-only,
activate both actuators, and write the selected item to the floor actuator.
`dm2_v1_shop_select_masked_stock` now implements the bounded list-order or
modulo-512 mask scan, decodes source-endian `WALL_GFX/dt08/0x13` words, and
preserves the raw whitelist word, including its high-bit allocation flag. An
eligibility callback provides the remaining source subtype/ownership filter
seam. Its focused compatibility test covers endian order, forward/backward
cycling, mask and callback skips, missing-list cycling, and exhaustion. The
runtime now begins this transition from the shop-glass render route and reads
and mutates authenticated session record pools in source byte order. Party
ownership still cannot resolve the eight hand containers because the separate
`ddat.v1d67bc` owner is not connected; an otherwise-unmatched subtype-filtered
candidate fails closed.
The same source call draws the item image, sold-out icon when applicable, and
nav board (now implemented with their GDAT images, palettes, offsets and
clipped rectangles), item name and buy/sell prices for cell 3, and may spawn a
deeply allocated DB item when the whitelist item has bit `0x8000`.
`_48ae_05ae_CREATURE` supplies displayed prices. Commerce is a separate
merchant-creature flow: SKProject `skcrture.cpp::PLACE_MERCHANDISE` and
`::TAKE_MERCHANDISE` move accepted inventory between the merchant and barter
tables. The DM2 retail manual describes placing payment/items on the tables
and waiting for the merchant to exchange them. Firestaff has source-bound CCM
handlers for those commands, including item-mask admission and record transfer,
but no end-to-end retail test yet drives a merchant through purchase, sale,
change, and rejection. The public fixed-catalog `buy_from_shop`/`sell_to_shop`
wrappers remain rejected and are not the source interaction. Do not restore the
retired catalog, fabricated NPC dialog, or generic price formulas. Remaining
work is to test the full player/table/merchant loop with authentic DM2 data
across supported platforms, and resolve hand-container mode and any observed
ownership, timer, or audio gaps. References: SKProject
`SKWINSPX/src/v4/skguidrw.cpp::_32cb_0f82_SHOP_GLASS`,
`skcore.cpp::_48ae_05ae_CREATURE`, `skgame.cpp::MOVE_RECORD_AT_WALL`,
`skcrture.cpp::PLACE_MERCHANDISE`/`TAKE_MERCHANDISE`; retail manual,
“On Shopkeepers” (MOCAGH `dm2-alt-manual.pdf`, pp. 50–51).

2026-10-31 skproject `DM2_query_0cee_1a46` packed side-summary consumption:
visible wall metadata now calls the source-shaped summary entry point and
reads the selected side's packed `s_8wordarray[3..6]` word for the WALL_GFX
index and frame offset. It cross-checks the helper's direct outputs before
binding render metadata, so inconsistent or truncated summary data fails
closed. `test_dm2_v1_skproject_core` and
`test_dm2_v1_wall_ornament_material_gate` pass. The broader M11 startup gate
now compares the boot profile with the selected version's matched owner
(outer archive for archive members, parent directory for loose files). The
source receipt now honors `SUMMARY_IMAGE` direct palette indices for decoded
8bpp/IMG9 images, accepts absent ornament fields with the source's zero
defaults, and permits packed position words whose low byte selects the
rectangle. The authentic DOS startup gate now consumes its first source-owned
M11 frame. Complete room-wide summary-array construction, Cryocell presentation,
source-case render captures, and all-platform parity remain open.

2026-10-31 external-disk original-media retest: local
`dm2_fmtowns_m11_gameplay_real_media` and
`dm2_v1_fmtowns_debug_source_frame_trace_real_media` passed against the HME-242
FM Towns archive. The gameplay test reached dynamic map 3 `(8,4)` and consumed
the complete source light receipt; the debug test verified the original title
frame trace. Macintosh/Retina and DOS, Amiga runtime parity remain open.

2026-10-31 skproject `DM2_PROCEED_LIGHT` darkness-step parity: the source at
`SKULLWIN/c_light.cpp:625-646` sets `skip00710` for torch type `0x26` after its
quarter-step adjustment, while darkness type `0x06` and bright light type
`0x27` halve and decrement their steps. Firestaff now preserves this distinction
for timer values and `table1d6702` deltas. Focused regressions assert exact
darkness, torch, and bright-light ticks and global-light deltas. This checks the
shared algorithm; original-media runtime timing and DOS, Amiga, FM Towns, and
Macintosh lane behavior remain open.

2026-10-31 current-main real-media retest: built commit `23c52ea70` on TRV2
and passed `dm2_fmtowns_m11_gameplay_real_media` against the original HME-242
FM Towns archive. The regression reaches dynamic map 3 `(8,4)` and consumes a
complete c_light receipt. Focused `dm2_v1_light_ops` and
`dm2_v1_skproject_core` tests also pass. The real-media direct-exit matrix
passed for `--game dm1`, `--game csb`, and `--game dm2`: after Return to Menu,
each process exits without reopening the launcher. In this SDL dummy run,
DM2's authenticated 225-frame FM Towns title stream took about 26 seconds on
the TRV2 software renderer; `--debug` reported high CPU during the title.
This is host-specific smoke evidence, not a native M5 performance result.

2026-10-31 skproject dynamic c_light admission and flags-3 class-0 branch:
`dm2_runtime_try_light_mode8` now attempts authenticated dynamic-light maps
without the former four-coordinate FM Towns gate; incomplete source walks still
block the transaction. `DM2_ADD_BACKGROUND_LIGHT_FROM_TILE` flags 3 now resolves
summarized class-0 nodes as no-op, matching `c_light.cpp:233-243`. Data-free
mode-7 and visibility tests pass. The class-1 floor-actuator route now carries
the source F8 and GDAT 99 weather terms through authenticated record/GDAT
receipts; focused accumulator checks cover its light, weather and high-bit
gates. The HME-242 real-media regression for map 3 `(8,4)` now passes with the
original FM Towns archive: its class-1 DB2 ext-usage-10 ornament chain reaches
a complete mode-8/mode-7 receipt, and the resulting c_light stripe is consumed
by the runtime frame. The class-4 and class-5 non-admission decisions also
match SK1C9A's action-23 mask. Runtime evidence remains FM Towns-only; DOS,
Amiga, Macintosh and other-edition runtime coverage remains open, as do other
record-derived light branches.

Source comparison found concrete unresolved `DM2_ADD_BACKGROUND_LIGHT_FROM_TILE`
branches: skproject `SKULLWIN/c_gui_vp.cpp::DM2_SUMMARIZE_STONE_ROOM`
(:2497-3087) classifies raw class-3 tiles as summary types `0x12`/`0x13` and
raw class-4 tiles as `0x10`/`0x11`, may redirect class-4 summaries to an
adjacent tile according to the incoming direction, and carries the selected
record link into `SKULLWIN/c_light.cpp` (:231-435). Firestaff now admits bounded
mode-7 class-3 summaries, direction-matched class-4 summaries with their
source record link, and class-4 mismatches whose source-selected adjacent
root is empty or has a decoded record class above 3. Flags-3 walks up to 256
authenticated links, accumulates DBE/DBF terms and creature F8, and passes
focused accumulator regressions. Flags-4 is a no-op for any accepted
class-3/4 record-chain root, because the source flag mask disables its record
and creature terms.
Class-4 direction mismatches now follow the source's direction-plus-one
adjacent-square route. Empty roots and decoded record classes above 3 match
the source query's early-return behavior. Class-0..3 roots now pass the
bounded light receipt only when their complete record graph and linked records
validate; `query_0cee_1a46` side-decoration fields are separate from the tile,
root, and ornament values consumed by `c_light.cpp`. Full decoration selection
and actuator animation remain open. A flagged center or adjacent
root is rejected if its first-thing table lookup fails; regressions cover both
malformed-root cases so the loader's `-1` error sentinel cannot become an
empty-root receipt. Original-media dynamic-light evidence is still needed for
every supported DM2 platform; the existing FM Towns-only runtime receipt does
not close DOS, Amiga, or Macintosh behavior.

2026-10-31 skproject `DM2_ADD_BACKGROUND_LIGHT_FROM_TILE` DBE/DBF terms:
The bounded class-5 mode-7 prepass now walks authenticated live DBE/DBF record
tails with source byte order and a 256-link limit. DBE selector `FF80` and DBF
selectors `2`/`30` feed `v1e0978` using `table1d673d` and the source minimum of
two, separately from creature F8. Focused term/accumulator checks, the DOS
real-DUNGEON descriptor receipt, and the FM Towns M11 real-media gameplay test
pass. The Towns test exercises its established map-3/map-38 lane but does not
prove a retail nonzero DBE/DBF encounter. Other record-derived branches and
dynamic-light starts on DOS, Amiga and Macintosh remain open.

2026-10-30 Amiga HUD movement arrows: the authentic no-game Amiga runtime
trace showed the source HUD plan had only the squad panel and party portraits;
all six movement arrows were absent. SKProject
`SKWINSPX/src/v4/skguidrw.cpp::DRAW_ARROW_PANEL` selects
`INTERFACE_GENERAL/3` fields 2, 4, 6, 8, 10 and 12 and blits them through
`RECT_040..RECT_045`. The Amiga HUD plan now binds those six images from the
original Amiga `GRAPHICS.DAT`, keeps the existing `GRAPHICSSET/<style>/0xF5`
squad panel at `RECT_47`, and omits the unsupported generic PC top/action/gold
strips. The Amiga native CLI capture check now verifies all six authentic
arrow destinations. The remaining top character/status layout and right-side
panel content still need source-backed comparison with Amiga gameplay captures;
the SDL-dummy capture is not proof of native-display pixel parity.

2026-11-02 Amiga movement-arrow input: SKProject `DRAW_ARROW_PANEL` draws the
six controls into `RECT_040..RECT_045`; M11 now resolves those same native
rectangles before the Amiga viewport owner and dispatches each click through
the ordinary movement input pipeline. The Amiga real-media CLI test clicks
the forward arrow and verifies the party moves from `(1,8)` to `(1,7)` without
changing facing. This closes only the six movement-arrow pointer route; Amiga
formation pickup/drop and the remaining status/right-panel interactions are
still open.

2026-10-30 authentic DOS SKSAVE0 HUD trace: extended the `--debug` frame
receipt with per-slot party data, occupied/portrait-bound masks, champion
identity, HP, and source HeroType. Running the original DOS English archive
with its bundled `data/sksave0.dat` reaches map 11 with four record slots,
but only slots 0, 2, and 3 occupied (`occupied-mask=d`); slot 1 is empty, so
the three rendered portrait commands do not by themselves prove a missing
fourth champion. The two occupied slots carry source HeroTypes 48 and 32, and
their GDAT lookups fall back to the generic `(0x15, 0xfe, 0xfe)` image instead
of finding matching `CHAMPIONS` images. SKProject `skhero.h` defines
`herotype` at byte `0x101`, and `skguidrw.cpp::DM2_UPDATE_RIGHT_PANEL`
passes `party.hero[i].herotype` directly to the GDAT lookup. Confirm those
bytes and image owners against the original executable before changing the
mapping; the current evidence is limited to the authentic DOS save and
SDL-dummy runtime. Reproduce on fresh Amiga, FM Towns, and Macintosh parties
with their own original media because the DOS save cannot establish those
platforms' HUD behavior. Full PC/Towns viewport and HUD parity remains open.

2026-10-30 Amiga v5 palette and squad-panel correction: authenticated Amiga
`GRAPHICS.DAT` images now use physical 16-color indices instead of reading
the final compressed-image bytes as a second palette map. The runtime replaces
the generic stretched portrait-panel guess with the current map style's
`GRAPHICSSET/<style>/0xF5` image at authenticated `RECT_47`, matching
SKProject's squad-panel source route. The real-media Amiga test verifies the
43x43 IMG3 source, four-bit pixels, physical palette and RECT_47 coordinates.
The no-game M12 menu test also requires the F5 plan at RECT_47 and a complete
consumed HUD plan; it passed against the original Amiga archive.
The Amiga native CLI test passed and its 320x200 presented capture no longer
shows the oversized starburst. DOS and FM Towns native CLI tests also passed
against their authentic archives; the Macintosh extracted-media native CLI
test passed against the original extracted files. The separate Macintosh ZIP
test was skipped because its expected ZIP path is unavailable. These are
startup/runtime smoke checks, not proof of full cross-platform pixel parity
or native-display behavior. The focused
`m12_main_menu_dm2_amiga_runtime_real_media` test also passed after the panel
binding change.

2026-10-30 DM2 runtime render diagnostics and cross-platform HUD gap: added
`--debug`-only `dm2-render-debug` and per-command `dm2-render-hud` output at
the M11 frame handoff. It reports
the selected platform, pose, render acceptance, source-asset/fallback state,
blocked-material count, palette and scene identities, HUD plan identity and
consumption, portrait counts, and HUD frame hash. It emits only when the
reported frame state changes. The product target builds successfully. Using
installed original media, direct runtime probes accepted real frames with no
core fallbacks on DOS, FM Towns, Amiga, and Macintosh; Towns and Amiga probes
also remained silent for this trace when run without `--debug`. The authentic
DOS `sksave0.dat` and the other three installed DOS save slots report four
champions while the DOS renderer's portrait counter reports three. Determine
whether the remaining slot is dead or mirror-hidden before classifying this
as an omission. Towns reports a five-command native HUD plan; its command
builder includes `FMTOWNS_STATUS_PANE`, so the generic composition receipt's
zero `hud_top_bar_command_consumed` and `hud_status_panel_command_consumed`
fields do not mean that Towns top panes were skipped. The `asset-events`
counter is platform-specific: Towns increments it for spell/status icons,
figures, auras, and portrait-like elements, so it must not be interpreted as
a portrait count. Likewise, `audit-core-pixels` and the interface-asset audit
describe decoded source assets, not pixels actually drawn in that frame.
Macintosh completed its authentic 210-frame title movie, entered runtime,
and moved twice. On the authentic PC start pose `(1,8,north)`, the 8-command
plan resolves to six movement arrows, one champion portrait, and one status
pane; its debug receipt reports no generic top/status commands. The authentic
Towns start pose uses a separate 5-command squad plan and also reports no
generic top/status commands. Both presented captures have large dark HUD
regions, so plan completion is not sufficient evidence that the HUD matches
the source. Compare these same poses with original-game captures before
changing composition. Full viewport/HUD parity remains open. Current source
reference: SKProject
`SKWINSPX/src/v4/skguidrw.cpp::DRAW_SQUAD_POS_INTERFACE` and
`SKWINSPX/src/v5/skguidrw.cpp::DM2_UPDATE_RIGHT_PANEL`.

2026-10-30 static startup-menu timing regression: re-enabled
`dm2_v1_startup_static_menu_timing` by linking the focused test against the
existing `firestaff_dm2` library. The receipt is checked at source ticks 0,
1, and 13: the menu phase remains active while title-film frame and timing
fields stay zero, matching SkProject's static `SHOW_MENU_SCREEN` wait. This
is a source-state regression, not a native-presentation timing measurement.

2026-10-29 Macintosh French-labelled media identity correction: I extracted
the supplied English and French-named `.sit` archives into ignored
`build/test-scratch/` and compared all 11 relative entries. Every data fork
matched, and all FinderInfo and ResourceFork extended-attribute hashes matched
as well. In particular both archives contain the same `Graphics.dat`
(`5cab25f6b975957eae4a203174e7f2a6`), `Dungeon.dat`
(`719ae78bc124027806c65491a256827d`), `md.dat`
(`a1692c182344952b6bffcb82e2e2f06e`) and `qstrat.dat`
(`535bcbd371347cbcadf61e35d51c1d46`). The current real-media test reaches a
Macintosh English runtime from the French-named archive; it is not evidence of
a French game build or French text. Keep Macintosh French unadvertised until
distinct original media and source-owned French behavior are verified. The
`dm2_v1_mac_fr_named_sit_identity_real_media` test name and output now state
this boundary explicitly.

2026-10-28: Added a shared real-media startup-debug localization regression
for DM2 FM Towns. Explicit Swedish and the saved Swedish language profile
both pass, including localized scan task labels, selection of the authentic
Japanese edition, and the boot-probe boundary. This covers startup
localization only, not full DM2/platform parity.

2026-10-29 selected-archive return-to-menu regression: the authentic DOS
English archive passed direct-file CLI selection through M12, first runtime,
and return to the launcher after the harness was generalized for DM1/CSB.
The return scan found the surrounding collection and reported DM1, CSB, and
DM2 as available. This verifies the bounded DOS route only, not full DM2
platform parity.

2026-10-28 FM Towns `--debug` source-frame trace: the combined startup
diagnostics CTest failed on the M4 because the main loop logged only after a
batch of overdue Timer-A ticks, hiding intermediate TWANIM source-frame states
from the trace. The animation still completed its 225-frame source sequence
at 26,211 ms with no rejected records. `main_loop_m11.c` now records each DM2
FM Towns source state as each timer tick is consumed; this is diagnostic only
and does not change the source clock or rendered-frame cadence. The focused
`dm2_v1_fmtowns_debug_source_frame_trace_real_media` CTest passes against the
installed original Japanese FM Towns ZIP and records all 224 displayable
frame indices in the source trace plus completion. During scheduler catch-up,
intermediate frames can still be skipped by presentation. This trace proves
source progression, not that every frame reached the native display.

2026-10-28 Macintosh English media availability correction: the authentic
StuffIt source archive is present at
`~/.firestaff/data/dm2/Dungeon Master II for Macintosh English.sit` (SHA-256
`bcb4153bfad6c72a78f5b1c9c191b9aa3fcff552dfea215fb922514a15fae9d3`). Its
original extracted application files are also present under
`~/.firestaff/data/dm2/mac-en/Dungeon Master II/DMFiles/`; `Graphics.dat`
matches the catalogued retail MD5 `5cab25f6b975957eae4a203174e7f2a6` and
`Dungeon.dat` is present. The 2026-10-27 statement below that the Macintosh
English archive was absent is stale. The new
`dm2_v1_mac_extracted_native_cli_boot` CTest consumes the extracted original
files directly: authentic direct CLI and M12 routes reached first runtime
with the Macintosh Graphics.dat identity, and the test verified that the
original Graphics, Dungeon and Title files were unchanged. The `.sit` container
itself is not unpacked by the ZIP-only `dm2_v1_mac_native_cli_boot` case; do not
repackage game data to satisfy that harness.

2026-10-28 French DOS startup gap rechecked against the installed original
archive `~/.firestaff/data/dm2/Dungeon-Master-II-Skullkeep_DOS_FR.zip`
(SHA-256 `265ea1564334735212d1460b277aece0ce719a5875222ab6a8bd7b3e37981923`).
The existing `test_dm2_v1_dos_fr_native_cli_boot.sh` passed when run with that
archive path instead of the stale CMake cache override pointing into Downloads.
It verifies the M12 New Game route, source runtime boundary, complete HUD with
original assets and no fallback draws, then direct CLI startup and movement.
This closes the previously noted DOS French startup-test gap for the installed
archive and these routes; it does not establish physical display/input parity
or complete DM2 platform parity.

2026-10-27 authentic Amiga no-game launcher runtime: `main` at
`7333c882` selected the original
`Dungeon-Master-II-Skullkeep_Amiga_EN.zip` from the no-game M12 menu. The route
selected DM2 → Amiga → `amiga-en`, completed the original title/New Game input,
and reached level 0 at `(1,8)` with one original champion. The runtime receipt
reported Amiga platform 6, accepted real assets, no core fallbacks, and zero
fallback draws; the source archive hash was unchanged. The opt-in
`FIRESTAFF_MAIN_MENU_GAME=dm2-amiga` case and the focused
`m12_main_menu_dm2_amiga_runtime_real_media` CTest now cover this
menu-to-runtime route. This proves the tested startup path, not full Amiga
campaign, physical input, audio, or visual parity.

2026-10-27 authentic Amiga CLI and pointer-menu retest: `main` at `7333c882`
was built on TRV2 and `dm2_v1_amiga_native_cli_boot` passed against the
original Amiga ZIP (141.53 seconds). It covers the game → platform → Original
pointer route, the Amiga title/New Game path, the first runtime viewport and
HUD regions, and direct `--game dm2 --platform amiga` boot-probe input cases.
The ZIP SHA-256 remained unchanged. The test initially failed because its
pointer-only menu run allowed just 3 seconds; a 30-second process budget passes
with the authentic archive. SDL dummy verifies these bounded source paths and
receipts, not physical pointer behavior or full campaign parity.

2026-10-28 indoor live-missile compositor status: the production indoor pass
now builds a source-order draw-call schedule from the authenticated live DB14
G1 chains. It emits each missile at its current display slot and emits the
preceding seven-slot replay only after that creature's verified material blit
succeeds. The replay window follows the cell's SKProject display-order table,
and the missile position mask is derived from the captured DB14 5x5 positions.
The schedule is retained as diagnostic/execution metadata; it does not yet
consume missile pixels. The focused source-order test covers current draws,
ascending replay order, the seven-slot window, and the no-creature-success
case. The authentic HME-242 FM Towns real-media test now requires the live
Fireball to produce a current-slot draw call. The `--debug` runtime probe also
reports schedule validity, partial status and source draw-call count. Keep
pixel parity open until the special TEMP_PICST and ordinary flying-item
material routes are consumed with their verified source transforms and checked
against original DM2 media. The
separate legacy projectile drain cache remains unpopulated.

2026-12-20 DOS live Fireball render probe: the existing original SKSAVE1
map-2 `(15,8,north)` fixture casts an authenticated DB14 Fireball and later
proves its hit reduces creature HP from 30 to 26. A temporary pre/post-cast
`dm2_v1_boot_runtime_render_frame` probe accepted both frames but reported no
projectile render receipt or asset blit immediately after casting. The probe
was removed after the observation; the committed combat test is unchanged.
`g_dm2_projectile_drain_count` is only reset and read in the current runtime,
so the legacy viewport projectile plan cannot supply these live DB14 pixels.
Consume the authenticated live-missile source draw plan through the source
`TEMP_PICST` or `DRAW_ITEM` transform, then extend the fixture to verify
post-cast viewport pixels and source order. The existing hit test alone proves
gameplay state, not projectile rendering.

2026-12-20 DOS live missile viewport-plan follow-up (superseded fixture): the
strengthened SKSAVE1 Fireball fixture used an incorrectly decoded save. Its
apparent center-tile DB14 and two neighboring
DB4 roots in that loaded map had `0xffff` next links. The strict batched G1
snapshot rejects those cells and previously discarded the entire viewport
missile plan. The viewport now snapshots each source-visible cell separately,
keeps valid events, and marks the plan partial when a cell is rejected; the
lower-level graph validator remains atomic. The retired DOS fixture cannot
prove that a correctly decoded Fireball reaches source pass 20. The FMTowns
current-slot and lower-level invalid-graph tests pass.
This is scheduling evidence only: the source `TEMP_PICST` image choice and
transform are still needed before the missile becomes visible.

2026-10-28 live DB14 source selector binding: each indoor missile event now
retains the selector resolved from its active record pool and linked object.
Events without a valid selector identity are omitted and mark the plan partial;
they no longer appear as executable source draw calls. The source-ordered draw
planner rejects events whose selector identity does not match the live DB14.
The HME-242 FM Towns Fireball test requires the plan to carry the same original
`CREATURES/0x0d/<effect>` selector that the active runtime resolves. The focused
draw-order test covers rejection of an unresolved selector. This closes the
source identity join only: it does not decode/draw missile pixels or verify the
two `TEMP_PICST`/`DRAW_ITEM` bitmap transforms.

2026-10-28 extracted DM2 Macintosh English startup: direct CLI and the M12
start-menu route both passed against the installed original `DMFiles` files.
The test completed the authentic `Title.MooV`, New Game and mirror selection,
then moved the party twice. Both routes retained the Macintosh English
`Graphics.dat` identity, loaded the first level and accepted a real-asset
runtime frame with no core fallbacks. The focused regression also checks
1920x1080 menu drawable geometry and hashes the original Graphics, Dungeon,
and Title files before and after. SDL dummy does not verify native display,
audio or physical input parity. The zip/SIT archive-only test still does not
cover this extracted-only installation layout.

2026-10-27 authentic cross-platform CLI startup matrix: direct startup passed
for the original DOS English archive, the French-named Macintosh SIT, and the
FM Towns Japanese archive. The separate authentic-media main-menu selection
test also passed for DM2 PC and FM Towns Japanese. DOS French direct CLI remains
open because its expected original archive was not staged for that matrix. The
Macintosh English direct CLI and M12 routes are separately covered against the
extracted original files; Amiga English passes its own authentic CLI and
no-game M12 regressions against the original archive. The 2026-10-29 identity
comparison established that the French-named SIT's application, forks, and
DMFiles match the English SIT; this test therefore proves English startup only.
SDL dummy verifies the exercised source startup and handoff paths, not native
display or physical input parity.

2026-10-25 selected DM2 PC loose-language owner: the authentic DOS English
and French archives share a dungeon payload but have different GRAPHICS.DAT
hashes. A reproduced no-game M12 selection handed off `pc-fr` while the M11
boot scanner selected the earlier PC English graphics file from the same
directory. The launcher now passes the chosen hash-verified loose graphics
file directly to the DM2 owner scan; selected ZIP launches keep their archive
owner. The extended `dm2_v1_loose_owner_real_media` test extracts both
originals only into external scratch, chooses French from the main menu, and
requires the first loaded runtime to report French hash
`b4d733576ea60c41737f79f212faf528`. The complete four-platform loose-owner
matrix and this regression passed. SDL dummy verifies selected-media ownership
and first-level startup, not native display, physical input, or audio output.

2026-10-25 explicit original-ZIP ownership retest: the authentic-media
`test_dm2_v1_explicit_zip_ownership.sh` matrix passed for DOS, Macintosh,
FM Towns, and Amiga. Each platform retained the exact selected source through
direct CLI runtime, scoped M12 launch, and unscoped M12 launch, both under its
original filename and a renamed symlink. Runtime probes required the expected
edition hash and zero fallback draws. An unrelated DM1 PC archive and the
removed PC-9821 DM2 archive were rejected while an authentic FM Towns DM2
archive was present beside them. Original DM2 archives remained unchanged.
This verifies the tested archive-selection paths with SDL dummy drivers; it
does not prove native display, audio, or physical input parity.

2026-10-23 indoor viewport draw interleaving: implemented from SKProject
`SKWINSPX/src/v5/skguivwp.cpp::DM2_DRAW_DUNGEON_TILES` walks the 20 entries
of `table1d7029`, issuing static-object or creature draws before advancing to
the next cell (source lines 6956-6960, 7088-7094, 7124-7169). Within a cell,
`DM2_DRAW_STATIC_OBJECT` walks the source display-order slots: it draws the
put-down item first, the creature occupying that slot next, then flying items
(lines 4358-4366, 4385-4415, 4418-4443). Firestaff's indoor path in
`src/dm2/dm2_v1_viewport_renderer.c` calls `dm2_v1_render_items` for the whole
viewport before `dm2_v1_render_creatures` (around lines 10399-10409). The
indoor path now builds both plans once and runs one painter-order scheduler.
Admitted items derive their source slot from the static-object plan even when
Rect14 owns final placement; proven events sort by source pass, display slot,
item draw slot/record ordinal, and item-before-creature at a shared slot.
Unknown rows remain stable in their item or creature fallback lane. The
receipt marks the ordering partial whenever such rows exist, and leaves their
pass/display keys unset. Creature material receipts are reset once before the
combined walk and accumulate across all interleaved creature rows.

`dm2_v1_creature_occupancy_flying_item` covers mixed order, shared-slot
precedence, Rect14-bound item key derivation, unknown fallback stability and
retained item/creature material receipts. `dm2_v1_draw_item_source_placement`
continues to cover the existing source placement contract. These focused unit
tests do not verify native display pixels or prove ordering for rows lacking
source keys; the runtime receipt reports that limitation explicitly.

Remaining parity work: authentic DOS/FM Towns runtime gates should assert the
combined order and retained receipts before claiming runtime parity. Rows
without source keys retain their fallback lanes and are reported as partial.
Reference:
[SKProject `skguivwp.cpp`](https://github.com/gbsphenx/skproject/blob/2c59a2c5a7978923ff5c822c15c3479e4d448493/SKWINSPX/src/v5/skguivwp.cpp).

2026-10-23 flying-item painter order remains open (updated 2026-12-20): SKProject's
`DM2_DRAW_STATIC_OBJECT` draws flying items at their source 5x5 display-order
slot (including the creature-associated queue immediately after a creature
draws). Firestaff now renders authenticated current-slot live DB14 PICST
missiles in the indoor tile/slot walk. Its legacy projectile plan still draws
after the complete indoor item/creature walk. The projectile slot snapshot retains `mapX`,
`mapY`, and `cell`. Firestaff now carries those values through
`DM2_V1_DrainedProjectile`, the runtime viewport handoff, and the projectile
render plan. DB14's draw slot is derived independently: SKProject
`DM2_QUERY_OBJECT_5x5_POS` reads `table1d268e` using the missile `ObjectID`
direction, then rotates that position into view space. Firestaff's projectile
render plan now carries the source map index and derives a candidate
`table1d7029` cell/pass plus 5x5 position/display index. It excludes projectiles
whose source map index differs from the rendered dungeon level. The candidate
is not source-order proof: Firestaff currently supplies F0810's movement
direction, and its equivalence to DB14 `ObjectID.Dir()` has not been established.
F0810's `cell` remains separate movement-state evidence and is not used as the
5x5 draw slot. The authenticated live current-slot rows are merged into the
indoor painter walk, but `DM2_DRAW_STATIC_OBJECT` may redraw missiles from
its seven-slot lookback after a creature is drawn; those replay pixels and
the legacy projectile route remain partial. `dm2_v1_projectile_step_pc34_compat` verifies the drain
retains source map/cell fields, and
`dm2_v1_item_projectile_rect14_render_plan` verifies map admission and the
derived candidate draw key while asserting that source-order validity remains
false until the direction provenance is proven.

The player Fireball combat route is already connected to the production
runtime: the authentic DM2 Macintosh M11 test creates a live DB14, advances
the source 0x1e timer into a real HoC creature, checks applied HP damage, and
then observes the queued wound. The FM Towns original-media test also checks
the source Fireball cast, active DB14/timer ownership, G1 chain reachability,
and admission into the center-cell compositor plan. These checks do not prove
projectile pixel presentation. A separate local DOS SKSAVE1 probe strengthened
only hero 3's spell skill and mana in memory, then cast YA-FUL-IR toward DB4
`0x1091` at map25 `(3,3)`. The cast created a type-`0x1e` DB14 timer at
`(3,4,dir0)`, but the timer disappeared after two runtime ticks without a
creature-impact receipt. Its authentic AI flags `0x0240` include
`ABSORBS_MISSILE`; it is unsuitable for a Fireball damage fixture. A separate
original DB4 `0x1012` takes the hit and queues damage in CAII, but its AI row
has armor `0xff`, so the source think path does not wound it. The later
SKSAVE1 DB4 `0x1106` claim used an incorrectly decoded save and is invalid.
The revised original-media SKSAVE3.bak fixture proves DOS cast-to-impact-to-HP
against DB4 `0x1003` with a strengthened caster. An unmodified retail DOS
successful cast,
other creatures, and edition parity remain open. The distinct legacy
draw-cache handoff is
still unconnected: production leaves `g_dm2_projectile_drain_count` at zero
and does not call `dm2_v1_projectile_step_and_drain` or
`dm2_v1_projectile_drain_to_m11`. Candidate draw rows therefore do not reach
the renderer through that cache. Creature-authored missile dispatch remains
fail-closed until the source CCM/DB14/timer owner is fully connected. The live
selector boundary is now separate from the immutable
dungeon-only helper: it resolves the DB14 bytes from the active runtime record
pools, resolves linked records from those pools first, and falls back to the
immutable dungeon owner only for DB15 handles absent from the active pools.
SKProject's `DM2_QUERY_CLS2_FROM_RECORD` sentinel for `ObjectID >= 0xff80` is
decoded as `low_byte - 0x80` before record lookup, so virtual spell effects do
not get mistaken for DB15 addresses. A focused selector test covers Fireball's
source effect 0, and the HME-242 real-media test casts the original Fireball
recipe through runtime creation and verifies that its live DB14 resolves to the
original GDAT class, effect and image-selector branch. The source Fireball
tests prove combat damage, but this plan check alone proves record-to-image
selection; it does not prove pixel drawing, timer-directed animation, or
painter order.
The viewport now converts authenticated visible DB14 snapshots into a
source-order draw-call schedule. It validates source cell/pass/display keys,
records the current-slot call, and records the prior seven-slot calls only
after a creature's verified material blit succeeds. The HME-242 original-media
test checks that its live Fireball reaches a current-slot call. The current
TEMP_PICST path now draws authenticated pixels at the source slot; the
creature-triggered lookback and ordinary item material paths still need
verified destination transforms. The separate legacy projectile draw-cache
count remains unpopulated.

2026-10-26 SKProject source trace tightened the compositor contract. In
`DM2_DRAW_STATIC_OBJECT`, `table1d6afe[cell]` selects one of three 25-slot
orders: positive uses `table1d6da1`, zero uses `table1d6dba`, and negative uses
`table1d6d88`; cell 0 visits only 15 slots. At each enabled slot the source
draws the floor item, then the eligible creature. Only if that creature draw
succeeds, it replays missile-mask hits from the preceding at most seven slots
in ascending slot order, and then draws a missile at the current slot. These
replays are part of each cell's source pass, not a global projectile overlay.
`DM2_DRAW_FLYING_ITEM` selects a chain member only when
`QUERY_OBJECT_5x5_POS(ObjectID, view_direction)` equals that slot. Its special
DB14 class1 `0x0d` path reads the linked timer phase and uses a GDAT `0x0b`
selector plus TEMP_PICST; ordinary DB14 items take a separate item draw path.
Firestaff's live snapshot captures the DB14 ObjectID, chain ordinal, 5x5
position, timer index and energy. The viewport now turns those snapshots into a
source-order current/replay draw-call schedule using the authenticated ObjectID
direction and cell display table. Do not infer source ordering from F0810's
movement direction or claim timer-driven pixel parity from selector evidence.

2026-10-26 runtime prerequisites: `dm2_v1_viewport_static_object_cell_for_map`
now inverts the complete SKProject `table1d6ad0` forward/lateral table for all
20 `table1d7029` draw cells, including the previously omitted ±2 lanes and
party-row side cells. Object draw plans still apply their own source cell
eligibility. `dm2_v1_runtime_live_missile_timer_receipt` now resolves a live
DB14's timer through both its source timerarray index and owning DB14 handle,
then exposes the active `wvalueB` as `action_word`; this avoids reading the
immutable save timer table after runtime changes and avoids conflating timers
that share a source index. Unit tests cover the rotated cell/pass mapping, and
the authentic HME-242 Fireball runtime test verifies the live DB14-to-timer
join. These bridges now feed the source-order draw-call schedule, but do not yet
feed projectile bitmap pixels.

Next implementation gate: bind the scheduled DB14 calls to the two source
render routes and verify their destination transforms against captured source
phase frames and original DM2 media. The current/replay schedule is still
metadata and does not replace the unpopulated legacy draw-cache path or produce
projectile pixels.

References: `include/dm2_v1_projectile_pc34_compat.h`,
`src/dm2/dm2_v1_projectile_pc34_compat.c`,
`src/dm2/dm2_v1_runtime.c::dm2_v1_runtime_live_missile_selector_receipt`,
`src/dm2/dm2_v1_runtime.c::dm2_runtime_populate_projectiles`, and SKProject
`SKWINSPX/src/v5/skgdtqdb.cpp::DM2_QUERY_OBJECT_5x5_POS`,
`SKWINSPX/src/v5/dm2data.cpp::table1d268e`,
`SKWINSPX/src/v5/skguivwp.cpp::DM2_DRAW_STATIC_OBJECT`.

2026-10-21 loose Macintosh QuickTime startup: authenticated loose English Mac
DAT pairs now probe their sibling `Title.MooV` and retain its original data
fork plus the `moov` Resource Manager resource. The resource fork is read from
the host xattr or an AppleDouble `._Title.MooV` sidecar; the original movie
files are never rewritten. The extracted authentic SIT install reached
`movieComplete=1`, `movieRejected=0`, then the first DM2 runtime frame through
the native-fork path. A second full startup passed using an AppleDouble
sidecar built around the same original resource-fork bytes. The focused
`dm2_v1_mac_loose_title_movie_real` gate passed with both real-media layouts.
This covers the English Macintosh retail loose-install startup movie; it does
not establish native display/audio parity or Japanese Macintosh support.

2026-10-21 current-source real-media launcher/rescan integration:
`return_to_menu_rescans_dm1_csb_dm2_real_media` passed its full `returns`
matrix on the current source, including DM2 DOS, Macintosh, Amiga and FM Towns
routes. Menu-launched sessions returned to the launcher and rescanned
authentic DM1/CSB/DM2 availability; direct `--game dm2` exit behavior was also
verified. This run completed in 1435.20 seconds with no test failures. SDL
dummy-driver output verifies tested launch/input transitions, not native
display, audio or physical input parity.

2026-10-19 current-source original-media DM2 DOS startup retest:
`dm2_v1_dos_native_cli_boot` passed in 113.92 seconds with the installed
authentic DOS ZIP. Both explicit PC selection and AUTO from an isolated
per-user data root passed through the M12 title/New Game route. SDL dummy
output does not verify native display, audible output or physical input.

2026-10-19 current-source original-media DM2 FM Towns startup retest:
`dm2_v1_fmtowns_native_cli_boot` passed in 375.56 seconds with the installed
authentic FM Towns archive. It verified bare `--game dm2` selection from the
default data root, the natural source title sequence, the M12 New Game route
and first champion runtime handoff. The SDL dummy run verifies the tested
CLI/menu transitions, not native display or physical input behavior.

2026-10-19 FM Towns intro timing investigation: the authentic HME-242 SWOOSH
and TITLE streams contain 228 and 1,344 Timer-A ticks respectively. At the
source Timer-A period of 16,632 microseconds, the combined original animation
is about 26.14 seconds. The current-source debug trace reached the last TITLE
frame at 26.2 seconds and the first runtime handoff at 29.9 seconds. This
matches the media timing and the SKProject `DM2_SHOW_MENU_SCREEN` event loop;
`SKWINSPX/src/v5/startend.cpp` also waits one second after leaving that menu
before `DM2_GAME_LOAD`. The reported roughly 30-second startup therefore is
not, by itself, evidence that Firestaff is slowing the original animation.
Do not accelerate or bypass it without contrary original-executable evidence.
The reported native M5 hang/display/input behavior remains open; SDL dummy
verification does not reproduce it. Source reference:
[SKProject startend.cpp](https://github.com/gbsphenx/skproject/blob/2c59a2c5a7978923ff5c822c15c3479e4d448493/SKWINSPX/src/v5/startend.cpp#L249-L347).

2026-10-18 v3.0.386 original-media CLI/menu retest: `test_dm2_v1_fmtowns_native_cli_boot.sh` passed the reported bare `--game dm2` AUTO route with authentic DOS, Amiga, Macintosh and FM Towns media installed. FM Towns reached the New Game menu within 40 seconds; the presented 320x200 menu RGB matched the independently decoded original `TITLE/0/4` digest `367b54aa92b46d6e`; the normal M12 loop then reached the first champion with original assets and no core fallbacks. `test_return_to_menu_rescans_dm1_csb_dm2_real_media.sh returns` also passed DM2 DOS, Macintosh, Amiga and FM Towns direct-start/return coverage. SDL dummy output does not establish physical MacBook Pro M5 HiDPI presentation or input behavior; the reported native-display failure remains open.

2026-10-26 FM Towns champion portrait binding: the live Towns HUD now reads
`HeroType` from the authenticated source `c_party` champion selected by
`DM2_SELECT_CHAMPION`. The prior path admitted portraits only from byte 257
of the DOS `c_hero` record, so the Towns HUD could omit its source portraits.
The source hero-state receipt exposes `HeroType` for regression diagnostics.
`dm2_fmtowns_m11_gameplay_real_media` passes through New Game, movement,
inventory, and active-champion rendering with at least one original portrait
and zero fallback portraits. This corrects portrait admission only; the
reported full Towns HUD and dungeon viewport still require a same-state
comparison against SKProject/original emulator output.

2026-10-21 original-media CLI/menu regression matrix:
`dm2_v1_dos_native_cli_boot`, `dm2_v1_mac_native_cli_boot`,
`dm2_v1_amiga_native_cli_boot`, and `dm2_v1_fmtowns_native_cli_boot` passed
4/4 from the current source build. The tests exercised the installed
authentic DOS, Macintosh, Amiga, and FM Towns startup routes, including the
long FM Towns title and New Game path through the first champion. SDL dummy
does not establish native display, audio output, or physical input parity.

2026-10-21 French-labelled original-media startup follow-up:
`dm2_v1_dos_fr_native_cli_boot` passed from the authentic DOS French archive.
The Macintosh CLI test passed after extracting the French-named
`Dungeon-Master-II-Skullkeep_Mac_FR.sit` into ignored task scratch and pointing
it at those original files; the route reached the first runtime frame with
real assets and no core fallbacks, and the test verified the extracted files
remained byte-identical. The later English-vs-French-named SIT comparison
showed that all extracted files and relevant Macintosh resource forks match;
the runtime identity is Macintosh English. SDL dummy does not verify native
Macintosh display, sound output or physical input. This is not French-edition
startup evidence.

2026-10-26 Macintosh French-labelled archive identity audit: an initial
four-file check showed that the SIT carries the English Macintosh graphics,
dungeon, music-map, and qstrat hashes, but did not compare the complete SIT
contents against the English archive. The 2026-10-29 comparison found all 11
extracted entries, their data forks, and their FinderInfo/ResourceFork hashes
identical. The startup test reports Macintosh English and proves only the
English runtime. Keep Macintosh French preservation-only until distinct
original media and French-owned runtime behavior are verified; do not add a
version row keyed only by the shared graphics hash.

2026-10-21 no-game main-menu selection:
`test_m12_main_menu_game_selection_real_media` passed both keyboard and mouse
selection of DM2 from the no-game launcher, beginning with
`startup game=none mode=menu` and handing off to the authentic FM Towns
Japanese edition. The current-source `test_m12_main_menu_runtime_real_media`
rerun also reached its authentic first party from that no-game menu, and
`dm2_v1_fmtowns_native_cli_boot` passed the bare `--game dm2` default route,
including a mixed original-media collection and a saved PC preference. The
isolated data root exposed only DM1, CSB and DM2 originals; the menu tests
verified the selected DM2 archive remained unchanged. SDL dummy output does
not prove native display, physical input, or audio parity.

2026-10-20 explicit ZIP probe sharing: the Macintosh HFS reader and FM Towns
disc reader now consume the same CUE-selected BIN buffer when M12 probes one
archive for both platform families. The CUE remains the authority for the
image member and track starts; platform selection still requires the existing
authentic DAT hash pair and Towns startup receipts. This removes duplicate
inflation of a candidate image without changing its identity gate. The
installed original-media DM2 Macintosh, FM Towns and renamed-ZIP directory
tests passed. One warm full scan measured 10.206 s after the change; its
12.788 s pre-change measurement was a single run, so a stable timing gain is
not established. Broader cold-scan and native-platform verification remain
open.

2026-10-20 M12 Macintosh retail launch and scan reuse: the full authentic
collection scan now reuses the DM2 Macintosh HFS profile already authenticated
by the general ZIP pass instead of reopening the same 561 MiB retail archive
for a second admission pass. The M4 full-scan phase measured 14,596 ms after
the change versus 16,088 ms immediately before it. The authentic
`dm2_v1_mac_native_cli_boot` script passed against the original Mac ZIP through
the M12 platform selection, Title.MooV, mirror selection, first runtime frame,
two source-owned moves, AUTO selection and Back/exit path; the source archive
hash was unchanged. Tests used SDL dummy video/audio, so native Mac display,
physical input/audio and visual parity remain unverified.

Japanese Macintosh launch support remains open. The authentic multi-track ZIP
has a catalogued Japanese `GRAPHICS.DAT` and a readable 37,957-byte dungeon,
but its HFS catalogue has no application forks, `md.dat` music map, or Mac
sound resources. `--game dm2 --platform mac` rejects this isolated archive.
The English Mac runtime cannot be selected from the Japanese graphics hash;
establish the Japanese startup/application and audio ownership from source and
original media before admitting it as playable.

2026-10-20 startup using the French-named Macintosh SIT (later identified as
English-identical media): the supplied original
`Dungeon-Master-II-Skullkeep_Mac_FR.sit`, extracted with `unar` outside the
repository, contains the retail `DMFiles` directory and original Macintosh
resource forks. `test_dm2_v1_mac_fr_named_sit_identity.sh` checks this
installation through `--game dm2 --platform mac`: M12 reaches the first
champion with original Macintosh graphics/dungeon, reports real assets with no
core fallbacks, and exits on Back. A later comparison of the English and
French-named SITs found their complete extracted application, resource forks
and DMFiles identical, so this is English Macintosh startup evidence rather
than proof of a French edition. This extracted directory does not bind the HFS
CD `Title.MooV` startup movie; the complete CD-image movie route remains
separately covered by `test_dm2_v1_mac_native_cli_boot.sh`.

2026-10-15 orphan-first loose graphics discovery is verified with two authentic
copies on DOS, Macintosh, FM Towns and Amiga. Selected orphan rejection also
passes with the untouched canonical original ZIP beside the selected graphics. More than 256 matching graphics
paths per root/identity are explicitly reported as incomplete and publish no
partial candidate selection. Broader filesystem layouts and native
Windows/Linux execution remain unverified. Macintosh demo payloads are
outside this retail loose-pair verification scope. The shared candidate
collector checks bounded depth/count and does not invoke progress callbacks;
callers retain cancellation checks around the scan.

2026-10-15 directory cancellation now polls within enumeration and publishes
progress in 32-entry chunks. The authenticated original DOS scoped/unscoped
regression passes; native Windows cancellation and network-filesystem
responsiveness remain unverified.

2026-10-15 selected-file return: existing and deleted selected ZIP aliases
now rescan their surrounding collection using admitted member provenance.
Both original DOS runtime/return regressions pass. Broader runtime/input
matrices remain open.

2026-10-15 explicit ZIP ownership now uses the original paired identities
for DOS, Macintosh, FM Towns and Amiga rather than preservation filenames.
Directory discovery now checks sorted ZIP candidates in existing roots and
their dm2 children, authenticating all four supported native profiles. The
renamed-directory matrix passes CLI runtime and scoped/unscoped M12 handoffs,
including mixed AUTO selection of FM Towns. Deeper arbitrary subdirectories,
other language editions and native Windows/Linux runtime still need coverage. Unscoped
DM1/CSB ZIP selection requires exact selected-archive provenance. The nested
DM1 Amiga 2.0 SWSH/title/entrance and CSB Towns title handoff pass, but their
larger gameplay/input matrices have not been rerun after this shared change. Native display/audio behavior
and visual parity are not established by the SDL-dummy DM2 ownership matrix.

## Fresh New Game verification (2026-10-15)

Default preparation now runs source cold weather, complete dungeon arrangement
and synchronized raw/pool reload before deriving its receipts. CAII storage
preserves the shared stream. Fresh runtime candidates retain weather/timer/RNG
and global-byte state; source map loading binds the authored weather zone.
Live champion food/water uses two shared draws per newly selected hero, retaining
previous heroes' values. Original DOS EN, FM Towns, Mac and Amiga New Game tests
reach runtime with a bound weather chain. The larger DOS startup/profile gate
passes timer ordering, source preservation and incremental-selection RNG checks.

Remaining verification:

- Compare resulting dungeon, CAII, hero and RNG states with original executable
  traces. Cold initialization is statically proven for active SKULLWIN; Mac and
  Amiga currently have original-media integration tests, not binary RNG proof.
- Extend authentic coverage beyond these four tested edition routes and the
  Mac-host SDL dummy-driver environment. These tests do not prove native
  Windows/Linux presentation or complete gameplay/visual parity.
- Keep checking source phase order during later map/CAII/gameplay work; a green
  startup test does not establish every conditional animation/random consumer.

### Source order and constraints

Reference: SKProject commit 2c59a2c5a7978923ff5c822c15c3479e4d448493.
Active SKULLWIN main.cpp:177 initializes RNG to zero. The first cold direct
New Game (events 215/216) reaches c_savegame.cpp:546 weather without an RNG
consumer. This is scoped static evidence; arbitrary Resume/menu histories and
cross-edition executable behavior remain unproven. SPX sk5start.cpp:177-259
is commented out and is not evidence of active menu order.

The first weather consumes RAND16(500), RANDDIR, RAND16(4), leaving seed
0x11cfaefd, delay 0, wind 3 and cloud timer 6. c_weather.cpp:22-30,557 inserts
timer 0x54 with map/actor/tick zero between draws two and three. The existing
weather_transition helper reports but does not apply timer/global-byte effects.
Day offset is clamp(GDAT(3,0,11,0),0,23)*0x555 (c_savegame.cpp:538-542).
Do not use the simplified independent weather model for this shared stream.

SKWINSPX/v5/skmap.cpp:927-998 validates reciprocal teleporters, updates subtype
0x27 actuators (715-760), and rewires shared successor chains (763-808).
The merge reverses the leading DB0..DB3 prefix, then APPEND_RECORD_TO
(skrecord.cpp:63-81) resets the first appended DB4+ successor to END. Preserve
aliasing, truncation and dynamic-next traversal (1219-1222). The unchanged-graph
RNG census alone cannot establish this mutation order. The candidate implements
DB2/DB3, creature and pit branches (1001-1247); source execution comparison
remains open. Observed original-data arrangement draws: DOS EN 28, Towns 27,
Mac/Amiga 28, each with 33 teleporter merges. Details belong in DONE-dm2.md.

SKULLWIN/startend.cpp:1194-1195 calls LOAD_NEWMAP then RESET_CAII.
c_loadlevel.cpp:1357-1362 conditionally fills current-map CAII;
FILL_ORPHAN_CAII visits maps ascending (c_1c9a.cpp:10005-10019).
Normal creature animation draws RAND conditionally at c_creature.cpp:3354-3359
(high nibble nonzero, low nibble not 0xF), including rejected candidates.
AI-spec bit0-set lookup returns before that site. Allocation counts alone
cannot establish later RNG state.

2026-10-14 pre-fix baseline HUD/viewport retest on the Mac mini M4, commit
`68972ca0`: the five authentic runtime routes (DOS English, DOS French,
Macintosh, Amiga and FM Towns) plus live viewport-plan enumeration passed
6/6 in 795.06 seconds. All routes use original game archives and check a
presented runtime frame and scripted movement. A closer region audit of the
FM Towns capture found 25,746 lit pixels in the dungeon aperture and 2,841 in
the right panel, but zero in both the upper 40-pixel band and lower 24-pixel
band. The existing gate checks only dungeon and right-panel occupancy, so it
passes despite these empty HUD bands. The Amiga frame has visible pixels in
both bands. This exposed a missing source-bound FM Towns top status pane,
addressed by the implementation recorded below. These are SDL dummy-video/
audio captures on one ARM64 Mac host; they do not establish native
Windows/Linux presentation, M5 HiDPI behavior or pixel parity.

2026-10-14 current-source verification on the Mac mini M4: the authentic
FM Towns gameplay-plan test passed, then the complete five-edition CLI matrix
(DOS English, DOS French, Macintosh, Amiga and FM Towns) and the shared live
viewport enumeration test passed 6/6. The full matrix took 798.54 seconds;
the separate FM Towns gameplay-plan test took 3.63 seconds. The new Towns
runtime capture contains 643 lit top-status pixels, 25,746 dungeon pixels
and 2,841 right-panel pixels. The authentic-material plan checks normal,
selected and zero-HP panes. Screenshots use SDL dummy video/audio on one ARM64
Mac host; physical M5 Retina presentation, GPU output and native Windows/Linux
rendering remain unverified. The capture's lower 24-pixel band still has zero
nonblack pixels; whether Towns expects UI content there needs a source-backed
placement audit, so this change does not close all DM2 HUD parity work.

The original FM Towns ZIP was queried through Firestaff's bounded RAW4 reader:
rectangles `0xA1` through `0xA4` place four `77x37` champion panes at source
coordinates `(0,0)`, `(81,0)`, `(162,0)` and `(243,0)` in the 640x400 table.
SKProject `SKULLWIN/c_gui_draw.cpp::DM2_DRAW_PLAYER_3STAT_PANE` selects live
hero-state material from `INTERFACE_GENERAL/2` and draws it at `0xA1 + hero`.
Firestaff's Towns `dm2_v1_render_ui_chrome` branch returned after the right-side
squad panel and skipped these top panes. The HUD plan now binds each occupied
hero's authentic `INTERFACE_GENERAL/2` state image and exact RAW4 destination;
runtime verification requires visible pixels in the top-status region. The
real-media test covers normal, selected and zero-HP pane states. Native runs
are still needed on Windows and Linux to establish their presentation paths.

2026-10-14 fresh HUD and viewport verification on the Mac mini M4 at
`a0af9764`: all seven authentic-media checks passed in 460.78 seconds:
DOS English, DOS French, Macintosh, Amiga and FM Towns runtime routes,
live viewport-plan enumeration, and FM Towns portrait binding. The DOS,
Macintosh, Amiga and FM Towns routes captured presented 320x200 runtime
frames and checked their source-owned HUD and dungeon regions; the routes
also verified first-party state and scripted movement. FM Towns measured
25,746 lit dungeon pixels and 2,841 right-panel pixels. The Macintosh route
also checked its top HUD, `RECT_7` viewport, lower floor band, and scaled
1920x1080 window geometry. DOS French shares the DOS renderer and passed its
authentic startup and movement route. This run used original archives and
SDL dummy video/audio on one ARM64 Mac host. GitHub Actions run
`38543825065` for the same source commit passed its macOS, Ubuntu and Windows
build and portable contracts, but has no original media for the same pixel
checks. Neither run verifies a live physical MacBook Pro M5 Retina display,
GPU output, or native Windows/Linux rendering. The reported M5 display issue
therefore remains open pending a native HiDPI capture and size/pixel evidence.

2026-10-14 post-push HUD and viewport verification on the Mac mini M4,
against `main` after commit `d07e3b3a0`: the five authentic-media CLI routes
(DOS English, DOS French, Macintosh, Amiga and FM Towns),
`dm2_v1_dm2_viewport_m11_live_enumeration` and
`dm2_v1_fmtowns_hud_portraits_real_data` passed 7/7. The long-running routes
checked source-owned HUD/viewport regions and scripted movement. Total CTest
wall time was 351.30 seconds. This uses SDL dummy video/audio on one ARM64 Mac
host and does not verify native Windows/Linux presentation, physical M5 Retina
output, GPU rendering or full pixel parity.

2026-10-14 current-source authentic-media retest on the Mac mini M4:
`dm2_v1_dos_native_cli_boot`, `dm2_v1_dos_fr_native_cli_boot`,
`dm2_v1_mac_native_cli_boot`, `dm2_v1_amiga_native_cli_boot`,
`dm2_v1_fmtowns_native_cli_boot`,
`dm2_v1_dm2_viewport_m11_live_enumeration` and
`dm2_v1_fmtowns_hud_portraits_real_data` passed 7/7 in 796.25 seconds.
The five edition tests reached authentic runtime frames and passed their
startup, HUD/viewport pixel and scripted input checks; the viewport
enumeration and FM Towns portrait-binding checks also passed. Fresh captures
were inspected for FM Towns and Amiga. These tests use SDL dummy video/audio
on one ARM64 Mac host. They verify the DOS English/French, Macintosh, Amiga
and FM Towns data routes, not Windows/Linux native presentation, physical Mac
Retina/HiDPI output, GPU rendering or full pixel parity.

2026-10-14 supported-platform HUD and viewport retest on the Mac mini M4:
`dm2_v1_dos_native_cli_boot`, `dm2_v1_mac_native_cli_boot`,
`dm2_v1_amiga_native_cli_boot`, `dm2_v1_fmtowns_native_cli_boot`,
`dm2_v1_dm2_viewport_m11_live_enumeration` and
`dm2_v1_fmtowns_hud_portraits_real_data` passed 6/6 in 739.32 seconds with
authentic original archives. The four platform boot routes reached runtime
with original assets and passed their source-region HUD/viewport pixel gates;
FM Towns also selected as the default for bare `--game dm2`. PC-9821 was
excluded as unsupported. This verifies the supported DOS, Macintosh, Amiga
and FM Towns game-data routes on one ARM64 Mac host using SDL dummy video and
audio. It does not verify native graphics backends on Windows/Linux, M5
Retina/HiDPI presentation, GPU output or full pixel parity. Existing Actions
jobs build the host app on Ubuntu, macOS and Windows, but do not run these same
authentic-media screen checks on all three host operating systems. Keep the
reported cross-host rendering concerns open until those native captures are
available.

2026-10-14 complete five-edition HUD and viewport retest on the Mac mini M4:
`dm2_v1_dos_native_cli_boot`, `dm2_v1_dos_fr_native_cli_boot`,
`dm2_v1_mac_native_cli_boot`, `dm2_v1_amiga_native_cli_boot` and
`dm2_v1_fmtowns_native_cli_boot` passed 5/5 in 798.13 seconds using the
authenticated original archives. The routes reached a real-asset runtime
frame, checked source-owned HUD and dungeon regions, and exercised their
scripted movement paths. The Amiga capture contained 25,731 non-black pixels
in RECT_7, 8,754 in its lower floor band, 4,897 in the top HUD and 9,101 in
the right panel. The FM Towns capture contained 25,746 in the dungeon
aperture and 2,841 in its right panel. The screenshots and pixel gates
confirm populated source regions; they do not prove full pixel parity. These
tests use SDL dummy video and audio, so physical M5 Retina presentation,
input and sound remain unverified. A same-state original-game comparison is
still needed for the reported visual-quality problems, especially the
Macintosh and FM Towns views. CTest used the build from `67b4731ca`; the
current `14a86b0e1` commit adds documentation only.

The user's 2026-10-06 MacBook Pro screenshot was inspected during this retest.
It shows a rendered dungeon in the left 224-pixel source aperture while the
right and bottom source-interface areas appear black. The screenshot does not
identify the selected edition or provide logical/drawable dimensions, so it
cannot distinguish a platform HUD binding problem from native HiDPI
presentation. Keep the reported M5 HUD issue open until a native capture logs
those dimensions and is compared at the same game state.

2026-10-14 authentic-media viewport audit on the Mac mini M4: the DOS
English, FM Towns Japanese, Macintosh English and Amiga English
`*_native_cli_boot` routes completed from their original archives. DOS and
Macintosh captures show populated HUD and dungeon regions; Macintosh also
passed its explicit top-HUD, RECT_7 viewport and lower-floor pixel checks.
FM Towns reached its first champion with 25,746 non-black pixels in the
224x136 dungeon aperture and 2,841 in its right-side panel. The first Amiga
pixel gate exposed the real defect: its original GDAT v5 scene was rendered
directly at framebuffer origin even though the authenticated RAW4 `RECT_7`
is `(0,40,224,136)`. The Amiga runtime now copies through that source-owned
aperture, and its IMG3 floor/ceiling palette binding follows the physical
palette route. The strengthened original-media Amiga test now verifies
25,731 non-black viewport pixels, 8,754 lower-floor pixels, visible HUD
regions, and the complete movement input matrix. Final captures used SDL's
dummy video/audio drivers; they do not establish physical M5 HiDPI output.
Evidence is under `.codex-scratch/dm2-verify/visual/` and
`.codex-scratch/build-m4-current-xcode/test-dm2-amiga-startup/capture/`.
The shared `m11_display_aspect_present_rect` regression also passed on the
M4 build and covers 2x Retina drawable geometry, independent X/Y scale ratios,
and logical mouse mapping. This verifies the shared mapping arithmetic, not a
live DM2 Retina window or physical M5 rendering.

2026-10-14 full authentic-media DM2 CLI matrix rerun on the Mac mini M4:
`dm2_v1_dos_native_cli_boot`, `dm2_v1_dos_fr_native_cli_boot`,
`dm2_v1_mac_native_cli_boot`, `dm2_v1_amiga_native_cli_boot` and
`dm2_v1_fmtowns_native_cli_boot` passed 5/5 in 447.08 seconds. The binary was
built from `67b4731ca`; current `288866b69` adds documentation only. These
tests exercise authentic startup/runtime frames, platform HUD and viewport
regions, and scripted input. They use SDL dummy video/audio and do not prove
physical M5 HiDPI output or full visual parity.

2026-10-14 M4 real-media startup retest: `test_dm2_v1_mac_native_cli_boot.sh`
passed using the authenticated Macintosh retail ZIP. The direct launch and
AUTO selection retained Macintosh assets; the scripted M12 route completed
the title, selected a mirror, and moved twice in the normal game loop. Return
to the shell from `--game dm2` also passed. The test uses SDL dummy video and
audio, so it does not establish native display, physical input or audio parity.

2026-10-13 current `c880f066a` real-media retest on the Mac mini M4:
`test_dm2_v1_fmtowns_native_cli_boot.sh` passed the bare CLI default, saved-PC
preference override, automatic `~/.firestaff/data/dm2` discovery, mixed DOS /
Amiga / Macintosh / FM Towns M12 selection, New Game and first-champion
normal-loop handoff. The original FM Towns menu title matched its
`TITLE/0/4` source RGB digest `367b54aa92b46d6e`. Its 320x200 runtime capture
contained 28,587 non-black pixels, including 2,841 right-panel and 25,746
dungeon pixels. The scripted routes use SDL dummy video/audio; they do not
verify native display parity, physical input or audible playback.

2026-10-13 current-main retest on the Mac mini M4, source commit `e7119f2ed`:
authentic DOS English, DOS French, Macintosh, Amiga and FM Towns
CLI/start-menu regressions all passed (`dm2_v1_dos_native_cli_boot`,
`dm2_v1_dos_fr_native_cli_boot`, `dm2_v1_mac_native_cli_boot`,
`dm2_v1_amiga_native_cli_boot`, `dm2_v1_fmtowns_native_cli_boot`). These use
SDL dummy video/audio drivers and do not verify native-window parity,
physical input or audible output.

2026-10-13 current-source M4 regression: after rebuilding commit `8095a2f00`,
`dm2_v1_fmtowns_native_cli_boot` passed against the complete original mixed-
edition DM2 collection in 346.77 seconds. The bare `--game dm2` route again
selected the authenticated FM Towns package despite competing DOS, Amiga and
Macintosh editions and saved PC preference, completed the original 225-frame
title, reached New Game and a loaded one-champion runtime. The normal
pointer-driven M12 path passed in the same test. SDL dummy video/audio were
used, so this does not verify native M4 window presentation, physical input,
or audible output.

2026-10-13 local startup matrix on the Mac mini M4 host, source commit
`22bc77676`: the locally built binary passed authentic DOS English, DOS French,
Macintosh, Amiga and FM Towns CLI/start-menu regressions
(`dm2_v1_dos_native_cli_boot`, `dm2_v1_dos_fr_native_cli_boot`,
`dm2_v1_mac_native_cli_boot`, `dm2_v1_amiga_native_cli_boot`,
`dm2_v1_fmtowns_native_cli_boot`). Four focused weather regressions also
passed: seed, timer producer, source weather transition and GDAT receipt.
GitHub Actions run `38352901234` passed all jobs on Ubuntu, macOS and Windows.
These local routes used SDL's dummy video/audio drivers; they do not verify the
M4's native Retina window, physical input, audio output or visual parity.

2026-10-12 v3.0.379 startup regression retest: the released macOS arm64
binary passed authenticated return-to-menu and all-five-game rescan checks
for FM Towns, DOS, Macintosh and Amiga media. Direct `--game dm2` exit
behavior passed with original FM Towns media. CLI diagnostics verified all
225 FM Towns TWANIM frames and completion at 26,214 ms, default per-game
media discovery and platform selection from a mixed original-media root.
These runs use SDL's dummy video driver; native M5 Retina input and pixel
parity remain unverified.

Reviewed 2026-08-29. Only open work is listed here.

- Cross-edition verification of fresh-game weather remains open. The feature is
  implemented for the authenticated DOS EN GAME_LOAD path: the private owner
  runs the forced-storm bootstrap before dungeon arrangement, carries the same
  source LCG through arrangement and CAII, queues type `0x54` at tick zero,
  and transfers the candidate RNG and weather state into the runtime session.
  Once the entrance map's local graphics are admitted, its weather selector is
  read from the authenticated map GDAT. Reference order: pinned SKProject
  `sk5start.cpp:104-112`, `skrandom.cpp:9-16`, `sksvgame.cpp:540-573`,
  `skweathr.cpp:541-566`, and `sklodlvl.cpp:803-807`.

  On 2026-10-21, `dm2_v1_m11_startup_profile_gate` passed with the original DOS
  EN ZIP. Its real-media path verifies the three bootstrap draws, the source
  timer and 32 timer dispatches; it now asserts map-0 weather zone 2 after
  local graphics load. `dm2_v1_arrange_rng_receipt_real_data` also passed on
  that original archive, verifying the cold-weather prefix, the complete
  arrangement receipt with 28 `RANDDIR` draws, and unchanged original dungeon
  bytes. These receipts establish DOS EN's private GAME_LOAD path. They do not
  establish equivalent receipts for FM Towns, Macintosh, Amiga, French DOS or
  French Macintosh, or full outdoor-weather behavior across those editions.
  The M11 gate separately reports a skipped real-party `PROCESS_TIMER_0E`
  item-root case; that gameplay timer path remains unverified. SDL dummy does
  not establish native hardware weather presentation.

2026-10-11 local startup retest: the current source passed authentic FM Towns,
DOS, Amiga and Macintosh CLI/start-menu regressions
(`test_dm2_v1_fmtowns_native_cli_boot.sh`,
`test_dm2_v1_dos_native_cli_boot.sh`,
`test_dm2_v1_amiga_native_cli_boot.sh` and
`test_dm2_v1_mac_native_cli_boot.sh`). The Towns test reached the New Game menu
after the original 225-frame title, matched the `TITLE/0/4` source RGB digest,
and reached the first champion in the normal loop. DOS, Amiga and Macintosh
tests also reached their runtime/input routes. The Macintosh test additionally
starts an authenticated one-champion runtime through direct CLI, then confirms
Back exits Firestaff without rescanning into M12. The tests use SDL's dummy
video driver and do not verify native M5 Retina window/input behavior or full
visual parity.

2026-10-12 follow-up: the Towns regression now also keeps authentic DOS,
Amiga, Mac and FM Towns archives in the same installed root while production
M12 input selects FM Towns, completes the original title and reaches the first
champion. Its first-party source receipt passes. This closes the mixed-library
M12 startup coverage gap; native M5 Retina/input verification remains open.

- The selected Towns hero frame now comes from `INTERFACE_GENERAL/6/<hero>` at
  RECT `0x5e` (136x17 eight-frame source, 17x17 placement at `(265,108)`), with
  facing and `savegames1.b_02` variant bound from source state. The enchanted-
  hero aura is now bound from live `ench_aura`, `ench_power`, relative facing,
  and game tick. Its original FM Towns `INTERFACE_GENERAL/7` fields 0–6 are
  84x84 U4 sheets (four 21x21 directions by four 21x21 tick frames); M11
  crops the exact source frame and draws it at the selected-hero button origin
  `(265,108)` with the source palette and color key. The real-media regression
  checks all 16 facing/tick combinations against the installed Towns archive
  and verifies command consumption. It remains separate from squad-position
  spell/status icons. The source panel base, remaining selection-dependent
  chrome and physical M5 HiDPI/input behavior also remain open.

- Complete the remaining source-owned DM2 FM Towns HUD and compare the
  reported screenshot on the MacBook Pro M5. The normal M12 → Towns → New Game
  route now binds the authenticated `GRAPHICSSET/<map style>/0xF5` squad
  backdrop to expanded RAW4 rectangle 47, then draws the source `INTERFACE_GENERAL/4`
  hero/hand material and the three-command squad plan. Each source image,
  physical palette and destination receipt is checked before drawing. The
  real-media M11 gameplay test and `dm2_v1_fmtowns_native_cli_boot` pass; the
  latter captures a presented 320x200 first-gameplay frame after the original
  title, New Game and champion selection, requiring more than 2,000 lit pixels
  in the right panel, more than 20,000 in the dungeon aperture, an accepted
  source-asset frame and zero core fallbacks. The image confirms source-owned
  content is present but is not a pixel-parity comparison. `INTERFACE_GENERAL/6`
  through RECT `0x5e` remains a separate selected-hero/action widget; selected
  hero state and remaining HUD chrome still need source-backed coverage. The
  supplied screenshot has no runtime metadata; the FM Towns route is likely
  from context and matching frame geometry, not conclusively identified. Its
  dungeon scene still needs a same-pose original-game comparison, and physical
  M5 HiDPI/input behavior remains unverified. Do not change dungeon projection
  or assets without that comparison.

- The retail DOS HUD status pane is now admitted with its own image-local
  palette, as stored by the DOS GDAT, instead of being rejected when it differs
  from `INTERFACE_GENERAL/0`. Source-native HUD composition is enabled for DOS
  EN/FR alongside Macintosh. The six authentic-media DM2 CLI boot regressions
  pass for DOS EN/FR, Mac EN/FR, Amiga, and FM Towns, including screenshot
  region checks and runtime frame ownership. This verifies complete nonblank
  regions and source material consumption; it does not establish visual parity
  with every platform capture. Amiga IMG3 entries mapped in
  `dtRaw8/0/0/0` compose the source overlay with its tracked underlay via
  `DM2_DECODE_IMG3_OVERLAY`; a real-media test covers
  `INTERFACE_GENERAL/2/0` (77x37). The Amiga HUD now draws the six
  `INTERFACE_GENERAL/3` movement arrows at RECT_040..RECT_045, the F5 party
  backdrop and source-backed squad figure, plus the state-specific
  `INTERFACE_GENERAL/2` status slab at RECT_0xA1+champion, and source-bound
  `INTERFACE_GENERAL/4` hand-action panels at RECT_046..RECT_04d, following
  SKProject `skguidrw.cpp::DRAW_ARROW_PANEL`, `DRAW_PLAYER_3STAT_PANE`,
  `DRAW_HAND_ACTION_ICONS` and `DRAW_SQUAD_POS_INTERFACE`. The hand bindings
  now use the shared source HP receipt instead of requiring Towns-only state.
  The authentic-media CLI test checks the first status slab, both first-hero
  hand panels, all six arrows and RECT_53 figure. The captured startup frame
  still shows sparse/black unused HUD space with only the initial champion;
  visual parity against a same-pose Amiga reference and the rest of the
  status/portrait layout remain open.

- 2026-10-30: added an edition-pinned audit for all 64 authentic hand-action
  GDAT routes across DOS EN/FR, Mac EN, FM Towns JA, and Amiga EN. It checks
  the selected edition's GRAPHICS.DAT MD5, decoded source image bytes and RAW4
  destination, then consumes the source receipts into a bounded local test
  surface. On 2026-10-30, all five local original editions passed with 64/64
  decoded routes, receipts and test-surface consumptions. This is not a test
  of the production viewport/HUD renderer or presented-pixel parity. The
  Survey frame has a source receipt and clipped RAW4 placement on DOS EN/FR,
  Mac EN and Amiga EN; its test consumer does not implement the source crop.
  GDAT v4 FM Towns has no Survey-frame route in this audit. CTest skips when
  optional original media are absent. The French-labelled Mac `.sit` in local
  scratch was byte-identical to Mac EN, so it is not evidence of a distinct
  French build. There is no separate JewelCase GDAT in the local data set, so
  that edition remains unverified.

- 2026-10-24: the user reports that the DM2 Amiga HUD and viewport are very
  broken. A fresh authentic-media M4 debug capture reaches map 0 at (1,8),
  facing north, with an accepted frame, real assets, zero fallback draws,
  zero blocked materials and five HUD blits. The presented frame still has
  visibly corrupted scene/UI graphics, so these receipts and the current
  nonblack-region checks do not prove visual correctness. Keep this report
  open. Source comparison points to `SKULLWIN/c_querydb.cpp::
  DM2_QUERY_GDAT_IMAGE_LOCALPAL`, which returns the final 16 bytes of a 4-bit
  image record. A diagnostic attempt to apply the Amiga C4 floor/ceiling tails
  directly as indices into its authenticated 16-color `PalIRGB` bank produced
  a black viewport: the source palette tail contains values above 15 (for
  example 167, 201, 169, 155 and 199). That attempt was reverted. Resolve the
  Amiga C4-to-display mapping against GreatStone's extracted Amiga assets.
  DMWeb's DM2 format notes identify scene-dependent palettes in
  `GRAPHICSSET/<style>/PAL_IRGB` field 00, with six 16-color light stripes;
  they say the image-local palettes appear unused on Amiga. The runtime now
  selects that authentic physical stripe for Amiga as well as FM Towns, gated
  by the authenticated big-endian V5 physical 16-color palette signature.
  The authentic Amiga M11 title/NEW GAME test now draws the runtime frame and
  verifies that the indexed display palette equals the active
  `GRAPHICSSET/<style>/PAL_IRGB` stripe selected by the source c_light level;
  it independently compares all 16 decoded RGB entries against the original
  archive bytes. The test passes on TRV2 with authentic archive SHA-256
  `fb3bdcb19039f449389c5872aedcf08e53a1765ebd57fd72e60a1e50dbe74768`.
  A runtime PPM capture at
  `.codex-scratch/dm2-amiga-palette-20261029.ppm` confirms the previous cyan
  and orange dungeon corruption is replaced by the archive's brown cave scene
  colors. This verifies palette consumption and resolves that color-mapping
  regression, not full visual parity: compare the corrected frame against
  GreatStone or an original Amiga runtime, and separately map the Amiga source
  HUD panels before claiming HUD correction. The earlier capture remains at
  `.codex-scratch/dm2-amiga-debug/frame.png`.

- Verify bare `--game dm2` on the reported MacBook Pro M5 Retina display with
  the mixed original-media collection: log logical and drawable dimensions,
  then click New Game and the first mirror with native mouse input. A local
  Mac mini Cocoa capture now shows the New, Resume and Quit menu after the
  source title, and the headless source-pixel and scripted runtime checks
  pass. The persisted-root M12 original-media regression also follows AUTO
  FM Towns through the complete title, New Game and first mirror into a loaded
  one-champion session. These checks do not cover the reported M5 window/input
  failure. The Towns real-media regression now also drives bare `--game dm2`
  through the normal loop, TWANIM, New Game and the first champion without
  M12 or boot-probe fast-forward, and checks FM Towns against installed
  supported DOS, Amiga or Macintosh editions. PC-9821 remains excluded and
  is covered by the separate unsupported-platform test. This expanded script
  passed locally against the existing v3.0.373 executable with authentic Towns,
  Amiga, DOS and Mac archives; the current source's hosted run still cannot establish
  that media-dependent route when original archives are absent. The authentic
  Macintosh M12/startup CTest now passes its normal
  title, New Game, mirror and movement route on the M4 host; it uses SDL's
  dummy video driver and therefore does not verify native Retina display or
  input behavior. The 2026-10-06 retest also reports a broken DM2 dungeon viewport.
  The accompanying screenshot is consistent with that report but has no
  runtime metadata; record the exact platform, asset identity and presented
  frame on the reported M5 before attributing it to Mac, Towns or HiDPI.

- Complete Macintosh dungeon visual comparison and normal gameplay routes
  against the corrected retail map base at byte 26,806. The earlier loader
  started map data nine bytes late by subtracting the largest descriptor tile
  extent instead of using File_header's declared 12,603-byte span. The
  corrected map has floor at both (1,7) and (1,6) ahead of the (1,8,north)
  start. Earlier close-wall explanations and diagnostic coordinates derived
  from the shifted map are invalid. Corrected original-media regressions
  now cover the start corridor, DB10 chain on map 10 (4,9), item `0x2831`
  on map 9 (1,6), and diagnostic DB5/DB8/DB9 pointer transactions.
  Compare the active framebuffer and physical input on the M5 before
  claiming that the reported problem is resolved.

- Complete native Resume for Macintosh, Amiga and FM Towns. The DOS `SKSave`
  importer is offered only when M12 selects the PC edition; a selected or
  AUTO-resolved non-DOS platform no longer receives a DOS save through Quick
  Resume or explicit `--save`. Mac header/prefix admission still does not
  implement SKProject `DM2_GAME_LOAD` record and possession reconstruction.
  Obtain authentic platform save corpora and traces, implement each native
  load owner, and verify saved party poses through normal M12 Resume. Do not
  synthesize saves to close these gaps.

- Verify the live macOS Retina dungeon viewport with a real runtime capture.
  Run this Mac-specific check with `--game dm2 --platform mac`; the current
  default selects FM Towns when authenticated FM Towns media is present.
  Authenticated Mac retail owns RECT_7=(0,40,224,136), but the runtime
  had excluded Macintosh from the RECT_7 pass and drawn its 224x136 scene at
  the 320x200 framebuffer origin, 40 pixels above the source aperture. Mac now
  uses the receipt-backed aperture. A real Mac capture then exposed a second
  bug: floor IMG9 pixels were translated through the final 16 image bytes as
  if they were a C4 local palette. Mac's source floor is IMG9; its ceiling is
  IMG3. Format-aware palette selection now keeps IMG9/U8 indices unchanged and
  retains the IMG3 local palette. A second capture exposed a geometry error:
  Mac RECT_700 rows carry top anchor 11 while RECT_701 rows carry bottom anchor
  14, but the big-endian path had forced both destinations to y=0. The Mac
  floor now uses y=136-height and ceiling y=0. The real-media M11 test checks
  those source anchors, palette domains, floor/ceiling receipts and movement.
  A fresh Mac CLI capture from the authenticated retail BIN/CUE now shows the
  lower floor band, which was missing from the earlier origin-aligned frame.
  The Mac M11 test also requires its authentic IMG9 floor and IMG3 ceiling;
  the native CLI screenshot gate checks the lower 39 pixels of RECT_7 so a
  blank floor band cannot pass on HUD occupancy alone. A paired Mac/DOS runtime
  capture at the same map, party position and graphics set showed the Mac wall
  at the wrong depth. The renderer had assigned one GRAPHICSSET field per cell
  through cell 22. SKULLWIN's DM2_DRAW_WALL instead uses fields cell+0x22 for
  cells 0..15 and reuses field 0x32 for cells 16..22; the scheduler visits cells
  19..2. Terrain projection and wall commands now use the source's exact
  table1d6ad0 coordinates and GDAT-field rule. The authentic Mac New Game test
  checks all four directions, requires visible GDAT walls in the east view,
  distinct direction frames and no fallback. The DOS wall-plan, item-placement,
  door-side and table tests pass. A source audit then found that
  SET_GRAPHICS_FLIP_FROM_POSITION uses the map descriptor's `w8 & 0x3f`, not
  the map number. That seed is now retained by PC and big-endian Mac dungeon
  loaders, included in floor/ceiling parity and used to rebuild the wall plan
  when party position or direction changes. `DM2_DRAW_WALL`'s `table1d6b2c`
  alternate fields and missing-asset fallback are now exercised against the
  authenticated Mac retail archive. The real-media Mac viewport tests pass
  each direction without material fallbacks.
  SDL captures do not
  establish visual parity or verify a physical Retina drawable. Verify HiDPI
  on a native display. The Mac HUD no longer routes the generic
  INTERFACE_GENERAL/4/1 (97x62) starburst into a full-height portrait panel.
  M11 binds authentic CHAMPIONS portraits and status bars to Mac's RAW4
  portrait destinations and retains all six Mac movement images in one
  consumed HUD plan. The real-media test requires top-row pixels and complete
  eight-command consumption for its two-member starting party. The Mac RAW4
  portrait rows decode to x=8/89 for a two-member party after the source
  640x400 to 320x200 scale. The Mac archive contains movement
  arrow images in INTERFACE_GENERAL/3 and RAW4 rows 40..45; SKProject's
  DRAW_ARROW_PANEL uses fields 2,4,6,8,10,12 with those rectangles. The full
  QUERY_BLIT_RECT traversal now follows that retail Mac graph; the real-media
  startup test locks all six source placements at x=229/260/291, y=129/153,
  each 29x23. SKProject stops walking when a linked rectangle is absent and
  still computes a clipped blit; Firestaff had rejected the whole query. M11
  now draws the six exact Mac images at those positions, using their image-local
  palettes, and draws only Mac-owned portrait/status and movement material.
  A real-media M11 test now clicks the top-center forward button and verifies
  that the normal DM2 movement pipeline advances the party north one tile.
  The buttons are outside the viewport's C080 hit list, so the Mac input route
  resolves their authentic RAW4 rectangles before routing to keyboard-equivalent
  movement actions.
  The native CLI capture verifies visible pixels in all six arrow rectangles,
  the RECT_7 dungeon viewport, and its lower floor band. The runtime capture
  still needs a same-state original comparison to diagnose the reported
  dungeon view. The Mac M11 real-media gate now also checks the retail start
  pose from File_header::w8 (map 0, x=1, y=8, north) and queries the authentic
  map two tiles ahead with c_map's tile-coordinate contract; the corrected
  map identifies that cell as floor. The earlier centered wall was rendered
  from the shifted map bytes. The
  224x136 view at (0,40) plus the six RAW4 arrow rectangles at x=229..320
  accounts for the black right-side space in the 320x200 source page. This
  establishes source ownership for the layout, but does not
  resolve the user's report that the view is unusable or prove visual quality.
  Rebuilt the local app and repeated both native Mac startup routes after that
  viewport work: direct `--game dm2` AUTO and M12 → Mac → Title.MooV → New
  Game both reach the accepted real-asset frame. A separate deterministic
  boot-probe step reaches map 0 at (1,7), north, and produces a different
  presented view from the initial (1,8) pose. Those movement and asset
  receipts do not establish usable wall
  selection or perspective. Keep this Mac viewport issue open.
  A local dummy-video capture of the scripted Mac menu route after turning
  east and moving twice ends at (3,7). That older capture and its
  near-wall interpretation used the nine-byte-shifted map and must be
  repeated with the corrected data. Its DB4 sampling does not establish that
  the reported M5 screen or physical key input behaves the same way.
  The held-key sampler had a second, conflicting generic mapping for Mac:
  W/E (retail wall buttons) could be treated as forward/right-turn motion
  while held. It now resolves held scancodes through the same authenticated
  Mac key table as key-down events; the real-media CLI startup/movement test
  now drives one forward step with the source Mac `S` key and another with Up
  through the production SDL event loop, then checks the resulting party pose;
  the end-to-end test passes against authentic retail media. The Mac input unit
  test also locks arrows, A/S/D, lateral movement and the W/Q/E wall controls.
  This does not establish M5 keyboard feel, audible
  sound or viewport quality. The user reports that the latest release has no
  audible sound, an unusable dungeon view, no movement and a monster seemingly
  adjacent to the party on a MacBook Pro M5. On the local Mac M4 build host,
  `system_profiler` reports no audio devices. With the authentic Mac retail ZIP,
  the SDL dummy-device SFX test passes its decoded/mixed-sample checks, while
  the native-output check skips after SDL reports `No default audio device
  available`. Authentic Mac MIDI parsing and scheduling find 4,328 events.
  The Mac M11 New Game real-media test now also requires the selected MIDI cue
  to advance at the first gameplay tick; that source-timeline assertion passes
  even on the no-output host. M11 now calls SKProject's stop-music owner when a
  DM2 session shuts down, and the same real-media test verifies that no MIDI
  schedule remains afterward. The native backend remains unavailable here and
  delivers zero events. The MIDI test reports that case as skipped rather than
  green; a separate native SDL audio
  test also skips when the required output device is absent. Run both checks on
  a Mac with an available output, then verify audible output on the M5. The
  Mac Title.MooV-to-menu route now queues the authentic Midi(1000) cue after
  the movie's PCM drain. The original-media movie test requires a due MIDI
  event before Credits and New Game. This closes the missing source-schedule
  handoff but does not establish audible output here. The
  CoreMIDI fallback now rejects offline endpoints and only accepts destinations
  advertising General MIDI or sampler output, avoiding false success on a
  silent virtual port when Apple's DLS output is unavailable. This filter
  compiles and source/scheduling tests pass, but no physical output or external
  synth endpoint is available here to exercise it. These host results do not
  explain or resolve the M5 report.
  The M11 runtime JSON probe now records SDL logical-window and renderer
  drawable dimensions separately; the dummy-driver Mac test checks both are
  valid, but its equal 1920x1080 values do not exercise Retina scaling. An
  attempted native SDL run on this build host exited before game startup with
  `The video driver did not add any displays`, so paired display evidence still
  requires a Mac session with an accessible display.
  On 2026-10-01, the shared M11 SDL path was also fixed so a failed attempt to
  open its playback stream neither reinitializes an already-active audio
  subsystem nor shuts that process-wide subsystem down. A dummy-device
  lifecycle regression keeps another owner's live stream usable across the
  failure; authentic DM1, CSB Atari, and DM2 Mac startup checks pass with the
  change. This closes the shared-owner failure path, but it does not prove
  native output or resolve the M5 audio report.
  DM2's GDAT and DOS MVE streams now share that macOS playback preparation;
  MVE no longer repeats SDL audio subsystem initialization while it is live.
  Authentic PCM and lifecycle checks pass with the dummy device, but this host
  still reports no CoreAudio output and cannot establish audible M5 behavior.
  Downloaded and launched the published v3.0.352 arm64 app bundle with direct
  `--game dm2`; it reports the PC-DOS media hash
  `25247ede4dabb6a71e5dabdfbcd5907d`. The rebuilt macOS AUTO route selects the
  authentic Mac retail hash `5cab25f6b975957eae4a203174e7f2a6`. Its real-media
  CLI CTest passes the standard movie-to-runtime path and one scripted native
  SDL keydown north move from (1,8) to (1,7). The real-media M11 New Game test
  now checks a second forward move through the retail Mac action table and a
  one-minute stationary New Game interval (3,600 source ticks), sampling live
  DB4 chains every ten ticks and requiring stable party coordinates. After the
  real turn-and-move sequence to (3,7), it now samples live DB4 occupancy every
  ten ticks for another source minute without teleporting the party. It also
  checks the first forward move. These passed against the authentic Mac retail
  archive; no live DB4 creature approached within one tile during either
  sampled minute. This improves opening-route evidence but does not prove monster
  behavior during a longer campaign. These checks do not establish physical M5 key repeat
  or Retina presentation. A fresh logical 320x200 screenshot still shows a
  dominant close wall with the previous nine-byte-shifted map. Repeat that
  capture after the map-base correction; visual parity and
  HiDPI remain unverified.
  The native Mac PCM test previously proved only SDL stream creation and queue
  admission. It now also requires an active output device when native audio is
  requested, confirms it is not paused, and waits for at least 99% of the
  authentic sample to drain, allowing SDL's short resampler tail. The dummy
  device playback test passes this consumption gate; the native-device test
  skips on this host because SDL reports no default output device. This still
  cannot establish audible output on the reported MacBook Pro M5.
  Rechecked the configured data root containing both similarly named Mac
  archives: the 18 MB `The First Chapter` demo is rejected by CLI, while
  ordinary `--game dm2` AUTO selects the 759 MB full retail BIN/CUE with
  `assetMd5=5cab25f6b975957eae4a203174e7f2a6`, Mac platform and map-0
  GRAPHICSSET 2. The dedicated demo-rejection CTest passes, so this naming
  collision does not explain the reported wrong gameplay assets.
  These checks do not establish physical Retina output.
  On 2026-09-30, downloaded and exercised the exact published v3.0.353
  macOS arm64 app bundle against the authenticated full Mac retail ZIP. Both
  direct `--game dm2` startup and the M12 → Mac → title movie → New Game route
  reached the active runtime; scripted north movement changed the pose from
  (1,8) to (1,7). The M11 test checks the spawn through a one-minute stationary
  interval with live DB4 sampling every ten ticks, and again after that first
  step. These checks run on the local Mac build host and capture logical
  320x200 output; they do not
  establish physical M5 keyboard input, HiDPI presentation, visual quality or
  audible sound. The source audit found no concrete Retina coordinate defect,
  but the actual reported M5 session still needs paired runtime evidence:
  pose and live creature coordinates, SDL logical/drawable dimensions, an
  observed key event, and native SFX/MIDI output.
  The corrected authenticated Mac start corridor has floor at (1,7) and
  (1,6); two north steps should be admitted, subject to live movement
  conditions. The
  M11 real-media test already proves that a right turn followed by two forward
  steps reaches (3,8) facing east. The normal SDL startup test now exercises
  that same three-key sequence and requires the final pose, so a single
  successful north key can no longer stand in for continued movement. This
  no longer explains the close wall reported when continuing straight, and
  does not establish
  whether the reported M5 keyboard, visible monster, Retina presentation or
  native audio issue is the same behavior. The Codex Mac remains locked, so
  those hardware observations are still unavailable here.
  On 2026-10-01, reran the exact staged macOS arm64 3.0.353 application bundle
  (`Firestaff.app/Contents/MacOS/Firestaff`) with the authenticated Mac retail
  ZIP. Its ordinary CLI path turned east and moved twice to (3,8); the scaled
  M12 Mac platform → game → retail title → New Game path also reached and
  presented an active runtime after movement. The archive hash gate and
  `--game dm2` AUTO selection passed. The test used SDL's dummy audio device,
  so it validates neither audible playback nor the reported M5's native
  keyboard/audio devices. The M11 real-media test now samples live creature
  chains during one stationary game minute and found none adjacent to the
  retail spawn. The initial failed invocation targeted the bundled
  Dungeon Studio UI executable, not `Firestaff.app`, and is not game-engine
  evidence.
  The M12 part of this regression now sends a right turn and two forward
  commands after the mirror handoff and requires map-0 pose (3,7), facing
  east. It also uses `FIRESTAFF_DATA` for the shared data root; passing the ZIP
  itself as `--data-dir` had produced a false “Data missing” menu. The updated
  script passed against the staged bundle and authentic ZIP. This confirms
  software input and source runtime movement after both CLI and M12 starts,
  but does not verify physical M5 input or audio output.
  The corresponding CTest row now passes in 178 seconds against its configured
  authenticated ZIP. The M12 sessions scan a temporary two-package install
  containing the original Mac ZIP and, when staged, the original DOS ZIP;
  AUTO reaches Mac gameplay within 500 probe frames. Its CTest timeout is 240
  seconds because the full host install scan plus source-movie checks exceeded
  the previous 180-second limit.
  On 2026-10-01, an isolated normal-loop run against the same authenticated
  retail ZIP completed Title.MooV with `movieActive=0`, `movieComplete=1`, and
  `movieRejected=0`, then reached the first source-owned runtime frame and
  accepted a turn plus two forward moves at the exact 320x200 test geometry.
  The standalone 45-second run took 47.57 seconds including media admission;
  its final party pose was map 0 `(3,8)`, east, with two champions and no core
  fallback draws. This rules out a repeatable local decoder hang for that
  route, but does not establish physical M5 playback cadence, audio, HiDPI or
  explain a hardware-specific stall.
  On 2026-10-02, the Mac held-key sampler gained the remaining source movement
  keys J/K/L/M/comma/period, and CLI scripts gained those key names. The
  authenticated Mac retail New Game route now accepts `key:k` and advances
  from (1,8) to (1,7), whereas the previous CLI parser silently dropped K.
  This proves one scripted keydown and the movement handoff. A physical held
  key on the reported M5 still needs observation to confirm repeat cadence.

- Bind the creature `DM2_1c9a_38a8` path dispatch to its live CAII slot,
  `s350.v1e0678` action list and `DM2_FIND_WALK_PATH` mode 2. SKProject
  `SKULLWIN/c_1c9a.cpp:9749-9809` matches the action's byte 7 and word 8
  against `s350.v1e07d8`, moves the selected 22-byte entry to the front,
  then calls the pathfinder with mode 2. Firestaff's `38a8` compatibility
  entry remains fail-closed, while the live creature route uses a same-map
  BFS toward the party. The source DB1 map-edge decoder proves the original
  FM Towns map 3 → 38 → 3 edge, but that BFS cannot traverse it. Keep the
  remote DB4 0x3c moverec regression separate: it proves a successful record
  transfer leaves the party map alone, but does not schedule a map-edge path
  or prove a creature naturally takes either DB1 teleporter. Keep the
  creature path receipt separate from the dynamic-light action 0x1b/mode-8
  visibility walk and its mode-7 successor. In the source, mode 8 evaluates
  candidate cells through `DM2_19f0_05e8`; it does not select a CAII action
  list (`SKULLWIN/c_1c9a.cpp:7525-7560`).

- Complete the source `DM2_DISPLAY_VIEWPORT` pass ordering inside the original
  224x136 backbuffer and `RECT_7` presentation route. The native indoor
  runtime now owns a separate backbuffer, copies the retail RAW4 `RECT_7`
  portion unscaled, then draws the source HUD on the 320x200 screen. The
  source-plane, creature, item, projectile and wall-ornament routes now clip
  to that 224x136 pass; canonical retail GDAT regression tests compare every
  plane byte there and guard both buffer boundaries. The private allocation
  remains full logical size as a defensive guard while remaining special
  passes are audited. Native real-media New Game routes are covered for
  PC-DOS, Amiga, FM Towns, and Mac. The PC-DOS start is map 0's indoor Skullkeep
  cave: SKProject `IS_MAP_INSIDE` reads the active map's GRAPHICSSET scene flag
  (map 0 uses graphics set 2 with flags `0x000b`), rather than treating map 0
  as outdoor. A previous real-media test incorrectly required the T600 outdoor
  route at this start and has been corrected. The PC-DOS launch and indoor
  runtime frame are admitted with real assets and zero fallback draws; this
  establishes runtime admission, not original-vs-Firestaff pixel parity.
  PC-9821 support is intentionally excluded. Keep PC-9801 and IBM PS/V
  media preservation-only.
  Remaining work is outdoor's distinct composition, transition stretching
  and same-tuple original-capture comparison; retain only GDAT-owned pixels.
- Extend authenticated FM Towns c_light coverage to the post-teleporter route
  from map 3 `(13,11)` to map 38 `(6,6)` and back from map 38 `(6,4)` to map 3
  `(13,9)`. A real-media frame at map 3 `(8,4)` now completes source FIND_WALK_PATH
  modes 8 and 7 and consumes a verified c_light result; the existing DB1
  transition checks reach the map-38 coordinates but do not assert c_light on
  either arrival frame. Do not infer those receipts from transition success,
  a map descriptor, or a guessed minimum light level.
  The source order is `CHECK_RECOMPUTE_LIGHT` (`SKWINSPX/src/v5/sklight.cpp`,
  lines 490-592): mode 8 clears and fills `v1e08c8/v1e08cc` visibility data;
  mode 7 traverses the admitted cells and calls
  `ADD_BACKGROUND_LIGHT_FROM_TILE` through `SK1C9A.cpp`'s actions 0x17/0x18.
  Those calls update `v1e0974/v1e0978`; only then may
  `RECALC_LIGHT_LEVEL` combine the party hand charges, `savegames1.w_00`,
  GRAPHICSSET words 0x67/0x68 and weather into the clamped light level.
  The runtime binds the original party, record charge fields, executable
  tables, GRAPHICSSET words, savegame light and weather to the source light
  routine, and withholds the receipt unless both map-matched traversals finish.
  Extend the retained identities and completion proof through both real DB1
  transitions, then require valid `c_light` receipts on the map-38 and return
  frames. Keep this FM Towns evidence separate from still-unverified DOS,
  Amiga and Macintosh rendering paths.
- Pair the newly captured, labelled PC 1.0 EN original New Game route with
  Firestaff at the same game state. The retired H2313 crops remain
  non-promotable because they are byte-identical and lack route labels; they
  must not be relabelled. The new original route establishes menu → New Game
  → real runtime with matching `320x200` frames, `RECT_7` crops, input
  transcript and source-data hashes. Its final two runtime captures are
  byte-identical, so it proves one stable runtime pose only. Capture the same
  labelled pose from Firestaff, then add a same-state pair manifest and diff;
  do not promote either side as pixel parity before that comparison exists.
- Extend real-media gameplay evidence across DOS, Amiga, FM Towns and Mac for
  dialog/input ordering, creature AI/drop routes, audio and save/resume.
- Complete native Macintosh CHARSHEET pointer item transactions. The current
  `M11_GameView_HandlePointerButton` branch resolves source object events
  32..57 to champion inventory slots 4..29; the other slot owners remain open.
  Retail `CODE(0)` maps `A5+0x222` to control insert
  (`CODE(3)+0x0b1a`), `A5+0x22a` to removal (`+0x0bd6`), and `A5+0x212` to
  Rect allocation (`+0x0ae0`); `CODE(3)+0x0170` hit-tests linked Rects.
  `CODE(10)+0x166e` selects CHARSHEET view 8; `CODE(8)+0x0674` toggles
  controls from the view tree, and `+0x0446` resolves its first matching
  object. `CODE(1)+0x006e` expands retail `DATA(0)`/`ZERO(0)` to `0x681e`
  A5 bytes. View-8 leaf 24 starts at six-byte object record 55: event 0x20,
  Rect 0x81ff, flags 0x0002. `CODE(8)+0x025c` masks that Rect ID with
  `0x3fff`; Mac RAW4 Rect 0x01ff is (68,138,16,16). `CODE(8)+0x1ad8`
  dispatches event 0x14..0x41 as event minus 0x14 to `A5+0xb42`, which
  maps to `CODE(10)+0x1e3c`. That function subtracts eight for champion
  slots, so event 0x20 selects slot 4, not slot 12. Mac
  `CODE(10)+0x1538..0x162e` binds the one-based CHARSHEET owner at
  `A5-0x21f6`; F1–F4 now bind the matching source runtime owner rather than
  using the unrelated attack-hero selector. The original-media test verifies
  empty slot 4 selection with both F1 ownership and ownerless inventory,
  plus an outside click. Both new-game
  champions have empty inventories. New Game starts on map 0 at (1,8),
  layer 7. A later direct File_header chain census found DB5–DB10 records
  on map 0, but the earlier DB6/DB10 chain and reachable corridor at
  (4,7) came from map bytes shifted nine bytes late. Its continuous
  New Game DB6 pickup and placement receipt must be repeated after
  correction. A separate DB10 item is handle `0x2831` on map 9 at
  (1,6), layer 5. The previous map-0 floor census, path to (4,7), and
  wall-class claim for the start tile are superseded; reconstruct accessible
  map-0 paths and item routes from the corrected source tiles.
  This is the retail Mac pose, not a Firestaff endian or spawn fallback:
  `CODE(16)+0x21a8..0x21ce` reads BE File_header word 8 from `$8(a0)`,
  masks its low five bits into party x (`A5-0x6684`), the next five into
  party y (`A5-0x6682`), the next two into facing (`A5-0x6686`), and clears
  map (`A5-0x6680`). It yields map 0 (1,8), facing north, and ordinary M11
  movement leaves the start cell for floor (1,7), then floor (1,6). The subsequent
  `CODE(16)+0x21d2..0x25de` loads map columns, records and level tables;
  it does not by itself prove a later scripted transition or exit. Trace
  the live post-selection event and timer path before changing the spawn.
  A previous little-endian census mislabelled the DB3 record at wall (5,7)
  as subtype 0x05. Its Mac big-endian word is 0x057e: subtype 0x7e, a
  champion mirror. All map-0 DB3 chains inspected so far contain mirror
  (0x7e) or ornate animator (0x2c) records; no exit actuator is established.
  The production Mac wall-control fallback had the same endian mistake when
  reading live DB3 words; it now uses the record pool's source byte order.
  The original-media test renders the map-0 mirror from the normal New Game
  pose and verifies that a center wall-button action is not accepted. That
  negative click also passed with the old decoder, so it is not a
  red-before-green proof of the BE fix. A direct File_header source receipt
  additionally locks map-2 wall (7,1), DB3 0x8c72, to BE attributes
  0x1888/subtype 0x08; PC-order decoding would incorrectly call it a 0x18
  wall switch. A
  positive switch/keyhole pointer transaction remains open: their original
  records occur on later maps, and no normal New Game route to one is yet
  verified. A retail map-5 diagnostic pose at (1,3) facing north proved that
  the drawn wall target for DB3 `0x4fa3` was left in local 224x136 coordinates
  while RECT_7 presents the scene at y=40. The runtime now translates all
  source click targets through RECT_7, and the original-media hit test accepts
  the visible lower wall pixel while rejecting a pixel above the viewport.
  This alignment check does not establish a normal route to map 5 or a
  successful switch transaction.
  Same-layer map 12 touches map 0 only at map 0
  (6,0), a wall tile. The verified map16→map0 stair does not establish a
  reverse route. Both map-0 pits are enclosed and cannot be entered from
  its 33 connected floor cells; ordinary edge movement also meets source
  wall tiles. Trace the original post-selection event and timer path for an
  actual map change or tile mutation. Resolve the Mac New Game transition before
  assuming the map 0 boundary can be crossed.
  A 2026-10-02 read of retail Mac CODE resources narrows that trace:
  `CODE(8)+0x1aa8..0x1ad4` sends events 1–2 to turn at `+0x2afc` and
  events 3–6 to movement at `+0x2ca0`; events 7–11 are hero actions.
  `CODE(8)+0x1f2e..0x1f5a` sets or clears the New Game flag for events
  `0xd7..0xd9`, without changing the map. The map setter is
  `CODE(15)+0x20bc`, writing `A5-0x6684`/`-0x6682`/`-0x6680` (x/y/map),
  `CODE(7)+0x35dc` calls the tile callback at `A5+0x8ca`, then compares
  current and target map/position words; it does not directly call the
  setter. `CODE(7)+0x0f06` moves the party, calling the setter at
  `+0x10a4..+0x10c4` when the destination map differs. The movement path calls
  `CODE(15)+0x2806`. Its successful-step path calls `A5+0x72a`, mapped
  through the retail jump table to `CODE(15)+0x2482`. That routine uses
  same-level map descriptors and global coordinates to normalize a moved
  position into an overlapping map, rejecting candidate class 7 tiles.
  Retail map 0 occupies global `(21,36)` at size 7x10; map 12 shares its
  level and occupies `(27,27)` at size 26x10. Their only near boundary has
  map-0 wall `(6,0)` and map-12 wall `(0,8)`; the east candidate on map 12
  is class 7. This normalizer therefore does not establish a walkable Hall
  exit. Firestaff now applies the source's ascending map membership order
  to Mac movement. A retail-media M11 test steps from map 2 `(12,15)` south
  into map 3 `(12,5)` and returns north through the overlapping cell, using
  ordinary move input from diagnostic starting poses. It also enters a
  class-5 tile whose first source record has a clear byte-five bit zero.
  Class-5 tiles with records shorter than six bytes remain blocked because
  the original reads beyond the logical record; an authenticated ownership
  trace is needed before admitting those cases. Mac French has the same
  source code path but lacks an independent original-media test.
  `CODE(16)+0x21a8..+0x21ce` reads the startup pose from the sole retail
  `Dungeon.dat` File_header and sets map 0; its save/load branch at
  `+0x29e6..+0x29f8` can instead restore the map from a save buffer.
  `CODE(4)+0x02f4..+0x034a` consumes pending map `A5-0x66b2` through
  `CODE(4)+0x029a`, the map setter and the party mover, then clears it.
  A chunked read of the original Mac code corrected an earlier incomplete
  disassembly: `CODE(7)+0x1212` and `+0x1314` do write the mover's resolved
  destination map to `A5-0x66b2`; `+0x124c` clears it on same-map
  restoration. `CODE(8)+0x2ab4` also writes that variable during turn/move
  normalization, separate from mirror selection. `CODE(4)+0x0314..+0x034a`
  consumes the pending map.
  `CODE(8)+0x246c..+0x298a` handles viewport clicks. Its mirror/wall
  branch reaches `A5+$a32` at `+0x27e6`; this is `CODE(7)+0x0006`, which
  only rotates linked record orientation bits and does not move the party.
  Another callback, `A5+$aca`, is `CODE(11)+0x0308`. Its class check at
  `+0x0396` skips directly to the next record for DB0–DB4, so a DB3
  subtype-`0x7e` mirror cannot reach that callback's action body. The
  retail HFS catalog has one
  `Dungeon.dat` and no bundled save, so a separate post-selection dungeon
  file is unsupported. No mirror-selection-to-party-map-change edge has
  been established through these callbacks. The separate mirror event is
  `CODE(8)+0x265e..+0x267e` -> `CODE(8)+0x2000` -> `A5+$a72` ->
  `CODE(7)+0x1b36`. Its DB3 subtype-`0x7e` arm at `+0x1fce` calls
  `SELECT_CHAMPION` (`CODE(10)+0x4fb2`) when mirror flags and facing match.
  Selection increments the party count and queues a same-map type-4 event
  via `CODE(7)+0x1720`. The consumer `CODE(7)+0x60f8` dispatches it to the
  wall handler `CODE(7)+0x4d4c`; the handler admits only DB3 subtypes
  `7..0x49`, so it skips the subtype-`0x7e` mirror. This event does not
  move the party. The start map has no stairs or teleporters; the exact
  Hall exit event remains unidentified. Find that separate post-selection
  transition before changing the spawn.
  The Mac C080 production
  pointer route now accepts source-admitted DB10 floor items through opaque
  pixels, including a linked record. Mac linked DB5–DB9 rendering now uses
  the live File_header chain and original category/type fields; positive
  corrected original-media render and pointer receipts cover DB5 weapon
  `0xd407` on map 11 (10,3), DB8 `0xa037` on map 17 (3,8), and DB9
  `0x240e` on map 14 (6,13), including pickup, placement and repick.
  Their diagnostic source poses do not prove normal gameplay access.
  The purported reachable map-0 DB6 corridor was phantom floor, and its
  old pickup receipt remains invalid. DB7 `0x5c01` lies on a wall at
  map 7 (20,8), with no DB7 on an authenticated floor tile.
  Mac `CODE(8)+0x1d7e` dispatches event 0x50 to `+0x246c`, which
  searches live 12-byte viewport targets at `A5-0x2f72` and branches on
  target kind 1–3 when the hand is empty. SKProject `c_gui_vp.cpp:3816`
  builds item zones from the drawn `dm2_image2.rect`, and
  `c_events.cpp:973` removes the chosen tile record before taking it into
  the hand. Retail Mac `CODE(8)+0x2838` handles an occupied hand through
  placement rect IDs `0x2f8`–`0x2fb`; `CODE(9)+0x02d8` resolves them from
  a dynamic tree at `A5-0x662`. The Mac RAW4 FC0D graph now expands their
  ordinary viewport-local boxes to `(24,115,88,21)`, `(112,115,88,21)`,
  `(112,89,72,26)`, and `(40,89,72,26)`. A retail-media diagnostic at
  map 9 (1,7) facing north verifies DB10 `0x2831` pickup and placement
  through a source rectangle onto the front tile, then redraw and repick.
  Reach an item through normal New Game movement before calling the
  gameplay exchange complete. Other live
  Mac clipping states also need source receipts before using these boxes.
  The corrected original-media census places DB10 `0x2831` on map 9
  (1,6), directly ahead of a diagnostic pose at (1,7) facing north. Its category
  `0x15`, type `0x2c`, field-0 image now reaches the M11 frame as one drawn
  item through source-gated placement. A corrected-map pointer receipt
  verifies opaque pickup. The original Mac graph contains linked DB10 records
  on map 10 (4,9) and map 15 (10,6). The indoor
  map-10 viewport now draws all five linked DB10 records with source draw
  slots. The outdoor map-15 viewport also draws both linked DB10 records.
  A corrected pointer click from map 10 (4,8,south) verifies linked
  `0xe813` removal while preserving the remaining chain.
  Prove pointer pickup and placement
  for linked DB5–DB9, and the normal gameplay route to the later-map items.
- For the Japanese FM Towns edition, pair one original-emulator session with
  Firestaff at the same startup checkpoints. The retained original trace
  proves pre-title → FTL → castle title → emulator-directed input → first
  dungeon, but its nominal menu checkpoint was still title animation and it
  has no valid audio receipt. Obtain a source-owned menu/loading/HUD trace,
  VRTC/CRTC palette/register receipts, and a same-state Firestaff comparison
  before correcting or claiming parity for the reported palette, missing-menu
  and post-New-Game dungeon defects. FM Towns U4 plane indices now retain their
  authenticated physical-palette binding; the local gameplay CTest passes its
  active palette, frame-admission and HUD-plan checks. Do not use Firestaff's
  own decoder output as the expected original framebuffer.
  The authenticated `SKULL.EXP` P3 entry at `0x5741c` now has a reproducible
  static disassembly. The entry stub returns to `0x57423`, which calls the
  `0x1dfd4` dispatcher and then the DOS exit wrapper. The dispatcher loops
  through `0x1dd24` and `0x19cdc`, but these addresses remain unnamed and are
  not proven to own title/menu dispatch. Bind symbols or capture an original
  runtime trace before assigning menu/input semantics. See
  `parity-evidence/dm2_fmtowns_p3_entry_disassembly.md`.
  The live unselected-party squad route (`curacthero == 0`) now binds source
  hero position, HP, hand cooldown and sleeping state to
  `INTERFACE_GENERAL/4` fields 6/8 and leader-dependent 10–13. Icon destinations
  use the Towns RAW4 `QUERY_BLIT_RECT` entries `0x57`–`0x5a` and `0x53`–`0x56`;
  formation wells use expanded RAW4 rects `0x4f`–`0x52` and source black from
  `COLOR_BLACK`. The icon blits preserve source color key 4, mirroring, and
  gray-overlay states. This supports only the live `curacthero == 0` squad
  route. The selected-hero panel and remaining Towns HUD chrome still need
  separate source evidence and implementation; this route does not establish full HUD
  parity.
- Capture an original PC-DOS `SKSAVE1` WIELD input-to-CD/RAM trace with a
  valid encounter, weapon choice, command arguments and RNG timing, then
  bind the remaining WIELD fallback/luck and creature-drop route to that
  trace. Do not replace it with a generated weapon, creature, save or combat
  result; keep the creature-drop gate closed until the original interaction
  identifies a valid route.
- Bind renderer/HUD V2.2 material, clipping and outdoor routes to original
  GDAT/capture evidence; synthetic V2.2 art is allowed only as a fixture.

2026-10-15 menu ownership audit: the selected loose-file issue was reproduced
and fixed on 2026-10-25 (see the verified result above). A dedicated DOS
English/French menu-ownership regression now exercises that result independently
of the four-platform loose-owner matrix. Native display and input parity remain
open beyond this SDL dummy startup check.
The four-platform loose-owner matrix now uses the authenticated extracted
Macintosh DMFiles pair when present; its original-media run passes locally
(DONE-dm2.md). Native display, physical input and complete gameplay parity
remain open for all four editions.
2026-10-26 FM Towns squad HUD: SKProject's
`SKWINSPX/src/v4/skguidrw.cpp::DRAW_SQUAD_POS_INTERFACE` draws the F5
formation background and overlays champion icons without clearing each
formation rectangle. Firestaff had been filling each occupied formation
rectangle with palette index 0 before drawing the icons, which erased parts
of F5. The Towns formation command remains as an authenticated layout receipt
but no longer paints pixels. The real-media gameplay test still needs a
pixel-level regression assertion for preserving F5 under the icon masks; this
change alone does not establish full DM2 FM Towns HUD or viewport parity.

2026-10-26 FM Towns dungeon lighting palette: the renderer now selects the
original GRAPHICSSET PAL_IRGB stripe indexed by the authenticated M11 frame's
c_light receipt (0..5), instead of always presenting stripe zero. The
real-media test compares all six decoded stripes with the original 384-byte
palette and verifies the presented row matches the active c_light level. The
authentic Towns M11 New Game handoff passes. HUD geometry and source-frame
visual comparison remain open; this does not establish full FM Towns HUD or
viewport parity.

2026-10-26 FM Towns living squad figures: the active
`DRAW_SQUAD_POS_INTERFACE` route now binds one
`INTERFACE_GENERAL/6/<party-slot>` U4 sprite sheet per living champion, crops
the source-relative facing frame, and draws it over the F5 formation and the
earlier spell/status icons at the authentic `QUERY_BLIT_RECT` for
`0x53 + relative_position`. SKProject's
`SKWINSPX/src/v4/skguidrw.cpp::DRAW_SQUAD_POS_INTERFACE` and
`SKWINSPX/src/v4/skcore.cpp::QUERY_GDAT_SQUAD_ICON` establish party-slot
lookup, four normal facing frames, and source color key 2. The command uses the
local GDAT palette and retains the expanded formation receipt as its layout
identity; the four-frame crop and index-2 transparency are checked against
original FM Towns media. The installed HME-242 media has the 136x17 sheet only
for party slot 0; slots 1–3 fall back in SKProject to
`MISCELLANEOUS/254/IMG/254`, whose image is 31x31. SKProject then applies
4bpp source offsets 0, 17, 34, or 51 with a 16-byte row pitch and key 2. Since
those offsets exceed the fallback width and the original temporary packed
buffer's padding nibble is not source-initialized, Firestaff omits only those
unverified fallback figure crops while preserving the rest of the squad HUD.
For party slot 0, `skspell.cpp` now supplies the Towns-only spell-3 transaction:
it queues the source 0x47 timer at `(power + 1) * 32` ticks, updates the shared
`savegames1.b_02` count atomically with mana/rune consumption, and the existing
0x47 event path decrements that count on expiry. The M11 HUD receives this
source-bound count and chooses the four authentic alternate frames. A focused
HME-242 real-media test casts the spell in the live Towns session, verifies the
count transition, then advances the authentic runtime until the timer expires
and verifies restoration. Non-Towns runtime casting remains fail-closed. This
does not resolve missing party-slot sheets 1–3: SKProject's 31x31 generic
fallback cannot safely supply the 34/51-pixel source offsets, so those figure
crops remain omitted until authentic pixel ownership is proven. Selected-hero
overlays, full-screen visual comparison, and original-emulator HUD capture
remain open; this does not establish full FM Towns HUD or viewport parity.

2026-10-26 SKProject source comparison: `skguivwp.cpp::DM2_DRAW_DUNGEON_TILES`
walks the 20 `table1d7029` cells, but calls `DM2_DRAW_STATIC_OBJECT` only when
the terrain branch sets `skip00964`: tile types 1–5, 16, 18, and 19 (with
`table1d6dd3` also excluding source cells 9 and 10, and the callee rejecting
cells above 15). The live missile snapshot plan applies both the source-cell
and tile-type filters before admitting a DB14 event. The center/player tile is a separate pass in
`DM2_DRAW_PLAYER_TILE`: it calls `DM2_DRAW_PIT_ROOF(0)`, then
`DM2_DRAW_STATIC_OBJECT(0, 0x1ffffff, 0)`, and only afterward draws the
teleporter/rain/external-tile overlays. The center pass is therefore not a
21st entry in `table1d7029`; a future live DB14 snapshot must query it as a
separate cell to preserve that source order. The current plan records source
ownership/order only; it does not yet emit pixels or model creature-success
replay, so visual parity is not claimed.

Within `DM2_DRAW_STATIC_OBJECT`, source draw-slot order is selected by
`table1d6afe[cell]` (positive: `table1d6da1`; zero:
`table1d6dba`; negative: `table1d6d88`). For each enabled slot, the source
draws the floor item, then the creature. Only when the creature draw succeeds
does it replay up to seven prior missile-mask slots, from oldest to newest,
then it checks and draws the current slot's missile. Both paths call
`DM2_DRAW_FLYING_ITEM`, which re-queries the DB14's 5x5 position and timer
`wvalueB`; it is not a pass over the legacy Firestaff projectile drain.
Firestaff's current combined item/creature receipt has no DB14 events or
creature-success replay events, and its later `dm2_v1_render_projectiles`
pass cannot reproduce these occlusion points. The active timer receipt now
decodes `ticks_and_map` and packed `wvalueB` coordinates, and the HME-242
real-media test confirms that the live Fireball is reachable from the active
G1 tile chain at that timer-owned map position. A runtime API now snapshots
caller-ordered visible cells from the active record-pool owner and joins each
DB14 to its live timer receipt when available. The viewport now collects
those live snapshots from the in-bounds `table1d7029` static-object cells and
queries the center/player cell separately at the final source pass; it orders
the resulting receipt by source pass, display slot and chain order. The HME-242
real-media test verifies that the live Fireball enters the center-cell call
schedule. The schedule does not consume pixels. Next, bind TEMP_PICST
placement/frame selection and ordinary flying-item materials to their proven
destination transforms before drawing.

2026-10-31 skproject class-4 light roots: Rechecked `c_gui_vp.cpp:2672-2707`, `c_querydb.cpp:3296-3700`, and `c_light.cpp:231-435`. The side-mismatch route invokes `query_0cee_1a46`, whose side-decoration writes do not change the three summary fields consumed by the light calculation. Firestaff now admits class-0..3 adjacent roots only after a complete bounded record-list walk validates every record and end marker; higher classes preserve the query's source early return. The focused `dm2_v1_light_ops` test passes for a valid DB3 root and rejects an unresolved root. This closes the class-0..3 light-input admission gap only; full side-decoration query behavior, actuator animation, and platform/runtime coverage remain open.

2026-10-31/2026-11-01 skproject `ACTIVATE_ACTION_HAND` and
`CHANGE_PLAYER_POS`: the live DM2 click bridge routes source hand events
116-123 by resolving their party-relative screen positions through current
party direction and formation (`GET_PLAYER_AT_POSITION`), then calls
`dm2_v1_IS_ITEM_HAND_ACTIVABLE` against that champion's source hand record,
source-endian DB9/DB14 chains, boot GDAT loader, and mounted CMDSTR entries.
The runtime hand owner also blocks an active hand cooldown and clears the
source magical-map rune mask on selection. It preserves the separate
`v1e0b4e` composed-cost accumulator, which the source hand-selection code
does not reset. M11 now routes formation events 125-129 to
the runtime-owned two-stage formation model. It retains source pending slots
0..4, performs rotated occupied-slot swaps or empty-slot moves, preserves the
high-bit direction rule, and synchronizes party/snapshot state. Both hand
activation and the separate M11 spell-champion bridge invoke the source
conditional high-bit recompute path. The original platform cursor-icon
painting/feedback, transient UI consumers, and non-M11 platform/edition routes
remain open, so both function families stay partial.

2026-11-01 skproject `SET_SPELLING_CHAMPION` variants: DOS and SPX v4/v5 all
select a live champion, enter source spell mode, clear the magical-map flags,
recompute any pending squad position, and refresh the right panel. Firestaff's
`M11_GameView_OpenSpellPanel` selects the DM2 runtime champion and restores
its rune buffer into the separate M11 spell panel while preserving
`party.curactmode` as the active physical hand required by the cast owner. It
now invokes the source conditional high-bit `CHANGE_PLAYER_POS` recompute when
a formation drag is pending; transient source mode/map flags, cursor feedback,
and other platform routes remain open.
The M11 DM2 spell-panel path now enters `dm2_v1_runtime_enter_spell_mode`,
which publishes the selected champion, records the source spell-hand sentinel
and panel-refresh flag, clears the source magical-map rune mask, leaves the
separate `v1e0b4e` composed-cost accumulator untouched, and recomputes a
pending formation drag. The source sentinel is represented
separately from Firestaff's physical active hand, which its cast transaction
still consumes. The v5 source command-mask/rune-selection flow is not yet
equivalent to the panel's stored hero rune sequence. Cursor feedback and non-M11 platform routes remain open.
Keep the DOS, SPX v4, and SPX v5 source rows partial.

2026-11-01 skproject `ACTUATE_PITFALL`: the live class-2 timer owner now
resolves ActionType 2 from tile bit 3, applies source close semantics by
clearing bit 3, and always dispatches the original timer through the
transactional `FLOOR_MECHA` owner. It restores the original tile if that
downstream owner rejects. Opening under the party, a creature or items now
moves them (see "Remaining work after the 2026-12 audit" for the limits). GAME_LOAD remains limited to its
admitted DB2-only floor chain. The source-matched SPX v4, SPX v5 and DOS rows
remain partial; other edition/platform coverage and full open behavior are
still required.

2026-11-01 skproject `ACTUATE_TELEPORTER`: the live class-5 timer owner now
validates the source DB1 tile root and its endian-aware flags before acting.
The DB1 disabled value (bits 1..2 both set) skips the tile mutation but still
dispatches `FLOOR_MECHA`; enabled action-1 and action-2-to-close clear tile bit
3 and transactionally dispatch the same floor owner. Opening under the party,
a creature or items now moves them. The GAME_LOAD
candidate covers only its already admitted DB2 floor subset; other source
editions and supported platform lanes remain partial.

2026-11-01 skproject `ACTUATE_TRICKWALL`: the live class-6 owner now resolves
action 2 from tile bit 2, sets the open bit, and closes only when the party is
elsewhere and any creature on the cell has AI flag `0x20`. A blocked close
requeues the source timer one tick later. Missing creature-AI evidence fails
closed. The cross-variant source comparison shows an additional deferred light
transaction: SKULLWIN `c_tim_proc.cpp:3946`, SPX v5 `sktimprc.cpp:3947`, and
DOS `dm2bya.cpp:4225` set `v1e0390.l_00` to 3 when the processed map is the
player map; SPX v4 `skevent.cpp:2563-2564` requests its player-map light check
after the action. The game loop consumes that request in `startend.cpp:880`
and runs `CHECK_RECOMPUTE_LIGHT` before the viewport draw. Firestaff has no
live trickwall-to-light-check handoff: its mode-8/mode-7 light walk and dynamic
light recompute are currently called by map-context refresh, and dynamic
recompute is admitted only for the verified FMT-JA lane. SPX v4 additionally
queues open/close sounds only when the tile actually changes on the player map
(`skevent.cpp:2553-2560`); that effect is also unbound. Keep all source rows
partial until these effects have live owners and platform-specific evidence.
The light-walk LFSR itself now carries source `v1d62ec` between accepted passes:
source initializes it to 1 (`SKULLWIN/dm2data.cpp:1392`) and advances it in
`c_1c9a.cpp:9521-9540`; Firestaff had restarted each pass at 1. The runtime now
walks on a local copy of its persistent `light_walk_rng` and publishes the new
state only after the complete mode-8/mode-7 terminal receipt commits. This
closes RNG continuity for admitted passes, but it does not supply the missing
trickwall trigger, frame-order owner, full light recalculation, or platform
coverage; source feature parity remains partial.

2026-11-01 skproject `ADD_RUNE_TO_TAIL` variants: the rune cost tables and
mutation logic match the Firestaff runtime's indexed costs, mana deduction,
0x0800 hero flag, encoded rune append and terminator. SPX v5's
`table1d6797[encodedRune + 1]` address lands in row 4 of `table1d67e0`, whose
values are 8, 12, 16, 20, 24 and 28, matching SPX v4's explicit
`RunePowerMultiplicator`. The analogous DOS pointer expression remains
unreconciled at the address level. Keep DOS and SPX v4/v5 rows partial because
exact panel-refresh sequencing, DOS UI integration, assets and supported-
platform runtime evidence remain open; the multiplier uncertainty is resolved
for the SPX v5 variant.

2026-11-01 authentic DM2 platform debug follow-up on TRV2 at main
`1865e8ac`: the Amiga startup/render/input test passes with the installed
retail archive (SHA-256
`fb3bdcb19039f449389c5872aedcf08e53a1765ebd57fd72e60a1e50dbe74768`). Its
accepted first runtime frame reports 11 walls, 8 items, 10 complete HUD
commands, zero blocked materials and no fallbacks; the captured 320x200
surface passes the viewport, floor, status pane, squad and six movement-arrow
pixel gates, and the observed input matrix passes. The initial failure was a
test timing gap: scripted `wait:2000` began after the blocking 225-frame Amiga
intro and could not finish before the 90-second limit. The test now waits for
the source intro-completion signal before sending the menu click. `--debug` now labels this shared
title stream as `dm2-platform-intro` with owner `amiga-en` instead of calling it
FM Towns. This is SDL dummy-video evidence, not a native Mac Retina check.

The former FM Towns direct-CLI failure was a test-script timing error: a fixed
`wait:10` elapsed while the title owned the startup loop, so both clicks were
consumed before the New Game menu could receive them. The scripts now use the
existing `wait-dm2-title` condition. On the local macOS host, the complete
authentic FM Towns test passed AUTO selection, saved-preference override,
start-menu discovery, mixed-edition selection with authentic DOS/Amiga/Mac/
Towns archives, direct CLI and M12 launch, first-champion runtime, and the
320x200 viewport/HUD screenshot gates. The presented menu matches the
independently decoded original TITLE/0/4 RGB digest
`367b54aa92b46d6e`. The expanded `--debug` test records every one of the 224
nonterminal TWANIM frames and frame-225 completion in 26,205 ms on that host.
The 26,205 ms trace and SDL dummy-video captures verify source timing and
software composition; they do not verify native display cadence or Retina
presentation.

The authentic Amiga test also passed after switching to `wait-dm2-title`:
start-menu selection, the first accepted runtime frame, viewport/floor/status/
squad/panel pixel gates, the complete observed input matrix, ten complete HUD
commands and the source-owned status-pane asset. Its SDL dummy-video capture
is not a native Amiga or physical-display comparison. The startup trace
records frame 225 complete at 31,147 ms on this local macOS host; the earlier
TRV2 run independently passed before the wait-token change. The authentic
French DOS test also passed its no-game M12 picker, first runtime frame and
direct-CLI first movement. Finally, the extracted original Macintosh English
test passed direct CLI, selected-game M12, and no-game M12 routes using the
original `Graphics.dat`, `Dungeon.dat`, and `Title.MooV` files. These captures
exercise DOS English/French, Macintosh English, FM Towns Japanese, and Amiga
English with original media. They do not establish physical input/display
parity or full campaign parity for any edition.


2026-11-01 skproject `ADD_ITEM_CHARGE` DOS and SPX v4/v5 variants: all three
active definitions use the same DB5 weapon (bits 10..13, max 15), DB6 cloth
(bits 9..12, max 15) and DB10 miscellaneous-item (bits 14..15, max 3) charge
fields, clamp `charge + delta`, preserve unrelated bits, and return the updated
charge. The existing shared Firestaff helper and item-charge boundary
regression implement this mutation. All source rows remain partial pending
supported DOS, Amiga, FM Towns and Macintosh runtime-owner evidence.

2026-11-01 skproject cache hash source comparison:
`ADD_CACHE_HASH` matches sorted lookup, duplicate cache-index selection and insertion ordering in Firestaff’s bounded state helper. SPX v4 and the older SKWIN source also run cache-maintenance when the game tick changes and touch/retrieve the mement entry on duplicate hits. Those effects and per-platform runtime cache ownership remain open; the source row is PARTIAL.

2026-11-02 skproject UI-event variant comparison:
`SKW_ADJUST_UI_EVENT` (DOS), `ADJUST_UI_EVENT` (SPX v4), and `ADJUST_UI_EVENT` (SKWIN) map 0x5f-0x62 as spell/leader panel clicks; SPX v5 and SKULLWIN map 95-98 as movement arrows. Firestaff now models DOS's handcooldown[2] gate separately from the SPX-v4/SKWIN b44 leader gate; the spell triangle is handled independently of b44. Production M11 routes hand-action events 116-123 but does not route events 95-98 or 16-19 through a complete source dispatcher. DOS, SPX-v4, SKWIN and non-M11 event ownership, exact v4 cooldown indexing, panel/cursor behavior and supported platform routes remain partial.

2026-11-01 skproject temporary-cache lifecycle comparison:
SPX v4 and SKWIN `GET_TEMP_CACHE_HASH` advance the source counter per collision probe, while Firestaff uses a local probe and only advances once after allocation. `FREE_TEMP_CACHE_INDEX` frees the cache entry when no mement is attached before the no-op indexed-mement release. Firestaff now models that branch with a cache-free receipt; live cache ownership remains open. The active SPX-v4 cache functions and older SKWIN dispositions remain partial pending runtime ownership.


2026-11-01 skproject `ANIMATE_CREATURE` runtime dispatch review:
The DOS, SPX v4, and SPX v5 source functions find the creature at the requested map tile, conditionally allocate CAII, prepare local creature state, and invoke one of two AI routines when thinking state exists. DOS always releases the prepared context after preparation, while SPX v4/v5 release it inside the thinking-state branch. Firestaff’s previously mapped `dm2_v1_animate_creature` only advances a bounded animation-frame counter; it does not implement these source operations or have a production timer/AI owner. All three active variants and the older SKULLWIN named-symbol row are partial. The open backlog is 3,964 rows (3,585 unreviewed, 377 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_blit_hline` review:
`driver_blit_hline` copies exactly `numpixels` contiguous bytes between the currently selected bitmap pointers at source/destination offsets; `driver_blit` uses it for each unmasked rectangle row. Firestaff exposes an MBlitter rectangle callback for its DM2 backbuffer, but no DOS offset-based row primitive or supported DOS framebuffer owner is established. The M11 hline helper writes a solid color and is not equivalent. Keep the DOS function partial. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_blit_hline_masked` review:
The DOS row helper advances source and destination for every pixel, copying only source bytes different from the transparent mask. Firestaff’s 8bpp `dm2_v1_blit_blitline_88_masked` matches that pixel operation, but remains part of the SKWIN/SPX blitter and is not wired into the DOS driver bitmap/offset owner. Keep this variant partial. The open backlog remains 3,964 rows (3,585 unreviewed, 377 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_blit` review:
The DOS rectangle blitter installs source/destination bitmap pointers, rejects nonpositive extents, waits for drawing and disables video when targeting DMSCREEN, computes row offsets from source/destination strides, then dispatches plain or masked row copies before reenabling video. Firestaff has format-aware 4/8bpp blitters and backbuffer rectangle callbacks, but no DOS driver-global/stride owner or matching screen synchronization route. Keep DOS parity partial. The open backlog remains 3,964 rows (3,585 unreviewed, 377 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX-v5 vertical-sync functions:
DOS `driver_vsync` calls a host wait function for fade timing; Firestaff has configurable SDL renderer VSync and presents in the main loop but no active DM2 per-call wait callback, so that driver function remains partial. SPX v5 `wait_for_vsync` only increments `vsynccounter`, rather than waiting for display hardware; Firestaff’s `dm2_v1_skproject_wait_for_vsync` increments the caller-owned counter and matches that function’s body. Caller scheduling is still audited separately. The open backlog is 3,964 rows (3,585 unreviewed, 377 partial, 2 partial source-owner rows).


2026-11-01 skproject DM2 halftone bounds review:
DOS `driver_showscreenrectdisabled`, SKULLWIN `DM2_FILL_HALFTONE_RECTV`, and SPX v5 `DM2_FILL_HALFTONE_RECTV` iterate only while x < rect.x+rect.w-1 and y < rect.y+rect.h-1, while SKWIN/SPX v4 IBMIO halftone loops include the final row and column. Firestaff previously used the full-rectangle helper for all three; it now retains that helper for SKWIN/SPX v4 and adds source-specific exclusive-bounds vector/index helpers for SKULLWIN and SPX v5. The DOS pixel region is mapped but its DMSCREEN driver owner remains partial. The open backlog is 3,964 rows (3,585 unreviewed, 366 partial, and 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX-v5 `driver_setcolors` review:
Both sources convert 256 RGB triplets, write 1000 palette levels from 0/1000 through 999/1000, then wait for vsync after each palette write. Firestaff previously used 1/1000 through 1000/1000 and waited before writing; its shared helper now matches the source step range/order and fails closed unless both screen-color and wait callbacks exist. The DOS and SPX-v5 runtime palette owners are not bound, so both rows remain partial. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX-v5 alpha-palette conversion:
Both source variants skip each alpha byte, shift the 256 RGB triplets right by two into DMPAL, and invoke `driver_setcolors` only when immediate colors are enabled. Firestaff’s converter matches the byte transformation and conditional fade call, but no DOS or SPX-v5 runtime DMPAL/palette owner is established. Both source rows remain partial. The open backlog is 3,964 rows (3,585 unreviewed, 377 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX-v5 palette-set dispatch:
DOS and SPX v5 mode 0 backs up the current palette, fades factors 1000/1000 down through 1/1000, and waits twice after each step; mode 1 restores via `driver_setcolors`; other byte modes do not restore and clear the immediate-colors flag. Firestaff now truncates the mode to signed byte, preserves the two-mode dispatch and two-vsync fade order, and fails closed without the palette state/callbacks. Its native DOS/SPX screen-palette owners remain unbound, so DOS, SPX v5 and the older SKULLWIN row are partial. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_init` review:
The source assigns `DMSCREEN` and initializes graphics flags, mouse geometry/background, click and mouse queues, cursor state, keyboard queue, transfer map and related driver globals. Firestaff has separate bounded mouse, cursor and keyboard initializers, but no unified DOS driver-state owner or mouse-background framebuffer binding. Treat those components as partial counterparts and keep DOS `driver_init` partial until all source fields and runtime ownership are accounted for. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject screen-row blit review:
DOS `driver_blitfromscreen` and SPX v5/SKULLWIN `blit_within_screen` copy `rect.w` bytes per 320-byte row from `(wi-yofs)` to `wi`, over `rect.y+yofs` through `rect.y+rect.h-1`. Firestaff `dm2_v1_blit_within_screen` matches the pixel operation; the DOS driver-interface/DMSCREEN owner and SPX-v5 live screen callback remain unbound, so those active rows stay partial. Correct the older SKULLWIN mapping to this helper. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject stretched-blit review:
DOS `driver_stretched_hblit` and SPX v5 `c_mblitter::blit_hline_stretched` repeat the same 14 groups, expanding 13 source pixels to 16 destination pixels. Firestaff now exposes a bounds-checked helper with the exact 182-byte input/224-byte output pattern. DOS global bitmap routing and the SPX-v5 MBlitter binding remain open, so both primitive rows stay partial. SPX v5 `_specialblit` is also partial: Firestaff still uses `rect.h`/centered variable-width callback rows rather than the source's fixed 136-row offset sequence, and does not block/unblock mouse input around the operation. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_memcpy` review:
`driver_memcpy` directly invokes `memcpy(dest, src, bytes)` with no additional behavior. Firestaff’s matching source-row copy uses the same C11 primitive with equivalent pointer and length roles, so this low-level copy function is IMPLEMENTED_PARITY; bounds and DOS driver-pointer ownership remain separate partial functions. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_blockmouseinput` review:
The DOS CLI macro is empty, so this function only increments the signed 16-bit blocked-input counter. Firestaff’s `dm2_v1_tmouse_block_mouse_input` performs the same increment and the event-queue path checks that counter. Mark the counter primitive implemented parity; DOS interrupt integration remains a separate platform concern. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_execmousefifo` review:
The Firestaff Tmouse interpreter drains mouse records and dispatches button transitions, but its previous-button state is a static local that initialization cannot reset. DOS `driver_init` resets the corresponding `DRVW_oldmb`; DOS `driver_execmousefifo` also decrements the blocked-input counter after draining. Those DOS-specific reset/unblock semantics and runtime ownership are missing, so the row remains partial. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_setmousecaptured` review:
The DOS function only increments its signed 16-bit capture counter because its CLI macro is disabled. Firestaff's Tmouse command 5 performs the same counter increment. Mark the counter operation implemented parity; DOS driver-interface routing remains separate. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_setmouse` review:
Both DOS and Firestaff decrement the mouse-capture counter and request a pointer warp by (+5,+15) on release. DOS gates the warp through `DRVb_enablesetmouse`; Firestaff's command-2 path has no corresponding flag and always invokes the optional pointer callback. Keep the source function partial pending that conditional owner behavior. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_init_clickhandler` review:
The active source sets `DRVW_clickhandler_installed` to 1; its old far-pointer installation code is disabled. Firestaff has a click-event callback route but no equivalent installed-state flag or source gate, so the DOS entry remains partial. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_mouseint_T1` review:
The source masks button bits, honors captured coordinates, dispatches synchronously when unblocked/non-reentrant, queues otherwise, drops on overflow, and coalesces the pending tail for unchanged button state. Firestaff's SPX input handler rejects blocked input and lacks the DOS direct-dispatch/reentry/coalescing behavior. The DOS handler remains partial. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_showmouse` review:
On the visible transition 1-to-0, DOS blocks mouse input, draws the software cursor, records the shown coordinates, then drains the FIFO and unblocks. Firestaff's show operation queues Tmouse command 1 and delegates drawing/input processing to separate paths, with no DOS mouse-background framebuffer owner. Keep the source driver partial. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_hidemouse` review:
On the 0-to-1 visibility transition, DOS blocks input, restores the saved software-cursor background rectangle, and drains/unblocks the FIFO. Firestaff hide only increments its invisibility counter and has no DOS framebuffer restore owner or matching FIFO flush. Keep the DOS driver partial. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_setcursorparams` review:
Firestaff's cursor conversion matches DOS 4bpp nibble extraction, even-width row stride, palette conversion, mask lookup and signed-byte descriptor fields. DOS non-4bpp mode copies one byte beyond w*h; it also blocks input and drains the FIFO, unlike the bounded cursor helper. Keep the DOS route partial. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_setcindex` review:
The DOS function blocks input, assigns the requested cursor index, redraws the clipped cursor when background restoration is pending, then drains/unblocks the FIFO. Firestaff has no general DOS cursor-index setter, restore-pending counter, or clipped framebuffer redraw owner; its cursor changes occur through narrower Tmouse commands/hit tests. Keep the source row partial. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_setrect2` review:
DOS safely disables rect2 while replacing its bounds and entry mask, re-enables it, then drains the mouse FIFO. Firestaff has rect2 storage but no setter or hit-test consumer for its bounds/mask. Keep the DOS setter partial pending complete state and call-path behavior. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_copymouseentry` review:
Firestaff can copy the current entry x/y/button tuple. DOS's alternate `source=1` branch copies delta x/y plus `cursorh`; those values and the selector are absent from Firestaff Tmouse state. Keep this two-mode source function partial. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_timerint_T1` review:
The active handler queues DOS INT 2Dh every fourth tick while timer and interrupt gates are enabled; its hardware 8253 programming is disabled in the source. Firestaff's host scheduler has no matching DOS timer gates or queued INT 2Dh route. Keep the source row partial. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_getfilename` review:
The source uses an undocumented DOS `SYS_findfirst`/transfer-address contract and copies an 8.3-style name from offset 8 while skipping spaces and periods. Firestaff has no equivalent DOS owner, and the source itself labels the operation unknown. Keep this platform row partial until its caller contract and applicable runtime behavior are understood. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_execmouseclick` review:
The source serializes shared mouse-entry updates, calls the thread-safe `queue_int2e` dispatcher, and returns its status. Firestaff has Tmouse event callbacks with comparable coordinate/button routing but no DOS shared-entry adapter, cross-thread semaphore, or integer dispatcher-result contract. Keep the DOS wrapper partial. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `driver_userint` review:
The DOS callback ABI dispatches low-byte and bit-0x100 command spaces through a shared interface buffer, covering mouse, keyboard, cursor, palette, screen/blit, and transfer-map operations. Firestaff has separate underlying helpers but no matching command-number ABI, interface buffer, or complete dispatcher, and some source commands are unresolved. The DOS platform dispatcher remains partial. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS `SKW_44c8_2351` stretch review:
The DOS 8bpp stretch variant initializes each source row at `vw_18 * width`, while SKULLWIN and Firestaff add the ratio high byte (`vw_04 >> 8`) before fixed-point stepping. That changes first-pixel selection for non-integral horizontal ratios. The Firestaff helper follows SKULLWIN, not the DOS body, and no DOS picture-blit owner is bound; keep the DOS source row partial. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX v5 `FSUBSAVE` review:
DOS and SPX v5 share failure-file close/delete and error display, release the three optional save buffers, fill orphan CAII, conditionally end the game, restore event state, and show the mouse. Firestaff models the save serialization and has the CAII map walker, but no unified caller-bound finalizer owns partial-file rollback, temporary-buffer cleanup, game-end policy, event unblocking, and platform mouse/UI restoration. The SKULLWIN body matches this cleanup core; DOS and SPX wrappers differ. Keep the platform rows partial. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX v5 `2066_062b` review:
The DOS, SPX v5 and SKULLWIN sources decode a 10-bit possession continuation only for DB9 and DB14 records, apply 0x1000/0x2400 type markers, and consume no bits for other record types. Firestaff’s helper matches the type gates and marker values and is bound into staged save/load after map chains and before timer reconstruction. Both active DOS and SPX v5 source rows are implemented parity. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX v5 `2066_0b44` review:
Both sources walk timers in order and serialize valueB as a record chain only for timer types 0x3c/0x3d, aborting on the first writer failure. Firestaff performs that filter and write at the start of `dm2_v1_store_extra_dungeon_data`; its save orchestrator stops before map serialization when the writer fails. Mark both active variants implemented parity. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX v5 `2066_197c` review:
The sources read one non-following valueB record chain for each timer type 0x3c/0x3d, reject when savegamew7 is zero, and initialize the timer owner to OBJECT_END_MARKER before the read. Firestaff applies the same timer filter, gate, marker and reader flags in the staged record-pool load before map chains; it publishes the owner only after successful parsing and rejects the transaction on error. Mark both active variants implemented parity. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX v5 `COMPACT_TIMERLIST` review:
Firestaff has the same copy-next-nonempty and clear-source primitive, but no save orchestrator calls it. Both source variants sort timers and run `3a15_020f` after compaction; Firestaff sort/rearrange ownership is currently load-side. The inner scan relies on a valid empty-tail sentinel and is not count-bounded in either source or Firestaff helper. Keep both active rows partial pending caller binding and domain validation. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX v5 `GAME_LOAD` review:
Firestaff restores the authenticated SKSAVE data through a staged record-pool/world candidate, preserving source order for records, timers, maps and possession links. The DOS/SPX top-level functions also own file selection/open fallback, resume/new-dungeon mode branches, dialogue/error codes, file-handle cleanup, and final event/UI/exit ordering; those are not bound as one source-equivalent Firestaff entry route. Keep both active platform variants partial pending full entry-flow and platform media ownership. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX v5 `GAME_SAVE_MENU` review:
Firestaff has a source-ordered save serializer and a generic input callback, but no runtime owner binds them into the source menu/file transaction. DOS and SPX v5 own slot selection, backup rename/create/open, carried header, save admission/state changes, serializer execution and FSUBSAVE rollback/resource/UI cleanup. Their platform-specific event, cursor and error-code behavior also differs. Keep both active variants partial until the full menu-to-file save path is connected. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX v4/v5 `LOAD_NEW_DUNGEON` review:
Firestaff has a source-shaped atomic DUNGEON reload that rechecks the selected asset, clears prior party/leader ownership and applies the parsed start pose. DOS/SPX v5 select alternate dungeon files from savegamew1; SPX v4 has dungeonB/default and custom-filename variants. Those source file-choice/fallback and active-handle routes are absent from Firestaff. Keep the DOS, SPX v4 current/original, and SPX v5 rows partial until each edition/platform selection path is bound. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX v4/v5 `PROCEED_GLOBAL_EFFECT_TIMERS` review:
Firestaff stages the DOS/SPX v5 post-load timer effects 0x0e, 0x46, 0x47, 0x48 and 0x4b into the save-load candidate, with rollback if an unsupported effect cannot be applied. The source also recalculates party weight, which the candidate cannot do without active party/eventqueue/hand state. SPX v4 additionally has conditional 0x49 SeeThruWalls handling and a different 0x4b poison effect. Mark all three platform variants partial; full runtime and edition parity remain open. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX v5 `SUPPRESS_INIT` review:
Firestaff initializes isolated bit-reader/writer contexts with zero pending byte/bit state. The save orchestrator initializes once before the ordered compressed sections; the staged loader initializes its reader at the encoded offset, retaining carry between sections without stale state crossing operations. This matches DOS and SPX v5 reset semantics. Mark both source rows implemented parity; SPX v4 has no matching standalone definition and its save/load route remains open. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX v5 `SUPPRESS_READER`, `SUPPRESS_WRITER`, and `SUPPRESS_FLUSH` review:
Firestaff reproduces MSB-first masked bit reads/writes, carry between fields/sections, preservation of unmasked record and tile bytes, zero-fill reads, underflow/capacity errors, and zero-padded final-byte flush. Its staged load and ordered save owners bind the primitives to the source stream. The source selected-bit accounting field has no consumers. Mark the six DOS/SPX v5 primitive rows implemented parity; top-level file/menu/UI routes remain open. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX v4/v5 `READ_1BIT` and `WRITE_1BIT` review:
All three indexed DOS/SPX reader/writer variants mask or decode the low bit through the shared stateful SUPPRESS stream; Firestaff’s one-bit helpers preserve the 0x01 source mask, cross-call carry, zero-fill read and output/read error propagation. SPX v4 `READ_1BIT` in skcore.cpp was missing from the active-source inventory; add the source definition and mark all six indexed wrappers implemented parity. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX v4/v5 `SKLOAD_READ`/`SKSAVE_WRITE` review:
The source wrappers transfer the requested byte count through the active save file handle and preserve version-specific zero-length and return-status behavior. Firestaff reads complete save files into memory and writes a serialized payload through path-level atomic replacement; it has no corresponding current-handle cursor and per-call read/write adapter. Mark the six DOS, SPX v4, and SPX v5 wrappers partial; the higher-level save parser and serializer remain reviewed separately. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX v5 `WRITE_POSSESSION_INDICES` review:
Both variants walk the ordered savegamep3 links, emit the 10-bit v1e08e4/v1e08f0 continuation for DB9/DB14 only, and abort on SUPPRESS write failure. Firestaff preserves source order and filters but its unresolved eligible-link case previously skipped the continuation; the helper now fails closed. The save orchestrator has no production runtime caller, so both source rows remain partial pending active save-owner/platform binding. Open backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


### Record-chain checkcode restore review (2026-11-01)

DOS `SKW_READ_RECORD_CHECKCODE` and SPX v5 `DM2_READ_RECORD_CHECKCODE` are now marked implemented parity at the chain-decoding function level. Firestaff’s staged decoder matches continuation/type/direction fields, per-database record masks, recursive possession and timer chains, and fail-closed stream/owner handling. This does not close the outer file selection or UI entry functions. SPX v4 `READ_RECORD_CHECKCODE` is added to the inventory and remains partial: its `ADD_MINION_ASSOC` calls rebuild temporary DB9 container and DB14 missile associations that Firestaff does not currently reconstruct; its inventory, timer, and map-root caller routes also lack v4 binding. Current generated backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject SPX v4 `AJ32`: implemented the debug-only integer adjustment used by `ValidateMements` output. It subtracts 8 under `__LINUX__` and otherwise returns its argument unchanged. This closes the helper definition only; MEMENT buffer allocation, validation, and cache ownership remain separate open functions. Current generated backlog: 3,962 rows (3,579 unreviewed, 381 partial, 2 partial source-owner rows).


2026-11-01 skproject DOS/SPX-v4/SPX-v5 `ALLOC_CAII_TO_CREATURE`: reviewed all three active definitions against Firestaff’s bounded CAII allocator. The free-slot allocation and base initialization have a counterpart, but table-full recycling fails closed; source local-creature-variable, v4 think-flush/queue and AI animation effects, and remaining spawn/map/platform callers are incomplete. Keep all three rows partial. The standalone `dm2_v1_runtime_alloc_caii_at` wrapper has no production caller. Current generated backlog remains open; recount with `python3 tools/symbol_backlog.py --game DM2 --reference skproject`.

2026-11-01 Amiga V1 chained-overlay follow-up: expanded `--debug` receipts on
the authentic Amiga English archive exposed a repeated first-frame rejection
at the entrance. `WALL_GFX/91` image field 1 resolves to raw 2590, whose
`dtRaw8/0/0/0` underlay is raw 2592; raw 2592 itself overlays raw 2591. The
previous decoder treated the immediate companion as a standalone C4 image and
failed at IMG3 command-read stage 735. The V5 decoder now resolves and
composes the complete underlay chain with a recursion bound. A real-media
Amiga regression pins the archive graphics MD5, image dimensions and complete
wall-material receipt, then decodes all 1,010 raw images linked by the Amiga
underlay table; the longest chain has three links and none fail. The same
table has no links in the supplied DOS English/French, Macintosh English or
FM Towns Japanese originals, so those editions do not take this Amiga overlay
path. The regression passes, as does the normal Amiga CLI/start-menu test; all
293 observed runtime render receipts are accepted with zero blocked materials
or fallback draws. The captured 320x200 image passes the existing
viewport/HUD region checks, but there is still no same-pose original Amiga
capture for pixel-parity review, so the reported visual mismatch remains open.


2026-11-02 skproject `ADD_ITEM_TO_PLAYER` DOS/SPX v4/v5: compared all three
implementations and their slot tables. They share the five source groups
(2..5, 10, type-5 hands, type-6 hands, 13..29) and first-fit/mode-0 behavior;
Firestaff has this slot policy in a new-game receipt plus a SPX-v4 compatibility
adapter. No live runtime owner binds it to cryocell revival/wall possessions.
Source leaves the object on the tile chain when it equips it, then later cuts
hero possessions from the tile during revival movement, so that owner must
coordinate inventory bonuses, tile-chain links, hero/session snapshot, and
platform dispatch. All DOS/SPX v4/v5 rows remain partial.


2026-11-02 skproject DOS/SPX v4/v5 food-value query review: all three
`QUERY_GDAT_FOOD_VALUE_FROM_RECORD` variants read DBSPEC field 3, but DOS
returns signed x16, SPX v4 returns U16 and SPX v5 preserves i32. Firestaff's
previous implementation did not define its declared public symbol; it now
exports that helper and edition-specific width wrappers. No production caller
binds the source record/GDAT owner or the supported platform routes, so all
three source rows remain partial.


2026-11-02 skproject DOS/SPX v4/v5 `QUERY_CMDSTR_TEXT`: Firestaff now
exports the previously missing generic repeated-key parser with source-width
wrappers. DOS and v4 preserve 16-bit result bits; v5 uses modulo-2^32
accumulation. Source key-table dispatch and production callers on supported
platforms remain open, so all three rows stay partial. The v4 method at
`sktext.cpp:755` was missing from the active-source inventory and is now
tracked as a separate location-specific row.


2026-11-02 skproject DOS/SPX v4/v5 `QUERY_CMDSTR_ENTRY`: Firestaff now
exports generic wrappers with the source argument ordering, key-table bound,
GDAT-text callback and matching 16-bit DOS/v4 or 32-bit v5 result width. The
v4 definition at `sktext.cpp:792` was also missing from the active-source
inventory and is now a location-specific row. Production caller and source
record/GDAT ownership on supported platforms remain open.


2026-11-02 skproject DOS/SPX v4/v5 `QUERY_CUR_CMDSTR_ENTRY`: the wrappers
read current category/index/field globals in edition-specific order, then
delegate to `QUERY_CMDSTR_ENTRY`. Firestaff has a receipt for an explicit
current-context tuple but no owner that reads the selected source globals; all
three rows remain partial until that state and production routes are bound.


2026-11-02 skproject UI-event protocol implementation:
`dm2_v1_skproject_adjust_ui_event_variant` now keeps the SPX v5/SKULLWIN
movement-arrow default and exposes separate DOS and SPX-v4/SKWIN
spell/leader variants. All variants split the source rectangle by its
diagonal. DOS gates the leader half with handcooldown[2]; SPX v4/SKWIN gate
that half with b44; spell-triangle clicks rewrite by subtracting 0x4f in both
families. Focused regression cases cover the different gates. This remains a
standalone helper: M11 has no source event route for 95-98/16-19, and platform
input dispatch, v4 hand cooldown indexing and cursor/panel effects remain
open. Keep all source rows `PARTIAL`.


2026-11-02 skproject `ANIMATE_CREATURE` callback owner:
Firestaff now exposes `dm2_v1_animate_creature_source` for DOS, SPX v4 and SPX
v5. It resolves the creature at the tile, performs the AI-spec/CAII allocation
gate, prepares local creature state with ID 0x21, selects AI_0806 or AI_071B
from the source direction flag, and preserves DOS/v5 unconditional cleanup
versus SPX-v4 cleanup under the thinking-state guard. The older frame-counter
helper remains separate. Production timer/AI callers, source-specific callback
bindings and supported-platform runtime evidence remain open; all source rows
stay `PARTIAL`.


2026-11-02 skproject `FREE_TEMP_CACHE_INDEX` no-mement branch:
Firestaff now calls the bounded `FREE_CACHE_INDEX` path when the indexed mement
lookup returns the source 0xffff sentinel, clearing the sorted hash entry and
releasing the cache slot before preserving the subsequent no-mement free as a
no-op. Attached-mement cleanup continues through the existing indexed-free
owner, which clears the cache link and recycles the mement. Runtime cache
ownership and platform/edition callers remain open; source rows stay `PARTIAL`.


2026-11-02 skproject `PROCEED_COMMAND_SLOT` edition route:
Firestaff now has an explicit `dm2_v1_runtime_proceed_hand_command_spx_v4`
entry point. It performs CMDSTR field-8 charge/depletion handling after each
non-cancel command and skips the DOS/SPX-v5 field-14 probability state. The
existing M11 event path remains on DOS/SPX-v5 semantics. `BootProfile.platform`
identifies original media, not SPX source-code family, so it is not used to
guess the variant. SPX-v4 input/panel ownership and an explicit source-family
caller remain open; all three source rows stay `PARTIAL`.


2026-11-02 skproject `PROCEED_XACT_84` variant audit correction:
The source variants do not share one consumability rule. DOS/SKULLWIN classify
several item groups, consume qualifying records, and otherwise use two RNG
gates before optionally issuing `19f0_2165` and mutating creature state. SPX v4
instead removes unimportant cloth/weapons, miscellaneous items that are
important or have nonzero GDAT food value, and potions with zero visible power;
all other types attempt the source item-use command. Firestaff's core helper only
captures the possession handle/category, and the XACT loop has no live callback.
The named-symbol row is downgraded from `IMPLEMENTED_PARITY` to
`IMPLEMENTED_NARROW`; the DOS, SPX-v4 and SPX-v5 active-source rows are now
`PARTIAL`. Live callback, record unlink/deallocation, GDAT-bound food query,
creature command mutation and supported-platform dispatch remain open.


2026-11-02 skproject `PROCEED_XACT_85` variant audit correction:
DOS/SKULLWIN and SPX v5 inspect tile actuator records and set creature b1e/command
0x22 when they find the requested subtype; on no match they use command 0x33.
SPX v4 instead searches text records, sets ItemToThrow and ccm3B_Transform1,
then has a distinct ccm13_Destroy no-match transition. Firestaff's core receipt
models only the default not-found values and has no live XACT callback. Its
named-symbol disposition is now `IMPLEMENTED_NARROW`, while all three active
source definitions are `PARTIAL`.


2026-11-02 skproject `PROCEED_XACT_86` variant audit correction:
DOS/SKULLWIN/SPX v5 truncate AI-state words into creature b20/b1e/b1a and return
success. SPX v4 instead reads its separate globals, writing b32, ItemToThrow and
ccm3D_Explode command state. Firestaff computes a receipt for only the former
field set and has no live XACT callback. The named-symbol disposition is now
`IMPLEMENTED_NARROW`; all three active source definitions are `PARTIAL`.


2026-11-02 skproject `PROCEED_XACT_72_87_88` variant audit correction:
DOS/SPX v5/SKULLWIN assign v1e0572 with the 0xff fallback to creature b1a.
SPX v4 instead takes the current global command, replaces idle with its saved
command, and writes CreatureInfoData::Command. Firestaff's helper models only
the former values in a receipt and has no live write. All three active source
rows are now `PARTIAL`; SPX-v4 state binding and production XACT callbacks remain
open.


2026-11-02 skproject `PROCEED_XACT_89/90` variant audit correction:
XACT 89 DOS/v5 dispatch a low-byte `w6 | 0x80` projectile from timer tile to
creature target and return `v1e056f`; SPX v4 uses edition-specific command and
result globals. Firestaff only calculates the command byte. XACT 90 uses the
chance threshold against `RAND16(100)`, with SPX v4 reading the threshold from
its command global; Firestaff has a helper but no live XACT callback. Both
named-symbol rows are `IMPLEMENTED_NARROW`; all six active source rows are
`PARTIAL`, pending projectile/command state ownership, dispatch integration and
supported-platform runtime bindings.


2026-11-02 skproject `PROCEED_XACT` dispatcher review:
DOS/v5 dispatch encoded action bytes after subtracting 63; SPX v4 receives the
XACT number directly. Source cases include command mutations for 58/60, special
item setup for 76, and grouped handling for 72/87/88. Firestaff's dispatcher
only maps action bytes to handler IDs and leaves per-action mutations and the
production loop behind a host callback. All three source definitions are now
`PARTIAL`; edition-bound dispatch and state ownership remain open.

2026-11-02 SKProject `ADJUST_UI_EVENT` source recheck: `SKWINDOS/dm2byf.cpp:5884-5936` uses 0x5f-0x62 rectangle diagonals for spell versus leader clicks and handcooldown[2] on the leader half; SPX v4 `skuievnt.cpp:22-67` has the same diagonal split but gates that half on `herob44`; SPX v5 `uiinput.cpp:121-185` interprets 95-98 as movement arrows, with cooldown[2] gating the movement half and the other half rewritten to 16-19. Firestaff implements those helper variants, but M11's production hit tables do not dispatch 95-98 nor produce 16-19 from pointer input. The SKProject v4 cooldown helper is also confirmed source-only because M11's retail platform profiles do not identify that runtime version. Updated active-source review and named-symbol summary; remains partial pending edition-authentic panel/arrow hit routes, event dispatch, and platform validation.

2026-11-03 SKProject `CLICK_MAGICAL_MAP_AT` vector correction: the bounded Firestaff receipt now passes forward=`3-row` and side=`column-3`, matching DOS `dm2byh.cpp`, SPX v4 `skuievnt.cpp`, and SPX v5 `SK1031.cpp`. Its focused assertion confirms a map click to the right of a north-facing party targets the eastern tile. The full event transaction and all-platform owner gaps below remain open.

2026-11-02 SKProject `CLICK_MAGICAL_MAP_AT` source recheck (historical status): DOS `SKWINDOS/dm2byh.cpp:3944-4024`, SPX v4 `SKWINSPX/src/v4/skuievnt.cpp:636-694`, and SPX v5 `SKWINSPX/src/v5/SK1031.cpp:834-1001` require their variant's magical-map event, a map-chip in the active hand, and its owned minion missile. DOS and SPX v5 use event `0x55`; SPX v4 uses `UI_EVENTCODE_x96_MAGIC_MAP`=`0x96` (`SKWINSPX/src/v0/skdefine.h:1382`). They apply expanded-map-rect offsets and source cell/vector math, locate and temporarily select the destination level, admit valid floor/alcove/trick-wall tiles while rejecting walls and map exits, apply a conditional redirect to the stored down/up ladder destination from `DM2_query_29ee_18eb`, set the minion destination, flush the source creature cache, refresh the right panel, and restore the previous map. The redirect is not a party teleporter destination. SPX v4 uses rectangle 99 and its selected-hand/container API; DOS/v5 use rectangle 0x63 and their respective source-global state. At the time of this check, Firestaff's bounded helper was test-only and the production route lacked event ownership, destination mutation and refresh. Later implementation and current gaps are summarized above. Keep platform coverage distinct: DOS has the production map and click route; the other editions/platforms still need their own owners and source-backed verification.

2026-11-02 status-pane geometry correction: the retail SKProject
`SKW_DRAW_PLAYER_3STAT_PANE` selects `INTERFACE_GENERAL/2` and draws it at
`RECT_0xA1 + champion`; the authentic images are 77x37 and the RAW4 table
provides full destination rectangles. Firestaff was dividing these pane
coordinates and dimensions by two in the PC/Mac, FM Towns and Amiga plans,
then requiring the same incorrect half-size geometry in each renderer. The
fix removes that division and makes the Mac, FM Towns and Amiga renderers
validate against the full RAW4 rectangle. PC EN/FR and Mac EN/FR share the
native PC/Mac renderer path. The authentic DOS English M11 test now inspects
the consumed runtime HUD trace and confirms RECT 0xA1 is 77x37; the Mac
real-media plan test checks all A1-A4 destinations against their RAW4 entries;
the FM Towns gameplay test checks its full A1 rect; and the Amiga New Game
test reaches runtime with its original archive. All four tests pass using the
original DOS, Mac, FM Towns and Amiga archives. The updated code also passes C
compilation, shell syntax, and `git diff --check`. PC French, Mac French, and
the separate PC JewelCase edition still need runtime coverage: the PC German
and French RAR paths are broken symlinks to missing external-disk files, and
the available French-named Macintosh SIT is identified by the existing media
test as an English runtime payload. The full app build and physical/native-
display pixel comparison remain unverified because TRV2 timed out; portraits,
bars, labels and panel interaction also remain open parts of the reported HUD
issue.

2026-11-02 skproject DOS/SPX v4/v5 `DECIDE_NEXT_XACT` production-route audit:
The Firestaff live CCM goal callback invokes `dm2_v1_creature_strategy_select`
for the authenticated AI goal, but passes `xact_cb=NULL` (`runtime.c` near
`dm2_runtime_ccm_ai_goal`). The strategy owner intentionally fails closed at
`creature_ai_loop_pc34_compat.c` before entering its XACT loop when that
callback is absent. SKProject's DOS, SPX v4 and v5 action loops call
`DECIDE_NEXT_XACT` and `PROCEED_XACT`, then update the action row and branch
state; the pure Firestaff `dm2_v1_decide_next_xact` accepts caller-supplied
rows but no active runtime supplies the source `table1d5f82` and commits its
register writes/action arguments. The existing inventory notes incorrectly
said the helper had no production caller at all; corrected to distinguish the
live strategy entry from the missing dynamic-action loop binding. Keep all
source rows `PARTIAL` until the table data, command dispatch, mutations and
platform runtime routes are implemented and verified.

2026-11-02 SKProject `DRAW_ARROW_PANEL` source-inventory correction:
The active DOS review row `SKW_29ee_000f` had inherited a potion-casting note,
although `SKWINDOS/dm2bya.cpp:2406-2424` is the arrow-panel renderer. DOS,
SPX v4, and both active SPX v5 copies select icon base 2 or 14 from the
source push/pull state, draw six category-3 fields at rects 40-45, then restore
the group and refresh mode 5/6. Firestaff's M11 HUD plan draws the normal six
arrows but does not bind the push/pull state or render yellow fields 14-24.
The active source review now records the correct function and remaining gap;
all four rows remain `PARTIAL` pending complete mode and platform redraw parity.

2026-11-02 SKProject DOS/SPX v4/v5/SKULLWIN `13e4_0982` audit correction:
The legacy named-symbol ledger marked SKULLWIN `DM2_13e4_0982` as
`IMPLEMENTED_PARITY` by mapping it to `dm2_v1_skproject_13e4_0982_classify`,
which only reports pre-check fields and queue intent. The active runtime does
run the bounded `dm2_v1_ccm_message_loop` from `dm2_runtime_think_body` for
0x21/0x22 timers, but bypasses the outer `dm2_v1_creature_ccm_dispatch`
wrapper and has no production owner for the source `m_157BC` AI bitmap save.
SPX v4 also splits command 0x55 into spell commands 0x27/0x28 using source
randomness. Unsupported animation/action branches still fail closed. DOS,
v4, v5 and SKULLWIN rows are now `PARTIAL`; the classifier is not feature
parity and the supported platform routes remain incomplete.

2026-11-02 SKProject `FILL_CAII_CUR_MAP` / `FILL_ORPHAN_CAII` audit correction:
DOS, SPX v4, SPX v5 and SKULLWIN source scan map tiles in order, walk each
object chain to the first creature, allocate CAII to dynamic creatures, and
update static creature animation-frame state. Map loading calls the current-map
fill; save/load and map lifecycle paths call the all-map orphan fill and restore
the active map. Firestaff's SKProject core callback model covers only a bounded
part of the scan, while the legacy current-map wrapper is a stub and the orphan
wrapper is a no-op. Save/load materialization is separate and not the full
all-map caller path. The named-symbol ledger's previous `IMPLEMENTED_PARITY`
labels overstated feature parity; both functions are now `PARTIAL`, with DOS
and SPX v4/v5 active-source rows recorded separately. Static animation side
effects, production callback ownership, lifecycle integration and all supported
platform routes remain open.


2026-11-02 SKProject `REFRESH_PLAYER_STAT_DISP` audit:
Compared DOS, SPX v4, both SPX v5 source copies, SKULLWIN and legacy SKWIN.
The source routine coordinates selection/dirty flags, option icons, champion
portrait and name, health/damage, item/hand/inventory or food panels,
weight/max-load text, and viewport restoration. Firestaff's matching helper
currently draws only the active hero stat pane, health bar and text. The prior
SKWIN/SKULLWIN `NOT_APPLICABLE_ARCH` dispositions were too broad because this
routine owns gameplay UI behavior; both are now `PARTIAL`. All four active
DOS/SPX definitions also remain `PARTIAL` until their source state gates,
remaining panels, callbacks, and supported platform routes are covered.

2026-12-16 DM2 DOS food/water/poison HUD follow-up (historical; superseded by
the 2026-12-18 production-panel and poison-bar verification above): the
source-shaped receipt was initially disconnected from M11. The later DOS
renderer now uses the selected inventory-eye hero and authentic GDAT/RAW4
materials. `REFRESH_PLAYER_STAT_DISP` and non-DOS/platform definitions remain
partial; this historical note does not describe the current DOS path.

2026-11-02 SKProject 14cd_102e audit correction:
Compared DOS, SPX v4, SPX v5 and SKULLWIN recursive creature item counters.
SPX/SKULLWIN recurse into creature possessions and optionally chests, then
count direction-matched DB5..DB13 items accepted by CREATURE_CAN_HANDLE_IT.
DOS recurses similarly but applies its distinct SKW_1c9a_0006 class predicate.
Firestaff has two bounded callback helpers for the SPX/SKULLWIN-style count,
but no production XACT/AI caller binds source item/action state, and DOS
selection semantics are not represented. The legacy named-symbol ledger's
IMPLEMENTED_PARITY disposition overstated completion; it and the active
DOS/SPX definitions are now PARTIAL pending exact variant behavior and
supported-platform route coverage.

2026-11-02 SKProject magical-map rendering recheck (historical; superseded by the DOS runtime work recorded in `DONE-dm2.md`): DOS `SKW_DRAW_MAJIC_MAP`/`SKW_29ee_1946`/`SKW_DRAW_MAP_CHIP`, SPX v4 `DRAW_MAJIC_MAP`/`_29ee_1946`/`DRAW_MAP_CHIP`, and both SPX v5 map renderer units establish panel flags, map origin/direction/destination markers, and render visible tiles. The callback-only compatibility helpers described here remain incomplete, but a separate production M11 DOS renderer now draws the live panel and supported map-chip layers. The remaining gap is edition/platform coverage and unverified record-bearing tile/material branches, not absence of a DOS renderer.

2026-11-27 SKProject `DRAW_MAJIC_MAP` source-order follow-up (callback-helper status only): the helper draws command slots `0..min(v1e0b7a,3)-1` before direction controls using an explicit live-count callback, matching the three-entry `v1e0b40` source array. Its map-grid completion callback remains unbound, so this helper's `map_drawn` receipt stays false. The production M11 DOS path is implemented separately and covered by the retail real-media map-panel test; other edition owners and remaining source branches remain open.

2026-11-27 DM2 map-grid rect failure handling: `guidraw_29ee_1946` now skips the background fill unless expanded rect 99 resolves successfully, so a missing/failing layout callback cannot pass an uninitialized rectangle to the renderer. This is a fail-closed guard only; tile enumeration and map-chip drawing remain unimplemented.

2026-12-04 magical-map audit correction (itself superseded by the production
DOS renderer): `dm2_v1_runtime_collect_magic_map_grid` provides source-ordered
runtime cells with selected-map, raw-tile, class-specific summary, and selector
receipts. Since that audit, `dm2_runtime_draw_magic_map` has become the
production DOS M11 panel renderer and is called from
`dm2_v1_runtime_render_frame`; `dm2_v1_runtime_click_magic_map` owns the DOS
scout destination click transaction. The callback-only
`DM2_V1_GuiDrawCallbacks` path still does not bind this renderer, so its
`map_drawn` receipt remains false. Do not treat that helper receipt as the
production DOS path. Keep source rows partial for editions and record/material
branches without comparable live-media evidence.

2026-11-27 magical-map implementation source trace: DOS
`SKW_29ee_1946` (`dm2byf.cpp:6588-6746`) and SKULLWIN
`DM2_guidraw_29ee_1946` (`c_gui_draw.cpp:3561-3927`) agree on the live grid
transaction; SKWINSPX v5 has the same translated routine at `skguidr5.cpp`
3562-3928. The grid retains its input map/party pose and pixel offsets, fills
expanded rect 99, then visits seven or eight rows and columns around the party
according to the sign of the two offsets. Each cell uses
`CALC_VECTOR_W_DIR`, tries `LOCATE_OTHER_LEVEL`, reads the selected level's
tile state, derives the source map-chip code (including the class-1 raw-bit-0x08
`v1e03d4` case), applies highlight/minion/teleporter flag bits, and calls
`DRAW_MAP_CHIP`; it restores the original current map after the pass. In
Firestaff `dm2_v1_guidraw_29ee_1946` currently only fills rect 99 and
`dm2_v1_draw_map_chip` has no tile behavior. A repository-wide source search
also finds no production M11 construction of `DM2_V1_GuiDrawCallbacks` or
call to `dm2_v1_draw_majic_map`. The runtime now exposes
`dm2_v1_runtime_collect_magic_map_grid`, which emits the source-ordered 7x7 or
8x8 cells with selected map, local coordinates, raw tile byte, and tile type.
It resolves same-level overlaps and active teleporter rejection through the
existing per-cell level descriptors, and does not change current-map state.
This is data enumeration only: map-chip selection from the eight-word room
summary (including the class-1 raw-bit-0x08 `v1e03d4` route), highlight/minion flags,
GDAT chip composition, and M11 panel binding remain absent. Do not treat its
receipt as a drawn map; callback-only probes are not production coverage.

2026-11-02 SKProject `DM2_TRY_CAST_SPELL` failure-state correction: DOS, SPX v4 and SPX v5 clear the live hero rune tail for failed casts except class `0x30`, which keeps the runes while requesting an empty flask. Firestaff's live M11 caster now applies that source-owned rune mutation to `c_hero` and synchronizes the save/load snapshot when the cast receipt requests clearing. The live route now also applies `PROCEED_SPELL_FAILURE` status/global/window state and resolves the exact class-0x30 GDAT image into a no-draw receipt. A separate original-media DOS SKSAVE1 in-memory candidate now proves potion runes YA–YA–BRO (`0x00667000`) reach live failure class `0x30` without a flask, retain the rune tail and DB8 pool, and resolve the exact GDAT image/RAW4 rect as a no-draw receipt. M11 now renders the image with its GDAT palette at the source RAW4 placement while the source-computed panel window is active, then removes it at runtime-tick expiry. An authentic SKSAVE1 M11 fixture verifies live frame pixels and expiry, not the exact original right-panel refresh cadence. Cast-chance/RNG, other spell execution and edition/platform caller ownership remain open.

2026-11-02 SKProject `SKW_CALC_PLAYER_WALK_DELAY` runtime variant: the movement owner now selects DOS's fixed `8*2 > 5*max_load` normal-load test for PC English, PC French, and JewelCase profiles. FM Towns, Macintosh, and Amiga retain the SPX shared helper pending native caller evidence. The full movement transaction, delayed-pose rules, and platform route coverage remain partial.

2026-11-02 SKProject `DM_LOCATE_OTHER_LEVEL` runtime recheck: the source scans candidate map extents at shared world coordinates, reads the candidate's actual tile, and rejects a type-5 tile when its tile record has bit 0 set (`SKULLWIN/c_map.cpp:384-472`). Firestaff's common stair/pit runtime resolver previously initialized every candidate tile type to zero, so overlapping destination maps could incorrectly accept an active teleporter. It now derives the candidate tile with `dm2_v1_dungeon_c_map_get_tile_value` and reads the teleporter flag from the live record pool, with the authenticated dungeon record as fallback. Malformed teleporter records fail closed for that candidate. The shared c_map passage helper also checks this record bit; authentic DOS, FM Towns and Mac dungeon scans each exercised both flagged and unflagged teleporters with no mismatches. Its map extents now use decoded dimension counts minus one, matching SKProject's `RawColumn`/`RawRow` checks that admit coordinates through `raw dimension + 1`; passing full dimension counts had admitted an extra edge coordinate. Other `LOCATE_OTHER_LEVEL` callers, active-map side effects, and edition/platform equivalence remain open.
2026-11-02 authentic HUD-layout diagnostic: `--debug` now records the selected
edition's RAW4 HUD layout table hash, all four name/portrait/status validity
masks, source font and palette hashes, and raw plus 320x200 portrait/name/bar
rectangles. Fresh DOS EN and FM Towns JA runs against the installed original
archives both reached an accepted first gameplay frame with all HUD-plan
commands consumed, no blocked materials and no core fallbacks. Both source
tables report complete four-slot masks and the same position layout; their
font table hash is `a4ae36ab`, while their authentic palettes differ. Slot 0's
name rect is raw `(8,-4,47,11)`, rendered `(4,-2,23,5)`, with raw status bars
at `(100,10,5,26)`, `(116,10,5,26)` and `(132,10,5,26)`. The new trace confirms
the suspicious above-screen name placement is shared by these editions; it
does not establish that the position is wrong in the original game. Keep the
HUD report open until these positions and visible pixels are compared with a
same-pose original capture. The other DM2 platforms still need runtime output
from this new diagnostic. The portrait, text, panel and viewport parity gaps
remain open; Towns now draws its live bars from the authenticated coordinates.

2026-11-02 authentic DOS/FMTowns text-draw trace: the runtime frame receipt
now reports the number of source-font glyphs actually consumed and the
interface text-palette consumption count. With the original DOS EN archive,
the accepted first dungeon frame binds TORHAM and consumes six glyphs with
109 text-palette uses. With the original FM Towns JA archive at the same
party/map/pose, TORHAM is also bound and the same font table hash is loaded,
but the accepted frame consumes zero font glyphs and one text-palette use;
its 11-command HUD plan is five champion assets plus six native movement
arrows, versus eight DOS commands. The Towns
renderer takes its `fmtowns_unmapped_chrome` source-native squad branch and
returns before the shared champion text overlay in
`src/dm2/dm2_v1_viewport_renderer.c`; the shared source path draws names and
three stat values in `SKWINDOS/dm2bye.cpp` and `SKWINDOS/dm2byb.cpp`.
This is a verified cross-platform rendering difference and a concrete lead
for the Towns HUD report. It is not yet proof that the Towns frame should use
the DOS text path: verify the Towns name/stat presentation against a same-pose
original Towns capture and its native source path before changing rendering.

2026-11-02 FM Towns F5/action-hand regression check: the authentic gameplay
test now decodes GRAPHICSSET/<style>/0xF5 and confirms all 1,849 presented
pixels match the source image at RECT_47. This proves that F5 is a 43x43
formation panel; it does not establish what should occupy the surrounding
right-panel area. The action-hand click check now targets RECT_4D/event 122
for a champion at party position 0 when the party faces direction 1, matching
SPX v4 `DRAW_HAND_ACTION_ICONS`'s `(playerPos + 4 - glbPlayerDir) & 3`
mapping. The earlier RECT_4A/event 116 test used relative slot 0 and was
invalid for that champion pose. Neither check establishes full FM Towns HUD
parity; same-pose original execution evidence remains required before filling
the black panel area or changing the source-native text path.

2026-11-02 RAW4 player status-bar orientation correction: the authentic RAW4
layout records Health/Stamina/Mana rectangles as 5x26 at 640x400, which become
2x13 vertical bars on Firestaff's 320x200 surface. `DM2_DRAW_PLAYER_3STAT_HEALTH_BAR`
scales the source rectangle's height by current/max; the shared Firestaff HUD
helper had scaled width for every bar, leaving vertical source bars effectively
unfilled. It now scales height for tall rectangles and preserves width scaling
for horizontal fallback bars. The lighting/palette runtime gate checks both
the authentic vertical dimensions and the existing horizontal behavior.

2026-11-03 FM Towns live vital-bar rendering: the authentic HME-242 route now
applies those percentages after drawing its source panel and squad assets,
using the Towns interface palette and slot rectangles. The real-media M11 test
checks a visible framebuffer pixel in each live bar; it exposed that the 5px
source width is odd even though its 640x400 origin and height map cleanly to
the 320x200 surface. The renderer keeps the source x/y/height bounds and uses
the same integer half-width as the shared layout code. PC, Mac and Amiga have
separate HUD paths and still need same-pose original-media comparison for
complete parity.

2026-11-02 authentic four-platform presented-pixel diagnostics: `--debug` now
reports non-black pixel count, palette-index diversity and a hash for the
320x200 viewport, right HUD, top band and bottom band after the accepted V1
frame reaches M11's indexed framebuffer. This is separate from GDAT asset
receipts and consumed-command counts. Fresh normal-menu starts against the
installed original DOS EN, Amiga EN, FM Towns JA and Macintosh EN archives all
reached map 0 at `(1,8)`, facing north, with one champion. Every platform
reports `accepted=1`, `complete=1`, zero blocked materials and zero core
fallbacks. Across sampled frames, the viewport region has 22,178–24,123
non-black pixels of 27,360 on DOS/Towns, 22,406 on Amiga and 23,038–24,151 on
Macintosh. The right HUD has 3,836/18,400 pixels on DOS/Macintosh, 5,815 on
Amiga and 2,827 on Towns. The bottom 320x40 band has 4,594/12,800 on DOS,
4,516 on Macintosh, 4,730 on Amiga and 3,568 on Towns. The DOS and Towns
captures visibly retain large dark areas despite the successful receipts;
the Amiga and Macintosh traces show the same coverage gap at the same start
pose. This confirms that `complete` means command/asset consumption, not
composition coverage or visual parity. It does not establish which dark
areas are incorrect for a one-champion pose. Compare matching source-owned
captures across all four platforms before changing layout or selecting
substitute assets.

2026-11-02 authentic four-platform presented-pixel diagnostics: `--debug` now
reports non-black pixel count, palette-index diversity and a hash for the
320x200 viewport, right HUD, top band and bottom band after the accepted V1
frame reaches M11's indexed framebuffer. This is separate from GDAT asset
receipts and consumed-command counts. Fresh normal-menu starts against the
installed original DOS EN, Amiga EN, FM Towns JA and Macintosh EN archives all
reached map 0 at `(1,8)`, facing north, with one champion. Every platform
reports `accepted=1`, `complete=1`, zero blocked materials and zero core
fallbacks. Across sampled frames, the viewport region has 22,178–24,123
non-black pixels of 27,360 on DOS/Towns, 22,406 on Amiga and 23,038–24,151 on
Macintosh. The right HUD has 3,836/18,400 pixels on DOS/Macintosh, 5,815 on
Amiga and 2,827 on Towns. The bottom 320x40 band has 4,594/12,800 on DOS,
4,516 on Macintosh, 4,730 on Amiga and 3,568 on Towns. The DOS and Towns
captures visibly retain large dark areas despite the successful receipts;
the Amiga and Macintosh traces show the same coverage gap at the same start
pose. This confirms that `complete` means command/asset consumption, not
composition coverage or visual parity. It does not establish which dark
areas are incorrect for a one-champion pose. Compare matching source-owned
captures across all four platforms before changing layout or selecting
substitute assets.

2026-11-02 SKProject `DM2_FIND_LADDAR_AROUND` / `FIND_LADDER_AROUND` audit: the verified DOS (`dm2byh.cpp:1982`) and SPX v5 (`skgdtqdb.cpp:1647`) bodies scan four adjacent tile-record chains. Their DB2 text-ornament usage gates differ: DOS admits usage 7; SPX v5 admits usages 6 and 7. Firestaff's source helper now selects these variants explicitly, checks DB3 ladder actuators against target altitude and DB2 ornaments against WALL_GFX GDAT direction, and returns direction plus an optional actuator handle. Raw source-pool records use `source_words_big_endian` independently of dungeon-word order; the byte-order distinction has a focused contract check, and the authenticated Mac dungeon still yields valid ladder matches. The SPX v4 source body is not present in the inspected reference checkout and remains unverified. The older 3x3 square-type helper remains narrow; no source query is bound to a production movement/transition owner, so all platform variants remain partial.
2026-11-02 SKProject `DM2_FIND_LADDAR_AROUND` / `FIND_LADDER_AROUND` audit: DOS (`dm2byh.cpp:1982`), SPX v4 (`skdungn.cpp:202`) and SPX v5 (`skgdtqdb.cpp:1647`) scan four adjacent tile-record chains. Firestaff now has `dm2_v1_skproject_find_ladder_around_source`, which checks DB3 ladder actuators against target altitude, DB2 text ornaments against usage and WALL_GFX GDAT direction, and returns direction plus an optional actuator handle. It can use live record pools and source-endian words. The older 3x3 square-type helper remains narrow; the source query is still not bound to a production movement/transition owner, so all source variants remain partial.
2026-11-02 skproject DOS/SPX v4/v5 `SET_ITEM_IMPORTANCE`:
The generic Firestaff callback now writes source-shaped DB4 creature bit 2,
DB5/6/10 bit 7, and DB8 bit 7, and preserves DB7/DB9 no-op behavior. This
matches the serialized fields described by the SKProject variant bodies.
Remaining work is to bind the callback to live timer-created items and hero
inventory mutations on every supported edition/platform. Keep all source
rows partial until those callers are wired and verified.

2026-11-02 skproject wall-mecha `ITEM_GENERATOR` (actuator type 0x3c):
DOS `dm2bya.cpp:5976-5988` and SPX v5 `sktimprc.cpp:2501-2515` gate
generation on `RevertEffect == timer ActionType`, then allocate from
`ActuatorData`, set item type, set importance when actuator bits `0x18` are
both set, and call `MOVE_ITEM_TO`. SPX v4 `skevent.cpp:1978-1996` has a
different gate: it proceeds only for `ActionType == 0`, regardless of
`RevertEffect`. Firestaff now generates the item with the DOS/v5 gate on
every platform, and the runtime rolls back a failed event. No original
actuator of this type has been exercised, and no edition is known to need the
v4 gate; keep all platform rows partial.


2026-11-02 SKProject SPX v4 `ACTIVATE_ACTION_HAND` panel dispatch:
`SKWINSPX/src/v4/skgame.cpp:1345-1360` synchronously calls
`DISPLAY_RIGHT_PANEL_SQUAD_HANDS`, `UPDATE_RIGHT_PANEL(0)`, and
`REFRESH_PLAYER_STAT_DISP` after passing the hand activation gate and
publishing selection. The live M11 input routes for DOS/M11 key events and
Mac/Amiga pointer zones call `dm2_v1_runtime_activate_action_hand`; it checks
the living champion, cooldown and source activability, publishes selected
champion/hand, clears magical-map flags and applies pending formation-drag
recomputation. The next accepted frame consumes `source_curactmode` in
`dm2_runtime_bind_source_squad_hands` and selects the source-bound active-hand
graphic while rendering the HUD. This closes the earlier claim that selection
had no observable consumer. The narrow status-panel/stat refresh receipt still
does not reproduce the native synchronous `UPDATE_RIGHT_PANEL` /
`REFRESH_PLAYER_STAT_DISP` call sequence, and the live pointer routes and panel
pixels lack original same-pose capture comparisons on all supported platforms.
Keep the DOS, SPX v4/v5 and shared symbol rows partial for those remaining
caller, cursor, refresh and platform gaps.

2026-11-02 SKProject `CLICK_MONEYBOX` / `SKW_CLICK_MONEYBOX`:
DOS (`dm2byh.cpp:1015-1044`), SPX v4 (`skuievnt.cpp:329-355`) and SPX v5
(`skevents.cpp:1941-1987`) gate on right-panel type 4, use the active
champion's selected hand as the moneybox, deposit the held object or withdraw
the denomination selected by one of six UI events, refresh the panel after a
successful transaction, and recalculate the active champion's weight. Their
input owners dispatch those events in DOS (`dm2byh.cpp:4309`), SPX v4
(`skuievnt.cpp:798`) and SPX v5 (`uiinput.cpp:346-347`). Firestaff now routes
the six source event indices (228-233) into a rollback-capable live runtime
transaction for DOS PC English and FM Towns Japanese M11 inventory input. The
transaction mirrors DB9 child-list heads and DB10 links/charge/allocation into
the live record pools and `DungeonData`, keeps the selected champion's
moneybox separate from the cursor-held object, refreshes panel state, and
recalculates carried weight. PC-English integration coverage uses installed
DOS media to authenticate the six source rectangles; Towns coverage uses
installed Towns media and authentic RAW4 rectangle IDs DD-E2. These checks
verify source input admission. The authentic DOS archive also contains a real
moneybox fixture in `data/sksave2.bak`: hero record 3's second hand owns DB9
`0x2401`, whose chain contains DB10 currency `0x2805` (class2 112). The corpus
test now asserts that source record chain. A DOS-English M11 pointer fixture
changes the saved DB10 child to a one-coin denomination-5 stack only in
memory, then uses the source event-233 rectangle to withdraw and redeposit
it. The cursor and coin-count postconditions pass. The unmodified retail
transaction, DB9/DB10 byte postconditions, hero weight and other denominations
remain unverified. Macintosh and Amiga native
moneybox event owners are authenticated from their retail binaries, but their
six RAW4 zones resolve at y=220 below M11's 320x200 surface, so those routes
remain disabled. M11 currently checks Mac/Amiga hand actions, six arrow
rectangles and then the C080 viewport, without admitting moneybox events
228-233. Mega CD input ownership is unproven. Therefore only the PC-English
and Towns M11 input routes are closed at the routing level.
Keep gameplay parity partial for DOS and SPX v4/v5, and keep Macintosh, Amiga
and Mega CD partial, until their distinct input owners and original-media
transaction state are verified.
The broader DOS moneybox real-media regression now passes its corrected HUD
pane comparison and its in-memory magic-map panel and overlay fixtures with
the English original archive. The saved dungeon marks map 0 outdoor even
though the mounted File_header marks it indoor, so fixture pose selection now
uses the saved metadata. A saved graph can also have more visible records
than the original File_header declared; the local scan uses the mutable pool
capacity as its bound. These synthetic save mutations do not establish an
unmodified original-executable moneybox or magic-map pixel comparison.
The DOS unnamed-save regression now uses authentic SKSAVE0 map 3 `(19,7)`
record `0x1411` and verifies the floor-item render receipt after Resume.
The former hard-coded water handles `0x2835` and `0xe83e` belong to a
separate New Game fixture; SKSAVE0 map 19 `(2,4)` has only root `0x0ea7`.
From adjacent `(19,8,north)`, direction-0 `0x1411` renders but has no
accepted click pixels, matching SKProject's source cell-3 direction gate.
The same-square `(19,7,north)` pose admits a pixel. The M11 test now opens
CHARSHEET and stows SKSAVE0's held `0x280c` in an authentic empty backpack
slot through a pointer click, then closes the panel and picks up `0x1411`.
It verifies both items' final owners in the saved tile, hand, inventory and
session snapshot. Natural navigation to the test-selected pose, other saved
items and original-executable pixel parity remain open.
This does not resolve the photographed dungeon artifact.


2026-11-02 SKProject `COUNT_BY_COIN_TYPES` live moneybox rendering:
DOS `dm2byh.cpp:1490-1507`, SPX v4 `skitem.cpp:253-273`, and SPX v5
`skgdtqdb.cpp:2090-2137` all add the DB10 coin stack's six-bit charge from
word2 bits 8-13 plus one. The live M11 renderer had been adding the full
word2 value; `dm2_v1_runtime_get_active_moneybox_coins` now extracts bits 8-13
from source-endian record words before drawing the count. The generic
source-shaped accumulator remains useful for caller-supplied receipts. Native
moneybox render and input ownership across all supported editions/platforms
remains partial; the separate click transaction still lacks live DB9/DB10,
held-hand and weight callbacks.

2026-11-02 SKProject moneybox panel-selection gate:
DOS `dm2bye.cpp:2614-2632,2648-2681`, SPX v4 `skguidrw.cpp:7012-7021`, and
SPX v5 `skguidr5.cpp:5650-5754` select panel 4 from the selected physical
hand's DB9 moneybox, while the spell sentinel selects panel 2. Firestaff's
`dm2_v1_runtime_get_active_moneybox` also rejected the separate panel update
flag, which ordinary `ACTIVATE_ACTION_HAND` sets. It now blocks only the spell
sentinel, allowing the existing live renderer and coin-count path to consume
the selected moneybox. This does not bind input events 228-233 or implement
the live wallet transaction; all platform click routes remain partial.

2026-11-02 SKProject `DRAW_CONTAINER_SURVEY`:
DOS and SPX v4/v5 iterate the container chain, draw at most eight items in
slots 0x2f through 0x36, and stop at the end-link sentinel. Firestaff's GUI
callback now requests the first item and follows record links with the same
limit and slot range. The generic item-icon renderer still lacks complete
source backgrounds/selection layers, and no production DM2 container renderer
binds this callback to live state. Keep all four source rows PARTIAL; full
visual and supported-platform parity remains open.

2026-12-19 authentic DOS chest fixture: `data/sksave2.bak` has DB9 `0x2400`
in hero 1 inventory slot 21. Its CLS2 is 3, container flags permit a chest,
its child chain is `0x1400` then end, and the original GDAT has no moneybox
list for that class. `dm2_v1_dos_chest_census_real_media` checks these facts.
The production DOS eye-held panel now reads this chain and draws child icons
at the eight original RAW4 rectangles (0x219..0x220). The authenticated test
checks the live slot accessor and selected GDAT image material. The separate
`dm2_v1_dos_m11_chest_real_media` test compares the rendered first-child icon
pixels in RAW4 0x219 with original GDAT. Other slots, full panel composition,
slot hitboxes, chain mutation, save/reload behavior and non-DOS rendering
remain unbound. Keep gameplay/visual parity PARTIAL.

2026-12-19 cursor ownership correction: DOS `SKW_CLICK_ITEM_SLOT` reads
`savegamewpc.w0` separately from hero inventory. Firestaff's ordinary
inventory click callbacks now change the cursor without rewriting the active
hero hand slot; the original DOS backup tests one occupied pickup. A further
DOS SKSAVE2 private-candidate runtime test verifies that original empty
flask `0x2000` fails the source fit gate for body slot 2 with no cursor,
slot, hero, snapshot or DB8 mutation; original GDAT admits backpack slot 13.
The M11 body-slot pointer regression now confirms the same rejected placement
leaves the cursor, equipment, hero snapshot and DB8 bytes unchanged. The
fixture moves the original saved flask into the cursor in memory; natural
acquisition of that flask, other body-slot fit cases and a full DOS inventory
pixel comparison remain unverified. The DOS inventory tree's selected-owner
predicate now routes tested other-hero hand clicks through source input zones
and selected-owner hand clicks through the return header. A saved-media
fixture also switches between two living hero portraits while the inventory
stays open. Other portrait states, status bars, and complete source-tree
priority remain open.
A further
source audit established that `v1e0b74` is the selected hero index plus one,
and `v1e0b76` is that hero's action hand. The interactive chest panel opens
from that equipped DB9 item and detaches its children to `v1e095c[8]`;
the eye-held cursor chest survey is only a preview. The previous eye-selected
DB9 owner approximation is removed. The action-hand ownership, detach and
reattach, and all eight DOS-English M11 chest slot clicks are verified below;
save/reload, other chest state transitions, and full composition remain open.

2026-12-19 action-hand chest owner receipt: the runtime now resolves a chest
from the selected hero's equipped action hand, independently of the cursor
preview. `dm2_v1_dos_action_chest_real_media` moves the authenticated DB9
chest only in an in-memory resumed session, activates that hand, verifies
its child chain and rejects a moneybox. Explicit runtime open/close APIs now
detach up to eight children from the resumed session pool and append them
after any retained tail on close. The authentic one-child and a separate
in-memory nine-child fixture pass. The production PC DOS runtime now opens
the equipped chest for its accepted HUD frame and closes it when that panel
is no longer selected. The viewport draws source GDAT category 0x14 field
0x10 at RAW4 0x5c and child icons at 0xe5..0xec; the authentic test compares
background and first-child pixels. PC DOS source slot indices 38..45 now
reach the open chest through the screen hitboxes; the authentic runtime test
withdraws and replaces its child through slot 38. The M11 original-media
fixture now uses the authenticated input zones for events 58..65, transfers
the saved child through each of the eight DOS-English slots in memory,
and checks the closed chain. The earlier M11 test used RAW4 drawing
rectangles as click areas; its slot-38 point was an inventory pouch, and the temporary
chest-priority workaround was removed. The same fixture now verifies that
this pouch point cannot withdraw the chest child.
The original CLS2=3 overlay from GDAT field 0x12 is now required in the
render receipt and compared at RAW4 0xe3. The same action-chest test also
passes with French DOS GDAT and the local English save as an in-memory
fixture. Complete panel composition, save/reload and non-DOS behavior remain
open. A French-DOS M11 fixture now verifies Firestaff transfers through all
eight slots with French GDAT and the original English save imported only in
memory. Both archives' authenticated GDAT rectangle-pool payloads have the
same 17,588-byte hash, but the French executable's input event tree remains
unverified; the route still uses the English-decoded matrix. The original DOS
and French-fixture tests compare the emptied slot-0 pixels with an independent
composite of GDAT background and overlay, then
confirm the icon returns pixel-identically after replacement. Chest gameplay
stays PARTIAL. The DOS EN and French-fixture tests also switch to an alternate
activable hand, render the next frame and verify that the old chest closes
with its child restored. Immediate pre-render panel transition remains open.
DOS hand activation now closes the old chest and opens a newly selected chest
synchronously, with record-pool and selection rollback if opening fails. The
EN/FR fixtures check both directions before rendering. Wider right-panel
timing and save/reload parity remain open.

2026-11-02 SKProject `DRAW_ITEM_STATS_BAR`:
DOS and SPX v4/v5 pass scaled-bar arguments as value, color, minimum, rect,
maximum and extra color, then draw the value rune plus low and maximum runes.
Firestaff previously shifted the arguments, used an incorrect foreground for
the value rune and omitted two labels. The callback now follows source order
and draws all labels when font height is available; the rightmost rune is
omitted without that metric. Production panel bindings and platform coverage
remain unverified; keep all source rows PARTIAL.

2026-11-02 SKProject `DRAW_ITEM_ICON`:
The callback now uses source slot-to-rect and empty-slot-frame callbacks, draws
the champion-hand or inventory backing art, applies the grey/red/blue slab
branch for redrawable champion slots, and then draws the selected item frame.
Missing item-class or slot callbacks fail closed instead of substituting
placeholder graphics. The shared icon-buffer helper still simplifies source
button-group destination width/offset behavior, and production slot-table
callbacks are not bound across every supported edition/platform. Keep all
variant rows PARTIAL.

2026-11-02 SKProject `DRAW_ITEM_SURVEY`:
Firestaff now dispatches scrolls, draws item class images and description,
updates weight display state/text, surveys chest/moneybox contents, and requests
charge plus weapon/armor/potion stat bars when the corresponding callbacks are
available. The callback API now exposes chargeability, potion power, stat-row
rects, and weight display state. Class-image rendering now goes through an
edition-aware callback because DOS and SPX use different image-lookup argument
orders. SPX-v4 extended-mode branches, source stat-row selection across
variants, and production callback/platform bindings remain open. Keep the
DOS/SPX source rows PARTIAL.

2026-11-02 SKProject `DRAW_SCROLL_TEXT`:
Firestaff now wraps and centers lines through the SKProject text callbacks.
Regression coverage includes leading and consecutive empty lines, which the
source renderer draws before continuing with later text. Production callback
bindings, platform-specific font metrics and authenticated runtime captures
remain open; keep the DOS/SPX source rows PARTIAL.

2026-11-02 SKProject `DRAW_HAND_ACTION_ICONS`:
The helper now fills dead-hero hand rects black, draws the source background
icon and applies cooldown/sleep overlays when those callbacks are bound. The
item-on-wood-panel image, edition-specific sprite/frame handling and all
production input/runtime bindings remain open. Keep PARTIAL.

2026-11-02 SKProject `DRAW_SQUAD_SPELL_AND_LEADER_ICON`:
Firestaff now selects the spell/action and leader icon indices by direction,
leader identity and flags, clears the source rect, and requests both summary
images at their source rects. The leader resolver can select either the SKWIN
squad leader or DOS/SPX v5 active hero. Edition-specific mirror handling and the
differing DOS/SPX cooldown/active overlay conditions still need exact adapters
and runtime bindings. Keep the source rows PARTIAL.

2026-11-02 SKProject `MONEY_BOX_SURVEY` / `DRAW_MONEYBOX`:
The source inventory marks the DOS/SPX moneybox functions PARTIAL, but the
named-symbol audit incorrectly claimed parity. Firestaff has a callback renderer
for the source container frame and scattered coin sprites, plus coin-order/count
receipts, but neither source function is bound to a production DM2 GUI caller.
Corrected the four SKULLWIN/SKWIN named rows to PARTIAL pending end-to-end
live-state and supported-platform ownership.

2026-11-02 SKProject `DRAW_SQUAD_SPELL_AND_LEADER_ICON` /
`DRAW_SPELL_TO_BE_CAST`:
The current squad/leader callback only selects and clears the direction slot;
it does not draw the source summary images or cooldown overlays. The rune and
spell-icon helper has a closer source mapping, but live spell state and panel
ownership are not bound on every supported platform. Updated the named audits
to PARTIAL; finish the icon overlays and runtime/platform bindings before
claiming parity.

2026-11-02 SKProject `DRAW_PLAYER_ATTACK_DIR` / `DRAW_SPELL_PANEL` /
`SHOW_ATTACK_RESULT`:
The current attack-direction helper uses fixed icon entries and omits source
party/weapon/aura overlays; the spell panel omits source spell-state variants;
and attack-result rendering formats positive damage text but does not draw the
source result-image branch. Updated the DOS/SPX inventory and named audit to
PARTIAL until those source behaviors and live platform owners are implemented.

2026-11-03 SKProject push/pull callback boundary:
`dm2_v1_push_pull_rigid_body` now rejects adapters that omit destination
blocking, front-record lookup, or record movement callbacks, avoiding a
success receipt when no move callback is bound. SKProject
`SKWINSPX/src/v5/skevents.cpp:467-621` instead validates the front creature
and weight, records source movement state, then dispatches `PERFORM_MOVE`;
DOS and SPX v4 have corresponding source routes. Firestaff's helper still
moves directly through a callback, does not classify the creature or invoke
the movement transaction, and has no production caller. Pointer-zone preview,
transient mode, arrow redraw and all supported-edition routes also remain
unimplemented. Keep the source rows PARTIAL.

2026-11-26 SKProject `COMPACT_TIMERLIST` orchestrator seam: the save
orchestrator now requires `prepare_timer_list_for_save` and calls it after raw
record/map writes, before reading the timer array, filling the savegame buffer,
and encoding timers. That callback owns the ordered
`1c9a_3bab` -> `COMPACT_TIMERLIST` -> sort -> `3a15_020f` transaction, so
record-checkcode timer links are collected from the post-compaction array.
This closes the ordering seam in the callback orchestrator only. No live DM2
runtime callback binds its source-owned timer, hero, and record graph yet; the
quicksave remains fail-closed and original save parity remains `PARTIAL`.

2026-11-27 DM2 native moneybox pointer owners: original Amiga `SKUL.FTL`
HUNK_DATA at `0x2a2c..0x2a50` maps events 228–233 to RAW4 rectangles
`0x00DD..0x00E2`; HUNK_CODE at `0x1df58..0x1df72` maps those events to
moneybox slots 0–5. The original Mac application independently records the
same event/rectangle pairs in DATA(0) at `0x3c42..0x3c64`, and CODE(8) at
`0x1b46..0x1b60` sends slot 0–5 to its native moneybox handler at A5+`0x0e82`.
The Amiga and Mac real-media M11 profiles both resolve all six rectangles at
y=220, below the current 320x200 surface. The original owners are locked by
the Mac resource test and Amiga LZX test, and both platform geometry checks
record this native placement. Do not route Mac or Amiga moneybox clicks through
the current viewport while these zones are unreachable. Recover and implement
the native display/input coordinate contract before enabling those routes.
Both platforms still need complete live deposit/withdrawal transaction
coverage; keep gameplay parity PARTIAL until those checks pass.
2026-11-27 SKProject DOS magic-map type-7 mapping audit (`SKWINDOS/c_savegame.cpp:150-219`, `c_gui_draw.cpp:2412-2560`, and `DM2_guidraw_29ee_1946`): the per-level `ddat.v1e03d4` graphic selector is allocated while reading the dungeon save's special message text, then populated from decimal digits (skipping spaces/newlines) through the map-level count. `DM2_DRAW_MAP_CHIP` consumes this array for summary type 1 when raw tile bit 0x08 is set; that is not raw tile class 7. It is not a `Map_definitions` field. **Superseded by the class-1 raw-bit-0x08 correction below:** the selector is consumed by summary type 1, not raw tile class 7. The static authenticated-dungeon path resolves the selector from the first DB2 Text on map 0's original start tile; the DOS save-owned path remains a distinct unresolved requirement for saved/runtime state. The production M11 composition still does not bind `DM2_V1_GuiDrawCallbacks`, and the source `DM2_SUMMARIZE_STONE_ROOM` 8-word output plus GDAT picture/composition path remain unowned. Do not equate `C_LIGHT` summaries with this GUI summary. Keep `DRAW_MAJIC_MAP` and `DRAW_MAP_CHIP` PARTIAL.

2026-11-27 SKSAVE text-span follow-up: `dm2_v1_parse_raw_sksave_dungeon_prefix` already validates and hashes the save-owned text-word span before DB pools, but the receipt omitted its start offset. The receipt now retains `text_data_offset` alongside `text_word_count`; this is still raw-byte provenance, not a decoded selector string. The static-dungeon DB2 selector path is now implemented separately; decoding and binding the selector from a loaded SKSAVE remain open.

2026-11-27 SKSave text-record byte order: the raw DB-pool receipt path now has explicit little-/big-endian entry points, and the ordered DB2 text receipt reads the mode/visibility/index word using the admitted save order. Existing receipt calls remain DOS little-endian wrappers. This fixes the Mac raw-word interpretation seam only; save-owned text is not yet decoded into a selector array, and no map panel is rendered. The separate static-dungeon text decoder is described below.

2026-11-27 magical-map input/text-source correction: although the authenticated PC click-zone table has event `0x96` / rect `0x63`, SKProject `DM2_TRANSMIT_UI_EVENT` excludes event 150 from mapped scripts and `DM2_HANDLE_UI_EVENT` has no event-150 branch; that zone does not open the map. The actual right-panel route is selected when the active hand contains a `DM2_IS_CONTAINER_MAP` object and `v1e0b62==0`: SKProject charges 1 MP, sets `v1d67bc=3`, then calls `DM2_DRAW_MAJIC_MAP` (`SKULLWIN/c_gui_draw.cpp:5640-5740`). M11 F9 remains quick resume. The `v1e03d4` map selector comes from a DB2 text record on map 0's source start tile, but `DM2_QUERY_MESSAGE_TEXT` has two paths: mode-1/simple-extension-14 text queries GDAT category 3, subcategory 0, indexed by the record, while dungeon text mode decodes the saved `dunTextData` words. Firestaff lacks the production map-container panel transition and renderer; its test-isolated querydb helper does not complete this route. Preserve both text sources and the raw-SKSAVE endian flag. Keep the map UI, selector, and chip renderer partial.

2026-11-27 M11 map-panel hook audit: the map transition belongs to the active-hand action path (`c_gui_draw.cpp:5643-5692`), not an isolated click zone. The 1-MP charge and `heroflag`/`v1e0b62` mutation must occur once on panel entry, before drawing; repainting must not charge again. The M11 hook candidates are `M11_GameView_HandlePointerButton` action-hand dispatch (`src/engine/m11_game_view.c:44585, 44685`) and the accepted DM2-frame draw branch (`:80343-80349`), with a `dm2MagicMapPanelActive`-style state owned by M11. `DRAW_MAJIC_MAP` draws source GUI controls and then calls the 7x7/8x8 grid walker (`c_gui_draw.cpp:3980-4122`); the walker uses 7x7 chips with a one-pixel gap (`dm2data.cpp:1408-1414`). Every chip requires its `SUMMARIZE_STONE_ROOM` words, source picture and local palette, clipping against expanded rect 99, and `DRAW_CHIP_OF_MAGIC_MAP` source offsets/blit mode (`c_gui_draw.cpp:311-387, 2412-3497`). Category-8 image/palette loading APIs exist, but M11 has no authenticated map-session geometry or complete chip compositor. A single class-1 image blit would leave other map cells wrong; do not expose it as a working map. Bind the complete data/material/layout path before presenting the map panel.

2026-11-27 `DM2_QUERY_MESSAGE_TEXT` helper: the compatibility query module now implements the TextMode/simple-extension-14 GDAT category-3 route and delegates dungeon-text mode through a bounded callback. This is a callback contract only: CMake excludes the querydb transcription from M10 production because its broader callbacks lack authenticated runtime ownership. No selector walk or production map-panel callsite is added; keep this helper out of claims about a working map.

2026-11-27 magic-map class-1 selector: `dm2_v1_dungeon_resolve_magic_map_selectors` now follows the first DB2 Text on the original File_header start tile at map 0, requires source TextMode 0, decodes the bounded `dunTextData` five-bit alphabet/phrase codes, and retains one 0..7 graphic selector for each `Map_definitions::w8` level. `dm2_v1_runtime_collect_magic_map_grid` binds the matching selector to class-1 cells whose raw tile bit 0x08 is set, as required by `DRAW_MAP_CHIP` (`c_gui_draw.cpp:2532-2562`), and rejects a grid receipt when a required selector is unavailable. This closes the selector-input seam for the authenticated static dungeon; `DM2_SUMMARIZE_STONE_ROOM`, GDAT chip pixels/palette/composition, map-container activation and the production right-panel renderer remain unbound. Do not treat the data receipt as a rendered or usable magic map.

2026-11-27 Dungeon File_header decoration inputs: `DM2_V1_DungeonData::random_decoration_seed` retains File_header `w0` from the authenticated little-endian and big-endian byte-square loaders. SKProject `c_map.cpp::DM2_map_0cee_1815/185a` consumes this seed for randomized wall-chip decoration. The source-bound map-tail receipt below now extracts `v1e02cc` candidates for direct File_header map-data owners, and the class-0 empty-record summary is wired into runtime grid collection when all possible random indices are inside the loaded candidate bytes. Record-bearing class 0 and M11 pixel drawing remain open.

2026-11-27 `v1e02cc` candidate-table ownership correction: `READ_DUNGEON_STRUCTURE` reads exactly `File_header::cbMapData` bytes after the declared DB pools and builds every `map[0]` pointer as `dunMapData + Map_definitions::w0`; subsequent columns advance by map row count (`SKWIN/SkWinCore.cpp:40082-40106`, `SKULLWIN/c_savegame.cpp:490-523`). Thus `map[width-1] + map_height` aliases the serialized map-data byte immediately after that map's column-major tile grid. `DM2_LOAD_LOCALLEVEL_GRAPHICS_TABLE` starts `v1e02cc` at grid-end plus `(w12 >> 4) & 0xf`, copies `w10 & 0xf` bytes, then bounds the adjacent floor and door-ornament tables using `(w10 >> 8) & 0xf` and `w12 & 0xf` (`SKULLWIN/c_loadlevel.cpp:1084-1120`; fields named by `SKWIN/DME.h:131-145`). Firestaff now retains authenticated `cbMapData` bounds and exposes these candidate bytes only when the complete adjacent table span stays within the next map offset (or declared map-data end). The DOS EN and FR corpora each place all 44 table spans within their map intervals, with the final span ending exactly at `cbMapData = 0x3147`. The preceding audit incorrectly described the load buffer as an unproven transform and called the offset the high nibble; those claims are superseded. `DM2_map_0cee_1815` selects modulo 30, then admits the index only below `WallGraphicsRandomDecorations()` (the `w10` bits 4..7 count), so its reachable index is at most 14 and fits the 16-byte `v1e02cc` array. Because level changes copy only the declared `WallGraphics()` bytes into shared state, Firestaff admits the empty class-0 summary only when that random-count bound is no larger than the current map's loaded candidate count, and only for same-map grid cells. Record-bearing and cross-map class-0 summaries remain unsupported.

2026-11-27 class-7 map-chip summary: `dm2_v1_dungeon_magic_map_class7_summary` follows `DM2_SUMMARIZE_STONE_ROOM`’s early return for tile classes above 6, preserving class, raw tile, and first record link while retaining the default `0xff` words. Runtime collection carries this summary; the separate `v1e03d4` map graphic selector is bound to class-1 tiles with raw bit 0x08 set. This is source data only; `DRAW_MAP_CHIP` pixel selection/composition and production M11 panel remain open.

2026-11-27 class-6 empty map-chip summary: class 6 with raw bit 0x04 set now follows the source type-1 branch, including map-style GDAT 0x6b and its optional tick-selected class-10 frame, for a bounded empty record chain. The GDAT summary logic is shared with class 1 and the runtime collector carries this class. Record-bearing class-6 routes and all M11 pixel composition remain open.

2026-11-27 class-5 simple map-chip summary: `dm2_v1_dungeon_magic_map_class5_empty_summary` follows SKProject `DM2_SUMMARIZE_STONE_ROOM`: class 5 takes the simple summary when either raw bit 0x08 or 0x04 is clear, emits summary type 1, and clears bit 0x08 in summary word 1. This branch does not use class 1’s GDAT ceiling selector. Runtime grid collection now carries this bounded no-record branch. Record-bearing routes and all M11 pixel composition remain open.

2026-11-27 map-chip summary subset: `dm2_v1_dungeon_magic_map_class34_summary` now returns the source-shaped eight words for class-3 tiles and bounded class-4 routes, including the source DB0..DB3 root filtering in word 2. Class-4 side mismatch is admitted only when the neighboring record root is empty or a DB type above 3 takes `DM2_query_0cee_1a46`'s source early return; DB0..DB3 decoration queries remain rejected because the available C_LIGHT receipt does not preserve all eight words. The class-1/no-record summary now resolves GDAT 0x6b for the map style and applies the source tick-selected class-10 frame when its selector is animated. Runtime grid collection also handles the class-2/no-record branch with raw bit 0x08 clear, which maps to summary type 1 and the same style selector path. `dm2_v1_runtime_collect_magic_map_grid` carries these bounded summary words on supported cells and counts cells whose summary class remains unbound. No M11 pixel renderer consumes them yet; map activation, other tile classes, record-bearing class-1/2 tiles, full record-derived decoration words, and final chip composition remain open.

2026-11-27 SKProject local wall-decoration table and empty class-0 map summary:
`test_dm2_v1_map_decoration_real_data` now checks the authenticated map-tail
span against the source `Map_definitions` counts and verifies the source-shaped
class-0 empty-chain summary using extracted original media. Local real-media
coverage passed for DOS EN (44 maps, 121 wall-graphic bytes, 2,723 eligible
empty tiles), FM Towns (44, 110, 2,742), and Macintosh (44, 121, 2,722).
References: `SKWINSPX/src/v5/sklodlvl.cpp:1084-1120`,
`SKWINSPX/src/v0/dme.h:238-246`, and `SKWINSPX/src/v5/skmap.cpp:586-612`.
This validates data ownership only; `DRAW_MAP_CHIP` still has no production
M11 pixel consumer, and record-bearing decoration chains and final map-chip
composition remain open.

2026-12-01 authentic DM2 FM Towns no-game launcher retest: the current
`m12_main_menu_dm2_only_real_media` script passed against the installed
original Japanese FM Towns ZIP. With only DM2 linked under a clean
`.firestaff/data/dm2` root and no `--game`, M12 discovered DM2, selected the
FM Towns edition, reached its title-complete/new-game/first-runtime receipts,
and then passed Back plus reselection. The original archive hash remained
unchanged. This verifies that startup route only; it does not address the
reported HUD or viewport parity gap.

2026-12-04 authentic DOS first-frame receipt gate: the native PC boot test now
requires the presented M11 frame to report complete runtime ownership, valid
full-GDAT state, matching required/consumed floor-ceiling and wall-ornament
masks, nonempty wall/HUD/scene passes, and nonzero scene, light, floor,
ceiling, wall-plan, and presentation hashes. Both explicit PC launch and AUTO
discovery passed against the installed original DOS ZIP at map 0 `(1,8)`,
facing north. This rejects missing or incomplete source-material passes; it
does not compare pixels against a same-pose original-emulator frame and does
not establish visual parity.

2026-12-04 DB4 creature 5x5 placement: runtime DB4 map-chip creatures now
resolve `DM2_QUERY_CREATURE_5x5_POS` from the retained AI/GDAT owners and the
post-handoff mutable DB4/CAII cursor owner. The result feeds painter-order
occupancy and pass keys while CREATURES/type/F9 remains the artwork source.
The adapter validates dynamic CAII slot ownership against the DB4 handle and
advances the source timer cursor using the actual game tick; previously
`DM2_query_4DA3` hard-coded tick zero. The real-media G1 regression exercises
the authentic DB4 root, AI definition, and CREATURES/type/FD data when present
(or the source-required center fallback when FD is absent). This is source
position/painter-order evidence; the focused occupancy regression also proves
the FD order can change while F9 remains the selected image field. This is
not same-pose pixel parity or proof that all
runtime creature actions and animations are complete. References:
`SKWINSPX/src/v5/skgdtqdb.cpp:2978-3033`,
`SKWINSPX/src/v5/skguivwp.cpp:4323-4380`.

2026-12-09 Macintosh Open Game fail-closed regression: a fresh Debug build
was exercised with the authentic Macintosh EN retail archive and, separately,
an empty Macintosh save corpus and an authentic DOS SKSave placed in the
Macintosh save directory. Command-O reports `NO COMPLETE ORIGINAL SAVE`,
keeps the loaded party at its original map and coordinates, and preserves both
source files byte-for-byte. The regression is registered as
`dm2_v1_mac_open_game_real_media`. This confirms safe rejection and edition
isolation only; authentic Macintosh save discovery, creation, and resume
remain incomplete.

2026-12-09 M12 CLI pointer mapping parity: source-rectangle test clicks
were mapped against the launcher's global logical size after a game handoff,
even though the active DM2 view had a separate 320x200 presentation. The
New Game center `(115,65)` is now mapped through the active game presentation
and drawable/window transforms. With authentic FM Towns data, the existing
`m12_main_menu_dm2_only_real_media` regression passed through the M12 game
menu, New Game and accepted runtime movement. A separate direct FM Towns CLI
launch passed the same New Game source-rectangle click and reached active
gameplay; debug reported `source-click=115,65 window-click=115,65`. This
covers the scripted source-rectangle adapter at that presentation size. It
does not prove physical mouse input, other drawable scales or every game's
pointer path. Mega CD autodiscovery and a Mega CD CLI route remain
unsupported; its authentic CUE/BIN loader receipts do not establish launch
support.

2026-12-15 visual verification follow-up

- Verify portrait and name placement against SKProject's `DRAW_ICON_PICT_ENTRY`
  and `DRAW_NAME_STR` across all supported editions. The Amiga source-dimension
  and name geometry checks pass; physical display comparisons remain open.
- Compare startup, menu, viewport and HUD frames for each supported edition
  against SKProject and original-media captures. Verify outdoor HUD and input
  ownership separately. Scripted DOS arrival and the Amiga stat-bar regression
  cover only the tested paths.
- Verify native teleporter field pixels and interactive visibility against an
  instrumented original. The source-owned renderer resolves per-cell RAW4
  geometry, mask and flip. Maskless source cells 0, 3, 6 and 11 now use the
  packed special-effects blitter and shared source RNG when the original
  backbuffer is active. Original DOS map 26 `(2,4,north)` verifies active
  cell 3 and two source RNG draws. The earlier map-3 and map-2 tile-class-5
  poses are inactive under the source visibility and active-bit gate; they
  correctly draw no effect and consume no source RNG.
  All 16 source cells now use the packed blitter when the source RNG and
  original backbuffer are available. Active map-26 poses verify even-width
  mirrored and unmirrored masks (cells 5 and 4) and an odd-width mirrored
  mask (cell 2), each with an accepted frame and two source RNG draws. The
  decoded-image path remains for synthetic scenes without source RNG. Full
  framebuffer parity, light/palette behavior, other edition crops and
  moving/hidden teleporter cases remain open. The DOS map-41 DB1 teleporter
  has a movement fixture but is not a visible tile-class-5 effect fixture.
- Amiga inventory graphics are decoded, but pointer-to-slot input remains
  unresolved. SKProject v5 `uiinput.cpp` maps already-decoded events 20..65
  to inventory slots; it does not define Amiga pointer coordinates or their
  event IDs. The Mac route reconstructs Mac-specific A5 resource tables and
  cannot supply Amiga hitboxes. The locally provided Amiga media contains
  installer disks and `dm2_arcsplit` payload pieces, not an installed
  executable with a presently authenticated Amiga slot table. Recover and
  disassemble the installed Amiga input owner or find a source-level Amiga
  reference before binding slot clicks; decoded CHARSHEET pixels alone do not
  prove hit regions.
- Continue gameplay and campaign verification using the DMWeb DM2 maps and
  walkthroughs and Greatstone's map, FTL and PAK format references. Both sites
  are accessed over HTTP. Full DM2 completion remains unverified.
2026-12-15 DOS HUD: A retail save verifies leader switching with a held
object and unchanged slot stat colors at the runtime HUD boundary. Verify
physical name and stat colors on display. A separate retail save verifies
pointer selection and the rendered HUD leader change.
2026-12-15 viewport projectile ordering: the draw-slot candidate now
uses the object direction independently of movement. Bind the actual
carried ObjectID to the live projectile snapshot and verify SKProject's
special magic and cloud cases before admitting the key for painter order.

2026-12-15 door follow-up

- Verify custom wall buttons and remote door messages independently of
  physical door buttons. Check door graphics and animation across editions.

2026-12-15 DOS moneybox: The retail backup verifies denomination ordering
and rejection of a non-currency deposit. A synthetic in-memory stack
passes withdrawal and return. Verify an authentic currency transfer and
test other editions.

2026-12-15 DOS viewport follow-up: Native floor and ceiling clipping is
covered by retail pixel tests. Moving views and other platforms still
need visual comparison.

2026-12-16 DOS wall controls: Verify sealed-button interactions and multiple
actuators on the same wall face against retail state. Key insertion, retrieval
and controlled recycling pass DOS EN/FR fixture tests. Recycling still
requires a raw record slot that the dungeon can represent.


2026-12-16: The runtime now follows DOS wall-alcove record chains to the
source end marker with dynamically sized render plans; SKProject's 32-entry
displacement initialization is not a chain-length limit. The real-GDAT
renderer regression draws all 40 rows with original DOS and English Macintosh
graphics. FM Towns currently has no suitable loadable WALL_GFX base in its
graphics set, so that case skips. The test repeats one authentic item material
and does not validate a 40-record source chain. Still compare placement and
clipping pixel-for-pixel against retail, verify side views and longer stacks,
and cover Mac/Amiga record chains. Missing item graphics now block the
alcove's source-material receipt.
2026-12-16 follow-up: a valid alcove item fully outside its parent clip is now
classified as clipped rather than invalid, so it no longer blocks visible
wall material or button routing. Authentic DOS EN/FR door-button regressions
and native Mac/Amiga/FMTowns new-game routes pass. Exact alcove pixel parity,
side views, long source chains, and Mac/Amiga chain coverage remain open.

2026-12-16 DOSBox-X original startup capture follow-up: the harness now keeps
the PID-owned SDL drawable separate from its window-manager frame and maps
source coordinates through the drawable's actual screen bounds. This fixed
the click origin mismatch. With the local extracted DOS media, the first click
advanced the start sequence to the Resume/New/Quit menu; a second click on
`New` began loading and reached the in-game control shell. Six raw captures
from that first route passed the frame-health gate, but mostly covered loading.
A refined route selected `New`, waited for the dungeon load, then captured the
first active view and three arrow-button moves. All four 320x200 frames were
distinct and passed the frame-health gate; they show the initial corridor,
changed wall/sign views, and the top-left HUD. This confirms original DOS
startup-to-dungeon input and capture. The Firestaff runtime frame was captured
at map 0 `(1,8)`, facing north, game tick 0. The original route does not certify
its map/pose transition, so these captures are not a same-pose pair. The
viewport crop differs at 26,785 of 30,464 pixels (mean absolute RGB difference
33.9/29.2/10.8); HUD content and the right panel differ. The Firestaff indexed
PNG maps index 13 to bright green, while the DOS interface RGB6 palette maps
it to brown; the indexed export does not certify presentation colors. The
images and numeric comparison remained in `/dev/shm` and
are not promoted as repository assets. This closes the missing-capture gap,
not the parity gap. DMWeb's HTTP DM2 platform comparison documents the PC
256-color version. SKProject's `SKULLWIN/c_gui_vp.cpp:793-820` applies a local
palette when available, otherwise performs the scene-light `B073` transaction;
`SKULLWIN/c_querydb.cpp:228-257` shows format-gated local palette lookup. An
authentic start-map material probe records floor field 0 as IMG9 (224x84) and
ceiling field 1 as U4 (224x44), graphicsset 4. The current source path already
remaps the U4 plane palette and preserves IMG9 index identity; the remaining
ceiling color gap is not explained by this path. Verify the active light,
source palette/display RGB6 and same-pose original frame before changing color
handling. Do not change the shared display palette for this scene-only issue.
The focused DOS real-media regression `test_dm2_v1_gdat_scene_plan_viewport_real_data`
was rebuilt on source commit `6fb0591e13` and passes all six canonical G1
GRAPHICSSET floor/ceiling plans against the local DOS-English archive. It
verifies source pixel identity, clipping and plane presentation receipts; it
does not compare the captured indexed PNG against SDL output or retail at the
same pose. The apparent green strip may come from the PNG palette rather than
the game frame. The DOS start-map ceiling is U4 with a DOS
local palette; only the FM Towns U4 route uses physical palette indexes. The
existing capture PNG's indexed palette maps color 13 to bright green, whereas
the DOS interface RGB6 source maps index 13 to brown. Confirm the capture's
actual presentation palette and get a same-pose reference before changing the
DOS U4 material/light transform.
SKProject confirms `0xD7` is New Game and that
the new dungeon loader initializes the party view without another menu step;
its initial champion marker comes from the dungeon at
`SKWINSPX/src/v5/startend.cpp:1152-1245` in the local SKProject mirror on
TRV2. The
capture artifacts and temporary DOSBox-X process remained local; no game data
was copied.

2026-12-20 local DOSBox-X reference capture: a user-space DOSBox-X 2026.08.02
under private Xvfb reached the original DOS New Game dungeon from the local
archive. The host XGetImage backend produced a healthy 320x200 first view
after the visible New menu selection at `(110,69)` and a later view after a
held forward-button press at `(274,140)`. A quick arrow-key tap and a short
click did not prove movement; the held press changed the cave artwork, and a
short reverse press changed it again. The original first view and Firestaff's
accepted map-0 `(1,8,north)` frame show the same cave layout, but the original
action-hand area at the upper right contains item/panel graphics absent from
Firestaff's first frame. The original executable's map coordinate, tick,
panel mode and active light were not instrumented, so these captures are a
visual reference, not a certified same-pose pixel pair. Keep the right-panel
`DM2_UPDATE_RIGHT_PANEL` path and exact wall/object parity open. Captures and
the extracted media stayed in ignored local scratch; the emulator and Xvfb
processes were stopped.
The reproducible capture route was `wait:60000 click:110,69 wait:15000
shot:entry press:274,140 wait:500 release wait:2000 shot:forward` at fixed
50,000 DOSBox cycles; both frames passed the raw 320x200 health gate. The
button's held-input repeat count and final source party coordinate remain
unverified, so `shot:forward` is a route label, not a map-coordinate claim.
The selected-hand branch depends on `party.curacthero` and right-panel refresh
state in SKProject `skguidrw.cpp::DM2_UPDATE_RIGHT_PANEL`. Firestaff has a
selected-hand source collector, but New Game clears its active-hero state.
Trace the original entry event that selects the hand before changing that
state; the panel difference alone does not justify forcing a hero selection.

2026-12-16 DM2 DOS right-panel refresh audit: `DM2_ACTIVATE_ACTION_HAND`
synchronously calls `DM2_UPDATE_RIGHT_PANEL` in the source; Firestaff's
`dm2_v1_UPDATE_RIGHT_PANEL` helper only maps a transmitted UI event to a mode
receipt and has no production M11 caller or draw/flush owner. The named-symbol
rows for `UPDATE_RIGHT_PANEL` and `DM2_UPDATE_RIGHT_PANEL` were incorrectly
marked complete and now remain partial. Bind the real event and panel mode to
the live runtime, implement the source panel branch with authenticated GDAT
commands, and verify the input-to-redraw path against retail. Do not equate the
receipt helper with a rendered panel.
An authentic DOS New Game pointer click at `(239,50)` now has an end-to-end
regression: PC event 116 selects Torham's action hand and changes the rendered
right panel while leaving the dungeon viewport intact. The original DOS
capture still differs in the first-frame upper-right panel; identify the
source startup state and compare a matched post-click panel before changing
its initial selection or declaring visual parity.

2026-12-16 DM2 DOS map direction: the adjacent tile lookup now uses the same active saved-map owner as scout navigation. SKWIN/SkWinCore.cpp:41785 reads GET_TILE_VALUE from the current map. Edge behavior and same-pose retail rendering still need verification.

2026-12-16 DM2 DOS saved-map stairs: source tile bits and facing now produce the stair summary directly from the saved tile, with DB0..DB3 filtered through the live record pools. SKWINDOS/dm2byf.cpp:5635-5700,5770-5782 supplies the source path. Retail visual verification remains open.

2026-12-16 DM2 DOS saved-map doors now use the live tile and root for the source summary. Cross-view doors are supported when the adjacent root is empty or DB4 and later; DB0..DB3 still require the full ornament query (SKWINDOS/dm2byf.cpp:5667-5700).

2026-12-16 DM2 DOS cross-view doors at the map edge treat the absent neighboring record as the source end marker (SKWINDOS/dm2byc.cpp:914-935). Interior neighbors retain their record checks.

2026-12-16 DM2 DOS mounted-map borders now retain the synthesized 0xe0 tile and end-marker summary instead of querying a nonexistent dungeon square. Saved-map borders now use live passage and teleporter state for the border value. Passage-shaped border summaries remain open.

2026-12-16 DM2 PC JewelCase now admits the DOS magic-map renderer, matching its existing click route and PC framebuffer. The renderer still requires the edition’s own GDAT rectangles, palette and images. Original JewelCase visual verification remains open.

2026-12-16 DM2 DOS saved class-7 tiles retain their saved record root as required by the early SKW_SUMMARIZE_STONE_ROOM return.

2026-12-16 DM2 DOS mounted passage borders now resolve source wall decorations and suppress alcoves outside the map using GDAT metadata. SKWIN/SkWinCore.cpp:9298-9328 describes the boundary rule. Saved passage-border decoration still requires saved graphics-table provenance.

2026-12-16 DM2 DOS saved passage borders now read wall decoration tables and the random seed from the bounded SKSAVE body, respecting its word order. The mounted dungeon is no longer used for those tables.

2026-12-16 DM2 DOS saved class-1/2/6 empty-root summaries now use the saved tile and saved graphics-style descriptor. The map renderer and floor-object summaries also select the saved descriptor. Record-bearing decoration branches remain incomplete.

2026-12-16 DM2 DOS class-6 tiles without bit 0x04 and with empty roots now produce the source plain-wall summary for mounted and saved maps. SKW_SUMMARIZE_STONE_ROOM case 6 leaves the ornament words unset.

2026-12-16 DM2 DOS saved class-0 walls now use the saved decoration table and retain roots at DB4 and later. DB0..DB3 wall ornament records still require the full source query.

2026-12-16 DM2 DOS wall summaries now follow the selected map’s decoration table for overlapping maps as well. Mounted walls with DB4+ roots share the same source path as saved walls.

2026-12-16 DM2 DOS map walls skip DB0/DB1 roots as SKW_0cee_1a46 does and suppress decorations on neighboring door sides. DB2/DB3 still require the complete wall ornament query.

2026-12-16 DM2 DOS wall summaries now query DB2/DB3 through the source-shaped ornament walker against live record pools. The query retains saved word order and detects cyclic chains. Same-pose retail verification remains open.

2026-12-16 DM2 resumed movement now reads the saved tile owner for
collision, stair and pit transitions, and stair-facing queries. Mounted games
retain their original tile decoding. Resume transitions still require
original-media runtime verification.

2026-12-16 DM2 DOS teleporter map summaries now traverse the complete
DB0..DB3 prefix with cycle detection. Long valid chains no longer fail at
the previous 64-record limit. Original-media coverage remains open.
Saved stair and door summaries use the same traversal instead of the
previous 256-record limit. Door-side ornament handling remains open.
Resume tile reads now reject mismatched saved and mounted map dimensions
before indexing the saved tile span.
Cross-view doors now query front-side ornaments from the adjacent live
record chain using the selected map's decoration table, for mounted and
saved maps. Same-pose original-media comparison remains open.

2026-12-16 DM2 floor summaries skip DB0/DB1 before retaining the
drawable root. Saved floor and pit summaries no longer discard unresolved
DB2/DB3 chains by reporting an empty root. Floor decoration on these chains remains open.

DM2 floor summaries now resolve DB2 text and DB3 actuator decorations using
the source floor table and animation rules. Original-media comparison
remains open.

DM2 pit and class-6 floor summaries now share the source floor record walk,
including the open-pit base and class-6 text frame condition.

2026-12-16 DM2 PC JewelCase now routes magic-map clicks through the same
handler as its admitted renderer. Original-media input verification remains open.
The JewelCase route resolves map and rune rectangles from its own GDAT
because the shared PC input owner admits only English/French graphics hashes.

The magic-map teleporter lookup now follows the complete live record chain
with cycle detection, matching SKProject _0cee_0897. Long-chain retail
rendering remains unverified.
The PC magic-map panel now applies the source checker overlay when its
mana flag is absent or its disabled flag is set. Retail overlay comparison
remains open.
The PC magic-map destination marker now follows the source first-match
scan and resolves upper/lower alternatives. Same-pose retail comparison
remains open.
Scout-map rendering now derives the center and pixel offsets from the
minion’s source 5x5 position. Retail comparison during movement remains open.
Scout-map clicks now use the last rendered destination marker state for
vertical redirects. Original-media interaction verification remains open.

2026-12-18 DB7 scroll survey follow-up: the DOS-English production eye path
now resolves the held DB7 record's W2 text selector, decodes dungeon phrase
text or loads GDAT scroll text, and draws both source scroll images plus
wrapped, vertically centered source-font lines. The authentic real-media
test found a runtime DB7 record and verified source-font pixels after
opening the eye. A coordinate mismatch in the first attempt was fixed by
matching SKProject's 1x1 QUERY_BLIT_RECT anchor for rect 0x230; rect 0x1ee
still uses its expanded RAW4 text width. Runtime FORMAT_SKSTR substitutions,
unverified GDAT-text mode, localized text and non-DOS variants remain open.
2026-12-18 champion-bones survey follow-up: DOS GET_ITEM_NAME keeps the
generic GDAT item label and separately publishes an owner index from W2 bits
14..15 when it is below the live party count. Firestaff now preserves that
label in the leader-hand survey, exposes the validated owner in its runtime
receipt, and renders the label in the eye panel. The DOS-English real-media
test found DB record 0x2814 (cls1 0x15/cls2 0), verified owner 0 and matched
88 rendered source-font pixels. Invalid/out-of-party owners, other languages
and non-DOS runtime bindings remain unverified. Reference: SKWINDOS/dm2bya.cpp
1562-1573, SKWINDOS/dm2byf.cpp:725.
2026-12-18 DM2 DOS item survey follow-up: the live eye-held query now resolves
charge bars for chargeable DB5/6/10 items and class stat bars for DB5/6/8 from
their source DB fields. The real-media survey test requires the supplied held
item to expose bars and compares their filled, remainder and background
pixels against scaled RAW4 geometry, masking only overlaid rune/value text.
Charge reads use DB W2 at byte offset 2 (four-byte records); command charge
updates, source activation checks and keyhole retrieval use the same source
field without touching the following record link. Missing optional DBSPEC and
CMDSTR values follow DOS zero defaults, and failed action postconditions do
not consume charge. The DOS-English M11 real-media test passes. French DOS,
other platform variants, and every chargeable/stat-bearing class still need
coverage. References: SKProject SKWINDOS/dm2byf.cpp:716-812,
dm2byb.cpp:883-898 and c_rect.cpp:640-682.

2026-12-19 actuator 0x2e tile split: DOS `SKWINDOS/dm2bya.cpp:5925-5943`
uses wall 0x2e to allocate a creature; SPX v4
`SKWINSPX/src/v4/skevent.cpp:1439-1460` has the corresponding wall-generator
branch. DOS `dm2bya.cpp:6187-6211` and SPX v5
`SKWINSPX/src/v5/sktimprc.cpp:3122-3160` instead decode floor 0x2e to move
and rotate the party through `R_3BF83`/`DM2_map_3BF83`. DOS
`dm2bya.cpp:3399-3435` confirms the party record, cross-map load and squad
rotation. Firestaff now binds the DOS wall generator to the live DB4/CAII
owner. An original DOS DUNGEON.DAT record-graph survey found many 0x2e
records across the campaign, all on wall tiles. A separate SKSAVE0 fixture
selects map 1 and proves the original wall actuator at (14,7) creates a
type-42 creature at (8,6), with source HP range, CAII slot and W8 animation
override. Its nonzero action does not spawn. This proves a forced timer and
postconditions, not natural activation or all generator variants. The same
fixture now injects an action-zero timer into the original map-1 relay at
(12,13), then observes the original tick generator and wall generator create
the DB4/CAII creature. The chain previously failed because C integer
promotion let W4's high bits leak into the tick generator's action and
continuation fields; 16-bit source bit extraction fixes it. The floor
party-move branch now decodes DOS W4/W6 and moves and rotates the party on
the timer map when a single floor actuator owns the tile. A source-shaped
in-memory DB3 fixture on original DOS map 22 verifies a forced type-0x04
timer, same-map position, facing and one hero's formation rotation; an
out-of-bounds destination rejects without changing them. The original
archive has no floor 0x2e record, so natural activation is unproven. A
second source-shaped timer verifies a map-9 to map-22 move, facing and one
hero's formation rotation, following an out-of-bounds cross-map rejection
that leaves the party unchanged. A subsequent frame is runtime-owned with
GDAT bound and has the same material-valid result as a direct selection of
the same map-22 pose; both are currently false. `LOAD_NEWMAP` side effects
and visual parity, mixed-actuator tile order, other editions, and
remaining squad/record side effects still need source parity evidence.

The original map-1 generator at (14,7), side 3, is targeted by the
type-0x1e tick generator at (14,10), side 3. That tick generator starts with
its enable bit clear. A type-0x3d relay at (12,13), side 0, and a type-0x1d
counter on the generator tile target the tick generator. The map-1 record
graph has no same-map link into the relay, and a survey of all original DOS
type-0x16 cross-map actuators found none targeting that relay. The original
DOS SKSAVE corpus also has no pending source c_tim type-0x04 message into
that relay. Determine the player's actual trigger before claiming natural
activation. The current viewport wall-click path handles switches, buttons,
keyholes and alcoves but rejects other source types, so it cannot yet
establish that the relay is player-clickable.

## Ornate animator sound follow-up

Find an authentic type-0x32 activation with matching audible-map ownership
and verify positive queue admission, delayed timer consumption and playback.
The map-22 SKSAVE0 timer fixture only proves the request and map-gate rejection.

## DOS dungeon artifact reproduction and alcove visibility

2026-12-23 update: the latest user screenshot identifies map 0 `(1,3,N)`.
A local original DOS executable capture at that pose remained visually stable
through 20 idle seconds; Firestaff previously cycled a large cyan machine
over the cave side wall every four ticks. The WALL_GFX image-field stride fix
and four-phase original-media regression are recorded in DONE-dm2.md. Earlier
searches below preceded this exact-pose reproduction. Verify additional
reported artifact poses independently; this one fix does not establish full
dungeon visual parity.

The original-media regression also walks five normal forward inputs from
New Game to `(1,3,N)` and samples four idle phases there. Its nine changed
viewport RGB pixels match the direct-pose phase count, so ordinary movement
does not restore the large cyan blink at this pose. The later photographed
foreground fragments still need an identified pose and matched capture.

The separately mounted FM Towns archive now has a focused New Game walk and
four-phase indexed viewport gate at the same pose: at most 113 of 30,464
pixels change. Compare the FM Towns executable's same route, tick and RGB
palette before claiming cross-edition visual parity. The later photographed
foreground fragments remain unlocalized.

A local DOSBox-X recapture of the authenticated New Game startup corridor
reproduces the earlier original-executable first cave frame byte for byte.
The current Firestaff walk has a closely overlapping nonblack cave silhouette
at the apparent start pose, but scaled host readback and an uninstrumented
original tick prevent a pixel parity claim. The user's large cyan machine
and floor objects remain absent from this corridor. Locate a reachable live
pose containing those original objects, then capture its DOS and Firestaff
frames with recorded map, coordinates, facing and tick before changing the
renderer. The scratch captures are under `.codex-scratch/dm2-emulator/`.
The same scratch directory contains a pcrecomp LE/PE reconstruction and
function catalog for the original DOS executable. Identify the specific
viewport blit and clipping routines in that catalog, then compare their
branches with SKProject before attributing the photographed fragments to
stale-frame composition or changing Firestaff's painter.
A focused original-media regression now finds zero complete-frame differences
between reused and cleared host buffers after three controlled New Game
scene changes (map-0 machine corridor, map-3 and map-20 creatures). This
excludes retained host pixels in those poses only; the photographed scene
and any source backbuffer or progression-dependent draw-order issue remain
unresolved.

The user supplied two DOS dungeon photos with a large blue and grey graphic
on the left in one view. The palette appears correct. Local New Game captures
at map 0 `(1,8)` through `(1,1)` in all four facings (32 presented frames)
do not reproduce that scene. A scratch-only direct-pose scan then captured
all 33 map-0 square-type-1 cells in four facings (132 frames); none resembles
the photographed objects. One direct-pose frame at `(3,4,dir1)` was black,
so this is a visual search, not proof of navigable-world or map-wide parity.
The scratch contact sheets and pose index are in
`.codex-scratch/dm2-map0-scan/`. A further scratch scan captured 3,956
frames across maps 1–8 and 552 across maps 16–18, covering each
square-type-1 cell in four directions. None matched the photos. Maps 1–8
and 18 show rock walls, map 16 is outdoors, and the photographed root-wall
style occurs on map 0. Direct pose scans can omit progression-dependent
objects; the ranked sheets in `.codex-scratch/dm2-maps1-8-scan/` and
`.codex-scratch/dm2-maps16-18-scan/` are search aids, not parity proof.
A subsequent scratch-only scan sampled 6,216 square-type-1 poses on maps
9–31. Grayscale wall-edge ranking suggested map 13 `(3,3,dir1)` and map 20
`(9,4,dir3)` as possible shapes for the second photo, but their direct-pose
frames lack its foreground objects. The first photo's large cyan machine
still has no defensible asset or pose match. The scan used a locally adapted
diagnostic executable; its contact sheet and pose list are in
`.codex-scratch/dm2-maps09-31-scan/`. These are visual search leads only.
A compatible scratch diagnostic then rendered both candidates in the current
New Game state. Each frame was admitted, but each had zero live DB5/DB9
static-object delivery plans. Neither direct pose can explain the foreground
objects in the photos; progression-dependent records remain possible. The
diagnostic and output remain under `.codex-scratch/`.
An additional scratch diagnostic replayed the 132 map-0 square-type-1
direct poses in the DOS New Game state. It initially found seven east-facing
frames blocked by an empty alcove wall chain. After the source-backed
end-marker fix in DONE-dm2.md, all 132 frames are admitted and none reports
a fallback item or creature draw. This excludes those fallback draws only
in the direct-pose New Game state; it does not identify the photographed
pose or exclude progression-dependent record and draw-order errors. The
probe is `.codex-scratch/dm2-map0-fallback-scan.c`.
A later local DOSBox-X input replay reached map 0 `(2,4,N)` from New Game
by walking north four squares, turning east, walking one square, then
turning north. A Firestaff replay of the same inputs reached the same pose.
On 2026-12-22, a new Linux DOSBox-X 2026.08.02 replay used the local DOS
archive, a private X server, fixed 100,000 cycles, and cursor-free XGetImage
host capture. Clicking New at `(116,60)`, then four forward controls, a right
turn, one forward control and a left turn yielded seven distinct 320x200
original-executable frames. The last normalized full-frame
SHA-256 was
`f59f7960bb19f739293feb1d54b7f6e04d60bc46bef1fd1ed18070db255776eb`.
One further forward move and four facings also yielded distinct frames. None
shows the photographed foreground objects. A paired Firestaff replay agrees
visually through the first three forward controls. The fourth frame differs,
and the original route has no independent pose trace; a movement input may
have been rejected during animation. These captures are under
`.codex-scratch/dm2-emulator-xvfb*/`; they establish original executable
pixels for this input sequence, not an exact same-pose, indexed-pixel or
aligned-tick parity claim.
An independent replay with three seconds between forward clicks reproduced
the original right-wall machine in the fourth frame (viewport capture SHA-256
`a06811284ed1ee644d5f54ff8329e6649fafa80205364ccb2e5050d06525fb99`).
Firestaff's default headless New Game script reports `(1,4,N)` after four
forward inputs and also draws the machine on the right. The earlier live
window image logged `(1,4,N)` but showed a large left machine. This narrows
the live discrepancy to frame timing or another state difference in the
interactive path; its exact cause is unverified. The slow original replay is
under `.codex-scratch/dm2-emulator-xvfb-slow/`, and the headless Firestaff
frame is under `.codex-scratch/dm2-default-probe/`.
2026-12-22 live-window follow-up: a fresh X11 run against the exact DOS EN
archive captured every northward move from `(1,8,N)`. At the logged
`(1,5,N)` pose its right-wall machine was visible 0.1 s after the click but
absent from a capture about 3 s later, without another movement input. The
same pose's renderer trace cycled through four frame hashes. Seven original
DOSBox-X host captures after three forward moves, spaced by 137, 241, 373,
719, 101 and 809 ms, each retained 159 blue pixels in the right-machine
crop. Their viewport differences were confined to the pointer area. The
capture harness intentionally reports failure for duplicate full frames;
the raw frames remain under `.codex-scratch/dm2-emulator-xvfb-stationary-jitter/`.
A temporary read-only GDAT probe found WALL_GFX/91 image fields 0, 1, 4 and
5 loadable, fields 2 and 3 absent, and a four-frame animation word. The
probe was removed. Source and Firestaff image-field formulas agree, but the
original executable's game tick was not measured, so this evidence does not
yet distinguish timer cadence from image-query or composition behavior.
A read-only DOS New Game map-0 scan rendered all 132 floor-facing poses in its
7x10 grid from the initial state. Every frame was accepted and reported zero
item and creature material-plan commands. Contact sheets and the task-local
scanner are under `.codex-scratch/dm2-map0-contact-*`. A separate normal X11
New Game run held the starting `(1,8,N)` pose for 60 s: seven captures showed
the wall-machine animation but none of the two photographed foreground
objects (`.codex-scratch/dm2-live-idle/`). The direct-pose scan does not run
movement sensors, and the idle check covers only the starting square. Their
absence therefore narrows the next reproduction to the user's later route or
state; it does not identify the photographed pose or the object pass.
The user reattached two 5712x3213 New Game photographs. Their cave backdrop
and three blue/yellow foreground fragments stay in the same positions while
the cyan wall machinery changes phase, so the pair is evidence of one pose
at two times rather than a movement route. A task-local retained-frame probe
redrew each of the 132 initial map-0 poses once from zero and once from a
255-filled host framebuffer. All 132 full 320x200 indexed outputs matched
exactly (`.codex-scratch/dm2-retained-frame-probe.log`), ruling out retained
host pixels for those direct-pose draws. The photographed pose and its
progression state are still unknown; this probe does not exclude a runtime
overlay, later-map object, or earlier gameplay transition.
A scratch New Game phase scan then rendered four consecutive ticks for each
of the same 132 floor-facing poses (528 admitted frames); every frame still
reported zero item and creature material-plan commands. A separate public
input route turned east, walked twice and turned south then west from the
New Game start, reaching map 0 `(3,8,W)` with five accepted commands. Its
live cave frame lacks the photographed fragments. The repeated root-wall
art resembles the photos but cannot uniquely identify their tile. These
checks leave later progression and render state as the next reproduction
target rather than proving the reported artifact fixed.
The original DOS executable accepted the same five mouse commands under a
local fixed-cycle DOSBox-X run. Its final 224x136 west-facing cave crop and
the Firestaff public-route crop both lack the fragments; the source crop is
under `.codex-scratch/dm2-photo-pose-original/`. Four further original host
shots at that pose were byte-identical and therefore intentionally failed
the capture harness's distinct-frame health gate. Firestaff's matching
public-route viewport stayed byte-identical over 64 runtime ticks. The
photograph's upper cave texture correlates most closely with this capture
among the six frames of that route, but other map-0 poses reuse much of the
same wall art. Without a confirmed tile and a fresh current-build symptom,
the visual match cannot establish that the reported artifact is fixed or
attribute the extra machinery to a specific painter pass.
A further scratch public-input sweep restarted DOS New Game for each of the
132 map-0 floor-facing poses, then drove a shortest sequence of actual turn
and forward inputs to that pose. Every intermediate pose matched the planned
coordinate and facing, all 132 target frames were admitted, and four extra
runtime frames at each target (528 total) reported zero item and creature
material-plan commands. A separate continuous 57-action tour, including 40
forward moves, reached all 33 map-0 floor cells in one New Game. All action
poses and frames were admitted; eight more captures across 128 idle ticks at
the endpoint likewise reported zero item and creature commands. The contact
sheet (`.codex-scratch/dm2-map0-continuous-contact.png`) shows no photographed
foreground fragments. These checks cover map-0 movement through normal
input, but not every longer route, later map, or interaction. The user's
current build could not be retested, so the reported artifact remains open.
The paired viewport capture under `.codex-scratch/dm2-emulator/` aligns the
two machine housings, but the original machine display stayed dark blue while
the pre-fix Firestaff renderer painted it bright cyan. A second original
capture about ten seconds
later changed only 142 of 30,464 viewport RGB pixels; sixteen Firestaff
runtime ticks left its frame unchanged. Host-captured RGB and unaligned
simulation ticks do not establish indexed-pixel or palette parity, and this
pose has not been identified as either user photograph.
The paired-pose wall-ornament plan identifies three `WALL_GFX/91` images,
including the front machine at map 0 `(2,2)`, with fields 0/1. The source
field-1 image is IMG9 with 8-bit pixels and an identity 256-color palette.
A runtime trace reports scene light level 1; the earlier level-zero
diagnostic evaluated a light output argument before
the function that filled it. SKProject `SKWINDOS/dm2byf.cpp:3670-3825`
routes `DRAW_WALL_ORNATE` through `SKW_QUERY_TEMP_PICST`, and
`SKWINDOS/dm2bya.cpp:3494-3520` remaps that image's palette according to
distance and scene light. The authenticated DOS graphics-set 1 has no
loadable category-8/type-7 distance-1 table, so its `R_B073` branch applies.
Firestaff now uses the 256-entry remap for IMG9 ornaments; the original-media
regression and same-pose visual comparison are in DONE-dm2.md. The local
pcrecomp `skull-functions.json` catalog still has no confirmed semantic
match for this routine. Compare aligned original indexed pixels and the
other distance/material branches before claiming full dungeon parity.
The authenticated DOS GRAPHICSSET-5 category-8/type-7 branch now applies its
raw7 table before scene-light remapping (DONE-dm2.md). The DOS 4-bit and
8-bit material paths have focused framebuffer checks; other editions,
fields and distances still need source-pose comparisons.
A scratch replay of the eight walked New Game poses from `(1,8,N)` through
`(2,4,N)`, followed by sixteen stable frames, returned zero source static
object delivery plans and zero item GDAT blits on every frame. Its wall
ornament required and consumed masks matched. This excludes the static-item
pass as the source of grey fragments on that tested route only; it does not
identify the photographed pose or exclude progression-dependent objects.
A fresh `--game dm2` auto-discovery launch chose
the same local DOS English archive as an explicit `--platform pc --data-dir`
launch, and their first four New Game RGB frames matched byte for byte.
The photographed save or coordinates are still needed to identify its tile
pass and compare an aligned original frame. The start-corridor occlusion
regression therefore does not prove this later artifact is fixed.

A separate walked New Game comparison with the original DOS executable now
locates a missing right-wall machine at map 0 `(1,5)` and `(1,4,north)`.
Its source-cell-13 and cell-8 front-face calls are restored and covered by an
authentic-media regression (see DONE-dm2.md). The photographed large left
machine and floor objects remain unmatched to an original executable pose;
the corrected corridor machine does not establish their cause or fix.
The other four SKProject type-3 front-face calls have also been restored
from source, but need reachable original-executable pixel comparisons.

The former DOS `test_dm2_v1_dos_door_button_real_media` failed at its alcove
viewport-pixel assertion on the earlier main baseline. Its first DB3
candidate is outdoor map 16, where the indoor wall-ornament renderer does not
run. The first indoor DB2 candidate is map 6 wall `(10,3)`: a source-plan
trace at the facing pose shows alcove item handles `0x687d` and `0x6408`,
but both `QUERY_BLIT_RECT` placements are wholly clipped by rectangle 3187.
The click transaction changes the record state, but the selected item need
not change viewport pixels. The door/alcove test now checks the click and
inventory transaction separately; DOS EN and FR pass. A focused map-7
real-media regression covers one already visible alcove item. Neither test
locates the photographed scene or proves whether its blue graphic comes from
an ornament or an item pass.

A read-only DOS map-style-2 pose scan found a possible investigation lead at
map 0 `(1,1,north)`: wall `(0,1)` has DB3 handle `0x4c00`, DB2 handle
`0x4969` (W2 `0x02e2`), four DB6 records and one DB9 record. A temporary
ornament trace at that pose included left rectangles `(0,0,31,136)` and
`(0,0,98,136)`; successive direct-pose frames followed a four-frame cycle.
A normal walked capture of the same reported pose showed a narrow left strip.
The probe was removed. It does not identify the user's saved pose or prove a
renderer defect. SKProject `SkWinCore.cpp:9475-9616` and Firestaff's
`dm2_v1_skproject_query_0cee_1a46_ext_impl` agree on the tick-based
resuscitation-actuator frame-selection branch. The authentic DB3 record has
W2 `0x027e`, W4 `0x1084` (once-only set), and wall-GFX ordinal 1 selects
GDAT index 91 with animation field `0x0004`; the observed four-frame cadence
therefore follows the source selector. Compare occlusion and an aligned
original-executable capture before changing this path.

## Floor-item creature admission

The live ordinary-item gate now follows SKProject
`SKULLWIN/c_gui_vp.cpp:3943-4002` for source cells 0 and 3. The original DOS
New Game test proves one grounded block and one floating admission from
test-selected same-square and adjacent-floor poses; see DONE-dm2.md. It does
not prove natural navigation, saved games, every AI flag/5x5 position,
other front-square creature overlaps, creature-associated item zones, or
non-DOS editions. The runtime query mutates the source CAII timer word
through 5x5-position lookup. Two unchanged-tick frames retain the expected
DOS click outcomes, but exact CAII timer-word and longer tick/render order
postconditions remain unverified.

A read-only census found six additional mixed DB4/item squares: map 20
`(5,5)` and `(16,4)`, map 39 `(21,8)`, map 40 `(11,9)`, map 42 `(12,3)`,
and map 43 `(7,8)`. A temporary private-candidate query found a creature
on the first step at all six. Original-media M11 fixtures now verify both
map-20 squares and map 40 `(11,9)` from same-square facing-1 poses: their
items have nonempty material traces, the source creature gate blocks cell-0
clicks, and no accepted item click zone appears. Map 39 `(21,8)` and map 42
`(12,3)` are floor tiles with direction-0 DB10/DB6 records. From facing east,
their records resolve to 5×5 position 16, outside SKProject's 15-slot
center-cell walk; original-media tests confirm the records remain present
but produce no item traces from facing east and do render from facing north.
Map 43 `(7,8)` is also an original-media floor square: DB10 `0xe80d`
precedes DB4 `0x1030`. The item is absent from center-cell material traces
facing north/east because its direction-3 record resolves outside the
15-slot source walk, and present facing south/west. The creature blocks
center-cell pickup in all four facings. Pixel parity and later tick behavior
remain unverified.
Macintosh floor-click query: the bounded fallback for `table1d62b0` step-row
overflow restores original-media direction-2/3 pickup tests, but SKProject
itself reads outside its declared eight-row table. Exact binary behavior for
that undefined read and other Mac item/creature combinations remains open.

DM2 Amiga floor chests: original-media opening, last-child withdrawal and
reinsertion are verified for map-14 DB9 `0x240e`. A held click on that closed
chest places an original potion on its tile. The same eight-child chest can
be emptied through original-media clicks, including its final single-child
cut and an empty-chest click. Verify rollback failures, other empty chests,
chest subtypes and save/reload behavior. A held potion
click on this open eight-child chest is verified to place the potion on its
tile without modifying the child list; other full-chest variants remain
untested. SPX v4
requires GDAT image field `0x48` to be loadable for this path, yet the Amiga
loader's direct query rejects that field while the painted chest click target
exists; reconcile the loader/source discrepancy before claiming the exact
image eligibility gate.
DOS floor-chest interaction is now bound for the tested map-22 DB9 `0xe404`.
The original-media EN/FR M11 path opens it, withdraws its tail child and
reinserts that child, preserving its tile root, the cursor/snapshot and
pool/raw record links. The missing click target came from the bounded
`DM2_query_1c9a_03cf` creature scan: DOS direction 3 reads two rows in
the following data-segment table after `table1d62b0`, and each step is
relative to the input tile. The core helper now models that layout safely.
Original DOS map-18 DB9 `0x240f` is a chest by container type, but its
GDAT class 3 has no loadable `0x14/1/0x48` overlay. An authentic EN/FR
click picks up the whole record, preserving the remaining tile chain and
leaving the chest closed. This is the source fallback, not an empty-chest
opening test. A DOS EN `SKSAVE2.BAK` regression now opens a different,
genuinely saved empty chest (DB9 `0x2403`, map 15 `(20,6)`) and verifies an
unchanged second click. An earlier probe mistook mounted map-18 DB9 `0x240f`
for a saved floor chest; the saved tile chains do not contain that handle.
The saved-world mirror now uses post-load map roots, tiles and records; see
DONE-dm2.md. Other saved chests, DOS FR saved-chest behavior, full-capacity
rejection, rollback failures, save/reload and original-executable pixel
parity remain open. The photographed later DOS dungeon artifact still lacks
an aligned saved pose and original-executable comparison.
The Macintosh adjacent-table bytes remain unverified; its existing
narrow no-creature fallback is retained. The Mac linked floor-pickup test now passes after allowing unused local
wall-ornament entries without F9 through the frame plan. Visible ornaments
still require their exact source F9 material. Other Macintosh maps and
original-executable pixel parity remain open.
2026-12-20 live missile pixels: establish a corrected-save center-cell
current-slot Fireball case and then extend source-order drawing. The creature
replay branch,
other tile passes, clipping and animation variants remain partial. Compare
indexed/RGB output with an instrumented original executable before claiming
full projectile or dungeon pixel parity. The old SKSAVE1 neighboring DB4
chains do not establish valid current-slot DB14 evidence.
2026-12-21 replay-fixture probe (superseded): the earlier DOS Fireball fixture
used an incorrectly decoded save. Its current-slot and woundable DB4
observations cannot verify creature-triggered replay pixels. No saved media
was changed. Establish an admitted same-cell live missile/creature pose before
enabling the recorded seven-slot replay calls in the painter.

2026-12-21 DM2 DOS New Game artifact and Resume HUD comparison:
The two reported New Game photos show foreground machine/object fragments
over a cave scene. Their movement sequence is still unknown, so no exact
same-pose retail comparison or artifact fix is established. A separate
original DOS executable Resume capture selected the second chooser row
(`TREV 1`); the archive slot header and Firestaff SKSAVE1 loader agree on
that identity. Firestaff's matching map-11 `(15,10,2)` M12 Quick Resume
capture painted the full dungeon viewport, but its right action panel was
mostly black before the source-backed squad HUD passes. The normal top HUD
originally included generic green champion
faces; the selected-inventory-hero portrait gate is now corrected and
verified in DONE-dm2.md.
SKProject `SKWIN/SkWinCore.cpp::REFRESH_PLAYER_STAT_DISP` (14588, 14661)
draws a champion picture only for the selected inventory hero.
SKProject `UPDATE_RIGHT_PANEL` (11421-11563) draws hand icons, spell/leader
icons and squad position with no command hero selected. The DOS F5
squad-position backdrop, living-hero formation figures, and visible
spell/leader icon pixels now match original GDAT in New Game and SKSAVE0
Resume, as recorded in DONE-dm2.md. Compare the complete M11 Resume frame
against the original DOS executable capture, including hand actions and
the spell/leader gray overlays in a source cooldown/sleeping state. A focused
New Game sleeping-frame regression now checks visible gray and preserved
pixels in each spell/leader icon outside the full squad overlay (DONE-dm2.md);
the repainted icon regions, cooldown state and matched original frame remain
open.
SKProject `DRAW_SQUAD_POS_INTERFACE` also draws enchantment aura frames,
speed jitter and a sleeping gray overlay; those DOS effects remain open.
The DOS New Game empty-hand images now match all 233 visible source GDAT
pixels across Torham's two activable hands (DONE-dm2.md). Compare the
remaining right-panel state and original-executable pixels at an aligned
New Game tick; the original first-frame capture still has uninstrumented
panel state. This icon fix does not identify the cave artifacts.

2026-12-21 DOS save-mask audit: SKWINDOS
`src/dm2data.cpp:201` defines a 263-byte hero suppression mask. The four
bytes at offsets 171–174 are `E0 FF FF 1F`; Firestaff's old zeroes decoded
SKSAVE1's champion names and inventory incorrectly. The corrected mask
restores TORHAM, BANE, SERI and EQUUS. The focused save-mask, SKSAVE archive,
M11 New Game/Resume, WIELD hit, WIELD calculation/drop, active-creature
moverec and saved Fireball HP-hit tests pass with revised fixtures. The
earlier saved-creature CAII allocation and SKSAVE1 Fireball visual claims
used creatures absent from the correctly decoded save and are invalid. The
new original-media SKSAVE3.bak Fireball fixture proves HP 16 to 11 after a
strengthened cast, but does not verify presented projectile pixels. Find a
valid saved-map visual fixture, an untouched inactive DB4 for CAII allocation,
and an unmodified retail Fireball hit. The photographed New Game
artifacts remain unresolved.

2026-12-22 DOS save-pose survey: a task-local read-only loader inspected the
party pose and four adjacent tiles of all eight bundled SKSAVE0–3 `.dat` and
`.bak` entries. No active creature was adjacent at any saved party pose.
SKSAVE1.dat and `.bak` both start at map 11 `(15,10,2)`, whereas the current
WIELD hit fixture targets map 3 `(8,11)`. A public-input route to a live
target was subsequently verified as described in DONE-dm2.md. The survey
did not alter the archive.

2026-12-22 public WIELD follow-up: SKSAVE1.dat reaches its map-11 DB4
`0x1003` with one north and ten west public moves, followed by a left turn.
Saved retail hero stats and RNG yield a two-damage WIELD hit and two aggregate
skill-0 XP. The WIELD bridge's CAII allocation previously received the
party cell instead of the creature cell, so its first source think timer
could not be queued. The corrected call follows SKProject DOS
`SKWINDOS/dm2byf.cpp::SKW_ATTACK_CREATURE` (6315–6357) and
`SKW_ALLOC_CAII_TO_CREATURE` (2271–2338); one natural think tick now lowers
DB4 HP 160 to 158. The focused original-media test verifies this route.
Compare the same input sequence and timer timing with the original DOS
executable before claiming complete combat parity.

- Compare the complete active DOS squad composition against a matched original
  frame. The isolated aura raster passes original EN/FR resource comparisons.

- Compare complete JewelCase HUD frames against a matched original capture.

- Bind the remaining DOS right-panel dirty sources and compare complete
  interactive HUD frames against the original, including special panels.

## Macintosh inventory object pictures

Inventory and held-chest icons now use the shared source blitter. Verify complete live M11 frames against original media; normal Macintosh item surveys remain open.

The shared Macintosh C8/U8 direct-index blitter is present, but no live
original-media inventory object with that format has been checked. The
retail map-24 `0xa01d` pickup now verifies a C4 local-palette icon in live
M11 (DONE-dm2.md). A scratch census of the same authenticated Mac archive
placed each of its 747 DB5–DB10 record handles in an in-memory hero slot and
resolved the source inventory icon. All 747 returned an icon identity; 744
had a loadable image, and all 744 used 4-bit pixels. The three remaining
icons had no admitted image. A separate metadata scan of image fields
`0x18`–`0x37` for those record-derived category/type pairs found no 8-bit
image. The 8-bit hits from an unrestricted record scan were DB4 creature
handles, not inventory items. The task-local probe and log are under
`.codex-scratch/dm2-mac-c8-census.*`. This sampled one runtime tick and slot
and does not prove every animated mode or alternate Mac edition. Find a
genuine C8/U8 item in another authenticated edition or state before asking
for a live inventory-object pixel comparison; a C8 character-sheet glyph is
already verified separately.
The source click-slot callbacks now pass an isolated high-bit round trip
using that retail Mac record and the authenticated item-fit table (DONE-dm2.md).
The Mac UI still uses the separate boot slot transaction. A private DOS
original-media fixture now verifies a potion spell with an oriented empty
flask handle (DONE-dm2.md). Natural acquisition and casting in a public DOS
route, the Macintosh spell path, and a matched original-executable trace
remain open.

## DM2 V2 3D rendering

The separate original generated cavern material study has verified source
hashes and reproducible local PBR exports. It remains offline: bind it only
after source-keyed wall, floor and door face ownership is established, behind
an explicit V2.2 experimental selector with GDAT fallback. Test seams,
lighting, scale and GPU frame performance in the target renderer. The
derived 2K maps are local build artifacts, not tracked runtime resources.

The optional SDL3 GPU scene prototype compiles and renders a direct-lit cube
on the local Vulkan backend. It is not connected to the playable DM2 V2
viewport. Complete the read-only authenticated geometry and object bridge,
material texture intake, HDR environment and reflections, shadow/contact
shadow passes, HDR postprocessing, temporal AA and motion vectors, UI
composition, platform shader formats and GPU performance tiers described in
`docs/design/DM2_V2_GPU_PIPELINE.md`. Preserve the source-bound 2D viewport
and gameplay timing while qualifying each stage with actual render captures.
The 3x5 raw-tile adapter is verified against the local DOS dungeon. The live
pose receipt now supplies an authoritative map alongside x/y/direction and
rejects disagreement between the runtime and game-state map owners. Bind the
adapter to the live dungeon owner, then add dynamic door/pit/object state
before generating playable geometry. The session snapshot's `party_level`
can be stale after stairs and must not drive the scene.
The first wall/floor mesh adapter is source bounded, but every valid cell's
record overlay remains unresolved. Do not present its output as a playable
scene until dynamic objects, wall ornaments, pit and door geometry are
source-bound and the GPU viewport is composited with the original HUD.
The optional offscreen GPU pass now draws the authenticated wall/floor mesh,
but it uses one flat direct-lit material and omits unresolved geometry. Bind
the live pose and dungeon snapshot into a presentation-only frame owner,
complete the record geometry and materials, and establish GPU-to-SDL
composition before enabling the path in play.
The optional GPU-renderer texture wrapper now provides a same-device
presentation bridge. Integrate it into M11 only after an opt-in GPU renderer
selection and a live scene frame owner are available. Keep the existing
`SDL_Renderer` path and source HUD as fallback on unsupported backends.
The live scene frame owner is now available and passes an authentic DOS
map-20 pose test. It still carries unresolved special tiles and all record
overlays. Do not select the GPU path for normal play until those are modeled
and the M11 viewport-only composition is validated against source captures.
The V2 material snapshot can now expand both authenticated floor and ceiling
commands into owned RGBA pixels. The canonical DOS archive test checks every
pixel for all six G1 graphics styles. The GPU preview does not consume these
textures yet: bind each source plane to the correct 3D surface and validate
its sampling, lighting and visible result against an original capture before
claiming viewport parity.
The accepted frame can now copy all 11 consumed DOS New Game wall panels into
V2 ownership with crop and destination metadata and expand their indexed
pixels into owned RGBA. An accepted DOS panel has a GPU texture byte-readback
test. Bind the uploaded selected panels to verified 3D face projections;
SKProject's source rectangles describe screen-space blits and do not by
themselves prove cube-face UV coordinates. Keep the upload cached across
frames instead of waiting on a fence for every dungeon redraw.
The twelve SKProject D0-D3 center/left/right wall cell identities can now be
associated with the 3x5 source tile capture. Cells outside those rows remain
unresolved; an owning tile still does not determine a physical face or UV.
The accepted DOS New Game wall batch has eleven panels: only six map to this
3x5 capture, while SKProject cells 19, 17, 14, 15 and 9 are side cells outside
it. Extend the capture from source coordinates before attempting complete
wall material projection.
The full SKProject offset lookup binds cells 15 and 17 to authentic wall tiles
outside the capture. Cells 9, 14 and 19 lie beyond the map boundary at this
pose, despite having source wall panels. Resolve the original boundary-wall
rule separately before giving those panels synthetic geometry or UVs.
SKProject `SKWINDOS/dm2byh.cpp:1826-1918` can return a virtual wall or an
out-of-map sentinel depending on neighboring passage tiles; a coordinate
outside the map is not sufficient evidence for either classification.
The DOS New Game boundary panels at cells 9, 14 and 19 now query as `0xe0`
sentinels through the existing source boundary function and carry that
explicit V2 identity. Other poses may return a virtual wall at an edge;
verify those before adding boundary geometry. Neither kind establishes UVs.
The preview's analytic distance fog has an offscreen pixel-difference test,
but its color and density are provisional. Derive and validate atmospheric
parameters from source scene/weather state before treating them as parity.
The live scene now uses the real runtime query for type-4 door state, and an
original-media DOS New Game check confirms that one mounted door reaches the
V2 receipt with its source cell and state. The same mounted test now also
checks the per-tile DB0 record handle and door metadata. Derive panel
orientation, geometry and GDAT materials from that record and map controls;
verify state changes across a live opening animation. Preserve the unresolved
marker when a state or record is unavailable.
The live receipt now selects the mounted map's door graphics slot with the
DB0 type bit. The optional GPU pass samples an owned panel image on a
camera-facing quad. A mounted near-door test now takes the same-frame live
material through GPU readback. Bind that path to source depth and
placement rectangles, then animate the source split/vertical paths before
compositing it in play. The original-media live-frame check covers one DOS
New Game door; other maps, editions and a naturally opening door remain
unverified.
The live receipt now checks the selected mounted `DOORS/dtImage` entry and
retains its field and source receipt hash, with an explicit missing-image
mask. The expanded scene window now reaches distances 2 and 3, with mounted
DOS doors directly selecting image fields 1 and 2. Verify the source
field-zero fallback at those distances. The CPU RGBA8 intake preserves the
source command's raw colorkey and local-to-scene palette mapping. One live
DOS M11 frame now binds a copied door command to the active palette and frame
generation. Synthetic, mounted-image and live-frame offscreen tests verify
GPU upload and sampled quad pixels. Join the tested path to the production
M11 compositor, add source-owned caching and avoid a fence wait during active
frames;
the recorded upload API now avoids its own submission/fence wait and passes a
same-command scene/panel readback. Its bounded eight-entry cache compares full
expanded pixels. Define cache eviction/map-palette lifetime and submit it
through the eventual live frame owner before using it every frame;
match the source crop, placement and intermediate-state split/vertical motion
to SKProject before using it in a playable viewport. The opt-in GPU scene and
door passes now retain and test a shared depth attachment in a synthetic
offscreen cube/door fixture. Derive the panel's position and depth from the
live source plan, then verify matched original-media poses and occlusion.
The closed-door unit-cell adapter now derives its center from the live receipt,
and the mounted DOS map-2 pose confirms that center. Derive width, height,
orientation and opening motion from source evidence or matched captures before
using this provisional quad as playable geometry.
The map-2 test reaches `(19,11,N)` with an in-memory position override, not
through a retail movement route. The existing fixed-cycle DOSBox-X scripts
cover map 0 only, and the surveyed bundled DOS saves provide no documented
pose at this door. Establish a legal route or a separate original-executable
test fixture before treating a map-2 screenshot as a matched gameplay frame.

## Spell Reflector follow-up

The DOS timer `0x1d` first-step energy and launch-cell collision bypass now
pass a constructed DB14 fixture on an occupied tile in the authentic
`SKSAVE3.bak` world. Verify a naturally fired creature missile and the same
rule in other editions. Match a DOS executable trace before
claiming full timer parity; pcrecomp has not attributed this routine.

The DOS saved-session DB15 subtype `0x0e` creation, one-shot expiry and one
incoming Fireball bounce now have original-media fixture coverage. Compare
the bounce and subsequent missile path with a matched original DOS executable
trace; verify other projectile types, sound playback, and the same lifecycle
on Amiga, FM Towns and Macintosh. The normal missile step into an empty tile
passed one pool/raw chain check; verify a failed insertion rollback and
cross-map continuation separately. The GEN2 sound wrapper's class selection
and trailing argument mapping now follow
`SKWINDOS/src/c_sfx.cpp:337-343`;
the DOS cloud, ornate, wall, hero, shooter, merchant and consumption callers
have source-matched argument order. Verify their actual sound entry selection,
timer admission and audible output in live scenes across supported editions.
GEN1/GEN2 now translate source field/index order to the stored GDAT order;
the retail DOS food/water fallback resolves and a live diagnostic reached the
playback backend, but audible output and other sound classes still need
same-scene capture against the DOS original.
An original-media SDL dummy-driver regression also verifies this fallback's
GEN2-to-playback handoff; physical audio capture remains open.
The DOS moneybox and push/pull fixtures currently stop before their sound
paths because their saved record prerequisites are absent in the loaded
fixture; repair those fixtures independently before using them as sound proof.

## DM2 V2 viewport presentation

The opt-in development preview can now capture an accepted live DM2 frame
and submit its source-derived mesh through the GPU frame owner, with embedded
prototype shaders. Verify a walked original-media New Game view in a real
window and compare against a matched retail capture. The opt-in CLI probe has
reached the first DOS New Game frame and checks that the presented GPU capture
differs materially from the V1 fallback; it does not compare against DOS.
The preview omits special
tiles, record overlays, GDAT materials and doors; keep it out of normal play
until those are resolved. It currently requires a SPIR-V-capable SDL GPU
renderer, the experimental CMake option, V2.1 mode and an explicit environment
flag.
The offscreen same-device GPU scene-to-M11 overlay test passes with a
reusable optional frame owner. The mounted DOS `RECT_7` receipt identifies a
224x136 destination at (0,40), and M11 has a one-frame SDL texture hook for
that rectangle. The explicit preview now supplies a GPU texture after an
accepted DM2 frame. An offscreen GPU regression now destroys the SDL renderer
and preview owner, recreates the renderer, queues a fresh preview and checks
the source viewport boundary and a drawn wall pixel. The same synthetic
recreation test also passes with the native X11 SDL GPU window. A separate
X11 launch reached an accepted authentic DOS New Game GPU preview at tick 100;
it did not recreate the renderer during gameplay. Confirm that live-game
lifecycle and compare matched original DOS frames before
enabling V2 for normal play. HDRI
lighting, PBR texture maps, shadows and multi-pass cinematic post-processing
remain unimplemented for the live dungeon. Its optional direct-lit scene pass
now uses an ACES-inspired display tone curve, without changing the V1 HUD.
The GPU target now alpha-blends over the accepted V1 view, preserving source
pixels wherever the provisional mesh does not draw. This removes the opaque
clear-color void but does not fix wall shape, object placement, or source
material mapping; compare those against a matched original DOS capture.
The preview now skips solid cubes in the camera cell and behind it, removing
one large near-plane face from the New Game capture. Forward walls remain
untextured cubes. Replace them with source-bound face geometry and materials,
then compare matched poses against the original DOS executable before
claiming a usable 3D dungeon.
The optional mesh now emits wall faces only where the adjacent captured tile
is a known floor, and emits the floor top only. The DOS New Game source pose
pins one wall front and one corner's exposed-face mask. The standalone GPU
mesh still shows untextured surfaces. The live material pass leaves unresolved
faces transparent over the accepted source view; source panel projection,
overlays, depth and matched original captures remain open.
The opt-in live GPU preview now captures the accepted V1 wall batch, uploads
its original-media RGBA panels, and draws them in source pass order over the
provisional mesh. A missing or stale batch leaves the V1 presentation in place.
This restores source pixels on covered screen regions but does not map them
to physical faces; unresolved faces retain the accepted V1 view. A bounded
exact-pixel GPU cache reuses unchanged panel textures across frames. The live
renderer now also retains the owned CPU wall batch when a same-frame V1
identity check confirms each selected panel, map/plan, RGB palette and color
key. The authenticated DOS New Game test verifies reuse and invalidation; an
X11 tick-100 capture matches the prior uncached capture pixel for pixel.
The optional DOS capture-only diagnostic measures 200 repeats at 23.54–24.11 ms
uncached and 7.11–7.13 ms cached on this machine. Profile the remaining
per-frame pixel-hash scans, GPU cache comparisons and 11 panel draw passes
before claiming a full-frame improvement. Six mounted DOS
New Game panels now bind to exposed mesh faces and their source crops supply
provisional GPU UVs. These are preprojected and already palette-lit source
images; a true unprojected wall albedo, normal and roughness maps, source-faithful floor,
shadows, HDRI, and matched original-executable visual comparison remain open.
Frames with multiple accepted source panels for one physical face currently
fail closed in the optional GPU preview; compose those passes before claiming
coverage beyond the measured DOS New Game pose.
The live wall-material pass now leaves flat floor slabs transparent so the
accepted V1 floor plane remains visible. Reconstruct the source floor as real
3D geometry only after establishing its projection and unlit material; the
GDAT IMG3 floor/ceiling records are viewport planes, not proven tile textures.
Accepted wall panels now retain their source display RGB on bound faces,
avoiding a second lighting pass. The face UV projection is still provisional;
the optional GPU shader now accepts separate linear normal and roughness maps
for unlit PBR materials, but no authenticated live DM2 surface supplies those
maps. Source-backed 3D geometry, HDRI, contact shadows, cinematic post passes,
and matched DOS visual parity remain open.
Unlit PBR textures now use linear sampling while source-display panels retain
nearest sampling. Mipmaps, anisotropic filtering and frame-time measurements
remain open before this can be selected as a production material policy.
The optional GPU preview now renders geometry at 3× logical resolution.
Replace source-display panels with authored DM2 meshes and unlit PBR materials,
then verify lighting, shadows, temporal stability, performance and live
Modern presentation. Higher target resolution alone cannot add source detail.

## Modern creature rendering

The viewport now retains successful source creature blits in draw order and
the volume adapter accepts their selected frames and expands their local
palettes to RGBA. Accepted frames now carry
pose- and generation-bound copies into the live scene snapshot. The optional
GPU preview now draws source-derived creature volumes for eligible frames.
The GPU replays intersecting walls at or ahead of the creature's proven
traversal pass. Unproven rows retain the V1 scheduler's after-walls fallback
order. Verify occlusion, animation, mirroring and performance against
matched original poses for every admitted creature type. Frames with
unresolved overlays still fall back to V1. Extend ordered composition to
these cases before claiming complete live coverage.

## Live creature attacks

Capture a natural DOS encounter and verify the live hit, HP, poison timers,
armor absorption and wake presentation against SKProject and the original
executable. The source body-part armor and resistance path is now bound.
Verify natural encounters with equipped heroes and matched DOS frames,
including wake presentation and poison timing.

Verify natural DOS poison acquisition and timing, including recruitment and simultaneous wound timers. Audit remaining timer producers that still assign slot zero.

## Remaining CONSUME and door ordering coverage

Bind remaining potion effects and their timer/status owners. Kinds 0–3,
5, 7, 8 and 9 now have bounded PC hand transactions. Kind 8 now clears injury bits with the DOS random stream in the bounded
PC hand transaction. Verify natural hand selection, injury recovery,
open-chest weight accounting and command timing against the DOS executable.

Extend door/object ordering to proven same-pass source masks and
standalone missile, stair and teleporter passes. Compare matched DOS
poses with overlapping doors and objects. The strictly nearer object
replay test does not establish full viewport parity.

Run a clean full-tree DOS M11 regression and verify unavailable platform
media and poisoned-status overlap when suitable fixtures are present.

## Remaining EQUIP coverage

Verify natural empty-hand EQUIP selection and light presentation in an
original DOS session. The seeded DOS transaction now transfers light-bearing
equipment and schedules the source light-check path. Matched live light
walks and other platform owners remain unverified. Occupied destinations
remain rejected.

Verify self-enchantment hand selection in a natural DOS session and
source-slot reuse in a focused fixture. Seeded menu and queue-exhaustion
rollback checks now pass.

Verify CREATE_CLOUD in a naturally encountered DOS hand slot. The
seeded retail menu and queue-full rollback are covered.

Verify HERO_ACT selection during natural play and source behavior
outside the bounded delay range. Seeded retail menus and mana
boundaries are covered.

## Remaining LOAD_GDAT_INTERFACE ownership

Verify interface transitions on actuator-bearing squares and resumed
mutable-map ownership. Subtype-15 flag clearing and subtype-16 plain-floor
cross-map movement are covered by seeded DOS tests. Verify a naturally
encountered interface command in DOS play.
Resumed subtype-15 clearing and subtype-16 plain-floor movement now read
saved tile links. Verify natural command selection and additional actuator
and creature interactions on resumed maps.

## Remaining SET_MINION_DESTINATION verification

Verify the command through naturally encountered map items and compare
live map selection with the reference. The seeded DOS test covers
bounded destination updates and rejection, plus the mounted CMDSTR XP and
the live party-pose destination word. Natural map acquisition remains open.

The installed DOS EN hand-row census contains no action 39 row. Verify
action 39 through another authentic edition if one provides it, and
exercise light XP during natural play. DOS EN actions 6 and 38 now pass
through real hand rows with their source XP values. Saved-map dynamic
lighting now includes mutable tile/link identity and reads simple empty cells
from the saved owner. Verify full saved-map light walks and source receipt
helpers for changed record-bearing cells against original captures.

Verify same-pass door occlusion in matched authentic DOS poses. Complete
side-cell post-leaf frame masks and missile-only slot ordering. The
focused synthetic pixel test does not establish full visual parity.

## Modern lighting and camera

DM2 Modern draws the dungeon in 3D, see
[DM2 Modern dungeon view](docs/dm2/dm2_modern_view.md). Open:

- The speed of the side views at 21:9 and 32:9 on a real graphics card.
- The same for the glide of steps and turns.
- A look with macOS and Windows graphics drivers.

The experimental GPU preview is a separate path and stays opt-in. See
[Modern lighting](docs/design/MODERN_3D_LIGHTING.md).

Verify DM2 interface transitions on natural sensor-bearing floors, including
sound-enabled sensors and resumed mutable maps. Seeded type 1/2 timer
transactions are covered; other actuator and creature interactions remain open.

## Remaining lateral door visual verification

Compare lateral D1–D3 doors, moving views and overlapping objects against
matched DOS emulator captures. The source-table and local GDAT binding tests
cover panel and jamb selection and overlapping jamb pixels. Compare complete
frame placement and same-pass occlusion with matched DOS emulator captures.
Verify the player-tile pre-panel frame pass against matched DOS captures.
Verify initial and final frame passes against matched DOS captures, including
static object occlusion and moving-view lighting.
Compare direct 256-color door panel, side-jamb and top-frame lighting
against matched DOS captures. Source-table tests cover all indices and
selected graphics-set conversions. Matched moving views remain open.
