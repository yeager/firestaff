#ifndef M11_DM1_SINGLE_POSE_H
#define M11_DM1_SINGLE_POSE_H

#include <math.h>

#include "m11_game_view.h"
#include "dm1_modern_scene.h"
#include "dm1_modern_creature_mesh.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_creature_render_pc34_compat.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"

/* Centre-lane C696 anchors are valid only directly ahead. */
static inline int m11_dm1_pc34_center_lane(const M11_GameViewState *s,
    int x,int y,int depth)
{
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    int dir=s->world.party.direction&3;
    return depth>=0 && depth<=2 &&
        x==s->world.party.mapX+(depth+1)*dx[dir] &&
        y==s->world.party.mapY+(depth+1)*dy[dir];
}

/* I34E G0219:1664–1665,1668,1687. F0115:5321–5344 has no side or rear
 * bitmap for these single-creature projections. */
static inline int m11_dm1_pc34_front_only(int type)
{
    return type==DM1_CREATURE_ROCKPILE || type==DM1_CREATURE_GHOST ||
           type==DM1_CREATURE_BLACK_FLAME || type==DM1_CREATURE_WATER_ELEMENTAL;
}

/* These species share the indexed ACTIVE selection in both Modern
 * presenters for a single centred owner on the party map. */
static inline int m11_dm1_pc34_center_pose(const M11_GameViewState *s,
    int type,int x,int y,int depth)
{
    return (type==DM1_CREATURE_PAIN_RAT || type==DM1_CREATURE_STONE_GOLEM ||
            type==DM1_CREATURE_SKELETON || type==DM1_CREATURE_ANIMATED_ARMOUR ||
            type==DM1_CREATURE_COUATL ||
            type==DM1_CREATURE_MATERIALIZER || type==DM1_CREATURE_LORD_CHAOS ||
            type==DM1_CREATURE_TROLIN || m11_dm1_pc34_front_only(type)) &&
        m11_dm1_pc34_center_lane(s,x,y,depth);
}

/* DUNGEON.C:686,691,699 and F0115:5529–5533. G605 never flips.
 * G606 and both poses for Ghosts, Black Flames and Water Elementals can.
 * G0219:1687 provides no side view of the pool. Keep its long
 * axis across the screen even on maps without an ACTIVE slot. */
static inline void m11_dm1_pc34_front_pose(Dm1ModernPrimitive *p,
    const M11_Dm1CreatureHostPresentationReceipt *draw,int camera)
{
    int g=draw->graphicsId;
    p->sourceCreatureFacing=(uint8_t)((camera+2)&3);
    p->creatureAttack=(float)(g==606 || g==804 || g==805 || g==608 || g==808 || g==809 ||
                              g==618 || g==828 || g==829 || g==652 || g==896 || g==897);
    p->sourceOituProfileMirror=(uint8_t)draw->mirrored;
}

/* Share D1C pose selection without changing the existing Mummy anchor. */
static inline int m11_dm1_pc34_close_mummy(const M11_GameViewState *s,
    int type,int x,int y,int depth)
{
    return type==DM1_CREATURE_MUMMY && !depth && m11_dm1_pc34_center_lane(s,x,y,depth);
}

/* F0115:5321-5331,5524-5533. G614 already faces the selected
 * side in 3D. Only the G616 attack can reflect the reaching arm. */
static inline void m11_dm1_pc34_mummy_pose(Dm1ModernPrimitive *p,
    const M11_Dm1CreatureHostPresentationReceipt *draw)
{
    p->creatureAttack=(float)(draw->graphicsId==616);
    p->sourceOituProfileMirror=(uint8_t)(draw->graphicsId==616 && draw->mirrored);
}

/* I34E DUNVIEW.C G0219:1670, F0115:5321–5344,5560–5606.
 * The selected side and rear images supersede a latched attack.
 * G623 includes nine rows of floor shadow. Keep the hovering coil
 * above them as Modern casts its own shadow. The open jaw projects
 * six rows above G626. Reserve the same fraction in both derivatives. */
static inline void m11_dm1_pc34_couatl_pose(Dm1ModernPrimitive *p,
    const M11_Dm1CreatureHostPresentationReceipt *draw)
{
    int g=draw->graphicsId;
    p->sourceOituProfileMirror=(uint8_t)draw->mirrored;
    p->creatureAttack=(float)(g==626 || g==844 || g==845);
    if(g==624 || g==840 || g==841)
        p->sourceCouatlForm=DM1_COUATL_PROFILE;
    else if(g==625 || g==842 || g==843)
        p->sourceCouatlForm=DM1_COUATL_REAR;
    else if(p->creatureAttack){
        float excess=p->height*(6.0f/90.0f);
        p->height-=excess;
        p->previousY=p->y-=0.5f*excess;
    }else if(g==623 || g==839 || g==838){
        float shadow=p->height*(9.0f/96.0f);
        p->height-=shadow;
        p->previousY=p->y+=0.5f*shadow;
    }
}

/* G0219:1643, F0115:5321–5331 and F0460:907–926. G636 holds
 * the club low in front of the face. G637 trails it beside the hip.
 * Only the selected attack bitmap can trigger the crossing blow. */
static inline void m11_dm1_pc34_trolin_pose(Dm1ModernPrimitive *p,
    const M11_Dm1CreatureHostPresentationReceipt *draw)
{
    int g=draw->graphicsId;
    p->creatureAttack=(float)(g==638 || g==868 || g==869);
    p->sourceOituProfileMirror=(uint8_t)draw->mirrored;
    if(g==636 || g==864 || g==865)p->sourceTrolinForm=DM1_TROLIN_PROFILE;
    if(g==637 || g==866 || g==867)p->sourceTrolinForm=DM1_TROLIN_REAR;
    /* At D1 the endpoints of G638's approaching club project
     * about four rows beyond the source rectangle. */
    if(g==638){
        p->height*=66.0f/74.0f;
        p->width*=74.0f/83.0f;
    }
}

/* G0219:1645, F0115:5321–5331,5524–5533. G646 crosses both
 * swords. G879 reflects the front even without the ACTIVE flip. */
static inline void m11_dm1_pc34_armour_pose(Dm1ModernPrimitive *p,
    const M11_Dm1CreatureHostPresentationReceipt *draw)
{
    int g=draw->graphicsId;
    p->creatureAttack=(float)(g==646 || g==884 || g==885);
    p->sourceOituProfileMirror=(uint8_t)draw->mirrored;
    if(g==644 || g==880 || g==881)p->sourceArmourForm=DM1_ARMOUR_PROFILE;
    if(g==645 || g==882 || g==883)p->sourceArmourForm=DM1_ARMOUR_REAR;
    /* The toe and the high tip of the swords are closer
     * than the cuirass. Fit those extremes at D1. */
    if(g==643 || g==646){
        float row=p->height/89.0f;
        p->height-=row*(g==643?4.0f:5.0f);
        p->previousY=p->y+=row*(g==643?2.0f:0.75f);
    }
}

/* G0219:1639, F0115:5321–5331. Both profiles carry the shield
 * ahead of the lead foot, including during a strike. */
static inline void m11_dm1_pc34_skeleton_pose(Dm1ModernPrimitive *p,
    const M11_Dm1CreatureHostPresentationReceipt *draw)
{
    int g=draw->graphicsId;
    p->creatureAttack=(float)(g==622 || g==836 || g==837);
    p->sourceOituProfileMirror=(uint8_t)draw->mirrored;
    if(g==620 || g==832 || g==833)p->sourceSkeletonForm=DM1_SKELETON_PROFILE;
    if(g==621 || g==834 || g==835)p->sourceSkeletonForm=DM1_SKELETON_REAR;
}

/* G0219:1631, F0115:5321-5331,5524-5533. The two profiles
 * and the special D2 front use the indexed reflection. Only
 * the three attack graphics extend the muzzle. */
static inline void m11_dm1_pc34_pain_rat_pose(Dm1ModernPrimitive *p,
    const M11_Dm1CreatureHostPresentationReceipt *draw)
{
    int g=draw->graphicsId;
    p->sourceOituProfileMirror=(uint8_t)draw->mirrored;
    p->creatureAttack=(float)(g==599 || g==790 || g==791);
}

/* G0219:1636, F0115:5321–5331. Both hands hold the club upright
 * in profile even if ACTIVE has a strike. G811 has a special D2 flip. */
static inline void m11_dm1_pc34_golem_pose(Dm1ModernPrimitive *p,
    const M11_Dm1CreatureHostPresentationReceipt *draw,float depth)
{
    int g=draw->graphicsId;
    p->creatureAttack=(float)(g==612 || g==816 || g==817);
    p->sourceOituProfileMirror=(uint8_t)draw->mirrored;
    if(g==610 || g==812 || g==813)p->sourceGolemForm=DM1_GOLEM_PROFILE;
    if(g==611 || g==814 || g==815)p->sourceGolemForm=DM1_GOLEM_REAR;
    /* The crown and toe both project ahead of the center. */
    if(g==609 || g==610 || g==612){
        float row=p->height/101.0f;
        p->height-=row*(g==612?9.0f:7.0f);
        if(g==610)p->previousY=p->y+=2.0f*row;
    }else if((g==811 || g==817) && depth>0.0f && draw->destinationW==42 && draw->destinationH==66){
        /* Bob's raised brow lies 5 of the 42 columns in front of
         * the centre at rest and 7 on attack. Project both crowns
         * to the first opaque row, including the G0223 shift. */
        float top=p->y+0.5f*p->height;
        float advance=(g==817?7.0f:5.0f)*(p->width/42.0f);
        float correction=top*(advance/depth);
        p->height-=correction;
        p->previousY=p->y-=0.5f*correction;
    }
}

/* ReDMCSB DUNGEON.C F0147:1303-1310 uses ACTIVE_GROUP directions
 * on the party map. DUNVIEW.C F0115:5222,5242-5244,5299,5321-5344
 * selects the individual direction and aspect. A centred single creature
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
       (things->groups[group].creatureType!=21 && things->groups[group].creatureType!=14 &&
        things->groups[group].creatureType!=13 && things->groups[group].creatureType!=24 &&
        things->groups[group].creatureType!=10 &&
        things->groups[group].creatureType!=DM1_CREATURE_RUSTER &&
        things->groups[group].creatureType!=DM1_CREATURE_STONE_GOLEM &&
        things->groups[group].creatureType!=DM1_CREATURE_SKELETON &&
        things->groups[group].creatureType!=DM1_CREATURE_ANIMATED_ARMOUR &&
        things->groups[group].creatureType!=DM1_CREATURE_MATERIALIZER &&
        things->groups[group].creatureType!=DM1_CREATURE_LORD_CHAOS &&
        things->groups[group].creatureType!=DM1_CREATURE_TROLIN &&
        !m11_dm1_pc34_front_only(things->groups[group].creatureType) &&
        things->groups[group].creatureType!=DM1_CREATURE_PAIN_RAT) ||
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
    int member,visible,side,cell,facing,mirror,attacking,x,y;
} M11_Dm1VexirkMember;

/* F0145/F0147 (DUNGEON.C:1264-1310). Both the source viewport
 * and the lateral scene require a unique live owner. Positive results
 * are one-based ACTIVE slots, zero is unrelated, negative is stale. */
static inline int m11_dm1_pc34_active_slot(const M11_GameViewState *s,
    unsigned short thing,int map,int x,int y,int type,int members)
{
    const struct DungeonThings_Compat *things=s->world.things;
    int index=THING_GET_INDEX(thing),owner=-1;
    if(THING_GET_TYPE(thing)!=THING_TYPE_GROUP || (members!=1 && members!=2) ||
       s->world.partyMapIndex!=map || s->world.party.mapIndex!=map ||
       !things || !things->groups || index>=things->groupCount ||
       things->groups[index].creatureType!=type || things->groups[index].count!=members-1)
        return 0;
    if(!things->groups[index].health[0] ||
       (members==2 && !things->groups[index].health[1]) ||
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
    if(active->creatureType!=type || active->groupMapIndex!=map ||
       active->groupMapX!=x || active->groupMapY!=y ||
       (unsigned)active->groupCells>255u ||
       (active->groupDirection!=packed && active->groupDirection!=(packed&3)))return -1;
    if(members==1)return active->groupCells==0xff && !active->aspect[0] ? owner+1 : -1;
    if((active->groupCells&3)==((active->groupCells>>2)&3) ||
       ((active->aspect[0]|active->aspect[1])&0x3f))return -1;
    return owner+1;
}

static inline int m11_dm1_pc34_vexirk_pair_slot(const M11_GameViewState *s,
    unsigned short thing,int map,int x,int y)
{
    if(thing!=0x1049 || map!=8)return 0;
    return m11_dm1_pc34_active_slot(s,thing,map,x,y,14,2);
}

/* Zero leaves unrelated poses on their previous path. Negative rejects
 * an inconsistent live owner. A valid but omitted slot has member -1. */
static inline int m11_dm1_pc34_vexirk_member(const M11_GameViewState *s,
    unsigned short thing,int map,int x,int y,int depth,int order,
    M11_Dm1VexirkMember *out)
{
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    /* DUNVIEW.C:7523,7691. D1L visits only back-right and front-right.
     * D1R visits back-left and front-left. D2R and D3R reverse each
     * row compared with D2L and D3L (DUNVIEW.C:6476,6618,7018,7211). */
    static const unsigned cellsByLane[2][3]={{0x0032,0x3421,0x0041},{0x3421,0x3421,0x4312}};
    static const short d2x[2][4]={{4,46,35,-20},{177,224,243,189}};
    int direction=s->world.party.direction&3;
    int side=(x-s->world.party.mapX)*dx[(direction+1)&3]+
             (y-s->world.party.mapY)*dy[(direction+1)&3];
    if(depth<0 || depth>2 || side < -1 || side > 1 ||
       (x-s->world.party.mapX)*dx[direction]+(y-s->world.party.mapY)*dy[direction]!=depth+1)
        return 0;
    int slot=m11_dm1_pc34_vexirk_pair_slot(s,thing,map,x,y);
    if(slot<=0)return slot;
    if(order<0 || order>1)return -1;
    const struct CreatureAIState_Compat *active=&s->world.creatureAI[slot-1];
    int packed=s->world.pc34ActiveGroupDirections[slot-1];
    int cells[2]={(active->groupCells-direction)&3,((active->groupCells>>2)-direction)&3};
    int member=-1;
    out->visible=0;
    out->side=side;
    for(unsigned scan=cellsByLane[depth!=0][side+1];scan;scan>>=4){
        int cell=(int)(scan&15u)-1;
        if(cells[0]!=cell && cells[1]!=cell)continue;
        int candidate=cells[1]==cell;
        if(side && depth==1){
            /* G849 is 21 pixels wide. All other C14 D2 poses use 42.
             * F0635 discards a rectangle completely outside the page. */
            int facing=(packed>>(candidate*2))&3;
            int width=((facing^direction)&1)?21:42;
            int left=d2x[side>0][cell]-(width+1)/2;
            if(left+width<=0 || left>=224)continue;
        }
        if(out->visible++==order)member=candidate;
    }
    out->member=member;
    if(member<0)return 1;
    int aspect=active->aspect[member];
    out->cell=cells[member];
    out->facing=(packed>>(member*2))&3;
    out->attacking=!!(aspect&DM1_CREATURE_ASPECT_IS_ATTACKING);
    out->mirror=m11_dm1_pc34_pose_mirror(14,out->facing,aspect,direction,depth);
    /* G0219:1641 selects set 0. PC34 C696 zones 3200, 3225 and
     * 3240 start the D3C, D2C and D1C rows. Both offsets are zero. */
    if(side && depth==2){
        /* F0115 (DUNVIEW.C:5616-5627), C696 zones 3205-3208 and
         * 3210-3213. D3R back-right is one pixel higher than back-left. */
        static const short d3[2][4][2]={
            {{35,68},{63,68},{58,72},{27,72}},
            {{157,68},{181,67},{200,72},{166,72}}
        };
        out->x=d3[side>0][out->cell][0];
        out->y=d3[side>0][out->cell][1];
        return 1;
    }
    if(side && depth==1){
        /* PC34 C696 zones 3230-3233 and 3235-3238. */
        out->x=d2x[side>0][out->cell];
        out->y=out->cell>=2?90:83;
        return 1;
    }
    if(side){
        /* PC34 C696 zones 3246/3247 (D1L), 3250/3253 (D1R). */
        out->x=side<0?(out->cell==1?18:1):(out->cell==0?207:223);
        out->y=out->cell>=2?119:(side<0?108:109);
        return 1;
    }
    return dm1_viewport_3d_c3200_creature_zone_point(0,depth,4,out->cell,&out->x,&out->y)?1:-1;
}

static inline int m11_dm1_pc34_vexirk_draw(const M11_GameViewState *s,
    const M11_Dm1CreatureHostPresentationReceipt *draw,int order,M11_Dm1VexirkMember *out)
{
    int status=m11_dm1_pc34_vexirk_member(s,draw->groupThing,draw->sourceMapIndex,
        draw->sourceMapX,draw->sourceMapY,draw->depthIndex,order,out);
    if(status<=0)return status;
    if(out->member<0 || draw->assetWidth<1 || draw->assetWidth>64 ||
       draw->assetHeight!=draw->destinationH)return -1;
    int left=out->x-(draw->assetWidth+1)/2,right=left+draw->assetWidth;
    if(left<0)left=0;
    if(right>224)right=224;
    if(draw->creatureOrdinal!=out->member || draw->creatureType!=14 ||
       draw->mirrored!=out->mirror || draw->destinationX!=left ||
       draw->destinationW!=right-left || draw->destinationY+draw->destinationH!=34+out->y ||
       dm1_creature_sprite_for_view(14,draw->depthIndex,out->facing,s->world.party.direction,
            out->attacking,NULL)!=(unsigned)draw->graphicsId)return -1;
    return 1;
}

/* A foreground wall can cover a whole lateral robe. Require at least
 * one final sample and permit only a later member to cover the rest. */
/* F0115 draws shots last. Mark the pixels they take over from a robe. */
static inline int m11_dm1_pc34_shot_pixels(const M11_GameViewState *view,uint8_t *shots)
{
    static uint8_t rgba[224*136*4];
    memset(shots,0,224*136);
    if(M11_GameView_GetDm1ProjectileDrawOverflow())return 0;
    for(unsigned n=0;n<M11_GameView_GetDm1ProjectileDrawCount();n++){
        M11_Dm1ProjectileHostPresentationReceipt shot={0};
        unsigned width,height;
        if(!M11_GameView_CopyDm1ProjectileDrawProjectedRgba((M11_GameViewState *)view,
               n,&shot,rgba,sizeof(rgba),&width,&height))return 0;
        for(unsigned y=0;y<height;y++)for(unsigned x=0;x<width;x++){
            int sx=shot.destinationX+(int)x,sy=shot.destinationY-33+(int)y;
            if(rgba[(y*width+x)*4+3] && sx>=0 && sx<224 && sy>=0 && sy<136)
                shots[sy*224+sx]=1;
        }
    }
    return 1;
}

static inline int m11_dm1_pc34_vexirk_visible(const M11_GameViewState *view,
    const M11_Dm1CreatureHostPresentationReceipt *draw,const uint8_t *rgba,
    const uint8_t *writers,unsigned ordinal,unsigned count)
{
    static uint8_t shots[224*136];
    int visible=0;
    if(!m11_dm1_pc34_shot_pixels(view,shots))return 0;
    for(int y=0;y<draw->destinationH;y++)for(int x=0;x<draw->destinationW;x++){
        if(!rgba[(y*draw->destinationW+x)*4+3])continue;
        int at=(draw->destinationY-33+y)*224+draw->destinationX+x;
        unsigned writer=writers[at];
        if(!writer && shots[at])continue;
        if(writer<=ordinal || writer>count)return 0;
        visible|=writer==ordinal+1;
    }
    return visible;
}

/* F0635 clips the original bitmap but leaves its centre fixed. Undo
 * the clipped rectangle's lateral bias when projecting the 3D robe. */
static inline void m11_dm1_pc34_vexirk_unclip(Dm1ModernPrimitive *p,
    const M11_Dm1CreatureHostPresentationReceipt *draw,int direction)
{
    static const int rightX[4]={1,0,-1,0},rightZ[4]={0,1,0,-1};
    int clipped=draw->assetWidth-draw->destinationW;
    if(!clipped)return;
    float extra=p->width*clipped/draw->destinationW;
    float shift=draw->destinationX?0.5f*extra:-0.5f*extra;
    p->width+=extra;
    p->x+=shift*rightX[direction&3];
    p->z+=shift*rightZ[direction&3];
    p->previousX=p->x;
    p->previousZ=p->z;
}

/* Validate the bitmap and flip against the live creature before
 * selecting the world-space mesh facing. */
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
    /* Turning a front-only mesh perpendicular to the camera
     * would reflect depth instead of the horizontal screen axis. */
    if(m11_dm1_pc34_front_only(active->creatureType))return (partyDirection+2)&3;
    return facing;
}

/* C696 zones 3204 and 3269 put the D3 Armour and Golem crowns
 * 34 and 38 source rows above the horizon. Both project above the
 * ceiling at the square centre. Invert the source rect perspective,
 * leaving 0.001 room units for depth precision. The projected centre
 * must stay in the original square. A zero depth rejects the mesh. */
static inline float m11_dm1_pc34_ceiling_depth(const M11_GameViewState *view,
    const M11_Dm1CreatureHostPresentationReceipt *draw,const Dm1ModernCamera *camera,
    float depth)
{
    int golem=draw->creatureType==DM1_CREATURE_STONE_GOLEM;
    int d3=draw->depthIndex==2;
    /* I34E DUNVIEW.C G0219:1698, F0115:5616-5627. C696 set 1
     * puts the G914 crown 36 rows above the horizon at D3. */
    int chaos=draw->creatureType==DM1_CREATURE_LORD_CHAOS;
    int trolin=draw->creatureType==DM1_CREATURE_TROLIN;
    int ghost=draw->creatureType==DM1_CREATURE_GHOST;
    /* Before a party map transition Ghost and Chaos still use the stored
     * GROUP projection. Only ACTIVE owns a corrected centre rectangle. */
    if((ghost || chaos) && draw->sourceMapIndex!=view->world.partyMapIndex)return depth;
    if(!(golem && (d3 || draw->depthIndex==1)) &&
       !((draw->creatureType==DM1_CREATURE_ANIMATED_ARMOUR || trolin || ghost || chaos) && d3))return depth;
    if(!m11_dm1_pc34_center_lane(view,draw->sourceMapX,draw->sourceMapY,
                                 draw->depthIndex))return depth;
    const struct CreatureAIState_Compat *actor=m11_dm1_pc34_single_active(view,
        draw->groupThing,draw->sourceMapIndex,draw->sourceMapX,draw->sourceMapY);
    int height=golem?(d3?44:66):39;
    if(chaos)height=draw->graphicsId==916?41:42;
    if(ghost)height=draw->graphicsId==808?40:36;
    if(trolin)height=draw->graphicsId==864 || draw->graphicsId==868?32:36;
    if(!actor || m11_dm1_pc34_single_facing(actor,draw,view->world.party.direction)<0 ||
       depth!=draw->depthIndex+1 || draw->destinationW!=(d3?28:42) ||
       draw->destinationH!=height)return 0.0f;
    float rise=101.0f-draw->destinationY;
    if(rise<=0.0f)return depth;
    float focal=112.0f/tanf(camera->fieldOfViewRadians*0.5f);
    float fitted=fminf(depth,0.499f*focal/rise);
    return fitted>=depth-0.5f?fitted:0.0f;
}

/* ReDMCSB DUNVIEW.C G0219:1650, F0115:5314-5344 and STARTUP2.C
 * F0460:907-926. Only G664 and its derivatives lift the casting hand.
 * A latched attack must not change the side or rear silhouette. */
static inline void m11_dm1_pc34_chaos_pose(const M11_GameViewState *view,Dm1ModernPrimitive *p,
    const M11_Dm1CreatureHostPresentationReceipt *draw, float depth)
{
    /* The hem extends about 80% of the fitted radius towards the
     * camera. Keep its projection on the bottom row. In profile the
     * near edge of the mantle also passes in front of the crown. */
    int side=draw->graphicsId==662 || draw->graphicsId==917 || draw->graphicsId==916;
    int rear=draw->graphicsId==663 || draw->graphicsId==919 || draw->graphicsId==918;
    float scale=0.5f*p->width/depth;
    float top=(p->y+0.5f*p->height)*(1.0f-(side?0.86f:rear?0.28f:0.0f)*scale);
    float bottom=(p->y-0.5f*p->height)*(1.0f-0.80f*scale);
    /* The ragged edges are behind the projection plane from the
     * front and in front of it from the back. */
    p->width*=1.0f+(rear?-0.33f:0.36f)*scale;
    /* At 4x the centred G917 and G916 mantles spanned only 146
     * and 96 samples against the derived silhouettes' 168 and 112.
     * Keep the D1 perspective and the side lanes unchanged. */
    if((draw->graphicsId==917 || draw->graphicsId==916) &&
       m11_dm1_pc34_center_lane(view,draw->sourceMapX,draw->sourceMapY,draw->depthIndex))p->width*=1.15f;
    p->height=top-bottom;
    p->previousY=p->y=0.5f*(top+bottom);
    p->sourceOituProfileMirror=(uint8_t)draw->mirrored;
    p->creatureAttack=(float)(draw->graphicsId==664 || draw->graphicsId==921 ||
                               draw->graphicsId==920);
}

/* ReDMCSB DUNVIEW.C G0219:1651, F0115:5314-5344 and
 * STARTUP2.C F0460:907-926. Only the selected G668 or its two
 * derivatives open the jaw. Side and back take precedence. */
static inline void m11_dm1_pc34_dragon_pose(Dm1ModernPrimitive *p,
    const M11_Dm1CreatureHostPresentationReceipt *draw, float depth)
{
    /* Project the nearest talons onto the last rows of G665–G668.
     * Their forward reach is about 70% of the fitted mesh radius.
     * In the rear view the hind feet reach only half that far. */
    int rear=draw->graphicsId==667 || draw->graphicsId==927 || draw->graphicsId==926;
    int side=draw->graphicsId==666 || draw->graphicsId==925 || draw->graphicsId==924;
    float scale=0.5f*p->width/depth;
    /* In G666 the high arc of the tail passes closer to the camera.
     * Reserve its lateral overhang as well as the splay of the claws. */
    float top=(p->y+0.5f*p->height)*(1.0f-(rear?0.35f:side?0.23f:0.04f)*scale);
    float bottom=(p->y-0.5f*p->height)*(1.0f-(rear?0.39f:side?0.80f:0.71f)*scale);
    p->width*=1.0f-(rear?0.0f:side?0.12f:0.10f)*scale;
    p->height=top-bottom;
    p->previousY=p->y=0.5f*(top+bottom);
    p->sourceOituProfileMirror=(uint8_t)draw->mirrored;
    p->creatureAttack=(float)(draw->graphicsId==668 || draw->graphicsId==929 ||
                               draw->graphicsId==928);
}

/* F0115 prefers a side or back image even during a cast. The
 * 3D profile already turns with the actor. Only the attack view
 * needs to reflect its local lateral axis for the flipped sparks. */
static inline int m11_dm1_pc34_vexirk_cast(int graphicsId)
{
    return graphicsId==630 || graphicsId==852 || graphicsId==853;
}

#endif
