#include "dm1_pc34_c12_native_timeline.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include <string.h>

static int source_owner_equal(const struct DM1_Event_V1 *a,const struct DM1_Event_V1 *b)
{
    /* F0254 never owns B/C. Do not turn a producer's old opaque snapshot
     * into authority over bytes the source consumer does not interpret. */
    return a->map_time==b->map_time&&a->type==b->type&&a->priority==b->priority;
}
static int binding(const struct DM1_Event_V1 *source,const struct TimelineEvent_Compat *event)
{
    /* F0254 consumes no B/C bytes. Their opaque source bytes stay in the
     * physical EVENT; the canonical host C12 projection has no coordinates. */
    return source->type==DM1_EVENT_HIDE_DAMAGE_RECEIVED&&
        source->priority<CHAMPION_MAX_PARTY&&event->kind==TIMELINE_EVENT_STATUS_TIMEOUT&&
        event->aux0==DM1_EVENT_HIDE_DAMAGE_RECEIVED&&event->aux2==DM1_EVENT_HIDE_DAMAGE_RECEIVED&&
        event->aux1==0&&event->aux3==0&&event->aux4==source->priority&&
        event->mapIndex==(int)DM1_MAP_TIME_MAP(source->map_time)&&
        event->fireAtTick==DM1_MAP_TIME_TIME(source->map_time)&&
        event->mapX==0&&event->mapY==0&&event->cell==0;
}
int DM1_PC34_C12_HasState(const struct GameWorld_Compat *world)
{
    struct DM1ChampionDamageEventOwnerPc34_Compat zero;
    if(!world)return 0;
    memset(&zero,0,sizeof(zero));
    for(int hero=0;hero<CHAMPION_MAX_PARTY;hero++)
        if(memcmp(&world->pc34ChampionDamageEvents[hero],&zero,sizeof(zero)))return 1;
    return 0;
}
void DM1_PC34_C12_Clear(struct GameWorld_Compat *world)
{
    if(world)memset(world->pc34ChampionDamageEvents,0,sizeof(world->pc34ChampionDamageEvents));
}
/* CHAMPION.HideDamageReceivedEventIndex of a resumed game: every C12 in the
 * loaded pool belongs to the champion in its Priority. */
void DM1_PC34_C12_Bind(struct GameWorld_Compat *world)
{
    if(!world||!F0729_TIMELINE_IsNativePC34_Compat(&world->timeline))return;
    DM1_PC34_C12_Clear(world);
    for(int physical=0;physical<world->timeline.capacity;physical++) {
        const struct DM1_Event_V1 *source=&world->timeline.nativePool.events[physical];
        struct DM1ChampionDamageEventOwnerPc34_Compat *owner;
        if(source->type!=DM1_EVENT_HIDE_DAMAGE_RECEIVED||
           source->priority>=CHAMPION_MAX_PARTY)continue;
        owner=&world->pc34ChampionDamageEvents[source->priority];
        owner->active=1;
        owner->physicalSlot=physical;
        owner->sourceEvent=*source;
        owner->eventPayload=world->timeline.events[physical];
    }
}
int DM1_PC34_C12_Validate(const struct GameWorld_Compat *world)
{
    int seen[CHAMPION_MAX_PARTY]={0};
    struct DM1ChampionDamageEventOwnerPc34_Compat zero;
    if(!world)return 0;
    if(!F0729_TIMELINE_IsNativePC34_Compat(&world->timeline))
        return !DM1_PC34_C12_HasState(world);
    if(!F0729a_TIMELINE_ValidateNativePC34_Compat(&world->timeline)||
       world->party.championCount<0||world->party.championCount>CHAMPION_MAX_PARTY)return 0;
    memset(&zero,0,sizeof(zero));
    for(int physical=0;physical<world->timeline.capacity;physical++) {
        /* The complete native pool was validated above; inspect each
         * occupied physical slot once, rather than revalidating its heap
         * and free chain for every vacant/occupied EVENT. */
        if(world->timeline.nativePool.events[physical].type==DM1_EVENT_NONE)continue;
        struct DM1_Event_V1 source=world->timeline.nativePool.events[physical];
        struct TimelineEvent_Compat event=world->timeline.events[physical];
        int relevant=source.type==DM1_EVENT_HIDE_DAMAGE_RECEIVED||
            (event.kind==TIMELINE_EVENT_STATUS_TIMEOUT&&event.aux0==DM1_EVENT_HIDE_DAMAGE_RECEIVED);
        if(!relevant)continue;
        if(!binding(&source,&event))return 0;
        int hero=source.priority;
        const struct DM1ChampionDamageEventOwnerPc34_Compat *owner=&world->pc34ChampionDamageEvents[hero];
        if(hero>=world->party.championCount||!world->party.champions[hero].present||
           ++seen[hero]!=1||owner->active!=1||owner->physicalSlot!=physical||
           !source_owner_equal(&owner->sourceEvent,&source)||
           memcmp(&owner->eventPayload,&event,sizeof(event)))return 0;
    }
    for(int hero=0;hero<CHAMPION_MAX_PARTY;hero++) {
        const struct DM1ChampionDamageEventOwnerPc34_Compat *owner=&world->pc34ChampionDamageEvents[hero];
        if(owner->active){if(owner->active!=1||seen[hero]!=1)return 0;}
        else if(memcmp(owner,&zero,sizeof(zero)))return 0;
    }
    return 1;
}
/* CHAMPION.C F0320:1780-1793 (I34E): create at T+5, or update the
 * champion's SAME physical EVENT then F0236(F0235(index)). Fresh undefined
 * B/C use this port's explicit zero policy. Updates preserve them verbatim. */
int DM1_PC34_C12_Schedule(struct GameWorld_Compat *world,int hero)
{
    struct TimelineQueue_Compat staged;
    struct DM1ChampionDamageEventOwnerPc34_Compat next;
    if(!world||!F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)||
       world->pc34NativeTimelineFault||world->pc34NativeDispatchActive||
       world->timeline.nowTick!=world->gameTick||
       world->gameTick>UINT32_C(0x00ffffff)-5||world->party.mapIndex<0||world->party.mapIndex>255||
       world->partyMapIndex!=world->party.mapIndex||
       hero<0||hero>=world->party.championCount||hero>=CHAMPION_MAX_PARTY||
       !world->party.champions[hero].present||!world->party.champions[hero].hp.current||
       !DM1_PC34_C12_Validate(world))return 0;
    if(world->pc34CurrentProjectileEvent.phase!=DM1_CURRENT_PROJECTILE_EVENT_NONE)return 0;
    for(int owner=0;owner<PROJECTILE_LIST_CAPACITY;owner++)
        if(world->pc34QueuedProjectileImpacts[owner].phase!=DM1_CURRENT_PROJECTILE_EVENT_NONE)return 0;
    staged=world->timeline;
    next=world->pc34ChampionDamageEvents[hero];
    if(next.active) {
        /* Preserve the CURRENT physical EVENT's unowned bytes, including
         * valid opaque changes since the preceding damage publication. */
        if(!F0731_TIMELINE_NativeSlotLookup_Compat(&world->timeline,next.physicalSlot,
            &next.sourceEvent,&next.eventPayload))return 0;
    }else {
        memset(&next,0,sizeof(next));
        next.sourceEvent.type=DM1_EVENT_HIDE_DAMAGE_RECEIVED;
        next.sourceEvent.priority=(unsigned char)hero;
        next.eventPayload.kind=TIMELINE_EVENT_STATUS_TIMEOUT;
        next.eventPayload.aux0=next.eventPayload.aux2=DM1_EVENT_HIDE_DAMAGE_RECEIVED;
        next.eventPayload.aux4=hero;
    }
    next.sourceEvent.map_time=DM1_MAP_TIME_MAKE(world->party.mapIndex,world->gameTick+5u);
    next.eventPayload.mapIndex=world->party.mapIndex;
    next.eventPayload.fireAtTick=world->gameTick+5u;
    /* Theron's Quest (0xD67A-0xD692) deletes the waiting event and adds a new
     * one, which takes the first free place. */
    if(next.active&&staged.nativePool.orderingPolicy==DM1_EVENT_ORDER_THERON) {
        if(!F0734_TIMELINE_NativeRemove_Compat(&staged,next.physicalSlot,NULL,NULL)||
           !F0733_TIMELINE_NativeSchedule_Compat(&staged,&next.sourceEvent,
            &next.eventPayload,&next.physicalSlot))return 0;
    }else if(next.active) {
        if(!F0737_TIMELINE_NativeUpdateSlot_Compat(&staged,next.physicalSlot,
            &next.sourceEvent,&next.eventPayload,1))return 0;
    }else if(!F0733_TIMELINE_NativeSchedule_Compat(&staged,&next.sourceEvent,
        &next.eventPayload,&next.physicalSlot))return 0;
    next.active=1;
    if(!F0890j_ORCH_CommitNonProjectileTimeline_Compat(world,&staged))return 0;
    world->pc34ChampionDamageEvents[hero]=next;
    return 1;
}
/* TIMELINE.C F0254:1614-1635 clears HideDamageReceivedEventIndex even
 * when health is zero. The actual F0239 pop already freed this EVENT. */
int DM1_PC34_C12_Consume(struct GameWorld_Compat *world,int physical,
    const struct DM1_Event_V1 *source,const struct TimelineEvent_Compat *event)
{
    if(!world||!source||!event||
       !F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)||
       world->pc34NativeTimelineFault||!binding(source,event))return 0;
    int hero=source->priority;
    struct DM1ChampionDamageEventOwnerPc34_Compat *owner=&world->pc34ChampionDamageEvents[hero];
    if(owner->active!=1||owner->physicalSlot!=physical||
       !source_owner_equal(&owner->sourceEvent,source)||memcmp(&owner->eventPayload,event,sizeof(*event))||
       physical<0||physical>=world->timeline.capacity||
       world->timeline.nativePool.events[physical].type!=DM1_EVENT_NONE)return 0;
    memset(owner,0,sizeof(*owner));
    return DM1_PC34_C12_Validate(world);
}
