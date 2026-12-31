/* Genuine public catalog/Hall, two actual recruits, original native Mummy -> F0320 loss.
 * No constructed World, injected EVENT, direct damage/poison or END flag. */
#define main retained_hall_controls_main
#include "test_m11_dm1_source_hold_candidate_real.c"
#undef main
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_endgame_presentation_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "memory_champion_state_pc34_compat.h"
#include "fs_portable_compat.h"
static struct GameWorld_Compat lowHpBefore,lowHpExpected,deadWorld;
#define LOSS_CHECK(c) do {if(!(c)){fprintf(stderr,"MONSTER_LOSS_FAIL line%d GT%u pose%d:%d,%d,d%d HP%u/%u dead%d/%d phase%d nativeFault%d\n", \
    __LINE__,view.world.gameTick,view.world.party.mapIndex,view.world.party.mapX,view.world.party.mapY,view.world.party.direction, \
    view.world.party.champions[0].hp.current,view.world.party.champions[1].hp.current,view.partyDead,view.world.partyDead, \
    view.endgameF0444PresentationPhase,view.world.pc34NativeTimelineFault);goto done;}}while(0)
static int loss_pose(int map,int x,int y,int direction)
{return view.world.party.mapIndex==map&&view.world.party.mapX==x&&view.world.party.mapY==y&&view.world.party.direction==direction;}
/* Failure facts only: source_idle observes UI/FIFO readiness, not the
 * future sensor/door deadlines that the campaign's fixed five ticks serve. */
static void loss_route_failure(const char *route,size_t step,size_t count,M12_MenuInput input,
    const char *phase,int rc,int ready,uint32_t beforeTick,const struct PartyState_Compat *before,
    int beforeGate,int beforePipe,uint32_t gateTick,const struct PartyState_Compat *afterGate)
{
    const struct Dm1V1InputCommandQueuePc34Compat *q=&view.dm1V1MovementPipeline.commandQueue;
    struct Dm1V1QueuedCommandPc34Compat head={0};
    const int hasHead=DM1_V1_InputCommandQueue_PeekPc34Compat(q,&head);
    M11_Dm1SourceUiWaitState observed={0};
    const int readRc=M11_GameView_ReadDm1SourceUiWaitState(&view,&observed);
    fprintf(stderr,"MONSTER_ROUTE_FAIL route%s step%zu/%zu input%d phase%s rc%d sourceIdleRc%d "
        "beforeGT%u pose%d:%d,%d,d%d gate%d/%d afterGateGT%u pose%d:%d,%d,d%d "
        "afterGT%u now%u pose%d:%d,%d,d%d gatesWorld%d/%d pipe%d/%d "
        "FIFO%u locked%d pending%d head%d/%d UIread%d valid%d idle%d inventory%d candidate%d "
        "action[%s] outcome[%s] inspect[%s] nativeFault%d\n",
        route,step,count,input,phase,rc,ready,beforeTick,before->mapIndex,before->mapX,before->mapY,before->direction,
        beforeGate,beforePipe,gateTick,afterGate->mapIndex,afterGate->mapX,afterGate->mapY,afterGate->direction,
        view.world.gameTick,view.world.timeline.nowTick,view.world.party.mapIndex,view.world.party.mapX,view.world.party.mapY,view.world.party.direction,
        view.world.disabledMovementTicks,view.world.projectileDisabledMovementTicks,
        view.dm1V1MovementPipeline.disabledMovementTicks,view.dm1V1MovementPipeline.projectileDisabledMovementTicks,
        (unsigned)q->count,q->locked,q->pendingClickPresent,hasHead,head.command,readRc,observed.valid,observed.sourceIdle,
        view.dm1InventoryChampionOrdinal,view.candidateMirrorOrdinal,view.lastAction,view.lastOutcome,view.inspectDetail,view.world.pc34NativeTimelineFault);
    /* Observe the actual next failed Hall edge6,9 ->5,9 without assuming
     * whether its tile is a door, wall or timed source transition. */
    if(view.world.dungeon&&view.world.things&&view.world.dungeon->header.mapCount>0&&
       view.world.dungeon->maps[0].width>5&&view.world.dungeon->maps[0].height>9&&view.world.dungeon->tiles[0].squareData) {
        unsigned tile=view.world.dungeon->tiles[0].squareData[5*view.world.dungeon->maps[0].height+9];
        fprintf(stderr,"MONSTER_HALL_TILE map0 xy5,9 raw%02x element%u state%u\n",tile,(tile>>5)&7,tile&7);
        unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(view.world.dungeon,view.world.things,0,5,9);
        for(int guard=0;t!=THING_NONE&&t!=THING_ENDOFLIST&&guard<64;guard++) {
            int index=(int)THING_GET_INDEX(t);
            if(THING_GET_TYPE(t)==THING_TYPE_DOOR&&index<view.world.things->doorCount) {
                const struct DungeonDoor_Compat *door=&view.world.things->doors[index];
                const unsigned char *raw=dm1_v1_dungeon_get_thing_data_pc34(view.world.things,t);
                fprintf(stderr,"MONSTER_HALL_DOOR thing%04x index%d next%04x type%d vertical%d button%d rawAvailable%d\n",
                    t,index,door->next,door->type,door->vertical,door->button,raw!=NULL);
            }
            if(THING_GET_TYPE(t)==THING_TYPE_SENSOR&&index<view.world.things->sensorCount) {
                const struct DungeonSensor_Compat *sensor=&view.world.things->sensors[index];
                fprintf(stderr,"MONSTER_HALL_SENSOR thing%04x type%d data%u once%d effect%d value%d local%d target%d,%d cell%d\n",
                    t,sensor->sensorType,sensor->sensorData,sensor->onceOnly,sensor->effect,sensor->value,sensor->localEffect,
                    sensor->targetMapX,sensor->targetMapY,sensor->targetCell);
            }
            t=F0512_DUNGEON_GetThingNext_Compat(view.world.things,t);
        }
    }
    int physical=-1,eventCount=0;struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&view.world.timeline,first,&physical,&source,&payload);first=physical+1)
        if(DM1_MAP_TIME_MAP(source.map_time)==0&&(source.type==6||source.type==10)) {
            fprintf(stderr,"MONSTER_HALL_EVENT physical%d sourceType%d mapTime%08x dueNow%d priority%d B%d,%d C%d/%d "
                "payloadKind%d map%d xy%d,%d due%u aux%d/%d/%d/%d/%d\n",
                physical,source.type,(unsigned)source.map_time,DM1_MAP_TIME_TIME(source.map_time)<=view.world.gameTick,
                source.priority,source.b_mapX,source.b_mapY,source.c_cell,source.c_effect,payload.kind,payload.mapIndex,
                payload.mapX,payload.mapY,payload.fireAtTick,payload.aux0,payload.aux1,payload.aux2,payload.aux3,payload.aux4);
            eventCount++;
        }
    fprintf(stderr,"MONSTER_HALL_EVENTS C06C10map0Count%d\n",eventCount);
}
static int loss_input_at(M12_MenuInput input,const char *route,size_t step,size_t count)
{
    struct PartyState_Compat before,afterGate;
    memcpy(&before,&view.world.party,sizeof(before));memcpy(&afterGate,&before,sizeof(afterGate));
    const uint32_t beforeTick=view.world.gameTick;
    uint32_t gateTick=beforeTick;
    const int beforeGate=view.world.disabledMovementTicks,beforePipe=view.dm1V1MovementPipeline.disabledMovementTicks;
    const char *phase="gate-wait";int rc=-1,ready=-1;
    for(int wait=0;wait<64&&view.world.disabledMovementTicks>0;wait++) {
        (void)M11_GameView_AdvanceIdleTick(&view);
        if(view.world.pc34NativeTimelineFault||view.world.partyDead) {
            memcpy(&afterGate,&view.world.party,sizeof(afterGate));gateTick=view.world.gameTick;goto failed;
        }
    }
    memcpy(&afterGate,&view.world.party,sizeof(afterGate));gateTick=view.world.gameTick;
    if(view.world.disabledMovementTicks)goto failed;
    phase="input";rc=M11_GameView_HandleInput(&view,input);
    /* CLIKMENU.C F0366:283-284 blocks door state2; TIMELINE.C
     * F0241:803-816 advances its C01 animation. Match retained campaign
     * input(): HandleInput, five real Idle phases, then inspect its result. */
    phase="campaign-native-idle";
    for(int tick=0;tick<5;tick++) {
        (void)M11_GameView_AdvanceIdleTick(&view);
        if(view.world.pc34NativeTimelineFault||view.world.partyDead)goto failed;
    }
    phase="input-result";if(rc==M11_GAME_INPUT_IGNORED)goto failed;
    phase="source-idle";ready=source_idle();if(!ready)goto failed;
    phase="post-native";if(view.world.pc34NativeTimelineFault)goto failed;
    phase="post-party";if(view.world.partyDead)goto failed;

    return 1;
failed:
    loss_route_failure(route,step,count,input,phase,rc,ready,beforeTick,&before,beforeGate,beforePipe,gateTick,&afterGate);
    return 0;
}
static int loss_input(M12_MenuInput input)
{return loss_input_at(input,"single",0,1);}
static int loss_route(const M12_MenuInput *route,size_t count,const char *name)
{for(size_t i=0;i<count;i++)if(!loss_input_at(route[i],name,i,count))return 0;return 1;}
/* GROUP.C F0195 owns actual ACTIVE admission; current-map raw C04 byte5
 * is its slot, not Cells. This observer never writes group/AI/source state. */
static int original_mummy_owner(int *outX,int *outY)
{
    struct GameWorld_Compat *w=&view.world;
    if(w->partyMapIndex!=1||w->party.mapIndex!=1||!w->things||w->things->groupCount<=169||
       w->creatureAICount<0||w->creatureAICount>GAMEWORLD_CREATURE_AI_CAPACITY)return 0;
    const struct DungeonGroup_Compat *g=&w->things->groups[169];
    const unsigned char *raw=dm1_v1_dungeon_get_thing_data_pc34(w->things,(THING_TYPE_GROUP<<10)|169);
    if(!raw||g->creatureType!=10||g->count!=0||!g->health[0]||g->next==THING_NONE||raw[4]!=10||
       (raw[0]|((unsigned)raw[1]<<8))!=g->next||((raw[14]>>5)&3)!=g->count)return 0;
    for(int lane=0;lane<4;lane++)if((raw[6+2*lane]|((unsigned)raw[7+2*lane]<<8))!=g->health[lane])return 0;
    int owners=0,xOwner=-1,yOwner=-1;
    const struct DungeonMapDesc_Compat *map=&w->dungeon->maps[1];
    for(int x=0;x<map->width;x++)for(int y=0;y<map->height;y++) {
        unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(w->dungeon,w->things,1,x,y);
        int guard=0;
        while(t!=THING_NONE&&t!=THING_ENDOFLIST&&guard++<64) {
            if((t&0x3fff)==((THING_TYPE_GROUP<<10)|169)){owners++;xOwner=x;yOwner=y;}
            t=F0512_DUNGEON_GetThingNext_Compat(w->things,t);
        }
        if(guard>=64)return 0;
    }
    int rows=0;
    for(int row=0;row<w->creatureAICount;row++)if(w->creatureAI[row].reserved0==169) {
        int slot=w->pc34ActiveGroupSourceSlot[row];
        if(!w->pc34ActiveGroupSourceSlotValid[row]||slot<0||slot>=DM1_PC34_ACTIVE_GROUP_CAPACITY||
           raw[5]!=slot||w->creatureAI[row].groupMapIndex!=1||
           w->creatureAI[row].groupMapX!=xOwner||w->creatureAI[row].groupMapY!=yOwner)return 0;
        rows++;
    }
    *outX=xOwner;*outY=yOwner;return owners==1&&rows==1;
}
/* F0208's source map/time/B-location must authenticate the same current
 * floor/ACTIVE owner, not merely a reused aux0 pool number. Observing this
 * queued owner is still distinct from a later actual attack receipt. */
static int current_mummy_c38(int groupX,int groupY)
{
    int physical=-1,found=0;struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&view.world.timeline,first,&physical,&source,&payload);first=physical+1)
        if(source.type==38&&payload.aux0==169) {
            uint32_t due=DM1_MAP_TIME_TIME(source.map_time);
            if(DM1_MAP_TIME_MAP(source.map_time)!=1||payload.mapIndex!=1||
               payload.kind!=TIMELINE_EVENT_CREATURE_REACTION||payload.aux1!=10||payload.aux2!=38||
               source.b_mapX!=groupX||source.b_mapY!=groupY||payload.mapX!=groupX||payload.mapY!=groupY||
               payload.fireAtTick!=due||due<view.world.timeline.nowTick||
               !(payload.aux4&TIMELINE_AUX4_SOURCE_PRIORITY_VALID)||source.priority!=(payload.aux4&255)) {
                fprintf(stderr,"MONSTER_C38_OWNER_FAIL physical%d mapTime%08x payloadMap%d due%u now%u "
                    "sourceXY%d,%d payloadXY%d,%d actualXY%d,%d kind%d aux%d/%d/%d priority%d/%d\n",
                    physical,(unsigned)source.map_time,payload.mapIndex,due,view.world.timeline.nowTick,
                    source.b_mapX,source.b_mapY,payload.mapX,payload.mapY,groupX,groupY,payload.kind,
                    payload.aux0,payload.aux1,payload.aux2,source.priority,payload.aux4&255);
                return -1;
            }
            fprintf(stderr,"MONSTER_C38_OWNER GT%u physical%d mapTime%08x xy%d,%d group%d ACTIVE/floorXY%d,%d\n",
                view.world.gameTick,physical,(unsigned)source.map_time,source.b_mapX,source.b_mapY,payload.aux0,groupX,groupY);
            found=1;
        }
    return found;
}
static int consume_attack_receipts(uint64_t *cursor,unsigned *attacks,unsigned *damages,unsigned *fatalMask,
    uint32_t attackTick[2],unsigned attackDamage[2])
{
    DM1RuntimeEventReceipt_Compat receipts[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];uint64_t dropped=0;
    size_t count=DM1_RuntimeEventReceiptsSince_Compat(&view.world,cursor,receipts,DM1_RUNTIME_EVENT_RECEIPT_CAPACITY,&dropped);
    if(dropped)return 0;
    for(size_t i=0;i<count;i++) {
        const DM1RuntimeEventReceipt_Compat *r=&receipts[i];
        if(r->kind==DM1_RUNTIME_EVENT_PLAYER_ATTACK)return 0;
        if(r->kind==DM1_RUNTIME_EVENT_CREATURE_ATTACK) {
            if(r->groupIndex!=169||r->creatureType!=10||r->creatureIndex!=0||r->championIndex<0||r->championIndex>=2)return 0;
            (*attacks)++;
            fprintf(stderr,"MONSTER_ATTACK owner%d creature%d hero%d damage%d outcome%d tick%u\n",
                r->groupIndex,r->creatureIndex,r->championIndex,r->damage,r->outcome,r->gameTick);
            if(r->damage>0) {
                if(attackTick[r->championIndex]!=r->gameTick)attackDamage[r->championIndex]=0;
                attackTick[r->championIndex]=r->gameTick;
                attackDamage[r->championIndex]+=(unsigned)r->damage;
            }
        }
        if(r->kind==DM1_RUNTIME_EVENT_CHAMPION_DAMAGED) {
            int hero=r->championIndex;
            if(hero<0||hero>=2||r->mapIndex!=1||r->damage<=0||r->hpBefore<=0||r->hpAfter<0||
               r->hpAfter>=r->hpBefore||attackTick[hero]!=r->gameTick||
               attackDamage[hero]<(unsigned)(r->hpBefore-r->hpAfter))return 0;
            (*damages)++;
            if(!r->hpAfter)*fatalMask|=1u<<hero;
            fprintf(stderr,"MONSTER_F0320 hero%d HP%d->%d damage%d tick%u fatalMask%u\n",
                hero,r->hpBefore,r->hpAfter,r->damage,r->gameTick,*fatalMask);
        }
    }
    return 1;
}
/* Headless host elapsed clock and acknowledgement operate only after the
 * actual F0320 loss. They never manufacture a native phase or presentation. */
static int present_actual_loss(void)
{
    const uint64_t start=dm1_test_clock_now;
    const uint32_t tick=view.world.gameTick;
    const int restartAllowed=view.endgameRestartAllowed;
    if(restartAllowed)return 0; /* This control never saved; no fake G0524. */
    memcpy(&deadWorld,&view.world,sizeof(deadWorld));
    dm1_test_clock_now=start+4000;
    (void)M11_GameView_PollDm1SourceHoldClock(&view);
    if(view.endgameF0444PresentationPhase!=-2||M11_GameView_AcknowledgeDm1LossPresentation(&view))return 0;
    dm1_test_clock_now+=5000;(void)M11_GameView_PollDm1SourceHoldClock(&view);
    if(view.endgameF0444PresentationPhase!=-2)return 0;
    M11_GameView_Draw(&view,frame,320,200);
    if(view.endgameF0444PresentationPhase!=-3)return 0;
    const M11_AssetSlot *end=M11_AssetLoader_Load(&view.assetLoader,6u);
    if(!end||!end->loaded||!end->pixels||end->width!=80u||end->height!=14u)return 0;
    for(int y=0;y<14;y++)if(memcmp(frame+(93+y)*320+120,end->pixels+y*80,80))return 0;
    dm1_test_clock_now+=5000;(void)M11_GameView_PollDm1SourceHoldClock(&view);
    if(view.endgameF0444PresentationPhase!=-3||view.endgameTheEndDelayRemainingTicks)return 0;
    if(!M11_GameView_AcknowledgeDm1LossPresentation(&view)||view.endgameTheEndDelayRemainingTicks!=300)return 0;
    /* 4000ms is short of300 source edges; another300ms exceeds it for
     * every retained fractional phase. No native time is advanced. */
    dm1_test_clock_now+=4000;(void)M11_GameView_PollDm1SourceHoldClock(&view);
    if(view.endgameF0444PresentationPhase!=2||view.endgameTheEndDelayRemainingTicks<=0)return 0;
    dm1_test_clock_now+=300;(void)M11_GameView_PollDm1SourceHoldClock(&view);
    if(view.endgameF0444PresentationPhase!=3)return 0;
    M11_GameView_Draw(&view,frame,320,200);
    const M11_AssetSlot *credits=M11_AssetLoader_Load(&view.assetLoader,5u);
    if(!credits||!credits->loaded||!credits->pixels||credits->width!=320u||credits->height!=200u||
       memcmp(frame,credits->pixels,sizeof(frame)))return 0;
    DM1_V1_EndgameFinalPresentationReceiptPc34 receipt;
    if(!M11_GameView_BuildEndgameFinalPresentationReceipt(&view,&receipt)||receipt.valid||
       view.world.gameTick!=tick||memcmp(&deadWorld,&view.world,sizeof(deadWorld))||
       view.gameWon||view.world.gameWon||view.endgameRestartAllowed!=restartAllowed)return 0;
    puts("PASS actual monster F0320 loss -> authentic C006/C005 with headless Draw/present acknowledgements; no physical SDL/save-restart claim");
    return 1;
}
/* The player's own way back: save from the disk dialog, die, wait for THE END,
 * click RESTART THIS GAME and stand where the game was saved. */
static struct{uint32_t tick,hash;int map,x,y,direction,hp[2];}atSave;
static int save_before_loss(const char *path)
{
    (void)remove(path);
    if(FSP_SetEnv("FIRESTAFF_QUICKSAVE_PATH",path,1))return 0;
    if(M11_GameView_HandleInput(&view,M12_MENU_INPUT_SAVE_GAME)!=M11_GAME_INPUT_REDRAW||
       !view.dialogOverlayActive)return 0;
    if(M11_GameView_HandleInput(&view,M12_MENU_INPUT_ACCEPT)!=M11_GAME_INPUT_REDRAW||
       view.dialogOverlayActive||!view.endgameRestartAllowed)return 0;
    if(!F0891_ORCH_WorldHash_Compat(&view.world,&atSave.hash))return 0;
    atSave.tick=view.world.gameTick;atSave.map=view.world.party.mapIndex;
    atSave.x=view.world.party.mapX;atSave.y=view.world.party.mapY;
    atSave.direction=view.world.party.direction;
    for(int hero=0;hero<2;hero++)atSave.hp[hero]=view.world.party.champions[hero].hp.current;
    return 1;
}
static int restart_after_loss(void)
{
    uint32_t hash=0;
    dm1_test_clock_now+=4000;(void)M11_GameView_PollDm1SourceHoldClock(&view);
    M11_GameView_Draw(&view,frame,320,200);
    if(!M11_GameView_AcknowledgeDm1LossPresentation(&view))return 0;
    dm1_test_clock_now+=4300;(void)M11_GameView_PollDm1SourceHoldClock(&view);
    M11_GameView_Draw(&view,frame,320,200);
    if(view.endgameF0444PresentationPhase!=-4||!M11_GameView_AcknowledgeDm1LossPresentation(&view))return 0;
    (void)M11_GameView_HandlePointerButton(&view,160,150,DM1_V1_MOUSE_MASK_LEFT_PC34);
    for(int i=0;i<4;i++)(void)M11_GameView_PollDm1SourceCommands(&view);
    if(view.partyDead||view.world.partyDead||view.endgameF0444PresentationPhase||
       !view.endgameRestartAllowed||view.world.gameTick!=atSave.tick||
       !loss_pose(atSave.map,atSave.x,atSave.y,atSave.direction)||
       !F0891_ORCH_WorldHash_Compat(&view.world,&hash)||hash!=atSave.hash)return 0;
    for(int hero=0;hero<2;hero++)
        if(view.world.party.champions[hero].hp.current!=atSave.hp[hero])return 0;
    /* The game goes on and still takes commands. */
    for(int i=0;i<30;i++){
        (void)M11_GameView_AdvanceIdleTick(&view);
        if(view.world.pc34NativeTimelineFault||view.world.partyDead)return 0;
    }
    if(view.world.gameTick!=atSave.tick+30||!loss_input(M12_MENU_INPUT_TURN_LEFT)||
       view.world.party.direction!=((atSave.direction+3)&3))return 0;
    puts("PASS save, death by a real monster, RESTART THIS GAME and play on from the saved spot");
    return 1;
}
int main(int argc,char **argv)
{
    const char *savePath=argc>1?argv[1]:NULL;
    const char *archive=getenv("FIRESTAFF_DM1_PC34_ARCHIVE");struct stat st;
    if(!archive||stat(archive,&st)){puts("SKIP authentic PC34 archive missing");return 77;}
    if(getenv("FIRESTAFF_TEST_DM1_NATIVE_BOOT")||getenv("FIRESTAFF_TEST_DM1_NATIVE_ASSISTED")||
       getenv("FIRESTAFF_TEST_DM1_NATIVE_FULL_CAMPAIGN")||getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST"))return 2;
    int result=1,menuInitialized=0;unsigned attacks=0,damages=0,fatalMask=0,deadEmissions=0,sawC38=0;
    uint32_t attackTick[2]={0,0};unsigned attackDamage[2]={0,0};
    /* The multilingual PC 3.4 edition: 1 English, 2 French, 3 German. */
    const char *multi=getenv("FIRESTAFF_TEST_DM1_MULTI_LANGUAGE");
    M12_StartupMenuInitOptions options;memset(&options,0,sizeof(options));
    options.hasLanguageOverride=multi!=NULL;options.languageOverride=multi?atoi(multi):0;
    M11_GameView_Init(&view);M12_StartupMenu_InitWithOptions(&menu,archive,"dm1",&options);menuInitialized=1;
    if(menu.view==M12_MENU_VIEW_MESSAGE)M12_StartupMenu_HandleInput(&menu,M12_MENU_INPUT_ACCEPT);
    int version=-1;
    for(size_t i=0;i<M12_AssetStatus_GetVersionCount("dm1");i++) {
        const M12_AssetVersionStatus *v=M12_AssetStatus_GetVersion(&menu.assetStatus,"dm1",i);
        if(v&&v->matched&&!strcmp(v->matchedMd5,multi?"f934d97e43e1ba6e5159839acbcd0611":"fa6b1aa29e191418713bf2cda93d962e")){version=(int)i;break;}
    }
    LOSS_CHECK(version>=0);menu.gameOptions[0].versionIndex=version;
    if(multi)menu.gameOptions[0].languageIndex=atoi(multi);
    /* The original's loss screens also end a Modern game. */
    const char *modern=getenv("FIRESTAFF_TEST_DM1_MODERN_LOSS");
    menu.gameOptions[0].presentationModeIndex=modern&&*modern=='1'?
        M12_PRESENTATION_V22_MODERN:M12_PRESENTATION_V1_ORIGINAL;
    LOSS_CHECK(M11_PrepareDirectLaunchForGame(&menu,"dm1")&&M11_GameView_OpenSelectedMenuEntry(&view,&menu));
    fprintf(stderr,"MONSTER_LOSS_BOOT native=%d capacity=%d\n",F0729_TIMELINE_IsNativePC34_Compat(&view.world.timeline),(int)F0720c_TIMELINE_GetCapacity_Compat(&view.world.timeline));
    LOSS_CHECK(F0729_TIMELINE_IsNativePC34_Compat(&view.world.timeline)&&F0720c_TIMELINE_GetCapacity_Compat(&view.world.timeline)==467);
    static const M12_MenuInput first[]={M12_MENU_INPUT_UP,M12_MENU_INPUT_UP,M12_MENU_INPUT_UP,M12_MENU_INPUT_UP,M12_MENU_INPUT_UP,
        M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_DOWN,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_UP,
        M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_UP,
        M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_RIGHT};
    LOSS_CHECK(source_idle()&&loss_route(first,sizeof(first)/sizeof(first[0]),"first")&&click(112,83)&&
        view.candidateMirrorOrdinal==5&&click(130,115)&&view.world.party.championCount==1);
    static const M12_MenuInput second[]={M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_STRAFE_LEFT};
    LOSS_CHECK(loss_route(second,sizeof(second)/sizeof(second[0]),"second")&&loss_pose(0,10,4,0)&&click(112,82)&&
        view.candidateMirrorOrdinal==14&&view.candidateMirrorPartyIndex==1&&view.world.party.championCount==2);
    /* The real F0280 candidate already owns its party-square source name.
     * C040 status must retain that identity, not catalog ordinal14's name. */
    char candidateName[16],committedName[16],expectedTitle[64],expectedDetail[128];
    LOSS_CHECK(F0628_CHAMPION_UnpackName_Compat(&view.world.party.champions[1],
        candidateName,sizeof(candidateName))>0);
    LOSS_CHECK(click(130,115)&&view.world.party.championCount==2&&!view.dm1InventoryChampionOrdinal);
    LOSS_CHECK(F0628_CHAMPION_UnpackName_Compat(&view.world.party.champions[1],
        committedName,sizeof(committedName))>0&&!strcmp(candidateName,committedName));
    snprintf(expectedTitle,sizeof(expectedTitle),"%s JOINS",committedName);
    snprintf(expectedDetail,sizeof(expectedDetail),"%s ADDED TO THE PARTY FROM THE SOURCE MIRROR RECORD",committedName);
    fprintf(stderr,"MONSTER_C040_IDENTITY sourceCandidate[%s] committed[%s] status[%s] detail[%s]\n",
        candidateName,committedName,view.inspectTitle,view.inspectDetail);
    LOSS_CHECK(!strcmp(view.inspectTitle,expectedTitle)&&!strcmp(view.inspectDetail,expectedDetail));
    static const M12_MenuInput back[]={M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_STRAFE_RIGHT,
        M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_UP};
    LOSS_CHECK(loss_route(back,sizeof(back)/sizeof(back[0]),"back")&&loss_pose(0,14,3,0));
    /* Public campaign route_to_scroll/first-descent: no pose or Thing override. */
    static const M12_MenuInput exitHall[]={M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_DOWN,M12_MENU_INPUT_DOWN};
    static const M12_MenuInput descent[]={M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_UP,
        M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_STRAFE_RIGHT,
        M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_RIGHT};
    LOSS_CHECK(loss_route(exitHall,sizeof(exitHall)/sizeof(exitHall[0]),"exitHall")&&loss_pose(0,4,15,0));
    /* Retain the public campaign's real wall-torch/UI setup before descent;
     * creature sight must not depend on a fabricated light value. */
    LOSS_CHECK(loss_input(M12_MENU_INPUT_UP)&&loss_input(M12_MENU_INPUT_TURN_LEFT)&&click(112,82)&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)==0x5463&&click(54,14)&&
        view.inventoryPanelActive&&view.dm1InventoryChampionOrdinal==1);
    int sx,sy,sw,sh;
    LOSS_CHECK(M11_GameView_GetV1InventorySourceSlotBoxZone(9,&sx,&sy,&sw,&sh)&&click(sx+sw/2,33+sy+sh/2)&&
        view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]==0x5463&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)==THING_NONE&&click(54,14)&&!view.inventoryPanelActive);
    LOSS_CHECK(loss_input(M12_MENU_INPUT_TURN_LEFT)&&loss_input(M12_MENU_INPUT_UP)&&
        loss_input(M12_MENU_INPUT_TURN_RIGHT)&&loss_input(M12_MENU_INPUT_TURN_RIGHT)&&loss_pose(0,4,15,0));
    LOSS_CHECK(loss_route(descent,sizeof(descent)/sizeof(descent[0]),"descent")&&click(167,81));
    for(int wait=0;wait<8;wait++) {
        (void)M11_GameView_AdvanceIdleTick(&view);
        LOSS_CHECK(!view.world.pc34NativeTimelineFault&&!view.world.partyDead);
    }
    LOSS_CHECK(loss_input(M12_MENU_INPUT_UP)&&loss_pose(1,6,1,2));
    int mx,my;LOSS_CHECK(original_mummy_owner(&mx,&my));
    const unsigned mummyHp=view.world.things->groups[169].health[0];
    LOSS_CHECK(!view.partyDead&&!view.world.partyDead&&!view.gameWon&&!view.world.gameWon&&
        !view.endgameCalledWithTrue&&!view.endgameRestartAllowed&&
        !view.candidateMirrorPanelActive&&!view.dm1InventoryChampionOrdinal&&
        !view.dm1V1MovementPipeline.commandQueue.count&&!view.dm1V1MovementPipeline.commandQueue.pendingClickPresent);
    LOSS_CHECK(!savePath||save_before_loss(savePath));
    memcpy(&lowHpBefore,&view.world,sizeof(lowHpBefore));memcpy(&lowHpExpected,&view.world,sizeof(lowHpExpected));
    for(int hero=0;hero<2;hero++)
        LOSS_CHECK(view.world.party.champions[hero].present&&view.world.party.champions[hero].hp.current>0);
    for(int hero=0;hero<2;hero++) {
        lowHpExpected.party.champions[hero].hp.current=1;
        view.world.party.champions[hero].hp.current=1;
    }
    LOSS_CHECK(!memcmp(&lowHpExpected,&view.world,sizeof(lowHpExpected)));
    fprintf(stderr,"MONSTER_LOSS_CURRENT_HP1_ASSIST count2 HP%u/%u->1/1 maxima%u/%u unchanged GT%u mummy169@%d,%d HP%u; NOT normal-resource proof\n",
        lowHpBefore.party.champions[0].hp.current,lowHpBefore.party.champions[1].hp.current,
        view.world.party.champions[0].hp.maximum,view.world.party.champions[1].hp.maximum,view.world.gameTick,mx,my,mummyHp);
    uint64_t cursor=0,dropped=0;DM1RuntimeEventReceipt_Compat old[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];
    (void)DM1_RuntimeEventReceiptsSince_Compat(&view.world,&cursor,old,DM1_RUNTIME_EVENT_RECEIPT_CAPACITY,&dropped);
    unsigned phases=0;
    /* GROUP.C F0209 C38 -> F0207 -> PROJEXPL.C F0230 -> CHAMPION.C
     * F0321/F0320. No direct F0322 or pending-damage call is used here. */
    for(;phases<512&&!view.world.partyDead;phases++) {
        LOSS_CHECK(original_mummy_owner(&mx,&my));
        const int c38Owner=current_mummy_c38(mx,my);
        LOSS_CHECK(c38Owner>=0);sawC38|=(unsigned)c38Owner;
        const uint32_t phaseTick=view.world.gameTick;
        (void)M11_GameView_AdvanceIdleTick(&view);
        LOSS_CHECK(view.world.partyDead?(view.world.gameTick==phaseTick||view.world.gameTick==phaseTick+1):
            view.world.gameTick==phaseTick+1);
        LOSS_CHECK(view.world.timeline.nowTick==view.world.gameTick);
        LOSS_CHECK(!view.world.pc34NativeTimelineFault&&original_mummy_owner(&mx,&my)&&
            view.world.things->groups[169].health[0]==mummyHp);
        LOSS_CHECK(consume_attack_receipts(&cursor,&attacks,&damages,&fatalMask,attackTick,attackDamage));
        for(int e=0;e<view.lastTickResult.emissionCount;e++)
            deadEmissions+=(view.lastTickResult.emissions[e].kind==EMIT_PARTY_DEAD);
    }
    fprintf(stderr,"MONSTER_LOSS owner169 type10 phases%u/512 C38seen%u attacks%u committedDamage%u fatalMask%u deadEmissions%u lossPhase%d\n",
        phases,sawC38,attacks,damages,fatalMask,deadEmissions,view.endgameF0444PresentationPhase);
    LOSS_CHECK(view.world.partyDead&&view.partyDead&&sawC38&&attacks&&damages>=2&&fatalMask==3&&deadEmissions==1&&
        !view.world.party.champions[0].hp.current&&!view.world.party.champions[1].hp.current&&
        view.endgameCalledWithTrue&&view.endgameF0444PresentationPhase==0&&view.endgameTheEndDelayRemainingTicks==240&&
        !view.dm1Pc34F0446Phase&&!view.gameWon&&!view.world.gameWon&&
        view.endgameRestartAllowed==(savePath!=NULL));
    /* Read the existing actual audio sink; do not substitute aggregate
     * audioEventCount for a source identity or install a success callback.
     * m11_pc34_source_sound_request(C00) routes this to the real PC34 SND3
     * sink, which records lastSoundIndex even for a headless output device. */
    fprintf(stderr,"MONSTER_LOSS_SCREAM sourceBridge%d owner%d initialized%d sinkIndex%d expected%d pendingC01%d; "
        "mode0 source-callsite verified, waveform/device completion UNVERIFIED\n",
        view.dm1Pc34SourceSoundBound,view.dm1Pc34SourceSoundRuntime.user==&view,
        view.audioState.initialized,view.audioState.lastSoundIndex,DM1_SND_SCREAM,view.dm1Pc34PendingSound.pendingSoundIndex);
    LOSS_CHECK(view.dm1Pc34SourceSoundBound&&view.dm1Pc34SourceSoundRuntime.user==&view&&
        view.dm1Pc34SourceSoundRuntime.request&&view.audioState.initialized&&view.audioState.lastSoundIndex==DM1_SND_SCREAM);
    LOSS_CHECK(savePath?restart_after_loss():present_actual_loss());result=0;
done:
    M11_GameView_Shutdown(&view);if(menuInitialized)M12_StartupMenu_Destroy(&menu);return result;
}
