#include "dm1_v1_group_los_direction_admission_pc34_compat.h"

#include <string.h>
#include "memory_tick_orchestrator_pc34_compat.h"

static uint32_t dm1_v1_group_los_fnv1a_pc34(const unsigned char *bytes,
                                             size_t byteCount)
{
    uint32_t hash = 2166136261u;
    size_t index;
    if (!bytes || byteCount == 0u) return 0u;
    for (index = 0u; index < byteCount; ++index) {
        hash ^= bytes[index];
        hash *= 16777619u;
    }
    return hash;
}

int dm1_v1_group_los_direction_admit_f0227_f0228_pc34(
    const DM1_GroupLosDirectionAdmissionInputPc34 *input,
    DM1_GroupLosDirectionAdmissionReceiptPc34 *outReceipt)
{
    DM1_GroupLosDirectionAdmissionReceiptPc34 receipt;
    const unsigned char *raw;
    const struct DungeonGroup_Compat *group;
    struct RngState_Compat previewRng;
    int primary = -1;
    int secondary = -1;

    if (!outReceipt) return 0;
    memset(&receipt, 0, sizeof(receipt));
    receipt.primaryDirection = -1;
    receipt.secondaryDirection = -1;
    receipt.sourceAnchor =
        "ReDMCSB GROUP.C F0227:13772-13808/F0228:13810-13859; "
        "DEFS.H C04/C29-C41 ACTIVE_GROUP";
    *outReceipt = receipt;
    if (!input || !input->things || !input->things->loaded ||
        !input->activeGroup || !input->event || !input->rng ||
        input->groupIndex < 0 || input->groupIndex >= input->things->groupCount ||
        input->things->thingCounts[THING_TYPE_GROUP] != input->things->groupCount ||
        !input->things->groups || !input->things->rawThingData[THING_TYPE_GROUP] ||
        input->event->kind != TIMELINE_EVENT_CREATURE_REACTION ||
        input->event->aux0 != input->groupIndex ||
        input->event->mapIndex != input->partyMapIndex ||
        input->activeGroup->reserved0 != input->groupIndex ||
        input->activeGroup->groupMapIndex != input->event->mapIndex ||
        input->activeGroup->groupMapX != input->event->mapX ||
        input->activeGroup->groupMapY != input->event->mapY ||
        input->activeGroup->groupCells < 0 || input->activeGroup->groupCells > 0xff ||
        (input->activeGroup->groupDirection & 3) != (input->activeDirections & 3)) {
        return 1;
    }
    group = &input->things->groups[input->groupIndex];
    raw = input->things->rawThingData[THING_TYPE_GROUP] +
        (size_t)input->groupIndex * 16u;
    if ((unsigned short)(raw[0] | ((unsigned short)raw[1] << 8)) != group->next ||
        (unsigned short)(raw[2] | ((unsigned short)raw[3] << 8)) != group->slot ||
        raw[4] != group->creatureType || raw[5] != group->cells ||
        (raw[15] & 3u) != (group->direction & 3u) ||
        (group->direction & 3u) != (input->activeDirections & 3u)) {
        return 1;
    }
    previewRng = *input->rng;
    if (!F0228_DM1_GROUP_GetDirectionsWhereDestinationIsVisibleFromSource_Compat(
            input->event->mapX, input->event->mapY,
            input->partyMapX, input->partyMapY, &previewRng,
            &primary, &secondary) || primary < 0 || primary > 3 ||
        secondary < 0 || secondary > 3) {
        return 1;
    }
    receipt.rawC04FNV1a = dm1_v1_group_los_fnv1a_pc34(raw, 16u);
    receipt.c29C41FNV1a = dm1_v1_group_los_fnv1a_pc34(
        (const unsigned char *)input->event, sizeof(*input->event));
    receipt.rngBeforeFNV1a = dm1_v1_group_los_fnv1a_pc34(
        (const unsigned char *)input->rng, sizeof(*input->rng));
    receipt.rngAfterFNV1a = dm1_v1_group_los_fnv1a_pc34(
        (const unsigned char *)&previewRng, sizeof(previewRng));
    if (!receipt.rawC04FNV1a || !receipt.c29C41FNV1a ||
        !receipt.rngBeforeFNV1a || !receipt.rngAfterFNV1a) {
        return 1;
    }
    receipt.valid = 1;
    receipt.primaryDirection = primary;
    receipt.secondaryDirection = secondary;
    *outReceipt = receipt;
    return 1;
}


static unsigned dm1_native_group_u16(const unsigned char* p)
{ return p[0] | ((unsigned)p[1] << 8); }

/* GROUP.C F0209:1901-1910 legitimately ignores off-map reactions or an
 * empty group square. DUNGEON.C F0175 reads the current valid SFT chain;
 * no global floor census or arbitrary 64-link cap is imposed here. */
static int dm1_native_group_on_square(const struct GameWorld_Compat* w,
    const struct TimelineEvent_Compat* e, unsigned short* outThing)
{
    const struct DungeonDatState_Compat* d=w->dungeon;
    const struct DungeonThings_Compat* t=w->things;
    unsigned char seen[2048]={0};
    unsigned short cursor;
    int groups=0,index,steps=0;
    *outThing=THING_NONE;
    if(!d||!t||!d->loaded||!d->tilesLoaded||!t->loaded||!d->maps||!d->tiles||
       d->header.mapCount<1||d->header.mapCount>256||e->mapIndex<0||
       e->mapIndex>=d->header.mapCount||e->mapX<0||e->mapY<0||
       d->maps[e->mapIndex].width<1||d->maps[e->mapIndex].width>32||
       d->maps[e->mapIndex].height<1||d->maps[e->mapIndex].height>32||
       e->mapX>=d->maps[e->mapIndex].width||e->mapY>=d->maps[e->mapIndex].height||
       !d->tiles[e->mapIndex].squareData||
       d->tiles[e->mapIndex].squareCount<d->maps[e->mapIndex].width*d->maps[e->mapIndex].height||
       t->squareFirstThingCount<0||
       d->header.squareFirstThingCount!=t->squareFirstThingCount)return 0;
    if(!(d->tiles[e->mapIndex].squareData[e->mapX*d->maps[e->mapIndex].height+e->mapY]&
         DUNGEON_SQUARE_MASK_THING_LIST))return 1;
    if(!d->columnsCumulativeSquareFirstThingCount||d->dungeonColumnCount<1||
       !t->squareFirstThings)return 0;
    index=F0510_DUNGEON_GetSquareFirstThingIndex_Compat(d,e->mapIndex,e->mapX,e->mapY);
    if(index<0||index>=t->squareFirstThingCount)return 0;
    cursor=t->squareFirstThings[index];
    while(cursor!=THING_ENDOFLIST){
        int type=THING_GET_TYPE(cursor),slot=THING_GET_INDEX(cursor);
        unsigned identity=cursor&0x3fffu;
        if(cursor==THING_NONE||++steps>(1<<14)||type<0||type>=16||
           slot<0||slot>=t->thingCounts[type]||t->thingCounts[type]>1024||
           !t->rawThingData[type]||(seen[identity>>3]&(1u<<(identity&7))))return 0;
        seen[identity>>3]|=(unsigned char)(1u<<(identity&7));
        if(type==THING_TYPE_GROUP){*outThing=cursor;if(++groups>1)return 0;}
        cursor=F0512_DUNGEON_GetThingNext_Compat(t,cursor);
    }
    return 1;
}

enum DM1NativeGroupLosAdmissionPc34
 dm1_v1_group_los_direction_admit_native_f0227_f0228_pc34(
    const struct GameWorld_Compat* w,const struct DM1_Event_V1* source,
    const struct TimelineEvent_Compat* e,
    DM1_GroupLosDirectionAdmissionReceiptPc34* out)
{
    const struct DungeonThings_Compat* t;
    const struct DungeonGroup_Compat* group;
    const struct CreatureAIState_Compat* ai;
    const unsigned char* raw;
    struct RngState_Compat preview;
    struct DM1CreatureInfo_Compat info;
    unsigned short thing;
    unsigned bits;
    int active=-1,index,slot,primary,secondary;
    if(!out)return DM1_NATIVE_GROUP_LOS_INVALID;
    memset(out,0,sizeof(*out));out->primaryDirection=out->secondaryDirection=-1;
    out->sourceAnchor="ReDMCSB GROUP.C F0209:1901-2001; DEFS.H GROUP/ACTIVE_GROUP MEDIA016";
    if(!w||!source||!e||!F0729_TIMELINE_IsNativePC34_Compat(&w->timeline)||
       e->kind!=TIMELINE_EVENT_CREATURE_REACTION||source->type<29||source->type>31||
       source->type!=e->aux2||DM1_MAP_TIME_TIME(source->map_time)!=e->fireAtTick||
       DM1_MAP_TIME_MAP(source->map_time)!=e->mapIndex||source->b_mapX!=e->mapX||
       source->b_mapY!=e->mapY||e->aux3!=(source->c_cell|((unsigned)source->c_effect<<8))||
       !(e->aux4&0x100)||!(e->aux4&TIMELINE_AUX4_SOURCE_PRIORITY_VALID)||
       (e->aux4&255)!=source->priority)
        return DM1_NATIVE_GROUP_LOS_INVALID;
    /* F0261 has selected an existing current map before source F0209.
     * Invalid host map metadata is not the off-party source no-op. */
    if(!w->dungeon||!w->dungeon->loaded||!w->dungeon->maps||
       w->dungeon->header.mapCount<1||w->dungeon->header.mapCount>256||
       e->mapIndex<0||e->mapIndex>=w->dungeon->header.mapCount||
       w->dungeon->maps[e->mapIndex].width<1||w->dungeon->maps[e->mapIndex].width>32||
       w->dungeon->maps[e->mapIndex].height<1||w->dungeon->maps[e->mapIndex].height>32||
       w->partyMapIndex<0||w->partyMapIndex>=w->dungeon->header.mapCount||
       w->party.mapIndex!=w->partyMapIndex)
        return DM1_NATIVE_GROUP_LOS_INVALID;
    /* Original F0209's off-party C29..31 return precedes group lookup. */
    if(e->mapIndex!=w->partyMapIndex)return DM1_NATIVE_GROUP_LOS_LEGIT_SOURCE_IGNORE;
    if(w->party.mapX<0||w->party.mapY<0||
       w->party.mapX>=w->dungeon->maps[w->partyMapIndex].width||
       w->party.mapY>=w->dungeon->maps[w->partyMapIndex].height)
        return DM1_NATIVE_GROUP_LOS_INVALID;
    if(!dm1_native_group_on_square(w,e,&thing))return DM1_NATIVE_GROUP_LOS_INVALID;
    if(thing==THING_NONE)return DM1_NATIVE_GROUP_LOS_LEGIT_SOURCE_IGNORE;
    t=w->things;index=THING_GET_INDEX(thing);
    if(!t->groups||!t->rawThingData[4]||t->groupCount<1||
       t->groupCount!=t->thingCounts[4]||index>=t->groupCount||e->aux0!=index)
        return DM1_NATIVE_GROUP_LOS_INVALID;
    group=&t->groups[index];raw=t->rawThingData[4]+16*index;
    bits=dm1_native_group_u16(raw+14);
    if(group->next==THING_NONE||dm1_native_group_u16(raw)!=group->next||
       dm1_native_group_u16(raw+2)!=group->slot||raw[4]!=group->creatureType||
       e->aux1!=group->creatureType)return DM1_NATIVE_GROUP_LOS_INVALID;
    /* GROUP.C F0209:1919 took the priority from the group that stood here when
     * the event was made. Another group may have stepped in since then, and
     * F0209 never reads the priority back, so it says nothing about this one. */
    if(!F0890d_ORCH_GetCreatureInfoForWorld_Compat(w,group->creatureType,&info)||
       info.movementTicks<0||info.movementTicks>255)return DM1_NATIVE_GROUP_LOS_INVALID;
    /* GROUP.C F0209:1946-1953 returns for a won archenemy BEFORE any
     * ACTIVE_GROUP dereference, flux reset, F0228 or RNG. This is a source
     * ignore, not missing native ownership to invent or silently repair. */
    if((info.attributes&DM1_ATTR_ARCHENEMY)&&w->gameWon)
        return DM1_NATIVE_GROUP_LOS_LEGIT_SOURCE_IGNORE;
    if(w->creatureAICount<0||w->creatureAICount>GAMEWORLD_CREATURE_AI_CAPACITY||
       w->pc34ActiveGroupSourceCount<0||
       w->pc34ActiveGroupSourceCount>GAMEWORLD_CREATURE_AI_CAPACITY||
       (bits&15)!=group->behavior||((bits>>5)&3)!=group->count||
       ((bits>>8)&3)!=group->direction||((bits>>10)&1)!=group->doNotDiscard)
        return DM1_NATIVE_GROUP_LOS_INVALID;
    for(int c=0;c<4;c++)if(dm1_native_group_u16(raw+6+2*c)!=group->health[c])
        return DM1_NATIVE_GROUP_LOS_INVALID;
    for(int a=0;a<w->creatureAICount;a++)if(w->creatureAI[a].reserved0==index){
        if(active>=0)return DM1_NATIVE_GROUP_LOS_INVALID;
        active=a;
    }
    if(active<0||active>=w->pc34ActiveGroupSourceCount||
       w->pc34ActiveGroupSourceSlotValid[active]!=1)return DM1_NATIVE_GROUP_LOS_INVALID;
    slot=w->pc34ActiveGroupSourceSlot[active];ai=&w->creatureAI[active];
    if(slot<0||slot>=DM1_PC34_ACTIVE_GROUP_CAPACITY||raw[5]!=slot||
       ai->creatureType!=group->creatureType||ai->groupMapIndex!=e->mapIndex||ai->groupMapX!=e->mapX||ai->groupMapY!=e->mapY||
       ai->groupCells!=group->cells||ai->groupCells<0||ai->groupCells>255||
       ai->groupDirection!=(w->pc34ActiveGroupDirections[active]&3)||
       !w->pc34ActiveGroupHistory[active].valid||
       w->pc34ActiveGroupHistory[active].groupThingIndex!=index)
        return DM1_NATIVE_GROUP_LOS_INVALID;
    for(int a=0;a<w->creatureAICount;a++)if(a!=active&&
       w->pc34ActiveGroupSourceSlotValid[a]&&w->pc34ActiveGroupSourceSlot[a]==slot)
        return DM1_NATIVE_GROUP_LOS_INVALID;
    {
        int behavior;
        switch(ai->stateKind) {
        case AI_STATE_IDLE: case AI_STATE_WANDER: behavior=0;break;
        case AI_STATE_FLEE: behavior=5;break;
        case AI_STATE_ATTACK: behavior=6;break;
        case AI_STATE_APPROACH: behavior=7;break;
        default:return DM1_NATIVE_GROUP_LOS_INVALID;
        }
        if(behavior!=group->behavior)return DM1_NATIVE_GROUP_LOS_INVALID;
    }
    /* Stored GROUP.Direction bits8..9 are NOT ACTIVE_GROUP.Directions.
     * Preview only; F0209 remains the sole mutable F0228/RNG owner. */
    preview=w->masterRng;
    if(!F0228_DM1_GROUP_GetDirectionsWhereDestinationIsVisibleFromSource_Compat(
       e->mapX,e->mapY,w->party.mapX,w->party.mapY,&preview,&primary,&secondary)||
       primary<0||primary>3||secondary<0||secondary>3)return DM1_NATIVE_GROUP_LOS_INVALID;
    out->rawC04FNV1a=dm1_v1_group_los_fnv1a_pc34(raw,16);
    out->c29C41FNV1a=dm1_v1_group_los_fnv1a_pc34((const unsigned char*)e,sizeof(*e));
    out->rngBeforeFNV1a=dm1_v1_group_los_fnv1a_pc34((const unsigned char*)&w->masterRng,sizeof(w->masterRng));
    out->rngAfterFNV1a=dm1_v1_group_los_fnv1a_pc34((const unsigned char*)&preview,sizeof(preview));
    out->primaryDirection=primary;out->secondaryDirection=secondary;out->valid=1;
    return DM1_NATIVE_GROUP_LOS_VALID;
}
