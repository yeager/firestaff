#ifndef M11_DM1_OITU_POSE_H
#define M11_DM1_OITU_POSE_H

#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"

/* ReDMCSB DUNVIEW.C F0115:5222,5242,5299,5321-5344 reads the
 * individual ACTIVE_GROUP aspect. A centred single Oitu has member
 * zero, so a second Oitu in the same view cannot inherit its strike.
 * Require the live owner and the same direction as the source plan. */
static inline int m11_dm1_pc34_oitu_attacking(const M11_GameViewState *state,
    unsigned short groupThing, int mapIndex, int mapX, int mapY, int direction)
{
    const struct DungeonThings_Compat *things=state->world.things;
    int group=THING_GET_INDEX(groupThing),attack=-1;
    if(THING_GET_TYPE(groupThing)!=THING_TYPE_GROUP || !things || !things->groups ||
       group>=things->groupCount || things->groups[group].creatureType!=21 ||
       things->groups[group].count || !things->groups[group].health[0] ||
       mapIndex!=state->world.partyMapIndex || mapIndex!=state->world.party.mapIndex ||
       state->world.creatureAICount<1 ||
       state->world.creatureAICount>GAMEWORLD_CREATURE_AI_CAPACITY)return 0;
    for(int i=0;i<state->world.creatureAICount;i++){
        const struct CreatureAIState_Compat *active=&state->world.creatureAI[i];
        if(active->reserved0!=group)continue;
        if(attack>=0 || active->creatureType!=21 || active->groupMapIndex!=mapIndex ||
           active->groupMapX!=mapX || active->groupMapY!=mapY ||
           active->groupCells!=0xff || (active->groupDirection&3)!=direction)return 0;
        attack=(active->aspect[0]&0x80u)!=0;
    }
    return attack==1;
}

#endif
