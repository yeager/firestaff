#ifndef M11_DM1_SINGLE_POSE_H
#define M11_DM1_SINGLE_POSE_H

#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_creature_render_pc34_compat.h"

/* ReDMCSB DUNGEON.C F0147:1303-1310 uses ACTIVE_GROUP directions
 * on the party map. DUNVIEW.C F0115:5222,5242-5244,5299,5321-5344
 * selects the individual direction and aspect. A centred single Oitu or Vexirk
 * has member zero. Require a unique live owner and the matching packed
 * direction, including on the tick a turn precedes the GROUP mirror. */
static inline const struct CreatureAIState_Compat *m11_dm1_pc34_single_active(
    const M11_GameViewState *state, unsigned short groupThing,
    int mapIndex, int mapX, int mapY)
{
    const struct DungeonThings_Compat *things=state->world.things;
    const struct CreatureAIState_Compat *owner=NULL;
    int group=THING_GET_INDEX(groupThing);
    if(THING_GET_TYPE(groupThing)!=THING_TYPE_GROUP || !things || !things->groups ||
       group>=things->groupCount ||
       (things->groups[group].creatureType!=21 && things->groups[group].creatureType!=14) ||
       things->groups[group].count || !things->groups[group].health[0] ||
       mapIndex!=state->world.partyMapIndex || mapIndex!=state->world.party.mapIndex ||
       state->world.creatureAICount<1 ||
       state->world.creatureAICount>GAMEWORLD_CREATURE_AI_CAPACITY)return NULL;
    for(int i=0;i<state->world.creatureAICount;i++){
        const struct CreatureAIState_Compat *active=&state->world.creatureAI[i];
        if(active->reserved0!=group)continue;
        if(owner || active->creatureType!=things->groups[group].creatureType || active->groupMapIndex!=mapIndex ||
           active->groupMapX!=mapX || active->groupMapY!=mapY ||
           active->groupCells!=0xff || i>=state->world.pc34ActiveGroupSourceCount ||
           state->world.pc34ActiveGroupSourceSlotValid[i]!=1 ||
           (active->groupDirection&3)!=(state->world.pc34ActiveGroupDirections[i]&3))
            return NULL;
        owner=active;
    }
    return owner;
}

/* I34E/I34M DUNVIEW.C:5242,5384-5385,5524-5533. The direction
 * delta runs from the creature to the party. The special D2 front
 * can be reflected even when the ordinary aspect flip is clear. */
static inline int m11_dm1_pc34_single_mirror(
    const struct CreatureAIState_Compat *active,int partyDirection,int depth)
{
    int delta=dm1_creature_direction_delta(partyDirection,active->groupDirection&3);
    int attacking=(active->aspect[0]&DM1_CREATURE_ASPECT_IS_ATTACKING)!=0;
    uint16_t info=(uint16_t)dm1_creature_graphic_info(active->creatureType);
    int pose=dm1_creature_pose_from_delta(delta,attacking,info);
    return dm1_creature_should_flip(delta,pose,attacking,info,active->aspect[0]) ||
        (depth==1 && pose==DM1_CREATURE_POSE_FRONT &&
         (info&DM1_GI_MASK_SPECIAL_D2_FRONT) && (info&DM1_GI_MASK_D2_FRONT_IS_FLIPPED));
}

/* For a checked single creature the source-selected facing is already
 * the world-space mesh facing. Reject stale bitmap and flip receipts. */
static inline int m11_dm1_pc34_single_facing(const struct CreatureAIState_Compat *active,
    const M11_Dm1CreatureHostPresentationReceipt *draw,int partyDirection)
{
    int facing=active->groupDirection&3;
    int attacking=(active->aspect[0]&DM1_CREATURE_ASPECT_IS_ATTACKING)!=0;
    if(draw->creatureOrdinal || draw->creatureType!=active->creatureType ||
       M11_GameView_GetCreatureSpriteForView(
          active->creatureType,draw->depthIndex,facing,partyDirection,attacking,NULL)!=(unsigned)draw->graphicsId ||
       m11_dm1_pc34_single_mirror(active,partyDirection,draw->depthIndex)!=draw->mirrored)
        return -1;
    return facing;
}

/* F0115 prefers a side or back image even during a cast. The
 * 3D profile already turns with the actor. Only the attack view
 * needs to reflect its local lateral axis for the flipped sparks. */
static inline int m11_dm1_pc34_vexirk_cast(int graphicsId)
{
    return graphicsId==630 || graphicsId==852 || graphicsId==853;
}

#endif
