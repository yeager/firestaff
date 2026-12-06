#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define REQUIRE(x) do{if(!(x)){fprintf(stderr,"FAIL line%d %s\n",__LINE__,#x);return 1;}}while(0)
typedef struct {struct GameWorld_Compat *world;DM1_SoundSystem rows;DM1_PendingSound pending;
 int requests,immediate,flushes,stage,damageSeen,bad,failFlush;unsigned tick;} Owner;
static int request(void *u,struct GameWorld_Compat *w,const DM1SourceSoundRequest_Compat *r){
 Owner *o=u;if(!o||w!=o->world||r->gameTick!=w->gameTick||r->partyMapIndex!=w->partyMapIndex||r->partyX!=w->party.mapX||r->partyY!=w->party.mapY)return 0;
 o->requests++;if(r->mode==0){o->immediate++;return 1;}
 DM1_Pc34SoundRequest input={r->soundIndex,r->sourceMapIndex,r->sourceX,r->sourceY,r->partyMapIndex,r->partyX,r->partyY};DM1_Pc34SoundPlan plan;
 return DM1_Sound_PlanPrioritizedPc34(&input,o->rows.soundData,35,&o->pending,&plan)&&DM1_Sound_CommitPrioritizedPc34(&input,o->rows.soundData,35,&o->pending,&plan);
}
static void prelude(void *u){Owner *o=u;if(o->stage!=0)o->bad=1;}
static int flush(void *u,struct GameWorld_Compat *w){Owner *o=u;if(!o||w!=o->world)return 0;
 if(o->stage!=0||w->gameTick!=o->tick||w->party.champions[0].hp.current!=100||w->pendingChampionCombat[0].damageApplied!=3||w->timeline.count!=0)o->bad=1;
 o->stage=1;o->flushes++;if(o->failFlush)return 0;o->pending.pendingSoundIndex=-1;return 1;
}
static void after(void *u){Owner *o=u;if(o->stage!=1||o->world->gameTick!=o->tick||o->world->party.champions[0].hp.current!=97)o->bad=1;o->damageSeen=1;o->stage=2;}
static int setup(struct GameWorld_Compat *w,Owner *o){memset(w,0,sizeof(*w));if(!F0881_WORLD_InitDefault_Compat(w,1))return 0;
 w->gameTick=17;w->partyMapIndex=w->party.mapIndex=4;w->newPartyMapIndex=-1;w->party.mapX=7;w->party.mapY=19;
 w->party.championCount=1;w->party.champions[0].present=1;w->party.champions[0].hp.current=100;w->party.champions[0].hp.maximum=100;
 for(int i=1;i<4;i++)w->party.champions[i].present=0;
 memset(o,0,sizeof(*o));o->world=w;o->tick=17;o->pending.pendingSoundIndex=-1;DM1_Sound_Init(&o->rows);return 1;
}
int main(void){
 static struct GameWorld_Compat w;struct TickResult_Compat result;Owner o;DM1RuntimeContext_Compat context;DM1SourceSoundRuntime_Compat runtime={&o,request,flush};
 REQUIRE(setup(&w,&o));memset(&result,0,sizeof(result));memset(&context,0,sizeof(context));context.user=NULL;context.sourceSoundRuntime=&runtime;
 REQUIRE(F0064_ORCH_RequestSourceSoundWithContext_Compat(&w,31,1,3,12,9,&result,&context)&&o.pending.pendingSoundIndex==-1);
 REQUIRE(F0064_ORCH_RequestSourceSoundWithContext_Compat(&w,29,1,4,28,15,&result,&context)&&o.pending.pendingSoundIndex==-1);
 REQUIRE(F0064_ORCH_RequestSourceSoundWithContext_Compat(&w,31,1,4,7,19,&result,&context)&&o.pending.pendingSoundIndex==31);
 REQUIRE(F0064_ORCH_RequestSourceSoundWithContext_Compat(&w,14,1,4,7,19,&result,&context)&&o.pending.pendingSoundIndex==14);
 REQUIRE(F0064_ORCH_RequestSourceSoundWithContext_Compat(&w,14,0,4,7,19,&result,&context)&&o.pending.pendingSoundIndex==14&&o.immediate==1);
 REQUIRE(F0064_ORCH_RequestSourceSoundWithContext_Compat(&w,-1,0,-1,-1,-1,&result,&context)&&o.requests==5);
 REQUIRE(result.emissionCount==0&&o.requests==5); /* synchronous requests cannot replay generically */
 int requests=o.requests;REQUIRE(!F0064_ORCH_RequestSourceSoundWithContext_Compat(&w,14,2,4,7,19,&result,&context)&&o.requests==requests);
 REQUIRE(!F0064_ORCH_RequestSourceSoundWithContext_Compat(&w,35,1,4,7,19,&result,&context));
 struct RngState_Compat rng=w.masterRng;
 struct TimelineEvent_Compat due;memset(&due,0,sizeof(due));due.kind=TIMELINE_EVENT_PLAY_SOUND;due.fireAtTick=17;due.mapIndex=4;due.mapX=7;due.mapY=19;due.aux0=14;
 REQUIRE(F0721_TIMELINE_Schedule_Compat(&w.timeline,&due)&&w.timeline.count==1);
 w.pendingChampionCombat[0].damageApplied=3;
 REQUIRE(F0884_ORCH_EndSourceInputPhaseWithContext_Compat(&w,&result,prelude,after,&o,&context)==ORCH_OK);
 REQUIRE(!o.bad&&o.stage==2&&o.flushes==1&&o.damageSeen&&w.gameTick==18&&w.party.champions[0].hp.current==97);
 REQUIRE(!memcmp(&rng,&w.masterRng,sizeof(rng)));
 /* The same source request remains observable when no runtime is bound. */
 memset(&result,0,sizeof(result));REQUIRE(F0064_ORCH_RequestSourceSoundWithContext_Compat(&w,14,0,4,7,19,&result,NULL));
 REQUIRE(result.emissionCount==1&&result.emissions[0].kind==EMIT_SOUND_REQUEST_IMMEDIATE&&result.emissions[0].payload[0]==14&&result.emissions[0].payload[3]==4);
 /* Wrong actual world cannot borrow a different owner's pending state. */
 static struct GameWorld_Compat other;REQUIRE(!F0064_ORCH_RequestSourceSoundWithContext_Compat(&other,14,1,4,7,19,&result,&context));
 REQUIRE(setup(&w,&o));o.failFlush=1;w.pendingChampionCombat[0].damageApplied=3;memset(&result,0,sizeof(result));
 REQUIRE(F0884_ORCH_EndSourceInputPhaseWithContext_Compat(&w,&result,NULL,after,&o,&context)==ORCH_FAIL);
 REQUIRE(w.gameTick==17&&w.party.champions[0].hp.current==100&&w.pendingChampionCombat[0].damageApplied==3&&!o.damageSeen);
 /* DEFS.H M029/M033 has eight map bits, independent of five-bit X/Y. */
 int mapRequests=o.requests;
 REQUIRE(F0064_ORCH_RequestSourceSoundWithContext_Compat(&w,31,1,32,7,19,&result,&context));
 REQUIRE(F0064_ORCH_RequestSourceSoundWithContext_Compat(&w,31,1,255,7,19,&result,&context));
 REQUIRE(o.requests==mapRequests+2&&o.pending.pendingSoundIndex==-1);
 REQUIRE(!F0064_ORCH_RequestSourceSoundWithContext_Compat(&w,31,1,256,7,19,&result,&context)&&o.requests==mapRequests+2);
 printf("PASS actual M10 source sound owner/phase boundary World%zu Tick%zu Context%zu Dungeon%zu\n",sizeof(w),sizeof(result),sizeof(context),sizeof(struct DungeonDatState_Compat));return 0;
}
