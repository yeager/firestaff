/* Negative const UI/cursor controls. No fabricated authentic frame receipt,
 * Draw, source phase, native PIT, original media or post-start repair. */
#include "m11_dm1_cli_source_ui_wait.h"
#include "dm1_v1_resident_tp_fixture.h"
static ResidentTpFixture fixture,fixtureBefore;
static M11_GameViewState view,before;
static int parse_controls(void)
{
    const char *valid[]={"wait-source-ui-idle:0:14:3:0","wait-source-ui-idle:31:31:31:3",
        "wait-candidate:5:0","wait-candidate:23:3"};
    const char *invalid[]={"wait-source-ui-idle","wait-source-ui-idle:0:0:0",
        "wait-source-ui-idle:32:0:0:0","wait-source-ui-idle:0:32:0:0",
        "wait-source-ui-idle:0:0:32:0","wait-source-ui-idle:0:0:0:4",
        "wait-source-ui-idle:-1:0:0:0","wait-source-ui-idle:0:0:0:+1",
        "wait-source-ui-idle:0:0:0:0:1","wait-source-ui-idle:999999999999999999:0:0:0",
        "wait-candidate","wait-candidate:24:0","wait-candidate:0:4",
        "wait-candidate:0:","wait-candidate:0:0x","wait-candidate:0:0:1"};
    for(size_t i=0;i<sizeof(valid)/sizeof(valid[0]);i++){
        M11_Dm1CliSourceWait wait={0};
        RT_CHECK(M11_Dm1CliSourceWait_Parse(valid[i],strlen(valid[i]),&wait)==1);
        RT_CHECK(wait.kind&&wait.tokenEnd==valid[i]+strlen(valid[i]));
    }
    for(size_t i=0;i<sizeof(invalid)/sizeof(invalid[0]);i++){
        M11_Dm1CliSourceWait wait={0};
        RT_CHECK(M11_Dm1CliSourceWait_Parse(invalid[i],strlen(invalid[i]),&wait)==-1);
        RT_CHECK(!wait.kind&&!wait.tokenEnd);
    }
    M11_Dm1CliSourceWait old={0};
    RT_CHECK(M11_Dm1CliSourceWait_Parse("wait:30",7,&old)==0&&!old.kind);
    return 1;
}
static int const_negative_case(int candidate,int pending)
{
    struct TickResult_Compat boot={0};
    M11_Dm1SourceUiWaitState now,presented={0};
    RT_CHECK(rt_init(&fixture,0));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&fixture.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&fixture.world.timeline,100,16));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&fixture.world,&boot)==1);
    M11_GameView_Init(&view);view.active=1;view.world=fixture.world;view.world.ownsDungeon=0;
    view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;memcpy(view.sourceId,"dm1",4);
    memcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e",33);
    view.presentationMode=M12_PRESENTATION_V1_ORIGINAL;
    view.inventoryPanelActive=candidate;view.candidateMirrorPanelActive=candidate;
    view.candidateMirrorOrdinal=candidate?5:-1;view.candidateMirrorPartyIndex=candidate?0:-1;
    if(pending)RT_CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
        &view.dm1V1MovementPipeline.commandQueue,3,0,0));
    memcpy(&before,&view,sizeof(before));
    memcpy(&fixtureBefore,&fixture,sizeof(fixtureBefore));
    RT_CHECK(M11_GameView_ReadDm1SourceUiWaitState(&view,&now));
    RT_CHECK(now.valid&&!now.candidateFrameReady);
    if(pending)RT_CHECK(!now.sourceIdle);
    /* The absence of a genuinely drawn/presented stamp cannot be promoted
     * into ready by selection flags, an empty queue, or a cached admission. */
    const char *script=candidate?"wait-candidate:5:0":"wait-source-ui-idle:0:2:2:0";
    const char *cursor=script;
    M11_Dm1CliSourceWait wait={0},saved;
    RT_CHECK(M11_Dm1CliSourceWait_Parse(script,strlen(script),&wait)==1);
    saved=wait;
    for(int i=0;i<3;i++){
        RT_CHECK(!M11_Dm1CliSourceWait_Poll(&wait,&now,&presented,&cursor));
        RT_CHECK(cursor==script&&wait.kind==saved.kind&&wait.tokenEnd==saved.tokenEnd);
        RT_CHECK(!memcmp(&view,&before,sizeof(view))&&
            !memcmp(&fixture,&fixtureBefore,sizeof(fixture)));
        RT_CHECK(M11_GameView_ReadDm1SourceUiWaitState(&view,&now));
    }
    RT_CHECK(cursor[0]!='\0'); /* Last unmet token remains visible to final pending. */
    view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);
    return 1;
}
int main(void)
{
    if(!parse_controls()||!const_negative_case(0,0)||!const_negative_case(0,1)||
       !const_negative_case(1,0)||!const_negative_case(1,1))return 1;
    puts("PASS strict source UI wait parsing and negative const/cursor controls");
    return 0;
}
