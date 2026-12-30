/* Rules found missing in the 2026-12-30 comparison with ReDMCSB I34E, on the
 * physical PC34 EVENT pool. Constructed fixtures, not media evidence:
 * GROUP.C F0147/F0176/F0190/F0191/F0202/F0208/F0209, PROJEXPL.C
 * F0213/F0217/F0219/F0220 and MOVESENS.C F0267. */
#include "dm1_v1_resident_tp_fixture.h"
#include "../src/memory/memory_tick_orchestrator_pc34_compat.c"

static ResidentTpFixture f;
static struct DungeonDoor_Compat door;
static unsigned char rawDoor[4];

static int setup(int type, int cells, int health)
{
    RT_CHECK(rt_init(&f, 0));
    /* A plain corridor square; the fixture's teleporter is not used. */
    f.things.teleporterCount = f.things.thingCounts[THING_TYPE_TELEPORTER] =
        f.dungeon.header.thingCounts[THING_TYPE_TELEPORTER] = 0;
    f.heads[0] = THING_TYPE_GROUP << 10;
    f.squares[0][4] = (DUNGEON_ELEMENT_CORRIDOR << 5) | DUNGEON_SQUARE_MASK_THING_LIST;
    f.groups[0].creatureType = (unsigned char)type;
    f.groups[0].cells = (unsigned char)cells;
    for (int i = 0; i < 4; ++i) f.groups[0].health[i] = (unsigned short)health;
    f.maps[0].allowedCreatureTypes[0] = (unsigned char)type;
    rt_group_raw(&f, 0);
    f.world.creatureAI[0].creatureType = type;
    f.world.creatureAI[0].groupCells = cells;
    f.world.masterRng.seed = 7;
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 100, 32));
    return 1;
}
static int event_count(int type)
{
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    int physical, found = 0;
    for (int first = 0; F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline, first,
             &physical, &source, &payload); first = physical + 1)
        found += source.type == type;
    return found;
}
static int sounds(const struct TickResult_Compat *r, int sound)
{
    int found = 0;
    for (int i = 0; i < r->emissionCount; ++i)
        found += r->emissions[i].kind == EMIT_SOUND_REQUEST && r->emissions[i].payload[0] == sound;
    return found;
}
static int creature_type(unsigned want, unsigned reject, int size)
{
    struct DM1CreatureInfo_Compat info;
    for (int type = 0; type < 27; ++type)
        if (F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world, type, &info) &&
            (info.attributes & want) == want && !(info.attributes & reject) &&
            info.movementTicks != 255 &&
            (size < 0 || (info.attributes & DM1_ATTR_SIZE_MASK) == (unsigned)size))
            return type;
    return -1;
}

/* F0176 reads the packed live facing on the party map (F0147). */
static int half_square_facing(void)
{
    int type;
    RT_CHECK(rt_init(&f, 0));
    type = creature_type(0, 0, DM1_SIZE_HALF_SQUARE);
    RT_CHECK(type >= 0 && setup(type, 0, 100));
    for (int stored = 0; stored < 2; ++stored)
        for (int live = 0; live < 2; ++live) {
            int hits = 0, expected;
            f.groups[0].direction = (unsigned char)stored;
            f.world.pc34ActiveGroupDirections[0] = (unsigned char)live;
            /* GROUP.C F0176:187-193, creature cell 0. */
            expected = live ? 0x3 : 0x9;
            for (int cell = 0; cell < 4; ++cell) {
                unsigned char cells[4];
                int c = cell;
                if ((live & 1) == (cell & 1)) c = (cell + 3) & 3;
                RT_CHECK((orch_group_creature_index_for_cell_f0176_compat(
                    &f.world, &f.groups[0], 0, cell) >= 0) ==
                    (0 == c || 0 == ((c + 1) & 3)));
                hits |= (0 == c || 0 == ((c + 1) & 3)) << cell;
                orch_build_group_projectile_impact_cells_compat(&f.world, 0, &f.groups[0], cells);
                RT_CHECK((cells[cell] != 0) == (0 == c || 0 == ((c + 1) & 3)));
            }
            RT_CHECK(hits == expected);
        }
    puts("PASS half-square creatures are hit by their live facing");
    return 1;
}
/* PROJEXPL.C F0220: a poison cloud's survivors react; a non-material
 * explosion on the party map hurts only attacking Zytaz. */
static int c25_group_damage(void)
{
    struct CombatAction_Compat action;
    struct TickResult_Compat r;
    int type;
    RT_CHECK(rt_init(&f, 0));
    type = creature_type(0, DM1_ATTR_NON_MATERIAL | DM1_ATTR_ARCHENEMY, -1);
    memset(&action, 0, sizeof(action)); memset(&r, 0, sizeof(r));
    action.targetMapX = action.targetMapY = 1; action.rawAttackValue = 10;
    RT_CHECK(setup(type, 0xff, 500));
    RT_CHECK(orch_apply_c25_group_damage_f0220_compat(&f.world,
        C007_EXPLOSION_POISON_CLOUD, &action, &r));
    RT_CHECK(f.groups[0].health[0] < 500 &&
        event_count(DM1_EVENT_REACTION_DANGER_ON_SQUARE) == 1);
    RT_CHECK(setup(type, 0xff, 1));
    RT_CHECK(orch_apply_c25_group_damage_f0220_compat(&f.world,
        C007_EXPLOSION_POISON_CLOUD, &action, &r));
    RT_CHECK(event_count(DM1_EVENT_REACTION_DANGER_ON_SQUARE) == 0);
    for (int attacking = 0; attacking < 2; ++attacking) {
        struct RngState_Compat rng;
        int damage;
        RT_CHECK(setup(19, 0xff, 500));
        f.world.creatureAI[0].aspect[0] = attacking ? 0x80 : 0;
        action.rawAttackValue = 80;
        rng = f.world.masterRng;
        /* PROJEXPL.C:835-841: 80-10 + R(21) + R(4). */
        damage = attacking ? 70 + F0732_COMBAT_RngRandom_Compat(&rng, 21) : 0;
        if (attacking) damage += F0732_COMBAT_RngRandom_Compat(&rng, 4);
        RT_CHECK(orch_apply_c25_group_damage_f0220_compat(&f.world,
            C003_EXPLOSION_HARM_NON_MATERIAL, &action, &r));
        RT_CHECK(f.groups[0].health[0] == 500 - damage &&
            f.world.masterRng.seed == rng.seed);
    }
    /* F0190:828: defense 255 takes no damage at all. */
    type = creature_type(DM1_ATTR_ARCHENEMY, 0, -1);
    RT_CHECK(type >= 0 && setup(type, 0xff, 180));
    action.rawAttackValue = 200;
    RT_CHECK(orch_apply_c25_group_damage_f0220_compat(&f.world,
        C000_EXPLOSION_FIREBALL, &action, &r));
    RT_CHECK(f.groups[0].health[0] == 180);
    puts("PASS poison cloud reaction, Zytaz and Lord Chaos");
    return 1;
}
/* PROJEXPL.C F0213:163-170: explosions request their own sound. */
static int explosion_sound(void)
{
    struct TickInput_Compat input;
    struct TickResult_Compat r;
    DM1RuntimeContext_Compat context;
    struct ProjectileCreateInput_Compat in;
    int slot = -1, heard = 0;
    RT_CHECK(orch_explosion_sound_f0213_compat(C000_EXPLOSION_FIREBALL, 81) == DM1_SND_STRONG_EXPLOSION &&
        orch_explosion_sound_f0213_compat(C002_EXPLOSION_LIGHTNING_BOLT, 80) == DM1_SND_WEAK_EXPLOSION &&
        orch_explosion_sound_f0213_compat(C007_EXPLOSION_POISON_CLOUD, 200) == DM1_SND_SPELL &&
        orch_explosion_sound_f0213_compat(C040_EXPLOSION_SMOKE, 200) == DM1_SND_NONE);
    RT_CHECK(setup(CREATURE_TYPE_TROLIN, 0xff, 5000));
    memset(&in, 0, sizeof(in));
    csb_v1_projectile_speed_normalization_set(0);
    in.category = PROJECTILE_CATEGORY_MAGICAL; in.subtype = PROJECTILE_SUBTYPE_FIREBALL;
    in.associatedThing = 0xff80; in.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    in.mapX = in.mapY = 1; in.kineticEnergy = 200; in.attack = 200; in.stepEnergy = 5;
    in.currentTick = 100;
    RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &in, &slot));
    memset(&input, 0, sizeof(input)); input.command = CMD_NONE;
    memset(&context, 0, sizeof(context));
    context.projectileSourceProfileBound = 1;
    context.projectileSourceProfile = DM1_F0216_SOURCE_PC34;
    for (int tick = 0; tick < 5; ++tick) {
        memset(&r, 0, sizeof(r));
        RT_CHECK(F0884_ORCH_ApplySourceFrameCommand_Compat(&f.world, &input, &r) == ORCH_OK);
        RT_CHECK(F0884_ORCH_EndSourceInputPhaseWithContext_Compat(&f.world, &r,
            NULL, NULL, NULL, &context) == ORCH_OK);
        RT_CHECK(!f.world.pc34NativeTimelineFault);
        heard += sounds(&r, DM1_SND_STRONG_EXPLOSION);
    }
    RT_CHECK(heard == 1);
    puts("PASS a fireball that hits a creature is heard once");
    return 1;
}
/* F0209 in a quiet corridor: aspect events follow a wandering group, and
 * the square types of F0202 decide where it may go. */
static int wander(int type, int nextSquare, int withDoor, int *moved, int *aspects)
{
    struct TickInput_Compat input;
    struct TickResult_Compat r;
    memset(&input, 0, sizeof(input)); input.command = CMD_NONE;
    *moved = *aspects = 0;
    RT_CHECK(setup(type, 0xff, 500));
    f.squares[0][0] = DUNGEON_ELEMENT_WALL << 5;
    f.squares[0][3] = (unsigned char)nextSquare;
    if (withDoor) {
        /* (1,0) precedes the group's square in the column's thing list. */
        memset(&door, 0, sizeof(door)); memset(rawDoor, 0, sizeof(rawDoor));
        door.next = THING_ENDOFLIST; rt_word(rawDoor, THING_ENDOFLIST);
        f.things.doors = &door; f.things.rawThingData[THING_TYPE_DOOR] = rawDoor;
        f.things.doorCount = f.things.thingCounts[THING_TYPE_DOOR] =
            f.dungeon.header.thingCounts[THING_TYPE_DOOR] = 1;
        f.squares[0][3] |= DUNGEON_SQUARE_MASK_THING_LIST;
        f.heads[0] = THING_TYPE_DOOR << 10;
        f.heads[1] = THING_TYPE_GROUP << 10;
        f.columns[2] = 2;
        for (int i = 3; i < 6; ++i) f.columns[i] = 2;
    }
    f.world.party.champions[0].stamina.current =
        f.world.party.champions[0].stamina.maximum = 400;
    f.world.party.champions[0].food = f.world.party.champions[0].water = 1500;
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle, &f.world.party));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    memset(&r, 0, sizeof(r));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world, &r) == 1);
    for (int tick = 0; tick < 400; ++tick) {
        memset(&r, 0, sizeof(r));
        RT_CHECK(F0884_ORCH_ApplySourceFrameCommand_Compat(&f.world, &input, &r) == ORCH_OK);
        RT_CHECK(F0884_ORCH_EndSourceInputPhaseWithContext_Compat(&f.world, &r,
            NULL, NULL, NULL, NULL) == ORCH_OK);
        RT_CHECK(!f.world.pc34NativeTimelineFault);
        if (tick > 20) *aspects += event_count(DM1_EVENT_UPDATE_ASPECT_GROUP);
        if (f.world.creatureAI[0].groupMapY == 0) *moved = 1;
    }
    return 1;
}
static int f0209(void)
{
    int walker, flier, ghost, moved, aspects;
    const int corridor = DUNGEON_ELEMENT_CORRIDOR << 5;
    const int pit = (DUNGEON_ELEMENT_PIT << 5) | 8, closed = (DUNGEON_ELEMENT_DOOR << 5) | 4;
    RT_CHECK(rt_init(&f, 0));
    walker = creature_type(0, DM1_ATTR_LEVITATION | DM1_ATTR_NON_MATERIAL | DM1_ATTR_ARCHENEMY, -1);
    flier = creature_type(DM1_ATTR_LEVITATION, DM1_ATTR_NON_MATERIAL | DM1_ATTR_ARCHENEMY, -1);
    ghost = creature_type(DM1_ATTR_NON_MATERIAL, DM1_ATTR_ARCHENEMY, -1);
    RT_CHECK(walker >= 0 && flier >= 0 && ghost >= 0);
    RT_CHECK(wander(walker, corridor, 0, &moved, &aspects) && moved && aspects);
    RT_CHECK(wander(walker, pit, 0, &moved, &aspects) && !moved);
    RT_CHECK(wander(flier, pit, 0, &moved, &aspects) && moved);
    RT_CHECK(wander(walker, closed, 1, &moved, &aspects) && !moved);
    RT_CHECK(wander(ghost, closed, 1, &moved, &aspects) && moved);
    puts("PASS wandering groups keep their aspect events, fly over pits and pass doors");
    return 1;
}
/* MOVESENS.C F0267:472-537: a projectile follows chained teleporters. */
static int chained_teleporters(void)
{
    static struct DungeonTeleporter_Compat tp[2];
    static unsigned char rawTp[12];
    struct ProjectileInstance_Compat p;
    struct CellContentDigest_Compat digest;
    RT_CHECK(setup(CREATURE_TYPE_TROLIN, 0xff, 100));
    /* Map 1: (0,0) flies east into (1,0), which leads to (1,1), then (2,2). */
    memset(tp, 0, sizeof(tp));
    f.things.teleporters = tp; f.things.rawThingData[THING_TYPE_TELEPORTER] = rawTp;
    f.things.teleporterCount = f.things.thingCounts[THING_TYPE_TELEPORTER] =
        f.dungeon.header.thingCounts[THING_TYPE_TELEPORTER] = 2;
    for (int i = 0; i < 2; ++i) {
        tp[i].next = THING_ENDOFLIST; tp[i].scope = 3; tp[i].targetMapIndex = 1;
        tp[i].targetMapX = (unsigned char)(1 + i); tp[i].targetMapY = (unsigned char)(1 + i);
        rt_word(rawTp + 6 * i, THING_ENDOFLIST);
        rt_word(rawTp + 6 * i + 2, (1u + i) | ((1u + i) << 5) | (3u << 13));
        rt_word(rawTp + 6 * i + 4, 1u << 8);
        f.squares[1][3 + i] = (DUNGEON_ELEMENT_TELEPORTER << 5) | 8 | DUNGEON_SQUARE_MASK_THING_LIST;
        f.heads[1 + i] = (unsigned short)((THING_TYPE_TELEPORTER << 10) | i);
    }
    f.columns[5] = 3;
    memset(&p, 0, sizeof(p));
    p.mapIndex = 1; p.direction = 1; p.cell = 1; p.firstMoveGraceFlag = 1; p.reserved3 = 1;
    p.kineticEnergy = 50; p.attack = 50; p.stepEnergy = 5;
    RT_CHECK(orch_build_projectile_digest_compat(&f.world, &p, 0, 1, &digest));
    RT_CHECK(digest.destMapIndex == 1 && digest.destMapX == 2 && digest.destMapY == 2);
    /* A teleporter that targets itself ends the chain. */
    tp[1].targetMapX = tp[1].targetMapY = 1;
    rt_word(rawTp + 8, 1u | (1u << 5) | (3u << 13));
    RT_CHECK(orch_build_projectile_digest_compat(&f.world, &p, 0, 1, &digest));
    RT_CHECK(digest.destMapX == 1 && digest.destMapY == 1);
    puts("PASS projectiles follow chained teleporters");
    return 1;
}
int main(void)
{
    int ok = half_square_facing();
    ok &= c25_group_damage(); ok &= explosion_sound(); ok &= f0209();
    ok &= chained_teleporters();
    return ok ? 0 : 1;
}
