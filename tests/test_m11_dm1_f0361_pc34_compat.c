/* COMMAND.C F0361 controls through the admitted public M11 source consumer.
 * Reuse the unchanged cold native hold fixture; no rendered END is invented. */
#define main retained_source_hold_controls_main
#include "test_m11_dm1_source_mouth_wall_hold_pc34_compat.c"
#undef main
#include "dm1_v1_raw_keyboard_pc34_compat.h"
#include "dm1_v1_f0361_keyboard_pc34_compat.h"
#include "dm1_v1_skill_experience_pc34_compat.h"
#include "dm1_v1_movement_command_core_pc34_compat.h"
static DM1RawKeyboardPc34_Compat raw;
static int rawAdmitted;
static unsigned cuts;
static int dispatchAtCut,restAtCut;
static int32_t parryAtCut;
static int raw_admit(void *user,const M11_GameViewState *owner)
{
    return user==&raw && owner==&view && rawAdmitted;
}
static void raw_discard(void *user,const M11_GameViewState *owner)
{
    ++cuts;
    dispatchAtCut=owner->world.pc34NativeDispatchActive;
    restAtCut=owner->resting || owner->world.partyIsResting || owner->world.lifecycle.rest.isResting;
    parryAtCut=owner->world.lifecycle.champions[0].skills20[DM1_SKILL_IDX_PARRY].experience;
    DM1RawKeyboard_DiscardPc34(user);
}
static int raw_take(void *user,const M11_GameViewState *owner,uint16_t *out)
{
    return raw_admit(user,owner) && DM1RawKeyboard_TakePc34(user,out);
}
static int raw_count(void *user,const M11_GameViewState *owner,unsigned *out)
{
    if(!out || !raw_admit(user,owner))return 0;
    *out=raw.count;return 1;
}
static void raw_bind(void)
{
    DM1RawKeyboard_InitPc34(&raw);rawAdmitted=1;cuts=0;dispatchAtCut=restAtCut=0;parryAtCut=0;
    memset(&view.dm1RawKeyboard,0,sizeof(view.dm1RawKeyboard));
    view.dm1RawKeyboard.user=&raw;view.dm1RawKeyboard.take=raw_take;
    view.dm1RawKeyboard.count=raw_count;view.dm1RawKeyboard.admitDiscard=raw_admit;
    view.dm1RawKeyboard.discard=raw_discard;
}
static int exact_lists(void)
{
    static const unsigned movement[6]={0x4b,0x4c,0x4d,0x4f,0x50,0x51};
    static const int commands[6]={1,3,2,6,5,4};
    for(unsigned i=0;i<6;i++) {
        RT_CHECK(DM1F0361_CommandPc34(DM1_F0361_INTERFACE_PC34,movement[i])==commands[i]);
        RT_CHECK(!DM1F0361_CommandPc34(DM1_F0361_INVENTORY_PC34,movement[i]));
        RT_CHECK(!DM1F0361_CommandPc34(DM1_F0361_INTERFACE_PC34,0x100u|movement[i]));
    }
    RT_CHECK(DM1F0361_CommandPc34(DM1_F0361_INTERFACE_PC34,0x81f)==140);
    RT_CHECK(!DM1F0361_CommandPc34(DM1_F0361_INTERFACE_PC34,0x41f));
    RT_CHECK(DM1F0361_CommandPc34(DM1_F0361_REST_PC34,28)==146);
    RT_CHECK(DM1F0361_CommandPc34(DM1_F0361_FROZEN_PC34,1)==148);
    RT_CHECK(!DM1F0361_CommandPc34(DM1_F0361_NULL_PC34,28));
    RT_CHECK(DM1F0361_CommandPc34(DM1_F0361_RENAME_PC34,0x21e)==168);
    return 1;
}
static int eye_word_order(int keypad)
{
    int ok=0;
    if(!cold(1,0,0,0))return 0;
    raw_bind();
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(M11_GameView_HandlePointerButton(&view,20,54,2)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.dm1EyeDelayPending && cuts==2);
    REQUIRE(DM1RawKeyboard_UsbPc34(&raw,keypad?92:30,1));
    currentMouse.buttons=0;
    (void)M11_GameView_HandlePointerButtonRelease(&view,20,54,2);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==1 && raw.count==1);
    REQUIRE(M11_GameView_ServiceDm1RawKeyboard(&view) && raw.count==1);
    REQUIRE(complete_eye_delay());
    const uint32_t tick=view.world.gameTick,rng=view.world.masterRng.seed;
    REQUIRE(M11_GameView_ServiceDm1RawKeyboard(&view) && !raw.count);
    struct Dm1V1InputCommandQueuePc34Compat *q=&view.dm1V1MovementPipeline.commandQueue;
    struct Dm1V1QueuedCommandPc34Compat head;
    REQUIRE(q->count==(keypad?1:2));
    REQUIRE(DM1_V1_InputCommandQueue_PeekPc34Compat(q,&head)&&head.command==254);
    (void)M11_GameView_PollDm1SourceCommands(&view);
    REQUIRE(!view.v1EyePressActive && view.world.gameTick==tick && view.world.masterRng.seed==rng);
    if(!keypad)REQUIRE(DM1_V1_InputCommandQueue_PeekPc34Compat(q,&head)&&head.command==7);
    else REQUIRE(!q->count);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int five_regular_and_stale_owner(void)
{
    int ok=0;
    static struct GameWorld_Compat before;
    if(!cold(0,0,0,0))return 0;
    raw_bind();
    for(unsigned usb=30;usb<34;usb++)REQUIRE(DM1RawKeyboard_UsbPc34(&raw,usb,1));
    REQUIRE(DM1RawKeyboard_UsbPc34(&raw,41,1));
    REQUIRE(DM1RawKeyboard_UsbPc34(&raw,92,1));
    REQUIRE(M11_GameView_ServiceDm1RawKeyboard(&view));
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==5 && !raw.count);
    /* The sixth word is consumed, never retried into the reserved release slots. */
    rawAdmitted=0;memcpy(&before,&view.world,sizeof(before));
    (void)M11_GameView_PollDm1SourceCommands(&view);
    REQUIRE(!memcmp(&before,&view.world,sizeof(before)) &&
        view.dm1V1MovementPipeline.commandQueue.count==5 && !view.world.pc34NativeTimelineFault);
    REQUIRE(M11_GameView_Dm1RawKeyboardPending(&view));
    ok=1;
cleanup:rawAdmitted=1;view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int blocked_cut(void *user)
{
    raw_discard(user,&view);return 1;
}
static int blocked_step(void)
{
    int ok=0;
    struct Dm1V1MovementCommandCoreResultPc34Compat result;
    if(!cold(0,0,0,1))return 0;
    raw_bind();
    struct Dm1V1InputCommandQueuePc34Compat *q=&view.dm1V1MovementPipeline.commandQueue;
    REQUIRE(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(q,3,0,0));
    REQUIRE(DM1_V1_InputCommandQueue_EnqueueMouseCommandPc34Compat(q,254,64,54,0));
    REQUIRE(DM1RawKeyboard_UsbPc34(&raw,60,1));
    /* CLIKMENU.C F0367:318: a real wall result cuts raw ring before the
     * ordinary FIFO discard, retaining its already accepted release. */
    REQUIRE(DM1_V1_MovementCommandCore_ProcessOneWithSourceDiscardPc34Compat(q,
        &fixture.dungeon,&fixture.things,&view.world.party,THING_NONE,0,0,0,
        view.world.gameTick,0,NULL,blocked_cut,&raw,&result));
    REQUIRE(result.blockedByWallOrDoorDamageRequested && cuts==1 && !raw.count);
    REQUIRE(DM1RawKeyboard_UsbPc34(&raw,60,1) && !raw.count);
    struct Dm1V1QueuedCommandPc34Compat head;
    REQUIRE(q->count==1 && DM1_V1_InputCommandQueue_PeekPc34Compat(q,&head)&&head.command==254);
    REQUIRE(view.world.party.mapX==0 && view.world.party.mapY==2 && !view.world.pc34NativeTimelineFault);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
/* GROUP.C F0195/F0209 produces genuine C37 then C38; PROJEXPL.C
 * F0230:1346-1350 calls F0314 before PARRY. No EVENT is injected/retimed. */
static int native_wake(void)
{
    int ok=0;
    struct TickResult_Compat boot={0};
    REQUIRE(rt_init(&fixture,0));
    fixture.things.teleporterCount=fixture.things.thingCounts[1]=fixture.dungeon.header.thingCounts[1]=0;
    fixture.heads[0]=THING_TYPE_GROUP<<10;
    fixture.squares[0][4]=(DUNGEON_ELEMENT_CORRIDOR<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    fixture.groups[0].creatureType=12;fixture.groups[0].count=0;
    fixture.groups[0].cells=255;fixture.groups[0].direction=DIR_NORTH;
    fixture.maps[0].allowedCreatureTypes[0]=12;fixture.maps[0].difficulty=1;rt_group_raw(&fixture,0);
    fixture.world.party.mapX=1;fixture.world.party.mapY=0;fixture.world.party.championCount=1;
    fixture.world.party.activeChampionIndex=0;
    struct ChampionState_Compat *hero=&fixture.world.party.champions[0];
    hero->present=1;hero->cell=0;
    hero->hp.current=hero->hp.maximum=200;hero->stamina.current=hero->stamina.maximum=400;
    hero->food=hero->water=1500;hero->load=0;
    for(int n=0;n<CHAMPION_ATTR_COUNT;n++)hero->attributes[n]=hero->attributeMaximums[n]=30;
    REQUIRE(F0859_LIFECYCLE_Init_Compat(&fixture.world.lifecycle,&fixture.world.party));
    fixture.world.partyIsResting=fixture.world.lifecycle.rest.isResting=1;
    fixture.world.masterRng.seed=2;
    REQUIRE(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&fixture.world));
    REQUIRE(F0730_TIMELINE_InitNativePC34_Compat(&fixture.world.timeline,100,32));
    REQUIRE(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&fixture.world,&boot)==1);
    M11_GameView_Init(&view);view.active=1;memcpy(&view.world,&fixture.world,sizeof(view.world));
    view.world.ownsDungeon=0;view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;
    strcpy(view.sourceId,"dm1");strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
    view.presentationMode=M12_PRESENTATION_V1_ORIGINAL;view.resting=1;
    DM1_V1_VBlankTiming_ConfigurePc34(&view.vblankTiming);raw_bind();
    const int32_t parryBefore=view.world.lifecycle.champions[0].skills20[DM1_SKILL_IDX_PARRY].experience;
    for(unsigned phase=0;phase<3;phase++) {
        (void)M11_GameView_AdvanceIdleTick(&view);
        REQUIRE(view.world.gameTick==101u+phase && !view.world.pc34NativeTimelineFault);
    }
    REQUIRE(cuts==1 && dispatchAtCut && !restAtCut && parryAtCut==parryBefore);
    REQUIRE(!view.resting && !view.world.partyIsResting && !view.world.lifecycle.rest.isResting);
    REQUIRE(view.world.lifecycle.champions[0].skills20[DM1_SKILL_IDX_PARRY].experience>parryBefore);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int pending_between_words(int leftUp)
{
    int ok=0;
    if(!cold(0,0,0,0))return 0;
    raw_bind();
    struct Dm1V1InputCommandQueuePc34Compat *q=&view.dm1V1MovementPipeline.commandQueue;
    q->locked=1;
    REQUIRE(DM1_V1_InputCommandQueue_StorePendingMousePc34Compat(q,64,54,leftUp?DM1_V1_BUTTON_LEFT_UP:0,NULL));
    q->locked=0;
    REQUIRE(DM1RawKeyboard_UsbPc34(&raw,30,1)&&DM1RawKeyboard_UsbPc34(&raw,31,1));
    const uint32_t tick=view.world.gameTick,rng=view.world.masterRng.seed;
    REQUIRE(M11_GameView_ServiceDm1RawKeyboard(&view));
    REQUIRE(!q->pendingClickPresent && !raw.count && q->commands[0].command==7);
    if(leftUp)REQUIRE(q->count==3 && q->commands[1].command==254 && q->commands[2].command==8);
    else REQUIRE(q->count==2 && q->commands[1].command==8);
    REQUIRE(view.world.gameTick==tick&&view.world.masterRng.seed==rng&&!view.world.pc34NativeTimelineFault);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int public_blocked_and_empty(void)
{
    int ok=0;
    if(!cold(0,0,0,1))return 0;
    raw_bind();
    REQUIRE(!view.dm1RawKeyboard.cut && view.dm1RawKeyboard.discard);
    REQUIRE(DM1RawKeyboard_UsbPc34(&raw,60,1));
    (void)M11_GameView_HandleInput(&view,M12_MENU_INPUT_UP);
    REQUIRE(cuts==1 && !raw.count && view.world.party.mapX==0 && view.world.party.mapY==2 && !view.world.pc34NativeTimelineFault);
    REQUIRE(DM1RawKeyboard_UsbPc34(&raw,60,1)&&!raw.count);
    const uint32_t tick=view.world.gameTick;
    (void)M11_GameView_AdvanceIdleTick(&view);
    REQUIRE(view.world.gameTick==tick+1 && !view.world.pc34NativeTimelineFault);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int death_host_adapter(void)
{
    int ok=0;
    if(!admitted_view_options_with_leader(M12_PRESENTATION_V1_ORIGINAL,
        M11_GAME_SOURCE_BUILTIN_CATALOG,1,0,0,DIR_NORTH,4,0,0,0,0))return 0;
    raw_bind();
    REQUIRE(!M11_GameView_Dm1RawKeyboardSourceMode(&view) && !M11_GameView_Dm1RawKeyboardOwnsInput(&view));
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_BACK)==M11_GAME_INPUT_RETURN_TO_MENU);
    REQUIRE(!raw.count && !view.world.pc34NativeTimelineFault);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
int main(void)
{
    return pending_between_words(1) && pending_between_words(0) && public_blocked_and_empty() && death_host_adapter() && exact_lists() && eye_word_order(0) && eye_word_order(1) &&
        five_regular_and_stale_owner() && blocked_step() && native_wake() && retained_source_hold_controls_main()==0 ? 0:1;
}
