#ifndef M11_DM1_OITU_POSE_H
#define M11_DM1_OITU_POSE_H

#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"

/* ReDMCSB DUNGEON.C F0147:1303-1310 uses ACTIVE_GROUP directions
 * on the party map. DUNVIEW.C F0115:5222,5242-5244,5299,5321-5344
 * selects the individual direction and aspect. A centred single Oitu
 * has member zero. Require a unique live owner and the matching packed
 * direction, including on the tick a turn precedes the GROUP mirror. */
static inline const struct CreatureAIState_Compat *m11_dm1_pc34_oitu_active(
    const M11_GameViewState *state, unsigned short groupThing,
    int mapIndex, int mapX, int mapY)
{
    const struct DungeonThings_Compat *things=state->world.things;
    const struct CreatureAIState_Compat *owner=NULL;
    int group=THING_GET_INDEX(groupThing);
    if(THING_GET_TYPE(groupThing)!=THING_TYPE_GROUP || !things || !things->groups ||
       group>=things->groupCount || things->groups[group].creatureType!=21 ||
       things->groups[group].count || !things->groups[group].health[0] ||
       mapIndex!=state->world.partyMapIndex || mapIndex!=state->world.party.mapIndex ||
       state->world.creatureAICount<1 ||
       state->world.creatureAICount>GAMEWORLD_CREATURE_AI_CAPACITY)return NULL;
    for(int i=0;i<state->world.creatureAICount;i++){
        const struct CreatureAIState_Compat *active=&state->world.creatureAI[i];
        if(active->reserved0!=group)continue;
        if(owner || active->creatureType!=21 || active->groupMapIndex!=mapIndex ||
           active->groupMapX!=mapX || active->groupMapY!=mapY ||
           active->groupCells!=0xff || i>=state->world.pc34ActiveGroupSourceCount ||
           state->world.pc34ActiveGroupSourceSlotValid[i]!=1 ||
           (active->groupDirection&3)!=(state->world.pc34ActiveGroupDirections[i]&3))
            return NULL;
        owner=active;
    }
    return owner;
}

#endif
