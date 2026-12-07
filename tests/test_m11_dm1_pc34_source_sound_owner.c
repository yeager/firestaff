#include "m11_game_view.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) {fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);return 1;} } while(0)
static M11_GameViewState state;
static unsigned char sourceBank[5726];
static struct GameWorld_Compat other;
int main(int argc,char **argv)
{
    DM1RuntimeContext_Compat context;
    struct TickResult_Compat result;
    memset(&state,0,sizeof(state));
    CHECK(F0881_WORLD_InitDefault_Compat(&state.world,1));
    sourceBank[0]=1;sourceBank[1]=128;sourceBank[2]=201;sourceBank[3]=2;
    int items[]={685,702,705};
    for(int i=0;i<3;i++) {
        sourceBank[4+2*items[i]]=6;
        sourceBank[5708+6*i+1]=4;
        sourceBank[5708+6*i+2]=0;sourceBank[5708+6*i+3]=127;
        sourceBank[5708+6*i+4]=128;sourceBank[5708+6*i+5]=255;
    }
    state.assetLoader.ownedBuffer=sourceBank;state.assetLoader.ownedBufferSize=sizeof(sourceBank);
    state.audioState.initialized=1;state.audioState.lastSoundIndex=-1;
    state.active=1;state.sourceKind=M11_GAME_SOURCE_DIRECT_DUNGEON;
    /* Shared source protocol test uses synthetic PCM, no media identity proof. */
    strcpy(state.bootAssetMd5,argc>1&&!strcmp(argv[1],"i34m")?
        "f934d97e43e1ba6e5159839acbcd0611":"fa6b1aa29e191418713bf2cda93d962e");
    state.world.gameTick=17;state.world.partyMapIndex=state.world.party.mapIndex=4;
    state.world.party.mapX=7;state.world.party.mapY=19;state.world.newPartyMapIndex=-1;
    state.world.party.championCount=1;
    state.world.party.champions[0].present=1;
    state.world.party.champions[0].hp.current=100;
    state.world.party.champions[0].hp.maximum=100;
    for(int i=1;i<4;i++)state.world.party.champions[i].present=0;
    CHECK(M11_GameView_AdvanceIdleTick(&state)!=M11_GAME_INPUT_IGNORED);
    memset(&context,0,sizeof(context));context.user=&state;
    context.sourceSoundRuntime=&state.dm1Pc34SourceSoundRuntime;
    CHECK(context.user==&state&&context.sourceSoundRuntime&&context.sourceSoundRuntime->user==&state);
    CHECK(state.dm1Pc34PendingSound.pendingSoundIndex==-1);
    memset(&result,0,sizeof(result));
    CHECK(F0064_ORCH_RequestSourceSoundWithContext_Compat(&state.world,31,1,3,12,9,&result,&context));
    CHECK(F0064_ORCH_RequestSourceSoundWithContext_Compat(&state.world,29,1,4,28,15,&result,&context));
    CHECK(state.dm1Pc34PendingSound.pendingSoundIndex==-1);
    CHECK(F0064_ORCH_RequestSourceSoundWithContext_Compat(&state.world,31,1,4,7,19,&result,&context));
    CHECK(state.dm1Pc34PendingSound.pendingSoundIndex==31);
    CHECK(F0064_ORCH_RequestSourceSoundWithContext_Compat(&state.world,14,0,3,7,19,&result,&context));
    CHECK(state.audioEventCount==1&&state.dm1Pc34PendingSound.pendingSoundIndex==31);
    CHECK(!F0064_ORCH_RequestSourceSoundWithContext_Compat(&other,14,1,4,7,19,&result,&context));
    /* A delayed delivery carries its original listener snapshot even if a
     * later map-entry step has changed the live listener tuple. */
    DM1SourceSoundRequest_Compat snapshot={18,14,1,4,7,19,4,7,19};
    state.world.partyMapIndex=state.world.party.mapIndex=3;
    state.world.party.mapX=0;state.world.party.mapY=0;
    CHECK(context.sourceSoundRuntime->request(context.sourceSoundRuntime->user,&state.world,&snapshot));
    CHECK(state.dm1Pc34PendingSound.pendingSoundIndex==14&&state.dm1Pc34PendingSound.pendingSoundVolume==3);
    CHECK(context.sourceSoundRuntime->flushPending(&state,&state.world));
    CHECK(state.audioEventCount==2&&state.dm1Pc34PendingSound.pendingSoundIndex==-1&&state.dm1Pc34PendingSound.pendingSoundVolume==0);
    CHECK(context.sourceSoundRuntime->flushPending(&state,&state.world)&&state.audioEventCount==2);
    /* Negative source volume remains a pending, audible source request. */
    snapshot.soundIndex=29;snapshot.sourceX=11;
    CHECK(context.sourceSoundRuntime->request(&state,&state.world,&snapshot));
    CHECK(state.dm1Pc34PendingSound.pendingSoundIndex==29&&state.dm1Pc34PendingSound.pendingSoundVolume==-1);
    state.world.party.championCount=1;
    state.world.party.champions[0].present=1;
    state.world.party.champions[0].hp.current=100;
    state.world.party.champions[0].hp.maximum=100;
    for(int i=1;i<4;i++)state.world.party.champions[i].present=0;
    state.world.pendingChampionCombat[0].damageApplied=3;
    CHECK(F0884_ORCH_EndSourceInputPhaseWithContext_Compat(&state.world,&result,NULL,NULL,NULL,&context)==ORCH_OK);
    CHECK(state.world.gameTick==19&&state.world.party.champions[0].hp.current==97);
    CHECK(state.audioEventCount==3&&state.audioState.lastSoundIndex==29&&state.dm1Pc34PendingSound.pendingSoundIndex==-1);
    state.lastTickResult.emissionCount=1;
    state.lastTickResult.emissions[0].kind=EMIT_CREATURE_MOVED;
    state.lastTickResult.emissions[0].reserved=DM1_MOVE_EMISSION_SOUND_OWNED;
    state.lastTickResult.emissions[0].payload[1]=DM1_CREATURE_TYPE_MAGENTA_WORM;
    state.lastTickResult.emissions[0].payload[2]=12;
    state.lastTickResult.emissions[0].payload[3]=9;
    M11_GameView_ProcessTickEmissions(&state);
    CHECK(state.audioState.lastSoundIndex==29&&state.audioEventCount==3);
    state.lastTickResult.emissionCount=0;
    CHECK(state.dm1Pc34SourceSoundBound);
    for(int i=0;i<result.emissionCount;i++) CHECK(result.emissions[i].kind!=EMIT_SOUND_REQUEST&&result.emissions[i].kind!=EMIT_SOUND_REQUEST_IMMEDIATE);
    M11_GameView_Shutdown(&state);
    CHECK(!state.active&&!state.dm1Pc34SourceSoundBound&&state.dm1Pc34PendingSound.pendingSoundIndex==-1);
    M11_GameView_Init(&state);
    CHECK(!state.dm1Pc34SourceSoundBound&&state.dm1Pc34PendingSound.pendingSoundIndex==-1);
    M11_Audio_Shutdown(&state.audioState);
    printf("PASS actual M11 resident-PCM owner binding/snapshots/pending/immediate/phase/observation/reset World%zu Context%zu M11%zu\n",sizeof(state.world),sizeof(context),sizeof(state));
    return 0;
}
