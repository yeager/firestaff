/* Source-shaped queue ownership controls. PROJEXPL.C F0219:755-762,
 * GROUP.C F0180/F0181/F0182 and MENU.C F0401:978-984. No media claim. */
#include "dm1_v1_resident_tp_fixture.h"
static ResidentTpFixture f;
static int run(const char *mode)
{
    int transport=!strcmp(mode,"coherent-transport"),priority=!strcmp(mode,"priority");
    int fright=!strcmp(mode,"f0401"),badRaw=!strcmp(mode,"bad-raw"),badRuntime=!strcmp(mode,"bad-runtime");
    struct TickResult_Compat result;struct TimelineEvent_Compat ev;
    RT_CHECK(rt_init(&f,1));
    if(fright){f.groups[0].behavior=DM1_BEHAVIOR_ATTACK;rt_group_raw(&f,0);f.world.creatureAI[0].stateKind=AI_STATE_ATTACK;f.world.creatureAI[0].aspect[0]=0x92;}
    if(transport||priority)RT_CHECK(rt_c08(&f,102,DM1_EFFECT_SET));
    if(!fright)RT_CHECK(rt_reaction(&f,103,32,1,1,0x100));
    RT_CHECK(rt_reaction(&f,103,37,1,1,0x100));
    if(priority){
        memset(&ev,0,sizeof(ev));ev.kind=TIMELINE_EVENT_CREATURE_REACTION;ev.fireAtTick=103;ev.mapX=ev.mapY=2;ev.aux0=17;ev.aux1=f.groups[0].creatureType;
        ev.aux2=41;ev.aux4=0x100|TIMELINE_AUX4_SOURCE_PRIORITY_VALID;RT_CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&ev));
        ev.aux2=37;ev.aux4|=255;RT_CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&ev));
        ev.aux4=0x100|TIMELINE_AUX4_SOURCE_PRIORITY_VALID;RT_CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&ev));
    }
    RT_CHECK(rt_launch(&f));RT_CHECK(rt_dispatch(&f,101,&result));
    int index=rt_c49_index(&f),expected=priority?6:(transport?3:(fright?1:2));
    RT_CHECK(index==expected&&f.world.timeline.events[index].fireAtTick==104&&f.c14.eventIndex==index&&rt_read(f.rawC14+6)==(unsigned)index);
    if(transport||priority){
        struct TimelineQueue_Compat sorted;
        struct DungeonProjectile_Compat beforeTyped=f.c14;
        struct ProjectileInstance_Compat beforeRuntime=f.world.projectiles.entries[0];
        struct TimelineEvent_Compat beforeMove=f.world.timeline.events[index];
        unsigned char beforeRaw[8];memcpy(beforeRaw,f.rawC14,8);
        if(priority){
            struct DM1CreatureInfo_Compat info;sorted=f.world.timeline;
            RT_CHECK(sorted.events[0].kind==TIMELINE_EVENT_SQUARE_STATE&&sorted.events[0].fireAtTick==102);
            memmove(sorted.events,sorted.events+1,(sorted.count-1)*sizeof(sorted.events[0]));sorted.count--;sorted.nowTick=102;
            memset(&ev,0,sizeof(ev));ev.kind=TIMELINE_EVENT_CREATURE_REACTION;ev.fireAtTick=103;
            ev.mapX=1;ev.aux1=f.groups[0].creatureType;ev.aux2=37;
            RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world,f.groups[0].creatureType,&info));
            ev.aux4=0x100|TIMELINE_AUX4_SOURCE_PRIORITY_VALID|(255-info.movementTicks);
            /* Independent ordering oracle is the real F0721 comparator,
             * including native type/priority at equal source times. */
            RT_CHECK(F0721_TIMELINE_Schedule_Compat(&sorted,&ev));
            int n=0;for(int i=0;i<sorted.count;i++){
                const struct TimelineEvent_Compat *e=sorted.events+i;
                if(e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->mapIndex==0&&e->mapX==1&&e->mapY==1&&e->aux2>=29&&e->aux2<=41)continue;
                sorted.events[n++]=*e;
            }sorted.count=n;
        }
        (void)rt_dispatch(&f,102,&result);index=rt_c49_index(&f);expected=priority?4:1;
        RT_CHECK(index==expected&&f.c14.eventIndex==index&&rt_read(f.rawC14+6)==(unsigned)index);
        RT_CHECK(rt_ai_owners(&f)==1&&rt_group_owners(&f,0,1,0)==1&&!rt_group_owners(&f,0,1,1)&&!rt_reactions(&f,0,1,1));
        beforeTyped.eventIndex=(unsigned short)index;
        RT_CHECK(!memcmp(beforeRaw,f.rawC14,6)&&!memcmp(&beforeTyped,&f.c14,sizeof(f.c14))&&!memcmp(&beforeRuntime,f.world.projectiles.entries,sizeof(beforeRuntime))&&!memcmp(&beforeMove,&f.world.timeline.events[index],sizeof(beforeMove)));
        if(priority){
            RT_CHECK(f.world.timeline.count==sorted.count&&!memcmp(f.world.timeline.events,sorted.events,sorted.count*sizeof(sorted.events[0])));
            RT_CHECK(f.world.timeline.events[0].aux2==41&&f.world.timeline.events[1].aux2==37&&(f.world.timeline.events[1].aux4&255)==255);
            RT_CHECK(f.world.timeline.events[2].mapX==1&&f.world.timeline.events[2].mapY==0&&(f.world.timeline.events[3].aux4&255)==0);
        }else RT_CHECK(f.world.timeline.count==2&&f.world.timeline.events[0].kind==TIMELINE_EVENT_CREATURE_REACTION&&f.world.timeline.events[0].fireAtTick==103&&f.world.timeline.events[0].mapX==1&&f.world.timeline.events[0].mapY==0);
        return 1;
    }
    if(badRaw)f.rawC14[6]^=1;
    if(badRuntime)f.world.projectiles.entries[0].scheduledAtTick++;
    struct TimelineQueue_Compat beforeQueue=f.world.timeline;
    struct DungeonProjectile_Compat beforeTyped=f.c14;
    struct ProjectileInstance_Compat beforeRuntime=f.world.projectiles.entries[0];
    struct RngState_Compat beforeRng=f.world.masterRng;
    unsigned char beforeRaw[8];memcpy(beforeRaw,f.rawC14,8);
    if(fright){
        RT_CHECK(F0401_DM1_GROUP_CommitFrightened_Compat(&f.world,0,0,1,1,2));
        RT_CHECK(rt_c49_index(&f)==1&&f.c14.eventIndex==1&&rt_read(f.rawC14+6)==1);
        RT_CHECK(f.world.timeline.count==2&&f.world.timeline.events[0].kind==TIMELINE_EVENT_CREATURE_REACTION&&f.world.timeline.events[0].fireAtTick==102&&f.world.timeline.events[0].aux2==37&&f.world.timeline.events[0].mapX==1&&f.world.timeline.events[0].mapY==1);
        RT_CHECK(!memcmp(&beforeQueue.events[1],&f.world.timeline.events[1],sizeof(ev))&&!memcmp(&beforeTyped,&f.c14,sizeof(f.c14))&&!memcmp(beforeRaw,f.rawC14,8));
        RT_CHECK(f.groups[0].behavior==DM1_BEHAVIOR_FLEE&&f.world.creatureAI[0].stateKind==AI_STATE_FLEE&&f.world.creatureAI[0].fearCounter==2&&f.world.creatureAI[0].aspect[0]==0x12&&(f.rawGroups[14]&15)==DM1_BEHAVIOR_FLEE);
    }else{
        struct DM1ActiveGroup_Compat active;memset(&active,0,sizeof(active));active.aspect[0]=0x92;
        int removed=F0182_DM1_GROUP_StopAttacking_Compat(&f.world,&active,0,1,1);
        if(badRaw||badRuntime){
            RT_CHECK(!removed&&!memcmp(&beforeQueue,&f.world.timeline,sizeof(beforeQueue))&&!memcmp(&beforeTyped,&f.c14,sizeof(f.c14))&&!memcmp(beforeRaw,f.rawC14,8));
        }else{
            RT_CHECK(removed&&f.world.timeline.count==1&&rt_c49_index(&f)==0&&f.c14.eventIndex==0&&rt_read(f.rawC14+6)==0);
            beforeTyped.eventIndex=0;
            RT_CHECK(!memcmp(beforeRaw,f.rawC14,6)&&!memcmp(&beforeTyped,&f.c14,sizeof(f.c14))&&!memcmp(&beforeQueue.events[2],f.world.timeline.events,sizeof(ev)));
        }
        /* F0182's local aspect clear precedes F0181 preflight: this is not
         * a claim that the whole caller transaction rolls back on failure. */
        RT_CHECK(active.aspect[0]==0x12);
    }
    RT_CHECK(!memcmp(&beforeRuntime,f.world.projectiles.entries,sizeof(beforeRuntime))&&!memcmp(&beforeRng,&f.world.masterRng,sizeof(beforeRng)));
    return 1;
}
int main(int argc,char **argv){return run(argc>1?argv[1]:"coherent-transport")?0:1;}
