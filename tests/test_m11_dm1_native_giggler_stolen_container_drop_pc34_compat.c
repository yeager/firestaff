/* Constructed M11 public input -> genuine F0195/C37/C38 -> F0193 -> F0300.
 * No original media, direct service invocation, timer injection or RNG repair.
 * The English source profile is explicitly declared cold, not a boot claim. */
#include "m11_game_view.h"
#include "dm1_v1_throw_shoot_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_pc34_door_square_native_timeline.h"
#include "dm1_v1_combat_pc34_compat.h"
#include "firestaff/dm1/v1/G0492_pc34_compat.h"
static ResidentTpFixture f;
static M11_GameViewState view;
static struct DungeonWeapon_Compat weapon;
static struct DungeonContainer_Compat extraChest[2];
static unsigned char extraRawChest[16];
static unsigned char rawWeapon[4],framebuffer[320*200];
static int stolen_slot_paid_kill(void)
{
    struct TickResult_Compat result;
    int x,y,w,h,weight=0;
    unsigned short thing=(unsigned short)(THING_TYPE_WEAPON<<10);
    RT_CHECK(rt_init(&f,0));
    /* Same cold plain corridor as the genuine native C38 source fixture. */
    f.things.teleporterCount=f.things.thingCounts[1]=f.dungeon.header.thingCounts[1]=0;
    f.heads[0]=THING_TYPE_GROUP<<10;
    f.squares[0][4]=(DUNGEON_ELEMENT_CORRIDOR<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    f.groups[0].creatureType=2;f.groups[0].count=0;f.groups[0].health[0]=1;
    f.groups[0].cells=255;f.groups[0].direction=DIR_NORTH;
    f.maps[0].allowedCreatureTypes[0]=2;rt_group_raw(&f,0);
    f.world.party.mapX=1;f.world.party.mapY=0;f.world.party.direction=DIR_SOUTH;
    f.world.party.championCount=1;
    f.world.party.activeChampionIndex=0; /* Cold one-person source leader. */
    for(int hero=0;hero<CHAMPION_MAX_PARTY;hero++)F0600_CHAMPION_InitEmpty_Compat(&f.world.party.champions[hero]);
    struct ChampionState_Compat *hero=&f.world.party.champions[0];
    hero->present=1;hero->hp.current=hero->hp.maximum=200;
    hero->stamina.current=hero->stamina.maximum=400;
    hero->food=hero->water=1500;hero->cell=2;hero->direction=DIR_SOUTH;
    for(int stat=0;stat<CHAMPION_ATTR_COUNT;stat++)hero->attributes[stat]=hero->attributeMaximums[stat]=30;
    hero->attributes[CHAMPION_ATTR_DEXTERITY]=0;
    hero->inventory[CHAMPION_SLOT_ACTION_HAND]=thing;
    memset(&weapon,0,sizeof(weapon));memset(rawWeapon,0,sizeof(rawWeapon));
    weapon.next=THING_ENDOFLIST;weapon.type=2;
    weapon.cursed=1;weapon.lit=1;weapon.chargeCount=4;
    rt_word(rawWeapon,THING_ENDOFLIST);rt_word(rawWeapon+2,0x9102);
    f.things.weapons=&weapon;f.things.weaponCount=f.things.thingCounts[5]=f.dungeon.header.thingCounts[5]=1;
    f.things.rawThingData[5]=rawWeapon;
    /* Cold second allocated object is deliberately container INDEX1.
     * INDEX0 is free; its payload at+4 is not INDEX1.Next at+8. */
    memset(extraChest,0,sizeof(extraChest));memset(extraRawChest,0,sizeof(extraRawChest));
    extraChest[0].next=THING_NONE;extraChest[0].slot=THING_ENDOFLIST;
    extraChest[1].next=extraChest[1].slot=THING_ENDOFLIST;
    rt_word(extraRawChest,THING_NONE);rt_word(extraRawChest+2,THING_ENDOFLIST);
    rt_word(extraRawChest+8,THING_ENDOFLIST);rt_word(extraRawChest+10,THING_ENDOFLIST);
    f.things.containers=extraChest;f.things.containerCount=f.things.thingCounts[9]=f.dungeon.header.thingCounts[9]=2;
    f.things.rawThingData[9]=extraRawChest;
    hero->inventory[CHAMPION_SLOT_BACKPACK_1]=(9<<10)|1;
    RT_CHECK(dm1_v1_dungeon_get_object_weight_f0140_pc34(&f.things,thing,&weight));
    RT_CHECK(weight>=0&&weight<=50); /* Literal DEX0 load penalty stays0. */
    int containerWeight=0;
    RT_CHECK(dm1_v1_dungeon_get_object_weight_f0140_pc34(&f.things,(9<<10)|1,&containerWeight));
    hero->load=(unsigned short)(weight+containerWeight);
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
    f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT]=0;
    f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM]=0;
    f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM]=100;
    /* Source-derived edge vector:15 prefix samples ->6175f1b9, then
     * DEX3/percentage97/counter7: emptyREADY followed by ACTION theft.
     * Seed2 instead checks emptyREADY only; no runtime seed search. */
    f.world.masterRng.seed=0;
    M11_GameView_Init(&view);
    view.active=1;view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;
    strcpy(view.sourceId,"dm1");strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
    view.world=f.world;view.world.ownsDungeon=0;
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&view.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&view.world.timeline,100,32));
    memset(&result,0,sizeof(result));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&view.world,&result)==1);
    RT_CHECK(view.world.things->groups[0].cells==255&&f.rawGroups[5]==0);
    RT_CHECK(M11_GameView_GetV1ActionIconCellZone(0,&x,&y,&w,&h));
    RT_CHECK(M11_GameView_HandlePointerButton(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED);
    (void)M11_GameView_HandlePointerButtonRelease(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT);
    RT_CHECK(M11_GameView_GetActingChampionOrdinal(&view)==1);
    RT_CHECK(view.world.gameTick==100);
    unsigned short hp=view.world.party.champions[0].hp.current;
    for(int phase=0;phase<8&&view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]!=THING_NONE;phase++){
        RT_CHECK(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED);
        RT_CHECK(!view.world.pc34NativeTimelineFault);
    }
    fprintf(stderr,"M11_GIGGLER_UI leader%d GT%u fault%d hand%04x Slot%04x load%u acting%d chest%04x luckCurrent%u luckMax%u torch%d\n",view.world.party.activeChampionIndex,view.world.gameTick,view.world.pc34NativeTimelineFault,view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND],f.groups[0].slot,view.world.party.champions[0].load,M11_GameView_GetActingChampionOrdinal(&view),view.v1OpenChestThing,view.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT],view.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM],weapon.lit);
    RT_CHECK(view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE);
    RT_CHECK((f.groups[0].slot&0x3fff)==thing&&view.world.party.champions[0].load==containerWeight);
    RT_CHECK(view.world.party.champions[0].hp.current==hp);
    RT_CHECK(weapon.next==THING_ENDOFLIST&&rt_read(rawWeapon)==THING_ENDOFLIST);
    /* Re-equip through public inventory pointers. Slot rectangles are viewport-relative;
     * existing dm1heal_click_slot adds the source viewport origin Y=33. */
    RT_CHECK(M11_GameView_HandleInput(&view,M12_MENU_INPUT_INVENTORY_TOGGLE)!=M11_GAME_INPUT_IGNORED);
    RT_CHECK(view.inventoryPanelActive);
    int sourceBox=M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(CHAMPION_SLOT_BACKPACK_1);
    RT_CHECK(M11_GameView_GetV1InventorySourceSlotBoxZone(sourceBox,&x,&y,&w,&h));
    RT_CHECK(M11_GameView_HandlePointerButton(&view,x+w/2,33+y+h/2,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED);
    (void)M11_GameView_HandlePointerButtonRelease(&view,x+w/2,33+y+h/2,M11_DM1_MOUSE_MASK_LEFT);
    RT_CHECK(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)==((9<<10)|1));
    sourceBox=M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(CHAMPION_SLOT_ACTION_HAND);
    RT_CHECK(M11_GameView_GetV1InventorySourceSlotBoxZone(sourceBox,&x,&y,&w,&h));
    RT_CHECK(M11_GameView_HandlePointerButton(&view,x+w/2,33+y+h/2,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED);
    (void)M11_GameView_HandlePointerButtonRelease(&view,x+w/2,33+y+h/2,M11_DM1_MOUSE_MASK_LEFT);
    RT_CHECK(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)==THING_NONE&&
        view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]==((9<<10)|1));
    RT_CHECK(M11_GameView_HandleInput(&view,M12_MENU_INPUT_INVENTORY_TOGGLE)!=M11_GAME_INPUT_IGNORED);
#ifdef DM1_V1_TYPED_COMMAND_METADATA_PC34_COMPAT
    /* COMMAND.C F0380:2118-2129 consumes one older canonical release
     * before C011. Accepted close is not permission to overtake C254. */
    RT_CHECK(M11_GameView_UsesDm1SourceCommandQueue(&view));
    RT_CHECK(view.dm1V1MovementPipeline.commandQueue.count==2&&
        view.dm1V1MovementPipeline.commandQueue.commands[0].command==254&&
        view.dm1V1MovementPipeline.commandQueue.commands[1].command==11);
    static struct GameWorld_Compat closeWorld;
    unsigned char closeGroups[sizeof(f.groups)],closeRawGroups[sizeof(f.rawGroups)];
    unsigned char closeChests[sizeof(extraChest)],closeRawChests[sizeof(extraRawChest)];
    closeWorld=view.world;
    memcpy(closeGroups,f.groups,sizeof(closeGroups));
    memcpy(closeRawGroups,f.rawGroups,sizeof(closeRawGroups));
    memcpy(closeChests,extraChest,sizeof(closeChests));
    memcpy(closeRawChests,extraRawChest,sizeof(closeRawChests));
    /* Exactly two public polls for the two proven pending source posts;
     * no Idle, phase advance, unknown drain or enlarged gameplay budget. */
    for(int closePoll=0;closePoll<2;closePoll++){
        RT_CHECK(M11_GameView_PollDm1SourceCommands(&view)!=M11_GAME_INPUT_IGNORED);
        if(closePoll==0){
            RT_CHECK(view.dm1V1MovementPipeline.commandQueue.count==1&&
                view.dm1V1MovementPipeline.commandQueue.commands[0].command==11&&
                view.inventoryPanelActive&&!view.v1InventoryDragActive&&
                view.v1OpenChestThing==((9<<10)|1));
        }else{
            RT_CHECK(view.dm1V1MovementPipeline.commandQueue.count==0&&
                !view.inventoryPanelActive&&!view.dm1InventoryChampionOrdinal&&
                !view.v1InventoryDragActive&&view.v1OpenChestThing==THING_NONE);
        }
        RT_CHECK(view.world.gameTick==closeWorld.gameTick&&
            view.world.timeline.nowTick==closeWorld.timeline.nowTick&&
            view.world.masterRng.seed==closeWorld.masterRng.seed&&
            !view.world.pc34NativeTimelineFault&&
            !memcmp(&view.world.timeline,&closeWorld.timeline,sizeof(view.world.timeline))&&
            !memcmp(f.groups,closeGroups,sizeof(closeGroups))&&
            !memcmp(f.rawGroups,closeRawGroups,sizeof(closeRawGroups))&&
            !memcmp(extraChest,closeChests,sizeof(closeChests))&&
            !memcmp(extraRawChest,closeRawChests,sizeof(closeRawChests))&&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)==THING_NONE&&
            view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]==((9<<10)|1));
        for(int closeHero=0;closeHero<view.world.party.championCount;closeHero++)
            RT_CHECK(view.world.party.champions[closeHero].hp.current==
                closeWorld.party.champions[closeHero].hp.current);
    }
#endif
    RT_CHECK(!view.inventoryPanelActive);
    for(int phase=0;phase<128&&view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]!=THING_NONE;phase++){
        RT_CHECK(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED);
        RT_CHECK(!view.world.pc34NativeTimelineFault);
    }
    fprintf(stderr,"SECOND_THEFT GT%u Slot%04x weaponNext%04x container1Next%04x hand%04x\n",
        view.world.gameTick,f.groups[0].slot,weapon.next,extraChest[1].next,
        view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]);
    RT_CHECK(view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE&&
        (f.groups[0].slot&0x3fff)==thing&&(weapon.next&0x3fff)==((9<<10)|1)&&
        rt_read(rawWeapon)==weapon.next&&extraChest[1].next==THING_ENDOFLIST&&
        rt_read(extraRawChest+8)==THING_ENDOFLIST&&view.world.party.champions[0].load==0);
    RT_CHECK(f.groups[0].health[0]==1&&rt_read(f.rawGroups+6)==1&&
        rt_read(f.rawGroups+2)==f.groups[0].slot);
    RT_CHECK(rt_group_owners(&f,0,1,1)==1);
    /* Declared bounded ordinary contacts; every miss/cooldown is paid.
     * No HP, Slot, pose, timer or RNG repair after F0195. */
    uint64_t cursor=0,dropped=0;
    DM1RuntimeEventReceipt_Compat receipts[32];
    int actualAttacks=0;
    int paid=0,killed=0;
    for(int attempt=0;attempt<16&&!killed;attempt++) {
        for(int wait=0;wait<256&&view.actionDisabledTicks[0];wait++) {
            RT_CHECK(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED);
            RT_CHECK(!view.world.pc34NativeTimelineFault);
        }
        RT_CHECK(!view.actionDisabledTicks[0]&&f.groups[0].health[0]==1&&
            rt_group_owners(&f,0,1,1)==1);
        unsigned char actions[3];int row=-1,factor=-1;
        RT_CHECK(M11_GameView_GetV1ActionIconCellZone(0,&x,&y,&w,&h));
        RT_CHECK(M11_GameView_HandlePointerButton(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED);
        (void)M11_GameView_HandlePointerButtonRelease(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT);
        RT_CHECK(M11_GameView_GetActingActionIndices(&view,actions));
        for(int i=0;i<3;i++)if(dm1_v1_action_is_melee_contact_f0407_pc34(actions[i])&&
            dm1_v1_graphic560_action_damage_factor_get_pc34(actions[i])>factor){
            row=i;factor=dm1_v1_graphic560_action_damage_factor_get_pc34(actions[i]);
        }
        RT_CHECK(row>=0&&M11_GameView_GetV1ActionMenuRowZone(row,&x,&y,&w,&h));
        int stamina=view.world.party.champions[0].stamina.current;
        M11_GameInputResult rc=M11_GameView_HandlePointerButton(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT);
        (void)M11_GameView_HandlePointerButtonRelease(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT);
        fprintf(stderr,"STOLEN_KILL attempt%d rc%d GT%u fault%d hp%u next%04x Slot%04x rawSlot%04x weaponNext%04x\n",
            attempt,rc,view.world.gameTick,view.world.pc34NativeTimelineFault,
            f.groups[0].health[0],f.groups[0].next,f.groups[0].slot,rt_read(f.rawGroups+2),weapon.next);
        RT_CHECK(!view.world.pc34NativeTimelineFault&&view.world.party.champions[0].stamina.current<stamina);
        size_t receiptCount=DM1_RuntimeEventReceiptsSince_Compat(&view.world,&cursor,receipts,32,&dropped);
        RT_CHECK(!dropped);
        for(size_t i=0;i<receiptCount;i++)if(receipts[i].kind==DM1_RUNTIME_EVENT_PLAYER_ATTACK){
            ++actualAttacks;
            RT_CHECK(receipts[i].championIndex==0&&receipts[i].groupIndex==0&&
                receipts[i].creatureType==2&&receipts[i].hpBefore==1&&
                receipts[i].hpAfter==f.groups[0].health[0]);
        }
        ++paid;killed=f.groups[0].health[0]==0;
    }
    RT_CHECK(paid>0&&killed&&f.groups[0].next==THING_NONE&&rt_read(f.rawGroups)==THING_NONE);
    RT_CHECK(actualAttacks==paid);
    int floorOwners=0,containerOwners=0;
    for(int slot=0;slot<f.things.squareFirstThingCount;slot++) {
        unsigned short node=f.heads[slot];
        for(int bound=0;node!=THING_NONE&&node!=THING_ENDOFLIST&&bound<32;bound++) {
            if((node&0x3fff)==thing)++floorOwners;
            if((node&0x3fff)==((9<<10)|1))++containerOwners;
            const unsigned char *raw=dm1_v1_dungeon_get_thing_data_pc34(&f.things,node);
            RT_CHECK(raw);node=(unsigned short)rt_read(raw);
        }
    }
    RT_CHECK(floorOwners==1&&containerOwners==1&&extraChest[1].next==rt_read(extraRawChest+8)&&weapon.next==rt_read(rawWeapon)&&
        view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE);
    RT_CHECK(view.dm1Pc34GigglerInventoryRuntime.user==&view);
    M11_GameView_Draw(&view,framebuffer,320,200);
    M11_Audio_Shutdown(&view.audioState);
    return 1;
}
int main(void)
{
    if(!stolen_slot_paid_kill())return 1;
    puts("PASS genuine stolen Slot -> paid M11 killed-all -> unique floor owner");
    return 0;
}
