#include <stddef.h>

#ifndef NEXUS_V1_CHAMPIONS_H
#define NEXUS_V1_CHAMPIONS_H
#include <stdint.h>
#include <stddef.h>
#include "nexus_v1_inventory.h"

/* DM Nexus uses a DM-family champion model with 4 active party slots.
 * DMWeb's RLOWFIX.BIN PLRD resource currently admits 20 retail records;
 * NEXUS_MAX_CHAMPIONS is retained at 24 for storage compatibility.
 * Source: ReDMCSB CHAMPION.C F0309 (max load), F0310 (movement ticks),
 * F0306 (stamina adjustment), F0325 (stamina decrement). */

#define NEXUS_MAX_CHAMPIONS 24
#define NEXUS_NEXUS_PLRD_CHAMPION_COUNT 20
#define NEXUS_MAX_PARTY 4

/* NEXUS_SLOT_* slot indices are defined in nexus_v1_inventory.h
 * (Nexus_EquipSlot enum). Keep the local slot array large enough for
 * the Nexus inventory slot ids, including ring slots and amulet.
 * Source: ReDMCSB CHAMPION.C F0309 (equipment layout). */

#define NEXUS_SLOT_COUNT    NEXUS_EQUIP_SLOTS

/* Wound bitmasks — matches DM1 MASK0x00XX_WOUND_* */
#define NEXUS_WOUND_HEAD    (1 << 0)
#define NEXUS_WOUND_BODY    (1 << 1)
#define NEXUS_WOUND_ARMS    (1 << 2)
#define NEXUS_WOUND_LEGS    (1 << 3)

/* Champion attribute flags — matches DM1 MASK0x0XXX */
#define NEXUS_ATTR_LOAD_CHANGED   (1 << 8)   /* load recalculated */
#define NEXUS_ATTR_STATISTICS     (1 << 9)   /* stats changed */
#define NEXUS_ATTR_DEAD           (1 << 10)  /* champion is dead */

typedef enum {
    NEXUS_CLASS_FIGHTER = 0,
    NEXUS_CLASS_NINJA,
    NEXUS_CLASS_PRIEST,
    NEXUS_CLASS_WIZARD,
    NEXUS_CLASS_COUNT
} Nexus_ChampionClass;

typedef struct Nexus_V1_Champion {
    char name_ascii[32];      /* ASCII romanized name */
    char name_jp[64];         /* UTF-8 Japanese name */
    /* Six PLRD name indices and their source TABL code values.  These are
     * retained as retail references; no host glyph encoding is implied. */
    uint8_t name_tabl_index[6];
    uint16_t name_tabl_code[6];
    Nexus_ChampionClass primary_class;
    int health, max_health;
    int stamina, max_stamina;
    int mana, max_mana;
    int luck;
    int strength, dexterity, wisdom, vitality, anti_magic, anti_fire;
    int fighter_level, ninja_level, priest_level, wizard_level;
    int food, water;
    int alive;              /* Saturn runtime state; PLRD does not provide it. */
    int roster_row_available; /* source PLRD row exists for startup selection */
    int direction;            /* 0=N 1=E 2=S 3=W, used by Vi altar rebirth */
    int portrait_index;       /* CG texture index for portrait */
    int portrait_type;        /* PLRD byte 23: body type (0-2) */
    uint8_t inventory[30];    /* item indices (30 slots) */

    /* Equipment slots — added per ReDMCSB CHAMPION.C F0309.
     * Source: CHAMPION.C slot array (approx C05_SLOT_WEAPON..C13_SLOT_AMULET). */
    int slots[NEXUS_SLOT_COUNT];  /* item IDs in each slot, -1=empty */

    /* Load tracking — current load vs maximum load.
     * Source: CHAMPION.C F0309_GetMaximumLoad, F0310_GetMovementTicks.
     * load = sum of all carried item weights.
     * max_load = (strength<<3)+100, stamina-adjusted, wound-adjusted, +boots. */
    int load;           /* current total weight carried */
    int max_load;       /* maximum carry capacity (recalculated) */

    /* Wounds — per ReDMCSB CHAMPION.C F0309 (wound penalty to max_load).
     * Bitmask: HEAD=1, BODY=2, ARMS=4, LEGS=8.
     * Source: CHAMPION.C F0309 lines 1167-1173 (wound load penalty). */
    int wounds;

    /* Attribute flags — matches DM1 champion Attributes field.
     * Source: CHAMPION.C M008_SET pattern for LOAD|STATISTICS flags. */
    int attributes;
    int gold;
} Nexus_V1_Champion;

typedef struct {
    Nexus_V1_Champion champions[NEXUS_MAX_CHAMPIONS];
    int champion_count;
    int party[NEXUS_MAX_PARTY];
    int party_count;
    int leader_index;
    /* Runtime-only diagnostic policy; excluded from champion-pool saves. */
    int debug_enabled;
    /* Host-only compatibility marker.  It is never serialized and is set
     * only by the isolated fixture translation unit.  Retail PLRD/save
     * bytes must not acquire host labels from populated name_ascii fields. */
    int compatibility_fixture;
} Nexus_V1_ChampionPool;

/* Max load: DM.BIN 0x029ECC — (strength<<3)+100.
 * Movement ticks: DM.BIN 0x02A7FA — load-ratio based, constants partially extracted. */
int nexus_champion_get_maximum_load(const Nexus_V1_Champion *c);
int nexus_champion_get_movement_ticks(const Nexus_V1_Champion *c);

/* Stamina decrement — DM.BIN 0x029F38 (stamina scaling subroutine).
 * takes damage equal to |negative_stamina|/2 as wounds.
 * Source: CHAMPION.C F0325 lines 2025-2048. */
void nexus_champion_decrement_stamina(Nexus_V1_Champion *c, int cost);

/* Recalculate current load from inventory + equipment.
 * Source: CHAMPION.C load update on inventory change. */
void nexus_champion_recalc_load(Nexus_V1_Champion *c);

/* Recalculate the entire roster after binding the item catalog.
 * Reject missing item definitions before modifying any champion. */
int nexus_v1_champion_pool_recalc_load(Nexus_V1_ChampionPool *pool);

/* Legacy compatibility fixture API.  The implementation is linked only into
 * isolated tests; production uses nexus_v1_champions_init_from_rlowfix(). */
void nexus_v1_champions_init(Nexus_V1_ChampionPool *pool);
/* Populate the live pool from DMWeb's RLOWFIX.BIN resource PLRD records. */
int nexus_v1_champions_init_from_rlowfix(Nexus_V1_ChampionPool *pool,
                                         const uint8_t *source,
                                         size_t source_size);
/* Decode six saved Saturn name indices through the supplied authenticated
 * RLOWFIX TABL resource. The raw indices and codes are retained. The caller
 * authenticates the resource. Failure leaves the champion unchanged. */
int nexus_v1_champion_set_saturn_name(Nexus_V1_Champion *champion,
    const uint8_t indices[6], const uint8_t *rlowfix, size_t source_size);
int nexus_v1_champion_recruit(Nexus_V1_ChampionPool *pool, int mirror_index);
/* Initialize the host liveness projection for selected retail New Game rows.
 * Returns zero without changes if the party or its source rows are invalid. */
int nexus_v1_champion_activate_new_game_party(Nexus_V1_ChampionPool *pool);
int nexus_v1_champion_unrecruit_last(Nexus_V1_ChampionPool *pool);
int nexus_v1_champion_resurrect(Nexus_V1_ChampionPool *pool, int party_slot);
/* Presentation needs valid party records, including members whose runtime
 * liveness has not been established by the retail roster. */
int nexus_v1_champion_party_renderable(const Nexus_V1_ChampionPool *pool);
int nexus_v1_champion_in_party(const Nexus_V1_ChampionPool *pool,
                               int champion_index);
int nexus_v1_champion_next_selectable(const Nexus_V1_ChampionPool *pool,
                                      int start,
                                      int step);
int nexus_v1_champion_recruit_and_advance(Nexus_V1_ChampionPool *pool,
                                          int champion_index,
                                          int *out_next_cursor);

/* Champion death semantics: if the dead champion was the party leader,
 * promote the next living party member (in party order) to leader.
 * Source: ReDMCSB CHAMPION.C F0319 lines ~1675-1676;
 *         F0368_COMMAND_SetLeader in COMMAND.C.
 * Returns the new leader_index (party slot) or -1 if no living successor. */
int nexus_v1_champion_on_death_update_leader(Nexus_V1_ChampionPool *pool,
                                             int dead_champion_index);

/* Cycle to the next valid party slot and return the new leader slot, or -1
 * when the pool has no valid next party member. */
int nexus_v1_champion_cycle_leader(Nexus_V1_ChampionPool *pool);

/* Cycle to the previous valid party slot and return the new leader slot, or
 * -1 when the pool has no valid previous party member. */
int nexus_v1_champion_cycle_leader_previous(Nexus_V1_ChampionPool *pool);

/* ── Champion pool binary serialization (Phase 6 save/load) ────────────────
 *
 * Serializes the champion pool (up to 24 storage slots + party + leader state)
 * into a flat binary buffer. Unpacked from buffer on load.
 *
 * Layout (big-endian):
 *   magic(4) + version(4) + champion_count(4) + party_count(4)
 *   + leader_index(4) + leader_index_24(4)
 *   + [champion_count × champion blob]
 *   + [4 × party slot (4 bytes each)]
 *
 * Version 3 uses the previously reserved slot 0 for the offhand.
 * Version 2 champion blob: name_ascii(32) + name_jp(64) + 26 int fields(26×4)
 *                 + inventory(30) + slots(NEXUS_SLOT_COUNT×4)
 *                 + PLRD name indices(6) + TABL codes(6×2)
 *                 + luck, portrait type, row availability and direction(4×4).
 *
 * Source-lock: ReDMCSB LOADSAVE.C F0433/F0434 (DM1 save/load structure),
 *              CHAMPION.C F0309 (champion save format). */

#define NEXUS_CHAMPION_POOL_SAVE_MAGIC  0x4348504EU  /* 'CHPN' */
#define NEXUS_CHAMPION_POOL_SAVE_VERSION 3

/* Translate the first seven Saturn equipment ordinals to host slots. */
int nexus_v1_saturn_equipment_slot(unsigned ordinal);

/* Returns minimum buffer size needed for serialization. */
size_t nexus_v1_champion_pool_serialize_size(const Nexus_V1_ChampionPool *pool);

/* Serialize pool into buf. Returns bytes written, 0 on error. */
size_t nexus_v1_champion_pool_serialize(const Nexus_V1_ChampionPool *pool,
                                         void *buf, size_t bufsize);

/* Deserialize buf into pool. Returns 0 on success, <0 on error. */
int nexus_v1_champion_pool_deserialize(Nexus_V1_ChampionPool *pool,
                                        const void *buf, size_t bufsize);

#endif
