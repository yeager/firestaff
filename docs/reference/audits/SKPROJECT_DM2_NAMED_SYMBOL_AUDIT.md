# skproject DM2 Named Symbol Audit

## Scope

This line-addressable inventory covers callable definitions in the
project-owned `.cpp` files under skproject `SKWIN/` and `SKULLWIN/`, excluding
bundled third-party SDK trees, plus the selected `DM2_ARRANGE_DUNGEON` row in
`SKWINSPX/src/v5/skmap.cpp`. Its source authority is the upstream revision
locked by `docs/parity/DM2_V1_PHASE0_PROVENANCE_GATE.md`:

- Repository: <https://github.com/gbsphenx/skproject>
- Locked commit: `2c59a2c5a7978923ff5c822c15c3479e4d448493`

The companion `SKPROJECT_DM2_NAMED_SYMBOL_AUDIT.tsv` is the machine-readable
ledger, with one row per named definition. Each row records a Firestaff
candidate, a disposition, and notes. An implementation disposition may cover
a narrow function slice and does not by itself prove integration into a
playable game route or parity on every supported platform.

This is not yet a complete functional audit of callable skproject source. The
repository README identifies `SKWINSPX` as its newer unified
Windows/Linux/DOS engine; the disposition ledger below covers the older
`SKWIN`/`SKULLWIN` trees plus one selected SPX definition. `SKWINDOS` is also
outside that ledger. The supplemental
`SKPROJECT_DM2_ACTIVE_SOURCE_INVENTORY.tsv` lists definitions from
`SKWINSPX/src`, `SKWINDOS/src`, legacy top-level `SKWINDOS/`, and two
`SKULLWIN/` cross-variant rows, plus the flattened v5
`SKW_CALC_PLAYER_WEIGHT` trace missed by ctags: 3,938 location-specific rows,
3,635 distinct names, and 303 repeated-name definitions. The separate
source-review ledger currently overrides locations within that inventory; the
machine-readable backlog and verifier below are authoritative for current
status counts. Three supplemental/manual source rows are not represented in
the 3,938-row backlog, and eight cross-variant review rows are not in the
supplemental inventory. The review ledger contains 1,108 rows; these counts
must not be added directly to the location inventory.

DOS `SKW_RETRIEVE_ITEM_BONUS` and SPX v5 `DM2_RETRIEVE_ITEM_BONUS` use the
conditional gate and low-byte signed result; SPX v4 `RETRIEVE_ITEM_BONUS`
returns and direction-negates the full signed 16-bit DBSPEC word. Firestaff
has edition-specific helpers for these return widths and DOS's distinct
context gate. All three active-source rows remain partial because source
caller-to-edition routing and production runtime binding across supported
platforms remain unproven. Exact name overlap with the older ledger is only a
search hint, not proof of semantic parity. Editor and asset-tool trees
(`DM2GDED`, `DMDC2`, and `Utils`) are excluded because they do not implement
the game runtime.

## Inventory

| Source set | Definitions | Result |
|---|---:|---|
| Project-owned `.cpp` in `SKWIN/` and `SKULLWIN/`, plus selected `DM2_ARRANGE_DUNGEON` | 1,762 | Callable-definition rows in the disposition ledger |
| `SKWINSPX/src`, `SKWIN/`, `SKWINDOS/src`, legacy top-level `SKWINDOS/`, and `SKULLWIN/` definitions | 3,966 inventory rows (2,735 SPX, 1,205 DOS, 24 SKWIN, 2 SKULLWIN) | active-source overrides: 2,692 `UNREVIEWED`; 1,154 `PARTIAL`; 106 `IMPLEMENTED_PARITY`; 12 `NOT_APPLICABLE_ARCH`; 2 `NOT_APPLICABLE_GAME`. Backlog tool: 4,012 open tasks (2,692 unreviewed, 1,318 partial incl. older-ledger rows, 2 partial source owners). |

The active-source definitions are tracked per location and source variant,
not deduplicated by symbol name. The status split above keeps SPX v4 and SPX v5
separate; both the unified source root and legacy DOS tree remain visible as
independent review lanes. These are callable-definition counts, not the number
of completed product features or platform-complete behaviors.

## Dispositions

| Status | Count |
|---|---:|
| `IMPLEMENTED_PARITY` | 1,046 |
| `NOT_APPLICABLE_ARCH` | 558 |
| `NONAPPLICABLE` | 73 |
| `UNOWNED_SOURCE_MUTATION` | 0 |
| `PARTIAL` | 83 |
| `STATIC_INPUT_ONLY` | 0 |
| `PARTIAL_SOURCE_OWNER` | 2 |
| `MISSING` | 0 |
| **Total** | **1,762** |

The supplemental inventory covers 17 SPX v5 and 15 DOS `c_alloc.cpp`
definitions, SPX v4 `ACTUATE_DOOR` and `STEP_DOOR`, and legacy top-level DOS source. Reviewed entries are recorded in the companion source-review ledger with source mappings and variant-specific evidence. The supplemental review now covers wall/floor/pitfall/teleporter/trickwall actuator timer variants in legacy DOS and SKWINSPX v4/v5. Wall/floor mecha have live runtime owners; GAME_LOAD is narrower. Pitfall, teleporter and trickwall timer classes remain fail-closed in the active runtime dispatcher, and their standalone parity helpers do not implement the full source effects. The DOS
`DM2_ALLOC_MEMORY_RAM` body also ignores the clean flag and always clears
the allocated range, unlike the SPX branch. These source variants still
lack a live Firestaff allocator owner.

Historical generated snapshot before the 2026-11-02 magical-map review: 2,851 `UNREVIEWED`, 1,001 `PARTIAL`, 72 `IMPLEMENTED_PARITY`, 12 architecture-specific rows, and two Bloodwych-only v6 rows excluded as `NOT_APPLICABLE_GAME`. Current active inventory and combined queue totals appear above; they are not yet a feature-by-platform completion claim. The two duplicate DOS `cli`/`sti` definitions in `dm2D.cpp` and `src/c_ints.cpp` only toggle an unread `iflag`; `dm2D.cpp` also compiles CLI/STI call sites as empty macros, so these four stubs are architecture-specific rather than active gameplay behavior. DOS, SPX v4 and SPX v5 ornate-noise routines schedule animation-cadence timers from actuator frame, game tick, GDAT 0x88 and animation length. Firestaff's live callback now applies the DOS/v5 facing-relative offset to phase-zero wall sound; SPX v4 instead uses the passed tile and has a debug-force path, while source-version dispatch and platform routes remain open. The chance-based helper previously attributed to this named symbol is unrelated.

DOS and SPX v5 `SKW_3a15_0d5c` rotate a creature at the actuator-record coordinates under the bit-5/timer-yB gate; Firestaff has narrow matching helpers but no live dispatch owner. SPX v4 explicitly leaves `_3a15_0d5c` as a no-op, which Firestaff mirrors in its v4 actuator event route.

This is not yet a complete callable-source or feature-by-platform audit. The per-variant counts above show that SPX v4, SPX v5 and DOS still have large independently open definition sets. Reviewed actuator/projectile paths still have their specific gaps in the supplemental review. The legacy DOS shooter definitions in `SKWINDOS/dm2byg.cpp` and `dm2byc.cpp` are recorded as partial; their implementations do not have a complete live projectile owner. The DOS `SKW_IS_REBIRTH_ALTAR` predicate is also mapped to Firestaff’s matching helper; map-header input decoding and caller parity remain open for each supported platform. `SKW_QUERY_DOOR_STRENGTH` is source-compared to the callback helper. SPX v4 and v5 door-query variants are now separately reviewed. DOS/v5 strength reads field 0x11 with the field-0x10 fallback; SPX v4 reads field 0x0f directly. SPX v4 resistance reads field 0x0e and gets graphics from map-header flags/door types, while DOS/v5 use GDAT fields 0x0f/0x0d. Firestaff's map-door metadata path already selects parsed door sets behind header enable flags and door-record type; exact 0xff no-door consumer behavior and complete caller coverage remain open. Four Firestaff query receipts were corrected to match the locked skproject field indices; per-platform asset and runtime verification remain open. DOS, SPX v4 and SPX v5 `_2759_0155` variants now have source-specific review rows matched against the Firestaff query receipt: scan text entries 8–11 for a loadable entry, a nonzero command field 2 and nonzero charge field 8. DOS, SPX v4 and SPX v5 max-charge helpers also match the shared Firestaff DB5/DB6=15, DB10=3 mapping and null/unsupported=0 results; live item-stat-bar routing remains open. DOS/SPX v4/v5 container-map predicates now map to the DB9/type-1 Firestaff helper and runtime record-pool callback; non-hand-action platform routes still need coverage. The SPX-v4 `ADD_ITEM_TO_PLAYER` auto-equip order is now represented by a dedicated Firestaff adapter using the exact source slot groups. The adapter has no live DM2 runtime caller, so revive/hand workflows and platform routes remain open. `PUT_ITEM_TO_PLAYER` has a matching Firestaff helper and input-event dispatcher, but the runtime callback owner is not established. DOS, SPX v4 and SPX v5 `SELECT_CHAMPION_LEADER` all match the Firestaff leader-state helper for dead-target rejection, old/new flags and the last-hero exclusion; their platform-specific runtime routes remain open. SPX-v4 `ADD_MINION_ASSOC`/`RECOVER_MINION_ASSOC` functionality is covered by Firestaff's generic possession collector and ordered DB9/DB14 continuation reader/writer; it is not implemented through the separate persistent `DM2_MinionTable`. The source-compatible helpers remain partial because the DM2 save/load path has no production source-platform owner binding. DOS, SPX v4 and SPX v5 `APPEND_RECORD_TO` use the same parent-list, existing-tile chain, and new ground-root insertion semantics; Firestaff has bounded pool and dungeon-data helpers, but its runtime ownership and source fatal-error paths remain incomplete. Record-class lookup, live GDAT/command-string ownership and charge-stat-bar integration remain open. DOS/SPX v5 door attacks share a narrow Firestaff gate receipt that has no live caller; SPX v4 additionally supports weak-door override and compares damage against map-selected door resistance, which Firestaff does not yet model in an integrated owner.

DOS and SPX v5 `QUERY_GDAT_TEXT`, SPX v4 `QUERY_GDAT_TEXT`, and SPX v6 `DIRECT_QUERY_GDAT_TEXT` are now source-compared separately. DOS/v4/v6 use the conditional running-complement text cipher; SPX v5 uses the conditional XOR/+3 cipher and all expand `FORMAT_SKSTR`. Firestaff retains v5 string decoding and bounded direct/raw receipts, but the DOS/v4 cipher is missing from the generic helper, v6 dungeon-name calling semantics are absent, and no active generic query pipeline binds these helpers across runtime platforms. All three active inventory definitions remain `PARTIAL`; exact DM2 gameplay-text route equivalence is open. Historical active-source counts at the recorded review point: 3,282 unreviewed, 581 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,282 unreviewed, 654 partial source/older-ledger rows, 5 missing, 2 partial source owners).

DOS and SPX v5 `R_2F5DE` are now source-compared. They copy a complete GDAT image block from its six-byte-header-relative pointer, deriving payload length from the source bpp/width/height (including even-pixel row sizing for 4bpp). Firestaff has decoded image realization and bounded memory copies, but no source-header-aware duplicate wrapper or live caller; source marks these functions unreferenced. Both definitions remain `PARTIAL`. Historical active-source counts at the recorded review point: 3,282 unreviewed, 581 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,282 unreviewed, 654 partial source/older-ledger rows, 5 missing, 2 partial source owners).

DOS, SPX v4 and SPX v5 `QUERY_GDAT_IMAGE_METRICS` are source-compared: each chooses raw 10-bit dtImage dimensions when an entry is not resident and decoded image-header dimensions when resident. Firestaff has the latter in an image-buffer receipt, but lacks the source loaded-shelf branch and production cross-platform query binding. All three definitions remain `PARTIAL`. Historical active-source counts at the recorded review point: 3,282 unreviewed, 581 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,282 unreviewed, 654 partial source/older-ledger rows, 5 missing, 2 partial source owners).

DOS/SPX v4/v5 `QUERY_CMDSTR_TEXT` and `QUERY_CMDSTR_ENTRY` are now source-compared. Firestaff exports generic parsers with matching argument orders, key-table dispatch, and 16-bit DOS/v4 or 32-bit v5 widths. Production callers and source-owned GDAT routes remain open across supported platforms; all six definitions remain `PARTIAL`. Historical active-source counts at the recorded review point: 3,282 unreviewed, 581 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,282 unreviewed, 654 partial source/older-ledger rows, 5 missing, 2 partial source owners).

DOS and SPX v5 `QUERY_CMDSTR_ENTRY` are now source-compared. Both enforce the 18-key limit, fetch/decode the requested GDAT text, return zero for empty strings and dispatch through the fixed key table. Firestaff has a matching bounded receipt used by runtime callbacks, but generic all-platform ownership is incomplete and the shared parser differs on DOS overflow. Both remain `PARTIAL`. Historical active-source counts at the recorded review point: 3,282 unreviewed, 581 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,282 unreviewed, 654 partial source/older-ledger rows, 5 missing, 2 partial source owners).

DOS `SKW_2759_01fe` and SPX v5 `DM2_query_2759_01fe` are compared against SPX v4 `COMMAND_ON_MAGIC_MAP` and the existing SKWIN/SKULLWIN parity receipt. The container subtype, minion missile/creature-type and command gates match; Firestaff calls the helper from the production M11 hand-action owner. Remaining command/UI callers and platform runtime/data lanes remain open, so both active rows stay `PARTIAL`. Historical active-source counts at the recorded review point: 3,282 unreviewed, 581 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,282 unreviewed, 654 partial source/older-ledger rows, 5 missing, 2 partial source owners).

DOS, SPX v4 and SPX v5 `IS_MISSILE_VALID_TO_LAUNCHER` are source-compared. DOS queries the same record DBSPEC word twice and its consecutive set/clear 0x8000 conditions contradict, so it always rejects; SPX v4/v5 instead compare the hand launcher against the candidate projectile and intersect their class masks. Firestaff has the latter standalone helper but no live resolver callback. All three definitions remain `PARTIAL`. Historical active-source counts at the recorded review point: 3,282 unreviewed, 581 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,282 unreviewed, 654 partial source/older-ledger rows, 5 missing, 2 partial source owners).

DOS `R_30DEA` and SPX v5 `DM2_events_30DEA` share charge-type remap/decrement and conditional item removal effects, but return opposite zero-charge flags. Firestaff’s existing callback helper matches SPX v5 and is not production-bound; DOS needs its separate return convention. Both definitions remain `PARTIAL`. Historical active-source counts at the recorded review point: 3,282 unreviewed, 581 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,282 unreviewed, 654 partial source/older-ledger rows, 5 missing, 2 partial source owners).

DOS, SPX v4 and SPX v5 `PROCEED_COMMAND_SLOT` variants are source-compared. DOS/v5 use per-hero/hand command counters, field-14 chance/RNG gating, field-8 charge consumption and the charge-depletion event; v4 consumes field-8 charges directly. Firestaff's runtime now implements the DOS/v5 hand-command transaction and exposes a separate v4 route, but M11 selects only DOS/v5 and does not bind the source event callback or complete right-panel ordering. Cross-platform input and panel ownership remain unverified, so all three source rows stay `PARTIAL`. Historical active-source counts at the recorded review point: 3,282 unreviewed, 581 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,282 unreviewed, 654 partial source/older-ledger rows, 5 missing, 2 partial source owners).

DOS, SPX v4 and SPX v5 `FIND_HAND_WITH_EMPTY_FLASK` scan hand slots 1 then 0 for a potion whose cls2 is 0x14, returning its hand index or -1. Firestaff now has both the shared SKProject receipt and a querydb callback adapter; its live DOS/v5 potion-cast route invokes that receipt and resolves cls2 from the authenticated record pool. All three source rows remain `PARTIAL`: the live binding does not establish parity for SPX v4 or every supported host/platform route. The active-source inventory and review ledger are the authoritative current status counts.

DOS `SKW_TRY_CAST_SPELL`, SPX v4 `TRY_CAST_SPELL` and SPX v5 `DM2_TRY_CAST_SPELL` are compared. They resolve the active hero rune sequence, cast with rune[0]-0x5f power, dispatch nonzero failures, mask failure class, clear rune state except for class 0x30 and refresh the hands panel. Firestaff now clears the live hero rune tail/snapshot for clearable failures and applies source status, global-variable and display-window mutations through the admitted DM2 state; class 0x30 retains its runes and resolves the exact image as a no-draw receipt. The M11 panel still does not display those failure effects, and cast-chance RNG, the bounded spell table, full successful branches and supported edition/platform owners remain incomplete. All three source rows stay `PARTIAL`. Historical counts on this paragraph refer to its earlier recorded review point.

DOS `SKW_29ee_000f`, SPX v4 `DRAW_ARROW_PANEL` and both SPX v5 `DM2_guidraw_29ee_000f` definitions draw the six-arrow panel using icon base 2/14 selected from push/pull state, restore the panel and request animation group 5/6. Firestaff has a callback helper matching the icon sequence, but no production DM2 GUI caller binds its rect/GDAT/palette/display owners. All four rows remain `PARTIAL`. Historical active-source counts at the recorded review point: 3,282 unreviewed, 581 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,282 unreviewed, 654 partial source/older-ledger rows, 5 missing, 2 partial source owners).

The SKULLWIN, SPX v4 and SPX v5 general `FIND_WALK_PATH` implementations remain
partial. Firestaff's receipt initializer is empty, its live callback owner uses
a bounded same-map breadth-first route to the party, and the light walker is a
separate scored traversal. Those do not reproduce the source multi-map distance
maps, action-specific seeds/flags, or full path-selection behavior.

The SKULLWIN shooter audit also follows live callers: `DM2_ACTIVATE_SHOOTER` reaches a fail-closed helper before projectile creation. The active CCM callback supports only party attack and walking; although the source dispatch matrix admits `SHOOT_ITEM` states 0x0e/0x0f, Firestaff currently returns without an item shot. The source shooter consumes the active `c_creature` scratch fields `ItemToThrow`, direction, and facing, plus the timer tile, AIDef strength/Defense, and the creature possession chain. Firestaff's selection/damage helper does not have that live state owner or connect possession mutation to DB14/timer creation. `CREATURE_CAN_HANDLE_IT` also remains partial: Firestaff has a bounded GDAT mask-text parser and a pure 64-bit membership helper, while the live source constructs/caches a 64-byte mask from ability byte@4 and a DDAT variant, extracts item classes through DB-specific record and distinctive-item branches, and applies moneybox/open-state rules. The missing runtime chain and platform behavior are recorded in the supplemental review and named-symbol ledgers. These features remain partial, not parity-complete. Matching DOS implementations are in legacy top-level `SKWINDOS/` and remain individually audited.

Earlier `R_1FE74` disposition superseded by the later review below: Firestaff now provides separate DOS- and SPX-v5-ordered wrappers for both source definitions, and both active-source rows are `IMPLEMENTED_PARITY`. The helper remains unreferenced in SKProject, so no gameplay route is claimed.

Compared DOS `SKW_1c9a_0cf7` and SPX v5 `DM2_1c9a_0cf7`. Both locate the creature at the supplied tile, replace its queued timer, choose event type 0x21/0x22 from its group link, enqueue for the next game tick, and store the ticket in the CAII slot. Firestaff has matching record-pool/timer helpers with live composition in missile-impact and world/load paths. Its public reschedule wrapper has no direct M11 caller, and SPX v4 uses a distinct timer owner without this same scheduling entrypoint; full caller and platform parity remain open. Both reviewed definitions are `PARTIAL`. Historical active-source counts at the recorded review point: 3,383 unreviewed, 483 partial, 5 missing, 53 implemented-parity, 8 architecture-specific, 2 outside-game; combined backlog: 3,946 (3,383 unreviewed, 556 partial source/older-ledger rows, 5 missing, 2 partial source owners).

Compared DOS `SKW_1c9a_0db0`, SPX v4 `RELEASE_CREATURE_TIMER`, and SPX v5 `DM2_1c9a_0db0`. Each validates the creature record and CAII slot, cancels a pending timer, and clears the slot ticket. Firestaff implements the same bounded operation in `dm2_v1_caii_delete_timer`, composed into live scheduling, free-slot and creature-loop routes. Queue ownership and caller parity remain incomplete across platforms; all three source definitions are `PARTIAL`. Historical active-source counts at the recorded review point: 3,380 unreviewed, 486 partial, 5 missing, 53 implemented-parity, 8 architecture-specific, 2 outside-game; combined backlog: 3,946 (3,380 unreviewed, 559 partial source/older-ledger rows, 5 missing, 2 partial source owners).

Compared DOS `SKW_1c9a_0fcb`, SPX v4 `CREATURE_1c9a_0fcb`, and SPX v5 `DM2_1c9a_0fcb`. All free the allocated creature slot and cancel its pending timer. DOS/v5 also conditionally delete a source creature based on AI flags, mode byte and saved timer coordinates; v4 has no such tail. Firestaff models release and the v5 decision head in `dm2_v1_caii_free_slot`, but omits the conditional record-delete mutation, has no production M11 caller for its public wrapper, and lacks source allocator recycling. All three definitions are `PARTIAL`. Historical active-source counts at the recorded review point: 3,377 unreviewed, 489 partial, 5 missing, 53 implemented-parity, 8 architecture-specific, 2 outside-game; combined backlog: 3,946 (3,377 unreviewed, 562 partial source/older-ledger rows, 5 missing, 2 partial source owners).

Compared DOS `SKW_DELETE_CREATURE_RECORD`, SPX v4 `DELETE_CREATURE_RECORD`, and SPX v5 `DM2_DELETE_CREATURE_RECORD`. Firestaff has a live lethal-damage route and world/load owner for the bounded full deletion transaction: creature lookup, data-backed trigger gate, CAII cleanup, tile-chain cut, possession drops, and record deallocation. The 3CE7D move side effects, dballoc/GFX-cache cleanup, and full direct-caller/platform integration remain open; all three source definitions are `PARTIAL`. Historical active-source counts at the recorded review point: 3,374 unreviewed, 492 partial, 5 missing, 53 implemented-parity, 8 architecture-specific, 2 outside-game; combined backlog: 3,946 (3,374 unreviewed, 565 partial source/older-ledger rows, 5 missing, 2 partial source owners).

Compared DOS `SKW_1c9a_17c7`, SPX v4 `_1c9a_17c7`, and SPX v5 `DM2_1c9a_17c7`. All implement the current-map and state gates, reject diagonal offsets, require party-facing vector direction, and cap each coordinate delta at two tiles. Firestaff has the exact predicate in `dm2_v1_skproject_1c9a_17c7`, but no production caller; `dm2_v1_1c9a_17c7` returns square distance and is not equivalent. WOUND_CREATURE integration and supported-platform routing remain open. All three definitions are `PARTIAL`. Historical active-source counts at the recorded review point: 3,371 unreviewed, 495 partial, 5 missing, 53 implemented-parity, 8 architecture-specific, 2 outside-game; combined backlog: 3,946 (3,371 unreviewed, 568 partial source/older-ledger rows, 5 missing, 2 partial source owners).

Compared DOS `SKW_APPLY_CREATURE_POISON_RESISTANCE`, SPX v4 `APPLY_CREATURE_POISON_RESISTANCE`, and SPX v5 `DM2_APPLY_CREATURE_POISON_RESISTANCE`. The three use the same immunity and resistance-nibble formula; Firestaff implements that calculation in two helpers and binds it to runtime cloud damage. Exact random-stream ordering, every spell/attack caller, and all platform routes remain open. All three definitions are `PARTIAL`. Historical active-source counts at the recorded review point: 3,314 unreviewed, 549 partial, 5 missing, 56 implemented-parity, 8 architecture-specific, 2 outside-game; combined backlog: 3,943 (3,314 unreviewed, 622 partial source/older-ledger rows, 5 missing, 2 partial source owners).

The older allocator rows were rechecked against the current Firestaff call graph. The 16 `SKULLWIN/c_alloc.cpp` entries previously marked `IMPLEMENTED_PARITY` now remain `PARTIAL`: their mapped `dm2_v1_skproject_*_classify` routines produce classifier receipts or mutate a model, but no live Firestaff allocator owner calls them. This does not prove the source free-pool allocation, pointer movement, setup/teardown, and runtime behavior. The analogous `SKWINSPX` and `SKWINDOS` definitions remain individually unreviewed in the supplemental inventory.

The DOS, SPX v4 and SPX v5 `ALLOC_NEW_DBITEM` functions map item-spec DB/type bits to record allocation and initialize the type. Their `ALLOC_NEW_DBITEM_DEEPLY` counterparts first call `RECYCLE_A_RECORD_FROM_THE_WORLD`, then allocate on a miss, clear the full DB record, set the end marker and initialize type. Firestaff maps both narrow paths; its world recycler covers selected non-important ground/creature candidates and DB7/DB9 direct-return cases, while full source scanning and general deep-allocation ownership remain incomplete. All six active source rows remain partial.

The SKWINSPX v6 `ADD_PARTY_CHAMPION` command selects an arbitrary GDAT champion, revives it at the party, assigns party position/direction, sets the alive flag, and selects it as leader. Its nested selector rejects a held hand object or a full roster, but the outer function ignores the selector result and continues the lifecycle. Firestaff has bounded source-mirror and revive receipts, but no production owner for this v6 roster and interface mutation; the source row remains partial.

The DOS, SPX v4, SPX v5, SKWIN, and SKULLWIN creature allocators are now source-compared as separate variants. They allocate DB4 records and derive randomized hit points from the creature AI definition; high-bit creature types also attach a DB14 missile record. DOS/v5/SKULLWIN use `(min(multiplier, 31) + 1) * BaseHP >> 3`, while SPX v4/SKWIN use `min(multiplier, 31) * BaseHP >> 3`; record packing and cleanup behavior also differ. Firestaff only owns allocator behavior for timer 0x5e fixed inputs; the general spawn helper is test-only and disabled in production. All source variants remain partial, with generic caller behavior and DOS, Amiga, FM Towns, and Macintosh runtime ownership open.

The tail of the inventory includes `DRAW_ALCOVE_ITEMS` and
`DRAW_WALL_ORNATE`, both still partial, plus the partial
`_32cb_0f82_SHOP_GLASS`. In particular, the isolated
`GET_WALL_TILE_ANYITEM_RECORD` helper is not an implementation of
`DRAW_ALCOVE_ITEMS`: skproject reads each rendered wall cell's `id4` record
handle, applies an early facing gate, renders DB5..DB10 items with wall-specific
`DRAW_ITEM` geometry, handles two cloud types, and creates the clickable item
zone only for front cell 3. Firestaff now retains a bounded first DB4+ record
root on each eligible projected wall square, following the `w4=id4` handoff
from `SUMMARIZE_STONE_ROOM` before and independently of the `SeeThruWalls`
front-cell ornament gate; it still has no wall-cell item material/placement
pass, matching cloud route, or front-wall click target. Its wall-item geometry
cannot reuse the floor static-object plan: `DRAW_ITEM(tt=1)` starts from the
drawn wall picture's `w28/w30` anchor and `rectNo`, adds the item's signed
`dtImageOffset[0xFD]` and the slot delta from `_4976_41b0/_4976_41de`. The later
`vv != -1` block applies that slot delta again, then adds the selected
image-field `dtImageOffset` before `QUERY_TEMP_PICST`; that call
adds the generic `0xFE` offset and selected-field offset to the image
metadata as well. `QUERY_TEMP_PICST` scales the combined anchor with
`_4976_418e[y_distance][1]` and clips through the wall ornament rectangle
with reference point zero. SKWINSPX v4 further confirms that
`DRAW_ALCOVE_ITEMS` writes `_4976_41b0[slot][0] = 0` for indices 0..31 before
drawing, then invokes `DRAW_ITEM` with slots 2..13. The shared table is declared
`[16][2]`, so that SPX initialization loop exceeds its declared rows; only
the values used by item slots 2..13 are in bounds. For those slots it removes
the second x displacement, while `DRAW_ITEM(tt=1)` applies the y displacement
in both its initial anchor and the later `vv != -1` block (`ref == NULL`). This
is an SPX-specific source detail that must be reconciled with primary SKWIN,
which does not show the reset loop, before claiming cross-build parity. The
wall anchor is the separate `glbDrawExtPicture` (`_4976_5aa8`)
snapshot; the tracked SKWIN and SKWINSPX sources read that owner but do not show
its population in a named helper, so a runtime bind still needs an audited
producer before it can claim source placement. The floor plan's cell pass,
5x5 anchor, and one-pass slot offsets therefore cannot substitute. Preserve
the early facing mismatch return before
the DB-type check, the DB5..DB10-only draw-slot advancement (2 through 13,
then wrap to 2), and the cell-3-only clickable zone. The next work is to
consume that root with the source facing gate, this wall-specific placement,
and the corresponding clipping. The shop-glass routine now resolves the live wall/floor actuator pair and begins
its mask/whitelist/ownership transition in source byte order. Flagged stock
now attempts the bounded world recycler and then fresh DB14 allocation, and
the D1C name uses `QUERY_GDAT_ITEM_NAME`, RAW4 rectangle 3, WALL_GFX image
offset 0xf2 and the shared source font's centered 3x6 glyph layout. The
SPX v4 and v5 buy/sell query values are now kept separately in the render
plan so their distinct source formulas are not mixed. SPX v4 coin rows now
use the source currency order, WALL_GFX 0x10 atlas, F0/F1 offsets and clipped
RAW4 target. SPX v5 rows are bound separately, but edition selection and v5
row drawing are still open; nonzero-darkness name palette parity is open. The separate
`ddat.v1d67bc` hand-container owner, complete recycler, click-direction state,
and buy/sell transactions remain open. The selected merchandise image,
conditional sold-out icon and nav board use their source GDAT images,
palettes, offsets and clipped rectangles on the live render route; incomplete
ownership still fails closed.

Open source-owned behavior includes the
`DM2_ALLOC_NEW_RECORD` / `DM2_ALLOC_NEW_DBITEM` /
`DM2_ALLOC_NEW_DBITEM_DEEPLY` chain: Firestaff has the pool scan and limited
recycler routes, but not the complete source recycler across databases, map
cursor, protected maps, timers and CAII ownership. `DM2_DEALLOC_RECORD` itself is implemented at source semantics: the bounded
record-pool owner changes only the first word to `OBJECT_NULL` using source
byte order, with a regression that checks the untouched payload bytes. Other
game-level callers remain open where their list cuts, timers, CAII and owner
transactions are incomplete. `DM2_ARRANGE_DUNGEON`
has a bounded source-owned mutation path integrated into new-game loading, but
still lacks source-by-source mutation and all-edition/platform parity proof.
`DM2_ADD_BACKGROUND_LIGHT_FROM_TILE` and
`DM2_RECYCLE_A_RECORD_FROM_THE_WORLD` remain partial. See each TSV row's notes
before treating a mapping as a parity result.

`NOT_APPLICABLE_ARCH` and `NONAPPLICABLE` are separate dispositions: neither
claims that a supported DM2 game feature is implemented. The 1,762 callable-definition
rows cover the older `SKWIN`/`SKULLWIN` source sets; the expanded supplemental
inventory contains 3,932 `SKWINSPX`/`SKWINDOS` definitions, with 3,656
`UNREVIEWED`, 255 `PARTIAL`, and 21 `IMPLEMENTED_PARITY` definitions after
active-source review overrides. Per-function comparison and runtime evidence remain required for
DOS, Amiga, FM Towns, and Macintosh.

## Machine check

Regenerate the supplemental source discovery list from the locked skproject
checkout with `ctags` installed:

```sh
python3 tools/generate_skproject_active_source_inventory.py \
  --source-root /path/to/skproject
```

The generator rejects a checkout whose `HEAD` differs from the locked commit.
The resulting names and locations are still discovery evidence; review each
row's behavior and Firestaff caller before changing its disposition.

The open queue combines the disposition ledger with the unreviewed source
definitions:

```sh
python3 tools/symbol_backlog.py --game DM2 --reference skproject
```

At this revision it reports 3,951 open rows: 3,529 unreviewed active-source
definitions, 420 partial source or older-ledger rows, and 2 partial source-owner
rows. Eight source entries are architecture-specific and two Bloodwych-only definitions are excluded from the requested three-game queue. Recounted with `python3 tools/symbol_backlog.py --game DM2 --reference skproject`. DOS, SPX v4/v5, and SKULLWIN `CHANGE_PLAYER_POS` definitions are source-compared; M11 now calls the source-shaped two-stage formation model, while cursor-icon feedback and non-M11 platform routes remain open. DOS and SPX v5 `ADJUST_HAND_COOLDOWN` match the shared arithmetic helper, while SPX v4 has a separate source-faithful helper because it uses an already-computed delay and Aura of Speed. All three definitions remain partial because there is no production caller/platform binding. `ADJUST_SKILLS` now uses source random-bit masks, priest/wizard maxMP formulas, final-level-based maxHP rolls, and class-scaled stamina rolls for DOS/SPX v5/SKULLWIN; this corrected helper still has no production caller. SPX v4 now has a separate helper for its 25-tick combat-double window and current-stamina base; its map-header, RNG, UI and production platform bindings remain open, so all four source definitions stay partial. The expanded review now records separate SPX v4/v5 `CREATURE_CAN_HANDLE_IT`
rows, the SPX v4 creature-shooter route, and source-matched partial rows for
`DM2_CHECK_RECOMPUTE_LIGHT` across SKULLWIN and SPX v5; these remain partial because the live
AI mask/record owner and possession/projectile lifecycle are not integrated. DOS, SPX v4, and SPX v5 stamina-adjustment definitions also remain partial: Firestaff matches the helper arithmetic, and the live movement owner applies source stamina mutation and pending wounds from authenticated party/weight inputs. The helper itself has no production caller, and other stamina callers remain unbound. `ACTIVATE_ACTION_HAND` and `SET_SPELLING_CHAMPION` are source-compared for
DOS, SPX v4, and SPX v5; each
variant remains partial because M11 redraw and the separate rune panel provide visible equivalents for the current hand/spell selection, while pending-position recompute and source-specific transient UI consumers are not mapped. DOS and SPX v4/v5 coin-wallet definitions now have separate source review
rows because their add non-currency return behavior differs; take-wallet
variants also map to Firestaff's shared helper. Runtime platform selection
remains open. The active inventory
now includes the legacy DOS implementation files. Exact-name overlap is shown only as a
candidate for source comparison.

```sh
awk -F '\t' 'NR > 1 { count[$6]++; rows++ }
  END { print rows, count["IMPLEMENTED_PARITY"], count["NOT_APPLICABLE_ARCH"],
              count["NONAPPLICABLE"], count["UNOWNED_SOURCE_MUTATION"],
              count["PARTIAL"], count["STATIC_INPUT_ONLY"],
              count["PARTIAL_SOURCE_OWNER"] }' \
  docs/reference/audits/SKPROJECT_DM2_NAMED_SYMBOL_AUDIT.tsv
```

SPX v4 `ADD_CACHE_HASH` and the parallel SKWIN definition share tick-change MEMENT maintenance, sorted hash lookup, duplicate-index return plus MEMENT touch, and insertion ordering with Firestaff’s source-shaped adapter. The adapter takes maintenance and cache/MEMENT states from its owner, and no active game runtime routes its resource cache through this helper. Supported platform and edition cache owners remain open; the source rows are partial.

DM2 `ADJUST_UI_EVENT` variants diverge at event codes 95-98. DOS and SPX v5 use the cooldown-2 diagonal rule; SPX v4 and SKWIN use the `herob44` gate. Firestaff models these variants separately. The M11 PC-English pointer route now consumes the authenticated 95-98 source rectangles, builds party-relative hero and cooldown state from the live source party, applies the DOS adjustment, and routes accepted upper-diagonal events through M11_GameView_OpenSpellPanel to the source SET_SPELLING_CHAMPION state and selected hero rune buffer. Remapped 16-19 events remain fail-closed because SKW_SELECT_CHAMPION_LEADER owns `mouse_unk0e`, distinct from `party.curactevhero`, and Firestaff does not model that state. Source UI refresh side effects, SPX-v4/SKWIN `herob44` state, exact per-edition binding, and Towns/Mac/Amiga pointer owners remain partial.

SPX v4 and SKWIN `GET_TEMP_CACHE_HASH` mutate the global temporary-hash counter for every collision probe; Firestaff now matches that bounded 16-bit counter progression in its helper and allocator. Firestaff retains explicit bounds for all-collisions and cache-full cases, while source allocation failure behavior and runtime cache ownership remain open. `FREE_TEMP_CACHE_INDEX` frees the cache index when no mement is attached before freeing the indexed mement; Firestaff currently returns early without clearing that cache entry. These cache functions remain partial pending remaining source-side effects and runtime-owner evidence.


## Scope correction: Bloodwych v6 creature-name helper (2026-11-01)

`SKWINSPX/src/v6/xcorebwy.cpp:100` `BW_GetCreatureName` maps Bloodwych-specific creature IDs to names and is used by the Bloodwych import diagnostic at line 1904. The source file identifies itself as experimental Bloodwych dungeon-reading code. Classified `NOT_APPLICABLE_GAME`; this is not a DM2 feature to reproduce. The active-source inventory still has 3,529 unreviewed, 347 partial, 49 implemented-parity, 8 architecture-specific and now 2 outside-game definitions. The generated DM2 backlog remains 3,950 open rows (3,528 unreviewed, 420 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 wall-spring query source pass (2026-11-02)

Compared DOS `SKW_IS_WALL_ORNATE_SPRING` (`SKWINDOS/dm2byb.cpp:201-207`), SPX v4 `IS_WALL_ORNATE_SPRING` (`SKWINSPX/src/v4/skdungn.cpp:1259-1270`) and SPX v5 `DM2_IS_WALL_ORNATE_SPRING` (`SKWINSPX/src/v5/skgdtqdb.cpp:795-801`). Each resolves cls2 and reads the raw GDAT wall-gfx word value at category 9/type 11/field 12; DOS/v5 return zero for cls2 0xff, while v4 also rejects records outside DB simple actuator/actuator. Caller behavior differs: DOS/v5 use the result in the spring-drinking/item-charge path, while v4 uses it in `MOVE_RECORD_AT_WALL` for drinking and container recharge. Firestaff's helper receives resolved cls2/data-index and returns a boolean, so it does not preserve the source raw value, record binding, or v4 DB gate. All variants remain `PARTIAL`.

## Latest DM2 viewport item-pickup source pass (2026-11-02)

Compared DOS `SKW_121e_013a` (`SKWINDOS/dm2byh.cpp:4442-4470`), SPX v4 `_121e_013a` (`SKWINSPX/src/v4/skcore.cpp:3600-3658`) and SPX v5 `DM2_events_121e_013a` (`SKWINSPX/src/v5/skevents.cpp:974-1046`). Firestaff's `dm2_v1_events_121e_013a` callback helper models the DOS/v5 zone-0/3 facing tile, record pickup, moneybox bit clear, TAKE_OBJECT and dirty flags. V4 has a distinct glbChampionLeader gate and uses source destination `(-1,-1)` only for one clickable zone; other zones use `(-1,0)`. No production caller binds this Firestaff helper, the event-hero/leader owner, or the source click-zone records. All three active source definitions remain `PARTIAL`; the matching fragment helper is not a playable pickup route.

## Latest DM2 wall-test input source pass (2026-11-02)

Compared DOS `SKW_PLAYER_TESTING_WALL` (`SKWINDOS/dm2byh.cpp:4418-4440`), SPX v4 `PLAYER_TESTING_WALL` (`SKWINSPX/src/v4/skcore.cpp:3715-3748`) and SPX v5 `DM2_PLAYER_TESTING_WALL` (`SKWINSPX/src/v5/skevents.cpp:625-668`), including the DOS/v5 click-rectangle callers. All three reject an empty party, use parameter zero for wall-test noise, and otherwise run a mouse-capture/read/hide-or-release sequence before requesting viewport refresh. The default sound category differs by source variant. Firestaff's similarly named helper implements alcove/lever/keyhole interactions; `events_5bfb` only supplies a sound/state fragment. Neither is the source mouse-capture transaction or its click-rectangle route. Added the three active source rows as `PARTIAL`; DOS, SPX v4 and SPX v5 definitions still lack live event binding and platform parity evidence.

## Latest DM2 rigid-body action source pass (2026-11-02)

Compared DOS `SKW_PUSH_PULL_RIGID_BODY` (`SKWINDOS/dm2bya.cpp:7054-7134`), SPX v4 `PUSH_PULL_RIGID_BODY` (`SKWINSPX/src/v4/skcore.cpp:2920-2980`) and SPX v5 `DM2_PUSH_PULL_RIGID_BODY` (`SKWINSPX/src/v5/skevents.cpp:467-619`). Firestaff maps the six viewport subzones to direction and turn mode and records the mode in `v1e0538`. The source then calls `IS_CREATURE_MOVABLE_THERE`, classifies the record by rigid-body weight, saves the move globals and dispatches `PERFORM_MOVE`; failure noise uses different hero and RNG owners in DOS, v4 and v5. Firestaff's callback helper instead checks destination blocking, moves the provided record directly, queues generic noise and redraws. It has no production caller and does not bind source creature/object classification or the movement transaction. All three source variants remain `PARTIAL`.

## Latest DM2 creature movement admission source pass (2026-11-03)

Compared DOS `SKW_IS_CREATURE_MOVABLE_THERE` (`SKWINDOS/dm2bya.cpp:7136-7186`), SPX v4 `IS_CREATURE_MOVABLE_THERE` (`SKWINSPX/src/v4/skcrture.cpp:1173-1218`), SPX v5 `DM2_IS_CREATURE_MOVABLE_THERE` (`SKWINSPX/src/v5/skgdtqdb.cpp:3175-3267`) and SKULLWIN `DM2_IS_CREATURE_MOVABLE_THERE` (`SKULLWIN/c_querydb.cpp:3173-3295`) with Firestaff's helper. A new variant-exact entry point models the DOS/SPX v5 `>0xfd` and SPX v4/SKULLWIN `==0xff` weight rules, accepts source-shaped creature-at and allowed-level callbacks, validates the origin occupant when supplied, applies conditional teleporter-adjacent/forward occupancy checks, and invokes the source level rule at the origin exit and forward teleporter. The compatibility helper retains DOS threshold semantics. A composed helper now resolves DB4 record weight from the AI spec before applying the movement predicate. There is still no production caller binding the edition AI-spec source, live per-map tile/allow-list data or callback context; source map switch/restore and supported-platform runtime binding are also open. All variants remain `PARTIAL`.

## Latest DM2 collision-wound source pass (2026-11-01)

Compared DOS `SKW_12b4_023f` (`dm2bya.cpp:129`), SPX v4 `_12b4_023f_WOUND_RUNNING_INTO_CREATURE` (`skcore.cpp:6235`), and SPX v5 `DM2_move_12b4_023f` (`skmove.cpp:117`) with Firestaff's narrow `dm2_v1_skproject_move_12b4_023f` receipt helper and the SKULLWIN counterpart. The direction candidates, duplicate suppression, wound-result accounting, and success-triggered noise requests are represented. Firestaff still lacks production candidate-position lookup, live WOUND_PLAYER mutation, noise scheduling/playback and source return behavior; all three source definitions are `PARTIAL`. Current DM2 active-source counts: 3,525 unreviewed, 350 partial, 49 implemented-parity, 8 architecture-specific, and 2 outside-game. The combined open backlog remains 3,950 (3,525 unreviewed, 423 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 side-offset movement source pass (2026-11-01)

Compared DOS `SKW_12b4_0953` (`dm2bya.cpp:144`), SPX v4 `CREATURE_12b4_0953` (`skcrture.cpp:6961`), and SPX v5 `DM2_12b4_0953` (`skmove.cpp:32`) with Firestaff's `dm2_v1_skproject_move_side_offset` and its use in staged GAME_LOAD. The helper matches the facing bits, side-relative direction filter, and nonzero 5x5 horizontal offset. Live `dm2_v1_runtime_move` still treats an occupied destination as a blocked creature step and does not use the source C5/C4 side-offset result; all three definitions remain `PARTIAL`. Current DM2 counts: 3,522 unreviewed, 353 partial, 49 implemented-parity, 8 architecture-specific, and 2 outside-game. Combined open backlog remains 3,950 (3,522 unreviewed, 426 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 new-map loader source pass (2026-11-01)

Compared DOS `SKW_LOAD_NEWMAP` (`dm2bya.cpp:153`), SPX v4 `LOAD_NEWMAP` (`skcore.cpp:2783`), and SPX v5 `DM2_LOAD_NEWMAP` (`sklodlvl.cpp:1337`) with Firestaff's `dm2_v1_load_newmap` adapter. The callback adapter represents the phase order for cursor state, optional level-exit/entry actuators, graphics table, CAII fill, viewport dirty state, light recomputation, optional event and cursor restore. Firestaff's dynamic-level loader refuses work without a complete live map/record/GDAT owner, and the orchestrator is called only by its test; all three source definitions remain `PARTIAL`. Active-source counts: 3,519 unreviewed, 356 partial, 49 implemented-parity, 8 architecture-specific and 2 outside-game. Combined DM2 backlog remains 3,950 (3,519 unreviewed, 429 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 local-creature-context source pass (2026-11-01)

Compared DOS `SKW_13e4_0004` (`dm2bya.cpp:179`), SPX v4 `PREPARE_LOCAL_CREATURE_VAR` (`skgame.cpp:3018`), and SPX v5 `DM2_PREPARE_LOCAL_CREATURE_VAR` (`skai.cpp:5824`) with Firestaff's creature-AI context adapter. Firestaff records context fields and classifies selected branches, but its preparation function returns NULL/fail-closed and does not save or initialize the live s350, DB4, CAII, AI-spec, timer, or version-specific global owners. All three source definitions remain `PARTIAL`. Active-source counts: 3,516 unreviewed, 359 partial, 49 implemented-parity, 8 architecture-specific, 2 outside-game. Combined backlog remains 3,950 (3,516 unreviewed, 432 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 creature-AI initialization source pass (2026-11-01)

Compared DOS `SKW_13e4_01a3` (`dm2bya.cpp:227`), SPX v4 `_13e4_01a3` (`skcrture.cpp:3910`), and SPX v5 `DM2_13e4_01a3` (`skai.cpp:2347`) with Firestaff's `dm2_v1_init_creature_ai_state`. Firestaff documents the s350 field, AI-spec/GDAT, timing/RNG and allocation-fallback contract, but the initializer fails closed without running it. The v4 global layout and timer/cache path also differ. All three source definitions remain `PARTIAL`. Active-source counts: 3,513 unreviewed, 362 partial, 49 implemented-parity, 8 architecture-specific and 2 outside-game. Combined DM2 backlog remains 3,950 (3,513 unreviewed, 435 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 command/AI-turn source pass (2026-11-01)

Compared DOS `SKW_13e4_0360` (`dm2bya.cpp:270`), SPX v4 `CREATURE_SET_NEW_COMMAND` (`skcrture.cpp:400`), and SPX v5 `DM2_ai_13e4_0360` (`skai.cpp:5919`). The v5 function's guards, CAII byte writes, command-0x13 protection, and timer-cancel/requeue tail match Firestaff's `dm2_v1_caii_ai_13e4_0360`, which has production runtime callers; mark the v5 definition `IMPLEMENTED_PARITY`. DOS uses a different CAII layout that is not source-mapped to Firestaff's slot offsets, and v4 implements a distinct Command2/sequence-control operation with no direct Firestaff setter; keep those two `PARTIAL`. Current DM2 inventory: 3,510 unreviewed, 364 partial, 50 implemented-parity, 8 architecture-specific and 2 outside-game. Combined backlog: 3,949 open (3,510 unreviewed, 437 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 creature-animation timing source pass (2026-11-01)

Compared DOS `SKW_13e4_071b` (`dm2bya.cpp:301`), SPX v4 `CREATURE_13e4_071b` (`skcrture.cpp:5297`), and SPX v5 `DM2_ai_13e4_071b` (`skai.cpp:5969`). They align the creature animation phase to the game tick, set a completion marker on a zero remainder, or replace the creature timer with a frame-count-based delay. Firestaff has a classification receipt and documents the contract, but its runtime timing helper fails closed and no production AI timing callback mutates animation state or owns the timer queue. All three variants remain `PARTIAL`. Current DM2 counts: 3,507 unreviewed, 367 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; 3,949 backlog rows (3,507 unreviewed, 440 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 creature-animation 0x2000 timing source pass (2026-11-01)

Compared DOS `SKW_13e4_0806` (`dm2bya.cpp:323`), SPX v4 `CREATURE_13e4_0806` (`skcrture.cpp:5328`), and SPX v5 `DM2_ai_13e4_0806` (`skai.cpp:6008`). All check a stable-animation guard, compute the tick/frame-count remainder, write completion or 0xa000 timing flags, and replace the creature timer when the remainder is nonzero. Firestaff's classifier represents the decision, but its timing helper fails closed before animation mutation or timer operations, and no production AI timing callback is bound. All three remain `PARTIAL`. Current counts: 3,504 unreviewed, 370 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; backlog 3,949 (3,504 unreviewed, 443 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 AI action-context source pass (2026-11-01)

Compared DOS `SKW_14cd_0276` (`dm2bya.cpp:370`), SPX v4 `CREATURE_PATH_14cd_0276` (`skcrture.cpp:5783`), and SPX v5 `DM2_14cd_0276` (`skai.cpp:4183`). Firestaff extracts the behavior fields and allocation predicate, while the sources also set live AI context/pointer fields, allocate or reuse path storage, and copy creature walk-path bytes. The Firestaff adapter performs no allocation or live-context update and has no production caller. All three variants remain `PARTIAL`. Counts: 3,501 unreviewed, 373 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; DM2 backlog 3,949 (3,501 unreviewed, 446 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 target-validation source pass (2026-11-01)

Compared DOS `SKW_14cd_0389`, SPX v4 `CREATURE_THINK_0389`, and SPX v5 `DM2_14cd_0389` with Firestaff's target-validation receipts. Each source validates live AI context, dispatches the selected creature action through the version-specific 0f0a handler, checks the resulting plan count, and may update the creature's selected target/plan field. Firestaff records guard and table-byte information but does not execute the live handler or mutate the creature, and has no production AI caller. All three definitions remain `PARTIAL`. Current counts: 3,498 unreviewed, 376 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,498 unreviewed, 449 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 action-flags source pass (2026-11-01)

Compared DOS `SKW_14cd_062e`, SPX v4 `_14cd_062e`, and SPX v5 `DM2_14cd_062e` with Firestaff's action-flag helper. The helper reproduces the table byte@5 mask and cross-map clear rule for supplied table/map inputs, but it has no production caller; the skproject classifier leaves table-derived results unresolved. All three definitions remain `PARTIAL`. Current counts: 3,495 unreviewed, 379 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,495 unreviewed, 452 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 next-action source pass (2026-11-01)

Compared DOS `SKW_DECIDE_NEXT_XACT`, SPX v4 action-table behavior, and SPX v5 `DM2_DECIDE_NEXT_XACT`. Firestaff's table-walker helper covers supplied entries, including 0xf6 register writes, but the source classifier stops before reading table data and no production runtime caller uses the helper. The DOS and SPX definitions remain `PARTIAL`. Current counts: 3,492 unreviewed, 382 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,492 unreviewed, 455 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 post-action transition source pass (2026-11-01)

Compared DOS `SKW_14cd_08f5`, SPX v4 `CREATURE_THINK_08F5`, and SPX v5 `DM2_14cd_08f5`. Firestaff's helper computes the branch transition from supplied action-table rows, while the sources also clear or update live table/row state and return whether the action changed. The helper has no production AI-loop caller and does not mutate the live context. All three definitions remain `PARTIAL`. Current counts: 3,489 unreviewed, 385 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,489 unreviewed, 458 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 action-dispatch source pass (2026-11-01)

Compared DOS `SKW_14cd_0f0a`, SPX v4 `_14cd_0f0a_EXE_17`, and SPX v5 `DM2_14cd_0f0a`. The source dispatchers run one of 17 action bodies that mutate live AI/game state. Firestaff classifies the case but its dispatcher fails closed before invoking any action body. All three definitions remain `PARTIAL`. Current counts: 3,486 unreviewed, 388 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,486 unreviewed, 461 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 action-entry source pass (2026-11-01)

Compared DOS `SKW_14cd_0f3c`, SPX v4 `_14cd_0f3c`, and SPX v5 `DM2_ai_14cd_0f3c`. Firestaff's helper computes the strength and record fields, while the source appends the populated entry to the live AI action array and increments its count. The helper has no production caller and does not mutate that live array. All three definitions remain `PARTIAL`. Current counts: 3,483 unreviewed, 391 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,483 unreviewed, 464 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 hexe action-walk source pass (2026-11-01)

Compared DOS `SKW_14cd_18f2`, SPX v4 `_14cd_18f2`, and SPX v5 `DM2_14cd_18f2`. The sources scan live hexe entries, apply action-condition checks, adjust selected entries, and append derived actions. Firestaff has separate condition-walk and action-entry helpers, but no live list traversal or production binding. All three definitions remain `PARTIAL`. Current counts: 3,480 unreviewed, 394 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,480 unreviewed, 467 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 condition-gated action source pass (2026-11-01)

Compared DOS `SKW_14cd_19c2`, SPX v4 `CREATURE_14cd_19c2`, and SPX v5 `DM2_14cd_19c2`. These wrappers gate on readiness, evaluate a hexe condition, update live action flags, and delegate to the 18f2 action-list walk. Firestaff has separate condition and list-walk receipts, but lacks a production-bound composition and live state mutation. All three definitions remain `PARTIAL`. Current counts: 3,477 unreviewed, 397 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,477 unreviewed, 470 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 condition-table action source pass (2026-11-01)

Compared DOS `SKW_14cd_1a78`, SPX v4 `_14cd_1a78`, and SPX v5 `DM2_14cd_1a78`. Sources resolve action conditions, scan hexe entries, run per-entry predicates, and append derived actions. Firestaff records table matches but does not run the source predicate or mutate the live action array, and has no production caller. All three definitions remain `PARTIAL`. Current counts: 3,474 unreviewed, 400 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,474 unreviewed, 473 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 conditional spell-action source pass (2026-11-01)

Compared DOS `SKW_14cd_1bac`, SPX v4 `_14cd_1bac`, and SPX v5 `DM2_14cd_1bac`. The sources gate on readiness/attack mode, evaluate action conditions, update the live action mask, and delegate to the 18f2 walker. Firestaff records branch decisions but does not mutate the mask or call the walker in a production route. All three definitions remain `PARTIAL`. Current counts: 3,471 unreviewed, 403 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,471 unreviewed, 476 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 target-position action pass (2026-11-01)

Compared DOS `SKW_14cd_1c8d`, SPX v4 `_14cd_1c8d_PFN17_09`, and SPX v5 `DM2_14cd_1c8d`. Firestaff's classifier matches the coordinate/map gate, but the source delegates to the 18f2 action-list walker on nonmatch and Firestaff's action wrapper fails closed before doing so. All three definitions remain `PARTIAL`. Current counts: 3,468 unreviewed, 406 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,468 unreviewed, 479 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 minion-missile action source pass (2026-11-01)

Compared DOS `SKW_14cd_1cec`, SPX v4 `_14cd_1cec_PFN17_10`, and SPX v5 `DM2_14cd_1cec`. Each resolves a minion's missile reference, checks for missile record type 9, reads its action parameter, and delegates to the action-list builder. Firestaff's classifier covers the reference lookup but does not execute the action walk or bind the production route. All three definitions remain `PARTIAL`. Current counts: 3,465 unreviewed, 409 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,465 unreviewed, 482 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 action-table copy source pass (2026-11-01)

Compared DOS `SKW_14cd_1eec`, SPX v4 `_14cd_1eec`, and SPX v5 `DM2_14cd_1eec`. Sources scan matching hexe entries, apply the action predicate, copy/adjust entries, and append derived actions. Firestaff records table-walk shape but does not execute the live predicate/mutation path or bind production callers. All three definitions remain `PARTIAL`. Current counts: 3,462 unreviewed, 412 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,462 unreviewed, 485 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 XACT 75 source pass (2026-11-01)

Compared DOS `SKW_PROCEED_XACT_75`, SPX v4 `PROCEED_XACT_75`, and SPX v5 `DM2_PROCEED_XACT_75`. Firestaff has a source-mapped cache/mode receipt, while the reference paths also mutate live creature/AI flags and invoke the 19f0_0891 transaction. Firestaff's XACT-use-item runtime helper fails closed and has no production platform route. All three definitions remain `PARTIAL`. Current counts: 3,459 unreviewed, 415 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,459 unreviewed, 488 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 random-turn XACT source pass (2026-11-01)

Compared DOS `SKW_PROCEED_XACT_57`, SPX v4 `PROCEED_XACT_57`, and SPX v5 `DM2_PROCEED_XACT_57`. Firestaff's callback helper models the random first movement, alternate attempt, and turn fallback, but no production AI/XACT route calls it. All three source definitions remain `PARTIAL`. Current counts: 3,456 unreviewed, 418 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,456 unreviewed, 491 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 target-move XACT source pass (2026-11-01)

Compared DOS `SKW_PROCEED_XACT_59_76`, SPX v4 `PROCEED_XACT_59_76`, and SPX v5 `DM2_PROCEED_XACT_59_76`. Firestaff models item selection and handling checks, but the source paths also issue 19f0_2165 toward the live target; Firestaff's runtime XACT helper fails closed before that command and has no production caller. All three rows remain `PARTIAL`. Current counts: 3,453 unreviewed, 421 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,453 unreviewed, 494 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 XACT 69 source correction (2026-11-01)

Compared DOS `SKW_PROCEED_XACT_69`, SPX v4 `PROCEED_XACT_69`, and SPX v5 `DM2_PROCEED_XACT_69`. All set a facing-adjacent target tile and update live creature target/action fields; this operation does not emit sound. Firestaff's helper computes related coordinates/command bytes but is mislabeled as sound and does not mutate live state or bind production callers. All three rows remain `PARTIAL`. Current counts: 3,450 unreviewed, 424 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,450 unreviewed, 497 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 XACT 64 source pass (2026-11-01)

Compared DOS `SKW_PROCEED_XACT_64`, SPX v4 `PROCEED_XACT_64`, and SPX v5 `DM2_PROCEED_XACT_64`. Firestaff mirrors possession, flag, and item checks, but the source paths also issue projectile command 0x81 and restore live flags; Firestaff's handler fails closed before launch and is not production-bound. All three definitions remain `PARTIAL`. Current counts: 3,447 unreviewed, 427 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,447 unreviewed, 500 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 XACT 70 source pass (2026-11-01)

Compared DOS `SKW_PROCEED_XACT_70`, SPX v4 `PROCEED_XACT_70`, and SPX v5 `DM2_PROCEED_XACT_70`. Sources construct target/action fields from party position and facing, check the creature at the adjacent target, and conditionally test item handling. Firestaff has a source-mapped receipt, but its runtime helper fails closed before lookup/state mutation and has no production caller. All three definitions remain `PARTIAL`. Current counts: 3,444 unreviewed, 430 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,444 unreviewed, 503 partial source/older-ledger rows, 2 partial source owners).


## Latest DM2 XACT 63 source correction (2026-11-01)

Compared DOS `SKW_PROCEED_XACT_63`, SPX v4 `PROCEED_XACT_63`, and SPX v5 `DM2_PROCEED_XACT_63`. These check whether a creature ahead can handle the requested item; they do not cast spells. Firestaff has a matching query helper, but its XACT dispatcher does not call it in production and labels the operation as cast spell. All three rows remain `PARTIAL`. Current counts: 3,441 unreviewed, 433 partial, 50 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog 3,949 (3,441 unreviewed, 506 partial source/older-ledger rows, 2 partial source owners).


## Latest source review: equipment assessment callback (2026-11-01)

DOS `SKW_14cd_2807`, SPX v4 `_14cd_2807_CREATURE`, and SPX v5 `DM2_14cd_2807` all score usable possessed items through the 48ae query; their paired `14cd_2886` routine walks the possession chain. Firestaff has callback-shaped scoring and chain-walk helpers, but no production combat/AI binding. All three remain `PARTIAL`. Active-source counts: 3,438 unreviewed, 436 partial, 50 implemented-parity.


## Latest source review: XACT 68 combat assessment (2026-11-01)

DOS `SKW_PROCEED_XACT_68`, SPX v4 `PROCEED_XACT_68`, and SPX v5 `DM2_PROCEED_XACT_68` compare facing-creature attack/defense values using the 14cd_2886 and 48ae_0767 paths, then update live AI state. Firestaff has a corresponding receipt helper but no production dispatcher/state-commit binding. All three remain `PARTIAL`. Active-source counts: 3,435 unreviewed, 439 partial, 50 implemented-parity.


## Latest source review: XACT 77 walk-path planning (2026-11-01)

DOS `SKW_PROCEED_XACT_77`, SPX v4 `PROCEED_XACT_77`, and SPX v5 `DM2_PROCEED_XACT_77` walk type-17 plan entries, append walk candidates, and search for a path. Firestaff has a structure-only receipt without live-list traversal or production path binding. All three remain `PARTIAL`. Active-source counts: 3,432 unreviewed, 442 partial, 50 implemented-parity.


## Latest source review: XACT 78 map movement (2026-11-01)

DOS `SKW_PROCEED_XACT_78`, SPX v4 `PROCEED_XACT_78`, and SPX v5 `DM2_PROCEED_XACT_78` calculate direction toward the party, test adjacent-tile passability on the same map, and issue the movement turn. Firestaff has only the map-match receipt; the movement calculation/query/dispatch has no production binding. All three remain `PARTIAL`. Active-source counts: 3,429 unreviewed, 445 partial, 50 implemented-parity.


## Latest source review: XACT 80 movement delegation (2026-11-01)

DOS `SKW_PROCEED_XACT_80`, SPX v4 `PROCEED_XACT_80`, and SPX v5 `DM2_PROCEED_XACT_80` set temporary movement flags, derive the direction/mode, delegate to `CREATURE_GO_THERE`, then restore the saved flags. Firestaff records the intended fields without live movement or production binding. All three remain `PARTIAL`. Active-source counts: 3,426 unreviewed, 448 partial, 50 implemented-parity.


## Latest source review: XACT 83 command selection (2026-11-01)

DOS `SKW_PROCEED_XACT_83`, SPX v4 `PROCEED_XACT_83`, and SPX v5 `DM2_PROCEED_XACT_83` check bit 7/selector, write a bounded `0x23`-series command, and return variant result codes. Firestaff models the decision in a receipt but does not apply it to live data through a production caller. All three remain `PARTIAL`. Active-source counts: 3,423 unreviewed, 451 partial, 50 implemented-parity.


## Latest source review: XACT 91 possession item checks (2026-11-01)

DOS `SKW_PROCEED_XACT_91`, SPX v4 `PROCEED_XACT_91`, and SPX v5 `DM2_PROCEED_XACT_91` query two selected item ids against the creature possession and pass if either is usable. Firestaff models the result in helpers but has no production XACT binding. All three remain `PARTIAL`. Active-source counts: 3,420 unreviewed, 454 partial, 50 implemented-parity.


## Latest source review: creature walk dispatcher (2026-11-01)

DOS `SKW_CREATURE_WALK_NOW`, SPX v4 `CREATURE_WALK_NOW`, and SPX v5 `DM2_CREATURE_WALK_NOW` coordinate attack setup, movement planning, pit/teleport handling, record movement and recovery. Firestaff has a similar callback helper but no production DM2 runtime caller or fully verified platform callback ownership. All three remain `PARTIAL`. Active-source counts: 3,417 unreviewed, 457 partial, 50 implemented-parity.


## Latest source review: CCM06 direction update (2026-11-01)

DOS `SKW_1887_05aa`, SPX v4 `CREATURE_CCM06`, and SPX v5 `DM2_CREATURE_CCM06` select and store a new direction when facing opposite the target. Firestaff has the matching helper and a production CCM route, but source RNG sequence and all-platform route coverage remain unverified. All three remain `PARTIAL`. Active-source counts: 3,414 unreviewed, 460 partial, 50 implemented-parity.


## Latest source review: CCM0B path/message action (2026-11-01)

DOS `SKW_1887_0c75`, SPX v4 `CREATURE_CCM0B`, and SPX v5 `DM2_CREATURE_CCM0B` invoke the 19f0_0d10 path/message condition, then issue target-tile message type 2 for action 0x0b. Firestaff has a callback implementation but lacks verified production route and full platform message ownership. All three remain `PARTIAL`. Active-source counts: 3,411 unreviewed, 463 partial, 50 implemented-parity.


## Latest source review: creature shoot-item action (2026-11-01)

DOS `SKW_1887_0eca` and SPX v5 `DM2_CREATURE_SHOOT_ITEM` select/cut a usable possession item, derive randomized projectile damage, clamp it, and launch it. The v5 row was already partial; DOS is now recorded as partial because Firestaff does not bind the complete selection-to-launch sequence in production. Active-source counts: 3,410 unreviewed, 464 partial, 50 implemented-parity.


## Latest source review: creature transformation (2026-11-01)

DOS `SKW_1887_126d`, SPX v4 `CREATURE_TRANSFORM`, and SPX v5 `DM2_CREATURE_TRANSFORM` perform transformation effects, replacement creature/AI/HP/animation setup, level checks, and possible record deletion. No corresponding Firestaff implementation was found. All three are `MISSING`. Active-source counts: 3,407 unreviewed, 464 partial, 3 missing, 50 implemented-parity.


## Latest source review: explode/summon creature action (2026-11-01)

DOS `SKW_1887_141c`, SPX v4 `CREATURE_EXPLODE_OR_SUMMON`, and SPX v5 `DM2_CREATURE_EXPLODE_OR_SUMMON` implement explosion, minion creation or transformation/rebind modes. Firestaff routes a related callback through CCM, but exact platform-specific state, RNG, and side effects remain partial. All three remain `PARTIAL`. Active-source counts: 3,404 unreviewed, 467 partial, 3 missing, 50 implemented-parity.


## Latest source review: 1BA1B tile passability predicate (2026-11-01)

DOS `R_1BA1B` and SPX v5 `DM2_1BA1B` decide path/LOS admission for floor, open tiles, teleporters and rebirth-altar doors. Firestaff has the predicate helpers, but the production path/LOS callbacks and supported-platform binding remain open. Both remain `PARTIAL`. Active-source counts: 3,402 unreviewed, 469 partial, 3 missing, 50 implemented-parity.


## Latest source review: 19f0_045a tile-cache refresh (2026-11-01)

DOS `SKW_19f0_045a`, SPX v4 `_19f0_045a`, and SPX v5 `DM2_19f0_045a` refresh cached tile and record-search fields when map/coordinates change. Firestaff has the cache helper, but production map/cache caller binding across platforms is unverified. All three remain `PARTIAL`. Active-source counts: 3,399 unreviewed, 472 partial, 3 missing, 50 implemented-parity.


## Latest source review: 19f0_04bf record-chain walk (2026-11-01)

DOS `SKW_19f0_04bf`, SPX v4 `_19f0_04bf`, and SPX v5 `DM2_19f0_04bf` return the cached first eligible tile record or skip record types 0-3 and cache the result. Firestaff has the cache helper, but production record-chain caller binding remains unverified. All three remain `PARTIAL`. Active-source counts: 3,396 unreviewed, 475 partial, 3 missing, 50 implemented-parity.


## Latest source review: 19f0_050f creature-record cache scan (2026-11-01)

DOS `SKW_19f0_050f`, SPX v4 `_19f0_050f`, and SPX v5 `DM2_19f0_050f` scan cached tile records to the first DB4 creature or end marker. Firestaff has the cache helper, but production map-record caller binding remains unverified. All three remain `PARTIAL`. Active-source counts: 3,393 unreviewed, 478 partial, 3 missing, 50 implemented-parity.


## Latest source review: 1c9a_0247 cache deallocation (2026-11-01)

DOS `SKW_1c9a_0247`, SPX v4 `_1c9a_0247_FREE_CACHE_FROM_CREATURE`, and SPX v5 `DM2_1c9a_0247` free two allocator/cache keys. V4 uses a different second selector (0x28000000); Firestaff’s wrapper remains a no-op, lacks that v4 variant, and has no production allocator/free binding. All three remain `PARTIAL`. Active-source counts: 3,390 unreviewed, 481 partial, 3 missing, 50 implemented-parity.


## Latest source review: GET_ITEM_NAME (2026-11-01)

DOS `SKW_GET_ITEM_NAME`, SPX v4 `GET_ITEM_NAME`, and SPX v5 `DM2_GET_ITEM_NAME` resolve cls1/cls2 from the item record, reset champion-bones owner state, decode the owner index for the cls1=0x15/cls2=0 bones record and accept it only below the party champion count, then query GDAT item-name text. SPX v4 uses its variant-specific bones item ID and global champion count. Firestaff has callback-based name lookup and an authenticated DB record→GDAT `dtText/0x18` receipt, but neither is bound to live DM2 item-name presentation; its leader-hand HUD explicitly suppresses DM2 names. All three definitions are `PARTIAL`. Active-source counts: 3,342 unreviewed, 522 partial, 5 missing, 56 implemented-parity, 8 architecture-specific, 2 outside-game; combined backlog 3,943 (3,342 unreviewed, 595 partial source/older-ledger rows, 5 missing, 2 partial source owners).


## Latest source review: GET_CREATURE_AT record-chain lookup (2026-11-01)

DOS `SKW_GET_CREATURE_AT`, SPX v4 `GET_CREATURE_AT`, and SPX v5 `DM2_GET_CREATURE_AT` find the first DB4 creature in a tile chain or return the null sentinel. Firestaff’s shared helper has the same filter and live AI/timer/world callers; corrupt chains fail closed. All three are `IMPLEMENTED_PARITY`. Active-source counts: 3,387 unreviewed, 481 partial, 3 missing, 53 implemented-parity.


## Latest source review: DRAW_ITEM_ICON (2026-11-01)

Compared DOS `SKW_DRAW_ITEM_ICON`, SPX v4 `DRAW_ITEM_ICON`, and both inventoried SPX v5 `DM2_DRAW_ITEM_ICON` definitions. The sources select an animated item icon frame from the record and slot, draw hand/inventory background plus optional action/selection slab, then choose button-group icon or static dialogue picture output; SPX v4 has distinct null-slot frame and slab-selection behavior. Firestaff has partial callback and structural receipt counterparts, but does not reproduce the background/highlight composition, lacks a live source-geometry/GDAT DM2 hand/inventory render route, and its leader-hand icon API has no authenticated rect. All four source rows remain `PARTIAL`. Active-source counts: 3,314 unreviewed, 549 partial, 5 missing, 56 implemented-parity, 8 architecture-specific, 2 outside-game; combined backlog 3,943 (3,314 unreviewed, 622 partial source/older-ledger rows, 5 missing, 2 partial source owners).


## Latest source review: SHOW_MENU_SCREEN (2026-11-01)

Compared DOS `SKW_SHOW_MENU_SCREEN` and SPX v5 `DM2_SHOW_MENU_SCREEN`. Both select the raw TITLE/0/7/4 menu screen or decoded TITLE/0/4 image, retain the credit/title image, close graphics data, repeatedly redraw and process cursor/input events until an exit code, and release raw or decoded allocations according to ownership. Firestaff has the live source-backed DM2 startup menu, original raw/decoded surface capture and menu state/input, but palette extraction, complete source loop/mouse/redraw ordering, allocation teardown and supported-platform lifecycle are not demonstrated as equivalent. Both source definitions are `PARTIAL`. Active-source counts: 3,314 unreviewed, 549 partial, 5 missing, 56 implemented-parity, 8 architecture-specific, 2 outside-game; combined backlog 3,943 (3,314 unreviewed, 622 partial source/older-ledger rows, 5 missing, 2 partial source owners).


## Latest source review: BURN_PLAYER_LIGHTING_ITEMS (2026-11-01)

Compared DOS `SKW_BURN_PLAYER_LIGHTING_ITEMS`, SPX v4 `BURN_PLAYER_LIGHTING_ITEMS`, and SPX v5 `DM2_BURN_PLAYER_LIGHTING_ITEMS`. All scan both hand slots for DBSPEC light flag 0x10, burn a positive charge, clear item importance at zero, and recalculate light once when any item burns. V4 iterates the source champion count minus the final champion when `glbNextChampionNumber != 0`, scans slots 1 then 0, and runs every 0x200 game ticks after incrementing `glbGameTick`. Firestaff’s callback matches the burn algorithm, but lacks a production DM2 timer/game-loop caller and edition-specific champion-range binding. All three remain `PARTIAL`. Current active-source counts: 3,028 unreviewed, 826 partial, 0 missing, 71 implemented-parity, 8 architecture-specific, 2 outside-game; combined backlog: 3,929 (3,028 unreviewed, 899 partial source/older-ledger rows, 0 missing, 2 partial source owners).


## Latest source review: 24a5_0732 centered text (2026-11-01)

Compared DOS `SKW_24a5_0732`, SPX v4 `DRAW_STUFF_STRINGS`, and SPX v5 `DM2_gfxstr_24a5_0732`. DOS/v5 query font metrics, encode uppercase and extended bytes into the source font alphabet, and draw centered; SPX v4 additionally preserves MBCS strings and prefixes converted single-byte strings with 0x02/0x20. Firestaff has a basic metrics helper, ASCII uppercase routine, and structural receipt that accepts externally measured width/MBCS state, but these do not provide a bound source metrics/encoding/render pipeline, and no production DM2 viewport caller uses the receipt. All three definitions remain `PARTIAL`. Active-source counts: 3,314 unreviewed, 549 partial, 5 missing, 56 implemented-parity, 8 architecture-specific, 2 outside-game; combined backlog 3,943 (3,314 unreviewed, 622 partial source/older-ledger rows, 5 missing, 2 partial source owners).


## Latest source review: DRAW_SCROLL_TEXT (2026-11-01)

Compared DOS `SKW_DRAW_SCROLL_TEXT`, SPX v4 `DRAW_SCROLL_TEXT`, and both SPX v5 `DM2_DRAW_SCROLL_TEXT` definitions. They query the scroll message, set the scroll panel, draw background/overlay, wrap text to the expanded panel width, calculate edition-specific vertical centering/line advance, and render each source-encoded line. SPX v4 additionally selects MBCS-dependent spacing and preserves MBCS strings. Firestaff's GUI callback shell only queries text and paints the two images; its core receipt records intended line count/centering but produces no line layout or pixels, and no production DM2 caller binds it. All four rows remain `PARTIAL`. Active-source counts: 3,314 unreviewed, 549 partial, 5 missing, 56 implemented-parity, 8 architecture-specific, 2 outside-game; combined backlog 3,943 (3,314 unreviewed, 622 partial source/older-ledger rows, 5 missing, 2 partial source owners).


## Latest source review: CHECK_ROOM_FOR_CONTAINER (2026-11-01)

Compared DOS `SKW__CHECK_ROOM_FOR_CONTAINER`, SPX v4 `__CHECK_ROOM_FOR_CONTAINER`, and SPX v5 `DM2__CHECK_ROOM_FOR_CONTAINER`. All guard null/current-container handles, detach at most eight direct children, null-fill unused hand-container slots, and cache the current container so repeated calls do nothing. Firestaff's callback helper models those broad operations but accepts arbitrary `max_items` instead of imposing the fixed source capacity of eight and has no production DM2 caller/record-owner binding. All three variants remain `PARTIAL`. Active-source counts: 3,314 unreviewed, 549 partial, 5 missing, 56 implemented-parity, 8 architecture-specific, 2 outside-game; combined backlog 3,943 (3,314 unreviewed, 622 partial source/older-ledger rows, 5 missing, 2 partial source owners).


## Latest source review: MONEY_BOX_SURVEY (2026-11-01)

Compared DOS `SKW_MONEY_BOX_SURVEY`, SPX v4 `MONEY_BOX_SURVEY`, and both SPX v5 `DM2_MONEY_BOX_SURVEY` definitions. They count all ten currency types, emit rows only for ordered coin kinds, and calculate the total as count multiplied by each source denomination value before drawing the palette-13 amount at the variant-specific total rect (DOS/v5 0x239, v4 569). Firestaff's PC34 helper draws count rows but totals raw counts; the source-oriented receipt draws no survey and omits denomination arithmetic. Its authenticated source-record coin-count helper is not connected to a production DM2 survey renderer. All four definitions remain `PARTIAL`. Active-source counts: 3,314 unreviewed, 549 partial, 5 missing, 56 implemented-parity, 8 architecture-specific, 2 outside-game; combined backlog 3,943 (3,314 unreviewed, 622 partial source/older-ledger rows, 5 missing, 2 partial source owners).


## Latest source review: 24a5_0e82 scaled bar fill (2026-11-01)

Compared DOS `SKW_24a5_0e82` and both duplicate SPX v5 `DM2_guidraw_24a5_0e82` definitions. Source picks foreground color from thresholds -512/0, scales the value/min/max range to 10000, gets a scaled rect, optionally expands and offsets the background and paints a remainder/tail segment. Firestaff's callback routine implements substantial pieces, including threshold colors, border offset and remainder fill, but no production DM2 HUD route binds source rect/palette/blit ownership; its separate core receipt is a different power-stat formula and does not model this operation. All three definitions remain `PARTIAL`. Active-source counts: 3,314 unreviewed, 549 partial, 5 missing, 56 implemented-parity, 8 architecture-specific, 2 outside-game; combined backlog 3,943 (3,314 unreviewed, 622 partial source/older-ledger rows, 5 missing, 2 partial source owners).


## Latest source review: 24a5_1532 skill/ability panel (2026-11-01)

Compared DOS `SKW_24a5_1532` and both duplicate SPX v5 `DM2_24a5_1532` definitions. They draw active-champion skill rows from source GDAT labels and query skill levels (cap 16, skip level 1), then draw six ability rows with current-versus-prior comparison colors and source-layout max values. Firestaff's skproject panel helper is a structural receipt only; its actual M11 skills/statistics view is a ReDMCSB DM1 feature, not a DM2 equivalent. No live DM2 skill/ability panel renderer exists. All three definitions remain `PARTIAL`. Active-source counts: 3,314 unreviewed, 549 partial, 5 missing, 56 implemented-parity, 8 architecture-specific, 2 outside-game; combined backlog 3,943 (3,314 unreviewed, 622 partial source/older-ledger rows, 5 missing, 2 partial source owners).


DOS `SKW_DRAW_HAND_ACTION_ICONS`, SPX v4 `DRAW_HAND_ACTION_ICONS` and both duplicate SPX v5 `DM2_DRAW_HAND_ACTION_ICONS` definitions are now compared. Each selects the hand background GDAT and direction-adjusted rectangle, draws an item on the wood panel, and applies cooldown/sleep dimming; the source also blacks out a dead hero's hand rectangle. Firestaff has a live source-backed runtime owner for both hand backdrops and the selected state, with a viewport renderer and selected-hand item image route. The production M11 viewport now black-fills bound zero-HP hand rectangles and centers admitted item bitmaps at decoded dimensions as the source does. Its temporary wood-panel image composition still does not reproduce the complete source `DRAW_ITEM_ON_WOOD_PANEL` behavior, and exact all-platform runtime coverage remains open. All four definitions remain `PARTIAL`. Historical active-source counts at the recorded review point: 3,278 unreviewed, 585 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,278 unreviewed, 658 partial source/older-ledger rows, 5 missing, 2 partial source owners).


DOS `SKW_29ee_0396`, both duplicate SPX v5 `DM2_29ee_0396` helpers and the SPX v4 inline formation draw in `UPDATE_RIGHT_PANEL` are compared. They draw the F5 squad background, crop living heroes' GDAT portraits by facing into formation rectangles, suppress the dragged hero, optionally jitter icons, animate directional aura overlays and gray the panel state. Firestaff has a partial squad-icon crop helper plus distinct live Amiga and Towns formation paths, but lacks the full DOS/PC formation panel, drag/jitter/aura animation and overlay behavior across supported platforms. The DOS and both SPX v5 rows remain `PARTIAL`. Historical active-source counts at the recorded review point: 3,275 unreviewed, 588 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,275 unreviewed, 661 partial source/older-ledger rows, 5 missing, 2 partial source owners).


DOS `SKW_DRAW_PLAYER_NAME_AT_CMDSLOT`, SPX v4 `DRAW_PLAYER_NAME_AT_CMDSLOT` and both SPX v5 `DM2_DRAW_PLAYER_NAME_AT_CMDSLOT` copies are compared. Each draws the two interface command icons and selected hero name in the command panel, but highlight ownership differs: DOS uses `mouse_unk0e`, v4 uses champion-leader state and orange, and v5 uses event hero. Firestaff has callback and structural-receipt pieces for common icon/name rectangles and v5 event color, but no live panel caller and no integrated DOS/v4 color-index owner. All four rows remain `PARTIAL`. Historical active-source counts at the recorded review point: 3,271 unreviewed, 592 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,271 unreviewed, 665 partial source/older-ledger rows, 5 missing, 2 partial source owners).


DOS `SKW_DRAW_PLAYER_ATTACK_DIR`, SPX v4 `DRAW_PLAYER_ATTACK_DIR` and both SPX v5 `DM2_DRAW_PLAYER_ATTACK_DIR` copies are compared. They draw the F6 attack-direction background, selected hero's facing-cropped squad icon/local palette, optional AuraOfSpeed jitter, a selected directional/tick-frame enchantment aura, and the two turn arrows. DOS uses its own selected-hero/aura fields and jitter behavior; v4/v5 use active champion, absdir relative to party facing and gametick. Firestaff has a partial callback and a structural draw receipt; its Towns HUD planner has a separate selected-aura material route, but neither establishes the complete interactive right-panel raster/caller path across supported platforms. All four rows remain `PARTIAL`. Historical active-source counts at the recorded review point: 3,267 unreviewed, 596 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,267 unreviewed, 669 partial source/older-ledger rows, 5 missing, 2 partial source owners).


DOS `SKW_DRAW_SPELL_TO_BE_CAST`, SPX v4 `DRAW_SPELL_TO_BE_CAST` and both SPX v5 `DM2_DRAW_SPELL_TO_BE_CAST` copies are compared. They reset the right panel, optionally draw the cast-frame icon, then draw the active champion's rune string into source button rectangles with edition palette colors. Firestaff's callback and structural receipt closely match the bounded frame/rune sequence, but no production DM2 spell-panel route consumes them; live rune text/font presentation and supported-platform integration remain open. All four rows remain `PARTIAL`. Historical active-source counts at the recorded review point: 3,263 unreviewed, 600 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,263 unreviewed, 673 partial source/older-ledger rows, 5 missing, 2 partial source owners).


DOS `SKW_DRAW_CMD_SLOT`, SPX v4 `DRAW_CMD_SLOT` and both SPX v5 `DM2_DRAW_CMD_SLOT` definitions are compared. Normal mode draws a source command icon and localized CMDSTR name; magical-map mode draws a held-container icon selected from command-record data at a different button rectangle. Firestaff's structural receipt captures both branches, but its GUI callback uses a fixed icon in either mode, omits the command name, and has no production command-record/panel-state owner. All four definitions remain `PARTIAL`. Historical active-source counts at the recorded review point: 3,259 unreviewed, 604 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,259 unreviewed, 677 partial source/older-ledger rows, 5 missing, 2 partial source owners).


DOS `SKW_DRAW_CHIP_OF_MAGIC_MAP`, SPX v4 `DRAW_CHIP_OF_MAGIC_MAP` and both duplicate SPX v5 `DM2_DRAW_CHIP_OF_MAGIC_MAP` definitions are compared. The source clips a map-sized tile to the magic-map viewport, adjusts source x/y offsets from the clipped edge when horizontal/vertical mirror bits are set, adds the frame atlas offset and blits with source alpha/palette. Firestaff's callback computes a full destination and frame X offset but lacks map-rectangle clipping and edge-dependent crop offsets. Separate viewport map-chip rendering paths do not establish this generic magic-map panel operation; all four definitions remain `PARTIAL`. Historical active-source counts at the recorded review point: 3,255 unreviewed, 608 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,255 unreviewed, 681 partial source/older-ledger rows, 5 missing, 2 partial source owners).


DOS `SKW_DRAW_MONEYBOX`, SPX v4 `DRAW_MONEYBOX` and both SPX v5 `DM2_DRAW_MONEYBOX` copies are compared. They draw the moneybox frame, enumerate ten ordered coin types, resolve each denomination's own GDAT image/local palette, and scatter up to 32 coin sprites into its rect using the rotating source table and clipping. Firestaff now resolves the active action-hand moneybox, source-ordered denominations and record-owned coin charges in the M11 runtime, then paints the frame and coin sprites with the source rect IDs, local palettes, scatter table and `RECT_11` clipping. This closes the prior missing M11 draw owner, but the event route for clicks 228–233, deposit/withdraw record mutations and per-platform runtime evidence are still open. The four source rows remain `PARTIAL`. Historical active-source counts at the recorded review point: 3,251 unreviewed, 612 partial, 5 missing, 56 implemented-parity, 8 architecture-specific and 2 outside-game; combined DM2 backlog: 3,943 open rows (3,251 unreviewed, 685 partial source/older-ledger rows, 5 missing, 2 partial source owners).


Compared DOS `SKW_IS_TILE_PASSAGE`/`SKW_GET_TILE_VALUE`, SPX v4 `IS_TILE_PASSAGE`/`GET_TILE_VALUE`, SPX v5 `DM2_IS_TILE_PASSAGE`/`DM2_GET_TILE_VALUE`, and SKULLWIN. Firestaff's tile-passage helper now checks source tile-record byte 4 bit 0 for class-5 teleporter cells, correcting the earlier missing predicate. Cardinal edges are represented; corner and out-of-range behavior still has bounds guards, and no authenticated live active-map/record binding across supported platforms is established. The three platform-specific GET_TILE_VALUE rows and SKULLWIN `DM2_GET_TILE_VALUE` remain `PARTIAL`; the SKULLWIN named row was corrected from parity because its caller path is not proven. Historical counts at the original source review point: 3,031 unreviewed, 822 partial, 0 missing, 71 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog: 3,928 open rows (3,031 unreviewed, 895 partial source/older-ledger rows, 0 missing, 2 partial source owners).


DOS `SKW_1887_126d`, SPX v4 `CREATURE_TRANSFORM`, and SPX v5 `DM2_CREATURE_TRANSFORM` map to Firestaff’s callback transformation handler and CCM dispatch model. The source variants progress transform phases and create cloud/noise effects, then replace the creature type and update HP, AI and animation before level-admission cleanup. Firestaff’s helper covers bounded phase/cloud/noise and delete gates, but the source replacement mutations are deferred to an unbound host; the helper has no live DM2 runtime caller. Both rows remain `PARTIAL`. Historical counts at that review point: 3,031 unreviewed, 822 partial, 0 missing, 71 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog: 3,928 open rows (3,031 unreviewed, 895 partial source/older-ledger rows, 0 missing, 2 partial source owners).


DOS `SKW_PROCEED_CCM`, SPX v4 `PROCEED_CCM`, and SPX v5 `DM2_PROCEED_CCM` dispatch the active creature command byte to command-specific handlers, then apply result-dependent creature timer and game-tick updates. Firestaff has a source command-group matrix and callback receipt, but the generic CCM runner rejects commands without authenticated decoded operands and the callback creature-dispatch adapter has no production caller. Handler execution and edition/platform state writeback remain open; all three source rows remain `PARTIAL`. Historical counts at that review point: 3,031 unreviewed, 822 partial, 0 missing, 71 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog: 3,928 open rows (3,031 unreviewed, 895 partial source/older-ledger rows, 0 missing, 2 partial source owners).


DOS `SKW_1887_141c`, SPX v4 `CREATURE_EXPLODE_OR_SUMMON`, and SPX v5 `DM2_CREATURE_EXPLODE_OR_SUMMON` are source-compared against Firestaff’s CCM callback. DOS/v5 include self-destruct, current-type summon, and type-rebind modes; SPX v4 summons the fixed Dragoth minion and has no rebind mode. Firestaff’s shared callback models the broad modes but is not edition-equivalent for SPX v4, defers rebind AI/HP/animation mutation, and has no live runtime caller. All three remain `PARTIAL`. Historical counts at that review point: 3,031 unreviewed, 822 partial, 0 missing, 71 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog: 3,928 open rows (3,031 unreviewed, 895 partial source/older-ledger rows, 0 missing, 2 partial source owners).


The DOS, SPX v4 and SPX v5 creature-transform helpers all map to Firestaff’s CCM transformation callback. Their phase/cloud/noise sequencing is partly represented, but byte-versus-signed phase thresholds differ in DOS, and source creature-type, HP, AI and animation mutation is deferred rather than implemented in the helper. There is no live production caller. All three definitions remain `PARTIAL`. Historical counts at that review point: 3,031 unreviewed, 822 partial, 0 missing, 71 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog: 3,928 open rows (3,031 unreviewed, 895 partial source/older-ledger rows, 0 missing, 2 partial source owners).


DOS and SPX v5 `R_1FE74` now map to separate Firestaff wrappers that preserve their source parameter ordering and share the signed-16-bit delta, axis-selection and mode-specific inclusive sign predicate. Both source files label the helper unreferenced, so this establishes standalone function parity without claiming a gameplay caller. Both definitions are `IMPLEMENTED_PARITY`. Historical counts at that review point: 3,031 unreviewed, 822 partial, 0 missing, 71 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog: 3,928 open rows (3,031 unreviewed, 895 partial source/older-ledger rows, 0 missing, 2 partial source owners).


SPX v4 `BURN_PLAYER_LIGHTING_ITEMS` now has an individual active-source review row. Its hand-slot and burn behavior matches Firestaff’s callback, but the live source runs it every 0x200 ticks and uses `glbNextChampionNumber` for the champion-range exclusion; Firestaff has no production timer/game-loop caller or v4 range binding. It remains `PARTIAL`. Historical active-source counts at the recorded review point: 3,030 unreviewed, 823 partial, 0 missing, 71 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog: 3,928 open rows (3,030 unreviewed, 896 partial source/older-ledger rows, 0 missing, 2 partial source owners).


## Latest source review: CALC_PLAYER_WEIGHT (2026-11-01)

Compared DOS `SKW_CALC_PLAYER_WEIGHT`, SPX v4 `CALC_PLAYER_WEIGHT`, and SPX v5 `SKW_CALC_PLAYER_WEIGHT`. The routines sum 30 inventory slots, conditionally add eight items from the open chest held in the selected hand, store the resulting hero weight, and set flag `0x1000`. Firestaff's bounded helpers now wrap both inventory and open-chest accumulators to 16 bits, matching source storage width. No production caller writes the authoritative live weight, and active hand/container state is not bound across supported platforms. The flattened SPX v5 trace also limits body-level validation. All three variants remain `PARTIAL`. Historical counts at the previous review pass: 3,028 unreviewed, 826 partial, 0 missing, 71 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog: 3,929 (3,028 unreviewed, 899 partial source/older-ledger rows, 0 missing, 2 partial source owners).


## Latest source review: CALC_IMAGE_BYTE_LENGTH (2026-11-01)

Compared DOS `SKW_CALC_IMAGE_BYTE_LENGTH`, SPX v4 `CALC_IMAGE_BYTE_LENGTH`, and SPX v5 `DM2_CALC_IMAGE_BYTE_LENGTH`. All use the bitmap header preceding pixel data and calculate width times height, rounding 4-bpp width up to an even pixel count before halving it. DOS and v5 return 32-bit lengths; v4 adds a power-debug pointer guard and narrows its result to 16 bits. Firestaff has a matching header accessor and arithmetic helper, but it does not reproduce v4’s guard/narrowing in a variant-specific owner or bind the result to production palette/render callers across supported platforms. All three remain `PARTIAL`. Historical counts at the previous review pass: 3,025 unreviewed, 829 partial, 0 missing, 71 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog: 3,929 (3,025 unreviewed, 902 partial source/older-ledger rows, 0 missing, 2 partial source owners).


## Latest source review: CALC_CENTERED_RECT_IN_RECT (2026-11-01)

Compared DOS `SKW_CALC_CENTERED_RECT_IN_RECT`, SPX v4 `CALC_CENTERED_RECT_IN_RECT`, and SPX v5 `calc_centered_rect_in_rect`. Firestaff has the same center-offset and size assignment as DOS/v5 on valid dimensions. DOS adds null-pointer no-op behavior; v4 uses a right shift that can differ from C division for oversized rectangles with negative odd remainders and returns its destination pointer. Firestaff’s helper has no null guards or production callers, leaving source GUI/image routes and supported-platform ownership open. All three definitions remain `PARTIAL`. Historical counts at the previous review pass: 3,022 unreviewed, 832 partial, 0 missing, 71 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog: 3,929 (3,022 unreviewed, 905 partial source/older-ledger rows, 0 missing, 2 partial source owners).


## Latest source review: GET_PLAYER_WEIGHT (2026-11-01)

Compared DOS `SKW_GET_PLAYER_WEIGHT`, SPX v4 `GET_PLAYER_WEIGHT`, and SPX v5 `get_player_weight`. Each returns zero for a defeated hero; otherwise it starts with stored hero weight and adds the held-hand weight only for the source-selected/event hero. Firestaff’s helper had omitted stored carried weight; it now accepts that value and wraps the active-hand addition to source 16-bit width. No production caller binds the DOS mouse hero, v4 leader or v5 event-hero state to live hero/hand weights across supported platforms. All three remain `PARTIAL`. Historical counts at the previous review pass: 3,019 unreviewed, 835 partial, 0 missing, 71 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog: 3,929 (3,019 unreviewed, 908 partial source/older-ledger rows, 0 missing, 2 partial source owners).


## Latest source review: QUERY_ITEM_WEIGHT (2026-11-01)

Compared DOS `SKW_QUERY_ITEM_WEIGHT`, SPX v4 `QUERY_ITEM_WEIGHT`, and SPX v5 `DM2_QUERY_ITEM_WEIGHT`. Each is a direct call to its edition’s `QUERY_ITEM_VALUE(item, 1)`; DOS/v5 return 16-bit values while v4 returns 32-bit. Firestaff has a matching 16-bit callback forwarder and an int32 skproject receipt path for class 1. The underlying recursive item-value algorithms, edition-specific record/charge owners and production callers remain to be checked against all supported platforms, so all three wrappers are `PARTIAL`. Historical counts at the previous review pass: 3,016 unreviewed, 838 partial, 0 missing, 71 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog: 3,929 (3,016 unreviewed, 911 partial source/older-ledger rows, 0 missing, 2 partial source owners).


## Latest source review: QUERY_ITEM_VALUE (2026-11-01)

Compared DOS `SKW_QUERY_ITEM_VALUE`, SPX v4 `QUERY_ITEM_VALUE`, and SPX v5 `DM2_QUERY_ITEM_VALUE`. All cover base GDAT values, charge bonuses, recursive open-container contents and special moneybox handling; DOS accumulates in 16 bits, v4 in 32 bits, and v5 accumulates in 32-bit registers but narrows charged products and recursive/final returns to 16 bits. Firestaff now exposes separate DOS and SPX v5 routes that model their respective narrowing points, alongside the wide SPX v4 route. Bounded recursion/missing-record guards differ from source termination, and no production edition-specific record/GDAT owner binds the query across supported platforms. All three source rows remain `PARTIAL`. Current active-source counts at that review point: 3,013 unreviewed, 841 partial, 0 missing, 71 implemented-parity, 8 architecture-specific, 2 outside-game; combined DM2 backlog: 3,929 (3,013 unreviewed, 914 partial source/older-ledger rows, 0 missing, 2 partial source owners).


## Latest source review: PLAYER_CONSUME_OBJECT (2026-12-07)

Compared legacy DOS `SKW_PLAYER_CONSUME_OBJECT` (`dm2byf.cpp:7045`), SPX v4 `PLAYER_CONSUME_OBJECT` (`skchamp.cpp:1323`) and SPX v5 `DM2_PLAYER_CONSUME_OBJECT` (`skhero.cpp:3000`). All route food, water, potions, scrolls and other item behaviors; their argument and hand ownership differ, and DOS/v5 have distinct empty-hand mouse-capture transitions. Food increases the selected hero's food up to 0x800, applies item-bonus mode 2, deallocates the record and clears its owner. Firestaff's narrow callback only forwards a supplied item category and does not implement these effects or bind M11's DM2 event 70. All three source definitions remain `PARTIAL`. The older SKULLWIN named-symbol row was also downgraded: it describes the narrow generic callback, not source-function parity. At the PLAYER_CONSUME_OBJECT review point, active-source counts were 2,695 unreviewed, 1,151 partial, 0 missing, 106 implemented-parity, 12 architecture-specific, and 2 outside-game (3,966 rows); the generated backlog then had 4,011 open rows (2,694 unreviewed, 1,315 partial, 2 partial source owners).

## Latest source review: DM2 UI input owners (2026-12-07)

Compared SPX v5 `DM2_HANDLE_UI_EVENT` (`uiinput.cpp:290`), `DM2_EXEC_EVENT` (`uiinput.cpp:574`) and `DM2_EVENT_LOOP` (`uiinput.cpp:919`) with Firestaff's callback adapters and M11 production switch. The source UI handler gates input by movement direction, blocked state, viewport generation and game-end state, then routes event 70 to item consumption and event 129 to party-position recompute plus UI refresh; additional event families own map/rune, sleep/wake, menu and panel behavior. Firestaff's callback adapters have no production caller, and M11 directly routes only selected events without the common source gates or event-70 owner. The bytecode adapter lacks bound event memory/render state, and the event-loop adapter lacks production mouse, queue-retry, refresh and rendering owners. These SPX v5 rows remain `PARTIAL`; this comparison does not establish parity for DOS or SPX v4.


## Latest source review: DRAW_PLAYER_3STAT_TEXT (2026-12-07)

Compared both duplicate SPX v5 `DM2_DRAW_PLAYER_3STAT_TEXT` definitions (`skguidr5.cpp:261`, `skguidrw.cpp:261`) with SPX v4 `DRAW_PLAYER_3STAT_TEXT` and its extended-mode `DRAW_CUR_MAX_HMS` (`skguidrw.cpp:2050`). Firestaff now models stamina division by ten and standard three-digit or extended four-digit current/max text in source-core receipts. Existing three-digit APIs remain compatible. The production M11 pane renderer does not call these receipts or receive `SkCodeParam::bUseDM2ExtendedMode`; local-text/GDAT drawing and all other supported platform routes remain unbound. Both duplicate source rows are `PARTIAL`.

Applying the active-source review overrides gives 2,692 unreviewed, 1,154 partial, 0 missing, and 106 implemented-parity definitions; the generated DM2 backlog at that review point had 4,011 open rows (2,692 unreviewed, 1,317 partial, 2 partial source owners).

## Latest source review: DRAW_MAP_CHIP (2026-12-07)

Compared DOS `SKW_DRAW_MAP_CHIP`, SPX v4 `DRAW_MAP_CHIP`, both duplicate SPX v5 `DM2_DRAW_MAP_CHIP` definitions, SKULLWIN and SKWIN. Firestaff now summarizes a tile, resolves its graphics-set bitmap/palette and draws bounded base chips for walls/map exits, floor/pit/teleporter, pitfall and door states. Source wall/floor ornaments, level-specific pit graphics, animated trick walls/teleporters, stairs, record overlays, flags and production M11/platform binding remain missing. All six source locations are `PARTIAL`.

Applying the active-source review overrides gives 2,692 unreviewed, 1,154 partial, 0 missing, and 106 implemented-parity definitions; the generated DM2 backlog has 4,012 open rows (2,692 unreviewed, 1,318 partial source or older-ledger rows, 2 partial source owners).

## Latest source review: QUERY_PLAYER_SKILL_LV (2026-11-02)

Compared DOS `SKW_QUERY_PLAYER_SKILL_LV`, SPX v4 `QUERY_PLAYER_SKILL_LV`, SPX v5 `DM2_QUERY_PLAYER_SKILL_LV`, SKWIN `QUERY_PLAYER_SKILL_LV`, and the SKULLWIN variant. All store skill XP at 32-bit width and derive levels from unsigned 0x200 thresholds; subskills add the parent skill XP using the optional parent bonus multiplier, halve the sum, and optionally apply the queried skill bonus with a minimum result of one. The Firestaff helper now keeps 32-bit skill values through the calculation, and its callback adapter preserves the source `include_bonus` flag and requires the source override/sleeping state. The older named-symbol rows were remapped from the unrelated base/temporary-level helper to this source-matched calculation. Live query ownership for each edition and supported platform remains open.

## Latest source review: PUSH_PULL_RIGID_BODY (2026-11-02)

DOS `SKW_PUSH_PULL_RIGID_BODY`, SPX v4 `PUSH_PULL_RIGID_BODY` and SPX v5 `DM2_PUSH_PULL_RIGID_BODY` are compared against their SKProject bodies and Firestaff's `dm2_v1_push_pull_rigid_body` helper. All six click-zone direction and turn-mode choices match. The source first admits the target with `IS_CREATURE_MOVABLE_THERE`, checks the edition's rigid-body weight predicate, and uses the full `PERFORM_MOVE` transaction; when that predicate fails it emits variant-specific noise for live heroes/champions. Firestaff instead directly moves any record returned by its callback, checks only destination blocking, and queues unconditional generic noise. Its helper has no production caller. All three definitions remain `PARTIAL`; movement admission, object class, transaction, source feedback, and supported-platform routes remain open.

With active-source review overrides applied, the inventory currently maps 2,692 as `UNREVIEWED`, 1,154 as `PARTIAL`, 0 as `MISSING`, and 106 as `IMPLEMENTED_PARITY`.

## Latest source review: PERFORM_TURN_SQUAD (2026-11-02)

## Teleporter transition source review

`DM2_move_2fcf_0434` now resolves the DB1 destination and rotation from the live mutable runtime record pool when movement or turning enters an enabled party teleporter. The decoder uses the authenticated source word byte order. Keep the symbol `PARTIAL`: Firestaff still lacks the complete source map-owner/record-link transaction, teleporter sound behavior and native platform callers.

Compared DOS `SKW_PERFORM_TURN_SQUAD`, SPX v4 `PERFORM_TURN_SQUAD`, SPX v5 `DM2_PERFORM_TURN_SQUAD`, and the SKULLWIN callback helper. Firestaff now binds turning to the live DM2 runtime: zero input is a no-op, champion facing directions reset, stair tiles resolve the other level and destination facing, and an active DB1 teleporter transitions before an ordinary turn. The source also removes and reinserts the party record around rotation; v4 has a turn Lua hook; its extra stair-direction argument is unused in the retail DM2 body, and v5 uses `map_3BF83`. Those source state effects and complete DOS/SPX runtime and platform routes remain open, so all four source rows remain `PARTIAL`.

With active-source review overrides applied, the inventory currently maps 2,692 as `UNREVIEWED`, 1,154 as `PARTIAL`, 0 as `MISSING`, and 106 as `IMPLEMENTED_PARITY`.

## Latest source review: STAIRS TRANSITION (2026-11-02)

Compared DOS `SKW_12b4_00af`, SPX v4 `_12b4_00af`, SPX v5 `DM2_move_12b4_00af`, and SKULLWIN `DM2_move_12b4_00af`. All resolve the destination map from the stair lead bit, rotate the party using the destination tile direction, and restore their source map owner. Firestaff now binds its destination and direction queries to the live movement and turn paths; source party-record relocation and source map-switch/global side effects remain incomplete. SPX v4's extra stair-direction parameter is unused in the retail DM2 body; its Bloodwych-only special-direction branch is outside scope. All four source rows remain `PARTIAL`.

With active-source review overrides applied, the inventory currently maps 2,692 as `UNREVIEWED`, 1,154 as `PARTIAL`, 0 as `MISSING`, and 106 as `IMPLEMENTED_PARITY`.

## Latest source review: REMOVE_OBJECT_FROM_HAND (2026-11-02)

DOS `SKW_REMOVE_OBJECT_FROM_HAND`, SPX v4 `REMOVE_OBJECT_FROM_HAND` and SPX v5 `DM2_REMOVE_OBJECT_FROM_HAND` are compared with both Firestaff hand-removal helpers. DOS and v5 clear held-item state, run the 443c hand display update and process the item bonus using different source hero owners (DOS mouse hero, v5 event hero), followed by the moverec update. V4 uses the leader hand/champion owner, a different cursor refresh sequence, and optional extended put-down sound. Firestaff has corresponding helper fragments, but neither is production-bound to the full source route; state ownership, sequencing and edition-specific side effects remain open. All three definitions remain `PARTIAL`.

## Latest source review: TRY_PUSH_OBJECT_TO (2026-11-02)

DOS `SKW_TRY_PUSH_OBJECT_TO`, SPX v4 `TRY_PUSH_OBJECT_TO` and SPX v5 `DM2_TRY_PUSH_OBJECT_TO` use RNG-selected candidate orders, party-facing-relative versus absolute direction tables, and tile/occupancy/object-class gates. Firestaff's `dm2_v1_try_push_object_to` checks a fixed N/E/S/W order through a generic free-tile callback and moves the record immediately. It omits source randomization, party/object distinction, blocked/stairs/pit/teleporter and creature-AI checks, and has no production caller. All three definitions remain `PARTIAL`.

## Latest source review: SPX v4 wall interactions (2026-11-02)

SPX v4 `MOVE_RECORD_AT_WALL` is compared with Firestaff's wall interaction helpers. The source handles ordered wall-side alcove records, item placement/removal, spring/fountain use, actuator behavior, optional custom scripting, and DM1-mode top-actuator/multi-actuator compatibility. Firestaff only has narrow callback-based alcove/lever/keyhole fragments and a separate partial wall event helper, neither production-bound to this v4 source function. The source function remains `PARTIAL`.

SPX v4 `CLEAR_TRY_PUSH_PULL_OBJECT` clears the transient push/pull flag and redraws the arrow panel only when needed; the source calls it on UI event 0xE1 and during a scene transition. Firestaff has arrow-panel drawing helpers but no matching state clear or source event binding. This definition remains `PARTIAL`.

## Latest source review: wall-ornament predicates (2026-11-02)

Nine DOS/SPX v4/SPX v5 definitions for alcove and spring classification are compared with the Firestaff SKProject receipts. The source generally returns raw 16-bit GDAT values; Firestaff normalizes nonzero values to booleans. Record-level source variants also resolve cls2 from the record and add edition-specific gates: SPX v4 restricts RealDBType and distinguishes alcove enum 1 from shop-glass/sleep-device values, while DOS/v5 compare the record cls2 against the corresponding side-specific wall ornament. Firestaff's receipts take pre-resolved values and do not bind those record and wall-chain queries. All nine remain `PARTIAL`.

## Latest source review: wall projectile and ornament rectangle (2026-11-02)

SPX v4 `QUERY_RECTNO_FOR_WALL_ORNATE` is compared with Firestaff's wall-ornament rectangle helper and runtime surface mapping. The front formula and side-base table match on valid source inputs; Firestaff adds bounds rejection, and exact v4 RCJ edge behavior plus all supported platform routes remain open. SPX v4/v5 `ATTACK_WALL` variants are also compared with the Firestaff decision receipt. Both source routines scan side-matched wall records, exclude cloud projectiles, perform RNG-gated alcove relocation, invoke flying-item actuators, and mutate missile records; v4 uses RAND02 while v5 uses RANDDIR. Firestaff only computes a receipt from pre-resolved records and has no production caller. All three definitions remain `PARTIAL`.

## Latest source review: DRAW_WALL_ORNATE (2026-11-02)

SPX v4 `DRAW_WALL_ORNATE` is compared with Firestaff's source-backed runtime wall-ornament plan and viewport renderer. Image selection, rect placement, local palette, shop-glass graphics and overlays have corresponding paths. The source additionally renders cryocell champion portraits, front/side text panels and text records, clickable ornament/alcove targets, window/outside layers, and DM1-mode visibility/depth behavior; it also has extended animation-loop sound and GFXFix side-D0 selection. Those outputs and interaction hooks are not fully represented in the Firestaff path. The source definition remains `PARTIAL`.


SPX v4 `ADJUST_HAND_COOLDOWN` remains a helper-only variant: Firestaff's M11 runtime uses the DOS/v5 cooldown owner and M11 profiles select retail platforms rather than an SPX-v4 runtime. The separate v4 arithmetic helper exists, but no authenticated runtime-version binding chooses it; do not infer SPX v4 from a DOS or Amiga profile.


## Latest source review: DM2_STEP_DOOR SPX v5 variant (2026-11-02)

Compared SKWINSPX `DM2_STEP_DOOR` (`src/v5/sktimprc.cpp:128-421`) with Firestaff's live `dm2_runtime_door_step_timer` owner. The source handles the moving-door timer, current direction/gate bits, endpoint stopping, party and creature collision paths, damage, feedback, and continuation timer. Firestaff has a live bounded door-step owner for the state transitions, collision admission, damage, and timer continuation. The w24 bit-12 damage halving with minimum one matches DOS and Firestaff, so it is not a v5 behavior gap. Exact v5 sound/resource and door-graphics selection, non-current-map G1 mapping, and independent runtime evidence for all supported platforms remain open; this source variant stays `PARTIAL`.


## Latest source review: CALL_ENCHANTMENT_SELF SPX v4 (2026-11-02)

Compared SKWINSPX `CALL_ENCHANTMENT_SELF` (`src/v4/skchamp.cpp:1041-1060`) and its spell/game callers with Firestaff's `dm2_v1_hero_cast_enchantment_spx_v4` and `dm2_v1_proceed_enchantment_self`. The enchantment mask, aura type, power scaling and duration path correspond. With MP required, the source rejects zero, halves power and sets MP to zero below four, and assigns MP exactly four at four or more. Firestaff's bounded dispatcher now provides those rules through a v4-specific helper and carries the explicit variant selector, while its runtime still leaves hero/enchantment callbacks unbound, so that command fails closed before reaching the helper. M11 still routes DOS/v5; the v4 production edition selector and spell/game callers remain open. This source definition remains `PARTIAL` for production callers and supported-platform integration.


With active-source review overrides applied, the inventory currently maps 2,830 as `UNREVIEWED`, 1,020 as `PARTIAL`, 0 as `MISSING`, and 75 as `IMPLEMENTED_PARITY`.


Historical generated DM2 backlog after recording the separate DOS, SPX v4 and SPX v5 message-text definitions: 3,952 open rows (2,854 unreviewed, 1,096 partial source or older-ledger rows, 0 missing, 2 partial source owners). This snapshot predates subsequent source reviews.


### DM2 map-local CAII fill review (2026-11-02)

Compared DOS `SKW_FILL_CAII_CUR_MAP` (`dm2bye.cpp:884-929`), SPX v4 `FILL_CAII_CUR_MAP` (`skcore.cpp:2744-2772`) and SPX v5/SKULLWIN `DM2_FILL_CAII_CUR_MAP` (`SK1C9A.cpp:9896-9993`). All scan tiles in map order and stop at the first DB4 creature in each object chain. Dynamic creatures with CAII byte `0xff` receive a slot; static creatures instead update animation-frame state through the source frame helper. V4 additionally has a debug-no-creatures gate. The source calls current-map fill from map loading and invokes all-map orphan fill across save/load and map lifecycle paths. Firestaff has a bounded core callback model, but the legacy current-map wrapper is a stub, the orphan wrapper is a no-op, and the loadlevel callback has no production binder. Save/load materialization is separate and partial; it does not close static animation mutation or the complete all-map owner path. All reviewed source definitions remain `PARTIAL`.


### DM2 champion stat-panel refresh review (2026-11-02)

Compared DOS `SKW_REFRESH_PLAYER_STAT_DISP` (`dm2bye.cpp:940 onward`), SPX v4 `REFRESH_PLAYER_STAT_DISP` (`skguidrw.cpp:3070 onward`), both SPX v5 copies at `skguidr5.cpp` and `skguidrw.cpp:4360`, and the SKULLWIN/SKWIN forms. The source coordinates champion selection and dirty flags, option icons, portrait and name, health/damage, item/hand/inventory or food panels, weight/max-load text, and viewport restoration. Firestaff's matching callback helper currently draws only the active hero stat pane, health bar, and stat text. The two legacy rows previously excluded as architecture-specific describe in-game behavior and are now `PARTIAL`; the four DOS/SPX active definitions also remain `PARTIAL`. Complete UI state flow and supported-platform drawing routes remain open.


### DM2 recursive creature item-count review (2026-11-02)

Compared DOS SKW_14cd_102e (dm2bye.cpp:1323-1348), SPX v4 _14cd_102e (skcrture.cpp:5818-5835), SPX v5 DM2_14cd_102e (skai.cpp:1186-1282), and SKULLWIN. All recurse into creature possessions and optionally chests. SPX v4/v5 and SKULLWIN count direction-matched DB5..DB13 items accepted by CREATURE_CAN_HANDLE_IT; DOS applies its distinct SKW_1c9a_0006 class predicate. Firestaff has two bounded callback helpers for the SPX/SKULLWIN-style count, but no production XACT/AI caller supplies the source item/action state. DOS selection semantics, runtime caller integration, and supported platform routes remain incomplete; every source definition stays PARTIAL.


With active-source review overrides applied, the inventory currently maps 2,725 as `UNREVIEWED`, 1,096 as `PARTIAL`, 0 as `MISSING`, and 106 as `IMPLEMENTED_PARITY`.

### DM2 pending squad position recomputation (2026-11-02)

Compared DOS `SKW_CHAMPION_SQUAD_RECOMPUTE_POSITION` (`dm2byb.cpp:51-55`), SPX v4 `CHAMPION_SQUAD_RECOMPUTE_POSITION` (`skchamp.cpp:1975-1978`), SPX v5 `DM2_CHAMPION_SQUAD_RECOMPUTE_POSITION` (`skhero.cpp:4143-4147`), and SKULLWIN (`c_hero.cpp:4141-4145`). All return when the pending-position flag is zero; otherwise they call `CHANGE_PLAYER_POS` with the saved target ORed with `0x8000`. Firestaff's callback helper has the same gate and packed argument. The live runtime applies that pending formation move after hand activation and spelling-champion selection. All four function bodies are `IMPLEMENTED_PARITY`; separate caller routes remain subject to their input/platform audits.

### DM2 creature lifting weight check (2026-11-02)

Compared DOS `SKW_12b4_099e` (`dm2bya.cpp:7188-7230`), SPX v4 `CHAMPION_WEIGHT_CREATURE_12b4_099e` (`skchamp.cpp:2716-2754`), SPX v5 `DM2_move_12b4_099e` (`skmove.cpp:805-883`), and SKULLWIN (`c_move.cpp:805-883`). Firestaff's core receipt models the `0xfd` weight cap, living-hero strength calculation, event/leader bonus, random success check and stamina decrement decision. It now consumes `stamina_adjusted_strength` literally, including a valid zero returned by `STAMINA_ADJUSTED_ATTR`. It has no production move-record caller resolving authenticated creature weight, hero attributes and RNG or applying `ADJUST_STAMINA`; the caller must select the source edition's bonus recipient (SPX v4 uses `glbChampionLeader`). All four source rows remain `PARTIAL`.

### DM2 item subtype mutation across editions (2026-11-02)

Compared DOS `SKW_SET_ITEMTYPE` (`SKWINDOS/dm2bya.cpp:6736`), SPX v4 `SET_ITEMTYPE` (`SKWINSPX/src/v4/skitem.cpp:497`), SPX v5 `DM2_SET_ITEMTYPE` (`SKWINSPX/src/v5/skrecord.cpp:287`), and SKULLWIN `DM2_SET_ITEMTYPE` (`SKULLWIN/c_record.cpp:284`). Their DB4..DB10 record-byte mutations match Firestaff's generic callback helper and active record-pool mutator, including DB7 no-op and DB9 split subtype/charge reset. The four function bodies are `IMPLEMENTED_PARITY`; this does not establish every source caller or supported platform route. See the active-source ledger for per-edition entries.

### DM2 item importance flags across editions (2026-11-02)

Compared DOS `SKW_SET_ITEM_IMPORTANCE` (`SKWINDOS/dm2bya.cpp:6638`), SPX v4 `SET_ITEM_IMPORTANCE` (`SKWINSPX/src/v4/skgame.cpp:3172`), SPX v5 `DM2_SET_ITEM_IMPORTANCE` (`SKWINSPX/src/v5/skrecord.cpp:501`), and SKULLWIN (`SKULLWIN/c_record.cpp:498`). The sources use DB-specific bits: DB4 byte 15 bit 2, DB5/6/10 byte 2 bit 7, DB8 byte 3 bit 7, with DB7/9 as no-ops. Firestaff’s generic callback now applies those serialized masks. Production timer/hero-item callers still do not bind it, including the source timer tick-generator route that sets importance for actuator-created items when flags 0x18 are present. All four source definitions remain `PARTIAL`; see the active-source ledger.

### DM2 creature weight query (2026-11-02)

Compared DOS `SKW_GET_CREATURE_WEIGHT` (`SKWINDOS/dm2byb.cpp:181`), SPX v4 `GET_CREATURE_WEIGHT` (`SKWINSPX/src/v4/skcrture.cpp:1934`), SPX v5 `DM2_GET_CREATURE_WEIGHT` (`SKWINSPX/src/v5/skgdtqdb.cpp:984`), and SKULLWIN (`SKULLWIN/c_querydb.cpp:982`). Each resolves a creature AI spec and returns unsigned byte `0x1d` (DOS names the containing field at offset `0x1c`). Firestaff now has a source-driven helper that validates DB4, reads creature type byte@4, resolves a caller-owned AI-spec byte span and returns byte@0x1d. The edition-specific AI-spec data source and production movement/lifting caller are still unbound. All four definitions remain `PARTIAL`.

### DM2 record subtype query across editions (2026-11-02)

Compared DOS `SKW_QUERY_CLS2_FROM_RECORD` (`SKWINDOS/dm2bya.cpp:6677`), SPX v4 `QUERY_CLS2_FROM_RECORD` (`SKWINSPX/src/v4/skcore.cpp:9618`), SPX v5 `DM2_QUERY_CLS2_FROM_RECORD` (`SKWINSPX/src/v5/skrecord.cpp:206`), and SKULLWIN (`SKULLWIN/c_record.cpp:203`). The common helper covers special handles, text and actuator callbacks, per-DB subtype extraction, and DB14 missile-object recursion. V4 alone can return a DB7 scroll subtype when `bUseScrollIDType` is enabled; Firestaff’s helper currently returns zero for DB7 with no edition-mode input. DOS/v5/SKULLWIN bodies are `IMPLEMENTED_PARITY`; SPX v4 remains `PARTIAL`.

### DM2 record category query across editions (2026-11-02)

Compared DOS `SKW_QUERY_CLS1_FROM_RECORD` (`SKWINDOS/dm2byc.cpp:1136`), SPX v4 `QUERY_CLS1_FROM_RECORD` (`SKWINSPX/src/v4/skcore.cpp:9680`), SPX v5 `DM2_QUERY_CLS1_FROM_RECORD` (`SKWINSPX/src/v5/skrecord.cpp:457`), and SKULLWIN (`SKULLWIN/c_record.cpp:454`). Each follows DB14 missile next-links, returns `table1d3298` for the first non-DB14 record, and returns `0xff` at OBJECT_NULL. Firestaff’s bounded `_ex` helper matches the walk with source-endian pool access and is used by live runtime paths; the separate one-record callback helper is narrower. All four definitions are `IMPLEMENTED_PARITY` at function-body level.

### DM2 actuator itemspec subtype mapping (2026-11-02)

Compared DOS `SKW_GET_ITEMTYPE_OF_ITEMSPEC_ACTUATOR` (`SKWINDOS/dm2byc.cpp:1101`), SPX v4 `GET_ITEMTYPE_OF_ITEMSPEC_ACTUATOR` (`SKWINSPX/src/v4/skdungn.cpp:1564`), SPX v5 `DM2_GET_ITEMTYPE_OF_ITEMSPEC_ACTUATOR` (`SKWINSPX/src/v5/skrecord.cpp:406`), and SKULLWIN (`SKULLWIN/c_record.cpp:403`). All mask the low nine bits, subtract the same quadrant bases at `0x80`, `0x100`, `0x180`, `0x1b0`, and `0x1e0`, and map quadrant-3 values at/above `0x1fc` to zero. Firestaff’s helper matches and is used in item allocation/runtime routes. All four definitions are `IMPLEMENTED_PARITY` at function-body level.

With active-source review overrides applied, the inventory currently maps 2,692 as `UNREVIEWED`, 1,154 as `PARTIAL`, 0 as `MISSING`, and 106 as `IMPLEMENTED_PARITY`.
