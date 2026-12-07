/* Synthetic owner fixture; no producer stubs or original-media claim. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_f0213_fuse_hnm_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
static ResidentTpFixture f,before;
static struct TickResult_Compat result;
static DM1RuntimeContext_Compat context;
static DM1SourceSoundRuntime_Compat sound;
static int requests;
static int sound_before_link(void *user,struct GameWorld_Compat *world,const DM1SourceSoundRequest_Compat *request)
{
    RT_CHECK(user==&f&&world==&f.world&&request->soundIndex==DM1_SND_SPELL&&request->mode==1);
    RT_CHECK(request->gameTick==100&&request->sourceMapIndex==0&&request->sourceX==1&&request->sourceY==1);
    /* Original F0213 initialized real C15, then requests sound BEFORE link
     * and C25. These are observations of the actual producer boundary. */
    RT_CHECK(f.c15.next==THING_ENDOFLIST&&f.c15.type==3&&f.c15.centered==1&&f.c15.attack==255);
    RT_CHECK(rt_read(f.rawC15)==THING_ENDOFLIST&&f.rawC15[2]==(3|128)&&f.rawC15[3]==255);
    unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,1,1);int steps=0;
    while(t!=THING_NONE&&t!=THING_ENDOFLIST&&steps++<64){RT_CHECK(THING_GET_TYPE(t)!=THING_TYPE_EXPLOSION);t=F0512_DUNGEON_GetThingNext_Compat(&f.things,t);}
    RT_CHECK(t==THING_ENDOFLIST&&f.world.timeline.count==0);++requests;return 1;
}
static int setup(void)
{
    RT_CHECK(rt_init(&f,0));
    f.groups[0].creatureType=CREATURE_TYPE_LORD_CHAOS;rt_group_raw(&f,0);
    f.world.creatureAI[0].creatureType=CREATURE_TYPE_LORD_CHAOS;
    for(int m=0;m<2;m++)f.maps[m].allowedCreatureTypes[0]=CREATURE_TYPE_LORD_CHAOS;
    requests=0;memset(&result,0,sizeof(result));memset(&context,0,sizeof(context));memset(&sound,0,sizeof(sound));
    sound.user=&f;sound.request=sound_before_link;context.sourceSoundRuntime=&sound;
    context.projectileSourceProfileBound=1;context.projectileSourceProfile=DM1_F0216_SOURCE_PC34;return 1;
}
static int create(int *created)
{return F0213_ORCH_CreateFuseHnmWithContext_Compat(&f.world,0,1,1,&result,&context,created);}
static int native_owner(void)
{
    int created=-1;struct RngState_Compat rng;struct DM1CreatureInfo_Compat info;
    RT_CHECK(setup());rng=f.world.masterRng;
    RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world,CREATURE_TYPE_LORD_CHAOS,&info));
    RT_CHECK(!(info.attributes&DM1_ATTR_NON_MATERIAL));
    RT_CHECK(create(&created)&&created==1&&requests==1);
    RT_CHECK(f.world.timeline.count==1&&f.world.timeline.events[0].kind==TIMELINE_EVENT_EXPLOSION_ADVANCE);
    RT_CHECK(f.world.timeline.events[0].fireAtTick==101&&f.world.timeline.events[0].cell==0);
    RT_CHECK(f.world.explosions.count==1&&f.world.explosions.entries[0].sourceC15Fingerprint!=0);
    RT_CHECK(f.world.explosions.entries[0].centered==1&&f.world.explosions.entries[0].cell==0);
    RT_CHECK(f.groups[0].health[0]==100&&rt_read(f.rawGroups+6)==100&&!memcmp(&rng,&f.world.masterRng,sizeof(rng)));
    RT_CHECK(rt_dispatch(&f,101,&result)>=1);
    RT_CHECK(f.groups[0].health[0]==100&&rt_read(f.rawGroups+6)==100);
    RT_CHECK(f.c15.next==THING_NONE&&rt_read(f.rawC15)==THING_NONE);
    return 1;
}
static int no_free(void)
{
    int created=-1;RT_CHECK(setup());RT_CHECK(create(&created)&&created==1);
    before=f;RT_CHECK(create(&created)&&created==0&&requests==1);
    RT_CHECK(!memcmp(&before,&f,sizeof(f)));return 1;
}
static int malformed(void)
{
    int created=-1;RT_CHECK(setup());f.rawC15[2]^=1;before=f;
    RT_CHECK(!create(&created)&&created==-1&&requests==0&&!memcmp(&before,&f,sizeof(f)));return 1;
}
static int queue_full(void)
{
    int created=-1;struct TimelineEvent_Compat event;RT_CHECK(setup());memset(&event,0,sizeof(event));
    event.kind=TIMELINE_EVENT_SQUARE_STATE;event.aux0=DM1_EVENT_CORRIDOR;
    for(int i=0;i<TIMELINE_QUEUE_CAPACITY;i++){event.fireAtTick=1000u+(unsigned)i;RT_CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&event));}
    before=f;RT_CHECK(!create(&created)&&created==-1&&requests==0&&!memcmp(&before,&f,sizeof(f)));return 1;
}
int main(void)
{
    if(!native_owner()||!no_free()||!malformed()||!queue_full())return 1;
    puts("PASS source F0213 Fuse HNM order/owner/no-free contracts (synthetic only)");return 0;
}
