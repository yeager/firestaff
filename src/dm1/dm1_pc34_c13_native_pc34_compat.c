#include "dm1_pc34_c13_native_pc34_compat.h"
#include "dm1_v1_resurrection_pc34_compat.h"
#include <string.h>

/* The existing admitted graphics/program-profile path distinguishes these
 * PC34 editions. Projectile PC34 also includes Amiga36; that shared impact
 * policy alone does not select the native PC EVENT ordering/altar slice. */
int DM1_PC34_C13ProfileFromGraphicsMd5(const char* graphicsMd5)
{
    return graphicsMd5 &&
        (!strcmp(graphicsMd5, "fa6b1aa29e191418713bf2cda93d962e") ||
         !strcmp(graphicsMd5, "f934d97e43e1ba6e5159839acbcd0611"));
}


int DM1_PC34_C13SourceMatches(const struct GameWorld_Compat* world,
    const struct DM1_Event_V1* source, const struct TimelineEvent_Compat* event)
{
    if (!world || !source || !event || !world->dungeon ||
        !world->dungeon->maps || world->party.championCount < 1 ||
        world->party.championCount > CHAMPION_MAX_PARTY || source->type != DM1_EVENT_VI_ALTAR_REBIRTH ||
        source->priority >= CHAMPION_MAX_PARTY ||
        source->priority >= world->party.championCount ||
        !world->party.champions[source->priority].present ||
        source->c_cell > 3 || source->c_effect > 2 ||
        (source->map_time >> 24) >= world->dungeon->header.mapCount) return 0;
    if (source->b_mapX >= world->dungeon->maps[source->map_time >> 24].width ||
        source->b_mapY >= world->dungeon->maps[source->map_time >> 24].height) return 0;
    return event->kind == TIMELINE_EVENT_VI_ALTAR_REBIRTH &&
        event->fireAtTick == (source->map_time & 0x00ffffffu) &&
        event->mapIndex == (int)(source->map_time >> 24) &&
        event->mapX == source->b_mapX && event->mapY == source->b_mapY &&
        event->cell == source->c_cell && event->aux0 == DM1_EVENT_VI_ALTAR_REBIRTH &&
        event->aux1 == source->c_effect && !event->aux2 && !event->aux3 &&
        event->aux4 == source->priority;
}

int DM1_PC34_C13Revive(struct GameWorld_Compat* world, int championIndex)
{
    struct ChampionState_Compat* champion;
    RebirthHealthResult_Compat health;
    int i, used = 0;
    if (!world || championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY ||
        world->party.championCount > CHAMPION_MAX_PARTY ||
        championIndex >= world->party.championCount ||
        !(champion = &world->party.champions[championIndex])->present ||
        champion->cell > 3 || world->party.direction < 0 || world->party.direction > 3) return 0;
    /* F0285 only reports living champions. Keep this source operation
     * distinct from mirror resurrection, which clears wounds/poison. */
    for (i = 0; i < world->party.championCount; ++i)
        if (world->party.champions[i].present && world->party.champions[i].hp.current &&
            world->party.champions[i].cell == champion->cell) used = 1;
    if (used) {
        int cell;
        for (cell = 0; cell < 4; ++cell) {
            used = 0;
            for (i = 0; i < world->party.championCount; ++i)
                if (world->party.champions[i].present && world->party.champions[i].hp.current &&
                    world->party.champions[i].cell == cell) used = 1;
            if (!used) break;
        }
        if (cell == 4) return 0;
        champion->cell = (unsigned char)cell;
    }
    champion->load = 0;
    for (i = 0; i < CHAMPION_SLOT_COUNT; ++i) champion->inventory[i] = THING_NONE;
    health = F0863_RESURRECTION_ComputeRebirthHealth_Compat((int16_t)champion->hp.maximum);
    champion->hp.maximum = (unsigned short)health.newMaxHealth;
    /* F0283 halves the health; Theron's Quest (0xDE47) gives all of it. */
    champion->hp.current = world->dm1MeleeEdition == DM1_MELEE_EDITION_THERON ?
        champion->hp.maximum : (unsigned short)health.newCurrentHealth;
    champion->hp.shifted = (unsigned short)(champion->hp.maximum << 1);
    champion->direction = (unsigned char)world->party.direction;
    return 1;
}
