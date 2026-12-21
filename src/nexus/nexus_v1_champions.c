
#include "nexus_v1_champions.h"
#include "nexus_v1_res.h"
#include "nexus_v1_saturn_leader.h"
#include "nexus_v1_inventory.h"
#include <string.h>
#include <stdio.h>
#include <limits.h>

/* Maximum load — DM.BIN 0x029ECC.
 * Base: (strength << 3) + 100 (SHLL2+SHLL at 0x029ED8-0x029EDA, ADD #100).
 * Status flag at champion+88: bit 4 → ×3/4, other → ×7/8.
 * Stamina scaling via subroutine at 0x029F38. */

static int get_stamina_adjusted_value(int value, int current_stamina, int max_stamina) {
    if (max_stamina <= 0) return value;
    if (current_stamina >= max_stamina) return value;
    /* DM.BIN 0x029F38: linear stamina scaling — value * current / max. */
    return (int)((long)value * current_stamina / max_stamina);
}

int nexus_champion_get_maximum_load(const Nexus_V1_Champion *c) {
    int max_load;
    int effective_strength;
    int leg_wounds, other_wounds;

    if (!c) return 100;

    /* Base: (strength << 3) + 100 */
    effective_strength = (c->strength << 3) + 100;

    /* Stamina adjustment — reduces effective strength when stamina is low */
    effective_strength = get_stamina_adjusted_value(
        effective_strength, c->stamina, c->max_stamina);

    max_load = effective_strength;

    /* Status flag penalty — DM.BIN 0x029EF4.
     * Flag bit 4: ×3/4 (-25%). Other flags: ×7/8 (-12.5%). */
    leg_wounds = (c->wounds & NEXUS_WOUND_LEGS) != 0;
    other_wounds = c->wounds & ~NEXUS_WOUND_LEGS;
    if (leg_wounds) {
        max_load -= max_load >> 2;
    }
    if (other_wounds) {
        max_load -= max_load >> 3;
    }

    /* Round to nearest 10 */
    max_load -= max_load % 10;

    if (max_load < 1) max_load = 1;
    return max_load;
}

/* Movement tick rate — DM.BIN 0x02A7FA. Overload offset: -12 (0x02A85C). */
int nexus_champion_get_movement_ticks(const Nexus_V1_Champion *c) {
    int load, max_load;
    if (!c) return 1;

    load = c->load;
    max_load = nexus_champion_get_maximum_load(c);

    if (load > max_load) {  /* BUG0_72: should be >= but DM1 uses > */
        /* Overloaded: return (load * 15 / max_load) - 10
         * Source: CHAMPION.C F0310 lines 1207-1210. */
        int ticks = ((load * 15) / max_load) - 10;
        if (ticks < 1) ticks = 1;
        return ticks;
    }

    return 1;  /* Normal: one tick per step */
}

/* Stamina decrement — DM.BIN 0x029F38 (stamina scaling subroutine). */
void nexus_champion_decrement_stamina(Nexus_V1_Champion *c, int cost) {
    int new_stamina;
    if (!c || !c->alive) return;

    new_stamina = c->stamina - cost;
    c->stamina = new_stamina;
    c->attributes |= NEXUS_ATTR_LOAD_CHANGED | NEXUS_ATTR_STATISTICS;

    if (new_stamina <= 0) {
        /* Champion collapses — take wound damage.
         * Source: CHAMPION.C F0325 lines 2036-2040:
         *   F0321_CHAMPION_AddPendingDamageAndWounds_GetDamage(
         *       champion, (-L0988_i_Stamina) >> 1, ...) */
        c->stamina = 0;
        /* Wound damage = |negative_stamina| / 2 */
        c->health -= ((-new_stamina) >> 1);
        if (c->health <= 0) {
            c->health = 0;
            c->alive = 0;
            c->attributes |= NEXUS_ATTR_DEAD;
        }
    } else if (new_stamina > c->max_stamina) {
        c->stamina = c->max_stamina;
    }
}

/* Recalculate current load from inventory + equipment.
 * Source: CHAMPION.C load update on inventory change.
 *
 * For now: sum of all inventory item weights.
 * Equipment slots also contribute to load.
 * We need the item catalog to look up item weights. */
void nexus_champion_recalc_load(Nexus_V1_Champion *c) {
    int i, total = 0;
    const Nexus_ItemDef *def;
    if (!c) return;

    /* Sum inventory weights */
    for (i = 0; i < 30; i++) {
        /* Inventory is an unsigned on-disc ordinal.  PLRD and persisted
         * champion state use 0xff for an empty slot, so a signedness test
         * (`>= 0`) would admit every empty slot as item 255. */
        if (c->inventory[i] != 0xffU) {
            def = nexus_itemdef_get(c->inventory[i]);
            if (def) total += def->weight;
        }
    }

    /* Sum equipment slot weights */
    for (i = 0; i < NEXUS_SLOT_COUNT; i++) {
        if (c->slots[i] >= 0) {
            def = nexus_itemdef_get(c->slots[i]);
            if (def) total += def->weight;
        }
    }

    c->load = total;
    c->attributes |= NEXUS_ATTR_LOAD_CHANGED;
}
int nexus_v1_champion_pool_recalc_load(Nexus_V1_ChampionPool *pool)
{
    if (!pool || pool->champion_count < 0 ||
        pool->champion_count > NEXUS_MAX_CHAMPIONS || nexus_itemdef_count() <= 0)
        return 0;
    for (int i = 0; i < pool->champion_count; ++i) {
        const Nexus_V1_Champion *c = &pool->champions[i];
        for (int j = 0; j < NEXUS_INVENTORY_SLOTS; ++j)
            if (c->inventory[j] != 0xffU && !nexus_itemdef_get(c->inventory[j]))
                return 0;
        for (int j = 0; j < NEXUS_SLOT_COUNT; ++j)
            if (c->slots[j] < -1 ||
                (c->slots[j] >= 0 && !nexus_itemdef_get(c->slots[j])))
                return 0;
    }
    for (int i = 0; i < pool->champion_count; ++i)
        nexus_champion_recalc_load(&pool->champions[i]);
    return 1;
}

#if defined(FIRESTAFF_NEXUS_TEST_FIXTURE)
static const struct { const char *ascii; const char *jp; int cls; int hp; int sta; int mp; int str; int dex; int wis; int vit; } g_nexus_roster[] = {
    {"Syra",      "\xe3\x82\xb7\xe3\x83\xa9", NEXUS_CLASS_FIGHTER, 70, 55, 15, 55, 40, 25, 50},
    {"Leyla",     "\xe3\x83\xac\xe3\x82\xa4\xe3\x83\xa9", NEXUS_CLASS_WIZARD,  40, 35, 65, 25, 35, 60, 30},
    {"Nabi",      "\xe3\x83\x8a\xe3\x83\x93", NEXUS_CLASS_NINJA,   55, 60, 25, 40, 60, 30, 45},
    {"Gando",     "\xe3\x82\xac\xe3\x83\xb3\xe3\x83\x89", NEXUS_CLASS_PRIEST,  50, 40, 55, 35, 30, 55, 40},
    {"Torham",    "\xe3\x83\x88\xe3\x83\xab\xe3\x83\x8f\xe3\x83\xa0", NEXUS_CLASS_FIGHTER, 65, 50, 20, 50, 45, 28, 48},
    {"Elija",     "\xe3\x82\xa8\xe3\x83\xaa\xe3\x82\xb8\xe3\x83\xa3", NEXUS_CLASS_WIZARD,  38, 30, 70, 22, 32, 65, 28},
    {"Wu Tse",    "\xe3\x82\xa6\xe3\x83\xbc\xe3\x83\x84\xe3\x82\xa7", NEXUS_CLASS_NINJA,   52, 58, 30, 38, 55, 35, 42},
    {"Stamm",     "\xe3\x82\xb9\xe3\x82\xbf\xe3\x83\xa0", NEXUS_CLASS_FIGHTER, 75, 60, 10, 60, 35, 20, 55},
    {"Tiggy",     "Tiggy", NEXUS_CLASS_WIZARD,  32, 35, 70, 24, 42, 66, 32},
    {"Chani",     "Chani", NEXUS_CLASS_PRIEST,  42, 42, 60, 30, 38, 62, 42},
    {"Hissssa",   "Hissssa", NEXUS_CLASS_NINJA, 60, 62, 20, 48, 64, 26, 54},
    {"Daroou",    "Daroou", NEXUS_CLASS_FIGHTER, 78, 58, 12, 66, 32, 22, 58},
    {"Gothmog",   "Gothmog", NEXUS_CLASS_WIZARD, 45, 40, 68, 34, 34, 68, 38},
    {"Mophus",    "Mophus", NEXUS_CLASS_PRIEST, 48, 38, 64, 32, 30, 70, 44},
    {"Alex",      "Alex", NEXUS_CLASS_FIGHTER, 62, 55, 24, 52, 48, 36, 50},
    {"Nabi II",   "Nabi II", NEXUS_CLASS_NINJA, 56, 61, 28, 42, 62, 34, 46},
    {"Linflas",   "Linflas", NEXUS_CLASS_NINJA, 50, 60, 34, 38, 66, 40, 44},
    {"Iaido",     "Iaido", NEXUS_CLASS_FIGHTER, 68, 54, 18, 58, 50, 28, 52},
    {"Boris",     "Boris", NEXUS_CLASS_WIZARD, 44, 38, 72, 28, 36, 72, 36},
    {"Sonja",     "Sonja", NEXUS_CLASS_FIGHTER, 72, 57, 16, 62, 44, 24, 56},
    {"Wuuf",      "Wuuf", NEXUS_CLASS_PRIEST, 46, 46, 58, 34, 42, 58, 48},
    {"Leif",      "Leif", NEXUS_CLASS_FIGHTER, 64, 52, 26, 54, 46, 38, 50},
    {"Azizi",     "Azizi", NEXUS_CLASS_NINJA, 58, 59, 30, 44, 60, 36, 48},
    {"Hawk",      "Hawk", NEXUS_CLASS_FIGHTER, 76, 63, 14, 64, 40, 24, 60},
    {NULL, NULL, 0, 0, 0, 0, 0, 0, 0, 0}
};

void nexus_v1_champions_init(Nexus_V1_ChampionPool *pool) {
    /* The historical 24-name roster is test-fixture data. Production
     * callers must use nexus_v1_champions_init_from_rlowfix(); do not seed a
     * runtime pool from inferred names or stats. */
    if (pool) memset(pool, 0, sizeof(*pool));
}
#endif

/* DMWeb DMNDataFileDecoder.vbs: DecodeRES/PLRD reads 20 records.  Each
 * record is 6 TABL character indices, three BE16 values (health, stamina,
 * mana), twelve attribute bytes, and twenty BE16 equipment values. */
int nexus_v1_champion_set_saturn_name(Nexus_V1_Champion *champion,
    const uint8_t indices[6], const uint8_t *source, size_t source_size)
{
    Nexus_V1_ResDecodeResult resources;
    const Nexus_V1_ResEntry *tabl;
    uint8_t raw[6];
    uint16_t codes[6];
    if (!champion || !indices || !source || source_size > INT_MAX ||
        !nexus_v1_res_decode(source, (int)source_size, &resources) ||
        !(tabl = nexus_v1_res_find(&resources, "TABL", 0)) ||
        tabl->size < 8U + 216U * 2U || memcmp(source + tabl->offset, "TABL", 4))
        return 0;
    memcpy(raw, indices, sizeof(raw));
    for (unsigned i = 0; i < 6U; ++i) {
        const uint8_t *entry;
        if (raw[i] >= 216U) return 0;
        entry = source + tabl->offset + 8U + (size_t)raw[i] * 2U;
        codes[i] = (uint16_t)((uint16_t)entry[0] << 8 | entry[1]);
    }
    memcpy(champion->name_tabl_index, raw, sizeof(raw));
    memcpy(champion->name_tabl_code, codes, sizeof(codes));
    memset(champion->name_ascii, 0, sizeof(champion->name_ascii));
    memset(champion->name_jp, 0, sizeof(champion->name_jp));
    return 1;
}

int nexus_v1_champions_init_from_rlowfix(Nexus_V1_ChampionPool *out_pool,
                                         const uint8_t *source,
                                         size_t source_size) {
    /* Historical labels are retained below only as an audit reference. */
#if 0
    static const char *const ascii[NEXUS_NEXUS_PLRD_CHAMPION_COUNT] = {
        "Alex", "Azizi", "Tika", "Daroou", "Elija", "Gando", "Gothmog",
        "Halk", "Hissssa", "Muramasa", "Leyla", "Sedi", "Godo", "Sonja",
        "Elsia", "Tiggy", "Wu Tse", "Wuuf", "Shadow", "Lord Chaos"
    };
#endif
#if 0
    static const char *const japanese[NEXUS_NEXUS_PLRD_CHAMPION_COUNT] = {
        "\xe3\x82\xa2\xe3\x83\xac\xe3\x83\x83\xe3\x82\xaf\xe3\x82\xb9",
        "\xe3\x82\xa2\xe3\x82\xb8\xe3\x82\xb8", "\xe3\x83\x86\xe3\x82\xa3\xe3\x82\xab",
        "\xe3\x83\x80\xe3\x83\xab\xe3\x83\xbc", "\xe3\x82\xa4\xe3\x83\xa9\xe3\x82\xa4\xe3\x82\xb8\xe3\x83\xa3",
        "\xe3\x82\xac\xe3\x83\xb3\xe3\x83\x89\xe3\x82\xa5", "\xe3\x82\xb4\xe3\x82\xba\xe3\x83\xa2\xe3\x82\xb0",
        "\xe3\x83\x8f\xe3\x83\xab\xe3\x82\xaf", "\xe3\x83\x92\xe3\x83\x83\xe3\x82\xb5\xe3\x83\xbc",
        "\xe3\x83\xa0\xe3\x83\xa9\xe3\x83\x9e\xe3\x82\xb5", "\xe3\x83\xac\xe3\x82\xa4\xe3\x83\xa9",
        "\xe3\x82\xbb\xe3\x83\x87\xe3\x82\xa3\xe3\x83\xbc", "\xe3\x82\xb4\xe3\x83\x89\xe3\x83\xbc",
        "\xe3\x82\xbd\xe3\x83\xb3\xe3\x83\xa4", "\xe3\x82\xa8\xe3\x83\xab\xe3\x82\xb7\xe3\x82\xa2",
        "\xe3\x83\x86\xe3\x82\xa3\xe3\x82\xae\xe3\x83\xbc", "\xe3\x82\xa6\xe3\x83\xbc\xe3\x83\x84\xe3\x82\xa7",
        "\xe3\x82\xa6\xe3\x83\xbc\xe3\x83\x95", "\xe3\x82\xb7\xe3\x83\xa3\xe3\x83\x89\xe3\x82\xa5",
        "\xe3\x83\xad\xe3\x83\xbc"
    };
#endif
    Nexus_V1_ResDecodeResult resources;
    Nexus_V1_ChampionPool candidate;
    Nexus_V1_ChampionPool *pool = &candidate;
    const Nexus_V1_ResEntry *plrd_entry, *tabl_entry;
    size_t plrd, tabl;
    int i;
    if (!out_pool || !source || source_size > INT_MAX ||
        !nexus_v1_res_decode(source, (int)source_size, &resources) ||
        !(plrd_entry = nexus_v1_res_find(&resources, "PLRD", 0)) ||
        !(tabl_entry = nexus_v1_res_find(&resources, "TABL", 0)) ||
        plrd_entry->size < 8U + NEXUS_NEXUS_PLRD_CHAMPION_COUNT * 64U ||
        tabl_entry->size < 8U + 216U * 2U ||
        memcmp(source + plrd_entry->offset, "PLRD", 4U) != 0 ||
        memcmp(source + tabl_entry->offset, "TABL", 4U) != 0) return 0;
    plrd = (size_t)plrd_entry->offset + 8U;
    tabl = tabl_entry->offset;
    memset(pool, 0, sizeof(*pool));
    for (i = 0; i < NEXUS_NEXUS_PLRD_CHAMPION_COUNT; ++i) {
        const uint8_t *r = source + plrd + (size_t)i * 64U;
        Nexus_V1_Champion *c = &pool->champions[i];
        int fighter = r[19], ninja = r[20], priest = r[21], wizard = r[22];
        int j;
        for (j = 0; j < 6; ++j) {
            uint8_t index = r[j];
            const uint8_t *entry;
            if (index >= 216U) return 0;
            entry = source + tabl + 8U + (size_t)index * 2U;
            c->name_tabl_index[j] = index;
            c->name_tabl_code[j] = entry[0] == 0 ? entry[1] :
                (uint16_t)(((uint16_t)entry[0] << 8) | entry[1]);
        }
        /* Keep names empty until the authenticated TEXT/TABL/FONT256
         * presentation route is bound; PLRD retains the raw TABL codes. */
        c->health = c->max_health = ((int)r[6] << 8) | r[7];
        c->stamina = c->max_stamina = ((int)r[8] << 8) | r[9];
        c->mana = c->max_mana = ((int)r[10] << 8) | r[11];
        c->luck = r[12];
        c->strength = r[13]; c->dexterity = r[14]; c->wisdom = r[15];
        c->vitality = r[16]; c->anti_magic = r[17]; c->anti_fire = r[18];
        c->portrait_type = r[23];
        c->fighter_level = fighter; c->ninja_level = ninja;
        c->priest_level = priest; c->wizard_level = wizard;
        c->primary_class = NEXUS_CLASS_FIGHTER;
        if (ninja > fighter && ninja >= priest && ninja >= wizard)
            c->primary_class = NEXUS_CLASS_NINJA;
        else if (priest > fighter && priest >= wizard)
            c->primary_class = NEXUS_CLASS_PRIEST;
        else if (wizard > fighter)
            c->primary_class = NEXUS_CLASS_WIZARD;
        /* PLRD carries the authenticated statistics and equipment words
         * above, but not provisions, gold, or a live/dead flag.  The old
         * parser copied the DM1 starting value 1500 into food/water; that
         * was synthetic Nexus state.  Leave those runtime fields at their
         * zeroed/unknown value until the Saturn new-game/save consumer is
         * source-bound.  `alive` remains a menu-availability state only so
         * the real PLRD rows can be navigated without claiming a save value.
         */
        c->food = 0;
        c->water = 0;
        c->gold = 0;
        /* PLRD has no live/dead field.  Keep runtime liveness unknown;
         * startup navigation uses the separate source-row receipt. */
        c->alive = 0;
        c->roster_row_available = 1;
        /* FUN_0603b014 stores the PLRD ordinal at runtime +0x32,
         * then calls FUN_060355c4 to upload that slot's FACE.BIN portrait.
         * The face loader indexes the FACE.BIN offset table by this byte. */
        c->portrait_index = i;
        for (j = 0; j < 30; ++j) c->inventory[j] = 0xffU;
        for (j = 0; j < NEXUS_SLOT_COUNT; ++j) c->slots[j] = -1;
        /* Preserve the final three PLRD words in host inventory storage
         * without assigning them equipment semantics. */
        for (j = 0; j < (64 - 24) / 4; ++j) {
            uint16_t item = (uint16_t)(((uint16_t)r[24U + 4U * (unsigned)j] << 8) |
                                       r[25U + 4U * (unsigned)j]);
            int slot = nexus_v1_saturn_equipment_slot((unsigned)j);
            if (slot >= 0) c->slots[slot] = item == 0xffffU ? -1 : (int)item;
            else if (item <= 0xfeU) c->inventory[j - 7] = (uint8_t)item;
        }
        c->load = 0; c->max_load = nexus_champion_get_maximum_load(c);
        c->attributes = NEXUS_ATTR_STATISTICS;
    }
    pool->champion_count = NEXUS_NEXUS_PLRD_CHAMPION_COUNT;
    pool->party_count = 0; pool->leader_index = -1;
    *out_pool = candidate;
    return 1;
}

int nexus_v1_saturn_equipment_slot(unsigned ordinal)
{
    static const int slots[] = {
        NEXUS_SLOT_WEAPON, NEXUS_SLOT_OFFHAND, NEXUS_SLOT_TORSO,
        NEXUS_SLOT_FEET, NEXUS_SLOT_HANDS, NEXUS_SLOT_SHIELD, NEXUS_SLOT_LEGS
    };
    return ordinal < sizeof(slots) / sizeof(slots[0]) ? slots[ordinal] : -1;
}

int nexus_v1_champion_recruit(Nexus_V1_ChampionPool *pool, int mirror_index) {
    int i;
    if (!pool || mirror_index < 0 || mirror_index >= pool->champion_count) return -1;
    if (!pool->champions[mirror_index].roster_row_available) return -1;
    if (pool->party_count >= NEXUS_MAX_PARTY) return -1;
    /* Check not already in party */
    for (i = 0; i < pool->party_count; i++)
        if (pool->party[i] == mirror_index) return -1;
    pool->party[pool->party_count++] = mirror_index;
    if (pool->party_count == 1) pool->leader_index = 0;
    if (pool->debug_enabled) {
        printf("Nexus: recruited %s (%s)\n",
               pool->champions[mirror_index].name_ascii,
               pool->champions[mirror_index].name_jp);
    }
    return pool->party_count - 1;
}

int nexus_v1_champion_party_renderable(const Nexus_V1_ChampionPool *pool) {
    int slot, previous;
    if (!pool || pool->party_count <= 0 ||
        pool->party_count > NEXUS_MAX_PARTY || pool->champion_count <= 0 ||
        pool->champion_count > NEXUS_MAX_CHAMPIONS || pool->leader_index < 0 ||
        pool->leader_index >= pool->party_count) return 0;
    for (slot = 0; slot < pool->party_count; ++slot) {
        int index = pool->party[slot];
        if (index < 0 || index >= pool->champion_count ||
            (!pool->champions[index].roster_row_available &&
             !pool->champions[index].alive)) return 0;
        for (previous = 0; previous < slot; ++previous)
            if (pool->party[previous] == index) return 0;
    }
    return 1;
}

int nexus_v1_champion_activate_new_game_party(Nexus_V1_ChampionPool *pool) {
    int slot, previous;
    if (!pool || pool->compatibility_fixture || pool->party_count <= 0 ||
        pool->party_count > NEXUS_MAX_PARTY || pool->champion_count <= 0 ||
        pool->champion_count > NEXUS_MAX_CHAMPIONS || pool->leader_index < 0 ||
        pool->leader_index >= pool->party_count) return 0;
    /* Validate the whole selection before changing any host state. The
     * retail initializer copies PLRD health into runtime current/max health.
     * The leader selector tests runtime current health for zero. */
    for (slot = 0; slot < pool->party_count; ++slot) {
        int index = pool->party[slot];
        const Nexus_V1_Champion *c;
        if (index < 0 || index >= pool->champion_count) return 0;
        c = &pool->champions[index];
        if (!c->roster_row_available || c->health < 0 ||
            c->health != c->max_health) return 0;
        for (previous = 0; previous < slot; ++previous)
            if (pool->party[previous] == index) return 0;
    }
    for (slot = 0; slot < pool->party_count; ++slot) {
        Nexus_V1_Champion *c = &pool->champions[pool->party[slot]];
        c->alive = c->health != 0;
    }
    return 1;
}

int nexus_v1_champion_in_party(const Nexus_V1_ChampionPool *pool,
                               int champion_index) {
    int i;
    if (!pool || champion_index < 0) {
        return 0;
    }
    for (i = 0; i < pool->party_count; ++i) {
        if (pool->party[i] == champion_index) {
            return 1;
        }
    }
    return 0;
}

int nexus_v1_champion_next_selectable(const Nexus_V1_ChampionPool *pool,
                                      int start,
                                      int step) {
    int i;
    int count;
    if (!pool || pool->champion_count <= 0) {
        return 0;
    }
    count = pool->champion_count;
    if (start < 0 || start >= count) {
        start = 0;
    }
    step = step < 0 ? -1 : 1;
    for (i = 0; i < count; ++i) {
        int idx = (start + step * i + count * 2) % count;
        if (!nexus_v1_champion_in_party(pool, idx)) {
            return idx;
        }
    }
    return start;
}

int nexus_v1_champion_recruit_and_advance(Nexus_V1_ChampionPool *pool,
                                          int champion_index,
                                          int *out_next_cursor) {
    int recruited;
    if (out_next_cursor) {
        *out_next_cursor = champion_index;
    }
    if (!pool) {
        return -1;
    }
    recruited = nexus_v1_champion_recruit(pool, champion_index);
    if (recruited < 0) {
        return -1;
    }
    if (out_next_cursor && pool->party_count < NEXUS_MAX_PARTY) {
        *out_next_cursor = nexus_v1_champion_next_selectable(
            pool,
            champion_index + 1,
            1);
    }
    return recruited;
}

int nexus_v1_champion_unrecruit_last(Nexus_V1_ChampionPool *pool) {
    int mirror_index;

    if (!pool || pool->party_count <= 0) {
        return -1;
    }
    mirror_index = pool->party[pool->party_count - 1];
    pool->party[pool->party_count - 1] = -1;
    --pool->party_count;
    if (pool->party_count == 0) {
        pool->leader_index = -1;
    } else if (pool->leader_index >= pool->party_count) {
        pool->leader_index = 0;
    }
    return mirror_index;
}

int nexus_v1_champion_resurrect(Nexus_V1_ChampionPool *pool, int party_slot) {
    int idx;
    if (!pool || party_slot < 0 || party_slot >= pool->party_count) return -1;
    idx = pool->party[party_slot];
    if (idx < 0 || pool->champions[idx].alive) return -1;
    pool->champions[idx].alive = 1;
    pool->champions[idx].health = pool->champions[idx].max_health / 4;
    pool->champions[idx].stamina = pool->champions[idx].max_stamina / 4;
    return 0;
}

/* ═══════════════════════════════════════════════════════════════════
 * Champion death semantics: auto-leader promotion.
 * Source: ReDMCSB CHAMPION.C F0319_CHAMPION_Kill lines ~1662-1679.
 *
 * When a champion dies, the engine first scans the party for any still-living
 * champion. If the killed champion was the current party leader, leadership
 * is transferred to the first living party member (lowest party slot).
 * If no living party member remains, the leader index is left as-is; the
 * upper-layer total-party-death check (G0303_B_PartyDead) handles game over.
 *
 * Returns the new leader_index (party slot, 0..NEXUS_MAX_PARTY-1) or -1
 * when there is no living successor.
 * ═══════════════════════════════════════════════════════════════════ */
int nexus_v1_champion_on_death_update_leader(Nexus_V1_ChampionPool *pool,
                                             int dead_champion_index) {
    int i;
    int dead_party_slot = -1;
    int successor = -1;

    if (!pool || pool->party_count <= 0) return -1;
    if (dead_champion_index < 0 || dead_champion_index >= pool->champion_count)
        return -1;

    /* Find the dead champion's party slot and verify it was the leader. */
    for (i = 0; i < pool->party_count; i++) {
        if (pool->party[i] == dead_champion_index) {
            dead_party_slot = i;
            break;
        }
    }
    if (dead_party_slot < 0) return -1;          /* not in party */
    if (dead_party_slot != pool->leader_index) return pool->leader_index;

    /* Search party order for the first living champion. */
    for (i = 0; i < pool->party_count; i++) {
        int ci = pool->party[i];
        if (ci >= 0 && ci < pool->champion_count && pool->champions[ci].alive) {
            successor = i;
            break;
        }
    }

    if (successor >= 0) {
        pool->leader_index = successor;
        if (pool->debug_enabled) {
            printf("Nexus: leader %s died; promoted %s to party leader (slot %d)\n",
                   pool->champions[dead_champion_index].name_ascii,
                   pool->champions[pool->party[successor]].name_ascii,
                   successor);
        }
        return successor;
    }

    /* No living successor — leave leader_index pointing at the dead leader;
     * the total-party-death path will set game_over. */
    return -1;
}

static int nexus_v1_champion_cycle_leader_direction(
    Nexus_V1_ChampionPool *pool, int direction) {
    int offset;
    if (!pool || pool->party_count < 2 ||
        pool->party_count > NEXUS_MAX_PARTY || pool->leader_index < 0 ||
        pool->leader_index >= pool->party_count || pool->champion_count <= 0 ||
        pool->champion_count > NEXUS_MAX_CHAMPIONS) {
        return -1;
    }
    {
        uint32_t health[NEXUS_MAX_PARTY];
        int slot, source_rows = 1, selected;
        for (slot = 0; slot < pool->party_count; ++slot) {
            int index = pool->party[slot];
            if (index < 0 || index >= pool->champion_count ||
                !pool->champions[index].roster_row_available) {
                source_rows = 0;
                break;
            }
            health[slot] = (uint32_t)pool->champions[index].health;
        }
        if (source_rows) {
            selected = nexus_v1_saturn_leader_select(health,
                (size_t)pool->party_count, (unsigned)pool->leader_index, direction < 0);
            if (selected < 0 || selected == pool->leader_index) return -1;
            pool->leader_index = selected;
            return selected;
        }
    }
    for (offset = 1; offset < pool->party_count; ++offset) {
        int next = (pool->leader_index + direction * offset +
                    pool->party_count * 2) % pool->party_count;
        int champion_index = pool->party[next];
        if (champion_index >= 0 && champion_index < pool->champion_count &&
            (pool->champions[champion_index].alive ||
             (pool->champions[champion_index].roster_row_available &&
              pool->champions[champion_index].health > 0 &&
              !(pool->champions[champion_index].attributes &
                NEXUS_ATTR_DEAD)))) {
            pool->leader_index = next;
            return next;
        }
    }
    return -1;
}

int nexus_v1_champion_cycle_leader(Nexus_V1_ChampionPool *pool) {
    return nexus_v1_champion_cycle_leader_direction(pool, 1);
}

int nexus_v1_champion_cycle_leader_previous(Nexus_V1_ChampionPool *pool) {
    return nexus_v1_champion_cycle_leader_direction(pool, -1);
}

/* ═══════════════════════════════════════════════════════════════════
 * Champion pool binary serialization (Phase 6 save/load)
 * Source-lock: ReDMCSB LOADSAVE.C F0433/F0434 (DM1 save/load structure),
 *              CHAMPION.C F0309 (champion save format).
 * ═══════════════════════════════════════════════════════════════════ */

/* Helper: write a 32-bit big-endian value and advance pointer */
static uint8_t *wr32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)(v & 0xFF);
    return p + 4;
}

/* Helper: read a 32-bit big-endian value and advance pointer */
static const uint8_t *rd32(const uint8_t *p, uint32_t *out) {
    *out = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
    return p + 4;
}

/* Calculate champion blob size.
 * Matches ReDMCSB CHAMPION.C F0309 save structure:
 *   name_ascii(32) + name_jp(64) + 26 int fields + inventory(30) + slots(11×4)
 *   = 32 + 64 + 26×4 + 30 + 44 = 274 bytes
 * The 26 int fields are: primary_class, health, max_health, stamina,
 * max_stamina, mana, max_mana, strength, dexterity, wisdom, vitality,
 * anti_magic, anti_fire, fighter_level, ninja_level, priest_level,
 * wizard_level, food, water, alive, portrait_index, load, max_load,
 * wounds, attributes, gold. */
static size_t champion_blob_size(void) {
    return 32 + 64 + (26 * 4) + 30 + (NEXUS_SLOT_COUNT * 4) + 6 + 6 * 2 + 4 * 4;
}

size_t nexus_v1_champion_pool_serialize_size(const Nexus_V1_ChampionPool *pool) {
    if (!pool || pool->champion_count < 0 ||
        pool->champion_count > NEXUS_MAX_CHAMPIONS ||
        pool->party_count < 0 || pool->party_count > NEXUS_MAX_PARTY)
        return 0;
    /* Header: magic(4) + version(4) + champion_count(4) + party_count(4)
     *         + leader_index(4) + leader_index_24(4) = 24 bytes
     * (version is stored as uint32_t by the serialize path; see the
     * wr32 call sequence in nexus_v1_champion_pool_serialize.) */
    size_t n = 4 + 4 + 4 + 4 + 4 + 4;
    n += (size_t)pool->champion_count * champion_blob_size();
    n += (size_t)NEXUS_MAX_PARTY * 4;  /* party slots */
    return n;
}

size_t nexus_v1_champion_pool_serialize(const Nexus_V1_ChampionPool *pool,
                                         void *buf, size_t bufsize) {
    uint8_t *p = (uint8_t *)buf;
    int i, j;

    if (!pool || !buf) return 0;
    size_t needed = nexus_v1_champion_pool_serialize_size(pool);
    if (!needed || bufsize < needed) return 0;

    /* Pool header */
    p = wr32(p, NEXUS_CHAMPION_POOL_SAVE_MAGIC);
    p = wr32(p, (uint32_t)NEXUS_CHAMPION_POOL_SAVE_VERSION);
    p = wr32(p, (uint32_t)pool->champion_count);
    p = wr32(p, (uint32_t)pool->party_count);
    p = wr32(p, (uint32_t)pool->leader_index);
    /* leader_index_24 is the leader's champion index in the 0-23 range
     * (same as leader_index for our pool which stores indices directly) */
    p = wr32(p, (uint32_t)pool->leader_index);

    /* Champions */
    for (i = 0; i < pool->champion_count && i < NEXUS_MAX_CHAMPIONS; i++) {
        const Nexus_V1_Champion *c = &pool->champions[i];
        /* name_ascii(32) */
        memset(p, 0, 32);
        if (c->name_ascii[0]) strncpy((char *)p, c->name_ascii, 31);
        p += 32;
        /* name_jp(64) */
        memset(p, 0, 64);
        if (c->name_jp[0]) strncpy((char *)p, c->name_jp, 63);
        p += 64;
        /* All int scalar fields */
        p = wr32(p, (uint32_t)c->primary_class);
        p = wr32(p, (uint32_t)c->health);
        p = wr32(p, (uint32_t)c->max_health);
        p = wr32(p, (uint32_t)c->stamina);
        p = wr32(p, (uint32_t)c->max_stamina);
        p = wr32(p, (uint32_t)c->mana);
        p = wr32(p, (uint32_t)c->max_mana);
        p = wr32(p, (uint32_t)c->strength);
        p = wr32(p, (uint32_t)c->dexterity);
        p = wr32(p, (uint32_t)c->wisdom);
        p = wr32(p, (uint32_t)c->vitality);
        p = wr32(p, (uint32_t)c->anti_magic);
        p = wr32(p, (uint32_t)c->anti_fire);
        p = wr32(p, (uint32_t)c->fighter_level);
        p = wr32(p, (uint32_t)c->ninja_level);
        p = wr32(p, (uint32_t)c->priest_level);
        p = wr32(p, (uint32_t)c->wizard_level);
        p = wr32(p, (uint32_t)c->food);
        p = wr32(p, (uint32_t)c->water);
        p = wr32(p, (uint32_t)c->alive);
        p = wr32(p, (uint32_t)c->portrait_index);
        p = wr32(p, (uint32_t)c->load);
        p = wr32(p, (uint32_t)c->max_load);
        p = wr32(p, (uint32_t)c->wounds);
        p = wr32(p, (uint32_t)c->attributes);
        p = wr32(p, (uint32_t)c->gold);
        /* inventory(30) */
        for (j = 0; j < 30; j++)
            *p++ = c->inventory[j];
        /* equipment slots(9×4) */
        for (j = 0; j < NEXUS_SLOT_COUNT; j++)
            p = wr32(p, (uint32_t)c->slots[j]);
        /* Preserve the source-backed PLRD references used by the HUD. */
        for (j = 0; j < 6; j++) *p++ = c->name_tabl_index[j];
        for (j = 0; j < 6; j++) {
            *p++ = (uint8_t)(c->name_tabl_code[j] >> 8);
            *p++ = (uint8_t)c->name_tabl_code[j];
        }
        p = wr32(p, (uint32_t)c->luck);
        p = wr32(p, (uint32_t)c->portrait_type);
        p = wr32(p, (uint32_t)c->roster_row_available);
        p = wr32(p, (uint32_t)c->direction);
    }

    /* Party slots (always 4 entries, -1 = empty) */
    for (i = 0; i < NEXUS_MAX_PARTY; i++) {
        uint32_t slot_val = (i < pool->party_count) ? (uint32_t)pool->party[i] : 0xFFFFFFFFU;
        p = wr32(p, slot_val);
    }

    return (size_t)(p - (uint8_t *)buf);
}

int nexus_v1_champion_pool_deserialize(Nexus_V1_ChampionPool *pool,
                                        const void *buf, size_t bufsize) {
    const uint8_t *p = (const uint8_t *)buf;
    uint32_t magic, version;
    int i, j;

    if (!pool || !buf || bufsize < 32) return -1;

    /* Save data is not the isolated ASCII compatibility fixture.  Clear the
     * non-serialized marker before accepting any rows so a caller cannot
     * reuse a fixture pool and accidentally expose host labels. */
    pool->compatibility_fixture = 0;

    /* Magic + version */
    p = rd32(p, &magic);
    p = rd32(p, &version);
    if (magic != NEXUS_CHAMPION_POOL_SAVE_MAGIC) return -2;
    if (version != 1 && version != 2 && version != NEXUS_CHAMPION_POOL_SAVE_VERSION) return -3;

    /* Pool header */
    p = rd32(p, (uint32_t *)&pool->champion_count);
    p = rd32(p, (uint32_t *)&pool->party_count);
    p = rd32(p, (uint32_t *)&pool->leader_index);
    { uint32_t li24; p = rd32(p, &li24); (void)li24; } /* skip leader_index_24 */

    if (pool->champion_count < 0 || pool->champion_count > NEXUS_MAX_CHAMPIONS ||
        pool->party_count < 0 || pool->party_count > NEXUS_MAX_PARTY) return -1;

    {
        const uint8_t *end = (const uint8_t *)buf + bufsize;
        size_t per_champion = 32 + 64 + 26 * 4 + 30 + NEXUS_SLOT_COUNT * 4;
        if (version >= 2) per_champion += 6 + 6 * 2 + 4 * 4;
        size_t needed = 24 + (size_t)pool->champion_count * per_champion +
                        NEXUS_MAX_PARTY * 4;
        if (needed > bufsize) return -1;
        (void)end;
    }

    /* Champions */
    for (i = 0; i < pool->champion_count && i < NEXUS_MAX_CHAMPIONS; i++) {
        Nexus_V1_Champion *c = &pool->champions[i];
        /* name_ascii(32) */
        memset(c->name_ascii, 0, sizeof(c->name_ascii));
        memcpy(c->name_ascii, p, 32);
        p += 32;
        /* name_jp(64) */
        memset(c->name_jp, 0, sizeof(c->name_jp));
        memcpy(c->name_jp, p, 64);
        p += 64;
        /* All int scalar fields */
        p = rd32(p, (uint32_t *)&c->primary_class);
        p = rd32(p, (uint32_t *)&c->health);
        p = rd32(p, (uint32_t *)&c->max_health);
        p = rd32(p, (uint32_t *)&c->stamina);
        p = rd32(p, (uint32_t *)&c->max_stamina);
        p = rd32(p, (uint32_t *)&c->mana);
        p = rd32(p, (uint32_t *)&c->max_mana);
        p = rd32(p, (uint32_t *)&c->strength);
        p = rd32(p, (uint32_t *)&c->dexterity);
        p = rd32(p, (uint32_t *)&c->wisdom);
        p = rd32(p, (uint32_t *)&c->vitality);
        p = rd32(p, (uint32_t *)&c->anti_magic);
        p = rd32(p, (uint32_t *)&c->anti_fire);
        p = rd32(p, (uint32_t *)&c->fighter_level);
        p = rd32(p, (uint32_t *)&c->ninja_level);
        p = rd32(p, (uint32_t *)&c->priest_level);
        p = rd32(p, (uint32_t *)&c->wizard_level);
        p = rd32(p, (uint32_t *)&c->food);
        p = rd32(p, (uint32_t *)&c->water);
        p = rd32(p, (uint32_t *)&c->alive);
        p = rd32(p, (uint32_t *)&c->portrait_index);
        p = rd32(p, (uint32_t *)&c->load);
        p = rd32(p, (uint32_t *)&c->max_load);
        p = rd32(p, (uint32_t *)&c->wounds);
        p = rd32(p, (uint32_t *)&c->attributes);
        p = rd32(p, (uint32_t *)&c->gold);
        /* inventory(30) */
        for (j = 0; j < 30; j++)
            c->inventory[j] = (int8_t)*p++;
        /* Older saves reserve slot 0 and have no offhand. */
        for (j = 0; j < NEXUS_SLOT_COUNT; j++)
            p = rd32(p, (uint32_t *)&c->slots[j]);
        if (version < 3) c->slots[NEXUS_SLOT_OFFHAND] = -1;
        memset(c->name_tabl_index, 0, sizeof(c->name_tabl_index));
        memset(c->name_tabl_code, 0, sizeof(c->name_tabl_code));
        c->luck = 0;
        c->portrait_type = -1;
        c->roster_row_available = 0;
        c->direction = 0;
        if (version >= 2) {
            for (j = 0; j < 6; j++) c->name_tabl_index[j] = *p++;
            for (j = 0; j < 6; j++) {
                c->name_tabl_code[j] = (uint16_t)((uint16_t)p[0] << 8 | p[1]);
                p += 2;
            }
            p = rd32(p, (uint32_t *)&c->luck);
            p = rd32(p, (uint32_t *)&c->portrait_type);
            p = rd32(p, (uint32_t *)&c->roster_row_available);
            p = rd32(p, (uint32_t *)&c->direction);
        }
    }

    /* Party slots */
    for (i = 0; i < NEXUS_MAX_PARTY; i++) {
        uint32_t slot_val;
        p = rd32(p, &slot_val);
        pool->party[i] = (slot_val == 0xFFFFFFFFU) ? -1 : (int)slot_val;
    }

    return 0;
}



/* ═══════════════════════════════════════════════════════════════════
 * Vi Altar Rebirth (F0283_CHAMPION_ViAltarRebirth)
 * Source: ReDMCSB REVIVE.C F0283 lines 902-950, champ_death.md.
 *
 * Vi Altar resurrection is a special dungeon mechanic that permanently
 * reduces champion maximum health (~1/6 reduction). Used for special
 * dungeon events like the VIP altar. Unlike mirror resurrect which
 * fully restores at a mirror square, Vi Altar only restores health
 * to half and permanently reduces the maximum.
 *
 * Steps:
 *   1. Find an empty cell for the champion if the current cell is occupied
 *   2. Clear all slots (all versions) — equipment removed from all slots
 *   3. Set health = new_max / 2
 *   4. new_max = max(25, new_max - new_max/64 - 1)
 *   5. Update direction to match party direction
 *   6. Trigger UI redraw for spell area and champion state
 * ═══════════════════════════════════════════════════════════════════ */

static int get_max_health_int(int a, int b) { return a > b ? a : b; }

int nexus_v1_champion_vi_altar_rebirth(Nexus_V1_Champion *c, int party_direction) {
    int new_max, current_after;

    if (!c) return -1;

    /* Move to an empty adjacent cell if current cell is occupied.
     * Source: REVIVE.C F0283 lines 909-914:
     *   "if (F0285_CHAMPION_GetIndexInCell(L0832_ps_Champion->Cell) != CM1_CHAMPION_NONE)"
     *   The cell logic is dungeon-internal; in Firestaff Nexus the party
     *   handles cell assignment. No-op here — cell management is at the
     *   engine level. We just ensure the champion is alive. */
    (void)0;

    /* Clear all slots — equipment removed.
     * Source: REVIVE.C F0283 lines 927-930 (MEDIA720 variant). */
    c->slots[NEXUS_SLOT_WEAPON]  = -1;
    c->slots[NEXUS_SLOT_HEAD]    = -1;
    c->slots[NEXUS_SLOT_TORSO]  = -1;
    c->slots[NEXUS_SLOT_LEGS]   = -1;
    c->slots[NEXUS_SLOT_FEET]   = -1;
    c->slots[NEXUS_SLOT_HANDS]  = -1;
    c->slots[NEXUS_SLOT_SHIELD] = -1;
    c->slots[NEXUS_SLOT_AMULET] = -1;
    /* Load is cleared */
    c->load = 0;

    /* Calculate new maximum health:
     *   new_max = max(25, max_health - max_health/64 - 1)
     * Source: REVIVE.C F0283 line 933:
     *   F0025_MAIN_GetMaximumValue(25, AL0831_ui_MaximumHealth
     *       - (AL0831_ui_MaximumHealth >> 6) - 1) */
    new_max = c->max_health - (c->max_health >> 6) - 1;
    new_max = get_max_health_int(25, new_max);
    c->max_health = new_max;

    /* Current health = new_max / 2.
     * Source: REVIVE.C F0283 line 934:
     *   L0832_ps_Champion->CurrentHealth = (L0832_ps_Champion->MaximumHealth = ...) >> 1 */
    current_after = new_max >> 1;
    c->health = current_after;

    /* Set champion alive and facing party direction.
     * Source: REVIVE.C F0283 lines 936-939. */
    c->alive = 1;
    c->direction = party_direction;

    /* Mark UI attributes dirty — spell area + status box redraw needed.
     * MASK0x8000_ACTION_HAND | MASK0x1000_STATUS_BOX | MASK0x0400_ICON.
     * Source: REVIVE.C F0283 line 940. */
    c->attributes |= NEXUS_ATTR_LOAD_CHANGED | NEXUS_ATTR_STATISTICS;

    return 0;
}
