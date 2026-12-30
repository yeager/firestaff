/*
 * test_memory_tick_orchestrator_f0303_skill_query_pc34_compat.c
 *
 * Locks the M10 orchestrator skill-level bridge used by CMD_CAST_SPELL.
 * ReDMCSB MENU.C/F0412 and F0407 call CHAMPION.C F0303 for spell/action
 * skill levels; this test ensures M10 does not fall back to raw
 * ChampionState_Compat.skillLevels[] for hidden spell skills.
 */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "dm1_v1_skill_experience_pc34_compat.h"
#include "dm1_v1_spell_casting_pc34_compat.h"
#include "firestaff/dm1/v1/G0492_pc34_compat.h"
#include "firestaff/dm1/v1/G0493_pc34_compat.h"
#include "memory_combat_pc34_compat.h"
#include "memory_door_action_pc34_compat.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned short make_thing(int type, int index) {
    return (unsigned short)(((type & 0x0f) << 10) | (index & 0x03ff));
}

static __attribute__((unused)) unsigned short read_u16_le_for_test(const unsigned char* raw) {
    return (unsigned short)(raw[0] | ((unsigned short)raw[1] << 8));
}

static void write_u16_le_for_test(unsigned char* raw, unsigned short value) {
    raw[0] = (unsigned char)(value & 0xFFu);
    raw[1] = (unsigned char)((value >> 8) & 0xFFu);
}

static void init_world(struct GameWorld_Compat* world,
                       struct DungeonThings_Compat* things,
                       struct DungeonWeapon_Compat* weapons,
                       struct DungeonJunk_Compat* junks) {
    struct ChampionState_Compat* champion;
    memset(world, 0, sizeof(*world));
    memset(things, 0, sizeof(*things));
    memset(weapons, 0, sizeof(struct DungeonWeapon_Compat) * 2);
    memset(junks, 0, sizeof(struct DungeonJunk_Compat) * 2);

    world->things = things;
    world->party.championCount = 1;
    world->party.activeChampionIndex = 0;
    champion = &world->party.champions[0];
    champion->present = 1;
    for (int i = 0; i < CHAMPION_SLOT_COUNT; ++i) {
        champion->inventory[i] = THING_NONE;
    }

    weapons[0].type = 45; /* Complete Firestaff pool subtype, not icon28. */
    weapons[1].type = 42;
    junks[0].type = 41;
    junks[1].type = 37;

    things->weapons = weapons;
    things->weaponCount = 2;
    things->junks = junks;
    things->junkCount = 2;
}

/* PANEL.C F0337:373-386 reads native C05 identities even for held
 * non-torches before F0231 obtains the creature's light-dependent difficulty.
 * Bind only fixtures that intentionally execute live combat; malformed-hand
 * and early-rejection fixtures must retain their independent preconditions. */
static void bind_native_action_weapon_for_test(struct DungeonThings_Compat* things,
                                               unsigned char rawWeapons[8]) {
    int i;
    assert(things && things->weapons && things->weaponCount == 2);
    things->weapons[0].next = THING_ENDOFLIST;
    for (i = 0; i < 2; ++i) {
        const struct DungeonWeapon_Compat* weapon = &things->weapons[i];
        unsigned short bits = (unsigned short)((weapon->type & 0x7f) |
            ((weapon->doNotDiscard & 1) << 7) | ((weapon->cursed & 1) << 8) |
            ((weapon->poisoned & 1) << 9) | ((weapon->chargeCount & 15) << 10) |
            ((weapon->broken & 1) << 14) | ((weapon->lit & 1) << 15));
        write_u16_le_for_test(rawWeapons + i * 4, weapon->next);
        write_u16_le_for_test(rawWeapons + i * 4 + 2, bits);
    }
    things->loaded = 1;
    things->thingCounts[THING_TYPE_WEAPON] = 2;
    things->rawThingData[THING_TYPE_WEAPON] = rawWeapons;
}

/* Bind only tests that require native F0303 equipment modifiers. Other
 * init_world callers retain their loaded=0 early-rejection preconditions. */
static void bind_f0303_modifier_equipment_for_test(
    struct DungeonThings_Compat* things,
    unsigned char rawWeapons[8], unsigned char rawJunks[8]) {
    static const unsigned char weaponTypes[2] = {45, 42};
    static const unsigned char junkTypes[2] = {41, 37};
    int i;
    memset(rawWeapons, 0, 8);
    memset(rawJunks, 0, 8);
    for (i = 0; i < 2; ++i) {
        things->weapons[i].type = weaponTypes[i];
        things->junks[i].type = junkTypes[i];
        things->weapons[i].next = things->junks[i].next = THING_ENDOFLIST;
        write_u16_le_for_test(rawWeapons + i * 4, THING_ENDOFLIST);
        write_u16_le_for_test(rawJunks + i * 4, THING_ENDOFLIST);
        rawWeapons[i * 4 + 2] = weaponTypes[i];
        rawJunks[i * 4 + 2] = junkTypes[i];
    }
    things->loaded = 1;
    things->thingCounts[THING_TYPE_WEAPON] = 2;
    things->thingCounts[THING_TYPE_JUNK] = 2;
    things->rawThingData[THING_TYPE_WEAPON] = rawWeapons;
    things->rawThingData[THING_TYPE_JUNK] = rawJunks;
}

static void make_spell_caster(struct GameWorld_Compat* world, int skillIndex) {
    int baseSkillIndex;
    if (!world) return;
    world->party.champions[0].hp.current = 100;
    world->party.champions[0].hp.maximum = 100;
    world->party.champions[0].mana.current = 100;
    world->party.champions[0].mana.maximum = 100;
    world->party.champions[0].attributes[CHAMPION_ATTR_WISDOM] = 60;
    if (skillIndex >= 0 && skillIndex < LIFECYCLE_SKILL_COUNT) {
        /* F0303 averages a sub-skill with its owning base skill.  Give the
         * success-path fixture level 5 in both fields (8000 XP) instead of
         * creating an impossible raw-subskill-only caster. */
        world->lifecycle.champions[0].skills20[skillIndex].experience = 8000;
        baseSkillIndex = dm1_skill_get_base_index(skillIndex);
        if (baseSkillIndex >= 0 && baseSkillIndex < LIFECYCLE_SKILL_COUNT) {
            world->lifecycle.champions[0]
                .skills20[baseSkillIndex].experience = 8000;
        }
    }
}

static void test_orch_f0303_inventory_and_rest_query(void) {
    unsigned char rawWeapons[8] = {0}, rawJunks[8] = {0};
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct ChampionState_Compat* champion;

    init_world(&world, &things, weapons, junks);
    bind_f0303_modifier_equipment_for_test(&things, rawWeapons, rawJunks);
    champion = &world.party.champions[0];
    champion->inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    champion->inventory[CHAMPION_SLOT_NECK] =
        make_thing(THING_TYPE_JUNK, 0);
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_WIZARD].experience = 500;

    assert(F0888_ORCH_GetChampionF0303SkillLevel_Compat(
        &world, 0, DM1_SKILL_IDX_WIZARD) == 5);

    world.partyIsResting = 1;
    assert(F0888_ORCH_GetChampionF0303SkillLevel_Compat(
        &world, 0, DM1_SKILL_IDX_WIZARD) == 1);
    world.partyIsResting = 0;
    world.lifecycle.rest.isResting = 1;
    assert(F0888_ORCH_GetChampionF0303SkillLevel_Compat(
        &world, 0, DM1_SKILL_IDX_WIZARD) == 1);
}

static void test_orch_f0303_hidden_heal_query(void) {
    unsigned char rawWeapons[8], rawJunks[8];
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct ChampionState_Compat* champion;

    init_world(&world, &things, weapons, junks);
    bind_f0303_modifier_equipment_for_test(&things, rawWeapons, rawJunks);
    champion = &world.party.champions[0];
    champion->inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 1);
    champion->inventory[CHAMPION_SLOT_NECK] =
        make_thing(THING_TYPE_JUNK, 1);
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_PRIEST].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_HEAL].experience = 500;

    assert(F0888_ORCH_GetChampionF0303SkillLevel_Compat(
        &world, 0, DM1_SKILL_IDX_HEAL) == 3);
}

static void test_orch_projectile_spell_uses_hidden_skill_query_value(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct ChampionState_Compat* champion;
    struct SpellDefinition_Compat spell;
    struct SpellEffect_Compat effect;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int skillLevel;
    (void)skillLevel;
    int sawSpellEffect;
    (void)sawSpellEffect;
    int spellXp;
    (void)spellXp;
    int i;

    init_world(&world, &things, weapons, junks);
    champion = &world.party.champions[0];
    champion->hp.current = 100;
    champion->mana.current = 100;
    champion->mana.maximum = 24;
    champion->attributes[CHAMPION_ATTR_WISDOM] = 60;
    champion->cell = 1;
    champion->direction = 3;
    world.party.mapIndex = 2;
    world.party.mapX = 3;
    world.party.mapY = 4;
    world.party.direction = 1;
    /* This legacy unloaded spell scenario tests lifecycle hidden-skill
     * provenance and projectile effects, with no equipped modifiers. Loaded
     * getter tests above and the M11 matrix own equipment-bonus coverage;
     * native C14 allocation requires its separate provisioned-pool fixtures. */
    assert(things.loaded == 0);
    assert(champion->inventory[CHAMPION_SLOT_ACTION_HAND] == THING_NONE);
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_WIZARD].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_AIR].experience = 500;

    assert(F0752b_MAGIC_LookupSpellByTableIndex_Compat(14, &spell) == 1);
    assert(spell.skillIndex == DM1_SKILL_IDX_AIR);

    skillLevel = F0888_ORCH_GetChampionF0303SkillLevel_Compat(
        &world, 0, spell.skillIndex);
    assert(skillLevel == 2);

    memset(&effect, 0, sizeof(effect));
    assert(F0756_MAGIC_ProduceProjectileEffect_Compat(
        &spell, 1, skillLevel, &world.masterRng, &effect) == 1);
    /* Open Door doubles the Air skill in F0756:
     * (powerOrdinal+2) * (4 + ((skill*2) << 1)) = 3 * 12 = 36. */
    assert(effect.impactAttack == 36);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_CAST_SPELL;
    input.commandArg1 = 0;
    input.commandArg2 = 14;
    input.reserved = 1;
    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(world.projectiles.count == 1);
    assert(world.projectiles.entries[0].projectileSubtype ==
           PROJECTILE_SUBTYPE_OPEN_DOOR);
    assert(world.projectiles.entries[0].ownerKind == PROJECTILE_OWNER_CHAMPION);
    assert(world.projectiles.entries[0].ownerIndex == 0);
    assert(world.projectiles.entries[0].mapIndex == 2);
    assert(world.projectiles.entries[0].mapX == 3);
    assert(world.projectiles.entries[0].mapY == 4);
    assert(world.projectiles.entries[0].direction == 1);
    assert(world.projectiles.entries[0].cell == 1);
    assert(world.party.champions[0].direction == 1);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_PROJECTILE_MOVE);
    assert(world.timeline.events[0].aux0 == 0);
    sawSpellEffect = 0;
    for (i = 0; i < result.emissionCount; ++i) {
        if (result.emissions[i].kind == EMIT_SPELL_EFFECT &&
            result.emissions[i].payload[0] == 0 &&
            result.emissions[i].payload[1] == C2_SPELL_KIND_PROJECTILE_COMPAT &&
            result.emissions[i].payload[2] ==
                C4_SPELL_TYPE_PROJECTILE_OPEN_DOOR_COMPAT &&
            EMIT_SPELL_EFFECT_UNPACK_POWER(result.emissions[i].payload[3]) == 1 &&
            EMIT_SPELL_EFFECT_UNPACK_SKILL(result.emissions[i].payload[3]) ==
                DM1_SKILL_IDX_AIR) {
            spellXp = EMIT_SPELL_EFFECT_UNPACK_XP(result.emissions[i].payload[3]);
            assert(spellXp >= (int)dm1_spell_experience(
                       1, spell.baseRequiredSkillLevel, 0));
            assert(spellXp <= (int)dm1_spell_experience(
                       1, spell.baseRequiredSkillLevel, 7));
            sawSpellEffect = 1;
        }
    }
    assert(sawSpellEffect == 1);
    {
        int sawDisable = 0;
        (void)sawDisable;
        for (i = 0; i < result.emissionCount; ++i) {
            if (result.emissions[i].kind == EMIT_ACTION_DISABLED &&
                result.emissions[i].payload[0] == 0 &&
                result.emissions[i].payload[1] == spell.disabledTicks &&
                result.emissions[i].payload[2] == 0xFF &&
                result.emissions[i].payload[3] == 0) {
                sawDisable = 1;
            }
        }
        assert(sawDisable == 1);
    }
}

static void test_orch_source_spell_projectile_publishes_c14_c49_atomically(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonProjectile_Compat projectile;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    unsigned char rawProjectile[8] = { 0xff, 0xff, 0, 0, 0, 0, 0, 0 };
    unsigned char square[1] = { DUNGEON_ELEMENT_CORRIDOR << 5 };
    unsigned short squareFirstThings[1] = { THING_NONE };
    unsigned short columns[1] = { 0 };

    init_world(&world, &things, weapons, junks);
    memset(&projectile, 0, sizeof(projectile));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&map, 0, sizeof(map));
    memset(&tiles, 0, sizeof(tiles));
    things.loaded = 1;
    things.projectiles = &projectile;
    things.projectileCount = 1;
    things.thingCounts[THING_TYPE_PROJECTILE] = 1;
    things.rawThingData[THING_TYPE_PROJECTILE] = rawProjectile;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    dungeon.tilesLoaded = 1;
    dungeon.header.mapCount = 1;
    dungeon.maps = &map;
    dungeon.tiles = &tiles;
    dungeon.columnsCumulativeSquareFirstThingCount = columns;
    dungeon.dungeonColumnCount = 1;
    map.width = map.height = 1;
    tiles.squareData = square;
    tiles.squareCount = 1;
    world.dungeon = &dungeon;
    make_spell_caster(&world, DM1_SKILL_IDX_AIR);
    world.party.mapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].cell = 1;
    world.party.champions[0].direction = 1;
    world.party.direction = 1;
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_CAST_SPELL;
    input.commandArg1 = 0;
    input.commandArg2 = 14;
    input.reserved = 1;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(world.projectiles.count == 1 && world.timeline.count == 1);
    assert(projectile.next == THING_ENDOFLIST);
    /* PROJEXPL.C F0212:76 stores the encoded magical Thing in C14.Slot.
     * dm1_v1_build_spell_projectile_create_input_f0327_pc34 supplies that
     * same owner to F0810; reserved1 mirrors Slot for native impact receipts. */
    assert(THING_GET_TYPE(projectile.slot) == THING_TYPE_EXPLOSION);
    assert((unsigned short)world.projectiles.entries[0].reserved1 == projectile.slot);
    assert(read_u16_le_for_test(rawProjectile + 2) == projectile.slot);
    assert(projectile.kineticEnergy == world.projectiles.entries[0].kineticEnergy);
    assert(projectile.attack == world.projectiles.entries[0].attack);
    assert(projectile.eventIndex == 0 && rawProjectile[6] == 0 && rawProjectile[7] == 0);
    assert((square[0] & DUNGEON_SQUARE_MASK_THING_LIST) != 0);
    assert(THING_GET_TYPE(squareFirstThings[0]) == THING_TYPE_PROJECTILE);
    assert(THING_GET_CELL(squareFirstThings[0]) == (unsigned)world.projectiles.entries[0].cell);
}

static void test_orch_light_spell_uses_source_light_amount_and_party_map(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct TickInput_Compat input;
    struct TickResult_Compat result;

    init_world(&world, &things, weapons, junks);
    make_spell_caster(&world, DM1_SKILL_IDX_AIR);
    world.gameTick = 77;
    world.party.mapIndex = 3;
    world.partyMapIndex = 0; /* stale legacy mirror must not place event */
    world.party.mapX = 9;
    world.party.mapY = 4;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_CAST_SPELL;
    input.commandArg1 = 0;
    input.commandArg2 = 6; /* Oh Ir Ra: LIGHT */
    input.reserved = 1;   /* Lo power ordinal */

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(world.magic.magicalLightAmount == 24);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_MAGIC_LIGHT_DECAY);
    assert(world.timeline.events[0].fireAtTick == 10077);
    assert(world.timeline.events[0].mapIndex == 3);
    assert(world.timeline.events[0].mapX == 9);
    assert(world.timeline.events[0].mapY == 4);
    assert(world.timeline.events[0].aux0 == -3);
}

static void test_orch_darkness_spell_decays_back_to_zero_without_clamp(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    uint32_t decayTick;

    init_world(&world, &things, weapons, junks);
    make_spell_caster(&world, DM1_SKILL_IDX_DEFEND);
    world.gameTick = 80;
    world.party.mapIndex = 2;
    world.partyMapIndex = 2;
    world.newPartyMapIndex = -1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_CAST_SPELL;
    input.commandArg1 = 0;
    input.commandArg2 = 13; /* Des Ir Sar: Darkness. */
    input.reserved = 1;    /* Lo power ordinal -> lightPower 2. */

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(world.magic.magicalLightAmount == -12);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_MAGIC_LIGHT_DECAY);
    assert(world.timeline.events[0].fireAtTick == 178);
    assert(world.timeline.events[0].aux0 == 2);

    decayTick = world.timeline.events[0].fireAtTick;
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    world.gameTick = decayTick;
    world.newPartyMapIndex = -1;
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) ==
           ORCH_OK);
    assert(world.magic.magicalLightAmount == -5);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_MAGIC_LIGHT_DECAY);
    assert(world.timeline.events[0].fireAtTick == decayTick + 4);
    assert(world.timeline.events[0].aux0 == 1);

    decayTick = world.timeline.events[0].fireAtTick;
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    world.gameTick = decayTick;
    world.newPartyMapIndex = -1;
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) ==
           ORCH_OK);
    assert(world.magic.magicalLightAmount == 0);
    assert(world.timeline.count == 0);
}

static void test_orch_magic_torch_spell_decays_back_to_zero(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    uint32_t decayTick;

    init_world(&world, &things, weapons, junks);
    make_spell_caster(&world, DM1_SKILL_IDX_FIRE);
    world.gameTick = 90;
    world.party.mapIndex = 4;
    world.partyMapIndex = 4;
    world.newPartyMapIndex = -1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_CAST_SPELL;
    input.commandArg1 = 0;
    input.commandArg2 = 7; /* Ful: Magic Torch. */
    input.reserved = 1;   /* Lo power ordinal -> lightPower 3. */

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(world.magic.magicalLightAmount == 24);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_MAGIC_LIGHT_DECAY);
    assert(world.timeline.events[0].fireAtTick == 2730);
    assert(world.timeline.events[0].aux0 == -3);

    decayTick = world.timeline.events[0].fireAtTick;
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    world.gameTick = decayTick;
    world.newPartyMapIndex = -1;
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) ==
           ORCH_OK);
    assert(world.magic.magicalLightAmount == 12);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].fireAtTick == decayTick + 4);
    assert(world.timeline.events[0].aux0 == -2);

    decayTick = world.timeline.events[0].fireAtTick;
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    world.gameTick = decayTick;
    world.newPartyMapIndex = -1;
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) ==
           ORCH_OK);
    assert(world.magic.magicalLightAmount == 5);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].fireAtTick == decayTick + 4);
    assert(world.timeline.events[0].aux0 == -1);

    decayTick = world.timeline.events[0].fireAtTick;
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    world.gameTick = decayTick;
    world.newPartyMapIndex = -1;
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) ==
           ORCH_OK);
    assert(world.magic.magicalLightAmount == 0);
    assert(world.timeline.count == 0);
}

static void test_orch_spell_status_timeout_aux_tags_expire_magic_state(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct TimelineEvent_Compat ev;

    init_world(&world, &things, weapons, junks);
    world.gameTick = 500;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;
    world.magic.event71CountInvisibility = 1;
    world.magic.event73CountThievesEye = 1;
    world.magic.event79CountFootprints = 1;
    world.magic.magicFootprintsActive = 1;
    world.magic.spellShieldDefense = 11;
    world.magic.partyShieldDefense = 12;
    world.magic.fireShieldDefense = 9;
    world.lifecycle.status.partySpellShieldDefense = 11;

    memset(&ev, 0, sizeof(ev));
    ev.kind = TIMELINE_EVENT_STATUS_TIMEOUT;
    ev.fireAtTick = world.gameTick;
    ev.aux0 = TIMELINE_AUX_INVISIBILITY;
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &ev) == 1);

    ev.aux0 = TIMELINE_AUX_THIEVES_EYE;
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &ev) == 1);

    ev.aux0 = TIMELINE_AUX_FOOTPRINTS;
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &ev) == 1);

    /* F0763 stores SpellShield defense in aux2; runtime must map it to
     * ReDMCSB TIMELINE.C C77 EVENT.B.Defense on expiry. */
    ev.aux0 = TIMELINE_AUX_SPELL_SHIELD;
    ev.aux1 = 0;
    ev.aux2 = 4;
    ev.aux3 = 0;
    ev.aux4 = 0;
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &ev) == 1);

    /* F0763 stores party-shield defense in aux4 because aux1 is reserved
     * for other effect families; runtime must still map it to C74. */
    ev.aux0 = TIMELINE_AUX_PARTY_SHIELD;
    ev.aux1 = 0;
    ev.aux4 = 5;
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &ev) == 1);

    /* F0763 stores FireShield defense in aux3; runtime must map it to
     * ReDMCSB TIMELINE.C C78 EVENT.B.Defense on expiry. */
    ev.aux0 = TIMELINE_AUX_FIRESHIELD;
    ev.aux1 = 0;
    ev.aux3 = 3;
    ev.aux4 = 0;
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &ev) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);

    assert(world.magic.event71CountInvisibility == 0);
    assert(world.magic.event73CountThievesEye == 0);
    assert(world.magic.event79CountFootprints == 0);
    assert(world.magic.magicFootprintsActive == 0);
    assert(world.magic.spellShieldDefense == 7);
    assert(world.lifecycle.status.partySpellShieldDefense == 7);
    assert(world.magic.partyShieldDefense == 7);
    assert(world.magic.fireShieldDefense == 6);
    assert(world.timeline.count == 0);
}

static void test_orch_thieves_eye_spell_uses_f0412_square_duration(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    uint32_t expiryTick;
    int sawSpellEffect = 0;
    (void)sawSpellEffect;
    int i;

    init_world(&world, &things, weapons, junks);
    make_spell_caster(&world, DM1_SKILL_IDX_EARTH);
    world.gameTick = 123;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_CAST_SPELL;
    input.commandArg1 = 0;
    input.commandArg2 = 4; /* Oh Ew Ra: Thieves Eye. */
    input.reserved = 1;   /* Lo power ordinal. */

    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) ==
           ORCH_OK);

    for (i = 0; i < result.emissionCount; ++i) {
        if (result.emissions[i].kind == EMIT_SPELL_EFFECT &&
            result.emissions[i].payload[0] == 0 &&
            result.emissions[i].payload[1] == C3_SPELL_KIND_OTHER_COMPAT &&
            result.emissions[i].payload[2] ==
                C2_SPELL_TYPE_OTHER_THIEVES_EYE_COMPAT) {
            sawSpellEffect = 1;
        }
    }

    assert(sawSpellEffect == 1);
    assert(world.magic.event73CountThievesEye == 1);
    assert(world.lifecycle.status.thievesEyeCount == 1);
    assert(world.timeline.count >= 1);
    {
        int foundIdx = -1;
        for (i = 0; i < world.timeline.count; ++i) {
            if (world.timeline.events[i].kind == TIMELINE_EVENT_STATUS_TIMEOUT &&
                world.timeline.events[i].aux0 == TIMELINE_AUX_THIEVES_EYE) {
                foundIdx = i;
                break;
            }
        }
        assert(foundIdx >= 0);
        expiryTick = world.timeline.events[foundIdx].fireAtTick;
    }
    assert(expiryTick == 139);
    assert(world.gameTick == 124);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    world.gameTick = expiryTick;
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) ==
           ORCH_OK);
    assert(world.magic.event73CountThievesEye == 0);
    assert(world.lifecycle.status.thievesEyeCount == 0);
}

static void test_orch_invisibility_spell_mirrors_lifecycle_counter(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    uint32_t expiryTick;

    init_world(&world, &things, weapons, junks);
    make_spell_caster(&world, DM1_SKILL_IDX_AIR);
    world.gameTick = 200;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_CAST_SPELL;
    input.commandArg1 = 0;
    input.commandArg2 = 2; /* Oh Ew Sar: Invisibility. */
    input.reserved = 1;   /* Lo power ordinal. */

    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) ==
           ORCH_OK);
    assert(world.magic.event71CountInvisibility == 1);
    assert(world.lifecycle.status.invisibilityCount == 1);
    assert(world.timeline.count >= 1);
    {
        int foundIdx = -1;
        for (int si = 0; si < world.timeline.count; ++si) {
            if (world.timeline.events[si].kind == TIMELINE_EVENT_STATUS_TIMEOUT &&
                world.timeline.events[si].aux0 == TIMELINE_AUX_INVISIBILITY) {
                foundIdx = si;
                break;
            }
        }
        assert(foundIdx >= 0);
        expiryTick = world.timeline.events[foundIdx].fireAtTick;
    }
    assert(expiryTick > world.gameTick);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    world.gameTick = expiryTick;
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) ==
           ORCH_OK);
    assert(world.magic.event71CountInvisibility == 0);
    assert(world.lifecycle.status.invisibilityCount == 0);
}

static void test_orch_party_shield_spell_mirrors_lifecycle_defense(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int defense;
    (void)defense;
    uint32_t expiryTick;

    init_world(&world, &things, weapons, junks);
    make_spell_caster(&world, DM1_SKILL_IDX_DEFEND);
    world.gameTick = 300;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;
    world.party.champions[0].mana.current = 100;
    world.party.champions[0].mana.maximum = 100;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_CAST_SPELL;
    input.commandArg1 = 0;
    input.commandArg2 = 0; /* Ya Ir: Party Shield. */
    input.reserved = 1;   /* Lo power ordinal -> spellPower 8. */

    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) ==
           ORCH_OK);
    defense = world.magic.partyShieldDefense;
    assert(defense == 8);
    assert(world.lifecycle.status.partyShieldDefense == defense);
    assert(world.timeline.count >= 1);
    {
        int foundIdx = -1;
        for (int si = 0; si < world.timeline.count; ++si) {
            if (world.timeline.events[si].kind == TIMELINE_EVENT_STATUS_TIMEOUT &&
                world.timeline.events[si].aux0 == TIMELINE_AUX_PARTY_SHIELD) {
                foundIdx = si;
                break;
            }
        }
        assert(foundIdx >= 0);
        assert(world.timeline.events[foundIdx].aux4 == defense);
        expiryTick = world.timeline.events[foundIdx].fireAtTick;
    }
    assert(expiryTick > world.gameTick);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    world.gameTick = expiryTick;
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) ==
           ORCH_OK);
    assert(world.magic.partyShieldDefense == 0);
    assert(world.lifecycle.status.partyShieldDefense == 0);
}

static void test_orch_fire_shield_spell_mirrors_lifecycle_defense(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int defense;
    (void)defense;
    uint32_t expiryTick;

    init_world(&world, &things, weapons, junks);
    make_spell_caster(&world, DM1_SKILL_IDX_DEFEND);
    world.gameTick = 400;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;
    world.party.champions[0].mana.current = 100;
    world.party.champions[0].mana.maximum = 100;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_CAST_SPELL;
    input.commandArg1 = 0;
    input.commandArg2 = 10; /* Ful Bro Neta: Fire Shield. */
    input.reserved = 1;    /* Lo power ordinal -> spellPower 8. */

    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) ==
           ORCH_OK);
    defense = world.magic.fireShieldDefense;
    /* ReDMCSB MENU.C F0412 calls F0403 for FireShield; F0403 stores
     * ticks>>5 in EVENT.B.Defense and G0407_s_Party.FireShieldDefense. */
    assert(defense == 5);
    assert(world.lifecycle.status.partyFireShieldDefense == defense);
    assert(world.timeline.count >= 1);
    {
        int foundIdx = -1;
        for (int si = 0; si < world.timeline.count; ++si) {
            if (world.timeline.events[si].kind == TIMELINE_EVENT_STATUS_TIMEOUT &&
                world.timeline.events[si].aux0 == TIMELINE_AUX_FIRESHIELD) {
                foundIdx = si;
                break;
            }
        }
        assert(foundIdx >= 0);
        assert(world.timeline.events[foundIdx].aux3 == defense);
        expiryTick = world.timeline.events[foundIdx].fireAtTick;
    }
    assert(expiryTick > world.gameTick);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    world.gameTick = expiryTick;
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) ==
           ORCH_OK);
    assert(world.magic.fireShieldDefense == 0);
    assert(world.lifecycle.status.partyFireShieldDefense == 0);
}

static void test_orch_footprints_spell_mirrors_lifecycle_counter_and_scent(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    uint32_t expiryTick;

    init_world(&world, &things, weapons, junks);
    make_spell_caster(&world, DM1_SKILL_IDX_EARTH);
    world.gameTick = 450;
    world.magic.scentCount = 23;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;
    world.party.champions[0].mana.current = 100;
    world.party.champions[0].mana.maximum = 100;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_CAST_SPELL;
    input.commandArg1 = 0;
    input.commandArg2 = 1; /* Ya Bro Ros: Magic Footprints. */
    input.reserved = 2;   /* Weak cast: LastScentIndex = FirstScentIndex. */

    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) ==
           ORCH_OK);
    assert(world.magic.event79CountFootprints == 1);
    assert(world.lifecycle.status.footprintsCount == 1);
    assert(world.magic.magicFootprintsActive == 1);
    assert(world.magic.firstScentIndex == 23);
    assert(world.magic.lastScentIndex == 23);
    assert(world.timeline.count >= 1);
    {
        int foundIdx = -1;
        for (int si = 0; si < world.timeline.count; ++si) {
            if (world.timeline.events[si].kind == TIMELINE_EVENT_STATUS_TIMEOUT &&
                world.timeline.events[si].aux0 == TIMELINE_AUX_FOOTPRINTS) {
                foundIdx = si;
                break;
            }
        }
        assert(foundIdx >= 0);
        expiryTick = world.timeline.events[foundIdx].fireAtTick;
    }
    assert(expiryTick > world.gameTick);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    world.gameTick = expiryTick;
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) ==
           ORCH_OK);
    assert(world.magic.event79CountFootprints == 0);
    assert(world.lifecycle.status.footprintsCount == 0);
    assert(world.magic.magicFootprintsActive == 0);
}

static void test_orch_potion_spell_mutates_empty_flask_in_hand(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonPotion_Compat potions[1];
    unsigned char rawPotionData[4];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int sawSpellEffect = 0;
    (void)sawSpellEffect;
    int spellXp;
    (void)spellXp;
    int i;

    init_world(&world, &things, weapons, junks);
    make_spell_caster(&world, DM1_SKILL_IDX_HEAL);
    memset(potions, 0, sizeof(potions));
    memset(rawPotionData, 0, sizeof(rawPotionData));

    potions[0].next = THING_ENDOFLIST;
    potions[0].type = 20; /* C20 empty flask / C195 icon. */
    potions[0].power = 7;
    rawPotionData[0] = 0xFEu;
    rawPotionData[1] = 0xFFu;
    rawPotionData[2] = 7u;
    rawPotionData[3] = 20u;
    things.potions = potions;
    things.potionCount = 1;
    things.rawThingData[THING_TYPE_POTION] = rawPotionData;
    things.thingCounts[THING_TYPE_POTION] = 1;
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_POTION, 0);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_CAST_SPELL;
    input.commandArg1 = 0;
    input.commandArg2 = 16; /* Ya: stamina potion. */
    input.reserved = 1;    /* Lo power ordinal. */
    input.reserved2 =
        CMD_CAST_SPELL_RESERVED2_HAS_EMPTY_FLASK |
        ((uint32_t)CHAMPION_SLOT_ACTION_HAND <<
         CMD_CAST_SPELL_RESERVED2_EMPTY_FLASK_SLOT_SHIFT);

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(potions[0].type == 11);
    assert(potions[0].power >= 40 && potions[0].power <= 55);
    assert(rawPotionData[2] == potions[0].power);
    assert(rawPotionData[3] == 11);
    for (i = 0; i < result.emissionCount; ++i) {
        if (result.emissions[i].kind == EMIT_SPELL_EFFECT &&
            result.emissions[i].payload[0] == 0 &&
            result.emissions[i].payload[1] == C1_SPELL_KIND_POTION_COMPAT &&
            result.emissions[i].payload[2] == 11 &&
            EMIT_SPELL_EFFECT_UNPACK_POWER(result.emissions[i].payload[3]) == 1 &&
            EMIT_SPELL_EFFECT_UNPACK_SKILL(result.emissions[i].payload[3]) ==
                DM1_SKILL_IDX_HEAL) {
            spellXp = EMIT_SPELL_EFFECT_UNPACK_XP(result.emissions[i].payload[3]);
            assert(spellXp >= (int)dm1_spell_experience(1, 2, 0));
            assert(spellXp <= (int)dm1_spell_experience(1, 2, 7));
            sawSpellEffect = 1;
        }
    }
    assert(sawSpellEffect == 1);
}

static void test_orch_zokathra_spell_materializes_in_ready_hand(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[5];
    unsigned char rawJunkData[20];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    unsigned short zokathraThing = make_thing(THING_TYPE_JUNK, 0);
    (void)zokathraThing;

    init_world(&world, &things, weapons, junks);
    make_spell_caster(&world, DM1_SKILL_IDX_WIZARD);
    memset(rawJunkData, 0, sizeof(rawJunkData));
    junks[0].next = THING_NONE;
    junks[0].type = 0;
    junks[1].next = THING_NONE;
    junks[1].type = 0;
    rawJunkData[0] = 0xFFu;
    rawJunkData[1] = 0xFFu;
    rawJunkData[4] = 0xFFu;
    rawJunkData[5] = 0xFFu;
    things.rawThingData[THING_TYPE_JUNK] = rawJunkData;
    things.thingCounts[THING_TYPE_JUNK] = 5;
    things.junkCount = 5;
    things.loaded = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_CAST_SPELL;
    input.commandArg1 = 0;
    input.commandArg2 = 24; /* Zo Kath Ra: Zokathra. */
    input.reserved = 1;    /* Lo power ordinal. */

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(junks[0].type == 51);
    assert(junks[0].next == THING_ENDOFLIST);
    assert(world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] ==
           zokathraThing);
    assert(world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] ==
           THING_NONE);
    assert(rawJunkData[0] == 0xFEu);
    assert(rawJunkData[1] == 0xFFu);
    assert(rawJunkData[2] == 51u);
    assert(rawJunkData[3] == 0u);
}

static void test_orch_zokathra_spell_falls_back_to_party_square(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[5];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[1];
    unsigned short squareFirstThings[1];
    unsigned char rawJunkData[20];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    unsigned short zokathraThing = make_thing(THING_TYPE_JUNK, 0);
    (void)zokathraThing;

    init_world(&world, &things, weapons, junks);
    make_spell_caster(&world, DM1_SKILL_IDX_WIZARD);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(rawJunkData, 0, sizeof(rawJunkData));
    squareData[0] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = THING_ENDOFLIST;
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 1;
    maps[0].height = 1;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 1;
    world.dungeon = &dungeon;
    world.party.mapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 1);
    junks[0].next = THING_NONE;
    junks[0].type = 0;
    junks[1].next = THING_NONE;
    junks[1].type = 0;
    rawJunkData[0] = 0xFFu;
    rawJunkData[1] = 0xFFu;
    rawJunkData[4] = 0xFFu;
    rawJunkData[5] = 0xFFu;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.rawThingData[THING_TYPE_JUNK] = rawJunkData;
    things.thingCounts[THING_TYPE_JUNK] = 5;
    things.junkCount = 5;
    things.loaded = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_CAST_SPELL;
    input.commandArg1 = 0;
    input.commandArg2 = 24; /* Zo Kath Ra: Zokathra. */
    input.reserved = 1;    /* Lo power ordinal. */

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(junks[0].type == 51);
    assert(junks[0].next == THING_ENDOFLIST);
    assert(squareFirstThings[0] == zokathraThing);
    assert(world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] ==
           make_thing(THING_TYPE_WEAPON, 0));
    assert(world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] ==
           make_thing(THING_TYPE_WEAPON, 1));
    assert(rawJunkData[0] == 0xFEu);
    assert(rawJunkData[1] == 0xFFu);
    assert(rawJunkData[2] == 51u);
    assert(rawJunkData[3] == 0u);
}

static void test_orch_zokathra_respects_three_reserved_bone_records(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[5];
    unsigned char rawJunkData[20];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int i;

    init_world(&world, &things, weapons, junks);
    make_spell_caster(&world, DM1_SKILL_IDX_WIZARD);
    memset(junks, 0, sizeof(junks));
    memset(rawJunkData, 0, sizeof(rawJunkData));
    /* Two ordinary records are occupied; the remaining three are the
     * reserved bone tail and must not be allocated by ordinary F0166. */
    for (i = 0; i < 5; ++i) {
        junks[i].next = THING_NONE;
        rawJunkData[i * 4] = 0xFFu;
        rawJunkData[i * 4 + 1] = 0xFFu;
    }
    junks[0].next = junks[1].next = THING_ENDOFLIST;
    rawJunkData[0] = rawJunkData[4] = 0xFEu;
    rawJunkData[1] = rawJunkData[5] = 0xFFu;
    junks[0].type = 41;
    junks[1].type = 37;
    rawJunkData[2] = 41;
    rawJunkData[6] = 37;
    things.junkCount = 5;
    things.thingCounts[THING_TYPE_JUNK] = 5;
    things.rawThingData[THING_TYPE_JUNK] = rawJunkData;
    things.loaded = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_CAST_SPELL;
    input.commandArg1 = 0;
    input.commandArg2 = 24;
    input.reserved = 1;

    /* F0412 reports the successfully cast spell even when F0166 finds no
     * eligible record; pool exhaustion must not steal a reserved bone or
     * one of the two occupied ordinary records. */
    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(junks[0].type == 41 && junks[0].next == THING_ENDOFLIST);
    assert(junks[1].type == 37 && junks[1].next == THING_ENDOFLIST);
    assert(world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] ==
           THING_NONE);
    assert(world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] ==
           THING_NONE);
    for (i = 2; i < 5; ++i) {
        assert(junks[i].next == THING_NONE);
        assert(rawJunkData[i * 4] == 0xFFu);
        assert(rawJunkData[i * 4 + 1] == 0xFFu);
    }
}

static void test_orch_zokathra_preserves_cell_aliased_floor_junk(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[5];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[1];
    unsigned short squareFirstThings[1];
    unsigned char rawJunkData[20];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    unsigned short aliasThing = (unsigned short)(make_thing(THING_TYPE_JUNK, 0) |
                                                   (2u << 14));
    int i;

    init_world(&world, &things, weapons, junks);
    make_spell_caster(&world, DM1_SKILL_IDX_WIZARD);
    memset(junks, 0, sizeof(junks));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(rawJunkData, 0, sizeof(rawJunkData));

    junks[0].next = THING_ENDOFLIST;
    junks[0].type = 45;
    junks[0].doNotDiscard = 1;
    junks[1].next = junks[2].next = junks[3].next = junks[4].next = THING_NONE;
    rawJunkData[0] = 0xFEu;
    rawJunkData[1] = 0xFFu;
    rawJunkData[2] = 45u | 0x80u;
    rawJunkData[3] = 0u;
    for (i = 1; i < 5; ++i) {
        rawJunkData[i * 4] = 0xFFu;
        rawJunkData[i * 4 + 1] = 0xFFu;
    }
    squareData[0] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = aliasThing;
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 1;
    maps[0].height = 1;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.junkCount = 5;
    things.junks = junks;
    things.loaded = 1;
    things.rawThingData[THING_TYPE_JUNK] = rawJunkData;
    things.thingCounts[THING_TYPE_JUNK] = 5;
    world.dungeon = &dungeon;
    world.party.mapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_CAST_SPELL;
    input.commandArg1 = 0;
    input.commandArg2 = 24;
    input.reserved = 1;
    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);

    assert(squareFirstThings[0] == aliasThing);
    assert(junks[0].next == THING_ENDOFLIST && junks[0].type == 45 &&
           junks[0].doNotDiscard == 1);
    assert(rawJunkData[0] == 0xFEu && rawJunkData[1] == 0xFFu &&
           rawJunkData[2] == (45u | 0x80u) && rawJunkData[3] == 0u);
    assert(world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] ==
           make_thing(THING_TYPE_JUNK, 1));
    assert(junks[1].type == 51 && junks[1].next == THING_ENDOFLIST);
}

static void test_orch_f0312_skill_bonus_uses_live_f0303_values(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];

    init_world(&world, &things, weapons, junks);
    world.party.champions[0].skillLevels[CHAMPION_SKILL_FIGHTER] = 0;
    world.party.champions[0].skillLevels[CHAMPION_SKILL_NINJA] = 0;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_NINJA].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_THROW].experience = 500;

    assert(F0888_ORCH_GetChampionF0303SkillLevel_Compat(
        &world, 0, DM1_SKILL_IDX_SWING) == 2);
    assert(F0888_ORCH_GetChampionF0303SkillLevel_Compat(
        &world, 0, DM1_SKILL_IDX_THROW) == 2);
    assert(F0888_ORCH_GetChampionF0312SkillBonus_Compat(
        &world, 0, 2) == 4);
}

static void test_combat_f0313_wound_defense_final_shift_and_clamp(void) {
    struct CombatantChampionSnapshot_Compat champ;
    int defense = -1;
    (void)defense;
    int rngCalls = -1;
    (void)rngCalls;
    struct RngState_Compat rng;
    (void)rng;

    memset(&champ, 0, sizeof(champ));
    champ.woundDefense[CHAMPION_SLOT_TORSO] = 65;
    assert(F0733_COMBAT_GetChampionWoundDefense_Compat(
        &champ, CHAMPION_SLOT_TORSO, 0, &defense) == 1);
    /* ReDMCSB CHAMPION.C F0313 lines 1375-1382 halves the accumulated
     * defense before bounding it to 0..100. */
    assert(defense == 32);

    champ.woundDefense[CHAMPION_SLOT_TORSO] = 260;
    assert(F0733_COMBAT_GetChampionWoundDefense_Compat(
        &champ, CHAMPION_SLOT_TORSO, 0, &defense) == 1);
    assert(defense == 100);

    memset(&champ, 0, sizeof(champ));
    champ.woundDefense[CHAMPION_SLOT_TORSO] = 64;
    champ.isResting = 1;
    assert(F0733_COMBAT_GetChampionWoundDefense_Compat(
        &champ, CHAMPION_SLOT_TORSO, 0, &defense) == 1);
    /* ReDMCSB F0313 line 1378 halves defense while the party is resting,
     * then line 1382 applies the final half-scale: (64 >> 1) >> 1. */
    assert(defense == 16);

    memset(&champ, 0, sizeof(champ));
    champ.woundDefense[CHAMPION_SLOT_TORSO] = 64;
    champ.wounds = 1 << CHAMPION_SLOT_TORSO;
    assert(F0733_COMBAT_GetChampionWoundDefense_Compat(
        &champ, CHAMPION_SLOT_TORSO, 0, &defense) == 1);
    /* ReDMCSB F0313 lines 1375-1377 subtracts 8 + RANDOM(4) for an
     * already-wounded slot.  F0733 is deterministic, so this locks the fixed
     * source penalty before the final half-scale: (64 - 8) >> 1. */
    assert(defense == 28);

    memset(&champ, 0, sizeof(champ));
    champ.woundDefense[CHAMPION_SLOT_TORSO] = 64;
    champ.statisticVitality = 64;
    champ.wounds = 1 << CHAMPION_SLOT_TORSO;
    assert(F0730_COMBAT_RngInit_Compat(&rng, 1u) == 1);
    assert(F0733b_COMBAT_GetChampionWoundDefenseRng_Compat(
        &champ, CHAMPION_SLOT_TORSO, 0, &rng, &defense, &rngCalls) == 1);
    /* ReDMCSB CHAMPION.C F0313 lines 1350 and 1364-1366 consume
     * RANDOM((64 >> 3) + 1) then RANDOM(4).  CEDT002.C RNG with seed 1
     * gives 0 and 3, so (64 + 0 - 8 - 3) >> 1 = 26. */
    assert(defense == 26);
    assert(rngCalls == 2);

    memset(&champ, 0, sizeof(champ));
    champ.woundDefense[CHAMPION_SLOT_TORSO] = 64;
    champ.statisticVitality = 64;
    assert(F0730_COMBAT_RngInit_Compat(&rng, 1u) == 1);
    assert(F0733b_COMBAT_GetChampionWoundDefenseRng_Compat(
        &champ, CHAMPION_SLOT_TORSO, 1, &rng, &defense, &rngCalls) == 1);
    /* Sharp defense halves only the random vitality component before the
     * accumulated F0313 final shift: (64 + (0 >> 1)) >> 1 = 32. */
    assert(defense == 32);
    assert(rngCalls == 1);

    memset(&champ, 0, sizeof(champ));
    champ.statisticVitality = 64;
    assert(F0730_COMBAT_RngInit_Compat(&rng, 49u) == 1);
    defense = -1;
    rngCalls = -1;
    assert(F0739c_COMBAT_SelectChampionWoundsF0321Rng_Compat(
        80, COMBAT_WOUND_HEAD | COMBAT_WOUND_TORSO,
        &champ, &rng, &defense, &rngCalls) == 1);
    /* ReDMCSB CHAMPION.C F0321 lines 1900-1907 draws RANDOM(128)+10,
     * then repeats RANDOM(8)&AllowedWounds while attack exceeds the doubled
     * vitality threshold.  CEDT002.C RNG seed 49 selects HEAD then TORSO. */
    assert(defense == (COMBAT_WOUND_HEAD | COMBAT_WOUND_TORSO));
    assert(rngCalls == 4);
    assert(rng.seed == 0x95d9fdc5u);
}

static void test_orch_turn_rotates_champion_cell_and_direction(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct TickInput_Compat input;
    struct TickResult_Compat result;

    init_world(&world, &things, weapons, junks);
    world.party.direction = 0;
    world.party.champions[0].cell = 2;
    world.party.champions[0].direction = 3;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_TURN_RIGHT;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(world.party.direction == 1);
    assert(world.party.champions[0].cell == 3);
    assert(world.party.champions[0].direction == 0);
}

static unsigned char square_for_test(int elementType, int lowBits) {
    return (unsigned char)(((elementType & 7) << 5) | (lowBits & 0x1F));
}

static void test_orch_projectile_create_preserves_associated_thing(void) {
    struct ProjectileList_Compat list;
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    int slot = -1;
    (void)slot;
    unsigned short thrownThing = make_thing(THING_TYPE_WEAPON, 1);

    memset(&list, 0, sizeof(list));
    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 82;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.associatedThing = thrownThing;

    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &list, &slot, &firstMove) == 1);
    assert(slot == 0);
    assert(list.entries[0].reserved1 == thrownThing);

    memset(&list, 0, sizeof(list));
    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 82;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;

    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &list, &slot, &firstMove) == 1);
    assert(slot == 0);
    assert(list.entries[0].reserved1 == THING_NONE);
}

static void test_orch_projectile_move_event_advances_and_reschedules(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 7; /* stale legacy mirror must not tag poison event */
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.championCount = 1;
    world.party.champions[0].present = 1;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 82;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 1;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(slot == 0);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 1);
    assert(world.projectiles.entries[0].mapX == 2);
    assert(world.projectiles.entries[0].mapY == 1);
    assert(world.projectiles.entries[0].firstMoveGraceFlag == 0);
    assert(world.projectiles.entries[0].kineticEnergy == 82);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_PROJECTILE_MOVE);
    assert(world.timeline.events[0].fireAtTick == 102);
    assert(world.timeline.events[0].aux0 == 0);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 1);
    assert(world.projectiles.entries[0].mapX == 2);
    assert(world.projectiles.entries[0].mapY == 1);
    assert(world.projectiles.entries[0].cell == 2);
    assert(world.projectiles.entries[0].kineticEnergy == 72);
    assert(world.projectiles.entries[0].attack == 30);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].fireAtTick == 103);
    assert(world.timeline.events[0].aux0 == 0);
}

static void test_orch_projectile_ignores_same_square_different_cell_projectile(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat moveEvent;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot0 = -1;
    int slot1 = -1;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.championCount = 1;
    world.party.champions[0].present = 1;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 82;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot0, &moveEvent) == 1);
    assert(slot0 == 0);

    createIn.cell = 0;
    createIn.direction = 3;
    createIn.currentTick = 200;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot1, &moveEvent) == 1);
    assert(slot1 == 1);
    world.projectiles.entries[slot1].scheduledAtTick = 500;

    memset(&moveEvent, 0, sizeof(moveEvent));
    moveEvent.kind = TIMELINE_EVENT_PROJECTILE_MOVE;
    moveEvent.fireAtTick = 101;
    moveEvent.mapIndex = 0;
    moveEvent.mapX = 1;
    moveEvent.mapY = 1;
    moveEvent.cell = 2;
    moveEvent.aux0 = slot0;
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &moveEvent) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);

    /* ReDMCSB PROJEXPL.C F0219/F0217 carries M011_CELL through impact
     * checks. A projectile sharing the dungeon square in a different cell
     * must not trip the "other projectile" impact path. */
    assert(world.projectiles.count == 2);
    assert(world.projectiles.entries[slot0].slotIndex == slot0);
    assert(world.projectiles.entries[slot0].mapX == 2);
    assert(world.projectiles.entries[slot0].mapY == 1);
    assert(world.projectiles.entries[slot0].cell == 3);
    assert(world.projectiles.entries[slot0].kineticEnergy == 72);
    assert(world.projectiles.entries[slot0].attack == 30);
    assert(world.projectiles.entries[slot1].slotIndex == slot1);
    assert(world.projectiles.entries[slot1].mapX == 1);
    assert(world.projectiles.entries[slot1].mapY == 1);
    assert(world.projectiles.entries[slot1].cell == 0);
}

static void test_orch_projectile_ignores_inactive_same_cell_runtime_slot(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove0;
    (void)firstMove0;
    struct TimelineEvent_Compat firstMove1;
    (void)firstMove1;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot0 = -1;
    (void)slot0;
    int slot1 = -1;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 82;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot0, &firstMove0) == 1);
    assert(slot0 == 0);

    createIn.currentTick = 499;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot1, &firstMove1) == 1);
    assert(slot1 == 1);
    world.projectiles.entries[slot1].reserved3 = 0;
    world.projectiles.entries[slot1].scheduledAtTick = 500;

    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove0) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);

    /* ReDMCSB PROJEXPL.C F0218/F0219 iterates linked projectile THINGs on
     * the square. A zeroed Firestaff runtime slot with no active marker is
     * not such a linked Thing, even if its slotIndex field is non-negative. */
    assert(world.projectiles.entries[slot0].slotIndex == slot0);
    assert(world.projectiles.entries[slot0].mapX == 2);
    assert(world.projectiles.entries[slot0].mapY == 1);
    assert(world.projectiles.entries[slot0].cell == 3);
    assert(world.projectiles.entries[slot0].kineticEnergy == 72);
    assert(world.projectiles.entries[slot0].attack == 30);
    assert(world.projectiles.entries[slot1].slotIndex == slot1);
    assert(world.projectiles.entries[slot1].reserved3 == 0);
}

static void test_orch_projectile_collision_despawns_both_projectiles(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove0;
    (void)firstMove0;
    struct TimelineEvent_Compat firstMove1;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot0 = -1;
    (void)slot0;
    int slot1 = -1;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 82;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot0, &firstMove0) == 1);
    assert(slot0 == 0);

    createIn.currentTick = 499;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot1, &firstMove1) == 1);
    assert(slot1 == 1);
    firstMove1.fireAtTick = 500;
    world.projectiles.entries[slot1].scheduledAtTick = 500;

    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove0) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove1) == 1);
    assert(world.timeline.count == 2);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);

    /* Firestaff Phase17 v1 §4.6 intentionally resolves projectile-vs-
     * projectile impact as order-independent annihilation. ReDMCSB F0218
     * is the source-locked projectile-impact delete/event-delete model for
     * projectile interactions. */
    assert(world.projectiles.count == 0);
    assert(world.projectiles.entries[slot0].slotIndex == -1);
    assert(world.projectiles.entries[slot1].slotIndex == -1);
    assert(world.timeline.count == 0);
}

static void test_orch_projectile_collision_runs_both_impact_tails(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove0;
    (void)firstMove0;
    struct TimelineEvent_Compat firstMove1;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot0 = -1;
    (void)slot0;
    int slot1 = -1;
    int fireballAdvanceCount = 0;
    (void)fireballAdvanceCount;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_MAGICAL;
    createIn.subtype = PROJECTILE_SUBTYPE_FIREBALL;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 82;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot0, &firstMove0) == 1);
    assert(slot0 == 0);

    createIn.currentTick = 499;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot1, &firstMove1) == 1);
    assert(slot1 == 1);
    firstMove1.fireAtTick = 500;
    world.projectiles.entries[slot1].scheduledAtTick = 500;

    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove0) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove1) == 1);
    assert(world.timeline.count == 2);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);

    /* ReDMCSB PROJEXPL.C F0218 lines 621-638 calls F0217 for each
     * impacted projectile and deletes its move event. F0217 lines 560-608
     * still runs the spell-explosion impact tail before deletion, so a
     * fireball/fireball collision materializes both impact explosions. */
    assert(world.projectiles.count == 0);
    assert(world.projectiles.entries[slot0].slotIndex == -1);
    assert(world.projectiles.entries[slot1].slotIndex == -1);
    assert(world.explosions.count == 2);
    assert(world.explosions.entries[0].explosionType == C000_EXPLOSION_FIREBALL);
    assert(world.explosions.entries[0].attack == 82);
    assert(world.explosions.entries[0].mapIndex == 0);
    assert(world.explosions.entries[0].mapX == 1);
    assert(world.explosions.entries[0].mapY == 1);
    assert(world.explosions.entries[1].explosionType == C000_EXPLOSION_FIREBALL);
    assert(world.explosions.entries[1].attack == 82);
    assert(world.explosions.entries[1].mapIndex == 0);
    assert(world.explosions.entries[1].mapX == 1);
    assert(world.explosions.entries[1].mapY == 1);
    for (i = 0; i < world.timeline.count; ++i) {
        if (world.timeline.events[i].kind == TIMELINE_EVENT_EXPLOSION_ADVANCE &&
            world.timeline.events[i].aux1 == C000_EXPLOSION_FIREBALL) {
            ++fireballAdvanceCount;
        }
        assert(!(world.timeline.events[i].kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
                 (world.timeline.events[i].aux0 == slot0 ||
                  world.timeline.events[i].aux0 == slot1)));
    }
    assert(fireballAdvanceCount == 2);
}

static void test_orch_projectile_wall_impact_creates_explosion(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(2 * 3) + 1] = square_for_test(DUNGEON_ELEMENT_WALL, 0);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_MAGICAL;
    createIn.subtype = PROJECTILE_SUBTYPE_FIREBALL;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 80;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 1;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert(world.explosions.count == 1);
    assert(world.explosions.entries[0].explosionType == C000_EXPLOSION_FIREBALL);
    assert(world.explosions.entries[0].attack == 80);
    assert(world.explosions.entries[0].mapIndex == 0);
    /* ReDMCSB PROJEXPL.C:F0219's wall branch calls F0217 with the source
     * square (L0525/L0526), where the impact explosion is created. */
    assert(world.explosions.entries[0].mapX == 1);
    assert(world.explosions.entries[0].mapY == 1);
    assert(world.explosions.entries[0].cell == 2);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_EXPLOSION_ADVANCE);
    assert(world.timeline.events[0].fireAtTick == 102);
    assert(world.timeline.events[0].aux0 == 0);
    assert(world.timeline.events[0].aux1 == C000_EXPLOSION_FIREBALL);
    assert(world.timeline.events[0].aux2 == 80);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.explosions.count == 0);
    assert(world.explosions.entries[0].slotIndex == -1);
    assert(world.timeline.count == 0);
}

static void run_orch_magical_wall_zero_adjusted_explosion_case(int projectileSubtype,
                                                               int kineticEnergy) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(2 * 3) + 1] = square_for_test(DUNGEON_ELEMENT_WALL, 0);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_MAGICAL;
    createIn.subtype = projectileSubtype;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = kineticEnergy;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 1;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert(world.explosions.count == 0);
    assert(world.timeline.count == 0);
    for (i = 0; i < result.emissionCount; ++i) {
        assert(result.emissions[i].kind != EMIT_SOUND_REQUEST);
    }
}

static void test_orch_magical_wall_impact_zero_adjusted_explosion_skips_spawn_and_sound(void) {
    run_orch_magical_wall_zero_adjusted_explosion_case(
        PROJECTILE_SUBTYPE_LIGHTNING_BOLT, 1);
    run_orch_magical_wall_zero_adjusted_explosion_case(
        PROJECTILE_SUBTYPE_POISON_BOLT, 3);
}

static void run_orch_magical_wall_nonzero_adjusted_explosion_case(
    int projectileSubtype,
    int kineticEnergy,
    int expectedExplosionType,
    int expectedAttack,
    int expectedCell)
{
    (void)expectedCell;
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(2 * 3) + 1] = square_for_test(DUNGEON_ELEMENT_WALL, 0);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_MAGICAL;
    createIn.subtype = projectileSubtype;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = kineticEnergy;
    createIn.attack = kineticEnergy;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 1;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert(world.explosions.count == 1);
    assert(world.explosions.entries[0].explosionType == expectedExplosionType);
    assert(world.explosions.entries[0].attack == expectedAttack);
    assert(world.explosions.entries[0].mapIndex == 0);
    /* The wall impact is dispatched on the source square per F0219/F0217. */
    assert(world.explosions.entries[0].mapX == 1);
    assert(world.explosions.entries[0].mapY == 1);
    assert(world.explosions.entries[0].cell == expectedCell);
    assert(world.explosions.entries[0].centered ==
           (expectedCell == EXPLOSION_CELL_CENTERED));
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_EXPLOSION_ADVANCE);
    assert(world.timeline.events[0].fireAtTick == 102);
    assert(world.timeline.events[0].aux0 == 0);
    assert(world.timeline.events[0].aux1 == expectedExplosionType);
    assert(world.timeline.events[0].aux2 == expectedAttack);
    {
        /* PROJEXPL.C F0213:151-157: a spell burst on a wall is heard once.
         * Fireball, slime and lightning use an explosion sound, the rest
         * the spell sound. */
        const int expectedSound = expectedExplosionType >= C003_EXPLOSION_HARM_NON_MATERIAL
            ? DM1_SND_SPELL : expectedAttack > 80
            ? DM1_SND_STRONG_EXPLOSION : DM1_SND_WEAK_EXPLOSION;
        int heard = 0;
        for (i = 0; i < result.emissionCount; ++i) {
            if (result.emissions[i].kind != EMIT_SOUND_REQUEST) continue;
            assert(result.emissions[i].payload[0] == expectedSound);
            ++heard;
        }
        assert(heard == 1);
    }

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    if (expectedExplosionType == C007_EXPLOSION_POISON_CLOUD &&
        expectedAttack >= 6) {
        assert(world.explosions.count == 1);
        assert(world.explosions.entries[0].attack == expectedAttack - 3);
        assert(world.explosions.entries[0].currentFrame == 1);
        assert(world.timeline.count == 1);
        assert(world.timeline.events[0].kind == TIMELINE_EVENT_EXPLOSION_ADVANCE);
        assert(world.timeline.events[0].fireAtTick == 103);
        assert(world.timeline.events[0].aux0 == 0);
        assert(world.timeline.events[0].aux1 == expectedExplosionType);
        assert(world.timeline.events[0].aux2 == expectedAttack - 3);
    } else {
        assert(world.explosions.count == 0);
        assert(world.timeline.count == 0);
    }
}

static void test_orch_magical_wall_impact_nonzero_adjusted_explosion_spawns(void) {
    run_orch_magical_wall_nonzero_adjusted_explosion_case(
        PROJECTILE_SUBTYPE_LIGHTNING_BOLT, 6, C002_EXPLOSION_LIGHTNING_BOLT,
        3, 2);
    run_orch_magical_wall_nonzero_adjusted_explosion_case(
        PROJECTILE_SUBTYPE_POISON_BOLT, 8, C006_EXPLOSION_POISON_BOLT,
        2, 2);
    run_orch_magical_wall_nonzero_adjusted_explosion_case(
        PROJECTILE_SUBTYPE_POISON_CLOUD, 13, C007_EXPLOSION_POISON_CLOUD,
        13, EXPLOSION_CELL_CENTERED);
    run_orch_magical_wall_nonzero_adjusted_explosion_case(
        PROJECTILE_SUBTYPE_HARM_NON_MATERIAL, 11,
        C003_EXPLOSION_HARM_NON_MATERIAL, 11, 2);
}

static void test_orch_projectile_wall_impact_emits_non_explosion_sound(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int sawSound = 0;
    (void)sawSound;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(2 * 3) + 1] = square_for_test(DUNGEON_ELEMENT_WALL, 0);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 80;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 1;
    createIn.associatedThing = (THING_TYPE_WEAPON << 10) | 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert(world.explosions.count == 0);
    assert(world.timeline.count == 0);
    for (i = 0; i < result.emissionCount; ++i) {
        if (result.emissions[i].kind == EMIT_SOUND_REQUEST &&
            result.emissions[i].payload[0] == DM1_SND_METALLIC_THUD &&
            result.emissions[i].payload[1] == 1 &&
            result.emissions[i].payload[2] == 1 &&
            result.emissions[i].payload[3] == 0) {
            sawSound = 1;
        }
    }
    assert(sawSound == 1);
}

static void test_orch_projectile_wall_impact_materializes_associated_weapon(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    unsigned short squareFirstThings[1];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(1 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareData[(2 * 3) + 1] = square_for_test(DUNGEON_ELEMENT_WALL, 0);
    squareFirstThings[0] = THING_ENDOFLIST;
    weapons[0].type = 27; /* ReDMCSB C27_WEAPON_ARROW. */
    weapons[0].next = THING_NONE;

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 80;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 1;
    createIn.associatedThing = make_thing(THING_TYPE_WEAPON, 0);
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert(world.explosions.count == 0);
    /* ReDMCSB PROJEXPL.C F0215 lines 248-259 moves Projectile.Slot to
     * the projectile square when no GROUP.Slot keep-thrown-sharp target is
     * selected.  The wall impact at PROJEXPL.C F0219 lines 717-725 occurs
     * before committing the destination wall square, so the arrow remains at
     * the source square and keeps the projectile cell. */
    assert(squareFirstThings[0] ==
           (unsigned short)(make_thing(THING_TYPE_WEAPON, 0) | (2u << 14)));
    assert(weapons[0].next == THING_ENDOFLIST);
    assert(world.timeline.count == 0);
}

static void test_orch_projectile_champion_hit_materializes_on_impact_square(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    unsigned short squareFirstThings[2];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    unsigned short materializedThing;
    (void)materializedThing;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(1 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_CORRIDOR,
                        DUNGEON_SQUARE_MASK_THING_LIST);
    squareData[(2 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_CORRIDOR,
                        DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = THING_ENDOFLIST;
    squareFirstThings[1] = THING_ENDOFLIST;
    weapons[0].type = 27; /* ReDMCSB C27_WEAPON_ARROW. */
    weapons[0].next = THING_NONE;

    dungeon.header.mapCount = 1;
    dungeon.header.squareFirstThingCount = 2;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 2;
    world.party.mapY = 1;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 2;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 1;
    createIn.direction = 1;
    createIn.kineticEnergy = 80;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 1;
    createIn.associatedThing = make_thing(THING_TYPE_WEAPON, 0);
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);

    /* ReDMCSB PROJEXPL.C F0219 lines 687-743 commits champion-impact
     * coordinates before F0217 reaches F0215 materialization. */
    materializedThing =
        (unsigned short)(make_thing(THING_TYPE_WEAPON, 0) | (0u << 14));
    assert(world.projectiles.count == 0);
    assert(squareFirstThings[0] == THING_ENDOFLIST);
    assert(squareFirstThings[1] == materializedThing);
    assert(weapons[0].next == THING_ENDOFLIST);
    assert(world.party.champions[0].hp.current < 100);
}

static void test_orch_projectile_wall_impact_appends_associated_weapon_raw_tail(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    unsigned short squareFirstThings[1];
    unsigned char rawWeaponData[8];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    unsigned short existingThing;
    unsigned short materializedThing;
    (void)materializedThing;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(rawWeaponData, 0, sizeof(rawWeaponData));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(1 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareData[(2 * 3) + 1] = square_for_test(DUNGEON_ELEMENT_WALL, 0);

    existingThing = make_thing(THING_TYPE_WEAPON, 1);
    materializedThing =
        (unsigned short)(make_thing(THING_TYPE_WEAPON, 0) | (2u << 14));
    squareFirstThings[0] = existingThing;
    weapons[0].type = 27; /* ReDMCSB C27_WEAPON_ARROW. */
    weapons[0].next = THING_NONE;
    weapons[1].type = 8;  /* ReDMCSB C08_WEAPON_DAGGER. */
    weapons[1].next = THING_ENDOFLIST;
    rawWeaponData[0] = (unsigned char)(THING_NONE & 0xFFu);
    rawWeaponData[1] = (unsigned char)((THING_NONE >> 8) & 0xFFu);
    rawWeaponData[2] = 27;
    rawWeaponData[4] = (unsigned char)(THING_ENDOFLIST & 0xFFu);
    rawWeaponData[5] = (unsigned char)((THING_ENDOFLIST >> 8) & 0xFFu);
    rawWeaponData[6] = 8;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeaponData;
    things.thingCounts[THING_TYPE_WEAPON] = 2;

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 80;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 1;
    createIn.associatedThing = make_thing(THING_TYPE_WEAPON, 0);
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);

    /* ReDMCSB PROJEXPL.C F0215 lines 248-259 delegates the
     * Projectile.Slot move to the normal Thing-list machinery, so an
     * existing square chain must keep its first Thing and link the thrown
     * object at the tail in both decoded state and raw thing bytes. */
    assert(world.projectiles.count == 0);
    assert(squareFirstThings[0] == existingThing);
    assert(weapons[1].next == materializedThing);
    assert((unsigned short)(rawWeaponData[4] |
                            ((unsigned short)rawWeaponData[5] << 8)) ==
           materializedThing);
    assert(weapons[0].next == THING_ENDOFLIST);
    assert((unsigned short)(rawWeaponData[0] |
                            ((unsigned short)rawWeaponData[1] << 8)) ==
           THING_ENDOFLIST);
    assert(world.timeline.count == 0);
}

static void run_orch_projectile_portcullis_allowed_slots_case(
    int weaponType,
    int expectPassThrough)
{
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDoor_Compat doors[1];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    unsigned short squareFirstThings[2];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(doors, 0, sizeof(doors));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(1 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_CORRIDOR,
                        DUNGEON_SQUARE_MASK_THING_LIST);
    squareData[(2 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_DOOR,
                        DUNGEON_SQUARE_MASK_THING_LIST |
                        PROJECTILE_DOOR_STATE_CLOSED_FULL);
    squareFirstThings[0] = THING_ENDOFLIST;
    squareFirstThings[1] = make_thing(THING_TYPE_DOOR, 0);
    doors[0].type = 0;
    doors[0].next = THING_ENDOFLIST;
    weapons[0].type = (unsigned char)weaponType;
    weapons[0].next = THING_NONE;

    dungeon.header.mapCount = 1;
    dungeon.header.squareFirstThingCount = 2;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    maps[0].doorSet0 = 0;
    maps[0].doorSet1 = 1;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 2;
    things.doors = doors;
    things.doorCount = 1;
    things.loaded = 1;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 80;
    createIn.attack = expectPassThrough ? 200 : 20;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 1;
    createIn.associatedThing = make_thing(THING_TYPE_WEAPON, 0);
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);

    if (expectPassThrough) {
        assert(world.projectiles.count == 1);
        assert(world.projectiles.entries[0].mapX == 2);
        assert(world.projectiles.entries[0].mapY == 1);
        assert(world.projectiles.entries[0].cell == 3);
        assert(world.timeline.count == 1);
        assert(world.timeline.events[0].kind == TIMELINE_EVENT_PROJECTILE_MOVE);
        assert(world.timeline.events[0].mapX == 2);
        assert(world.timeline.events[0].mapY == 1);
        assert(squareFirstThings[0] == THING_ENDOFLIST);
    } else {
        assert(world.projectiles.count == 0);
        assert(squareFirstThings[0] ==
               (unsigned short)(make_thing(THING_TYPE_WEAPON, 0) | (2u << 14)));
    }
    assert(squareFirstThings[1] == make_thing(THING_TYPE_DOOR, 0));
}

static void test_orch_projectile_portcullis_uses_object_allowed_slots(void)
{
    /* ReDMCSB PROJEXPL.C:F0217 lines 493-501: portcullis DoorInfo
     * MASK0x0002 plus ObjectInfo.AllowedSlots MASK0x0100 lets a kinetic
     * dagger pass; a quiver-only weapon type still impacts and drops. */
    run_orch_projectile_portcullis_allowed_slots_case(8, 1);
    run_orch_projectile_portcullis_allowed_slots_case(4, 0);
}

static void test_orch_slime_wall_impact_emits_wooden_thud_without_explosion(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int sawSound = 0;
    (void)sawSound;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(2 * 3) + 1] = square_for_test(DUNGEON_ELEMENT_WALL, 0);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_MAGICAL;
    createIn.subtype = PROJECTILE_SUBTYPE_SLIME;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 80;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 1;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert(world.explosions.count == 0);
    assert(world.timeline.count == 0);
    for (i = 0; i < result.emissionCount; ++i) {
        if (result.emissions[i].kind == EMIT_SOUND_REQUEST &&
            result.emissions[i].payload[0] == DM1_SND_WOODEN_THUD &&
            result.emissions[i].payload[1] == 1 &&
            result.emissions[i].payload[2] == 1 &&
            result.emissions[i].payload[3] == 0) {
            sawSound = 1;
        }
    }
    assert(sawSound == 1);
}

static void test_orch_projectile_closed_door_impact_destroys_door(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int sawSound = 0;
    (void)sawSound;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(2 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_DOOR, PROJECTILE_DOOR_STATE_CLOSED_FULL);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 80;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 1;
    createIn.associatedThing = (THING_TYPE_WEAPON << 10) | 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert((squareData[(2 * 3) + 1] & 0x07) ==
           PROJECTILE_DOOR_STATE_CLOSED_FULL);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_DOOR_DESTRUCTION);
    assert(world.timeline.events[0].fireAtTick == 102);
    assert(world.timeline.events[0].mapIndex == 0);
    assert(world.timeline.events[0].mapX == 2);
    assert(world.timeline.events[0].mapY == 1);
    for (i = 0; i < result.emissionCount; ++i) {
        if (result.emissions[i].kind == EMIT_SOUND_REQUEST &&
            result.emissions[i].payload[0] == DM1_SND_METALLIC_THUD &&
            result.emissions[i].payload[1] == 1 &&
            result.emissions[i].payload[2] == 1 &&
            result.emissions[i].payload[3] == 0) {
            sawSound = 1;
        }
    }
    assert(sawSound == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert((squareData[(2 * 3) + 1] & 0x07) ==
           PROJECTILE_DOOR_STATE_DESTROYED);
    assert(world.timeline.count == 0);
    assert(result.emissionCount == 1);
    assert(result.emissions[0].kind == EMIT_DOOR_STATE);
    assert(result.emissions[0].payload[0] == 2);
    assert(result.emissions[0].payload[1] == 1);
    assert(result.emissions[0].payload[2] == PROJECTILE_DOOR_STATE_DESTROYED);
}

static void test_orch_non_weapon_door_impact_emits_wooden_thud(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int sawSound = 0;
    (void)sawSound;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(2 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_DOOR, PROJECTILE_DOOR_STATE_CLOSED_FULL);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_MAGICAL;
    createIn.subtype = PROJECTILE_SUBTYPE_SLIME;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 80;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 1;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert(world.explosions.count == 0);
    assert((squareData[(2 * 3) + 1] & 0x07) ==
           PROJECTILE_DOOR_STATE_CLOSED_FULL);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_DOOR_DESTRUCTION);
    assert(world.timeline.events[0].fireAtTick == 102);
    assert(world.timeline.events[0].mapX == 2);
    assert(world.timeline.events[0].mapY == 1);
    for (i = 0; i < result.emissionCount; ++i) {
        if (result.emissions[i].kind == EMIT_SOUND_REQUEST &&
            result.emissions[i].payload[0] == DM1_SND_WOODEN_THUD &&
            result.emissions[i].payload[1] == 1 &&
            result.emissions[i].payload[2] == 1 &&
            result.emissions[i].payload[3] == 0) {
            sawSound = 1;
        }
    }
    assert(sawSound == 1);
}

static void test_orch_magical_door_impact_schedules_explosion_and_door_attack(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int sawExplosionAdvance = 0;
    (void)sawExplosionAdvance;
    int sawDoorDestruction = 0;
    (void)sawDoorDestruction;
    int sawDoorState = 0;
    (void)sawDoorState;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(2 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_DOOR, PROJECTILE_DOOR_STATE_CLOSED_FULL);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_MAGICAL;
    createIn.subtype = PROJECTILE_SUBTYPE_FIREBALL;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 80;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 1;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert(world.explosions.count == 1);
    assert(world.explosions.entries[0].explosionType == C000_EXPLOSION_FIREBALL);
    assert(world.explosions.entries[0].attack == 80);
    assert(world.explosions.entries[0].mapX == 2);
    assert(world.explosions.entries[0].mapY == 1);
    assert(world.explosions.entries[0].cell == 2);
    assert((squareData[(2 * 3) + 1] & 0x07) ==
           PROJECTILE_DOOR_STATE_CLOSED_FULL);
    assert(world.timeline.count == 2);
    for (i = 0; i < world.timeline.count; ++i) {
        if (world.timeline.events[i].kind == TIMELINE_EVENT_EXPLOSION_ADVANCE &&
            world.timeline.events[i].fireAtTick == 102 &&
            world.timeline.events[i].aux1 == C000_EXPLOSION_FIREBALL) {
            sawExplosionAdvance = 1;
        }
        if (world.timeline.events[i].kind == TIMELINE_EVENT_DOOR_DESTRUCTION &&
            world.timeline.events[i].fireAtTick == 102 &&
            world.timeline.events[i].mapX == 2 &&
            world.timeline.events[i].mapY == 1) {
            sawDoorDestruction = 1;
        }
    }
    assert(sawExplosionAdvance == 1);
    assert(sawDoorDestruction == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert((squareData[(2 * 3) + 1] & 0x07) ==
           PROJECTILE_DOOR_STATE_DESTROYED);
    for (i = 0; i < result.emissionCount; ++i) {
        if (result.emissions[i].kind == EMIT_DOOR_STATE &&
            result.emissions[i].payload[0] == 2 &&
            result.emissions[i].payload[1] == 1 &&
            result.emissions[i].payload[2] == PROJECTILE_DOOR_STATE_DESTROYED) {
            sawDoorState = 1;
        }
    }
    assert(sawDoorState == 1);
}

static void run_orch_magical_door_adjusted_explosion_case(
    int projectileSubtype,
    int kineticEnergy,
    int expectExplosion,
    int expectedExplosionType,
    int expectedExplosionAttack,
    int expectedExplosionCell)
{
    (void)expectedExplosionCell;
    (void)expectedExplosionAttack;
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int sawExplosionAdvance = 0;
    (void)sawExplosionAdvance;
    int sawDoorDestruction = 0;
    (void)sawDoorDestruction;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(2 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_DOOR, PROJECTILE_DOOR_STATE_CLOSED_FULL);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_MAGICAL;
    createIn.subtype = projectileSubtype;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = kineticEnergy;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 1;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    if (expectExplosion) {
        assert(world.explosions.count == 1);
        assert(world.explosions.entries[0].explosionType == expectedExplosionType);
        assert(world.explosions.entries[0].attack == expectedExplosionAttack);
        assert(world.explosions.entries[0].mapX == 2);
        assert(world.explosions.entries[0].mapY == 1);
        assert(world.explosions.entries[0].cell == expectedExplosionCell);
        assert(world.timeline.count == 2);
    } else {
        assert(world.explosions.count == 0);
        assert(world.timeline.count == 1);
    }
    for (i = 0; i < world.timeline.count; ++i) {
        if (world.timeline.events[i].kind == TIMELINE_EVENT_EXPLOSION_ADVANCE &&
            world.timeline.events[i].fireAtTick == 102 &&
            world.timeline.events[i].aux1 == expectedExplosionType) {
            sawExplosionAdvance = 1;
        }
        if (world.timeline.events[i].kind == TIMELINE_EVENT_DOOR_DESTRUCTION &&
            world.timeline.events[i].fireAtTick == 102 &&
            world.timeline.events[i].mapX == 2 &&
            world.timeline.events[i].mapY == 1) {
            sawDoorDestruction = 1;
        }
    }
    assert(sawDoorDestruction == 1);
    assert(sawExplosionAdvance == expectExplosion);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert((squareData[(2 * 3) + 1] & 0x07) ==
           PROJECTILE_DOOR_STATE_DESTROYED);
}

static void test_orch_magical_door_impact_zero_adjusted_explosion_skips_spawn(void) {
    run_orch_magical_door_adjusted_explosion_case(
        PROJECTILE_SUBTYPE_LIGHTNING_BOLT, 1, 0, C002_EXPLOSION_LIGHTNING_BOLT,
        0, 2);
    run_orch_magical_door_adjusted_explosion_case(
        PROJECTILE_SUBTYPE_POISON_BOLT, 3, 0, C006_EXPLOSION_POISON_BOLT,
        0, 2);
}

static void test_orch_magical_door_impact_nonzero_adjusted_explosion_spawns(void) {
    run_orch_magical_door_adjusted_explosion_case(
        PROJECTILE_SUBTYPE_LIGHTNING_BOLT, 4, 1, C002_EXPLOSION_LIGHTNING_BOLT,
        2, 2);
    run_orch_magical_door_adjusted_explosion_case(
        PROJECTILE_SUBTYPE_POISON_BOLT, 8, 1, C006_EXPLOSION_POISON_BOLT,
        2, 2);
}

static void run_orch_thrown_potion_door_impact_case(
    int projectileSubtype,
    int potionPower,
    int expectedExplosionType,
    int expectedExplosionCell)
{
    (void)expectedExplosionCell;
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int sawExplosionAdvance = 0;
    (void)sawExplosionAdvance;
    int sawDoorDestruction = 0;
    (void)sawDoorDestruction;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(2 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_DOOR, PROJECTILE_DOOR_STATE_CLOSED_FULL);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = projectileSubtype;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 12;
    createIn.attack = 10;
    createIn.stepEnergy = 2;
    createIn.potionPower = potionPower;
    createIn.associatedThing = make_thing(THING_TYPE_POTION, 0);
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 1;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert((world.projectiles.entries[slot].flags &
            PROJECTILE_FLAG_REMOVE_POTION_ON_IMPACT) != 0);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert(world.explosions.count == 1);
    assert(world.explosions.entries[0].explosionType == expectedExplosionType);
    assert(world.explosions.entries[0].attack == potionPower);
    assert(world.explosions.entries[0].mapX == 2);
    assert(world.explosions.entries[0].mapY == 1);
    assert(world.explosions.entries[0].cell == expectedExplosionCell);
    assert(world.timeline.count == 2);
    for (i = 0; i < world.timeline.count; ++i) {
        if (world.timeline.events[i].kind == TIMELINE_EVENT_EXPLOSION_ADVANCE &&
            world.timeline.events[i].fireAtTick == 102 &&
            world.timeline.events[i].aux1 == expectedExplosionType) {
            sawExplosionAdvance = 1;
        }
        if (world.timeline.events[i].kind == TIMELINE_EVENT_DOOR_DESTRUCTION &&
            world.timeline.events[i].fireAtTick == 102 &&
            world.timeline.events[i].mapX == 2 &&
            world.timeline.events[i].mapY == 1) {
            sawDoorDestruction = 1;
        }
    }
    assert(sawExplosionAdvance == 1);
    assert(sawDoorDestruction == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert((squareData[(2 * 3) + 1] & 0x07) ==
           PROJECTILE_DOOR_STATE_DESTROYED);
}

static void test_orch_thrown_potion_door_impact_uses_potion_power(void) {
    run_orch_thrown_potion_door_impact_case(
        PROJECTILE_SUBTYPE_POISON_CLOUD, 77, C007_EXPLOSION_POISON_CLOUD,
        EXPLOSION_CELL_CENTERED);
    run_orch_thrown_potion_door_impact_case(
        PROJECTILE_SUBTYPE_FIREBALL, 96, C000_EXPLOSION_FIREBALL, 2);
    run_orch_thrown_potion_door_impact_case(
        PROJECTILE_SUBTYPE_POISON_CLOUD, 0, C007_EXPLOSION_POISON_CLOUD,
        EXPLOSION_CELL_CENTERED);
}

static void test_orch_open_door_projectile_toggles_button_door(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDoor_Compat doors[1];
    unsigned short squareFirstThings[1];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;
    int sawDoorState = 0;
    (void)sawDoorState;
    int sawSound = 0;
    (void)sawSound;

    init_world(&world, &things, weapons, junks);
    memset(doors, 0, sizeof(doors));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(2 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_DOOR,
                        DUNGEON_SQUARE_MASK_THING_LIST |
                        PROJECTILE_DOOR_STATE_CLOSED_FULL);
    squareFirstThings[0] = make_thing(THING_TYPE_DOOR, 0);
    doors[0].next = THING_ENDOFLIST;
    doors[0].button = 1;

    dungeon.header.mapCount = 1;
    dungeon.header.squareFirstThingCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.doors = doors;
    things.doorCount = 1;
    things.loaded = 1;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_MAGICAL;
    createIn.subtype = PROJECTILE_SUBTYPE_OPEN_DOOR;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 80;
    createIn.attack = 40;
    createIn.stepEnergy = 2;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 1;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert((squareData[(2 * 3) + 1] & 0x07) ==
           PROJECTILE_DOOR_STATE_CLOSED_FULL);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_SENSOR_DELAYED);
    assert(world.timeline.events[0].fireAtTick == 102);
    assert(world.timeline.events[0].mapX == 2);
    assert(world.timeline.events[0].mapY == 1);
    assert(world.timeline.events[0].aux0 == 10);
    assert(world.timeline.events[0].aux1 == DOOR_EFFECT_TOGGLE);
    for (i = 0; i < result.emissionCount; ++i) {
        if (result.emissions[i].kind == EMIT_SOUND_REQUEST &&
            result.emissions[i].payload[0] == DM1_SND_WOODEN_THUD &&
            result.emissions[i].payload[1] == 1 &&
            result.emissions[i].payload[2] == 1 &&
            result.emissions[i].payload[3] == 0) {
            sawSound = 1;
        }
    }
    assert(sawSound == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert((squareData[(2 * 3) + 1] & 0x07) ==
           PROJECTILE_DOOR_STATE_CLOSED_THREE_FOURTH);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_DOOR_ANIMATE);
    assert(world.timeline.events[0].fireAtTick == 103);
    assert(world.timeline.events[0].aux1 == DOOR_EFFECT_SET);

    for (i = 0; i < result.emissionCount; ++i) {
        if (result.emissions[i].kind == EMIT_DOOR_STATE &&
            result.emissions[i].payload[0] == 2 &&
            result.emissions[i].payload[1] == 1 &&
            result.emissions[i].payload[2] ==
                PROJECTILE_DOOR_STATE_CLOSED_THREE_FOURTH) {
            sawDoorState = 1;
        }
    }
    assert(sawDoorState);
}

static void test_orch_open_door_projectile_without_button_only_thuds(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDoor_Compat doors[1];
    unsigned short squareFirstThings[1];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;
    int sawSound = 0;
    (void)sawSound;

    init_world(&world, &things, weapons, junks);
    memset(doors, 0, sizeof(doors));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(2 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_DOOR,
                        DUNGEON_SQUARE_MASK_THING_LIST |
                        PROJECTILE_DOOR_STATE_CLOSED_FULL);
    squareFirstThings[0] = make_thing(THING_TYPE_DOOR, 0);
    doors[0].next = THING_ENDOFLIST;
    doors[0].button = 0;

    dungeon.header.mapCount = 1;
    dungeon.header.squareFirstThingCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.doors = doors;
    things.doorCount = 1;
    things.loaded = 1;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_MAGICAL;
    createIn.subtype = PROJECTILE_SUBTYPE_OPEN_DOOR;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 1;
    createIn.cell = 2;
    createIn.direction = 1;
    createIn.kineticEnergy = 80;
    createIn.attack = 40;
    createIn.stepEnergy = 2;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 1;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert((squareData[(2 * 3) + 1] & 0x07) ==
           PROJECTILE_DOOR_STATE_CLOSED_FULL);
    assert(world.timeline.count == 0);
    for (i = 0; i < result.emissionCount; ++i) {
        assert(result.emissions[i].kind != EMIT_DOOR_STATE);
        if (result.emissions[i].kind == EMIT_SOUND_REQUEST &&
            result.emissions[i].payload[0] == DM1_SND_WOODEN_THUD &&
            result.emissions[i].payload[1] == 1 &&
            result.emissions[i].payload[2] == 1 &&
            result.emissions[i].payload[3] == 0) {
            sawSound = 1;
        }
    }
    assert(sawSound == 1);
}

static void test_orch_projectile_champion_hit_applies_damage(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.direction = 1;
    world.party.championCount = 2;
    world.party.champions[1].present = 1;
    world.party.champions[1].hp.current = 100;
    world.party.champions[1].hp.maximum = 100;
    world.party.champions[1].cell = 1;
    world.party.champions[1].wounds = 0;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CREATURE;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 0;
    createIn.cell = 0;
    createIn.direction = 3;
    createIn.kineticEnergy = 60;
    createIn.attack = 30;
    createIn.stepEnergy = 5;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert(world.timeline.count == 0);
    /* ReDMCSB PROJEXPL.C F0216 lines 283-296 defaults kinetic
     * projectile impact type to C3 blunt.  F0217 then sends the impact
     * through CHAMPION.C F0321, whose zero-defense body scale is
     * (attack * 130) >> 6, so raw 30 becomes 60.  F0321 wound-selection:
     * RANDOM(128)=46, vitalityAttack=56, adjustedAttack=(56*170)>>7=74;
     * scaledAttack 60 < 74 so the wound loop never executes — no wounds. */
    assert(world.party.champions[1].hp.current == 40);
    assert(world.party.champions[1].wounds == 0);
    assert(result.emissionCount == 0);
}

static void test_orch_projectile_champion_hit_uses_lifecycle_shield_defense(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.direction = 1;
    world.party.championCount = 2;
    world.party.champions[1].present = 1;
    world.party.champions[1].hp.current = 100;
    world.party.champions[1].hp.maximum = 100;
    world.party.champions[1].cell = 1;
    world.lifecycle.champions[1].shieldDefense = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CREATURE;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 0;
    createIn.cell = 0;
    createIn.direction = 3;
    createIn.kineticEnergy = 60;
    createIn.attack = 30;
    createIn.stepEnergy = 5;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    /* ReDMCSB CHAMPION.C F0313 lines 1353-1382 adds Champion.ShieldDefense
     * then halves/bounds the slot defense before F0321 scales physical
     * damage.  Defense 100 becomes 50 over HEAD|TORSO, so raw 30 blunt impact
     * becomes (30 * (130 - 50)) >> 6 == 37. */
    assert(world.party.champions[1].hp.current == 63);
}

static void test_orch_projectile_champion_hit_uses_equipped_armour_defense(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonArmour_Compat armours[2];
    unsigned char rawArmourData[2 * 4];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(armours, 0, sizeof(armours));
    memset(rawArmourData, 0, sizeof(rawArmourData));
    things.armours = armours;
    things.armourCount = 2;
    things.thingCounts[THING_TYPE_ARMOUR] = 2;
    armours[0].type = 39;  /* ReDMCSB DUNGEON.C G0239: TORSO PLATE, defense 65. */
    armours[0].next = THING_ENDOFLIST;
    /* F0143 resolves ARMOUR.Type from the authenticated raw record (byte 2,
     * bits 0..6), not from the decoded mirror — a decoded-only fixture is
     * correctly refused and yields defense 0.  Supply the source bytes so
     * this gate actually exercises the equipped-armour defense path. */
    rawArmourData[0] = (unsigned char)(armours[0].next & 0xffu);
    rawArmourData[1] = (unsigned char)(armours[0].next >> 8);
    rawArmourData[2] = (unsigned char)(armours[0].type & 0x7fu);
    things.rawThingData[THING_TYPE_ARMOUR] = rawArmourData;
    /* dm1_v1_dungeon_get_thing_data_pc34 refuses every raw lookup while
     * things.loaded is 0; init_world leaves it clear. */
    things.loaded = 1;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.direction = 1;
    world.party.championCount = 2;
    world.party.champions[1].present = 1;
    world.party.champions[1].hp.current = 100;
    world.party.champions[1].hp.maximum = 100;
    world.party.champions[1].cell = 1;
    for (i = 0; i < CHAMPION_SLOT_COUNT; ++i) {
        world.party.champions[1].inventory[i] = THING_NONE;
    }
    world.party.champions[1].inventory[CHAMPION_SLOT_TORSO] =
        make_thing(THING_TYPE_ARMOUR, 0);

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CREATURE;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 0;
    createIn.cell = 0;
    createIn.direction = 3;
    createIn.kineticEnergy = 60;
    createIn.attack = 30;
    createIn.stepEnergy = 5;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    /* F0217 applies HEAD|TORSO.  G0239 torso-plate defense 65 is halved by
     * F0313 before it is averaged with the unarmoured head slot for F0321:
     * avgDefense=(0+(65>>1))/2 == 16, damage=(30*(130-16))>>6 == 53. */
    assert(world.party.champions[1].hp.current == 47);
}

static void test_orch_projectile_champion_hit_uses_hand_shield_strength(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonArmour_Compat armours[2];
    unsigned char rawArmourData[2 * 4];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(armours, 0, sizeof(armours));
    memset(rawArmourData, 0, sizeof(rawArmourData));
    things.armours = armours;
    things.armourCount = 2;
    things.thingCounts[THING_TYPE_ARMOUR] = 2;
    armours[0].type = 52;  /* ReDMCSB DUNGEON.C G0239: Shield of Darc. */
    armours[0].next = THING_ENDOFLIST;
    /* F0143 resolves ARMOUR.Type from the authenticated raw record (byte 2,
     * bits 0..6), and dm1_v1_dungeon_get_thing_data_pc34 refuses every raw
     * lookup while things.loaded is 0 (init_world leaves it clear).  A
     * decoded-only fixture is therefore correctly refused and contributes no
     * shield defense at all. */
    rawArmourData[0] = (unsigned char)(armours[0].next & 0xffu);
    rawArmourData[1] = (unsigned char)(armours[0].next >> 8);
    rawArmourData[2] = (unsigned char)(armours[0].type & 0x7fu);
    things.rawThingData[THING_TYPE_ARMOUR] = rawArmourData;
    things.loaded = 1;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.direction = 1;
    world.party.championCount = 2;
    world.party.champions[1].present = 1;
    world.party.champions[1].hp.current = 100;
    world.party.champions[1].hp.maximum = 100;
    world.party.champions[1].stamina.current = 100;
    world.party.champions[1].stamina.maximum = 100;
    world.party.champions[1].attributes[CHAMPION_ATTR_STRENGTH] = 80;
    world.party.champions[1].maxLoad = 740;
    world.party.champions[1].cell = 1;
    for (i = 0; i < CHAMPION_SLOT_COUNT; ++i) {
        world.party.champions[1].inventory[i] = THING_NONE;
    }
    world.party.champions[1].inventory[CHAMPION_SLOT_HAND_LEFT] =
        make_thing(THING_TYPE_ARMOUR, 0);

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CREATURE;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 0;
    createIn.cell = 0;
    createIn.direction = 3;
    createIn.kineticEnergy = 60;
    createIn.attack = 30;
    createIn.stepEnergy = 5;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    /* ReDMCSB CHAMPION.C F0313 lines 1336-1382 adds F0312 hand strength
     * to shield armour defense.  Deterministic F0312 baseline for this hand
     * is 54; Shield of Darc defense 100 gives HEAD (factor 4) 19 and TORSO
     * (factor 6) 28, then F0313 halves them to 9 and 14 before F0321 scales
     * the raw blunt impact to 55 HP damage. */
    assert(world.party.champions[1].hp.current == 45);
}

static void test_orch_projectile_champion_hit_applies_poison(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int sawExplosionAdvance = 0;
    (void)sawExplosionAdvance;
    int sawPoisonEvent = 0;
    (void)sawPoisonEvent;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 7; /* stale legacy mirror must not tag poison event */
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.direction = 1;
    world.party.championCount = 2;
    world.party.champions[1].present = 1;
    world.party.champions[1].hp.current = 100;
    world.party.champions[1].hp.maximum = 100;
    world.party.champions[1].cell = 1;
    world.party.champions[1].poisonDose = 0;
    world.lifecycle.champions[1].poisonEventCount = 254;
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, 3u) == 1);

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_MAGICAL;
    createIn.subtype = PROJECTILE_SUBTYPE_POISON_BOLT;
    createIn.ownerKind = PROJECTILE_OWNER_CREATURE;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 0;
    createIn.cell = 0;
    createIn.direction = 3;
    createIn.kineticEnergy = 80;
    createIn.attack = 32;
    createIn.stepEnergy = 10;
    createIn.poisonAttack = 12;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert(world.party.champions[1].hp.current == 67);
    assert(world.party.champions[1].poisonDose == 12);
    assert(world.lifecycle.champions[1].poisonEventCount == 255);
    assert(world.explosions.count == 1);
    assert(world.explosions.entries[0].explosionType == C006_EXPLOSION_POISON_BOLT);
    assert(world.explosions.entries[0].attack == 20);
    assert(world.explosions.entries[0].cell == 1);
    assert(world.explosions.entries[0].centered == 0);

    for (i = 0; i < world.timeline.count; ++i) {
        if (world.timeline.events[i].kind == TIMELINE_EVENT_EXPLOSION_ADVANCE &&
            world.timeline.events[i].fireAtTick == 102) {
            sawExplosionAdvance = 1;
        }
        if (world.timeline.events[i].kind == TIMELINE_EVENT_STATUS_TIMEOUT &&
            world.timeline.events[i].fireAtTick == 137 &&
            world.timeline.events[i].mapIndex == 0 &&
            world.timeline.events[i].mapX == 0 &&
            world.timeline.events[i].mapY == 0 &&
            world.timeline.events[i].aux0 == LIFECYCLE_STATUS_POISON &&
            world.timeline.events[i].aux1 == 11 &&
            world.timeline.events[i].aux4 == 1) {
            sawPoisonEvent = 1;
        }
    }
    assert(sawExplosionAdvance);
    assert(sawPoisonEvent);
}

static void test_orch_projectile_champion_hit_poison_kill_does_not_reschedule(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int sawChampionDown = 0;
    (void)sawChampionDown;
    int sawPoisonEvent = 0;
    (void)sawPoisonEvent;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 7;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.direction = 1;
    world.party.championCount = 2;
    world.party.champions[0].present = 1;
    world.party.champions[0].hp.current = 999;
    world.party.champions[0].hp.maximum = 999;
    world.party.champions[0].cell = 0;
    world.party.champions[1].present = 1;
    world.party.champions[1].hp.current = 34;
    world.party.champions[1].hp.maximum = 34;
    world.party.champions[1].cell = 1;
    world.party.champions[1].poisonDose = 0;
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, 3u) == 1);

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_MAGICAL;
    createIn.subtype = PROJECTILE_SUBTYPE_POISON_BOLT;
    createIn.ownerKind = PROJECTILE_OWNER_CREATURE;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 0;
    createIn.cell = 0;
    createIn.direction = 3;
    createIn.kineticEnergy = 80;
    createIn.attack = 32;
    createIn.stepEnergy = 10;
    createIn.poisonAttack = 128;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    {
        int rc = F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result);
        (void)rc;
        assert(rc == ORCH_OK);
    }
    assert(world.projectiles.count == 0);
    assert(world.party.champions[1].hp.current == 0);
    assert(world.party.champions[1].poisonDose == 128);
    assert(world.lifecycle.champions[1].poisonEventCount == 0);

    for (i = 0; i < result.emissionCount; ++i) {
        if (result.emissions[i].kind == EMIT_CHAMPION_DOWN &&
            result.emissions[i].payload[0] == 1) {
            sawChampionDown = 1;
        }
    }
    for (i = 0; i < world.timeline.count; ++i) {
        if (world.timeline.events[i].kind == TIMELINE_EVENT_STATUS_TIMEOUT &&
            world.timeline.events[i].aux0 == LIFECYCLE_STATUS_POISON &&
            world.timeline.events[i].aux4 == 1) {
            sawPoisonEvent = 1;
        }
    }
    assert(sawChampionDown);
    assert(!sawPoisonEvent);
}

static void test_orch_projectile_champion_hit_uses_f0321_magic_scale(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.direction = 1;
    world.party.championCount = 2;
    world.party.champions[1].present = 1;
    world.party.champions[1].hp.current = 100;
    world.party.champions[1].hp.maximum = 100;
    world.party.champions[1].cell = 1;
    world.party.champions[1].attributes[CHAMPION_ATTR_ANTIMAGIC] = 170;
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, 3u) == 1);

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_MAGICAL;
    createIn.subtype = PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    createIn.ownerKind = PROJECTILE_OWNER_CREATURE;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 0;
    createIn.cell = 0;
    createIn.direction = 3;
    createIn.kineticEnergy = 80;
    createIn.attack = 64;
    createIn.stepEnergy = 10;
    createIn.attackTypeCode = COMBAT_ATTACK_MAGIC;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    /* ReDMCSB CHAMPION.C F0321 lines 1878-1907: C5 magic uses
     * antimagic F0307 scaling and skips the armor-defense body scale.
     * raw 64 with antimagic 170 becomes 8, not the old raw 64; the later
     * vitality wound threshold is higher than 8 in this seeded fixture. */
    assert(world.party.champions[1].hp.current == 92);
    assert((world.party.champions[1].wounds &
            (COMBAT_WOUND_HEAD | COMBAT_WOUND_TORSO)) ==
           0);
}

static void test_orch_projectile_champion_hit_uses_f0313_rng_scale(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.direction = 1;
    world.party.championCount = 2;
    world.party.champions[1].present = 1;
    world.party.champions[1].hp.current = 100;
    world.party.champions[1].hp.maximum = 100;
    world.party.champions[1].cell = 1;
    world.party.champions[1].attributes[CHAMPION_ATTR_VITALITY] = 64;
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, 1u) == 1);

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CREATURE;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 0;
    createIn.cell = 0;
    createIn.direction = 3;
    createIn.kineticEnergy = 32;
    createIn.attack = 32;
    createIn.stepEnergy = 10;
    createIn.attackTypeCode = COMBAT_ATTACK_BLUNT;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    /* ReDMCSB CHAMPION.C F0321 calls F0313 for HEAD and TORSO, then runs
     * the separate wound-selection loop.  With seed 1 and vitality 64,
     * CEDT002.C RNG draws RANDOM(9)=0,6 for F0313 (avgDefense=1,
     * scaled=(32*129)>>6=64); RANDOM(128)=20, adjustedAttack=24;
     * wound loop: two RANDOM(8)=2 draws both hit slot 2, HEAD. */
    assert(world.party.champions[1].hp.current == 36);
    assert(world.masterRng.seed == 0x5c8e8a3cu);
    assert((world.party.champions[1].wounds &
            (COMBAT_WOUND_HEAD | COMBAT_WOUND_TORSO)) ==
           COMBAT_WOUND_HEAD);
}

static void test_orch_projectile_group_hit_applies_damage(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    unsigned short squareFirstThings[1];
    struct DungeonGroup_Compat groups[1];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(groups, 0, sizeof(groups));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(2 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;

    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = CREATURE_TYPE_SCREAMER;
    groups[0].count = 0;
    groups[0].health[0] = 1000;
    groups[0].cells = 0xFFu;
    world.creatureAICount = 1;
    world.creatureAI[0].stateKind = AI_STATE_WANDER;
    world.creatureAI[0].creatureType = groups[0].creatureType;
    world.creatureAI[0].groupMapIndex = 0;
    world.creatureAI[0].groupMapX = 2;
    world.creatureAI[0].groupMapY = 1;
    world.creatureAI[0].groupCells = groups[0].cells;
    world.creatureAI[0].lastSeenPartyTick = 100;
    world.creatureAI[0].reserved0 = 0;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 3;
    createIn.mapY = 1;
    createIn.cell = 0;
    createIn.direction = 3;
    createIn.kineticEnergy = 50;
    createIn.attack = 50;
    createIn.stepEnergy = 5;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    /* Screamer baseDefense=5: scaledAttack=(50<<6)/5=640.
     * Creature survives (1000-640=360 > 0), so aftermath schedules
     * CREATURE_REACTION instead of death smoke. */
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_CREATURE_REACTION);
    assert(world.timeline.events[0].mapIndex == 0);
    assert(world.timeline.events[0].mapX == 2);
    assert(world.timeline.events[0].mapY == 1);
    assert(world.timeline.events[0].aux0 == 0);
    assert(world.timeline.events[0].aux1 == CREATURE_TYPE_SCREAMER);
    assert(world.timeline.events[0].aux2 == DM1_EVENT_REACTION_HIT_BY_PROJECTILE);
    assert(groups[0].health[0] < 1000);
    assert(groups[0].health[0] > 0);
}

static void test_orch_projectile_fireball_heals_black_flame_without_reaction(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    unsigned short squareFirstThings[1];
    struct DungeonGroup_Compat groups[1];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(groups, 0, sizeof(groups));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(2 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;

    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = CREATURE_TYPE_BLACK_FLAME;
    groups[0].count = 0;
    groups[0].health[0] = 990;
    groups[0].cells = 0xFFu;
    world.creatureAICount = 1;
    world.creatureAI[0].stateKind = AI_STATE_WANDER;
    world.creatureAI[0].creatureType = groups[0].creatureType;
    world.creatureAI[0].groupMapIndex = 0;
    world.creatureAI[0].groupMapX = 2;
    world.creatureAI[0].groupMapY = 1;
    world.creatureAI[0].groupCells = groups[0].cells;
    world.creatureAI[0].lastSeenPartyTick = 100;
    world.creatureAI[0].reserved0 = 0;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_MAGICAL;
    createIn.subtype = PROJECTILE_SUBTYPE_FIREBALL;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 3;
    createIn.mapY = 1;
    createIn.cell = 0;
    createIn.direction = 3;
    createIn.kineticEnergy = 80;
    createIn.attack = 40;
    createIn.stepEnergy = 5;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    /* ReDMCSB PROJEXPL.C:F0217 lines 527-531 heals Black Flame and
     * jumps to T0217044 before F0190 damage, C30 reaction, and the
     * normal Fireball impact explosion branch. */
    assert(groups[0].health[0] == 1000);
    assert(world.explosions.count == 0);
    assert(world.timeline.count == 0);
}

static void test_orch_projectile_group_hit_at_zero_coordinate(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[6];
    unsigned short squareFirstThings[6];
    struct DungeonGroup_Compat groups[1];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(groups, 0, sizeof(groups));
    memset(squareFirstThings, 0xFF, sizeof(squareFirstThings));
    for (i = 0; i < 6; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[0] =
        square_for_test(DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 6;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 2;
    world.party.mapY = 1;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;

    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 6;
    things.groups = groups;
    things.groupCount = 1;
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = CREATURE_TYPE_GIANT_SCORPION;
    groups[0].count = 0;
    groups[0].health[0] = 100;
    groups[0].cells = 0xFFu;
    world.creatureAICount = 1;
    world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    world.creatureAI[0].creatureType = groups[0].creatureType;
    world.creatureAI[0].groupMapIndex = 0;
    world.creatureAI[0].groupMapX = 0;
    world.creatureAI[0].groupMapY = 0;
    world.creatureAI[0].groupCells = groups[0].cells;
    world.creatureAI[0].lastSeenPartyTick = 100;
    world.creatureAI[0].reserved0 = 0;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 1;
    createIn.mapY = 0;
    createIn.cell = 3;
    createIn.direction = 3;
    createIn.kineticEnergy = 80;
    createIn.attack = 40;
    createIn.stepEnergy = 10;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert(groups[0].health[0] < 100);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_CREATURE_REACTION);
    assert(world.timeline.events[0].mapIndex == 0);
    assert(world.timeline.events[0].mapX == 0);
    assert(world.timeline.events[0].mapY == 0);
    assert(world.timeline.events[0].aux0 == 0);
    assert(world.timeline.events[0].aux1 == CREATURE_TYPE_GIANT_SCORPION);
    assert(world.timeline.events[0].aux2 == DM1_EVENT_REACTION_HIT_BY_PROJECTILE);
}

static void test_orch_projectile_group_hit_all_kill_cleans_up_group(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    unsigned short squareFirstThings[1];
    struct DungeonGroup_Compat groups[1];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int sawKillNotify = 0;
    (void)sawKillNotify;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(groups, 0, sizeof(groups));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(2 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;

    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = CREATURE_TYPE_SCREAMER;
    groups[0].count = 0;
    groups[0].health[0] = 1;
    groups[0].cells = 0xFFu;
    world.creatureAICount = 1;
    world.creatureAI[0].stateKind = AI_STATE_WANDER;
    world.creatureAI[0].creatureType = groups[0].creatureType;
    world.creatureAI[0].groupMapIndex = 0;
    world.creatureAI[0].groupMapX = 2;
    world.creatureAI[0].groupMapY = 1;
    world.creatureAI[0].groupCells = groups[0].cells;
    world.creatureAI[0].reserved0 = 0;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 3;
    createIn.mapY = 1;
    createIn.cell = 0;
    createIn.direction = 3;
    createIn.kineticEnergy = 80;
    createIn.attack = 80;
    createIn.stepEnergy = 5;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert(groups[0].health[0] == 0);
    assert(groups[0].next == THING_NONE);
    assert(squareFirstThings[0] != make_thing(THING_TYPE_GROUP, 0));
    assert(world.creatureAICount == 0);
    assert(world.explosions.count == 1);
    assert(world.explosions.entries[0].explosionType == C040_EXPLOSION_SMOKE);
    assert(world.explosions.entries[0].mapIndex == 0);
    assert(world.explosions.entries[0].mapX == 2);
    assert(world.explosions.entries[0].mapY == 1);
    assert(world.explosions.entries[0].cell == EXPLOSION_CELL_CENTERED);
    assert(world.explosions.entries[0].attack == 110);
    assert(world.timeline.count == 2);
    {
        int sawExplosionAdvance = 0;
        int sawImpactSound = 0;
        for (i = 0; i < world.timeline.count; ++i) {
            if (world.timeline.events[i].kind == TIMELINE_EVENT_EXPLOSION_ADVANCE) {
                sawExplosionAdvance = 1;
            } else if (world.timeline.events[i].kind == TIMELINE_EVENT_PLAY_SOUND) {
                sawImpactSound = 1;
            }
        }
        assert(sawExplosionAdvance);
        assert(sawImpactSound);
    }
    for (i = 0; i < result.emissionCount; ++i) {
        if (result.emissions[i].kind == EMIT_KILL_NOTIFY &&
            result.emissions[i].payload[0] == 0 &&
            result.emissions[i].payload[2] ==
                COMBAT_OUTCOME_KILLED_ALL_CREATURES) {
            sawKillNotify = 1;
        }
    }
    assert(sawKillNotify);
}

static void test_orch_projectile_group_hit_killed_some_applies_f0190_side_effects(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[8];
    struct DungeonArmour_Compat armours[8];
    struct DungeonJunk_Compat junks[8];
    unsigned char rawGroupData[16];
    unsigned char rawWeaponData[32];
    unsigned char rawArmourData[32];
    unsigned char rawJunkData[32];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    unsigned short squareFirstThings[1];
    struct DungeonGroup_Compat groups[1];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TimelineEvent_Compat creatureEvent;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int sawKillNotify = 0;
    (void)sawKillNotify;
    int sawExplosionAdvance = 0;
    (void)sawExplosionAdvance;
    int sawProjectileReaction = 0;
    (void)sawProjectileReaction;
    int sawShiftedAspect = 0;
    (void)sawShiftedAspect;
    int sawShiftedBehavior = 0;
    (void)sawShiftedBehavior;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(weapons, 0, sizeof(weapons));
    memset(armours, 0, sizeof(armours));
    memset(junks, 0, sizeof(junks));
    memset(rawGroupData, 0xee, sizeof(rawGroupData));
    memset(rawWeaponData, 0, sizeof(rawWeaponData));
    memset(rawArmourData, 0, sizeof(rawArmourData));
    memset(rawJunkData, 0, sizeof(rawJunkData));
    for (i = 1; i < 8; ++i) weapons[i].next = THING_NONE;
    for (i = 0; i < 8; ++i) armours[i].next = THING_NONE;
    for (i = 0; i < 8; ++i) junks[i].next = THING_NONE;
    for (i = 0; i < 8; ++i) {
        rawWeaponData[(i * 4) + 0] = (unsigned char)(THING_NONE & 0xffu);
        rawWeaponData[(i * 4) + 1] = (unsigned char)(THING_NONE >> 8);
        rawWeaponData[(i * 4) + 2] = 0x7eu;
        rawArmourData[(i * 4) + 0] = (unsigned char)(THING_NONE & 0xffu);
        rawArmourData[(i * 4) + 1] = (unsigned char)(THING_NONE >> 8);
        rawArmourData[(i * 4) + 2] = 0x7du;
        rawJunkData[(i * 4) + 0] = (unsigned char)(THING_NONE & 0xffu);
        rawJunkData[(i * 4) + 1] = (unsigned char)(THING_NONE >> 8);
        rawJunkData[(i * 4) + 2] = 0x7cu;
    }
    /* DUNGEON.C F0166/F0516 allocates from native Next words. Index0
     * is the reserved pre-existing item; both its decoded and raw records
     * must be live so the two fixed Sword drops use free indices1 and2. */
    weapons[0].next = THING_ENDOFLIST;
    write_u16_le_for_test(rawWeaponData, weapons[0].next);
    things.weapons = weapons;
    things.weaponCount = 8;
    things.armours = armours;
    things.armourCount = 8;
    things.junks = junks;
    things.junkCount = 8;
    things.thingCounts[THING_TYPE_WEAPON] = 8;
    things.thingCounts[THING_TYPE_ARMOUR] = 8;
    things.thingCounts[THING_TYPE_JUNK] = 8;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeaponData;
    things.rawThingData[THING_TYPE_ARMOUR] = rawArmourData;
    things.rawThingData[THING_TYPE_JUNK] = rawJunkData;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(groups, 0, sizeof(groups));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(2 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;

    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    things.thingCounts[THING_TYPE_GROUP] = 1;
    things.rawThingData[THING_TYPE_GROUP] = rawGroupData;
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = CREATURE_TYPE_ANIMATED_ARMOUR;
    groups[0].count = 1;
    groups[0].health[0] = 1;
    groups[0].health[1] = 200;
    groups[0].cells = 0x09u; /* creature 0 in cell 1, creature 1 in cell 2. */
    /* F0514 follows the raw DUNGEON group Next word when appending fixed
     * possessions to this existing square Thing chain. */
    write_u16_le_for_test(rawGroupData, groups[0].next);
    dungeon.loaded = 1;
    {
        static unsigned short columnFirstThingCounts[4];
        /* Only (x=2,y=1) owns a Thing list; column bases count lists in
         * preceding columns, giving [0, 0, 0, 1] for this 4x3 map. */
        columnFirstThingCounts[0] = 0;
        columnFirstThingCounts[1] = 0;
        columnFirstThingCounts[2] = 0;
        columnFirstThingCounts[3] = 1;
        dungeon.columnsCumulativeSquareFirstThingCount =
            columnFirstThingCounts;
        dungeon.dungeonColumnCount = 4;
    }
    groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    world.creatureAICount = 1;
    world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    world.creatureAI[0].creatureType = groups[0].creatureType;
    world.creatureAI[0].groupMapIndex = 0;
    world.creatureAI[0].groupMapX = 2;
    world.creatureAI[0].groupMapY = 1;
    world.creatureAI[0].groupCells = groups[0].cells;
    world.creatureAI[0].lastSeenPartyTick = 100;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 3;
    createIn.mapY = 1;
    createIn.cell = 0;
    createIn.direction = 3;
    createIn.kineticEnergy = 80;
    createIn.attack = 80;
    createIn.stepEnergy = 5;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&creatureEvent, 0, sizeof(creatureEvent));
    creatureEvent.kind = TIMELINE_EVENT_CREATURE_REACTION;
    creatureEvent.fireAtTick = 140;
    creatureEvent.mapIndex = 0;
    creatureEvent.mapX = 2;
    creatureEvent.mapY = 1;
    creatureEvent.aux0 = 0;
    creatureEvent.aux2 = DM1_EVENT_UPDATE_ASPECT_CREATURE_0;
    world.timeline.events[world.timeline.count++] = creatureEvent;
    creatureEvent.aux2 = DM1_EVENT_UPDATE_ASPECT_CREATURE_0 + 1;
    world.timeline.events[world.timeline.count++] = creatureEvent;
    creatureEvent.aux2 = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
    world.timeline.events[world.timeline.count++] = creatureEvent;
    creatureEvent.aux2 = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 + 1;
    world.timeline.events[world.timeline.count++] = creatureEvent;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert(groups[0].count == 0);
    assert(groups[0].health[0] == 200);
    assert(squareFirstThings[0] == make_thing(THING_TYPE_GROUP, 0));
    assert(read_u16_le_for_test(rawGroupData + 0) == groups[0].next);
    assert(read_u16_le_for_test(rawGroupData + 2) == groups[0].slot);
    assert(rawGroupData[4] == groups[0].creatureType);
    assert(rawGroupData[5] == groups[0].cells);
    assert(read_u16_le_for_test(rawGroupData + 6) == groups[0].health[0]);
    assert(read_u16_le_for_test(rawGroupData + 8) == groups[0].health[1]);
    assert(read_u16_le_for_test(rawGroupData + 10) == groups[0].health[2]);
    assert(read_u16_le_for_test(rawGroupData + 12) == groups[0].health[3]);
    assert(((read_u16_le_for_test(rawGroupData + 14) >> 5) & 0x03u) ==
           groups[0].count);
    assert(world.explosions.count == 1);
    assert(world.explosions.entries[0].explosionType == C040_EXPLOSION_SMOKE);
    assert(world.explosions.entries[0].mapIndex == 0);
    assert(world.explosions.entries[0].mapX == 2);
    assert(world.explosions.entries[0].mapY == 1);
    assert(world.explosions.entries[0].cell == 1);
    assert(world.explosions.entries[0].attack == 110);
    assert(groups[0].next != THING_ENDOFLIST);
    assert(THING_GET_TYPE(groups[0].next) == THING_TYPE_ARMOUR);
    assert(armours[0].type == 41);
    assert(armours[0].cursed == 1);
    assert(weapons[1].type == 10);
    assert(weapons[1].cursed == 1);
    assert(weapons[2].type == 10);
    assert(weapons[2].cursed == 1);
    assert(read_u16_le_for_test(rawArmourData + 0) == armours[0].next);
    assert(read_u16_le_for_test(rawArmourData + 2) == 0x0129u);
    assert(read_u16_le_for_test(rawWeaponData + 4) == weapons[1].next);
    assert(read_u16_le_for_test(rawWeaponData + 6) == 0x010au);
    assert(read_u16_le_for_test(rawWeaponData + 8) == weapons[2].next);
    assert(read_u16_le_for_test(rawWeaponData + 10) == 0x010au);

    for (i = 0; i < result.emissionCount; ++i) {
        if (result.emissions[i].kind == EMIT_KILL_NOTIFY &&
            result.emissions[i].payload[0] == 0 &&
            result.emissions[i].payload[2] ==
                COMBAT_OUTCOME_KILLED_SOME_CREATURES) {
            sawKillNotify = 1;
        }
    }
    for (i = 0; i < world.timeline.count; ++i) {
        if (world.timeline.events[i].kind == TIMELINE_EVENT_EXPLOSION_ADVANCE) {
            sawExplosionAdvance = 1;
        }
        if (world.timeline.events[i].kind == TIMELINE_EVENT_CREATURE_REACTION) {
            if (world.timeline.events[i].aux2 == DM1_EVENT_REACTION_HIT_BY_PROJECTILE) {
                sawProjectileReaction = 1;
            }
            if (world.timeline.events[i].aux2 == DM1_EVENT_UPDATE_ASPECT_CREATURE_0) {
                sawShiftedAspect++;
            }
            if (world.timeline.events[i].aux2 == DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) {
                sawShiftedBehavior++;
            }
            assert(world.timeline.events[i].aux2 !=
                   DM1_EVENT_UPDATE_ASPECT_CREATURE_0 + 1);
            assert(world.timeline.events[i].aux2 !=
                   DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 + 1);
        }
    }
    assert(sawKillNotify);
    assert(sawExplosionAdvance);
    assert(sawProjectileReaction);
    assert(sawShiftedAspect == 1);
    assert(sawShiftedBehavior == 1);
}

static void test_orch_projectile_group_hit_keeps_thrown_sharp_weapon(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[12];
    unsigned char rawGroupData[16];
    unsigned char rawWeaponData[8];
    unsigned char rawJunkData[8];
    unsigned short squareFirstThings[1];
    struct DungeonGroup_Compat groups[1];
    struct ProjectileCreateInput_Compat createIn;
    struct TimelineEvent_Compat firstMove;
    (void)firstMove;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(groups, 0, sizeof(groups));
    memset(rawGroupData, 0, sizeof(rawGroupData));
    memset(rawWeaponData, 0, sizeof(rawWeaponData));
    memset(rawJunkData, 0, sizeof(rawJunkData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    for (i = 0; i < 12; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(2 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 4;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 12;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;

    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    things.thingCounts[THING_TYPE_GROUP] = 1;
    things.thingCounts[THING_TYPE_WEAPON] = 2;
    things.thingCounts[THING_TYPE_JUNK] = 2;
    things.rawThingData[THING_TYPE_GROUP] = rawGroupData;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeaponData;
    things.rawThingData[THING_TYPE_JUNK] = rawJunkData;
    weapons[0].type = 27; /* ReDMCSB C27_WEAPON_ARROW. */
    weapons[0].next = THING_ENDOFLIST;
    junks[0].next = THING_ENDOFLIST;
    groups[0].next = THING_ENDOFLIST;
    groups[0].slot = make_thing(THING_TYPE_JUNK, 0);
    groups[0].creatureType = CREATURE_TYPE_WIZARD_EYE;
    groups[0].count = 0;
    groups[0].health[0] = 100;
    groups[0].cells = 0xFFu;
    write_u16_le_for_test(rawGroupData + 0, groups[0].next);
    write_u16_le_for_test(rawGroupData + 2, groups[0].slot);
    write_u16_le_for_test(rawWeaponData + 0, weapons[0].next);
    write_u16_le_for_test(rawWeaponData + 2, (unsigned short)weapons[0].type);
    write_u16_le_for_test(rawJunkData + 0, junks[0].next);
    world.creatureAICount = 1;
    world.creatureAI[0].stateKind = AI_STATE_WANDER;
    world.creatureAI[0].creatureType = groups[0].creatureType;
    world.creatureAI[0].groupMapIndex = 0;
    world.creatureAI[0].groupMapX = 2;
    world.creatureAI[0].groupMapY = 1;
    world.creatureAI[0].groupCells = groups[0].cells;
    world.creatureAI[0].lastSeenPartyTick = 100;
    world.creatureAI[0].reserved0 = 0;

    memset(&createIn, 0, sizeof(createIn));
    createIn.category = PROJECTILE_CATEGORY_KINETIC;
    createIn.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    createIn.ownerKind = PROJECTILE_OWNER_CHAMPION;
    createIn.ownerIndex = 0;
    createIn.mapIndex = 0;
    createIn.mapX = 3;
    createIn.mapY = 1;
    createIn.cell = 0;
    createIn.direction = 3;
    createIn.kineticEnergy = 10;
    createIn.attack = 10;
    createIn.stepEnergy = 5;
    createIn.currentTick = 100;
    createIn.firstMoveGraceFlag = 0;
    assert(F0810_PROJECTILE_Create_Compat(
        &createIn, &world.projectiles, &slot, &firstMove) == 1);
    world.projectiles.entries[slot].reserved1 = make_thing(THING_TYPE_WEAPON, 0);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstMove) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.projectiles.count == 0);
    assert(groups[0].health[0] > 0);
    assert(groups[0].slot == make_thing(THING_TYPE_JUNK, 0));
    assert(junks[0].next == make_thing(THING_TYPE_WEAPON, 0));
    assert(weapons[0].next == THING_ENDOFLIST);
    assert(read_u16_le_for_test(rawGroupData + 2) == groups[0].slot);
    assert(read_u16_le_for_test(rawGroupData + 2) ==
           make_thing(THING_TYPE_JUNK, 0));
    assert(read_u16_le_for_test(rawJunkData + 0) ==
           make_thing(THING_TYPE_WEAPON, 0));
    assert(read_u16_le_for_test(rawWeaponData + 0) == THING_ENDOFLIST);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_CREATURE_REACTION);
    assert(world.timeline.events[0].aux1 == CREATURE_TYPE_WIZARD_EYE);
}

static void test_orch_f0266_group_move_precheck_keeps_thrown_sharp_weapon(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonProjectile_Compat dungeonProjectiles[1];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[3];
    unsigned short squareFirstThings[2];
    struct DungeonGroup_Compat groups[1];
    struct TimelineEvent_Compat creatureTick;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(groups, 0, sizeof(groups));
    memset(dungeonProjectiles, 0, sizeof(dungeonProjectiles));
    for (i = 0; i < 3; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[0] =
        square_for_test(DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareData[1] =
        square_for_test(DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    squareFirstThings[1] = make_thing(THING_TYPE_PROJECTILE, 0);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 1;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 3;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 2;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;

    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 2;
    things.groups = groups;
    things.groupCount = 1;
    things.projectiles = dungeonProjectiles;
    things.projectileCount = 1;
    weapons[0].type = 27; /* ReDMCSB C27_WEAPON_ARROW. */
    weapons[0].next = THING_ENDOFLIST;
    junks[0].next = THING_ENDOFLIST;
    groups[0].next = THING_ENDOFLIST;
    groups[0].slot = make_thing(THING_TYPE_JUNK, 0);
    groups[0].creatureType = CREATURE_TYPE_WIZARD_EYE;
    groups[0].count = 0;
    groups[0].health[0] = 100;
    groups[0].cells = 0xFFu;
    dungeonProjectiles[0].next = THING_ENDOFLIST;
    dungeonProjectiles[0].slot = make_thing(THING_TYPE_WEAPON, 0);
    dungeonProjectiles[0].kineticEnergy = 10;
    dungeonProjectiles[0].attack = 10;
    dungeonProjectiles[0].eventIndex = 0;

    world.creatureAICount = 1;
    world.creatureAI[0].stateKind = AI_STATE_WANDER;
    world.creatureAI[0].creatureType = groups[0].creatureType;
    world.creatureAI[0].groupMapIndex = 0;
    world.creatureAI[0].groupMapX = 0;
    world.creatureAI[0].groupMapY = 0;
    world.creatureAI[0].groupDirection = DIR_EAST;
    world.creatureAI[0].groupCells = groups[0].cells;
    world.creatureAI[0].lastSeenPartyTick = 100;
    world.creatureAI[0].reserved0 = 0;

    memset(&creatureTick, 0, sizeof(creatureTick));
    creatureTick.kind = TIMELINE_EVENT_CREATURE_TICK;
    creatureTick.fireAtTick = 101;
    creatureTick.mapIndex = 0;
    creatureTick.mapX = 0;
    creatureTick.mapY = 0;
    creatureTick.aux0 = 0;
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &creatureTick) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(groups[0].health[0] > 0);
    assert(groups[0].health[0] < 100);
    assert(groups[0].slot == make_thing(THING_TYPE_JUNK, 0));
    assert(junks[0].next == make_thing(THING_TYPE_WEAPON, 0));
    assert(weapons[0].next == THING_ENDOFLIST);
    assert(dungeonProjectiles[0].next == THING_NONE);
    assert(dungeonProjectiles[0].eventIndex == 0xFFFFu);
    assert(squareFirstThings[0] == THING_ENDOFLIST);
    assert(squareFirstThings[1] == make_thing(THING_TYPE_GROUP, 0));
    assert(world.creatureAI[0].groupMapX == 1);
    assert(world.creatureAI[0].groupMapY == 0);
}

static void check_orch_explosion_group_damage(int zeroRoll) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonGroup_Compat groups[1];
    struct ExplosionCreateInput_Compat explosionIn;
    struct TimelineEvent_Compat firstAdvance;
    (void)firstAdvance;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    unsigned char rawGroupData[16] = {0};
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(groups, 0, sizeof(groups));
    for (i = 0; i < 9; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }
    squareData[(1 * 3) + 1] =
        square_for_test(DUNGEON_ELEMENT_CORRIDOR, DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    if (zeroRoll) world.masterRng.seed = 11;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;

    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    if (zeroRoll) {
        things.thingCounts[THING_TYPE_GROUP] = 1;
        things.rawThingData[THING_TYPE_GROUP] = rawGroupData;
    }
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = zeroRoll ? 1 : 0;
    groups[0].count = 0;
    groups[0].health[0] = 200;
    groups[0].cells = 0xFFu;
    world.creatureAICount = 1;
    world.creatureAI[0].stateKind = AI_STATE_WANDER;
    world.creatureAI[0].creatureType = 0;
    world.creatureAI[0].groupMapIndex = 0;
    world.creatureAI[0].groupMapX = 1;
    world.creatureAI[0].groupMapY = 1;
    world.creatureAI[0].reserved0 = 0;

    memset(&explosionIn, 0, sizeof(explosionIn));
    explosionIn.explosionType = zeroRoll ? C007_EXPLOSION_POISON_CLOUD : C000_EXPLOSION_FIREBALL;
    explosionIn.attack = zeroRoll ? 1 : 80;
    explosionIn.mapIndex = 0;
    explosionIn.mapX = 1;
    explosionIn.mapY = 1;
    explosionIn.cell = 2;
    explosionIn.currentTick = 100;
    explosionIn.creatorProjectileSlot = -1;
    assert(F0821_EXPLOSION_Create_Compat(
        &explosionIn, &world.explosions, &slot, &firstAdvance) == 1);
    assert(slot == 0);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstAdvance) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.explosions.count == 0);
    /* PROJEXPL.C F0220:855-857: a group that survives the cloud reacts to
     * the danger on its square. */
    assert(world.timeline.count == (zeroRoll ? 1 : 0));
    if (zeroRoll) {
        assert(world.timeline.events[0].kind == TIMELINE_EVENT_CREATURE_REACTION);
        assert(world.timeline.events[0].aux2 == DM1_EVENT_REACTION_DANGER_ON_SQUARE);
        /* Swamp slime resistance 14, seed 11: cloud AoE, F0192 and
         * F0191 consume three draws. F0192 yields 1, F0191 yields 0. */
        assert(world.masterRng.seed == 1190727812u);
        assert(groups[0].health[0] == 200);
    } else {
        assert(groups[0].health[0] < 200);
        assert(groups[0].health[0] > 0);
    }
}

static void test_orch_explosion_advance_applies_group_damage(void) {
    check_orch_explosion_group_damage(0);
    check_orch_explosion_group_damage(1);
}

static void test_orch_explosion_advance_applies_party_damage(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    struct ExplosionCreateInput_Compat explosionIn;
    struct TimelineEvent_Compat firstAdvance;
    (void)firstAdvance;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 9; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 1;
    world.party.mapY = 1;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].wounds = 0;

    memset(&explosionIn, 0, sizeof(explosionIn));
    explosionIn.explosionType = C000_EXPLOSION_FIREBALL;
    explosionIn.attack = 40;
    explosionIn.mapIndex = 0;
    explosionIn.mapX = 1;
    explosionIn.mapY = 1;
    explosionIn.cell = 2;
    explosionIn.currentTick = 100;
    explosionIn.creatorProjectileSlot = -1;
    assert(F0821_EXPLOSION_Create_Compat(
        &explosionIn, &world.explosions, &slot, &firstAdvance) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstAdvance) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK);
    assert(world.explosions.count == 0);
    assert(world.timeline.count == 0);
    assert(world.party.champions[0].hp.current < 100);
    assert(world.party.champions[0].hp.current > 0);
    /* ReDMCSB CHAMPION.C F0321 does not add all allowed party-fireball
     * wounds.  It selects actual bits through the post-damage vitality/RNG
     * loop instead of blindly OR-ing the full allowed mask. */
    assert((world.party.champions[0].wounds &
            (COMBAT_WOUND_READY_HAND | COMBAT_WOUND_ACTION_HAND |
             COMBAT_WOUND_HEAD | COMBAT_WOUND_TORSO |
             COMBAT_WOUND_LEGS | COMBAT_WOUND_FEET)) !=
           (COMBAT_WOUND_READY_HAND | COMBAT_WOUND_ACTION_HAND |
            COMBAT_WOUND_HEAD | COMBAT_WOUND_TORSO |
            COMBAT_WOUND_LEGS | COMBAT_WOUND_FEET));
}

static void test_orch_explosion_advance_fire_shield_blocks_party_damage(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    struct ExplosionCreateInput_Compat explosionIn;
    struct TimelineEvent_Compat firstAdvance;
    (void)firstAdvance;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 9; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 1;
    world.party.mapY = 1;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].wounds = 0;
    world.magic.fireShieldDefense = 255;

    memset(&explosionIn, 0, sizeof(explosionIn));
    explosionIn.explosionType = C000_EXPLOSION_FIREBALL;
    explosionIn.attack = 40;
    explosionIn.mapIndex = 0;
    explosionIn.mapX = 1;
    explosionIn.mapY = 1;
    explosionIn.cell = 2;
    explosionIn.currentTick = 100;
    explosionIn.creatorProjectileSlot = -1;
    assert(F0821_EXPLOSION_Create_Compat(
        &explosionIn, &world.explosions, &slot, &firstAdvance) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstAdvance) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) ==
           ORCH_OK);
    assert(world.explosions.count == 0);
    assert(world.timeline.count == 0);
    assert(world.party.champions[0].hp.current == 100);
    assert(world.party.champions[0].wounds == 0);
}

static void test_orch_explosion_advance_emits_party_champion_down(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    struct ExplosionCreateInput_Compat explosionIn;
    struct TimelineEvent_Compat firstAdvance;
    (void)firstAdvance;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int slot = -1;
    (void)slot;
    int i;
    int sawDown = 0;
    (void)sawDown;
    int sawPartyDead = 0;
    (void)sawPartyDead;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    for (i = 0; i < 9; ++i) {
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    }

    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    world.dungeon = &dungeon;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 1;
    world.party.mapY = 1;
    world.party.champions[0].hp.current = 1;
    world.party.champions[0].wounds = 0;

    memset(&explosionIn, 0, sizeof(explosionIn));
    explosionIn.explosionType = C000_EXPLOSION_FIREBALL;
    explosionIn.attack = 40;
    explosionIn.mapIndex = 0;
    explosionIn.mapX = 1;
    explosionIn.mapY = 1;
    explosionIn.cell = 2;
    explosionIn.currentTick = 100;
    explosionIn.creatorProjectileSlot = -1;
    assert(F0821_EXPLOSION_Create_Compat(
        &explosionIn, &world.explosions, &slot, &firstAdvance) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &firstAdvance) == 1);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) ==
           ORCH_PARTY_DEAD);
    assert(world.explosions.count == 0);
    assert(world.timeline.count == 0);
    assert(world.party.champions[0].hp.current == 0);
    assert(world.partyDead == 1);

    for (i = 0; i < result.emissionCount; ++i) {
        if (result.emissions[i].kind == EMIT_CHAMPION_DOWN &&
            result.emissions[i].payload[0] == 0) {
            sawDown = 1;
        }
        if (result.emissions[i].kind == EMIT_PARTY_DEAD) {
            sawPartyDead = 1;
        }
    }
    assert(sawDown);
    assert(sawPartyDead);
}

static void test_champion_cell_serializes_through_reserved_v1_byte(void) {
    struct ChampionState_Compat champion;
    struct ChampionState_Compat decoded;
    struct PartyState_Compat party;
    unsigned char championBuf[CHAMPION_SERIALIZED_SIZE];
    (void)championBuf;
    unsigned char partyV1[PARTY_SERIALIZED_V1_SIZE];

    F0600_CHAMPION_InitEmpty_Compat(&champion);
    champion.present = 1;
    champion.cell = 3;
    champion.direction = 2;
    assert(F0602_CHAMPION_Serialize_Compat(
        &champion, championBuf, sizeof(championBuf)) == CHAMPION_SERIALIZED_SIZE);
    assert(championBuf[13] == 3);
    memset(&decoded, 0, sizeof(decoded));
    assert(F0603_CHAMPION_Deserialize_Compat(
        &decoded, championBuf, sizeof(championBuf)) == CHAMPION_SERIALIZED_SIZE);
    assert(decoded.cell == 3);
    assert(decoded.direction == 2);

    memset(partyV1, 0, sizeof(partyV1));
    partyV1[0] = 1;
    partyV1[32 + 0] = 1;
    partyV1[32 + 10] = 1;
    partyV1[32 + 13] = 2;
    memset(&party, 0, sizeof(party));
    assert(F0605_PARTY_Deserialize_Compat(
        &party, partyV1, sizeof(partyV1)) == PARTY_SERIALIZED_V1_SIZE);
    assert(party.champions[0].present == 1);
    assert(party.champions[0].direction == 1);
    assert(party.champions[0].cell == 2);
}

static void test_orch_cmd_attack_emits_live_f0312_skill_bonus_snapshot(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct TickInput_Compat input;
    struct TickResult_Compat result;

    init_world(&world, &things, weapons, junks);
    world.party.champions[0].skillLevels[CHAMPION_SKILL_FIGHTER] = 0;
    world.party.champions[0].skillLevels[CHAMPION_SKILL_NINJA] = 0;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_NINJA].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_THROW].experience = 500;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 2;
    input.reserved2 = CMD_ATTACK_RESERVED2_LEGACY_MARKER_VALID;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 1);
    assert(result.emissions[0].kind == EMIT_DAMAGE_DEALT);
    assert(result.emissions[0].payload[0] == 0);
    assert(result.emissions[0].payload[1] == 2);
    assert(result.emissions[0].payload[3] == 4);
}

static void test_orch_cmd_attack_prefers_live_action_hand_weapon_class(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    DM1_WeaponInfo info;
    (void)info;

    init_world(&world, &things, weapons, junks);
    weapons[0].type = 8; /* ReDMCSB DUNGEON.C weapon type 8: DAGGER, class 2. */
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].skillLevels[CHAMPION_SKILL_FIGHTER] = 0;
    world.party.champions[0].skillLevels[CHAMPION_SKILL_NINJA] = 0;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_NINJA].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_THROW].experience = 500;

    assert(F0888_ORCH_GetChampionActionHandWeaponInfo_Compat(
        &world, 0, &info) == 1);
    assert(info.weight == 5);
    assert(info.weaponClass == 2);
    assert(info.strength == 10);
    assert(info.kineticEnergy == 19);
    assert(info.attributes == 0x0200);
    assert(F0888_ORCH_GetChampionActionHandWeaponClass_Compat(&world, 0) == 2);

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 0; /* Fallback would be swing-only; live dagger wins. */
    input.reserved2 = CMD_ATTACK_RESERVED2_LEGACY_MARKER_VALID;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 1);
    assert(result.emissions[0].kind == EMIT_DAMAGE_DEALT);
    assert(result.emissions[0].payload[0] == 0);
    assert(result.emissions[0].payload[1] == 2);
    assert(result.emissions[0].payload[3] == 4);
}

static void test_orch_cmd_attack_unresolved_weapon_without_marker_is_noop(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    uint32_t seedBefore;
    (void)seedBefore;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, 9753) == 1);
    seedBefore = world.masterRng.seed;

    weapons[0].type = 8;
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].stamina.current = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 0;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 0);
    assert(world.masterRng.seed == seedBefore);
    assert(world.party.champions[0].stamina.current == 100);
}

static void test_orch_creature_snapshot_uses_live_group_and_profile(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    struct CombatantCreatureSnapshot_Compat snapshot;
    (void)snapshot;

    init_world(&world, &things, weapons, junks);
    memset(groups, 0, sizeof(groups));
    groups[0].creatureType = 0; /* Giant Scorpion, profile C00. */
    groups[0].count = 0;       /* One live creature. */
    groups[0].health[0] = 77;
    things.groups = groups;
    things.groupCount = 1;

    assert(F0888_ORCH_GetCreatureSnapshot_Compat(
        &world, 0, 0, 6, &snapshot) == 1);
    assert(snapshot.creatureType == 0);
    assert(snapshot.attack == 150);
    assert(snapshot.defense == 55);
    assert(snapshot.dexterity == 55);
    assert(snapshot.baseHealth == 150);
    assert(snapshot.poisonAttack == 240);
    assert(snapshot.attackType == COMBAT_ATTACK_SHARP);
    assert(snapshot.attributes == 0x0482);
    assert(snapshot.woundProbabilities == 0xFD40);
    assert(snapshot.properties == 0x29AB);
    assert(snapshot.doubledMapDifficulty == 6);
    assert(snapshot.creatureDifficulty == 10);
    assert(snapshot.creatureIndex == 0);
    assert(snapshot.healthBefore == 77);
    assert(snapshot.isCandidateInvulnerable == 0);

    assert(F0888_ORCH_GetCreatureSnapshot_Compat(
        &world, 0, 1, 6, &snapshot) == 0);
    assert(snapshot.creatureType == -1);
    assert(snapshot.creatureIndex == -1);
}

static int run_live_cmd_attack_damage_attempt(unsigned int seed,
                                              int actionIndex,
                                              int* outDamage,
                                              int* outBefore,
                                              int* outAfter) {
                                                  (void)seed;
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    unsigned char rawWeapons[8] = {0};
    struct TickInput_Compat input;
    struct TickResult_Compat result;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, seed) == 1);

    weapons[0].type = 8; /* ReDMCSB DUNGEON.C weapon type 8: DAGGER. */
    bind_native_action_weapon_for_test(&things, rawWeapons);
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_NINJA].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_THROW].experience = 500;

    memset(groups, 0, sizeof(groups));
    groups[0].creatureType = 0; /* Giant Scorpion, profile C00. */
    groups[0].count = 0;
    groups[0].health[0] = 200;
    things.groups = groups;
    things.groupCount = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 0; /* Live path treats this as group index. */
    input.reserved = 0;    /* Creature slot. */
    if (actionIndex >= 0) {
        input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
            (unsigned int)actionIndex;
    }

    {
        struct DungeonViewLight_Compat light;
        assert(F0890b_ORCH_ComputeDungeonViewLight_Compat(&world, &light) == 1);
        assert(light.litTorchCount == 0 && light.paletteIndex == 5);
    }
    *outBefore = groups[0].health[0];
    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    if (result.emissionCount != 1) {
        int diagnosticIndex;
        fprintf(stderr, "damage fixture seed%u action%d emissions%d weapon%d next%04x loaded%d groups%d hp%u stamina%u rng%08x\n",
                seed, actionIndex, result.emissionCount, weapons[0].type,
                weapons[0].next, things.loaded, things.groupCount,
                world.party.champions[0].hp.current, world.party.champions[0].stamina.current,
                world.masterRng.seed);
        for (diagnosticIndex = 0; diagnosticIndex < result.emissionCount && diagnosticIndex < 6; ++diagnosticIndex)
            fprintf(stderr, " emission%d kind%d data%d/%d/%d/%d\n", diagnosticIndex,
                    result.emissions[diagnosticIndex].kind,
                    result.emissions[diagnosticIndex].payload[0],
                    result.emissions[diagnosticIndex].payload[1],
                    result.emissions[diagnosticIndex].payload[2],
                    result.emissions[diagnosticIndex].payload[3]);
    }
    assert(result.emissionCount == 1);
    assert(result.emissions[0].kind == EMIT_DAMAGE_DEALT);
    assert(result.emissions[0].payload[0] == 0);
    assert(result.emissions[0].payload[1] == 0);
    assert(groups[0].health[0] <= *outBefore);

    *outDamage = result.emissions[0].payload[2];
    *outAfter = groups[0].health[0];
    return *outDamage > 0 && *outAfter < *outBefore;
}

static void test_orch_cmd_attack_applies_live_group_damage(void) {
    int sawMutation = 0;
    int damage = 0;
    int before = 0;
    int after = 0;
    unsigned int seed;

    for (seed = 1; seed <= 64 && !sawMutation; ++seed) {
        sawMutation = run_live_cmd_attack_damage_attempt(
            seed, -1, &damage, &before, &after);
    }

    assert(sawMutation == 1);
    assert(damage > 0);
    assert(after == before - damage || after == 0);
}

static int run_live_cmd_attack_f0231_side_effect_attempt(
    unsigned int seed,
    int forceWeakChampion,
    int* outDamage,
    int* outStaminaBefore,
    int* outStaminaAfter,
    int* outXpBefore,
    int* outXpAfter) {
        (void)seed;
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    unsigned char rawWeapons[8] = {0};
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct ChampionState_Compat* champion;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, seed) == 1);
    world.gameTick = 20;
    world.lifecycle.lastCreatureAttackTime = 20;

    weapons[0].type = 8; /* ReDMCSB DUNGEON.C weapon type 8: DAGGER. */
    bind_native_action_weapon_for_test(&things, rawWeapons);
    champion = &world.party.champions[0];
    champion->inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    champion->hp.current = 100;
    champion->stamina.current = 100;
    champion->stamina.maximum = 100;
    champion->attributes[CHAMPION_ATTR_STRENGTH] =
        (unsigned char)(forceWeakChampion ? 0 : 100);
    champion->attributes[CHAMPION_ATTR_DEXTERITY] =
        (unsigned char)(forceWeakChampion ? 0 : 100);
    champion->attributes[CHAMPION_ATTR_VITALITY] = 100;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience =
            forceWeakChampion ? 0 : 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience =
            forceWeakChampion ? 0 : 500;

    memset(groups, 0, sizeof(groups));
    groups[0].creatureType = forceWeakChampion ? 9 : 0;
    groups[0].count = 0;
    groups[0].health[0] = 200;
    things.groups = groups;
    things.groupCount = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 0;
    input.reserved = 0;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)DM1_ACTION_SWING;

    *outStaminaBefore = champion->stamina.current;
    *outXpBefore = world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience;
    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 1);
    assert(result.emissions[0].kind == EMIT_DAMAGE_DEALT);
    *outDamage = result.emissions[0].payload[2];
    *outStaminaAfter = champion->stamina.current;
    *outXpAfter = world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience;
    return *outDamage > 0;
}

static void test_orch_cmd_attack_awards_f0231_xp_and_hit_stamina(void) {
    int sawHit = 0;
    int damage = 0;
    int staminaBefore = 0;
    int staminaAfter = 0;
    int xpBefore = 0;
    int xpAfter = 0;
    unsigned int seed;

    for (seed = 1; seed <= 128 && !sawHit; ++seed) {
        sawHit = run_live_cmd_attack_f0231_side_effect_attempt(
            seed, 0, &damage, &staminaBefore, &staminaAfter,
            &xpBefore, &xpAfter);
    }

    assert(sawHit == 1);
    assert(damage > 0);
    assert(staminaBefore == 100);
    assert(staminaAfter >= 93 && staminaAfter <= 96);
    assert(xpAfter > xpBefore);
}

static void test_orch_cmd_attack_spends_f0231_miss_stamina_without_xp(void) {
    int sawMiss = 0;
    int damage = 0;
    int staminaBefore = 0;
    int staminaAfter = 0;
    int xpBefore = 0;
    int xpAfter = 0;
    unsigned int seed;

    for (seed = 1; seed <= 256 && !sawMiss; ++seed) {
        int hit = run_live_cmd_attack_f0231_side_effect_attempt(
            seed, 1, &damage, &staminaBefore, &staminaAfter,
            &xpBefore, &xpAfter);
        sawMiss = !hit;
    }

    assert(sawMiss == 1);
    assert(damage == 0);
    assert(staminaBefore == 100);
    assert(staminaAfter == 97 || staminaAfter == 98);
    assert(xpAfter == xpBefore);
}

static void test_orch_cmd_attack_f0231_stamina_underflow_emits_down(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    unsigned char rawWeapons[8] = {0};
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct ChampionState_Compat* champion;
    int sawDown = 0;
    (void)sawDown;
    int i;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, 1u) == 1);
    world.gameTick = 20;
    world.lifecycle.lastCreatureAttackTime = 20;

    weapons[0].type = 8;
    bind_native_action_weapon_for_test(&things, rawWeapons);
    champion = &world.party.champions[0];
    champion->inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    champion->hp.current = 1;
    champion->hp.maximum = 100;
    champion->stamina.current = 0;
    champion->stamina.maximum = 100;
    champion->attributes[CHAMPION_ATTR_STRENGTH] = 0;
    champion->attributes[CHAMPION_ATTR_DEXTERITY] = 0;
    champion->attributes[CHAMPION_ATTR_VITALITY] = 100;

    memset(groups, 0, sizeof(groups));
    groups[0].creatureType = 9;
    groups[0].count = 0;
    groups[0].health[0] = 200;
    things.groups = groups;
    things.groupCount = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 0;
    input.reserved = 0;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)DM1_ACTION_SWING;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(champion->hp.current == 0);
    assert(champion->stamina.current == 0);
    for (i = 0; i < result.emissionCount; ++i) {
        if (result.emissions[i].kind == EMIT_CHAMPION_DOWN &&
            result.emissions[i].payload[0] == 0) {
            sawDown = 1;
        }
    }
    assert(sawDown == 1);
}

static int run_live_cmd_attack_f0312_strength_attempt(
    unsigned int seed,
    int weakenedActionHand,
    int* outDamage) {
        (void)seed;
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    unsigned char rawWeapons[8] = {0};
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct ChampionState_Compat* champion;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, seed) == 1);

    weapons[0].type = 45; /* Complete Firestaff: weight 36, strength 100. */
    bind_native_action_weapon_for_test(&things, rawWeapons);
    champion = &world.party.champions[0];
    champion->inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    champion->hp.current = 100;
    champion->stamina.maximum = 100;
    champion->stamina.current = weakenedActionHand ? 0 : 100;
    champion->attributes[CHAMPION_ATTR_STRENGTH] = 100;
    champion->attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    champion->attributes[CHAMPION_ATTR_VITALITY] = 100;
    champion->maxLoad = 32;
    champion->wounds = weakenedActionHand ? COMBAT_WOUND_ACTION_HAND : 0;

    memset(groups, 0, sizeof(groups));
    groups[0].creatureType = 0;
    groups[0].count = 0;
    groups[0].health[0] = 200;
    things.groups = groups;
    things.groupCount = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 0;
    input.reserved = 0;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 1);
    assert(result.emissions[0].kind == EMIT_DAMAGE_DEALT);
    *outDamage = result.emissions[0].payload[2];
    return 1;
}

static void test_orch_cmd_attack_uses_f0312_weight_stamina_wound_strength(void) {
    int sawF0312Drop = 0;
    int healthyDamage = 0;
    (void)healthyDamage;
    int weakenedDamage = 0;
    (void)weakenedDamage;
    unsigned int seed;

    for (seed = 1; seed <= 1024 && !sawF0312Drop; ++seed) {
        int healthy = 0;
        int weakened = 0;
        run_live_cmd_attack_f0312_strength_attempt(seed, 0, &healthy);
        run_live_cmd_attack_f0312_strength_attempt(seed, 1, &weakened);
        if (healthy > 0 && healthy > weakened) {
            healthyDamage = healthy;
            weakenedDamage = weakened;
            sawF0312Drop = 1;
        }
    }

    assert(sawF0312Drop == 1);
    assert(healthyDamage > weakenedDamage);
}

static void run_live_cmd_attack_closed_door_attempt(int doorSet,
                                                    int meleeDestructible,
                                                    int actionIndex,
                                                    int* outSquare,
                                                    int* outEmissionCount,
                                                    int* outTimelineCount,
                                                    int* outDispatchSquare,
                                                    int* outDispatchEmissions) {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonDoor_Compat doors[1];
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct TickInput_Compat input;
    struct TickResult_Compat result;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, 7) == 1);

    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    memset(doors, 0, sizeof(doors));
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    maps[0].doorSet0 = (unsigned char)doorSet;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] =
        (unsigned char)((DUNGEON_ELEMENT_DOOR << 5) |
                        DUNGEON_SQUARE_MASK_THING_LIST | 4);
    squareFirstThings[0] = make_thing(THING_TYPE_DOOR, 0);

    world.dungeon = &dungeon;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 1;
    world.party.mapY = 1;
    world.party.direction = 1;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].stamina.current = 100;
    world.party.champions[0].stamina.maximum = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    weapons[0].type = 45; /* Complete Firestaff: enough for wooden door. */

    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.doors = doors;
    things.doorCount = 1;
    doors[0].next = THING_ENDOFLIST;
    doors[0].type = 0;
    doors[0].meleeDestructible = (unsigned char)meleeDestructible;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = CMD_ATTACK_TARGET_AUTO_GROUP_PC34;
    input.reserved = CMD_ATTACK_CREATURE_AUTO_PC34;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)actionIndex;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    *outSquare = squareData[(2 * 3) + 1];
    /* MENU.C F0407:1312 requests the combat sound immediately. The
     * wooden thud remains a separate one-tick timeline event. */
    if (result.emissionCount) {
        assert(result.emissionCount == 1);
        assert(result.emissions[0].kind == EMIT_SOUND_REQUEST);
        assert(result.emissions[0].payload[0] == DM1_SND_COMBAT);
        assert(result.emissions[0].payload[1] == 1);
    }
    *outEmissionCount = result.emissionCount;
    *outTimelineCount = world.timeline.count;

    memset(&result, 0, sizeof(result));
    world.gameTick = 2;
    (void)F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result);
    *outDispatchSquare = squareData[(2 * 3) + 1];
    *outDispatchEmissions = result.emissionCount;
}

static void test_orch_cmd_attack_f0407_closed_door_attack(void) {
    const int doorHitActions[] = {
        DM1_ACTION_CHOP,
        DM1_ACTION_KICK,
        DM1_ACTION_SWING,
        DM1_ACTION_HACK,
        DM1_ACTION_BERZERK,
        DM1_ACTION_BASH
    };
    const int meleeFallthroughActions[] = {
        DM1_ACTION_BLOCK,
        DM1_ACTION_STUN,
        DM1_ACTION_MELEE,
        DM1_ACTION_DISRUPT
    };
    int square = 0;
    int emissions = 0;
    int timelineCount = 0;
    int dispatchSquare = 0;
    int dispatchEmissions = 0;
    size_t i;

    run_live_cmd_attack_closed_door_attempt(
        1, 1, DM1_ACTION_SWING, &square, &emissions, &timelineCount,
        &dispatchSquare, &dispatchEmissions);
    assert((square & 0x07) == 4);
    assert(emissions == 1);
    assert(timelineCount == 2);
    assert((dispatchSquare & 0x07) == 5);
    assert(dispatchEmissions == 2);

    run_live_cmd_attack_closed_door_attempt(
        2, 1, DM1_ACTION_SWING, &square, &emissions, &timelineCount,
        &dispatchSquare, &dispatchEmissions);
    assert((square & 0x07) == 4);
    assert(emissions == 1);
    assert(timelineCount == 1);
    assert((dispatchSquare & 0x07) == 4);
    assert(dispatchEmissions == 1);

    run_live_cmd_attack_closed_door_attempt(
        1, 0, DM1_ACTION_SWING, &square, &emissions, &timelineCount,
        &dispatchSquare, &dispatchEmissions);
    assert((square & 0x07) == 4);
    assert(emissions == 1);
    assert(timelineCount == 1);
    assert((dispatchSquare & 0x07) == 4);
    assert(dispatchEmissions == 1);

    /* ReDMCSB MENU.C F0407 lines 1308-1324 limits closed-door melee to
     * BASH/HACK/BERZERK/KICK/SWING/CHOP before the F0402 melee fallthrough. */
    for (i = 0; i < sizeof(doorHitActions) / sizeof(doorHitActions[0]); ++i) {
        run_live_cmd_attack_closed_door_attempt(
            1, 1, doorHitActions[i], &square, &emissions, &timelineCount,
            &dispatchSquare, &dispatchEmissions);
        assert((square & 0x07) == 4);
        assert(emissions == 1);
        assert(timelineCount == 2);
        assert((dispatchSquare & 0x07) == 5);
        assert(dispatchEmissions == 2);
    }

    for (i = 0;
         i < sizeof(meleeFallthroughActions) / sizeof(meleeFallthroughActions[0]);
         ++i) {
        run_live_cmd_attack_closed_door_attempt(
            1, 1, meleeFallthroughActions[i], &square, &emissions,
            &timelineCount, &dispatchSquare, &dispatchEmissions);
        assert((square & 0x07) == 4);
        assert(emissions == 0);
        assert(timelineCount == 0);
        assert((dispatchSquare & 0x07) == 4);
        assert(dispatchEmissions == 0);
    }
}

static __attribute__((unused)) int run_live_cmd_attack_reaction_schedule_attempt(unsigned int seed) {
    (void)seed;
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    struct TickInput_Compat input;
    struct TickResult_Compat result;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, seed) == 1);

    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    world.dungeon = &dungeon;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 1;
    world.party.mapY = 1;
    world.party.direction = 1;
    world.gameTick = 40;

    weapons[0].type = 8;
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].stamina.current = 100;
    world.party.champions[0].stamina.maximum = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 50;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 50;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    memset(groups, 0, sizeof(groups));
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 6; /* Screamer: low defense (5). */
    groups[0].count = 0;
    groups[0].health[0] = 200;
    dungeon.loaded = 1;
    {
        static unsigned short colCounts[3];
        memset(colCounts, 0, sizeof(colCounts));
        dungeon.columnsCumulativeSquareFirstThingCount = colCounts;
        dungeon.dungeonColumnCount = 3;
    }
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    things.thingCounts[THING_TYPE_GROUP] = 1;
    {
        static unsigned char rawGroup[16];
        memset(rawGroup, 0, sizeof(rawGroup));
        rawGroup[0] = (unsigned char)(THING_ENDOFLIST & 0xFF);
        rawGroup[1] = (unsigned char)(THING_ENDOFLIST >> 8);
        rawGroup[4] = 6;
        things.rawThingData[THING_TYPE_GROUP] = rawGroup;
    }

    world.creatureAICount = 1;
    world.pc34ActiveGroupSourceCount = 1;
    world.creatureAI[0].stateKind = AI_STATE_WANDER;
    world.creatureAI[0].creatureType = groups[0].creatureType;
    world.creatureAI[0].groupMapIndex = 0;
    world.creatureAI[0].groupMapX = 2;
    world.creatureAI[0].groupMapY = 1;
    world.creatureAI[0].groupCells = groups[0].cells;
    world.creatureAI[0].reserved0 = 0;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 0;
    input.reserved = 0;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)DM1_ACTION_SWING;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_CREATURE_REACTION);
    assert(world.timeline.events[0].fireAtTick == 41);
    assert(world.timeline.events[0].mapIndex == 0);
    assert(world.timeline.events[0].mapX == 2);
    assert(world.timeline.events[0].mapY == 1);
    assert(world.timeline.events[0].aux0 == 0);
    assert(world.timeline.events[0].aux2 == DM1_EVENT_REACTION_PARTY_IS_ADJACENT);

    memset(&result, 0, sizeof(result));
    world.gameTick = 41;
    assert(F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result) == 1);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_CREATURE_REACTION);
    assert(world.timeline.events[0].fireAtTick == 50);
    assert(world.timeline.events[0].aux0 == 0);
    assert(world.timeline.events[0].aux2 == DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0);
    assert(world.creatureAI[0].stateKind == AI_STATE_ATTACK);
    assert(world.creatureAI[0].lastSeenPartyMapX == 1);
    assert(world.creatureAI[0].lastSeenPartyMapY == 1);
    return 1;
}

static void test_orch_cmd_attack_schedules_f0231_adjacent_reaction(void) {
    assert(run_live_cmd_attack_reaction_schedule_attempt(1) == 1);
}

static int run_live_cmd_attack_all_kill_attempt(unsigned int seed) {
    (void)seed;
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int e;
    int sawKillNotify = 0;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, seed) == 1);

    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    world.dungeon = &dungeon;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 1;
    world.party.mapY = 1;
    world.party.direction = 1;

    weapons[0].type = 8;
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].stamina.current = 100;
    world.party.champions[0].stamina.maximum = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience = 500;

    memset(groups, 0, sizeof(groups));
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 0;
    groups[0].count = 0;
    groups[0].health[0] = 1;
    groups[0].cells = 0xFFu;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;

    world.creatureAICount = 1;
    world.creatureAI[0].stateKind = AI_STATE_WANDER;
    world.creatureAI[0].reserved0 = 0;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 0;
    input.reserved = 0;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)DM1_ACTION_SWING;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    for (e = 0; e < result.emissionCount; ++e) {
        if (result.emissions[e].kind == EMIT_KILL_NOTIFY &&
            result.emissions[e].payload[2] == COMBAT_OUTCOME_KILLED_ALL_CREATURES) {
            sawKillNotify = 1;
        }
    }
    if (!sawKillNotify) return 0;

    assert(groups[0].health[0] == 0);
    assert(groups[0].next == THING_NONE);
    assert(squareFirstThings[0] != make_thing(THING_TYPE_GROUP, 0));
    assert(world.creatureAICount == 0);
    assert(world.explosions.count == 1);
    assert(world.explosions.entries[0].explosionType == C040_EXPLOSION_SMOKE);
    assert(world.explosions.entries[0].mapIndex == 0);
    assert(world.explosions.entries[0].mapX == 2);
    assert(world.explosions.entries[0].mapY == 1);
    assert(world.explosions.entries[0].cell == EXPLOSION_CELL_CENTERED);
    assert(world.explosions.entries[0].attack == 255);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_EXPLOSION_ADVANCE);
    return 1;
}

static void test_orch_cmd_attack_all_kill_unlinks_group_without_reaction(void) {
    int sawAllKill = 0;
    unsigned int seed;
    for (seed = 1; seed <= 128 && !sawAllKill; ++seed) {
        sawAllKill = run_live_cmd_attack_all_kill_attempt(seed);
    }
    assert(sawAllKill == 1);
}

static int run_live_cmd_attack_killed_some_smoke_attempt(unsigned int seed) {
    (void)seed;
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[8];
    struct DungeonArmour_Compat armours[8];
    struct DungeonJunk_Compat junks[8];
    unsigned char rawGroupData[16];
    unsigned char rawWeaponData[8 * 4];
    unsigned char rawArmourData[8 * 4];
    unsigned char rawJunkData[8 * 4];
    struct DungeonGroup_Compat groups[1];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int sawKillNotify = 0;
    int sawExplosionAdvance = 0;
    (void)sawExplosionAdvance;
    int sawReaction = 0;
    (void)sawReaction;
    int sawShiftedAspect = 0;
    (void)sawShiftedAspect;
    int sawShiftedBehavior = 0;
    (void)sawShiftedBehavior;
    int e;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, seed) == 1);
    world.gameTick = 90;
    memset(weapons, 0, sizeof(weapons));
    memset(armours, 0, sizeof(armours));
    memset(junks, 0, sizeof(junks));
    memset(rawGroupData, 0, sizeof(rawGroupData));
    memset(rawWeaponData, 0, sizeof(rawWeaponData));
    memset(rawArmourData, 0, sizeof(rawArmourData));
    memset(rawJunkData, 0, sizeof(rawJunkData));
    for (e = 1; e < 8; ++e) weapons[e].next = THING_NONE;
    for (e = 0; e < 8; ++e) armours[e].next = THING_NONE;
    for (e = 0; e < 8; ++e) junks[e].next = THING_NONE;
    for (e = 0; e < 8; ++e) {
        write_u16_le_for_test(rawWeaponData + e * 4, THING_NONE);
        rawWeaponData[e * 4 + 2] = 0x7e;
        write_u16_le_for_test(rawArmourData + e * 4, THING_NONE);
        rawArmourData[e * 4 + 2] = 0x7d;
        write_u16_le_for_test(rawJunkData + e * 4, THING_NONE);
        rawJunkData[e * 4 + 2] = 0x7c;
    }
    weapons[0].type = 8;
    /* The champion's action-hand weapon is live, not a free F0166 slot. */
    weapons[0].next = THING_ENDOFLIST;
    write_u16_le_for_test(rawWeaponData, weapons[0].next);
    rawWeaponData[2] = 8;
    things.weapons = weapons;
    things.weaponCount = 8;
    things.thingCounts[THING_TYPE_WEAPON] = 8;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeaponData;
    things.armours = armours;
    things.armourCount = 8;
    things.thingCounts[THING_TYPE_ARMOUR] = 8;
    things.rawThingData[THING_TYPE_ARMOUR] = rawArmourData;
    things.junks = junks;
    things.junkCount = 8;
    things.thingCounts[THING_TYPE_JUNK] = 8;
    things.rawThingData[THING_TYPE_JUNK] = rawJunkData;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    world.dungeon = &dungeon;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 1;
    world.party.mapY = 1;
    world.party.direction = 1;

    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].stamina.current = 100;
    world.party.champions[0].stamina.maximum = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience = 500;

    memset(groups, 0, sizeof(groups));
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 18;
    groups[0].count = 1;
    groups[0].health[0] = 1;
    groups[0].health[1] = 200;
    groups[0].cells = 0x0004; /* creature 0 in cell 0, creature 1 in cell 1. */
    groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    dungeon.loaded = 1;
    {
        static unsigned short colCounts2[3];
        memset(colCounts2, 0, sizeof(colCounts2));
        dungeon.columnsCumulativeSquareFirstThingCount = colCounts2;
        dungeon.dungeonColumnCount = 3;
    }
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    things.thingCounts[THING_TYPE_GROUP] = 1;
    rawGroupData[0] = (unsigned char)(THING_ENDOFLIST & 0xFF);
    rawGroupData[1] = (unsigned char)(THING_ENDOFLIST >> 8);
    rawGroupData[4] = 18;
    things.rawThingData[THING_TYPE_GROUP] = rawGroupData;
    world.creatureAICount = 1;
    world.pc34ActiveGroupSourceCount = 1;
    world.creatureAI[0].stateKind = AI_STATE_WANDER;
    world.creatureAI[0].creatureType = groups[0].creatureType;
    world.creatureAI[0].groupMapIndex = 0;
    world.creatureAI[0].groupMapX = 2;
    world.creatureAI[0].groupMapY = 1;
    world.creatureAI[0].groupCells = groups[0].cells;
    world.creatureAI[0].reserved0 = 0;

    memset(&world.timeline.events[0], 0, sizeof(world.timeline.events[0]) * 4);
    world.timeline.count = 4;
    world.timeline.events[0].kind = TIMELINE_EVENT_CREATURE_REACTION;
    world.timeline.events[0].fireAtTick = 120;
    world.timeline.events[0].mapIndex = 0;
    world.timeline.events[0].mapX = 2;
    world.timeline.events[0].mapY = 1;
    world.timeline.events[0].aux0 = 0;
    world.timeline.events[0].aux2 = DM1_EVENT_UPDATE_ASPECT_CREATURE_0;
    world.timeline.events[1] = world.timeline.events[0];
    world.timeline.events[1].aux2 = DM1_EVENT_UPDATE_ASPECT_CREATURE_0 + 1;
    world.timeline.events[2] = world.timeline.events[0];
    world.timeline.events[2].aux2 = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
    world.timeline.events[3] = world.timeline.events[0];
    world.timeline.events[3].aux2 = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 + 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 0;
    input.reserved = 0;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)DM1_ACTION_SWING;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    for (e = 0; e < result.emissionCount; ++e) {
        if (result.emissions[e].kind == EMIT_KILL_NOTIFY &&
            result.emissions[e].payload[2] == COMBAT_OUTCOME_KILLED_SOME_CREATURES) {
            sawKillNotify = 1;
        }
    }
    if (!sawKillNotify) return 0;

    assert(groups[0].count == 0);
    assert(groups[0].health[0] == 200);
    assert(squareFirstThings[0] == make_thing(THING_TYPE_GROUP, 0));
    assert(world.explosions.count == 1);
    assert(world.explosions.entries[0].explosionType == C040_EXPLOSION_SMOKE);
    assert(world.explosions.entries[0].cell == 0);
    assert(world.explosions.entries[0].attack == 110);
    assert(groups[0].next != THING_ENDOFLIST);
    assert(THING_GET_TYPE(groups[0].next) == THING_TYPE_ARMOUR);
    assert(armours[0].type == 41);
    assert(armours[0].cursed == 1);
    assert(weapons[1].type == 10);
    assert(weapons[1].cursed == 1);
    assert(weapons[2].type == 10);
    assert(weapons[2].cursed == 1);
    assert(world.timeline.count == 5);
    for (e = 0; e < world.timeline.count; ++e) {
        if (world.timeline.events[e].kind == TIMELINE_EVENT_EXPLOSION_ADVANCE) {
            sawExplosionAdvance = 1;
        }
        if (world.timeline.events[e].kind == TIMELINE_EVENT_CREATURE_REACTION) {
            if (world.timeline.events[e].aux2 == DM1_EVENT_REACTION_PARTY_IS_ADJACENT) {
                sawReaction = 1;
            }
            if (world.timeline.events[e].aux2 == DM1_EVENT_UPDATE_ASPECT_CREATURE_0) {
                sawShiftedAspect++;
            }
            if (world.timeline.events[e].aux2 == DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) {
                sawShiftedBehavior++;
            }
            assert(world.timeline.events[e].aux2 !=
                   DM1_EVENT_UPDATE_ASPECT_CREATURE_0 + 1);
            assert(world.timeline.events[e].aux2 !=
                   DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 + 1);
        }
    }
    assert(sawExplosionAdvance == 1);
    assert(sawReaction == 1);
    assert(sawShiftedAspect == 1);
    assert(sawShiftedBehavior == 1);
    return 1;
}

static void test_orch_cmd_attack_killed_some_creates_f0190_smoke(void) {
    int sawKilledSome = 0;
    unsigned int seed;
    for (seed = 1; seed <= 128 && !sawKilledSome; ++seed) {
        sawKilledSome = run_live_cmd_attack_killed_some_smoke_attempt(seed);
    }
    assert(sawKilledSome == 1);
}

static int run_live_cmd_attack_killed_some_fear_attempt(unsigned int seed) {
    (void)seed;
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    int sawKillNotify = 0;
    int sawExplosionAdvance = 0;
    (void)sawExplosionAdvance;
    int sawAdjacentReaction = 0;
    (void)sawAdjacentReaction;
    int e;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, seed) == 1);
    world.gameTick = 160;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    world.dungeon = &dungeon;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 1;
    world.party.mapY = 1;
    world.party.direction = 1;

    weapons[0].type = 8;
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].stamina.current = 100;
    world.party.champions[0].stamina.maximum = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience = 500;

    memset(groups, 0, sizeof(groups));
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 0;
    groups[0].count = 1;
    groups[0].health[0] = 1;
    groups[0].health[1] = 200;
    groups[0].cells = 0x0004;
    groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;

    world.creatureAICount = 1;
    world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    world.creatureAI[0].creatureType = groups[0].creatureType;
    world.creatureAI[0].groupMapIndex = 0;
    world.creatureAI[0].groupMapX = 2;
    world.creatureAI[0].groupMapY = 1;
    world.creatureAI[0].groupCells = groups[0].cells;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 0;
    input.reserved = 0;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)DM1_ACTION_SWING;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    for (e = 0; e < result.emissionCount; ++e) {
        if (result.emissions[e].kind == EMIT_KILL_NOTIFY &&
            result.emissions[e].payload[2] == COMBAT_OUTCOME_KILLED_SOME_CREATURES) {
            sawKillNotify = 1;
        }
    }
    if (!sawKillNotify) return 0;
    if (groups[0].behavior != DM1_BEHAVIOR_FLEE) return 0;

    assert(world.creatureAICount == 1);
    assert(world.creatureAI[0].stateKind == AI_STATE_FLEE);
    assert(world.creatureAI[0].fearCounter >= 20);
    assert(world.explosions.count == 1);
    for (e = 0; e < world.timeline.count; ++e) {
        if (world.timeline.events[e].kind == TIMELINE_EVENT_EXPLOSION_ADVANCE) {
            sawExplosionAdvance = 1;
        }
        if (world.timeline.events[e].kind == TIMELINE_EVENT_CREATURE_REACTION &&
            world.timeline.events[e].aux2 == DM1_EVENT_REACTION_PARTY_IS_ADJACENT) {
            sawAdjacentReaction = 1;
        }
    }
    assert(sawExplosionAdvance == 1);
    assert(sawAdjacentReaction == 0);
    return 1;
}

static void test_orch_cmd_attack_killed_some_f0190_fear_skips_reaction(void) {
    int sawFear = 0;
    unsigned int seed;
    for (seed = 1; seed <= 512 && !sawFear; ++seed) {
        sawFear = run_live_cmd_attack_killed_some_fear_attempt(seed);
    }
    assert(sawFear == 1);
}

static void test_orch_cmd_attack_uses_reserved2_action_damage_factor(void) {
    int sawDifferentDamage = 0;
    int swingDamage = 0;
    int swingBefore = 0;
    int swingAfter = 0;
    int meleeDamage = 0;
    int meleeBefore = 0;
    int meleeAfter = 0;
    unsigned int seed;

    /* ReDMCSB MENU.C F0407/F0402 feeds F0231 through the Graphic560
     * action tables.  The live CMD_ATTACK bridge must keep reading the
     * shared G0492/G0493 source-lock accessors, not a private action table. */
    assert(dm1_v1_graphic560_action_hit_probability_get_pc34(
               DM1_ACTION_SWING) == 32);
    assert(dm1_v1_graphic560_action_damage_factor_get_pc34(
               DM1_ACTION_SWING) == 16);
    assert(dm1_v1_graphic560_action_hit_probability_get_pc34(
               CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34) == 64);
    assert(dm1_v1_graphic560_action_damage_factor_get_pc34(
               CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34) == 60);

    for (seed = 1; seed <= 128 && !sawDifferentDamage; ++seed) {
        int swingMutated = run_live_cmd_attack_damage_attempt(
            seed, DM1_ACTION_SWING, &swingDamage, &swingBefore, &swingAfter);
        int meleeMutated = run_live_cmd_attack_damage_attempt(
            seed, CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34,
            &meleeDamage, &meleeBefore, &meleeAfter);

        if (swingMutated && meleeMutated && meleeDamage > swingDamage) {
            sawDifferentDamage = 1;
        }
    }

    assert(sawDifferentDamage == 1);
    assert(swingAfter == swingBefore - swingDamage || swingAfter == 0);
    assert(meleeAfter == meleeBefore - meleeDamage || meleeAfter == 0);
}

static int run_live_cmd_attack_map_difficulty_attempt(unsigned int seed,
                                                      int mapDifficulty,
                                                      int* outDamage) {
                                                          (void)seed;
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    unsigned char rawWeapons[8] = {0};
    struct TickInput_Compat input;
    struct TickResult_Compat result;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, seed) == 1);

    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    maps[0].difficulty = (unsigned char)mapDifficulty;
    world.dungeon = &dungeon;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;

    weapons[0].type = 8; /* DAGGER. */
    bind_native_action_weapon_for_test(&things, rawWeapons);
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience = 500;

    memset(groups, 0, sizeof(groups));
    groups[0].creatureType = 0;
    groups[0].count = 0;
    groups[0].health[0] = 200;
    things.groups = groups;
    things.groupCount = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 0;
    input.reserved = 0;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 1);
    assert(result.emissions[0].kind == EMIT_DAMAGE_DEALT);
    *outDamage = result.emissions[0].payload[2];
    return *outDamage > 0;
}

static void test_orch_cmd_attack_uses_doubled_map_difficulty(void) {
    int sawDifficultyEffect = 0;
    int lowDamage = 0;
    int highDamage = 0;
    unsigned int seed;

    for (seed = 1; seed <= 1024 && !sawDifficultyEffect; ++seed) {
        int lowHit = run_live_cmd_attack_map_difficulty_attempt(
            seed, 0, &lowDamage);
        (void)run_live_cmd_attack_map_difficulty_attempt(
            seed, 15, &highDamage);

        if (lowHit && lowDamage > highDamage) {
            sawDifficultyEffect = 1;
        }
    }

    assert(sawDifficultyEffect == 1);
    assert(lowDamage > highDamage);
}

static int run_live_cmd_attack_auto_front_group_attempt(unsigned int seed,
                                                        int* outDamage,
                                                        int* outAfter0,
                                                        int* outAfter1) {
                                                            (void)seed;
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    struct TickInput_Compat input;
    struct TickResult_Compat result;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, seed) == 1);

    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    world.dungeon = &dungeon;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 1;
    world.party.mapY = 1;
    world.party.direction = 1; /* East: target square is (2,1). */

    weapons[0].type = 8;
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].cell = 0;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience = 500;

    memset(groups, 0, sizeof(groups));
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 6; /* Screamer: quarter-square size. */
    groups[0].count = 1;
    groups[0].cells = (unsigned char)((1 << 0) | (0 << 2));
    groups[0].health[0] = 200;
    groups[0].health[1] = 200;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = CMD_ATTACK_TARGET_AUTO_GROUP_PC34;
    input.reserved = CMD_ATTACK_CREATURE_AUTO_PC34;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    {
        int dmgEmit = -1;
        int ei;
        for (ei = 0; ei < result.emissionCount; ++ei) {
            if (result.emissions[ei].kind == EMIT_DAMAGE_DEALT) { dmgEmit = ei; break; }
        }
        if (dmgEmit < 0) return 0;
        assert(result.emissions[dmgEmit].payload[0] == 0);
        assert(result.emissions[dmgEmit].payload[1] == 0);
        *outDamage = result.emissions[dmgEmit].payload[2];
    }
    *outAfter0 = groups[0].health[0];
    *outAfter1 = groups[0].health[1];
    return *outDamage > 0 && *outAfter0 == 200 && *outAfter1 < 200;
}

static void test_orch_cmd_attack_auto_targets_front_group(void) {
    int sawMutation = 0;
    int damage = 0;
    int after0 = 0;
    int after1 = 0;
    unsigned int seed;

    for (seed = 1; seed <= 128 && !sawMutation; ++seed) {
        sawMutation = run_live_cmd_attack_auto_front_group_attempt(
            seed, &damage, &after0, &after1);
    }

    assert(sawMutation == 1);
    assert(damage > 0);
    assert(after0 == 200);
    assert(after1 == 200 - damage || after1 == 0);
}

static void test_orch_cmd_attack_auto_target_without_group_is_noop(void) {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    uint32_t seedBefore;
    (void)seedBefore;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, 1234) == 1);
    seedBefore = world.masterRng.seed;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    world.dungeon = &dungeon;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 1;
    world.party.mapY = 1;
    world.party.direction = 1; /* East: target square is empty. */

    weapons[0].type = 8;
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].cell = 0;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].stamina.current = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = CMD_ATTACK_TARGET_AUTO_GROUP_PC34;
    input.reserved = CMD_ATTACK_CREATURE_AUTO_PC34;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 0);
    assert(world.masterRng.seed == seedBefore);
    assert(world.party.champions[0].stamina.current == 100);
}

static void test_orch_cmd_attack_direct_live_action_without_group_is_noop(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    uint32_t seedBefore;
    (void)seedBefore;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, 4321) == 1);
    seedBefore = world.masterRng.seed;

    weapons[0].type = 8;
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].stamina.current = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 0; /* Direct group-index request; no group exists. */
    input.reserved = 0;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 0);
    assert(world.masterRng.seed == seedBefore);
    assert(world.party.champions[0].stamina.current == 100);
}

static void test_orch_cmd_attack_direct_invalid_group_with_live_table_is_noop(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    uint32_t seedBefore;
    (void)seedBefore;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, 2468) == 1);
    seedBefore = world.masterRng.seed;

    weapons[0].type = 8;
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].stamina.current = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    memset(groups, 0, sizeof(groups));
    groups[0].creatureType = CREATURE_TYPE_GIANT_SCORPION;
    groups[0].count = 0;
    groups[0].health[0] = 200;
    things.groups = groups;
    things.groupCount = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 99; /* Invalid direct group-index request. */
    input.reserved = 0;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 0);
    assert(world.masterRng.seed == seedBefore);
    assert(world.party.champions[0].stamina.current == 100);
    assert(groups[0].health[0] == 200);
}

static void test_orch_cmd_attack_direct_invalid_creature_with_live_table_is_noop(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    uint32_t seedBefore;
    (void)seedBefore;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, 1357) == 1);
    seedBefore = world.masterRng.seed;

    weapons[0].type = 8;
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].stamina.current = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    memset(groups, 0, sizeof(groups));
    groups[0].creatureType = CREATURE_TYPE_GIANT_SCORPION;
    groups[0].count = 0;
    groups[0].health[0] = 200;
    things.groups = groups;
    things.groupCount = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 0;
    input.reserved = 3; /* Invalid explicit creature ordinal for a one-creature group. */
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 0);
    assert(world.masterRng.seed == seedBefore);
    assert(world.party.champions[0].stamina.current == 100);
    assert(groups[0].health[0] == 200);
}

static int run_live_cmd_attack_empty_hand_punch_attempt(
    unsigned int seed,
    int* outDamage,
    int* outBefore,
    int* outAfter) {
        (void)seed;
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    struct TickInput_Compat input;
    struct TickResult_Compat result;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, seed) == 1);

    world.party.champions[0].hp.current = 100;
    world.party.champions[0].stamina.current = 100;
    world.party.champions[0].stamina.maximum = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    memset(groups, 0, sizeof(groups));
    groups[0].creatureType = CREATURE_TYPE_GIANT_SCORPION;
    groups[0].count = 0;
    groups[0].health[0] = 200;
    things.groups = groups;
    things.groupCount = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 0;
    input.reserved = 0;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)DM1_ACTION_PUNCH;

    *outBefore = groups[0].health[0];
    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 1);
    assert(result.emissions[0].kind == EMIT_DAMAGE_DEALT);
    assert(result.emissions[0].payload[0] == 0);
    assert(result.emissions[0].payload[1] == 0);
    *outDamage = result.emissions[0].payload[2];
    *outAfter = groups[0].health[0];
    return *outDamage > 0 && *outAfter < *outBefore;
}

static void test_orch_cmd_attack_empty_hand_punch_uses_live_melee(void) {
    int sawMutation = 0;
    int damage = 0;
    int before = 0;
    int after = 0;
    unsigned int seed;

    for (seed = 1; seed <= 256 && !sawMutation; ++seed) {
        sawMutation = run_live_cmd_attack_empty_hand_punch_attempt(
            seed, &damage, &before, &after);
    }

    assert(sawMutation == 1);
    assert(damage > 0);
    assert(after == before - damage || after == 0);
}

static void test_orch_cmd_attack_dead_champion_live_target_is_noop(void) {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, 5678) == 1);

    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    world.dungeon = &dungeon;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 1;
    world.party.mapY = 1;
    world.party.direction = 1; /* East: target square has a group. */

    weapons[0].type = 8;
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].cell = 0;
    world.party.champions[0].hp.current = 0;
    world.party.champions[0].stamina.current = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    memset(groups, 0, sizeof(groups));
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = CREATURE_TYPE_GIANT_SCORPION;
    groups[0].count = 0;
    groups[0].cells = 0xFFu;
    groups[0].health[0] = 200;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = CMD_ATTACK_TARGET_AUTO_GROUP_PC34;
    input.reserved = CMD_ATTACK_CREATURE_AUTO_PC34;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 0);
    assert(world.party.champions[0].stamina.current == 100);
    assert(groups[0].health[0] == 200);
}

static void test_orch_cmd_attack_invalid_champion_auto_target_is_noop(void) {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    uint32_t seedBefore;
    (void)seedBefore;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, 9012) == 1);
    seedBefore = world.masterRng.seed;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    world.dungeon = &dungeon;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 1;
    world.party.mapY = 1;
    world.party.direction = 1; /* East: target square has a group. */

    memset(groups, 0, sizeof(groups));
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = CREATURE_TYPE_GIANT_SCORPION;
    groups[0].count = 0;
    groups[0].cells = 0xFFu;
    groups[0].health[0] = 200;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 99;
    input.commandArg2 = CMD_ATTACK_TARGET_AUTO_GROUP_PC34;
    input.reserved = CMD_ATTACK_CREATURE_AUTO_PC34;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 0);
    assert(world.masterRng.seed == seedBefore);
    assert(groups[0].health[0] == 200);
}

static void test_orch_cmd_attack_candidate_target_no_action_side_effects(void) {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    struct TickInput_Compat input;
    struct TickResult_Compat result;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, 3456) == 1);

    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    world.dungeon = &dungeon;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 1;
    world.party.mapY = 1;
    world.party.direction = 1; /* East: target square has a panel-owned candidate. */

    weapons[0].type = 8;
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].cell = 0;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].stamina.current = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    memset(groups, 0, sizeof(groups));
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = CREATURE_TYPE_GIANT_SCORPION;
    groups[0].count = 0;
    groups[0].cells = 0xFFu;
    groups[0].health[0] = 200;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;
    world.candidateAttackInvulnerableEnabled = 1;
    world.candidateAttackInvulnerableGroupIndex = 0;
    world.candidateAttackInvulnerableCreatureIndex = 0;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = CMD_ATTACK_TARGET_AUTO_GROUP_PC34;
    input.reserved = CMD_ATTACK_CREATURE_AUTO_PC34;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 0);
    assert(world.party.champions[0].stamina.current == 100);
    assert(groups[0].health[0] == 200);
}

static void test_orch_cmd_attack_back_row_blocked_by_front_champion(void) {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    struct TickInput_Compat input;
    struct TickResult_Compat result;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, 1) == 1);

    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    world.dungeon = &dungeon;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 1;
    world.party.mapY = 1;
    world.party.direction = 1; /* East. */
    world.party.championCount = 2;
    world.party.activeChampionIndex = 0;

    weapons[0].type = 8;
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].cell = 3;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].stamina.current = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    world.party.champions[1].present = 1;
    world.party.champions[1].cell = 2;
    world.party.champions[1].hp.current = 100;

    memset(groups, 0, sizeof(groups));
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 0;
    groups[0].count = 0;
    groups[0].cells = 0xFFu;
    groups[0].health[0] = 200;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = CMD_ATTACK_TARGET_AUTO_GROUP_PC34;
    input.reserved = CMD_ATTACK_CREATURE_AUTO_PC34;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 1);
    assert(result.emissions[0].kind == EMIT_DAMAGE_DEALT);
    assert(result.emissions[0].payload[1] == 0);
    assert(result.emissions[0].payload[2] == 0);
    assert(groups[0].health[0] == 200);
    assert(world.party.champions[0].stamina.current == 100);
}

static void test_orch_cmd_attack_disrupt_rejects_material_creature(void) {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    struct TickInput_Compat input;
    struct TickResult_Compat result;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, 1) == 1);

    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    squareData[(2 * 3) + 1] = DUNGEON_SQUARE_MASK_THING_LIST;
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    world.dungeon = &dungeon;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 1;
    world.party.mapY = 1;
    world.party.direction = 1; /* East. */

    weapons[0].type = 8; /* DAGGER. */
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].cell = 0;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].stamina.current = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;

    memset(groups, 0, sizeof(groups));
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = CREATURE_TYPE_GIANT_SCORPION;
    groups[0].count = 0;
    groups[0].cells = 0xFFu;
    groups[0].health[0] = 200;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.groups = groups;
    things.groupCount = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = CMD_ATTACK_TARGET_AUTO_GROUP_PC34;
    input.reserved = CMD_ATTACK_CREATURE_AUTO_PC34;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)DM1_ACTION_DISRUPT;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 1);
    assert(result.emissions[0].kind == EMIT_DAMAGE_DEALT);
    assert(result.emissions[0].payload[1] == 0);
    assert(result.emissions[0].payload[2] == 0);
    assert(groups[0].health[0] == 200);
    assert(world.party.champions[0].stamina.current == 100);
}

static int run_live_cmd_attack_skill_route_attempt(unsigned int seed,
                                                   int actionIndex,
                                                   int clubExperience,
                                                   int* outDamage) {
                                                       (void)seed;
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    unsigned char rawWeapons[8] = {0};
    struct TickInput_Compat input;
    struct TickResult_Compat result;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, seed) == 1);

    weapons[0].type = 8; /* DAGGER. */
    bind_native_action_weapon_for_test(&things, rawWeapons);
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 255;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 500;
    world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_CLUB].experience = (unsigned long)clubExperience;

    memset(groups, 0, sizeof(groups));
    groups[0].creatureType = 0;
    groups[0].count = 0;
    groups[0].health[0] = 200;
    things.groups = groups;
    things.groupCount = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 0;
    input.reserved = 0;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)actionIndex;

    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 1);
    assert(result.emissions[0].kind == EMIT_DAMAGE_DEALT);
    *outDamage = result.emissions[0].payload[2];
    return *outDamage > 0;
}

static void test_orch_cmd_attack_uses_reserved2_action_skill_index(void) {
    DM1_ActionXpRoute route;
    (void)route;
    int sawSkillBoost = 0;
    int swingDamage = 0;
    int stunDamage = 0;
    int defaultDamage = 0;
    int invalidDamage = 0;
    unsigned int seed;

    assert(CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34 == DM1_ACTION_MELEE);
    assert(dm1_v1_action_xp_route(DM1_GRAPHIC560_ACTION_COUNT, &route) == 0);
    assert(route.valid == 0);

    assert(dm1_v1_action_xp_route(DM1_ACTION_SWING, &route) == 1);
    assert(route.valid == 1);
    assert(route.skillIndex == DM1_SKILL_IDX_SWING);
    assert(route.baseSkillIndex == DM1_SKILL_IDX_FIGHTER);

    assert(dm1_v1_action_xp_route(DM1_ACTION_STUN, &route) == 1);
    assert(route.valid == 1);
    assert(route.skillIndex == DM1_SKILL_IDX_CLUB);
    assert(route.baseSkillIndex == DM1_SKILL_IDX_FIGHTER);

    assert(dm1_v1_action_xp_route(DM1_ACTION_MELEE, &route) == 1);
    assert(route.valid == 1);
    assert(route.skillIndex == DM1_SKILL_IDX_CLUB);
    assert(route.baseSkillIndex == DM1_SKILL_IDX_FIGHTER);

    for (seed = 1; seed <= 512 && !sawSkillBoost; ++seed) {
        int swingHit = run_live_cmd_attack_skill_route_attempt(
            seed, DM1_ACTION_SWING, 0, &swingDamage);
        int stunHit = run_live_cmd_attack_skill_route_attempt(
            seed, DM1_ACTION_STUN, 500000, &stunDamage);

        if (swingHit && stunHit && stunDamage > swingDamage) {
            sawSkillBoost = 1;
        }
    }

    assert(sawSkillBoost == 1);

    for (seed = 1; seed <= 16; ++seed) {
        int defaultHit = run_live_cmd_attack_skill_route_attempt(
            seed, CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34, 500000,
            &defaultDamage);
        (void)defaultHit;
        int invalidHit = run_live_cmd_attack_skill_route_attempt(
            seed, DM1_GRAPHIC560_ACTION_COUNT, 500000, &invalidDamage);
        (void)invalidHit;
        assert(defaultHit == invalidHit);
        assert(defaultDamage == invalidDamage);
    }
}

static int run_live_cmd_attack_luck_attempt(unsigned int seed,
                                            int* outBefore,
                                            int* outAfter) {
                                                (void)seed;
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    unsigned char rawWeapons[8] = {0};
    struct TickInput_Compat input;
    struct TickResult_Compat result;

    init_world(&world, &things, weapons, junks);
    assert(F0730_COMBAT_RngInit_Compat(&world.masterRng, seed) == 1);

    weapons[0].type = 8;
    bind_native_action_weapon_for_test(&things, rawWeapons);
    world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 0;
    world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;
    world.lifecycle.champions[0]
        .statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT] = 20;
    world.lifecycle.champions[0]
        .statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM] = 30;
    world.lifecycle.champions[0]
        .statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM] = 0;

    memset(groups, 0, sizeof(groups));
    groups[0].creatureType = 0;
    groups[0].count = 0;
    groups[0].health[0] = 200;
    things.groups = groups;
    things.groupCount = 1;

    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    input.command = CMD_ATTACK;
    input.commandArg1 = 0;
    input.commandArg2 = 0;
    input.reserved = 0;
    input.reserved2 = CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID |
        (unsigned int)CMD_ATTACK_DEFAULT_ACTION_INDEX_PC34;

    *outBefore = world.lifecycle.champions[0]
        .statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT];
    assert(F0888_ORCH_ApplyPlayerInput_Compat(&world, &input, &result) == 1);
    assert(result.emissionCount == 1);
    *outAfter = world.lifecycle.champions[0]
        .statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT];
    return *outAfter != *outBefore;
}

static void test_orch_cmd_attack_writes_back_luck_after_f0735(void) {
    int sawLuckMutation = 0;
    int before = 0;
    int after = 0;
    unsigned int seed;

    for (seed = 1; seed <= 512 && !sawLuckMutation; ++seed) {
        sawLuckMutation = run_live_cmd_attack_luck_attempt(
            seed, &before, &after);
    }

    assert(sawLuckMutation == 1);
    assert(before == 20);
    assert(after == 18 || after == 22);
}

static void test_orch_periodic_effects_decrement_torches_f0338(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct TickResult_Compat result;
    struct DungeonViewLight_Compat light;
    struct ChampionState_Compat* champion;
    unsigned char rawWeaponData[8];

    init_world(&world, &things, weapons, junks);
    things.loaded = 1;
    memset(rawWeaponData, 0, sizeof(rawWeaponData));
    things.thingCounts[THING_TYPE_WEAPON] = 2;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeaponData;

    weapons[0].next = THING_ENDOFLIST;
    weapons[0].type = 2; /* ReDMCSB DEFS.H line 1403: C02_WEAPON_TORCH. */
    weapons[0].doNotDiscard = 1;
    weapons[0].chargeCount = 4;
    weapons[0].lit = 1;
    write_u16_le_for_test(rawWeaponData + 0, THING_ENDOFLIST);
    write_u16_le_for_test(rawWeaponData + 2,
                          (unsigned short)(2u | (1u << 7) |
                                           (4u << 10) | (1u << 15)));

    weapons[1].next = THING_ENDOFLIST;
    weapons[1].type = 2;
    weapons[1].doNotDiscard = 1;
    weapons[1].chargeCount = 7;
    weapons[1].lit = 0;
    write_u16_le_for_test(rawWeaponData + 4, THING_ENDOFLIST);
    write_u16_le_for_test(rawWeaponData + 6,
                          (unsigned short)(2u | (1u << 7) | (7u << 10)));

    champion = &world.party.champions[0];
    champion->inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    champion->inventory[CHAMPION_SLOT_HAND_LEFT] =
        make_thing(THING_TYPE_WEAPON, 1);

    memset(&light, 0, sizeof(light));
    assert(F0890b_ORCH_ComputeDungeonViewLight_Compat(&world, &light) == 1);
    /* PANEL.C F0337:376-382 reads base torch charge independently of
     * Lit. Sorted powers7/4 contribute51+(33>>1), including ready hand. */
    assert(light.totalLightAmount == 67);
    assert(light.paletteIndex == 2);

    memset(&result, 0, sizeof(result));
    world.gameTick = 512;
    F0890_ORCH_ApplyPeriodicEffects_Compat(&world, &result);
    assert(weapons[0].chargeCount == 3);
    assert(weapons[0].doNotDiscard == 1);
    assert(((read_u16_le_for_test(rawWeaponData + 2) >> 10) & 0x0Fu) == 3);
    assert(weapons[1].chargeCount == 6);
    assert(weapons[1].lit == 0 && weapons[1].doNotDiscard == 1);
    assert(((read_u16_le_for_test(rawWeaponData + 6) >> 10) & 0x0Fu) == 6);
    memset(&light, 0, sizeof(light));
    assert(F0890b_ORCH_ComputeDungeonViewLight_Compat(&world, &light) == 1);
    /* Source F0338:459-466 also accepts the unlit C004 icon. Both
     * hands drain: powers6/3 contribute46+(24>>1) after this tick. */
    assert(light.totalLightAmount == 58);
    assert(light.paletteIndex == 2);

    world.gameTick = 513;
    F0890_ORCH_ApplyPeriodicEffects_Compat(&world, &result);
    assert(weapons[0].chargeCount == 3);
    assert(weapons[1].chargeCount == 6);

    world.gameTick = 1024;
    F0890_ORCH_ApplyPeriodicEffects_Compat(&world, &result);
    assert(weapons[0].chargeCount == 2);
    assert(weapons[1].chargeCount == 5);
    assert(((read_u16_le_for_test(rawWeaponData + 6) >> 10) & 15u) == 5);

    world.gameTick = 1536;
    F0890_ORCH_ApplyPeriodicEffects_Compat(&world, &result);
    assert(weapons[0].chargeCount == 1);
    assert(weapons[1].chargeCount == 4);

    world.gameTick = 2048;
    F0890_ORCH_ApplyPeriodicEffects_Compat(&world, &result);
    assert(weapons[0].chargeCount == 0);
    assert(weapons[0].doNotDiscard == 0);
    assert(((read_u16_le_for_test(rawWeaponData + 2) >> 10) & 0x0Fu) == 0);
    assert(((read_u16_le_for_test(rawWeaponData + 2) >> 7) & 0x01u) == 0);
    assert(weapons[1].chargeCount == 3 && weapons[1].doNotDiscard == 1);
    memset(&light, 0, sizeof(light));
    assert(F0890b_ORCH_ComputeDungeonViewLight_Compat(&world, &light) == 1);
    assert(light.totalLightAmount == 24 && light.paletteIndex == 4);
    /* The empty action-hand torch remains retired while the unlit ready
     * torch completes its own three remaining 512-tick decrements. */
    world.gameTick = 2560;
    F0890_ORCH_ApplyPeriodicEffects_Compat(&world, &result);
    assert(weapons[0].chargeCount == 0 && weapons[1].chargeCount == 2);
    world.gameTick = 3072;
    F0890_ORCH_ApplyPeriodicEffects_Compat(&world, &result);
    assert(weapons[0].chargeCount == 0 && weapons[1].chargeCount == 1);
    world.gameTick = 3584;
    F0890_ORCH_ApplyPeriodicEffects_Compat(&world, &result);
    assert(weapons[0].chargeCount == 0 && weapons[1].chargeCount == 0);
    assert(weapons[1].doNotDiscard == 0 && weapons[1].lit == 0);
    assert(((read_u16_le_for_test(rawWeaponData + 6) >> 10) & 15u) == 0);
    assert(((read_u16_le_for_test(rawWeaponData + 6) >> 7) & 1u) == 0);
    memset(&light, 0, sizeof(light));
    assert(F0890b_ORCH_ComputeDungeonViewLight_Compat(&world, &light) == 1);
    assert(light.totalLightAmount == 0);
    assert(light.paletteIndex == 5);

    /* REVIVE.C:272-276 appends the preview candidate. PANEL.C:452-455
     * excludes that last champion from F0338 until confirmation. */
    {
        DM1RuntimeContext_Compat context;
        memset(&context, 0, sizeof(context));
        world.party.championCount = 2;
        world.party.champions[1].present = 1;
        champion->inventory[CHAMPION_SLOT_HAND_LEFT] = THING_NONE;
        world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND] =
            make_thing(THING_TYPE_WEAPON, 1);
        world.party.champions[1].inventory[CHAMPION_SLOT_HAND_LEFT] = THING_NONE;
        for (int i = 0; i < 2; ++i) {
            weapons[i].chargeCount = 2;
            weapons[i].doNotDiscard = 1;
            write_u16_le_for_test(rawWeaponData + i * 4 + 2,
                (unsigned short)(2u | (1u << 7) | (2u << 10) |
                                 (i == 0 ? (1u << 15) : 0u)));
        }
        context.candidateChampionOrdinal = 2;
        world.gameTick = 4095;
        F0890_ORCH_ApplyPeriodicEffectsWithContext_Compat(&world, &result, &context);
        assert(weapons[0].chargeCount == 2 && weapons[1].chargeCount == 2);
        world.gameTick = 4096;
        F0890_ORCH_ApplyPeriodicEffectsWithContext_Compat(&world, &result, &context);
        assert(weapons[0].chargeCount == 1 && weapons[1].chargeCount == 2);
        assert(((read_u16_le_for_test(rawWeaponData + 6) >> 10) & 15u) == 2);
        context.candidateChampionOrdinal = 0;
        world.gameTick = 4608;
        F0890_ORCH_ApplyPeriodicEffectsWithContext_Compat(&world, &result, &context);
        assert(weapons[0].chargeCount == 0 && weapons[1].chargeCount == 1);
        assert(((read_u16_le_for_test(rawWeaponData + 6) >> 10) & 15u) == 1);
    }
}

static void test_orch_closing_door_party_hazard_applies_f0324(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[4];
    struct TimelineEvent_Compat event;
    struct TickResult_Compat result;
    int i;
    int sawPartyDamaged = 0;
    (void)sawPartyDamaged;

    init_world(&world, &things, weapons, junks);
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    squareData[0] = square_for_test(DUNGEON_ELEMENT_DOOR, 1);
    dungeon.header.mapCount = 1;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 2;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 4;
    world.dungeon = &dungeon;
    world.gameTick = 40;
    world.partyMapIndex = 0;
    world.party.mapIndex = 0;
    world.party.mapX = 0;
    world.party.mapY = 0;
    world.party.champions[0].hp.current = 100;
    world.party.champions[0].hp.maximum = 100;

    memset(&event, 0, sizeof(event));
    assert(F0713_DOOR_BuildAnimationEvent_Compat(
        0, 0, 0, DOOR_EFFECT_CLEAR, world.gameTick, &event) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1);
    memset(&result, 0, sizeof(result));
    assert(F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result) == 1);

    /* TIMELINE.C F0241:759-774: reopen before F0324, then retry at +2. */
    assert((squareData[0] & 0x07) == 0);
    assert(world.party.champions[0].hp.current < 100);
    assert(world.timeline.count == 1);
    assert(world.timeline.events[0].kind == TIMELINE_EVENT_DOOR_ANIMATE);
    assert(world.timeline.events[0].fireAtTick == 42);
    for (i = 0; i < result.emissionCount; ++i) {
        if (result.emissions[i].kind == EMIT_SOUND_REQUEST &&
            result.emissions[i].payload[0] == DM1_SND_PARTY_DAMAGED) {
            sawPartyDamaged = 1;
        }
    }
    assert(sawPartyDamaged);
}

static void test_orch_closing_door_creature_hazard_queues_f0209_danger(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[4];
    unsigned short squareFirstThings[4];
    struct TimelineEvent_Compat event;
    struct TickResult_Compat result;
    int i;
    int sawDangerReaction = 0;
    (void)sawDangerReaction;

    init_world(&world, &things, weapons, junks);
    memset(groups, 0, sizeof(groups));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    for (i = 0; i < 4; ++i) squareFirstThings[i] = THING_NONE;
    squareData[0] = square_for_test(DUNGEON_ELEMENT_DOOR, 1);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = 0;
    groups[0].count = 0;
    groups[0].health[0] = 100;
    things.loaded = 1;
    things.groups = groups;
    things.groupCount = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 4;
    dungeon.header.mapCount = 1;
    dungeon.header.squareFirstThingCount = 4;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 2;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 4;
    world.dungeon = &dungeon;
    world.gameTick = 60;
    world.partyMapIndex = 0;
    world.party.mapIndex = 0;
    world.party.mapX = 1;
    world.party.mapY = 1;

    memset(&event, 0, sizeof(event));
    assert(F0713_DOOR_BuildAnimationEvent_Compat(
        0, 0, 0, DOOR_EFFECT_CLEAR, world.gameTick, &event) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1);
    memset(&result, 0, sizeof(result));
    assert(F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result) == 1);

    /* TIMELINE.C F0241:783-795: F0191 survivor, F0209 CM3, reopen/thud,
     * then the original door event retries after its pre-increment. */
    assert((squareData[0] & 0x07) == 0);
    assert(groups[0].health[0] < 100);
    assert(world.timeline.count == 2);
    for (i = 0; i < world.timeline.count; ++i) {
        if (world.timeline.events[i].kind == TIMELINE_EVENT_CREATURE_REACTION) {
            struct DM1CreatureInfo_Compat info;
            const struct TimelineEvent_Compat* reaction = &world.timeline.events[i];
            sawDangerReaction = 1;
            assert(reaction->aux2 == DM1_EVENT_REACTION_DANGER_ON_SQUARE);
            /* GROUP.C:1972-1978 BUG0_68 is undefined in the original;
             * Firestaff's chosen zero must not become absolute fireAtTick. */
            assert(reaction->aux3 == 0 && (reaction->aux4 & 0x100));
            assert(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&world, 0, &info));
            assert(reaction->aux4 & TIMELINE_AUX4_SOURCE_PRIORITY_VALID);
            assert((reaction->aux4 & 0xff) == 255 - info.movementTicks);
        }
    }
    assert(sawDangerReaction);
}

static void test_orch_closing_door_creature_hazard_killed_all_runs_f0190_aftermath(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct DungeonGroup_Compat groups[1];
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    unsigned char squareData[4];
    unsigned short squareFirstThings[4];
    unsigned short columnsCumulativeSquareFirstThingCount[2] = {0, 1};
    unsigned char rawGroupData[16] = {0};
    unsigned char rawJunkData[8] = {0};
    struct TimelineEvent_Compat event;
    struct TickResult_Compat result;
    int i;
    int sawDoorRetry = 0;
    (void)sawDoorRetry;
    int sawSmokeAdvance = 0;
    (void)sawSmokeAdvance;

    init_world(&world, &things, weapons, junks);
    memset(groups, 0, sizeof(groups));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(squareData, 0, sizeof(squareData));
    for (i = 0; i < 4; ++i) squareFirstThings[i] = THING_NONE;
    squareData[0] = square_for_test(DUNGEON_ELEMENT_DOOR,
                                  1 | DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = make_thing(THING_TYPE_GROUP, 0);
    groups[0].next = THING_ENDOFLIST;
    groups[0].slot = make_thing(THING_TYPE_JUNK, 0);
    groups[0].creatureType = 0;
    groups[0].count = 0;
    groups[0].cells = 0xFFu;
    groups[0].health[0] = 1;
    junks[0].next = THING_ENDOFLIST;
    /* DUNGEON.C G0237 row168 is C124 Pendant Feral: native Junk.Type41,
     * matching init_world's decoded subtype setup. */
    junks[0].type = 41;
    junks[1].next = THING_NONE;
    write_u16_le_for_test(rawGroupData, groups[0].next);
    write_u16_le_for_test(rawGroupData + 2, groups[0].slot);
    rawGroupData[4] = groups[0].creatureType;
    rawGroupData[5] = groups[0].cells;
    write_u16_le_for_test(rawGroupData + 6, groups[0].health[0]);
    write_u16_le_for_test(rawJunkData, junks[0].next);
    write_u16_le_for_test(rawJunkData + 2, junks[0].type);
    write_u16_le_for_test(rawJunkData + 4, junks[1].next);
    things.thingCounts[THING_TYPE_GROUP] = 1;
    things.thingCounts[THING_TYPE_JUNK] = 2;
    things.rawThingData[THING_TYPE_GROUP] = rawGroupData;
    things.rawThingData[THING_TYPE_JUNK] = rawJunkData;
    things.loaded = 1;
    things.groups = groups;
    things.groupCount = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 4;
    dungeon.header.mapCount = 1;
    dungeon.header.squareFirstThingCount = 4;
    /* F0163/F0267 use the real compact SFT; the sole list is in X0. */
    dungeon.dungeonColumnCount = 2;
    dungeon.columnsCumulativeSquareFirstThingCount = columnsCumulativeSquareFirstThingCount;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 2;
    maps[0].height = 2;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 4;
    world.dungeon = &dungeon;
    world.gameTick = 60;
    world.partyMapIndex = 0;
    world.party.mapIndex = 0;
    world.party.mapX = 1;
    world.party.mapY = 1;
    world.creatureAICount = 1;
    world.creatureAI[0].reserved0 = 0;

    memset(&event, 0, sizeof(event));
    assert(F0713_DOOR_BuildAnimationEvent_Compat(
        0, 0, 0, DOOR_EFFECT_CLEAR, world.gameTick, &event) == 1);
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1);
    memset(&result, 0, sizeof(result));
    assert(F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result) == 1);

    /* TIMELINE.C F0241:783 calls F0191; GROUP.C F0191:956-980 delegates
     * each fatal slot to F0190, whose F0188/F0189 tail drops possessions,
     * emits smoke, unlinks the group, and removes its active state. */
    assert((squareData[0] & 0x07) == 0);
    assert(groups[0].health[0] == 0);
    assert(groups[0].next == THING_NONE);
    /* GROUP.C F0188:724-736 walks a local Slot cursor; F0189:759-766
     * retires Next/Health and leaves the original Slot word intact. */
    assert(groups[0].slot == make_thing(THING_TYPE_JUNK, 0));
    assert(read_u16_le_for_test(rawGroupData + 2) == groups[0].slot);
    assert(read_u16_le_for_test(rawGroupData) == THING_NONE);
    assert(read_u16_le_for_test(rawGroupData + 6) == 0);
    assert(junks[0].next == THING_ENDOFLIST);
    assert(read_u16_le_for_test(rawJunkData) == THING_ENDOFLIST);
    assert(junks[0].type == 41 && read_u16_le_for_test(rawJunkData + 2) == 41);
    assert((squareFirstThings[0] & 0x3FFFu) == make_thing(THING_TYPE_JUNK, 0));
    assert(world.creatureAICount == 0);
    assert(world.explosions.count == 1);
    assert(world.explosions.entries[0].explosionType == C040_EXPLOSION_SMOKE);
    assert(world.explosions.entries[0].mapIndex == 0);
    assert(world.explosions.entries[0].mapX == 0);
    assert(world.explosions.entries[0].mapY == 0);
    assert(world.explosions.entries[0].cell == EXPLOSION_CELL_CENTERED);
    for (i = 0; i < world.timeline.count; ++i) {
        if (world.timeline.events[i].kind == TIMELINE_EVENT_DOOR_ANIMATE) {
            sawDoorRetry = 1;
        }
        if (world.timeline.events[i].kind == TIMELINE_EVENT_EXPLOSION_ADVANCE) {
            sawSmokeAdvance = 1;
        }
    }
    assert(sawDoorRetry);
    assert(sawSmokeAdvance);
}

static void test_live_defender_luck_snapshot(void) {
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonJunk_Compat junks[2];
    struct CombatantChampionSnapshot_Compat defender;
    init_world(&world, &things, weapons, junks);
    world.party.champions[0].present = 1;
    world.party.champions[0].hp.current = 100;
    world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT] = 37;
    world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM] = 8;
    world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM] = 55;
    world.pc34F0306FirstOperandFirst = 1;
    assert(F0322_ORCH_BuildDefenderSnapshot_Compat(&world, 0, COMBAT_ATTACK_NORMAL, &defender));
    assert(defender.statisticLuck == 37 && defender.statisticLuckMin == 8 &&
           defender.statisticLuckMax == 55 && defender.useLegacyF0308LuckRange);
    world.pc34F0306FirstOperandFirst = 0;
    assert(F0322_ORCH_BuildDefenderSnapshot_Compat(&world, 0, COMBAT_ATTACK_NORMAL, &defender));
    assert(!defender.useLegacyF0308LuckRange && defender.statisticLuck == 37);
    world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT] = 255;
    world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM] = 248;
    world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM] = 240;
    assert(F0322_ORCH_BuildDefenderSnapshot_Compat(&world, 0, COMBAT_ATTACK_NORMAL, &defender));
    assert(defender.statisticLuck == -1 && defender.statisticLuckMin == -8 &&
           defender.statisticLuckMax == -16);
    world.pc34F0306FirstOperandFirst = 1;
    assert(F0322_ORCH_BuildDefenderSnapshot_Compat(&world, 0, COMBAT_ATTACK_NORMAL, &defender));
    assert(defender.statisticLuck == 255 && defender.statisticLuckMin == 248 &&
           defender.statisticLuckMax == 240);
}

static void test_f0308_luck_bounds(void) {
    unsigned seed;
    int sawBound = 0;
    for (seed = 1; seed <= 64 && !sawBound; ++seed) {
        struct RngState_Compat rng;
        struct CombatantChampionSnapshot_Compat champion;
        int lucky = -1;
        memset(&champion, 0, sizeof(champion));
        assert(F0730_COMBAT_RngInit_Compat(&rng, seed));
        champion.statisticLuck = 5;
        champion.statisticLuckMin = 10;
        champion.statisticLuckMax = 50;
        assert(F0308_COMBAT_IsChampionLuckyForSource_Compat(
            &champion, &rng, 100, &lucky));
        if (champion.statisticLuck != 5) {
            assert(lucky == 0 && champion.statisticLuck == 10);
            sawBound = 1;
        }
    }
    assert(sawBound);
}


/* MEDIA722 F0308 reads signed Luck bytes even when a snapshot carries
 * unsigned lifecycle storage. A negative current value must skip the
 * luck-range draw and F0026 must compare signed bounds. */
static void test_f0308_signed_luck_bytes(void) {
    unsigned seed;
    int sawFallback = 0;
    for (seed = 1; seed <= 64; ++seed) {
        struct RngState_Compat actual, expected;
        struct CombatantChampionSnapshot_Compat raw, signedValues;
        int lucky, signedLucky;
        memset(&raw, 0, sizeof(raw));
        raw.statisticLuck = 255;     /* -1 */
        raw.statisticLuckMin = 248;  /* -8 */
        raw.statisticLuckMax = 127;
        signedValues = raw;
        signedValues.statisticLuck = -1;
        signedValues.statisticLuckMin = -8;
        assert(F0730_COMBAT_RngInit_Compat(&actual, seed));
        expected = actual;
        assert(F0308_COMBAT_IsChampionLuckyForI34ESource_Compat(
            &signedValues, &expected, 100, &signedLucky));
        assert(F0308_COMBAT_IsChampionLuckyForI34ESource_Compat(
            &raw, &actual, 100, &lucky));
        assert(lucky == signedLucky);
        assert(raw.statisticLuck == signedValues.statisticLuck);
        assert(memcmp(&actual, &expected, sizeof(actual)) == 0);
        if (raw.statisticLuck == 1) {
            struct RngState_Compat source;
            assert(F0730_COMBAT_RngInit_Compat(&source, seed));
            if (F0732_COMBAT_RngRandom_Compat(&source, 2))
                (void)F0732_COMBAT_RngRandom_Compat(&source, 100);
            assert(memcmp(&actual, &source, sizeof(actual)) == 0);
            assert(lucky == 0);
            sawFallback = 1;
        }
    }
    assert(sawFallback);
}


static void test_f0311_atari_f20_load_and_rng(void) {
    DM1F0230DexteritySourceInputPc34_Compat source = { 60, 300, 400, 0 };
    struct RngState_Compat actual, expected;
    int dexterity, high, low, raw;
    assert(F0730_COMBAT_RngInit_Compat(&actual, 42));
    expected = actual;
    raw = 60 + F0732_COMBAT_RngRandom_Compat(&expected, 8);
    raw -= ((raw >> 1) * 300) / 400;
    high = 100 - F0732_COMBAT_RngRandom_Compat(&expected, 8);
    low = 1 + F0732_COMBAT_RngRandom_Compat(&expected, 8);
    raw >>= 1;
    if (raw < low) raw = low;
    if (raw > high) raw = high;
    assert(F0311_COMBAT_GetDexterityForAtariF20Source_Compat(
        &source, &actual, &dexterity));
    assert(dexterity == raw);
    assert(memcmp(&actual, &expected, sizeof(actual)) == 0);
}

static void test_f0311_clamped_load_and_rng(void) {
    DM1F0230DexteritySourceInputPc34_Compat source = { 60, 300, 400, 0 };
    struct RngState_Compat actual, expected;
    int dexterity, high, low, raw;
    assert(F0730_COMBAT_RngInit_Compat(&actual, 42));
    expected = actual;
    raw = 60 + F0732_COMBAT_RngRandom_Compat(&expected, 8);
    raw -= ((raw >> 1) * 300) / 400;
    if (raw < 2) raw = 2;
    high = 100 - F0732_COMBAT_RngRandom_Compat(&expected, 8);
    low = 1 + F0732_COMBAT_RngRandom_Compat(&expected, 8);
    raw >>= 1;
    if (raw < low) raw = low;
    if (raw > high) raw = high;
    assert(F0311_COMBAT_GetDexterityForI34ESource_Compat(
        &source, &actual, &dexterity));
    assert(dexterity == raw);
    assert(memcmp(&actual, &expected, sizeof(actual)) == 0);
}

int main(void) {
    test_f0311_atari_f20_load_and_rng();
    test_f0311_clamped_load_and_rng();
    test_f0308_luck_bounds();
    test_f0308_signed_luck_bytes();
    test_live_defender_luck_snapshot();
    if (getenv("FIRESTAFF_TEST_LIVE_LUCK_ONLY")) return 0;
    test_orch_f0303_inventory_and_rest_query();
    test_orch_f0303_hidden_heal_query();
    test_orch_projectile_spell_uses_hidden_skill_query_value();
    test_orch_source_spell_projectile_publishes_c14_c49_atomically();
    test_orch_light_spell_uses_source_light_amount_and_party_map();
    test_orch_darkness_spell_decays_back_to_zero_without_clamp();
    test_orch_magic_torch_spell_decays_back_to_zero();
    test_orch_spell_status_timeout_aux_tags_expire_magic_state();
    test_orch_thieves_eye_spell_uses_f0412_square_duration();
    test_orch_invisibility_spell_mirrors_lifecycle_counter();
    test_orch_party_shield_spell_mirrors_lifecycle_defense();
    test_orch_fire_shield_spell_mirrors_lifecycle_defense();
    test_orch_footprints_spell_mirrors_lifecycle_counter_and_scent();
    test_orch_potion_spell_mutates_empty_flask_in_hand();
    test_orch_zokathra_spell_materializes_in_ready_hand();
    test_orch_zokathra_spell_falls_back_to_party_square();
    test_orch_zokathra_respects_three_reserved_bone_records();
    test_orch_zokathra_preserves_cell_aliased_floor_junk();
    test_orch_f0312_skill_bonus_uses_live_f0303_values();
    test_combat_f0313_wound_defense_final_shift_and_clamp();
    test_orch_turn_rotates_champion_cell_and_direction();
    test_orch_projectile_create_preserves_associated_thing();
    test_orch_projectile_move_event_advances_and_reschedules();
    test_orch_projectile_ignores_same_square_different_cell_projectile();
    test_orch_projectile_ignores_inactive_same_cell_runtime_slot();
    test_orch_projectile_collision_despawns_both_projectiles();
    test_orch_projectile_collision_runs_both_impact_tails();
    test_orch_projectile_wall_impact_creates_explosion();
    test_orch_magical_wall_impact_zero_adjusted_explosion_skips_spawn_and_sound();
    test_orch_magical_wall_impact_nonzero_adjusted_explosion_spawns();
    test_orch_projectile_wall_impact_emits_non_explosion_sound();
    test_orch_projectile_wall_impact_materializes_associated_weapon();
    test_orch_projectile_champion_hit_materializes_on_impact_square();
    test_orch_projectile_wall_impact_appends_associated_weapon_raw_tail();
    test_orch_projectile_portcullis_uses_object_allowed_slots();
    test_orch_slime_wall_impact_emits_wooden_thud_without_explosion();
    test_orch_projectile_closed_door_impact_destroys_door();
    test_orch_non_weapon_door_impact_emits_wooden_thud();
    test_orch_magical_door_impact_schedules_explosion_and_door_attack();
    test_orch_magical_door_impact_zero_adjusted_explosion_skips_spawn();
    test_orch_magical_door_impact_nonzero_adjusted_explosion_spawns();
    test_orch_thrown_potion_door_impact_uses_potion_power();
    test_orch_open_door_projectile_toggles_button_door();
    test_orch_open_door_projectile_without_button_only_thuds();
    test_orch_projectile_champion_hit_applies_damage();
    test_orch_projectile_champion_hit_uses_lifecycle_shield_defense();
    test_orch_projectile_champion_hit_uses_equipped_armour_defense();
    test_orch_projectile_champion_hit_uses_hand_shield_strength();
    test_orch_projectile_champion_hit_applies_poison();
    test_orch_projectile_champion_hit_poison_kill_does_not_reschedule();
    test_orch_projectile_champion_hit_uses_f0321_magic_scale();
    test_orch_projectile_champion_hit_uses_f0313_rng_scale();
    test_orch_projectile_group_hit_applies_damage();
    test_orch_projectile_fireball_heals_black_flame_without_reaction();
    test_orch_projectile_group_hit_at_zero_coordinate();
    test_orch_projectile_group_hit_all_kill_cleans_up_group();
    test_orch_projectile_group_hit_killed_some_applies_f0190_side_effects();
    test_orch_projectile_group_hit_keeps_thrown_sharp_weapon();
    test_orch_f0266_group_move_precheck_keeps_thrown_sharp_weapon();
    test_orch_explosion_advance_applies_group_damage();
    test_orch_explosion_advance_applies_party_damage();
    test_orch_explosion_advance_fire_shield_blocks_party_damage();
    test_orch_explosion_advance_emits_party_champion_down();
    test_champion_cell_serializes_through_reserved_v1_byte();
    test_orch_cmd_attack_emits_live_f0312_skill_bonus_snapshot();
    test_orch_cmd_attack_prefers_live_action_hand_weapon_class();
    test_orch_cmd_attack_unresolved_weapon_without_marker_is_noop();
    test_orch_creature_snapshot_uses_live_group_and_profile();
    test_orch_cmd_attack_applies_live_group_damage();
    test_orch_cmd_attack_awards_f0231_xp_and_hit_stamina();
    test_orch_cmd_attack_spends_f0231_miss_stamina_without_xp();
    test_orch_cmd_attack_f0231_stamina_underflow_emits_down();
    test_orch_cmd_attack_uses_f0312_weight_stamina_wound_strength();
    test_orch_cmd_attack_f0407_closed_door_attack();
    test_orch_cmd_attack_schedules_f0231_adjacent_reaction();
    test_orch_cmd_attack_all_kill_unlinks_group_without_reaction();
    test_orch_cmd_attack_killed_some_creates_f0190_smoke();
    test_orch_cmd_attack_killed_some_f0190_fear_skips_reaction();
    test_orch_cmd_attack_uses_reserved2_action_damage_factor();
    test_orch_cmd_attack_uses_doubled_map_difficulty();
    test_orch_cmd_attack_auto_targets_front_group();
    test_orch_cmd_attack_auto_target_without_group_is_noop();
    test_orch_cmd_attack_direct_live_action_without_group_is_noop();
    test_orch_cmd_attack_direct_invalid_group_with_live_table_is_noop();
    test_orch_cmd_attack_direct_invalid_creature_with_live_table_is_noop();
    test_orch_cmd_attack_empty_hand_punch_uses_live_melee();
    test_orch_cmd_attack_dead_champion_live_target_is_noop();
    test_orch_cmd_attack_invalid_champion_auto_target_is_noop();
    test_orch_cmd_attack_candidate_target_no_action_side_effects();
    test_orch_cmd_attack_back_row_blocked_by_front_champion();
    test_orch_cmd_attack_disrupt_rejects_material_creature();
    test_orch_cmd_attack_uses_reserved2_action_skill_index();
    test_orch_cmd_attack_writes_back_luck_after_f0735();
    test_orch_periodic_effects_decrement_torches_f0338();
    test_orch_closing_door_party_hazard_applies_f0324();
    test_orch_closing_door_creature_hazard_queues_f0209_danger();
    test_orch_closing_door_creature_hazard_killed_all_runs_f0190_aftermath();
    puts("ok: M10 orchestrator DM1 F0303 skill query uses lifecycle inventory/rest inputs");
    return 0;
}
