#ifndef M11_DM1_SINGLE_POSE_H
#define M11_DM1_SINGLE_POSE_H

#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_creature_render_pc34_compat.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"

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
static inline int m11_dm1_pc34_pose_mirror(
    int type,int facing,int aspect,int partyDirection,int depth)
{
    int delta=dm1_creature_direction_delta(partyDirection,facing);
    int attacking=(aspect&DM1_CREATURE_ASPECT_IS_ATTACKING)!=0;
    uint16_t info=(uint16_t)dm1_creature_graphic_info(type);
    int pose=dm1_creature_pose_from_delta(delta,attacking,info);
    return dm1_creature_should_flip(delta,pose,attacking,info,aspect) ||
        (depth==1 && pose==DM1_CREATURE_POSE_FRONT &&
         (info&DM1_GI_MASK_SPECIAL_D2_FRONT) && (info&DM1_GI_MASK_D2_FRONT_IS_FLIPPED));
}

static inline int m11_dm1_pc34_single_mirror(
    const struct CreatureAIState_Compat *active,int partyDirection,int depth)
{
    return m11_dm1_pc34_pose_mirror(active->creatureType,active->groupDirection&3,
                                    active->aspect[0],partyDirection,depth);
}

/* The PC34 C14 pair on map 8 occupies two quarter cells. F0115 scans
 * the centre lane in order 0x3421 (DUNVIEW.C:6813,7356,7925), low nibble
 * first. F0176 finds the actual member in each absolute cell, before
 * F0115 selects that member's direction and aspect at :5231-5242,5299.
 * The packed direction byte survives turns that narrow groupDirection
 * to its low two bits. No change to the AI or group data is required. */
typedef struct M11_Dm1VexirkMember {
    int member,cell,facing,mirror,attacking,x,y;
} M11_Dm1VexirkMember;

/* Zero leaves other groups, off-map fixtures and clipped side lanes on
 * their previous path. Negative rejects an inconsistent live owner. */
static inline int m11_dm1_pc34_vexirk_member(const M11_GameViewState *s,
    unsigned short thing,int map,int x,int y,int depth,int order,
    M11_Dm1VexirkMember *out)
{
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    static const int rank[4]={0,1,3,2};
    const struct DungeonThings_Compat *things=s->world.things;
    int direction=s->world.party.direction&3;
    int index=THING_GET_INDEX(thing),owner=-1;
    if(thing!=0x1049 || map!=8 || s->world.partyMapIndex!=map ||
       s->world.party.mapIndex!=map || depth<0 || depth>2 ||
       x!=s->world.party.mapX+(depth+1)*dx[direction] ||
       y!=s->world.party.mapY+(depth+1)*dy[direction] ||
       !things || !things->groups || index>=things->groupCount ||
       things->groups[index].creatureType!=14 || things->groups[index].count!=1)
        return 0;
    if(order<0 || order>1 || !things->groups[index].health[0] ||
       !things->groups[index].health[1] ||
       s->world.creatureAICount>GAMEWORLD_CREATURE_AI_CAPACITY)return -1;
    for(int i=0;i<s->world.creatureAICount;i++){
        if(s->world.creatureAI[i].reserved0!=index)continue;
        if(owner>=0)return -1;
        owner=i;
    }
    if(owner<0 || owner>=s->world.pc34ActiveGroupSourceCount ||
       s->world.pc34ActiveGroupSourceSlotValid[owner]!=1)return -1;
    const struct CreatureAIState_Compat *active=&s->world.creatureAI[owner];
    int packed=s->world.pc34ActiveGroupDirections[owner];
    if(active->creatureType!=14 || active->groupMapIndex!=map ||
       active->groupMapX!=x || active->groupMapY!=y ||
       (unsigned)active->groupCells>255u ||
       (active->groupDirection!=packed && active->groupDirection!=(packed&3)))return -1;
    int cells[2]={(active->groupCells-direction)&3,((active->groupCells>>2)-direction)&3};
    if(cells[0]==cells[1] || ((active->aspect[0]|active->aspect[1])&0x3f))return -1;
    int member=order^(rank[cells[1]]<rank[cells[0]]);
    int aspect=active->aspect[member];
    out->member=member;
    out->cell=cells[member];
    out->facing=(packed>>(member*2))&3;
    out->attacking=!!(aspect&DM1_CREATURE_ASPECT_IS_ATTACKING);
    out->mirror=m11_dm1_pc34_pose_mirror(14,out->facing,aspect,direction,depth);
    /* G0219:1641 selects set 0. PC34 C696 zones 3200, 3225 and
     * 3240 start the D3C, D2C and D1C rows. Both offsets are zero. */
    return dm1_viewport_3d_c3200_creature_zone_point(0,depth,4,out->cell,&out->x,&out->y)?1:-1;
}

static inline int m11_dm1_pc34_vexirk_draw(const M11_GameViewState *s,
    const M11_Dm1CreatureHostPresentationReceipt *draw,int order,M11_Dm1VexirkMember *out)
{
    int status=m11_dm1_pc34_vexirk_member(s,draw->groupThing,draw->sourceMapIndex,
        draw->sourceMapX,draw->sourceMapY,draw->depthIndex,order,out);
    if(status<=0)return status;
    if(draw->creatureOrdinal!=out->member || draw->creatureType!=14 ||
       draw->mirrored!=out->mirror || draw->destinationX+draw->destinationW/2!=out->x ||
       draw->destinationY+draw->destinationH!=33+out->y ||
       dm1_creature_sprite_for_view(14,draw->depthIndex,out->facing,s->world.party.direction,
            out->attacking,NULL)!=(unsigned)draw->graphicsId)return -1;
    return 1;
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
