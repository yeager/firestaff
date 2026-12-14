/* Genuine F0322 -> F0889/F0320 -> partyDead loss entry. No GameWon,
 * rendered END, original asset or FUSE receipt is manufactured. */
#define main retained_hold_source_controls_main
#include "test_m11_dm1_source_mouth_wall_hold_pc34_compat.c"
#undef main
#include "dm1_v1_f0444_f0445_f0446_endgame_material_pc34_compat.h"
#include "asset_find_by_hash.h"
#include <stdlib.h>
#include <limits.h>
static int withOriginalGraphics;
static int withRestartButtons;
static unsigned char lossFrame[320*200];
static unsigned lossCuts[5];
static int loss_cut(void *user,const M11_GameViewState *owner,int reason)
{
    if(user!=&view||owner!=&view||reason<1||reason>4)return 0;
    lossCuts[reason]++;
    /* The synchronous source F0357 may consume host time. It must not be
     * charged to the899 loop that starts only after this callback returns. */
    if(reason==M11_DM1_RAW_CUT_RESTART)currentClockMs+=5000;
    return 1;
}
static int loss_raw_take(void *user,const M11_GameViewState *owner,uint16_t *word)
{(void)word;return user==&view&&owner==&view?0:-1;}
static int loss_raw_count(void *user,const M11_GameViewState *owner,unsigned *out)
{if(user!=&view||owner!=&view||!out)return 0;*out=0;return 1;}
static int loss_raw_admit(void *user,const M11_GameViewState *owner)
{return user==&view&&owner==&view;}
static void loss_raw_discard(void *user,const M11_GameViewState *owner)
{(void)user;(void)owner;}
static int bind_original_graphics(void)
{
    const char *archive=getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    char path[ASSET_PATH_MAX];uint8_t *bytes=NULL;size_t count=0;
    if(!archive||!asset_find_by_md5(archive,"fa6b1aa29e191418713bf2cda93d962e",path,sizeof(path),4)||
       !asset_read_path_alloc(path,&bytes,&count))return 0;
    int ok=asset_memory_matches_md5(bytes,count,"fa6b1aa29e191418713bf2cda93d962e") &&
        count<=(size_t)LONG_MAX && M11_AssetLoader_InitFromBuffer(&view.assetLoader,bytes,(long)count);
    free(bytes);view.assetsAvailable=ok;return ok;
}

/* Independent DATA.C/ENDGAME.C rectangle and TEXT2.C F0644 pixel oracle.
 * Uses actual admitted M653 pixels, never the M11 compositor for expected. */
static int original_restart_pixels(const M11_AssetSlot *end)
{
    static unsigned char expected[320*200];
    const int boxes[4][5]={{103,140,115,15,1},{127,165,67,15,1},
                           {105,142,111,11,0},{129,167,63,11,0}};
    const char *labels[2]={"RESTART THIS GAME","QUIT GAME"};
    const int origins[2][2]={{110,149},{134,174}};
    memset(expected,0,sizeof(expected));
    for(int y=0;y<14;y++)memcpy(expected+(95+y)*320+120,end->pixels+y*80,80);
    for(int b=0;b<4;b++)for(int y=0;y<boxes[b][3];y++)for(int x=0;x<boxes[b][2];x++)
        expected[(boxes[b][1]+y)*320+boxes[b][0]+x]=(unsigned char)boxes[b][4];
    for(int label=0;label<2;label++)for(int c=0;labels[label][c];c++)
        for(int y=0;y<6;y++)for(int x=0;x<6;x++)
            expected[(origins[label][1]-4+y)*320+origins[label][0]+c*6+x]=
                M11_Font_GetPixel(&view.originalFont,(unsigned char)labels[label][c]*8+3+x,y)?4:0;
    return !memcmp(expected,lossFrame,sizeof(expected));
}
static int actual_pending_death(int boundClock)
{
    int ok=0;
    struct TickResult_Compat poison={0};
    static struct GameWorld_Compat deadWorld;
    if(!admitted_view_options_with_leader(M12_PRESENTATION_V1_ORIGINAL,
        M11_GAME_SOURCE_BUILTIN_CATALOG,1,0,0,DIR_NORTH,0,0,0,1,0))return 0;
    REQUIRE(view.world.party.champions[0].hp.current==1&&!view.partyDead&&!view.world.partyDead);
    if(withOriginalGraphics)REQUIRE(bind_original_graphics());
    /* Declared cold G0524 permission only: no claim that this fixture saved
     * or can reload a game. The real F0320 loss path still owns entry. */
    if(withRestartButtons) {
        memset(lossCuts,0,sizeof(lossCuts));
        /* Explicit cold empty raw-driver spy, bound before genuine damage;
         * records actual source cuts without adding characters or events. */
        view.dm1RawKeyboard=(M11_Dm1RawKeyboardProvider){
            loss_cut,loss_raw_take,&view,loss_raw_count,loss_raw_admit,loss_raw_discard};
        view.endgameRestartAllowed=1;
        view.originalFontAvailable=M11_Font_LoadFromGraphicsDat(&view.originalFont,
            view.assetLoader.fileState,view.assetLoader.runtimeState);
        REQUIRE(view.originalFontAvailable&&M11_Font_ResolvedGraphicIndex(&view.originalFont)==M11_FONT_GRAPHIC_INDEX_PC34);
    }
    if(boundClock) {
        REQUIRE(M11_GameView_BindI34EVgaFoodClock(&view,25175000u,359200u));
        currentClockMs=0;clockAvailable=1;
        const struct M11_Dm1SourceHoldClockProvider provider={read_clock,&view};
        REQUIRE(M11_GameView_BindDm1SourceHoldClock(&view,&provider));
        currentClockMs=10;(void)M11_GameView_PollDm1SourceHoldClock(&view);
    }
    /* CHAMPION.C F0322:1949 stages max(1,attack>>6) NORMAL damage;
     * actual F0320 commits that damage at the source phase boundary. */
    REQUIRE(F0322_ORCH_PoisonChampionWithContext_Compat(&view.world,0,2,&poison,NULL));
    REQUIRE(!view.world.partyDead&&view.world.party.champions[0].hp.current==1);
    const uint32_t tick=view.world.gameTick;
    const int audioBefore=view.audioEventCount;
    (void)M11_GameView_AdvanceIdleTick(&view);
    fprintf(stderr,"SOURCE_LOSS entry GT%u HP%d dead%d/%d called%d phase%d delay%d audio%d->%d pending%d won%d/%d fault%d\n",
        view.world.gameTick,view.world.party.champions[0].hp.current,view.partyDead,view.world.partyDead,
        view.endgameCalledWithTrue,view.endgameF0444PresentationPhase,view.endgameTheEndDelayRemainingTicks,
        audioBefore,view.audioEventCount,view.dm1Pc34PendingSound.pendingSoundIndex,
        view.gameWon,view.world.gameWon,view.world.pc34NativeTimelineFault);
    REQUIRE(view.partyDead&&view.world.partyDead&&view.world.party.champions[0].hp.current==0);
    REQUIRE(view.world.gameTick==tick&&!view.world.pc34NativeTimelineFault&&!view.gameWon&&!view.world.gameWon);
    REQUIRE(view.audioEventCount==audioBefore+1&&view.dm1Pc34PendingSound.pendingSoundIndex==-1);
    REQUIRE(view.endgameCalledWithTrue&&view.endgameF0444PresentationPhase==0&&
        view.endgameTheEndDelayRemainingTicks==240&&view.endgameRestartAllowed==withRestartButtons&&!view.endgameFinalHandoffReady);
    REQUIRE(M11_GameView_Dm1RawKeyboardOwnsInput(&view));
    REQUIRE(!M11_GameView_AcknowledgeDm1LossPresentation(&view));
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_BACK)==M11_GAME_INPUT_IGNORED);
    REQUIRE(M11_GameView_HandlePointerButton(&view,120,150,2)==M11_GAME_INPUT_IGNORED);
    memcpy(&deadWorld,&view.world,sizeof(deadWorld));
    if(boundClock==2) {
        clockAvailable=0;
        (void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&view,1000);
        REQUIRE(view.endgameF0444PresentationPhase==-1&&!view.dm1SourceHoldClockValid&&
            !view.world.pc34NativeTimelineFault&&!memcmp(&deadWorld,&view.world,sizeof(deadWorld)));
        clockAvailable=1;
        const struct M11_Dm1SourceHoldClockProvider provider={read_clock,&view};
        REQUIRE(M11_GameView_BindDm1SourceHoldClock(&view,&provider));
        currentClockMs+=5000;(void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&view,0);
        REQUIRE(view.endgameF0444PresentationPhase==-1&&!view.endgameFinalHandoffReady&&
            !memcmp(&deadWorld,&view.world,sizeof(deadWorld)));
        ok=1;goto cleanup;
    }
    /* 240*359200/25175000 seconds: 3424ms has only239 raster edges,
     * the following millisecond earns edge240. No gameplay clock advances. */
    if(boundClock) {
        /* A frontend delta predating entry cannot charge the bound clock. */
        (void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&view,1000000);
        REQUIRE(view.endgameTheEndDelayRemainingTicks==240);
        currentClockMs+=3414;
        (void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&view,0);
    } else (void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&view,3424);
    REQUIRE(view.endgameTheEndDelayRemainingTicks==1&&view.endgameF0444PresentationPhase==0);
    REQUIRE(!memcmp(&deadWorld,&view.world,sizeof(deadWorld)));
    if(boundClock) {
        ++currentClockMs;(void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&view,0);
    } else (void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&view,1);
    if(withOriginalGraphics) {
        REQUIRE(view.endgameF0444PresentationPhase==-2&&view.endgameTheEndDelayRemainingTicks==0);
        REQUIRE(!M11_GameView_AcknowledgeDm1LossPresentation(&view));
        currentClockMs+=10000;
        (void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&view,0);
        REQUIRE(view.endgameF0444PresentationPhase==-2&&view.endgameTheEndDelayRemainingTicks==0);
        M11_GameView_Draw(&view,lossFrame,320,200);
        REQUIRE(view.endgameF0444PresentationPhase==-3&&view.endgameTheEndDelayRemainingTicks==0);
        const M11_AssetSlot *end=M11_AssetLoader_Load(&view.assetLoader,6u);
        REQUIRE(end&&end->loaded&&end->pixels&&end->width==80u&&end->height==14u);
        for(int y=0;y<14;y++)REQUIRE(!memcmp(lossFrame+(95+y)*320+120,end->pixels+y*80,80));
        REQUIRE(!memcmp(&deadWorld,&view.world,sizeof(deadWorld)));
        currentClockMs+=5000;
        (void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&view,0);
        REQUIRE(view.endgameF0444PresentationPhase==-3&&view.endgameTheEndDelayRemainingTicks==0);
        /* The headless host acknowledges this actually emitted indexed C006.
         * This is not a physical SDL/window presentation claim. */
        REQUIRE(M11_GameView_AcknowledgeDm1LossPresentation(&view));
        REQUIRE(view.endgameF0444PresentationPhase==2&&view.endgameTheEndDelayRemainingTicks==300);
        REQUIRE(!M11_GameView_AcknowledgeDm1LossPresentation(&view));
        /* Literal source-raster epoch18425ms: phase122175000; the next
         * 300th edge is4276ms later, not during the withheld old batches. */
        currentClockMs+=4275;(void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&view,0);
        REQUIRE(view.endgameF0444PresentationPhase==2&&view.endgameTheEndDelayRemainingTicks==1);
        ++currentClockMs;(void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&view,0);
        if(withRestartButtons) {
            REQUIRE(view.endgameF0444PresentationPhase==2&&view.endgameRestartWaitRemainingTicks==899);
            /* Timer completion alone must not publish the interactive list. */
            const M11_Dm1SourceF0444InputStage priorStage=view.dm1SourceF0444InputStage;
            currentClockMs+=10000;
            (void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&view,0);
            REQUIRE(view.endgameF0444PresentationPhase==2&&view.endgameRestartWaitRemainingTicks==899&&
                view.dm1SourceF0444InputStage==priorStage);
            M11_GameView_Draw(&view,lossFrame,320,200);
            REQUIRE(view.endgameF0444PresentationPhase==-4&&original_restart_pixels(end));
            REQUIRE(view.dm1SourceF0444InputStage==priorStage&&lossCuts[M11_DM1_RAW_CUT_RESTART]==0);
            currentClockMs+=5000;
            (void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&view,0);
            REQUIRE(view.endgameF0444PresentationPhase==-4&&view.endgameRestartWaitRemainingTicks==899&&
                view.dm1SourceF0444InputStage==priorStage);
            REQUIRE(M11_GameView_HandlePointerButton(&view,120,150,2)==M11_GAME_INPUT_IGNORED);
            /* Headless host acknowledgement after the actual button raster;
             * no claim that this test presented a physical SDL frame. */
            REQUIRE(M11_GameView_AcknowledgeDm1LossPresentation(&view));
            REQUIRE(view.endgameF0444PresentationPhase==2&&view.endgameRestartWaitRemainingTicks==899&&
                view.dm1SourceF0444InputStage==2);
            REQUIRE(!M11_GameView_AcknowledgeDm1LossPresentation(&view));
            REQUIRE(!memcmp(&deadWorld,&view.world,sizeof(deadWorld)));
            REQUIRE(lossCuts[M11_DM1_RAW_CUT_RESTART]==1&&
                view.dm1SourceHoldLastMs==currentClockMs);
            /* Every one of898 actual source edges gets an ordinary Draw and
             * headless present-Ack attempt. Neither may restart the epoch,
             * republish the list or repeat its actual F0357 cut. Literal
             * phase271275000 gives12816ms/898 and12817ms/899. */
            const uint64_t buttonAckMs=currentClockMs;
            for(unsigned edge=1;edge<=898;edge++) {
                const uint64_t edgeMs=((uint64_t)edge*UINT64_C(359200000)-UINT64_C(271275000)+
                    UINT64_C(25175000)-1)/UINT64_C(25175000);
                currentClockMs=buttonAckMs+edgeMs;
                (void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&view,0);
                REQUIRE(view.endgameF0444PresentationPhase==2&&
                    view.endgameRestartWaitRemainingTicks==899-(int)edge);
                M11_GameView_Draw(&view,lossFrame,320,200);
                REQUIRE(view.endgameF0444PresentationPhase==2&&original_restart_pixels(end)&&
                    view.endgameRestartWaitRemainingTicks==899-(int)edge&&view.dm1SourceF0444InputStage==2);
                REQUIRE(!M11_GameView_AcknowledgeDm1LossPresentation(&view));
                REQUIRE(lossCuts[M11_DM1_RAW_CUT_RESTART]==1&&
                    !memcmp(&deadWorld,&view.world,sizeof(deadWorld)));
            }
            /* The loop visits each edge's FIRST millisecond: edge898
             * begins at12802. Separately visit the LAST millisecond before
             * edge899, retaining the exact original12817ms deadline. */
            REQUIRE(currentClockMs==buttonAckMs+12802&&view.endgameRestartWaitRemainingTicks==1);
            currentClockMs=buttonAckMs+12816;
            (void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&view,0);
            M11_GameView_Draw(&view,lossFrame,320,200);
            REQUIRE(view.endgameF0444PresentationPhase==2&&original_restart_pixels(end)&&
                view.dm1SourceF0444InputStage==2&&lossCuts[M11_DM1_RAW_CUT_RESTART]==1);
            REQUIRE(!M11_GameView_AcknowledgeDm1LossPresentation(&view)&&
                !memcmp(&deadWorld,&view.world,sizeof(deadWorld)));
            REQUIRE(currentClockMs==buttonAckMs+12816&&view.endgameRestartWaitRemainingTicks==1);
            ++currentClockMs;
            (void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&view,0);
        }
        REQUIRE(view.endgameF0444PresentationPhase==3);
        M11_GameView_Draw(&view,lossFrame,320,200);
        const M11_AssetSlot *credits=M11_AssetLoader_Load(&view.assetLoader,5u);
        REQUIRE(credits&&credits->loaded&&credits->pixels&&credits->width==320u&&credits->height==200u);
        REQUIRE(!memcmp(lossFrame,credits->pixels,sizeof(lossFrame)));
        REQUIRE(!memcmp(&deadWorld,&view.world,sizeof(deadWorld))&&!view.gameWon&&!view.world.gameWon);
        DM1_V1_EndgameFinalPresentationReceiptPc34 receipt;
        REQUIRE(M11_GameView_BuildEndgameFinalPresentationReceipt(&view,&receipt)&&!receipt.valid);
        puts("PASS genuine F0320 loss with authenticated C006/C005, withheld draw/present and headless handoff; no physical SDL claim");
        ok=1;goto cleanup;
    }
    /* This cold fixture has no authenticated GRAPHICS.DAT. It must stop at
     * the real post-scream material boundary, not synthesize C006/credits. */
    REQUIRE(view.endgameF0444PresentationPhase==-1&&!view.endgameFinalHandoffReady);
    REQUIRE(!memcmp(&deadWorld,&view.world,sizeof(deadWorld)));
    DM1_V1_EndgameFinalPresentationReceiptPc34 receipt;
    REQUIRE(M11_GameView_BuildEndgameFinalPresentationReceipt(&view,&receipt)&&!receipt.valid);
    REQUIRE(!view.gameWon&&!view.world.gameWon&&!view.world.pc34NativeTimelineFault);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int explicit_loss_decision(void)
{
    DM1_V1_EndgamePresentationInputPc34 input={0};
    DM1_V1_EndgamePresentationDecisionPc34 out;
    input.endgameCalledWithTrue=1;input.finalHandoffReady=1;input.restartAllowed=1;
    input.pointerPressed=1;input.pointerX=120;input.pointerY=150;
    dm1_v1_endgame_presentation_decide_pc34(&input,&out);
    RT_CHECK(!out.presentationReady); /* Old victory API still requires GameWon. */
    dm1_v1_endgame_loss_presentation_decide_pc34(&input,&out);
    RT_CHECK(out.presentationReady&&out.controlsVisible&&out.action==DM1_V1_ENDGAME_PRESENTATION_ACTION_RESTART_PC34);
    input.restartAllowed=0;
    dm1_v1_endgame_loss_presentation_decide_pc34(&input,&out);
    RT_CHECK(out.presentationReady&&!out.controlsVisible&&out.action==DM1_V1_ENDGAME_PRESENTATION_ACTION_NONE_PC34);
    input.endgameCalledWithTrue=0;
    dm1_v1_endgame_loss_presentation_decide_pc34(&input,&out);
    RT_CHECK(!out.presentationReady);
    return 1;
}
static int loss_material_scope(void)
{
    /* Constructed verifier controls only: these are never bound to M11,
     * never claimed as original assets and never create a rendered receipt. */
    static const uint8_t bytes[2]={1,2};
    uint8_t palette[48];for(unsigned i=0;i<48;i++)palette[i]=(uint8_t)(i%64u);
    DM1_V1_F0444EndgameGraphicPc34 end={6,bytes,2,1,1,1,1};
    DM1_V1_F0444EndgameGraphicPc34 credits={5,bytes,2,2,1,1,1};
    DM1_V1_F0444EndgameMaterialRequestPc34 request={0};
    request.the_end=&end;request.credits=&credits;request.credits_palette_rgb6=palette;
    request.credits_palette_byte_count=48;request.credits_palette_fingerprint=3;
    request.original_credits_palette_verified=request.no_host_font=request.no_synthetic_credits=1;
    RT_CHECK(dm1_v1_f0444_loss_material_admission_pc34(&request));
    RT_CHECK(!dm1_v1_f0444_endgame_material_admission_pc34(&request,NULL));
    end.raw_record_verified=0;RT_CHECK(!dm1_v1_f0444_loss_material_admission_pc34(&request));
    end.raw_record_verified=1;credits.graphic_index=26;RT_CHECK(!dm1_v1_f0444_loss_material_admission_pc34(&request));
    return 1;
}
int main(int argc,char **argv)
{
    if(argc==2&&!strcmp(argv[1],"--original-media")) {
        if(!getenv("FIRESTAFF_DM1_PC34_ARCHIVE")){puts("SKIP authentic I34E graphics archive missing");return 77;}
        withOriginalGraphics=1;
        if(!actual_pending_death(1))return 1;
        withRestartButtons=1;return actual_pending_death(1)?0:1;
    }
    if(argc!=1)return 2;
    return actual_pending_death(0)&&actual_pending_death(1)&&actual_pending_death(2)&&explicit_loss_decision()&&loss_material_scope()?0:1;
}
