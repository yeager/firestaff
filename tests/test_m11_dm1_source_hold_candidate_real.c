/* Optional genuine catalog/Hall control. No fabricated C127/C040 receipt. */
#include "main_loop_m11.h"
#include "m11_game_view.h"
#include "memory_timeline_pc34_compat.h"
#include "m11_dm1_cli_source_ui_wait.h"
#include "menu_startup_m12.h"
#include "asset_find_by_hash.h"
#include "dm1_source_current_mouse_fixture.h"
#include "dm1_v1_raw_keyboard_pc34_compat.h"
#include "dm1_v1_inventory_consumables_pc34_compat.h"
#include "memory_movement_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
unsigned short G2157_;
unsigned char *G2159_puc_Bitmap_Source,*G2160_puc_Bitmap_Destination;
static M11_GameViewState view;
static M12_StartupMenuState menu;
static unsigned char frame[320*200];
#define CHECK(c) do{if(!(c)){fprintf(stderr,"candidate hold line%d count%d ordinal%d inv%d q%d GT%u\n",__LINE__,view.world.party.championCount,view.candidateMirrorOrdinal,view.dm1InventoryChampionOrdinal,view.dm1V1MovementPipeline.commandQueue.count,view.world.gameTick);goto done;}}while(0)
static int source_idle(void)
{
    /* Filtered and Modern games take input directly, without the queue. */
    if(view.presentationMode!=M12_PRESENTATION_V1_ORIGINAL) {
        M11_GameView_Draw(&view,frame,320,200);
        return view.active&&!view.world.pc34NativeTimelineFault&&
            !view.dm1V1MovementPipeline.commandQueue.count;
    }
    for(int n=0;n<64;n++) {
        M11_Dm1SourceUiWaitState observed;
        M11_GameView_Draw(&view,frame,320,200);
        if(!M11_GameView_ReadDm1SourceUiWaitState(&view,&observed))return 0;
        if(observed.sourceIdle)return 1;
        (void)M11_GameView_AdvanceIdleTick(&view);
        if(view.world.pc34NativeTimelineFault)return 0;
    }
    return 0;
}
static int click(int x,int y)
{
    dm1_test_current_mouse(&view,x,y,2);
    if(M11_GameView_HandlePointerButton(&view,x,y,2)==M11_GAME_INPUT_IGNORED)return 0;
    dm1_test_current_mouse(&view,x,y,0);
    (void)M11_GameView_HandlePointerButtonRelease(&view,x,y,2);
    return source_idle();
}
/* REVIVE.C F0280:296-350 takes real objects from the portrait square's
 * matching cell; F0282:786-804 unlinks those exact possessions at C040.
 * Select a remaining actual ration owner, not a hardcoded champion kit. */
static int food_mirror_owner(int *outX,int *outY,int *outD,int *outOrdinal,
    unsigned short *outFood,unsigned char payload[2])
{
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    const struct DungeonMapDesc_Compat *map=&view.world.dungeon->maps[0];
    if(view.world.party.mapIndex!=0||view.world.party.championCount!=2)return 0;
    for(int x=0;x<map->width;x++)for(int y=0;y<map->height;y++) {
        unsigned short sensor=F0511_DUNGEON_GetSquareFirstThing_Compat(view.world.dungeon,view.world.things,0,x,y);
        for(int guard=0;sensor!=THING_NONE&&sensor!=THING_ENDOFLIST&&guard<64;guard++) {
            if(THING_GET_TYPE(sensor)==THING_TYPE_SENSOR) {
                int si=(int)THING_GET_INDEX(sensor),cell=THING_GET_CELL(sensor);
                if(si<view.world.things->sensorCount&&view.world.things->sensors[si].sensorType==127) {
                    unsigned short item=F0511_DUNGEON_GetSquareFirstThing_Compat(view.world.dungeon,view.world.things,0,x,y);
                    for(int k=0;item!=THING_NONE&&item!=THING_ENDOFLIST&&k<64;k++) {
                        if(THING_GET_TYPE(item)==THING_TYPE_JUNK&&(int)THING_GET_CELL(item)==cell&&
                           dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(&view,item))>0) {
                            int ax=x+dx[cell],ay=y+dy[cell],index=(int)THING_GET_INDEX(item);
                            if(ax<0||ay<0||ax>=map->width||ay>=map->height||index>=view.world.things->junkCount||
                               !view.world.things->rawThingData[THING_TYPE_JUNK])return 0;
                            const unsigned char *raw=view.world.things->rawThingData[THING_TYPE_JUNK]+index*4;
                            if((raw[0]|((unsigned)raw[1]<<8))!=view.world.things->junks[index].next)return 0;
                            *outX=ax;*outY=ay;*outD=(cell+2)&3;
                            *outOrdinal=view.world.things->sensors[si].sensorData;*outFood=item;
                            memcpy(payload,raw+2,2);return 1;
                        }
                        item=F0512_DUNGEON_GetThingNext_Compat(view.world.things,item);
                    }
                }
            }
            sensor=F0512_DUNGEON_GetThingNext_Compat(view.world.things,sensor);
        }
    }
    return 0;
}
/* CLIKMENU.C F0366:180ff / COMMAND.C F0380:2094-2102: a passable
 * path is only a plan; every edge is offered through real M11 input and rechecked.
 * This is the existing campaign F0702 Hall BFS, not a pose/map override. */
static int walk_food_mirror(int tx,int ty,int td)
{
    enum {N=32*32*4};
    static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
    static const M12_MenuInput inputs[6]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,
        M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_LEFT};
    int queue[N],prev[N],via[N],route[N],head=0,tail=0,goal=-1,count=0;
    const struct DungeonMapDesc_Compat *map=&view.world.dungeon->maps[0];
    int w=map->width,h=map->height;
    if(view.world.party.mapIndex!=0||w<=0||h<=0||w>32||h>32)return 0;
#define FOOD_NODE(x,y,d) ((((y)*w+(x))<<2)|((d)&3))
    for(int i=0;i<N;i++)prev[i]=-2;
    int start=FOOD_NODE(view.world.party.mapX,view.world.party.mapY,view.world.party.direction);
    prev[start]=-1;queue[tail++]=start;
    while(head<tail) {
        int node=queue[head++],d=node&3,x=(node>>2)%w,y=(node>>2)/w;
        if(x==tx&&y==ty&&d==td){goal=node;break;}
        struct PartyState_Compat party;memcpy(&party,&view.world.party,sizeof(party));
        party.mapIndex=0;party.mapX=x;party.mapY=y;party.direction=d;
        for(int action=0;action<6;action++) {
            struct MovementResult_Compat result;
            if(!F0702_MOVEMENT_TryMove_Compat(view.world.dungeon,&party,moves[action],&result)||
               result.newMapIndex!=0||result.newMapX<0||result.newMapY<0||result.newMapX>=w||result.newMapY>=h)continue;
            int next=FOOD_NODE(result.newMapX,result.newMapY,result.newDirection);
            if(prev[next]!=-2)continue;
            prev[next]=node;via[next]=action;queue[tail++]=next;
        }
    }
    if(goal<0)return 0;
    while(prev[goal]>=0){route[count++]=via[goal];goal=prev[goal];}
    while(count>0) {
        const int action=route[--count];
        /* COMMAND.C F0380:2094-2102 retains a gated movement command.
         * Wait before offering this one, never treat accepted as completed. */
        for(int wait=0;wait<64&&view.world.disabledMovementTicks>0;wait++)
            (void)M11_GameView_AdvanceIdleTick(&view);
        struct MovementResult_Compat expected;
        if(view.world.disabledMovementTicks>0||view.world.pc34NativeTimelineFault||
           !F0702_MOVEMENT_TryMove_Compat(view.world.dungeon,&view.world.party,moves[action],&expected)||
           M11_GameView_HandleInput(&view,inputs[action])==M11_GAME_INPUT_IGNORED||!source_idle()||
           view.world.party.mapIndex!=expected.newMapIndex||view.world.party.mapX!=expected.newMapX||
           view.world.party.mapY!=expected.newMapY||view.world.party.direction!=expected.newDirection)return 0;
    }
#undef FOOD_NODE
    return view.world.party.mapIndex==0&&view.world.party.mapX==tx&&view.world.party.mapY==ty&&view.world.party.direction==td;
}
static int recruit_actual_food_owner(void)
{
    int x,y,d,ordinal;unsigned short ration;unsigned char payload[2];
    if(!food_mirror_owner(&x,&y,&d,&ordinal,&ration,payload)||
       !walk_food_mirror(x,y,d)||M11_GameView_GetFrontMirrorOrdinal(&view)!=ordinal||
       !click(112,82)||!view.candidateMirrorPanelActive||view.candidateMirrorOrdinal!=ordinal||
       view.candidateMirrorPartyIndex!=2||!click(130,115)||view.world.party.championCount!=3||
       view.candidateMirrorPanelActive||view.dm1InventoryChampionOrdinal)return 0;
    int carried=0;
    for(int hero=0;hero<view.world.party.championCount;hero++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)
        if(view.world.party.champions[hero].inventory[slot]==ration) {
            if(hero!=2)return 0;
            carried++;
        }
    const unsigned char *raw=view.world.things->rawThingData[THING_TYPE_JUNK]+THING_GET_INDEX(ration)*4;
    if(carried!=1||memcmp(payload,raw+2,2)||DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)!=THING_NONE)return 0;
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(view.world.dungeon,view.world.things,0,x+dx[d],y+dy[d]);
    int guard=0;
    while(t!=THING_NONE&&t!=THING_ENDOFLIST&&guard++<64) {
        if((t&0x3fff)==(ration&0x3fff))return 0;
        t=F0512_DUNGEON_GetThingNext_Compat(view.world.things,t);
    }
    if(guard>=64)return 0;
    fprintf(stderr,"GENUINE_FOOD_RECRUIT ordinal%d approach%d,%d,d%d ration%04x carrier2 GT%u\n",
        ordinal,x,y,d,ration,view.world.gameTick);
    return 1;
}
static DM1RawKeyboardPc34_Compat foodRaw;
static int food_raw_admit(void *user,const M11_GameViewState *owner)
{return user==&foodRaw && owner==&view;}
static void food_raw_discard(void *user,const M11_GameViewState *owner)
{(void)owner;DM1RawKeyboard_DiscardPc34(user);}
static int food_raw_take(void *user,const M11_GameViewState *owner,uint16_t *out)
{return food_raw_admit(user,owner)&&DM1RawKeyboard_TakePc34(user,out);}
static int food_raw_count(void *user,const M11_GameViewState *owner,unsigned *out)
{if(!out||!food_raw_admit(user,owner))return 0;*out=foodRaw.count;return 1;}
static int paid_food_raw_continuation(void)
{
    int hero=-1,slot=-1,amount=0;
    unsigned short food=THING_NONE;
    for(int h=0;h<view.world.party.championCount&&hero<0;h++)
        for(int n=0;n<CHAMPION_SLOT_COUNT;n++) {
            unsigned short t=view.world.party.champions[h].inventory[n];
            if(t==THING_NONE || THING_GET_TYPE(t)!=THING_TYPE_JUNK)continue;
            int gain=dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(&view,t));
            if(gain>0){hero=h;slot=n;food=t;amount=gain;break;}
        }
    if(hero<0){fprintf(stderr,"genuine food continuation: no carried ration in admitted Hall fixture\n");return 0;}
    if(M11_GameView_HandleInput(&view,(M12_MenuInput)(M12_MENU_INPUT_CHAMPION_1_INVENTORY+hero))==M11_GAME_INPUT_IGNORED || !source_idle())return 0;
    int x,y,w,h,box=M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(slot);
    if(!M11_GameView_GetV1InventorySourceSlotBoxZone(box,&x,&y,&w,&h)||!click(x+w/2,33+y+h/2)||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)!=food)return 0;
    if(!M11_GameView_BindI34EVgaFoodClock(&view,25175000u,359200u))return 0;
    DM1RawKeyboard_InitPc34(&foodRaw);
    memset(&view.dm1RawKeyboard,0,sizeof(view.dm1RawKeyboard));
    view.dm1RawKeyboard.user=&foodRaw;view.dm1RawKeyboard.take=food_raw_take;
    view.dm1RawKeyboard.count=food_raw_count;view.dm1RawKeyboard.admitDiscard=food_raw_admit;
    view.dm1RawKeyboard.discard=food_raw_discard;
    const uint32_t tick=view.world.gameTick;
    const int before=view.world.party.champions[hero].food;
    unsigned char *raw=view.world.things->rawThingData[THING_TYPE_JUNK]+THING_GET_INDEX(food)*4;
    unsigned char payload[2];memcpy(payload,raw+2,2);
    dm1_test_current_mouse(&view,64,54,2);
    if(M11_GameView_HandlePointerButton(&view,64,54,2)==M11_GAME_INPUT_IGNORED || !view.v1FoodCommandPending)return 0;
    if(!DM1RawKeyboard_UsbPc34(&foodRaw,30,1))return 0;
    dm1_test_current_mouse(&view,64,54,0);
    (void)M11_GameView_HandlePointerButtonRelease(&view,64,54,2);
    if(!M11_GameView_ServiceDm1RawKeyboard(&view)||foodRaw.count!=1)return 0;
    /* PANEL.C F0349:1926-1947 owns the complete paid animation. Actual
     * Draw plus public headless presentation acknowledgement, no F0261. */
    for(unsigned blank=0;blank<128&&view.v1FoodCommandPending;blank++) {
        M11_GameView_Draw(&view,frame,320,200);
        if(view.v1FoodAwaitingPresentation && !M11_GameView_AcknowledgeFoodPresentation(&view,view.v1FoodPresentationSerial))return 0;
        (void)M11_GameView_AdvanceFoodSourceVblank(&view);
    }
    int expected=before+amount;if(expected>2048)expected=2048;
    if(view.v1FoodCommandPending || view.world.gameTick!=tick || view.world.pc34NativeTimelineFault ||
       view.world.party.champions[hero].food!=expected ||
       DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)!=THING_NONE ||
       view.world.things->junks[THING_GET_INDEX(food)].next!=THING_NONE ||
       (raw[0]|((unsigned)raw[1]<<8))!=THING_NONE || memcmp(raw+2,payload,2))return 0;
    if(!M11_GameView_ServiceDm1RawKeyboard(&view)||foodRaw.count)return 0;
    struct Dm1V1QueuedCommandPc34Compat head;
    struct Dm1V1InputCommandQueuePc34Compat *q=&view.dm1V1MovementPipeline.commandQueue;
    if(q->count!=2 || !DM1_V1_InputCommandQueue_PeekPc34Compat(q,&head)||head.command!=254)return 0;
    (void)M11_GameView_PollDm1SourceCommands(&view);
    if(q->count!=1 || !DM1_V1_InputCommandQueue_PeekPc34Compat(q,&head)||head.command!=7||view.world.gameTick!=tick)return 0;
    (void)M11_GameView_PollDm1SourceCommands(&view);
    puts("PASS genuine paid-food continuation: retained C254 precedes older raw digit1/C7");return 1;
}
int main(void)
{
    const char *archive=getenv("FIRESTAFF_DM1_PC34_ARCHIVE");struct stat st;
    if(!archive||stat(archive,&st)){puts("SKIP authentic PC34 archive missing");return 77;}
    if(getenv("FIRESTAFF_TEST_DM1_NATIVE_BOOT")||getenv("FIRESTAFF_TEST_DM1_NATIVE_ASSISTED")||
       getenv("FIRESTAFF_TEST_DM1_NATIVE_FULL_CAMPAIGN"))return 2;
    int result=1,menuInitialized=0;
    M11_GameView_Init(&view);
    M12_StartupMenu_InitWithDataDir(&menu,archive,"dm1");menuInitialized=1;
    if(menu.view==M12_MENU_VIEW_MESSAGE)M12_StartupMenu_HandleInput(&menu,M12_MENU_INPUT_ACCEPT);
    int version=-1;
    for(size_t i=0;i<M12_AssetStatus_GetVersionCount("dm1");i++) {
        const M12_AssetVersionStatus *v=M12_AssetStatus_GetVersion(&menu.assetStatus,"dm1",i);
        if(v&&v->matched&&!strcmp(v->matchedMd5,"fa6b1aa29e191418713bf2cda93d962e")){version=(int)i;break;}
    }
    CHECK(version>=0);
    menu.gameOptions[0].versionIndex=version;
    menu.gameOptions[0].presentationModeIndex=M12_PRESENTATION_V1_ORIGINAL;
    CHECK(M11_PrepareDirectLaunchForGame(&menu,"dm1"));
    CHECK(M11_GameView_OpenSelectedMenuEntry(&view,&menu));
    CHECK(F0729_TIMELINE_IsNativePC34_Compat(&view.world.timeline));
    static const M12_MenuInput route[] = {
        M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_UP,
        M12_MENU_INPUT_UP, M12_MENU_INPUT_UP,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_UP,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_UP,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_TURN_RIGHT, M12_MENU_INPUT_TURN_RIGHT
    };

    CHECK(source_idle());
    for(size_t i=0;i<sizeof(route)/sizeof(route[0]);i++) {
        CHECK(M11_GameView_HandleInput(&view,route[i])!=M11_GAME_INPUT_IGNORED);
        CHECK(source_idle());
    }
    CHECK(click(112,83));
    CHECK(view.candidateMirrorPanelActive&&view.candidateMirrorOrdinal==5&&view.dm1InventoryChampionOrdinal==1);
    CHECK(click(130,115));
    CHECK(view.world.party.championCount==1&&!view.candidateMirrorPanelActive&&!view.dm1InventoryChampionOrdinal);
    static const M12_MenuInput second[]={M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_STRAFE_LEFT};
    for(size_t i=0;i<sizeof(second)/sizeof(second[0]);i++) {
        CHECK(M11_GameView_HandleInput(&view,second[i])!=M11_GAME_INPUT_IGNORED);
        CHECK(source_idle());
    }
    CHECK(click(112,82));
    CHECK(view.candidateMirrorPanelActive&&view.candidateMirrorOrdinal==14&&view.candidateMirrorPartyIndex==1&&
        view.world.party.championCount==2&&view.world.party.activeChampionIndex==0&&view.dm1InventoryChampionOrdinal==2);
    CHECK(view.world.party.champions[0].hp.maximum!=view.world.party.champions[1].hp.maximum);
    CHECK(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)==THING_NONE);
    dm1_test_current_mouse(&view,20,54,2);
    CHECK(dm1_test_eye_button(&view,20,54,2)!=M11_GAME_INPUT_IGNORED);
    char expected[80];
    const struct ChampionState_Compat *candidate=&view.world.party.champions[1];
    snprintf(expected,sizeof(expected),"HP %d/%d  STA %d/%d  MANA %d/%d",
        candidate->hp.current,candidate->hp.maximum,candidate->stamina.current,candidate->stamina.maximum,
        candidate->mana.current,candidate->mana.maximum);
    CHECK(view.v1ChampionStatsPanelActive&&!strncmp(view.inspectDetail,expected,strlen(expected))&&
        view.dm1NormalPanel==M11_DM1_PANEL_CANDIDATE);
    /* FOOD replaces only G0424; G2008 still belongs to this real C127. */
    CHECK(M11_GameView_HandlePointerButton(&view,64,54,2)!=M11_GAME_INPUT_IGNORED);
    CHECK(view.dm1PressingMouth&&view.dm1VisiblePanel==M11_DM1_PANEL_FOOD&&view.dm1InventoryChampionOrdinal==2);
    dm1_test_current_mouse(&view,64,54,0);
    (void)M11_GameView_HandlePointerButtonRelease(&view,64,54,2);
    CHECK(source_idle());
    CHECK(!view.v1EyePressActive&&!view.dm1PressingMouth&&view.candidateMirrorPanelActive&&
        view.dm1VisiblePanel==M11_DM1_PANEL_CANDIDATE&&view.dm1InventoryChampionOrdinal==2);
    CHECK(click(130,115));
    CHECK(!view.candidateMirrorPanelActive&&!view.dm1InventoryChampionOrdinal&&view.world.party.championCount==2);
    CHECK(recruit_actual_food_owner());
    CHECK(paid_food_raw_continuation());
    puts("PASS genuine second-candidate G0423/eye/FOOD/restoration control");result=0;
done:
    M11_GameView_Shutdown(&view);
    if(menuInitialized)M12_StartupMenu_Destroy(&menu);
    return result;
}
