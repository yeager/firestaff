#ifndef REDMCSB_MEMORY_TICK_ORCHESTRATOR_PC34_COMPAT_H
#define REDMCSB_MEMORY_TICK_ORCHESTRATOR_PC34_COMPAT_H

#include "dm1_pc34_c71_native_timeline.h"
#include "dm1_pc34_c72_native_timeline.h"
#include "dm1_pc34_c73_c74_native_timeline.h"

/* ReDMCSB F0433 C3 EVENT and C4 TIMELINE source receipts retained by a
 * successfully loaded world. This aggregate also serves generic M10 code. */
/* ReDMCSB GLOBAL_DATA stores EventMaximumCount.  Real PC34 saves can retain
 * more than the former host-only 256-event receipt, even with no live event
 * in the C4 heap.  Keep the authenticated C3/C4 source copy sized for the
 * supported F0435 maximum. */
#define GAMEWORLD_PC34_ORIGINAL_EVENT_RECEIPT_CAPACITY 512u
#define GAMEWORLD_PC34_ORIGINAL_C3_EVENT_BYTE_COUNT 10u
#define GAMEWORLD_PC34_ORIGINAL_C4_HEAP_ENTRY_BYTE_COUNT 2u
#define GAMEWORLD_PC34_ORIGINAL_C3_RECEIPT_BYTE_CAP \
    (GAMEWORLD_PC34_ORIGINAL_EVENT_RECEIPT_CAPACITY * \
     GAMEWORLD_PC34_ORIGINAL_C3_EVENT_BYTE_COUNT)
#define GAMEWORLD_PC34_ORIGINAL_C4_RECEIPT_BYTE_CAP \
    (GAMEWORLD_PC34_ORIGINAL_EVENT_RECEIPT_CAPACITY * \
     GAMEWORLD_PC34_ORIGINAL_C4_HEAP_ENTRY_BYTE_COUNT)

/*
 * Tick orchestrator & deterministic harness for ReDMCSB PC 3.4 —
 * Phase 20 of M10 (the integration milestone).
 *
 * Pure-function tick orchestrator:
 *     F0884(world, input) -> (world', TickResult)
 *
 * Conventions (inherited from Phases 10-19):
 *   - All symbols suffixed _pc34_compat / _Compat.
 *   - MEDIA016 / PC LSB-first int32 serialisation. Every struct
 *     round-trips bit-identical.
 *   - NO globals, NO UI, NO IO (except the headless driver's
 *     explicit file IO and the dungeon loader).
 *   - Single master RngState_Compat lives in the world; Borland LCG.
 *   - Function numbering claims F0880..F0899.
 *   - ADDITIVE ONLY: consumes Phase 1-19 interfaces; never edits them.
 *
 * ------ Documented deviations from PHASE20_PLAN.md (§2.1) ------
 *
 * (D1) GameWorld_Compat holds POINTERS to DungeonDatState_Compat and
 *      DungeonThings_Compat (owned by the world and freed on F0883),
 *      not inline copies. The plan's §2.1 lists the dungeon static
 *      layer inline (`DungeonDatState_Compat dungeon;`) but those types
 *      already own heap pointers (maps, tiles, rawThingData, textData),
 *      so inline composition would break value semantics. We carry a
 *      uint32_t dungeonFingerprint instead for hashing — the dungeon
 *      itself is immutable in v1, so a fingerprint is equivalent to
 *      hashing the raw bytes.
 *
 * (D2) The plan's §2.1 also lists separate inline arrays for
 *      `ProjectileInstance projectiles[PROJECTILE_LIST_CAPACITY]` etc.
 *      Phase 17 already wraps these in `ProjectileList_Compat` /
 *      `ExplosionList_Compat`; we reuse the wrappers so we inherit the
 *      existing serialisers (F0829).
 *
 * (D3) Phase 9's monster groups live inside DungeonThings_Compat.groups
 *      — Phase 20 does not redeclare a MonsterGroupList_Compat; it
 *      mutates the existing slice in place (cells/health) when a group
 *      dies or moves. The dungeon fingerprint is recomputed lazily.
 *
 * (D4) Phase 18's LifecycleState_Compat is carried instead of the plan's
 *      inline food/water scalars; Phase 18 already owns the int16 range
 *      semantics. Phase 10 ChampionState_Compat lives inside PartyState_Compat
 *      (plan §2.1's `champions[CHAMPION_MAX_PARTY]` is the same data).
 *
 * (D5) Phase 19 "active lights / fluxcages / generators instance lists"
 *      don't exist as separate structs — the Phase 19 header explicitly
 *      documents tracking via timeline chains + Phase 17 explosion slots
 *      + sensor toggling. Phase 20 follows that convention (consistent
 *      with the pre-work note at the top of this task).
 *
 * These deviations preserve determinism and round-trip integrity.
 *
 * ReDMCSB GAMELOOP.C:67-78 (F0003_MAIN_ProcessNewPartyMap): the full
 * behaviour of F0003 is not reproduced in v1 (see §1 "Out of
 * scope"); the bounded DM1 F0194/F0195 active-group handoff is
 * reproduced around the partyMapIndex update.  Map-transition
 * re-dispatch is bounded to 4 iterations per tick via
 * ORCH_MAX_MAP_TRANSITIONS_PER_TICK (see below).  See
 * GAMELOOP.C:67-78 for the original F0003 dispatch loop.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_csb_f0165_dungeon_discarded_thing_pc34_compat.h"
#include "memory_champion_state_pc34_compat.h"
#include "memory_movement_pc34_compat.h"
#include "memory_sensor_execution_pc34_compat.h"
#include "memory_timeline_pc34_compat.h"

/* Defined by the creature behaviour interface.  The orchestrator exports a
 * source-table lookup without making this broad integration header depend on
 * that implementation header. */
struct DM1CreatureInfo_Compat;
#include "memory_combat_pc34_compat.h"
#include "memory_magic_pc34_compat.h"
#include "memory_savegame_pc34_compat.h"
#include "memory_creature_ai_pc34_compat.h"
#include "dm1_v1_iigs_metadata.h"
#include "memory_projectile_pc34_compat.h"
#include "memory_champion_lifecycle_pc34_compat.h"
#include "memory_runtime_dynamics_pc34_compat.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "dm1_v1_combat_pc34_compat.h"
#include "dm1_v1_champion_needs_pc34_compat.h"

struct DM1ActiveGroup_Compat;
struct DM1GroupBehaviorContext_Compat;
struct DM1GroupMovementFacts_Compat;
struct DM1GroupSmellDirectionPlan_Compat;

/* ================================================================
 *  Commands (TickInput.command)
 * ================================================================ */

#define CMD_NONE              0x00
#define CMD_MOVE_NORTH        0x01
#define CMD_MOVE_EAST         0x02
#define CMD_MOVE_SOUTH        0x03
#define CMD_MOVE_WEST         0x04
#define CMD_TURN_LEFT         0x05
#define CMD_TURN_RIGHT        0x06
#define CMD_ATTACK            0x10
#define CMD_CAST_SPELL        0x11
#define CMD_USE_ITEM          0x12
#define CMD_EAT               0x13
#define CMD_DRINK             0x14
#define CMD_REST_TOGGLE       0x20
#define CMD_THROW_ITEM        0x21

/* CMD_ATTACK reserved2 encoding.
 * If bit 31 is set, low byte carries the ReDMCSB action index
 * C000_ACTION_N..C043_ACTION_FUSE.  Bit 30 is an explicit legacy-test
 * marker for the old weapon-class snapshot fallback; live melee callers
 * should pass group/creature target data instead. */
#define CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID 0x80000000u
#define CMD_ATTACK_RESERVED2_LEGACY_MARKER_VALID 0x40000000u
#define CMD_ATTACK_RESERVED2_TARGET_DIRECTION_VALID 0x20000000u
#define CMD_ATTACK_RESERVED2_TARGET_DIRECTION_SHIFT 8u
#define CMD_ATTACK_RESERVED2_TARGET_DIRECTION_MASK  0x00000300u
#define CMD_ATTACK_RESERVED2_ACTION_INDEX_MASK  0x000000FFu
#define CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34    DM1_ACTION_MELEE
#define CMD_ATTACK_TARGET_AUTO_GROUP_PC34       0xFFu
#define CMD_ATTACK_CREATURE_AUTO_PC34           0xFFu

/* CMD_CAST_SPELL reserved2 encoding. */
#define CMD_CAST_SPELL_RESERVED2_HAS_EMPTY_FLASK        0x00000001u
#define CMD_CAST_SPELL_RESERVED2_HAS_SPELL_XP           0x00000002u
#define CMD_CAST_SPELL_RESERVED2_HAS_MAGIC_MAP          0x00000004u
#define CMD_CAST_SPELL_RESERVED2_EMPTY_FLASK_SLOT_SHIFT 8u
#define CMD_CAST_SPELL_RESERVED2_EMPTY_FLASK_SLOT_MASK  0x0000FF00u
#define CMD_CAST_SPELL_RESERVED2_SPELL_XP_SHIFT         16u
#define CMD_CAST_SPELL_RESERVED2_SPELL_XP_MASK          0xFFFF0000u

/* ================================================================
 *  Emission kinds (TickEmission.kind)
 * ================================================================ */

#define EMIT_DAMAGE_DEALT     0x01
#define EMIT_SOUND_REQUEST    0x02
#define EMIT_XP_AWARD         0x03
#define EMIT_KILL_NOTIFY      0x04
#define EMIT_DOOR_STATE       0x05
#define EMIT_PARTY_MOVED      0x06
#define EMIT_CHAMPION_DOWN    0x07
#define EMIT_GAME_WON         0x08
#define EMIT_PARTY_DEAD       0x09
#define EMIT_SPELL_EFFECT     0x0A
#define EMIT_PARTY_FELL       0x0B
#define EMIT_PARTY_TELEPORTED 0x0C
#define EMIT_SENSOR_EFFECT    0x0D  /* pass-37: party enter/leave sensor effects */
#define EMIT_ACTION_DISABLED  0x0E  /* payload: champion, ticks, action index, slot */
#define EMIT_CREATURE_ATTACK  0x0F  /* payload: group, creature, damage/projectile slot, ranged */
#define EMIT_CHAMPION_DAMAGED 0x10  /* payload: champion, party cell, damage, wound mask */
#define EMIT_CHAMPION_DAMAGE_HIDDEN 0x11
#define EMIT_TEXT_MESSAGE     0x12
#define EMIT_ACTION_ENABLED   0x13
#define DM1_MOVE_EMISSION_SOUND_OWNED 0x01u
#define EMIT_CREATURE_MOVED   0x14  /* payload: groupIndex, creatureType, newMapX, newMapY */
#define EMIT_LEVEL_UP         0x15  /* champion, base skill, previous level, new level */
#define EMIT_SOUND_REQUEST_IMMEDIATE 0x16 /* F0064 C00: sound, sourceX, sourceY, sourceMap */
#define EMIT_DM1_PC34_C74_STATUS_REDRAW 0x1C /* signed party shield, source tick */
#define EMIT_DM1_PC34_C72_STATUS_REDRAW 0x1B /* hero, champion/party shield, source tick */
#define EMIT_DM1_PC34_C71_REDRAW 0x1A /* old/new byte count, source tick */
#define EMIT_DM1_PC34_C70_PALETTE_REFRESH 0x19 /* payload: current party map */
#define EMIT_DM1_PC34_C13_REVIVED 0x18 /* payload: source champion index */
#define EMIT_CHAMPION_DAMAGED_SILENT 0x17 /* NORMAL poison: HUD damage, no invented C09 sound */

/* EMIT_SPELL_EFFECT payload[3] keeps the F0412 power ordinal in the
 * low byte, ReDMCSB G0487 Spell.SkillIndex in the next byte, and the
 * source F0412 spell XP amount in the high 16 bits. */
#define EMIT_SPELL_EFFECT_POWER_MASK        0x000000FF
#define EMIT_SPELL_EFFECT_SKILL_SHIFT       8
#define EMIT_SPELL_EFFECT_XP_SHIFT          16
#define EMIT_SPELL_EFFECT_PACK_POWER_SKILL_XP(powerOrdinal, skillIndex, experience) \
    ((((int32_t)(experience) & 0xFFFF) << EMIT_SPELL_EFFECT_XP_SHIFT) | \
    ((((int32_t)(skillIndex) & 0xFF) << EMIT_SPELL_EFFECT_SKILL_SHIFT) | \
     ((int32_t)(powerOrdinal) & EMIT_SPELL_EFFECT_POWER_MASK)))
#define EMIT_SPELL_EFFECT_UNPACK_POWER(payload3) \
    ((int32_t)(payload3) & EMIT_SPELL_EFFECT_POWER_MASK)
#define EMIT_SPELL_EFFECT_UNPACK_SKILL(payload3) \
    (((int32_t)(payload3) >> EMIT_SPELL_EFFECT_SKILL_SHIFT) & 0xFF)
#define EMIT_SPELL_EFFECT_UNPACK_XP(payload3) \
    (((int32_t)(payload3) >> EMIT_SPELL_EFFECT_XP_SHIFT) & 0xFFFF)

/* ================================================================
 *  Capacities
 * ================================================================ */

#define TICK_EMISSION_CAPACITY          64
#define GAMEWORLD_CREATURE_AI_CAPACITY  128
/* ReDMCSB PC3.4 GROUP.C F0196 initializes exactly 110 ACTIVE_GROUP slots.
 * The Atari branch uses 60; do not impose that lower platform limit on PC3.4
 * current-map C04 activation. */
/* Real PC 3.4 GLOBAL_DATA.MaximumActiveGroupCount can be 110. */
#define DM1_PC34_ACTIVE_GROUP_CAPACITY  110
#define TICK_INPUT_SERIALIZED_SIZE      16
#define TICK_EMISSION_SERIALIZED_SIZE   20
#define TICK_STREAM_RECORD_SERIALIZED_SIZE 24
#define GAME_CONFIG_SERIALIZED_SIZE     64

/* Orchestrator return codes (F0884). */
#define ORCH_OK                  1
#define ORCH_FAIL                0
#define ORCH_PARTY_DEAD         (-1)
#define ORCH_GAME_WON           (-2)

/* Map-transition safety bound (see ReDMCSB GAMELOOP.C:67-78
 * source-locked citation above). */
#define ORCH_MAX_MAP_TRANSITIONS_PER_TICK 4

/* ================================================================
 *  Data structures
 * ================================================================ */

struct TickInput_Compat {
    uint32_t tick;
    uint8_t  command;
    uint8_t  commandArg1;
    uint8_t  commandArg2;
    uint8_t  reserved;
    uint32_t forcedRngAdvance;
    uint32_t reserved2;
};

struct TickEmission_Compat {
    uint8_t  kind;
    uint8_t  reserved;
    uint16_t payloadSize;
    int32_t  payload[4];
};

/* Ephemeral F0407 command outcome, independent of bounded presentation
 * emissions and of whether F0232 could destroy/queue the native door.
 * TickResult only: never part of World, save data or world hashes. */
typedef struct DM1ClosedDoorMeleeReceipt_Compat {
    int valid, championIndex, actionIndex, doorThingIndex, disabledTicks;
} DM1ClosedDoorMeleeReceipt_Compat;

struct TickResult_Compat {
    uint32_t preTick;
    uint32_t postTick;
    uint32_t worldHashPost;
    int      emissionCount;
    struct TickEmission_Compat emissions[TICK_EMISSION_CAPACITY];
    DM1ClosedDoorMeleeReceipt_Compat closedDoorMelee;
    int      meleeCantReach; /* MENU.C F0402:1041, G0513 = CM1_DAMAGE_CANT_REACH */
};

/* Transient, sequenced receipts published at DM1 runtime mutation boundaries.
 * These describe the ReDMCSB-derived simulation state transitions; they are
 * separate from TickResult emissions and are never serialized as game data. */
#define DM1_RUNTIME_EVENT_RECEIPT_CAPACITY 128
typedef enum DM1RuntimeEventReceiptKind_Compat {
    DM1_RUNTIME_EVENT_PLAYER_ATTACK = 1,
    DM1_RUNTIME_EVENT_CREATURE_MOVED = 2,
    DM1_RUNTIME_EVENT_CREATURE_ATTACK = 3,
    DM1_RUNTIME_EVENT_CHAMPION_DAMAGED = 4,
    DM1_RUNTIME_EVENT_CREATURE_PROJECTILE_LAUNCHED = 5
} DM1RuntimeEventReceiptKind_Compat;

typedef struct DM1RuntimeEventReceipt_Compat {
    uint64_t sequence;
    uint32_t gameTick;
    int32_t kind;
    int32_t mapIndex;
    int32_t groupIndex;
    int32_t creatureIndex;
    int32_t creatureType;
    int32_t championIndex;
    int32_t outcome;
    int32_t attackPower;
    int32_t damage;
    int32_t hpBefore;
    int32_t hpAfter;
    int32_t fromX;
    int32_t fromY;
    int32_t toX;
    int32_t toY;
} DM1RuntimeEventReceipt_Compat;

struct DungeonViewLight_Compat {
    int totalLightAmount;
    int paletteIndex; /* 0 = brightest, 5 = darkest */
    int torchLightPower[8];
    int litTorchCount;
    int refreshPaletteRequested;
    int forcedBrightMap;
};

struct TickStreamRecord_Compat {
    struct TickInput_Compat input;
    uint32_t worldHashPost;
    uint16_t emissionCount;
    uint16_t reserved;
};

struct GameConfig_Compat {
    char     dungeonPath[48];
    uint32_t startingSeed;
    uint32_t flags;
    uint32_t reserved[2];
};

/*
 * GameWorld_Compat — THE aggregate. See header comment above for
 * documented deviations from PHASE20_PLAN.md §2.1.
 */
enum DM1G0380RuntimePhase {
    DM1_G0380_PHASE_UNBOUND = 0,
    DM1_G0380_PHASE_BOOT_ZERO = 1,
    DM1_G0380_PHASE_PARTY_1997 = 2
};
/* TIMELINE.C F0239 frees the physical EVENT before F0261 dispatches its
 * copied value. C14.EventIndex stays unchanged until F0219 requeues it.
 * This by-value receipt authenticates that one temporarily unqueued owner;
 * it must never be reconstructed from a vacant slot or an FFFF index.
 * Queued F0218 impacts use the same checkpoint layout in a separate array;
 * their source EVENT must remain present until the explicit F0214 delete. */
enum DM1CurrentProjectileEventPhasePc34_Compat {
    DM1_CURRENT_PROJECTILE_EVENT_NONE = 0,
    DM1_CURRENT_PROJECTILE_EVENT_POPPED = 1,
    DM1_CURRENT_PROJECTILE_EVENT_RETIRING = 2,
    DM1_CURRENT_PROJECTILE_EVENT_CONSUMED = 3
};
enum DM1QueuedProjectileImpactPhasePc34_Compat {
    DM1_QUEUED_PROJECTILE_IMPACT_NONE = DM1_CURRENT_PROJECTILE_EVENT_NONE,
    DM1_QUEUED_PROJECTILE_IMPACT_LINKED = DM1_CURRENT_PROJECTILE_EVENT_POPPED,
    DM1_QUEUED_PROJECTILE_IMPACT_RETIRING = DM1_CURRENT_PROJECTILE_EVENT_RETIRING,
    DM1_QUEUED_PROJECTILE_IMPACT_FREED = DM1_CURRENT_PROJECTILE_EVENT_CONSUMED,
    /* DUNGEON.C F0165:2021-2028 deletes the actual queued EVENT FIRST.
     * These phases have explicit F0734 authority; none means POPPED. */
    DM1_QUEUED_PROJECTILE_RECLAIM_LINKED = 4,
    DM1_QUEUED_PROJECTILE_RECLAIM_UNLINKED = 5,
    DM1_QUEUED_PROJECTILE_RECLAIM_FREED = 6
};
struct DM1ProjectileEventReceiptPc34_Compat {
    int32_t phase;
    int32_t physicalSlot;
    int32_t projectileIndex;
    struct DM1_Event_V1 sourceEvent;
    struct TimelineEvent_Compat eventPayload;
    struct DungeonProjectile_Compat acceptedOwner;
    struct ProjectileInstance_Compat acceptedLive;
    unsigned char acceptedRaw[8];
};
/* Observed F0249 BUG0_23 transport authority, valid only while its exact
 * queued C24 still exists. C24 EVENT/live remain frozen at the old square.
 * This is native runtime provenance, not an original/legacy save field. */
struct DM1MovedFluxcageTransportPc34_Compat {
    int32_t active;
    int32_t physicalSlot;
    struct DM1_Event_V1 sourceEvent;
    struct TimelineEvent_Compat eventPayload;
    struct ExplosionInstance_Compat frozenLive;
    unsigned short floorThing;
    int32_t floorMapIndex, floorMapX, floorMapY;
    uint32_t transportCount, firstTransportTick, lastTransportTick;
};
/* F0320/F0254 native C12 owner. Zero means no pending damage graphic.
 * Own Map_Time/Type/Priority and physical identity, never opaque B/C;
 * rescheduling preserves those bytes from the current physical EVENT. */
struct DM1ChampionDamageEventOwnerPc34_Compat {
    int32_t active;
    int32_t physicalSlot;
    struct DM1_Event_V1 sourceEvent;
    struct TimelineEvent_Compat eventPayload;
};
/* owner.active: 1=actual GameWon C24 pop/live C15 remains;
 * 2=authenticated F0446 pre-free/old EVENT remains. For kind2 consumedTick
 * is the actual retirement tick. Record index is NOT a runtime identity. */
struct DM1ConsumedFluxcageEventPc34_Compat {
    struct DM1MovedFluxcageTransportPc34_Compat owner;
    uint32_t consumedTick;
};
enum DM1_NativeEdition_Compat {
    DM1_NATIVE_EDITION_PC34 = 0,
    DM1_NATIVE_EDITION_ATARI_ST = 1,
    DM1_NATIVE_EDITION_AMIGA2 = 2,
    DM1_NATIVE_EDITION_AMIGA36 = 3
};

struct GameWorld_Compat {
    /* ---- Orchestrator scalars (mirror GAMELOOP.C globals) ---- */
    /* Public boundary: GameTime of the OPEN F0380 input phase. */
    uint32_t gameTick;
    struct DM1ProjectileEventReceiptPc34_Compat pc34CurrentProjectileEvent;
    /* Still-queued F0218 owners retain their EVENT until F0214. This bound
     * is the admitted runtime projection, not a claim about all editions. */
    struct DM1ProjectileEventReceiptPc34_Compat pc34QueuedProjectileImpacts[PROJECTILE_LIST_CAPACITY];
    int32_t pc34NativeTimelineFault; /* terminal native handler failure; no legacy fallback */
    struct DM1ChampionDamageEventOwnerPc34_Compat pc34ChampionDamageEvents[CHAMPION_MAX_PARTY];
    int32_t pc34NativeDispatchActive; /* synchronous F0261 scope, never a save field */
    struct DM1MovedFluxcageTransportPc34_Compat pc34MovedFluxcages[EXPLOSION_LIST_CAPACITY];
    struct DM1ConsumedFluxcageEventPc34_Compat pc34ConsumedFluxcages[EXPLOSION_LIST_CAPACITY];
    DM1_PC34_C71VisibilityReceipt pc34C71Visibility;
    /* Real F0166(C04) allocation, transient until source initialization/link. */
    struct { int active; unsigned short thing; uint32_t reservedTick; } pc34C04Allocation;
    int32_t  partyDead;
    int32_t  gameWon;
    int32_t  partyMapIndex;
    int32_t  newPartyMapIndex;
    int32_t  partyIsResting;
    int32_t  freezeLifeTicks;
    int32_t  disabledMovementTicks;
    int32_t  projectileDisabledMovementTicks;
    int32_t  lastProjectileDisabledMovementDirection;
    /* Legacy single-result handoff retained for producers that have not
     * migrated to the F0321 per-champion staging buffer below. */
    int32_t  pendingCombatTargetReceipt;

    /* ---- Dungeon static layer (pointer, see D1) ---- */
    struct DungeonDatState_Compat* dungeon;
    struct DungeonThings_Compat*   things;
    uint32_t dungeonFingerprint;   /* CRC32 of DUNGEON.DAT contents */
    int32_t  ownsDungeon;          /* 1 iff F0883 must free dungeon/things */

    /* ---- Sub-phase live state ---- */
    struct PartyState_Compat           party;              /* Phase 10 */
    struct SensorEffectList_Compat     pendingSensorEffects; /* Phase 11 */
    struct TimelineQueue_Compat        timeline;           /* Phase 12 */
    struct RngState_Compat             masterRng;          /* Phase 13 */
    /* Source executable configuration; omitted from native wire/hash.
     * Rebound by authenticated M11 startup/resume, not a save-file field. */
    int dm1RebirthBonesPolicy;
    uint8_t levelUpAntimagicModulus; /* Edition configuration: 0/4 PC34, 3 F20. */
    enum DM1SkillAccumulatorPolicy skillAccumulatorPolicy; /* Source edition, not save data. */
    /* CHAMPION.C F0304 / PANEL.C F0351/F0353: transient G2016 skill rows. */
    uint8_t skillRecentlyUpgraded[CHAMPION_MAX_PARTY][CHAMPION_SKILL_COUNT];
    uint8_t skillUpgradeFlagEnabled;
    /* Native program-owned GS G0243 rows, copied before active groups enter
     * the world. Default PC/CSB worlds keep the explicit bound flag zero. */
    int iigsCreatureProfileBound;
    DM1_V1_IigsCreatureInfo iigsCreatureInfo[27];
    struct CreatureBehaviorProfile_Compat iigsCreatureProfiles[27];
    /* CREATURE_INFO Ranges and Properties of Theron's Quest and of the older
     * DM1 editions (DM1_BindMeleeEdition_Compat): edition configuration and
     * not save data.  0 keeps the PC 3.4 value. */
    uint16_t editionCreatureRanges[27];
    uint16_t editionCreatureProperties[27];
    /* Theron's Quest: what its memory holds from address 0x4000 to 0xFFFF, for
     * a look past the last map.  Borrowed from the campaign, or NULL. */
    const uint8_t* theronSquareMemory;
    /* Likewise the cells of 256 active groups, past the 60 there are. */
    const uint8_t* theronActiveCells;
    /* Theron's Quest builds every event in one place ($2935) and forgets to
     * set the low C byte of a group's reaction, which then keeps the byte of
     * the event that was handled last (0x45A5-0x45E2 save and restore it). */
    uint8_t theronLeftoverTicks;
    /* Set as a group gets a reaction. It puts 0 in the one place ($27CC) that
     * holds the ticks of the group's event under way (0x84D3, 0x8ADC). */
    uint8_t theronReactionMade;
    struct CombatResult_Compat         pendingCombat;      /* Phase 13 */
    /* ReDMCSB CHAMPION.C F0321 adds each hit to G0409/G0410 by champion;
     * F0320 drains all four entries at the game-loop boundary.  Keep the
     * same shape so multiple F0230 hits in one tick cannot overwrite. */
    struct CombatResult_Compat         pendingChampionCombat[CHAMPION_MAX_PARTY];
    int32_t                            pendingChampionCombatTargetReceipt[CHAMPION_MAX_PARTY];
    struct MagicState_Compat           magic;              /* Phase 14 */
    struct SaveGameHeader_Compat       saveHeader;         /* Phase 15 */
    struct DungeonMutationList_Compat  dungeonMutations;   /* Phase 15 */
    struct CreatureAIState_Compat      creatureAI[GAMEWORLD_CREATURE_AI_CAPACITY];
    int32_t                            creatureAICount;    /* Phase 16 */
    struct ProjectileList_Compat       projectiles;        /* Phase 17 */
    struct ExplosionList_Compat        explosions;         /* Phase 17 */
    /* Transient F0219 handoff: M10 records the C48/C49 slots it actually
     * dispatched so M11 presentation cannot advance the same projectile
     * again in the post-dispatch frame.  This is runtime ownership state,
     * not original save data. */
    uint64_t                            pc34M10ProjectileDispatchMask;
    uint32_t                            pc34M10ProjectileDispatchTick;
    struct LifecycleState_Compat       lifecycle;          /* Phase 18 */
    /* Transient ACTIVE_GROUP history; never changes the serialized AI row.
     * GROUP.C F0183:436-438 initializes it; F0209:2179-2181 updates it. */
    struct DM1GroupMoveHistory_Compat {
        int valid;
        int groupThingIndex;
        uint8_t priorMapX;
        uint8_t priorMapY;
        uint8_t lastMoveTime;
    } pc34ActiveGroupHistory[GAMEWORLD_CREATURE_AI_CAPACITY];
    uint8_t                             pc34ActiveGroupDirections[GAMEWORLD_CREATURE_AI_CAPACITY];
    uint8_t                             pc34ActiveGroupHomeMapX[GAMEWORLD_CREATURE_AI_CAPACITY];
    uint8_t                             pc34ActiveGroupHomeMapY[GAMEWORLD_CREATURE_AI_CAPACITY];
    /* GROUP.C keeps ACTIVE_GROUP storage stable while this host mirror
     * compacts creatureAI rows.  These transient IDs preserve the original
     * pointer identity for F0205's G0395/G0396 pair-turn suppression. */
    int16_t                             pc34ActiveGroupSourceSlot[GAMEWORLD_CREATURE_AI_CAPACITY];
    uint8_t                             pc34ActiveGroupSourceSlotValid[GAMEWORLD_CREATURE_AI_CAPACITY];
    int32_t                             pc34F0205LastHalfPairOwnerValid;
    int32_t                             pc34F0205LastHalfPairOwnerSlot;
    uint32_t                            pc34F0205LastHalfPairOwnerTick;
    int32_t                             pc34ActiveGroupSourceCount;
    /* G0407 Party.Scents/ScentStrengths is runtime source state, not an
     * inferred save tail.  F0201 may consume it only while this receipt's
     * canonical FNV still matches the published source snapshot. */
    DM1_V1_NeedsScentListPc34Compat     pc34PartyScentReceipt;
    uint32_t                            pc34PartyScentReceiptFingerprint;
    int32_t                             pc34PartyScentReceiptValid;
    /* Published only after the F0435 candidate world has fully validated. */
    int32_t                             pc34OriginalC3C4ReceiptValid;
    uint32_t                            pc34OriginalC3RawEventByteCount;
    uint32_t                            pc34OriginalC4RawHeapByteCount;
    uint32_t                            pc34OriginalC3RawEventFingerprint;
    uint32_t                            pc34OriginalC4RawHeapFingerprint;
    uint32_t                            pc34OriginalC3C4RuntimeEventCount;
    uint32_t                            pc34OriginalTimelineFingerprint;
    int32_t                             pc34OriginalFirstUnusedEventIndex;
    uint8_t                             pc34OriginalC3RawEventBytes[GAMEWORLD_PC34_ORIGINAL_C3_RECEIPT_BYTE_CAP];
    uint8_t                             pc34OriginalC4RawHeapBytes[GAMEWORLD_PC34_ORIGINAL_C4_RECEIPT_BYTE_CAP];
    int32_t                            candidateAttackInvulnerableEnabled;
    int32_t                            candidateAttackInvulnerableGroupIndex;
    int32_t                            candidateAttackInvulnerableCreatureIndex;
    /* Selected only from a verified Megamax-built Atari DM1 package at
     * runtime handoff.  It is presentation-independent, transient source
     * identity rather than a player-configurable Modern-mode option. */
    int32_t                            pc34PreserveMegamaxF0307Bug;
    /* ReDMCSB CHAMPION.C F0306 BUGX_XX is determined by the original
     * executable/compiler, not by dungeon data or a player preference. */
    int32_t                            pc34F0306FirstOperandFirst;
    /* Native event list of an edition with copy protection: F0256's C53 takes
     * slot 0 at New Game and C22 a slot on most level changes. Slot numbers
     * decide which of two equal events comes first (F0234). */
    int32_t                            dm1NativeEdition; /* enum DM1_NativeEdition_Compat */
    uint32_t                           dm1LastC22Tick;   /* G0418 */
    /* DM1MeleeEdition: which build of F0230, F0231, F0308 and F0311 runs. */
    int32_t                            dm1MeleeEdition;
    /* 0x80000000 on Atari ST: its compiler compares game times as signed
     * numbers (PROGRAM 0x24452, 0x244d0, 0x25fe8), so the last creature
     * attack at -200 lies in the past there. 0 where they are unsigned.
     * Theron's Quest (0x527E) counts the ticks since the attack instead, up to
     * 255, which the signed comparison gives as well. */
    uint32_t                           dm1AttackClockBias;

    /* Debug/diagnostic receipt stream. It is transient and deliberately
     * excluded from source save serialization and deterministic world hash. */
    uint64_t                            dm1RuntimeEventSequence;
    uint64_t                            dm1RuntimeEventDropped;
    uint32_t                            dm1RuntimeEventCount;
    DM1RuntimeEventReceipt_Compat      dm1RuntimeEvents[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];

    /* Transient DUNGEON.C F0165 round-robin reclaim map; not save data. */
    DM1_CSB_F0165_DiscardState         pc34F0165DiscardState;

    /* Phase 19 state is tracked via timeline chains, explosion slots
       and sensor toggling (see D5). */
    /* GROUP.C G0385/G0386: transient source movement-test state.
     * F0202 cold hits preserve/increment stale values; only F0209's
     * admitted party-map archenemy phase resets them. Not wire/hash data. */
    uint8_t pc34F0202FluxCages[4];
    uint16_t pc34F0202FluxCageCount;
    /* GROUP.C:15/1997 numeric process-global identity, never an old raw
     * pointer/type snapshot. Transient only; native wire/hash unchanged. */
    uint16_t pc34F0209CurrentGroupThing;
    uint8_t pc34F0209CurrentGroupPhase;
};

size_t DM1_RuntimeEventReceiptsSince_Compat(
    const struct GameWorld_Compat* world,
    uint64_t* inOutSequence,
    DM1RuntimeEventReceipt_Compat* outReceipts,
    size_t capacity,
    uint64_t* outDropped);
void DM1_RuntimeEventReceiptPublish_Compat(
    struct GameWorld_Compat* world,
    const DM1RuntimeEventReceipt_Compat* source);

/* ================================================================
 *  Group A — Construct / Destruct / Clone (F0880-F0883, F0880b)
 * ================================================================ */

struct GameWorld_Compat* F0880_WORLD_AllocDefault_Compat(void);

/* Time of the last creature attack on the clock of dm1AttackClockBias.
 * Theron's Quest starts every dungeon as if attacked at tick 0. */
uint32_t F0884_WORLD_LastAttackClock_Compat(const struct GameWorld_Compat* world);

/* Complete numeric F0304 award/publication, using the live master stream.
 * Returns -1 invalid, 0 no level gain, 1 level gain. Presentation is separate. */
int F0884_WORLD_AwardSkillExperience_Compat(
    struct GameWorld_Compat* world, int championIndex, int skillIndex,
    int experience, int mapDifficulty, struct LevelUpMarker_Compat* marker);

int F0881_WORLD_InitDefault_Compat(
    struct GameWorld_Compat* world,
    uint32_t seed);

int F0882_WORLD_InitFromDungeonDat_Compat(
    const char* dungeonPath,
    uint32_t seed,
    struct GameWorld_Compat* outWorld);
/* Result-bearing startup handoff; F0195 emissions are published only after
 * initialization succeeds. */
int F0882_WORLD_InitFromDungeonDatWithResult_Compat(
    const char* dungeonPath,
    uint32_t seed,
    struct GameWorld_Compat* outWorld,
    struct TickResult_Compat* result);

/* Same source-owned world handoff for packed media already decoded into
 * bounded memory. The bytes are never written to a game-data path. */
int F0882_WORLD_InitFromDungeonDatBuffer_Compat(
    const unsigned char* dungeonBytes,
    int dungeonByteCount,
    uint32_t seed,
    struct GameWorld_Compat* outWorld);
/* Build a query world from a checksumless body belonging to an already
 * authenticated, initialized runtime dungeon. The caller excludes the
 * original checksum trailer because runtime initialization may have changed
 * the live body after the original media hash/checksum was admitted. */
int F0882_WORLD_InitFromAuthenticatedRuntimeDungeonBodyBuffer_Compat(
    const unsigned char* dungeonBytes,
    int dungeonByteCount,
    uint32_t seed,
    struct GameWorld_Compat* outWorld);
int F0882_WORLD_InitFromDungeonDatBufferWithResult_Compat(
    const unsigned char* dungeonBytes,
    int dungeonByteCount,
    uint32_t seed,
    struct GameWorld_Compat* outWorld,
    struct TickResult_Compat* result);
/* Narrow test/boot boundary: caller must authenticate original PC 3.4 NEWGAME
 * graphics and dungeon identity. The French and German files of the
 * multilingual edition have no checksum at the end (withoutChecksum). Selects native source-derived EVENT capacity
 * before F0196/F0195. Existing generic/save/edition loaders stay legacy. */
int F0882N_WORLD_InitPc34NativeNewGameBufferWithResult_Compat(
    const unsigned char* dungeonBytes,
    int dungeonByteCount,
    int withoutChecksum,
    uint32_t seed,
    struct GameWorld_Compat* outWorld,
    struct TickResult_Compat* result);
/* The same constructor for the event list of another edition. */
int F0882E_WORLD_InitEditionNativeNewGameBufferWithResult_Compat(
    const unsigned char* dungeonBytes, int dungeonByteCount,
    enum DM1_NativeEdition_Compat edition, uint32_t seed,
    struct GameWorld_Compat* outWorld,
    struct TickResult_Compat* result);
/* The caller authenticates the native program owner that supplied 27 rows.
 * Copies its profile after default initialization and before active groups.
 * The input is the complete native LE body including its checksum. */
int F0882G_WORLD_InitFromIigsDungeonDatBuffer_Compat(
    const unsigned char* dungeonBytes, int dungeonByteCount, uint32_t seed,
    const DM1_V1_IigsCreatureInfo* rows, size_t rowCount,
    struct GameWorld_Compat* outWorld);
int F0882G_WORLD_InitFromIigsDungeonDatBufferWithResult_Compat(
    const unsigned char* dungeonBytes, int dungeonByteCount, uint32_t seed,
    const DM1_V1_IigsCreatureInfo* rows, size_t rowCount,
    struct GameWorld_Compat* outWorld,
    struct TickResult_Compat* result);

/* Original I34M French/German body handoff. Caller must authenticate the
 * complete original buffer before entering this checksumless media path. */
int F0882M_WORLD_InitFromPcMultilangBodyBuffer_Compat(
    const unsigned char* dungeonBytes,
    int dungeonByteCount,
    uint32_t seed,
    struct GameWorld_Compat* outWorld);
int F0882M_WORLD_InitFromPcMultilangBodyBufferWithResult_Compat(
    const unsigned char* dungeonBytes,
    int dungeonByteCount,
    uint32_t seed,
    struct GameWorld_Compat* outWorld,
    struct TickResult_Compat* result);

/* F20J retail JDATA handoff.  Kept separate so checksumless Japanese CD
 * media cannot relax validation for any generic dungeon/save buffer. */
int F0882J_WORLD_InitFromDungeonDatBufferFmTownsJp_Compat(
    const unsigned char* dungeonBytes,
    int dungeonByteCount,
    uint32_t seed,
    struct GameWorld_Compat* outWorld);
int F0882J_WORLD_InitFromDungeonDatBufferFmTownsJpWithResult_Compat(
    const unsigned char* dungeonBytes,
    int dungeonByteCount,
    uint32_t seed,
    struct GameWorld_Compat* outWorld,
    struct TickResult_Compat* result);

void F0883_WORLD_Free_Compat(struct GameWorld_Compat* world);

/* Read only history belonging to a live C04 owner. Commit is reserved for
 * callers that proved a successful F0209 move (not generic relocation). */
int F0209_DM1_GROUP_ReadHistory_Compat(
    const struct GameWorld_Compat* world, int groupIndex,
    struct DM1ActiveGroup_Compat* outActiveGroup);
int F0209_DM1_GROUP_CommitMoveHistory_Compat(
    struct GameWorld_Compat* world, int groupIndex,
    int sourceMapX, int sourceMapY);

int F0880b_WORLD_Clone_Compat(
    const struct GameWorld_Compat* src,
    struct GameWorld_Compat* dst);

/* ReDMCSB GROUP.C F0182: clear every ACTIVE_GROUP attacking bit and purge
 * the C29..C41 reaction range belonging to this exact map square. */
int F0182_DM1_GROUP_StopAttacking_Compat(
    struct GameWorld_Compat* world,
    struct DM1ActiveGroup_Compat* activeGroup,
    int mapIndex,
    int mapX,
    int mapY);

/* MENU.C F0401:978-984: source successful fright handoff and durable C04/active state. */
int F0401_DM1_GROUP_CommitFrightened_Compat(
    struct GameWorld_Compat* world, int groupIndex,
    int mapIndex, int mapX, int mapY, int delayFleeingFromTarget);

/* ReDMCSB GROUP.C F0196, PC 3.4 branch: initialize exactly the sixty
 * ACTIVE_GROUP owners used by a new DM1 world. Firestaff maps the original
 * GroupThingIndex sentinel to CreatureAIState_Compat.reserved0. */
int F0196_DM1_GROUP_InitializeActiveGroups_Compat(
    struct GameWorld_Compat* world);

/* ReDMCSB GROUP.C F0195: walk the loaded current-map SFT/C04 chains in
 * column-major map order, create the corresponding active states, remove
 * square-local C29..C41 reactions, and start C37 wandering at GameTime + 1.
 * Returns the number of C04 states admitted, or -1 for incomplete/invalid
 * original dungeon state.  It never manufactures a group or square chain. */
int F0195_DM1_GROUP_AddAllActiveGroups_Compat(
    struct GameWorld_Compat* world);
int F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(
    struct GameWorld_Compat* world,
    struct TickResult_Compat* result);

/* NEWMAP.C F0003: transactional outgoing F0194 / incoming F0195 owner
 * handoff without advancing time. Caller supplies destination coordinates
 * in world->party; failure preserves group/timeline ownership. */
int F0003_WORLD_TransitionPartyMap_Compat(
    struct GameWorld_Compat* world, int destinationMapIndex);
/* Result-bearing F0003 variant for live callers that consume TickResult
 * emissions. The result is appended only after the staged handoff commits. */
int F0003_WORLD_TransitionPartyMapWithResult_Compat(
    struct GameWorld_Compat* world,
    int destinationMapIndex,
    struct TickResult_Compat* result);

/* ================================================================
 *  Group B — Tick Orchestrator (F0884-F0886)
 * ================================================================ */

typedef struct DM1PartyMoveReceipt_Compat {
    int sourceMapIndex, sourceX, sourceY;
    int destinationMapIndex, destinationX, destinationY;
    uint32_t gameTick;
} DM1PartyMoveReceipt_Compat;

/* Ephemeral live frontend ownership, never serialized or retained in World.
 * NULL contexts preserve the explicit headless/no-cursor contract. */
/* Borrowed source sound owner, bound for one synchronous runtime call.
 * GAMELOOP.C:114-115 flushes C01 before F0320 damage and GameTime++. */
typedef struct DM1SourceSoundRequest_Compat {
    uint32_t gameTick;
    int soundIndex, mode, sourceMapIndex, sourceX, sourceY;
    int partyMapIndex, partyX, partyY;
} DM1SourceSoundRequest_Compat;
/* An admitted owner accepts valid requests even when host playback is silent
 * or unavailable. Off-party transactions publish captured requests after their
 * World commit; callback failure is an invalid-owner/request error, not an
 * audio-device error or a rollback guarantee. */
typedef struct DM1SourceSoundRuntime_Compat {
    void* user;
    int (*request)(void* user, struct GameWorld_Compat* world,
                   const DM1SourceSoundRequest_Compat* request);
    int (*flushPending)(void* user, struct GameWorld_Compat* world);
} DM1SourceSoundRuntime_Compat;

struct DM1GigglerInventoryRuntimePc34_Compat;
struct DM1SourceInputRuntimePc34_Compat;
typedef struct DM1RuntimeContext_Compat {
    unsigned short leaderHandThing;
    void* user;
    void (*partyMoveCommitted)(void* user, struct GameWorld_Compat* world,
                              const DM1PartyMoveReceipt_Compat* receipt);
    /* G0299 candidate ordinal: zero means none. Bound synchronously by
     * the frontend, never stored in World/native save/hash state. */
    int candidateChampionOrdinal;
    /* Explicit F0216 program policy; zero-bound isolated callers retain
     * the legacy projectile API. This is not World/save/hash state. */
    /* Live I34E F0255/F0283 ownership; zero never consumes native C13. */
    int DM1_PC34_C13ProfileBound;
    int projectileSourceProfileBound;
    int projectileSourceProfile;
    /* Only Atari ST 1.0 lets a thrown key through a closed door (F0217). */
    int projectileKeysPassDoors;
    const DM1SourceSoundRuntime_Compat* sourceSoundRuntime;
    /* Borrowed exact EN I34E program policy, rebound by the frontend.
     * Explicit member, never old padding: context constructors and clients
     * must be rebuilt together (LP64 48 -> 56); no old48 object may be mixed. */
    int f0230I34EProgramAdmitted;
    /* Same existing English graphics/edition policy also binds F0193;
     * this is not a new running-FIRES hash check. */
    const struct DM1GigglerInventoryRuntimePc34_Compat* gigglerInventoryRuntime;
    /* LP64 ABI56 ->64: rebuild ALL context constructors and consumers;
     * retained56 objects must never be linked with this dispatcher. */
    /* Explicit source F0314/map-entry F0357 frontend service. LP64 Context64->72:
     * rebuild every constructor/consumer; never mix retained64 objects. */
    const struct DM1SourceInputRuntimePc34_Compat *sourceInputRuntime;
} DM1RuntimeContext_Compat;

/* F0267 calls this after each actual pit level change. Rope applies to the
 * first hop only; subsequent hops use F0324 damage and pending wounds. */
typedef struct DM1PitHopSourceContext_Compat {
    struct GameWorld_Compat* world;
    struct TickResult_Compat* result;
    const DM1RuntimeContext_Compat* runtimeContext;
    int ropePending;
} DM1PitHopSourceContext_Compat;

/* MOVESENS.C F0267:433-437 -> F0266 for a party step between two squares of
 * one map: projectiles in the cells the champions pass through hit them.
 * Runs after the step is accepted and before pits and teleporters. The
 * context is a DM1PitHopSourceContext_Compat. */
int F0266_ORCH_PartyStepProjectileImpacts_Compat(void* context,
    int sourceMapIndex, int sourceMapX, int sourceMapY,
    int destinationMapX, int destinationMapY);

/* MOVESENS.C F0267:813-816. The context is a DM1PitHopSourceContext_Compat. */
int F0267_ORCH_ClearPartyDestinationGroup_Compat(void* context,
    int mapIndex, int mapX, int mapY);

int F0899_ORCH_ApplySourcePitHop_Compat(void* context,
    const struct PartyState_Compat* party, int mapIndex, int mapX, int mapY,
    int hopOrdinal, struct PostMoveResolution_Compat* resolution);

/* Mode0/1 request only. Delayed C20 allocation remains with its original
 * owner; a dispatched C20 may subsequently request mode1 here. */
int F0064_ORCH_RequestSourceSoundWithContext_Compat(
    struct GameWorld_Compat* world, int soundIndex, int mode,
    int sourceMapIndex, int sourceX, int sourceY,
    struct TickResult_Compat* result, const DM1RuntimeContext_Compat* context);


/* CHAMPION.C F0322: stage NORMAL damage, then own one native C75 chain.
 * Returns zero only for invalid input or bounded queue admission failure;
 * source candidate/NONE guards are successful no-ops. No HP commits here. */
int F0322_ORCH_PoisonChampionWithContext_Compat(
    struct GameWorld_Compat* world, int championIndex, uint16_t attack,
    struct TickResult_Compat* result, const DM1RuntimeContext_Compat* context);

/* Public world.gameTick=T denotes an OPEN F0380 input phase. A command
 * mutates at T; StopWaiting closes that phase through F0003/F0261/F0320,
 * then GameTime++ and periodic effects expose the next input phase T+1.
 * Non-StopWaiting UI commands must not call this owner. */
int F0884_ORCH_EndSourceInputPhase_Compat(
    struct GameWorld_Compat* world,
    struct TickResult_Compat* outResult);
/* M11 owns C13's live source continuation and F0319 cleanup. The prelude
 * runs after each map handoff/before F0261; afterPendingDamage runs after
 * F0320/before GameTime++. Neither may re-enter End or redispatch F0261. */
int F0884_ORCH_EndSourceInputPhaseWithPrelude_Compat(
    struct GameWorld_Compat* world,
    struct TickResult_Compat* outResult,
    void (*timelinePrelude)(void*),
    void (*afterPendingDamage)(void*), void* phaseContext);
int F0884_ORCH_EndSourceInputPhaseWithContext_Compat(
    struct GameWorld_Compat* world, struct TickResult_Compat* outResult,
    void (*timelinePrelude)(void*), void (*afterPendingDamage)(void*),
    void* phaseContext, const DM1RuntimeContext_Compat* context);
int F0884_ORCH_ApplySourceFrameCommand_Compat(
    struct GameWorld_Compat* world,
    const struct TickInput_Compat* input,
    struct TickResult_Compat* outResult);

int F0884_ORCH_AdvanceOneTick_Compat(
    struct GameWorld_Compat* world,
    const struct TickInput_Compat* input,
    struct TickResult_Compat* outResult);

int F0885_ORCH_RunNTicks_Compat(
    struct GameWorld_Compat* world,
    const struct TickInput_Compat* inputs,
    int tickCount,
    struct TickStreamRecord_Compat* outRecords,
    uint32_t* outFinalHash);

/* F0284 public probe wrapper.
 *
 * Sets the party direction (0..3) and, in doing so, rotates every
 * present champion's per-cell Direction and Cell ordinal by the
 * delta (new - old) mod 4.  This is the public entry point for
 * MOV-05 (DM1 V1 functional-divergence-report.md): the
 *   `set party_direction_redmcsb_compat` static function in the
 * .c file is now exposed here so unit tests can exercise the
 * cell-rotation invariants without spinning up the full
 * F0884_ORCH_AdvanceOneTick_Compat path (which has the side
 * effect of scheduling the M010 / watchdog-tick events).
 *
 * Returns 1 if the direction actually changed, 0 if it was a
 * no-op (newDirection == oldDirection).  Idempotent.  This is the
 * shared runtime entry point used by M10 and M11 turn presentation.
 *
 * Source: ReDMCSB CHAMPION.C:117-130, F0284_CHAMPION_SetPartyDirection. */
int F0284_CHAMPION_SetPartyDirection_Compat(
    struct PartyState_Compat* party,
    int newDirection);

/*
 * ReDMCSB MOVESENS.C:F0267_MOVE_GetMoveResult_CPSCE (lines 799-907),
 * non-party/non-group tail.  The group branch retains its dedicated C04
 * active-group and deferred-event handling below; all ordinary floor
 * objects, projectiles and explosions use this route for the source-list
 * removal and destination-list insertion order.
 *
 * Coordinates are explicit because F0267 changes the current map while it
 * resolves special squares.  Callers must supply a loaded original dungeon;
 * this API never manufactures Thing records or square-first-Thing entries.
 */
struct F0267ThingMoveRequestPc34Compat {
    unsigned short thing;
    int sourceMapIndex;
    int sourceMapX;
    int sourceMapY;
    int destinationMapIndex;
    int destinationMapX;
    int destinationMapY;
};

/* ReDMCSB MOVESENS.C G0403-G0406, written by F0270 and consumed once by
 * F0271 after a complete F0276 sensor pass. A negative cell is CM1_CELL_ANY. */
struct F0270SensorRotationStatePc34Compat {
    int effect;
    int mapX;
    int mapY;
    int cell;
};

enum {
    F0267_SENSOR_RECEIPT_SOUND = 1,
    F0267_SENSOR_RECEIPT_LOCAL_STEAL_XP = 2,
    /* Two F0276 passes, up to 16 sensors per pass, with sound plus one
     * local effect receipt per sensor. */
    F0267_SENSOR_RECEIPT_CAPACITY = 64
};

struct F0267SensorReceiptPc34Compat {
    int kind;
    int value;
    /* MOVESENS.C F0276:1782: sound belongs to this sensor pass square,
     * which can differ from the final teleporter destination. */
    int mapIndex;
    int mapX;
    int mapY;
};

struct F0267ThingMoveResultPc34Compat {
    int valid;
    int moved;
    int thingType;
    int levitates;
    int sourceSensorPasses;
    int destinationSensorPasses;
    int sensorDispatches;
    int sensorDispatchOverflow;
    int sensorReceiptCount;
    struct F0267SensorReceiptPc34Compat
        sensorReceipts[F0267_SENSOR_RECEIPT_CAPACITY];
    int localSensorRotations;
    struct F0270SensorRotationStatePc34Compat lastLocalSensorRotation;
    int teleporterChainCount;
    /* MOVESENS.C F0263 rotates a C14's travel direction separately from
     * the packed Generic cell word.  F0267 carries this receipt until the
     * authenticated M10 projection is synchronized after the loaded move. */
    int projectileTeleporterDirectionValid;
    int projectileTeleporterDirection;
    int pitChainCount;
    int stairsChainCount;
    int chainedMoveLimitHit;
    unsigned short finalThing;
    int finalMapIndex;
    int finalMapX;
    int finalMapY;
    int sourceUnlinked;
    int destinationLinked;
    int timelineRelocationCount;
};

int F0267_MOVE_MoveThingOnLoadedChain_Compat(
    struct GameWorld_Compat* world,
    const struct F0267ThingMoveRequestPc34Compat* request,
    struct F0267ThingMoveResultPc34Compat* outResult);

/* ReDMCSB GROUP.C F0188 passes CM1_MAPX_NOT_ON_A_SQUARE for carried Slot
 * Things; retain that ownership mode while using the common F0267 resolver. */
int F0267_MOVE_DropGroupSlotThingOnLoadedChain_Compat(
    struct GameWorld_Compat* world,
    const struct F0267ThingMoveRequestPc34Compat* request,
    struct F0267ThingMoveResultPc34Compat* outResult);

/* CLIKVIEW.C F0374:166-172 -> MOVESENS.C F0267: a real detached
 * C05..C10 object enters from sourceMapX == -1, resolves its environmental
 * chain and runs one final destination sensor pass before insertion.
 * The frontend owns clearing/restoring its detached slot around this call.
 * Remote events/local rotations are already dispatched; sensorReceipts
 * report only presentation/local-XP work, not permission to dispatch twice. */
int F0267_MOVE_DropDetachedSlotThingOnLoadedChain_Compat(
    struct GameWorld_Compat* world,
    const struct F0267ThingMoveRequestPc34Compat* request,
    struct F0267ThingMoveResultPc34Compat* outResult);

/* PROJEXPL.C F0215:258 passes CM2_MAPX_PROJECTILE_ASSOCIATED_OBJECT
 * (-2), distinct from a hand/group CM1 drop. MOVESENS.C F0267:529 skips
 * a second relative object-cell rotation for this already-rotated Slot.
 * Remote events/local rotations are dispatched by the common move; the
 * caller consumes only sound/local-XP receipts once after successful move. */
int F0267_MOVE_DropProjectileSlotThingOnLoadedChain_Compat(
    struct GameWorld_Compat* world,
    const struct F0267ThingMoveRequestPc34Compat* request,
    struct F0267ThingMoveResultPc34Compat* outResult);

/* GROUP.C F0186: reserve, consume cell RNG and publish each fixed drop
 * through F0267. Returns materialized count, or -1 for invalid world input.
 * outSoundId is source sound 0/4 even on pool exhaustion for fixed-drop
 * creatures, or -1 when no fixed-drop operation applies.
 * No caller-provided Thing is admitted as a fresh allocation. */
int F0186_GROUP_MaterializeFixedDropsOnWorld_Compat(
    struct GameWorld_Compat* world, int creatureType, int sourceCell,
    int mapIndex, int mapX, int mapY, int* outSoundId);

int F0886_ORCH_RunUntilCondition_Compat(
    struct GameWorld_Compat* world,
    const struct TickInput_Compat* inputs,
    int maxTicks,
    int (*condition)(const struct GameWorld_Compat*),
    struct TickStreamRecord_Compat* outRecords,
    uint32_t* outFinalHash);

/* ================================================================
 *  Group C — Dispatch Internals (F0887-F0890)
 * ================================================================ */

/* GROUP.C F0189:759-766, used directly by ENDGAME.C F0446:915-922.
 * Clear all C04 health, remove its physical/F0276 owner, free native Next,
 * retire the current-map ACTIVE_GROUP and delete source-coordinate C29..41.
 * Preserve Slot and possessions; this is not F0188 or a combat loot drop.
 * No group is a successful no-op. Invalid native ownership is failure. */
int F0189_ORCH_DeleteGroup_Compat(
    struct GameWorld_Compat* world, int mapIndex, int mapX, int mapY,
    struct TickResult_Compat* result);

int F0887_ORCH_DispatchTimelineEvents_Compat(
    struct GameWorld_Compat* world,
    struct TickResult_Compat* result);
/* Returns the dispatched count. Native source-handler failure returns -1
 * and latches pc34NativeTimelineFault; a rolled-back flight rejection counts
 * no event. A new world must be initialized before a terminal fault resumes. */
int F0887_ORCH_DispatchTimelineEventsWithContext_Compat(
    struct GameWorld_Compat* world, struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* context);
/* After a genuine F0003 handoff: full source(-1,0) F0267 environment,
 * scent callback and destination addition, then GAMELOOP:62 request clearing. */
/* MENU.C F0407 CLIMB DOWN: F0267 with G0402 set, from the live party square. */
int F0887_ORCH_MovePartyByRopeWithContext_Compat(
    struct GameWorld_Compat* world, int destinationMapIndex,
    int destinationX, int destinationY,
    struct TickResult_Compat* result, const DM1RuntimeContext_Compat* context);
int F0887_ORCH_CommitPartyMapEntryWithContext_Compat(
    struct GameWorld_Compat* world, struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* context);

/* PROJEXPL.C F0212:55-92: strict native C14/SFT/runtime/C48-C49
 * publication, with the caller's source firstMoveGraceFlag preserved.
 * associatedThing must be a genuine 16-bit object or magical Thing, not NONE.
 * The NULL wrapper restores its private native reservation/runtime/heap
 * on failure; it cannot reclaim. Legacy worlds without raw C14 retain
 * their separate owner. The explicit context API below has earned prefixes. */
/* Pure native joint C14/C11 admission; original raw allocation NONE is
 * distinguished from invalid ownership or unsupported reclaim pressure. */
int DM1_PC34_CanCastSourceProjectileWithActionDisable(
    const struct GameWorld_Compat* world, int championIndex, int disabledTicks);

/* F0326: no step the same way for four ticks after a spell or a shot, in the
 * editions that have that rule. */
void F0326_ORCH_DisableMovementAfterShot_Compat(struct GameWorld_Compat* world,
                                                int direction);

enum DM1SourceProjectileCreateOutcomePc34_Compat {
    DM1_SOURCE_PROJECTILE_CREATE_FAILED = 0,
    DM1_SOURCE_PROJECTILE_CREATE_BORN = 1,
    DM1_SOURCE_PROJECTILE_CREATE_NO_BIRTH_MAGICAL = 2,
    DM1_SOURCE_PROJECTILE_CREATE_NO_BIRTH_PHYSICAL_DROP = 3
};
/* I34E source allocation policy is explicit and backend-independent in
 * the caller's authenticated program context. NULL wrappers retain their
 * earlier behavior. The two NO_BIRTH outcomes keep outSlot=-1; only BORN owns a slot. */
/* Pure necessary precondition, not a future-capacity guarantee. Actual
 * F0267 sensor effects and F0238 failure retain their earned prefix.
 * Queries never mutate borrowed pools, the RNG or discard cursor. */
int DM1_PC34_CanCastSourceProjectileWithActionDisableAndContext(
    const struct GameWorld_Compat*, int championIndex, int disabledTicks,
    const DM1RuntimeContext_Compat*);
/* Synchronous sound/service callbacks may observe in-flight receipts but
 * must not reenter source commands/C14 allocation. This API rejects active
 * C14 receipts without mutation; F0268's queued EVENT-address reuse remains
 * a distinct supported operation, not a synchronous new C14 producer. */
int F0212_ORCH_CreateSourceProjectileWithContext_Compat(
    struct GameWorld_Compat*, const struct ProjectileCreateInput_Compat*, int* outSlot,
    struct TickResult_Compat*, const DM1RuntimeContext_Compat*);

int F0212_ORCH_CreateSourceProjectile_Compat(
    struct GameWorld_Compat* world,
    const struct ProjectileCreateInput_Compat* input,
    int* outSlot);

/* ReDMCSB PROJEXPL.C F0213/F0220: publish a runtime explosion only after
 * reserving and linking its authenticated PC34 C15 owner and C25 event.
 * Worlds with raw Thing data fail closed when that transaction cannot be
 * completed; ownerless fallback is retained only for synthetic/legacy worlds
 * that carry no raw Thing table. */
/* Native F0224: return1 for created or source wall/stairs/raw-pool-full
 * no-op (outCreated=0). Failure is sticky; never a compact C24 fallback. */
int DM1_PC34_C24HasConsumedState(const struct GameWorld_Compat* world);
int DM1_PC34_C24RetireForF0446(struct GameWorld_Compat* world,
    unsigned short thing,int mapIndex,int mapX,int mapY);
int DM1_PC34_C24CreateFluxcage(struct GameWorld_Compat* world,
    int mapIndex, int mapX, int mapY, int* outCreated);

/* Checked source F0166(C04), including I34E/I34M F0165 reclamation.
 * EXHAUSTED is a validated source refusal, never an integration failure.
 * A returned row is fully zeroed except Next=END and belongs to the caller. */
/* Actual native F0404 producer. Preview is pure; publication failures latch
 * the native terminal fault. The caller owns its preceding light delta. */
int DM1_PC34_C70CanCreate(const struct GameWorld_Compat* world,int power,int ticks);
/* Pure source-order preview of C70 then actual F0330, including an
 * existing same-champion C11's remove/reinsert and half-distance rule. */
int DM1_PC34_C70CanCreateWithActionDisable(const struct GameWorld_Compat* world,
    int power,int ticks,int championIndex,int disabledTicks);
int DM1_PC34_C70CreateLightEvent(struct GameWorld_Compat* world,int power,int ticks,
    struct TickResult_Compat* result);

/* Actual F0412 C71 party-counter/event publication, with source byte wrap.
 * UI output is mandatory only for the old0 transition. */
int DM1_PC34_C71CanCast(const struct GameWorld_Compat* world,int ordinal,
    int championIndex,int disabledTicks);
int DM1_PC34_C71CreateInvisibility(struct GameWorld_Compat* world,int ordinal,
    struct TickResult_Compat* result);

enum DM1_PC34_C04AllocationOutcome {
    DM1_PC34_C04_ALLOCATION_FAULT = 0,
    DM1_PC34_C04_ALLOCATION_UNUSED = 1,
    DM1_PC34_C04_ALLOCATION_RECLAIMED = 2,
    DM1_PC34_C04_ALLOCATION_EXHAUSTED = 3
};
enum DM1_PC34_C04AllocationOutcome DM1_PC34_C04Allocate(
    struct GameWorld_Compat* world, unsigned short* outThing,
    struct TickResult_Compat* result);
int DM1_PC34_C04CompleteAllocation(struct GameWorld_Compat* world,
    unsigned short thing, int mapIndex, int mapX, int mapY);
int DM1_PC34_C04CancelAllocation(struct GameWorld_Compat* world,
    unsigned short thing);

int F0887_ORCH_CreateSourceExplosion_Compat(
    struct GameWorld_Compat* world,
    const struct ExplosionCreateInput_Compat* sourceInput,
    int c15Cell);

/* ReDMCSB TIMELINE.C F0255: dispatches every due C13 Vi Altar rebirth
 * event and runs its source state machine (step 2 explosion, step 1
 * bones consumption, step 0 REVIVE.C F0283).  Live hosts call this
 * before F0887_ORCH_DispatchTimelineEvents_Compat, which intentionally
 * consumes external F0435 C13 receipts without chaining. */
int DM1_V1_F0255_DispatchDueViAltarRebirthPc34Compat(
    struct GameWorld_Compat* world);

/* Additive program-admission context; existing RuntimeContext ABI is unchanged.
 * In addition to F0380 melee, authenticated PC34 C2 casts use the same owner
 * for F0326's movement contract. Unknown compact editions pass zero. */
typedef struct { int pc34ProgramAdmitted; } DM1SourceMeleeCommandContextPc34;

int F0888_ORCH_ApplyPlayerInputForSourceMeleePc34_Compat(
    struct GameWorld_Compat* world, const struct TickInput_Compat* input,
    struct TickResult_Compat* result);
int F0884_ORCH_ApplySourceFrameCommandWithSourceMeleePc34_Compat(
    struct GameWorld_Compat* world, const struct TickInput_Compat* input,
    struct TickResult_Compat* result, const DM1SourceMeleeCommandContextPc34* context);

/* Optional source sound/runtime owner; old APIs above explicitly pass NULL. */
int F0884_ORCH_ApplySourceFrameCommandWithSourceMeleeAndRuntimePc34_Compat(
    struct GameWorld_Compat* world, const struct TickInput_Compat* input,
    struct TickResult_Compat* result, const DM1SourceMeleeCommandContextPc34* context,
    const DM1RuntimeContext_Compat* runtimeContext);

int F0888_ORCH_ApplyPlayerInput_Compat(
    struct GameWorld_Compat* world,
    const struct TickInput_Compat* input,
    struct TickResult_Compat* result);

int F0888_ORCH_GetChampionF0303SkillLevel_Compat(
    const struct GameWorld_Compat* world,
    int championIndex,
    int skillIndex);
int F0888_ORCH_GetChampionF0312SkillBonus_Compat(
    const struct GameWorld_Compat* world,
    int championIndex,
    int weaponClass);
/* ReDMCSB CHAMPION.C F0312's deterministic strength component, including a
 * fresh F0309 capacity calculation from current champion source state.
 * The random 0..15 term remains owned by the caller. */
int F0312_CHAMPION_HandStrengthBaseline_Compat(
    const struct GameWorld_Compat* world,
    const struct ChampionState_Compat* champion,
    int handWoundIndex,
    int objectWeight);
int F0888_ORCH_GetChampionActionHandWeaponClass_Compat(
    const struct GameWorld_Compat* world,
    int championIndex);
int F0888_ORCH_GetChampionActionHandWeaponInfo_Compat(
    const struct GameWorld_Compat* world,
    int championIndex,
    DM1_WeaponInfo* outInfo);
int F0888_ORCH_GetCreatureSnapshot_Compat(
    const struct GameWorld_Compat* world,
    int groupIndex,
    int creatureIndex,
    int doubledMapDifficulty,
    struct CombatantCreatureSnapshot_Compat* outSnapshot);

/* Native GS CLIKMENU.C:293-308: first F0286 selection and complete F0321,
 * then second selection, resolving only a distinct second champion. Native
 * wound slots are 0 ready,1 action,2 head,3 torso,4 legs,5 feet.
 * This operation stages only; F0889 owns subsequent HP/wounds/partyDead.
 * Invalid requests leave RNG and pending combat unchanged. Empty parties are
 * successful, silent requests consuming no RNG. No audio is emitted here. */
typedef struct DM1IigsWallBumpResult_Compat {
    int championIndex[2];
    int damage[2];
    int woundMask[2];
    int rngCallCount;
    int totalDamage;
    int damagePositive;
} DM1IigsWallBumpResult_Compat;
/* F0325 queues normal underflow damage without a separate hurt sound. */
/* F0324 fanout stages native F0321 damage for the next F0320 pass. */
int F0324_ORCH_DamagePartyWithContext_Compat(struct GameWorld_Compat* world,
    const struct CombatAction_Compat* action, struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* context);
int F0324_ORCH_DamageParty_Compat(struct GameWorld_Compat* world,
    const struct CombatAction_Compat* action, struct TickResult_Compat* result);
int F0209G_WORLD_SchedulePartyAdjacent_Compat(struct GameWorld_Compat* world,
    int mapIndex, int mapX, int mapY);
int F0325G_WORLD_StageMovementStaminaDamage_Compat(
    struct GameWorld_Compat* world, const int damage[CHAMPION_MAX_PARTY]);

int F0321G_WORLD_StageIigsWallBump_Compat(
    struct GameWorld_Compat* world, int targetMapX, int targetMapY,
    unsigned firstCell, unsigned secondCell,
    DM1IigsWallBumpResult_Compat* outResult);
int F0321G_WORLD_StageWallBumpWithContext_Compat(
    struct GameWorld_Compat* world, int targetMapX, int targetMapY,
    unsigned firstCell, unsigned secondCell, const DM1RuntimeContext_Compat* context,
    DM1IigsWallBumpResult_Compat* outResult);

void F0889_ORCH_ApplyPendingDamage_Compat(
    struct GameWorld_Compat* world,
    struct TickResult_Compat* result);

/* ReDMCSB PROJEXPL.C F0230 -> SOUND.C F0064: schedule the selected
 * champion's native C20 hurt cue at GameTime+1 after positive melee damage. */
int DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(
    struct GameWorld_Compat* world, int championIndex);

/* ReDMCSB PROJEXPL.C F0230 -> CHAMPION.C F0304: source-gated Parry XP
 * consumer for authenticated C38/C39 creature melee events.  Returns 0
 * when the raw C04/event/champion receipt is stale; callers keep combat
 * handling intact but may not synthesize a replacement XP award. */
int F0890a_ORCH_ConsumeF0230F0304Parry_Compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* event,
    const struct DungeonGroup_Compat* group,
    const struct CombatantCreatureSnapshot_Compat* attacker,
    int championIndex,
    int creatureIndex,
    const struct CombatResult_Compat* combat,
    struct TickResult_Compat* result);

/* ReDMCSB PROJEXPL.C F0231 -> GROUP.C F0209 admission for the C31 recoil
 * bridge. A later C38/C39 may exist only after the raw C04/SFT owner and
 * ACTIVE_GROUP record are still coherent. */
int F0890b_ORCH_AdmitF0231ReactionSource_Compat(
    const struct GameWorld_Compat* world,
    int groupIndex,
    int mapIndex,
    int mapX,
    int mapY);

void F0890_ORCH_ApplyPeriodicEffectsWithContext_Compat(
    struct GameWorld_Compat* world, struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* context);

void F0890_ORCH_ApplyPeriodicEffects_Compat(
    struct GameWorld_Compat* world,
    struct TickResult_Compat* result);

int F0890b_ORCH_ComputeDungeonViewLight_Compat(
    const struct GameWorld_Compat* world,
    struct DungeonViewLight_Compat* outLight);

/* Complete source-locked PC3.4 G0243 record.  Perception callers need the
 * packed Ranges word; do not reconstruct its XXX/smell nibbles from a
 * reduced behaviour profile. */
int F0890d_ORCH_GetCreatureInfoPc34Compat(
    int creatureType, struct DM1CreatureInfo_Compat* out);
/* Selects F0230, F0231, F0308 and F0311 and the creature table of a DM1
 * edition. Call it again after a save has replaced the world. */
void DM1_BindMeleeEdition_Compat(struct GameWorld_Compat* world,
                                 DM1MeleeEdition edition);

int F0890d_ORCH_GetCreatureInfoForWorld_Compat(
    const struct GameWorld_Compat* world, int creatureType,
    struct DM1CreatureInfo_Compat* out);
const struct CreatureBehaviorProfile_Compat*
F0890e_ORCH_GetCreatureProfileForWorld_Compat(
    const struct GameWorld_Compat* world, int creatureType);

int F0890a_ORCH_ApplyProjectileCreatureImpact_Compat(
    struct DungeonGroup_Compat* group,
    int creatureIndex,
    const struct ProjectileInstance_Compat* projectile);

/* ReDMCSB GROUP.C F0209 -> PROJEXPL.C F0218: a deferred group impact may
 * consume a projectile only when raw C14.EventIndex still names its exact
 * C48/C49 projectile-move record. */
int F0890g_ORCH_ValidateF0218ImpactOwner_Compat(
    const struct GameWorld_Compat* world,
    int projectileIndex);

/* ReDMCSB PROJEXPL.C F0219: admit a C48/C49 requeue only when every raw C14
 * whose physical EventIndex would shift still matches its decoded owner. */
int F0890h_ORCH_AdmitF0219Reschedule_Compat(
    const struct GameWorld_Compat* world,
    int projectileIndex,
    const struct TimelineEvent_Compat* event);

/* Schedule a non-C49 event into the compact world queue as one transaction.
 * Existing source C14/C49 owners are strictly authenticated and their raw
 * and decoded queue indices are rebased only if the insertion moves them.
 * A rejected insertion leaves the world unchanged. Projectile moves use
 * their dedicated F0219 admission/publication path instead. */
int F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* event);
/* Read-only source-phase boundary check before frontend side effects.
 * Native worlds require stable current owners and coherent supported EVENT
 * bindings; this neither reserves events nor changes a failure into success. */
int F0884_ORCH_SourceInputBoundaryReady_Compat(
    const struct GameWorld_Compat* world);

/* Read-only native door/square admission through the same staging/census
 * as F0890i. No reservation survives this call; actual publication must
 * still be checked after synchronous source sound/UI work. */
int F0890k_ORCH_PreviewNativeDoorSquareSchedule_Compat(
    const struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* event);
/* Commit a staged queue edit that preserves the exact C49 event multiset.
 * This is for non-projectile removals/compactions; it cannot create, delete,
 * or mutate projectile-move ownership. */
int F0890j_ORCH_CommitNonProjectileTimeline_Compat(
    struct GameWorld_Compat* world,
    const struct TimelineQueue_Compat* staged);

/* Publish the already-materialized PC34 G0407 scent ring for F0201.  The
 * caller must supply its canonical source fingerprint; malformed entries or
 * a mismatch fail before replacing the prior receipt. */
int F0890d_ORCH_PublishPartyScentReceipt_Compat(
    struct GameWorld_Compat* world,
    const DM1_V1_NeedsScentListPc34Compat* sourceScents,
    uint32_t sourceFingerprint);
int F0890d_ORCH_PublishCurrentPartyScents_Compat(
    struct GameWorld_Compat* world,
    const DM1_V1_NeedsScentListPc34Compat* sourceScents);

/* ReDMCSB GROUP.C F0201 over M10's loaded DUNGEON and a still-authenticated
 * G0407 receipt. Direct party smell remains available without a receipt;
 * stored-scent fallback is absent unless the receipt is current. */
int F0890e_ORCH_BuildGroupSmellDirectionPlan_Compat(
    struct GameWorld_Compat* world,
    const struct DM1GroupBehaviorContext_Compat* context,
    struct DM1GroupSmellDirectionPlan_Compat* outPlan);

/* ================================================================
 *  Group D — Determinism + Hash (F0891-F0893)
 * ================================================================ */

int F0891_ORCH_WorldHash_Compat(
    const struct GameWorld_Compat* world,
    uint32_t* outHash);

int F0892_ORCH_VerifyDeterminism_Compat(
    const struct GameWorld_Compat* initialWorld,
    const struct TickInput_Compat* inputs,
    int tickCount);

int F0893_ORCH_VerifyResumeEquivalence_Compat(
    const struct GameWorld_Compat* initialWorld,
    const struct TickInput_Compat* inputs,
    int tickCount,
    int resumeAtTick);

/* ================================================================
 *  Group E — Headless Driver Primitives (F0894-F0896)
 * ================================================================ */

int F0894_DRIVER_LoadTickStream_Compat(
    const char* path,
    struct TickInput_Compat** outInputs,
    int* outCount);

int F0895_DRIVER_RunStream_Compat(
    struct GameWorld_Compat* world,
    const struct TickInput_Compat* inputs,
    int inputCount,
    struct TickStreamRecord_Compat* outRecords,
    uint32_t* outFinalHash);

void F0896_DRIVER_WriteSummary_Compat(
    const struct GameWorld_Compat* world,
    uint32_t finalHash,
    int ticksRun,
    FILE* outFile);

/* ================================================================
 *  Group F — Serialise / Deserialise GameWorld (F0897-F0899)
 * ================================================================ */

int F0897_WORLD_Serialize_Compat(
    const struct GameWorld_Compat* world,
    unsigned char* outBuf,
    int outBufSize,
    int* outBytesWritten);

int F0898_WORLD_Deserialize_Compat(
    struct GameWorld_Compat* world,
    const unsigned char* buf,
    int bufSize,
    int* outBytesRead);

int F0899_WORLD_SerializedSize_Compat(
    const struct GameWorld_Compat* world);

/* ================================================================
 *  Supporting small serialisers for TickInput/Emission/Record/Config
 *  (round-trip invariants rely on these)
 * ================================================================ */

int F0897a_TickInput_Serialize_Compat(
    const struct TickInput_Compat* in,
    unsigned char* outBuf, int outBufSize);
int F0897a_TickInput_Deserialize_Compat(
    struct TickInput_Compat* out,
    const unsigned char* buf, int bufSize);

int F0897b_TickEmission_Serialize_Compat(
    const struct TickEmission_Compat* in,
    unsigned char* outBuf, int outBufSize);
int F0897b_TickEmission_Deserialize_Compat(
    struct TickEmission_Compat* out,
    const unsigned char* buf, int bufSize);

int F0897c_TickStreamRecord_Serialize_Compat(
    const struct TickStreamRecord_Compat* in,
    unsigned char* outBuf, int outBufSize);
int F0897c_TickStreamRecord_Deserialize_Compat(
    struct TickStreamRecord_Compat* out,
    const unsigned char* buf, int bufSize);

int F0897d_GameConfig_Serialize_Compat(
    const struct GameConfig_Compat* in,
    unsigned char* outBuf, int outBufSize);
int F0897d_GameConfig_Deserialize_Compat(
    struct GameConfig_Compat* out,
    const unsigned char* buf, int bufSize);

int F0890c_ORCH_GetGroupVisibleDistance_Compat( struct GameWorld_Compat* world, const struct DM1GroupBehaviorContext_Compat* context, const struct DungeonGroup_Compat* group);

/* ReDMCSB GROUP.C F0200 runtime form.  C29-C41 must use the authenticated
 * ACTIVE_GROUP packed directions, not C04's low primary-direction mirror. */
int F0890f_ORCH_GetActiveGroupVisibleDistance_Compat(
    struct GameWorld_Compat* world,
    const struct DM1GroupBehaviorContext_Compat* context,
    const struct DM1ActiveGroup_Compat* activeGroup);

/* ReDMCSB GROUP.C F0202 destination-square snapshot.  F0811's pure
 * movement-possibility test fail-closes unless the live owner supplies these
 * loaded-tile and occupancy facts, so every runtime that drives F0810/F0811
 * must build them from the same decoded DUNGEON bits.  M10's tick
 * orchestrator and M11's creature tick loop share this one builder rather
 * than each open-coding the square/door/Thing-chain walk.
 *
 * Returns 1 and fills outFacts (with available = 1) for a readable in-bounds
 * square; returns 0 with outFacts zeroed for out-of-bounds, unreadable, or
 * malformed squares, which F0811 then treats as blocked. */
int F0890g_ORCH_BuildGroupMovementFacts_Compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    struct DM1GroupMovementFacts_Compat* outFacts);

/* Build the live champion snapshot used by native F0322 combat. */
int F0322_ORCH_BuildDefenderSnapshot_Compat(
    const struct GameWorld_Compat* world, int championIndex, int attackType,
    struct CombatantChampionSnapshot_Compat* outChampion);

#endif /* REDMCSB_MEMORY_TICK_ORCHESTRATOR_PC34_COMPAT_H */
