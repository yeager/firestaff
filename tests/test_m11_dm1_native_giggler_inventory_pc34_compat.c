/* Constructed M11 public input -> genuine F0195/C37/C38 -> F0193 -> F0300.
 * No original media, direct service invocation, timer injection or RNG repair.
 * The English source profile is explicitly declared cold, not a boot claim. */
#include "m11_game_view.h"
#include "dm1_v1_throw_shoot_pc34_compat.h"
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_pc34_door_square_native_timeline.h"
static ResidentTpFixture f;
static M11_GameViewState view;
static struct DungeonWeapon_Compat weapon;
static struct DungeonContainer_Compat chest;
static unsigned char rawWeapon[4],rawChest[8],framebuffer[320*200];
static int actual_ui_theft(int container)
{
    struct TickResult_Compat result;
    int x,y,w,h,weight=0;
    unsigned short thing=(unsigned short)((container?THING_TYPE_CONTAINER:THING_TYPE_WEAPON)<<10);
    RT_CHECK(rt_init(&f,0));
    /* Same cold plain corridor as the genuine native C38 source fixture. */
    f.things.teleporterCount=f.things.thingCounts[1]=f.dungeon.header.thingCounts[1]=0;
    f.heads[0]=THING_TYPE_GROUP<<10;
    f.squares[0][4]=(DUNGEON_ELEMENT_CORRIDOR<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    f.groups[0].creatureType=2;f.groups[0].count=0;
    f.groups[0].cells=255;f.groups[0].direction=DIR_NORTH;
    f.maps[0].allowedCreatureTypes[0]=2;rt_group_raw(&f,0);
    f.world.party.mapX=1;f.world.party.mapY=0;f.world.party.direction=0;
    f.world.party.championCount=1;
    f.world.party.activeChampionIndex=0; /* Cold one-person source leader. */
    for(int hero=0;hero<CHAMPION_MAX_PARTY;hero++)F0600_CHAMPION_InitEmpty_Compat(&f.world.party.champions[hero]);
    struct ChampionState_Compat *hero=&f.world.party.champions[0];
    hero->present=1;hero->hp.current=hero->hp.maximum=200;
    hero->stamina.current=hero->stamina.maximum=400;
    hero->food=hero->water=1500;hero->cell=0;
    for(int stat=0;stat<CHAMPION_ATTR_COUNT;stat++)hero->attributes[stat]=hero->attributeMaximums[stat]=30;
    hero->attributes[CHAMPION_ATTR_DEXTERITY]=0;
    hero->inventory[CHAMPION_SLOT_ACTION_HAND]=thing;
    memset(&weapon,0,sizeof(weapon));memset(&chest,0,sizeof(chest));
    memset(rawWeapon,0,sizeof(rawWeapon));memset(rawChest,0,sizeof(rawChest));
    if(container){
        chest.next=chest.slot=THING_ENDOFLIST;
        rt_word(rawChest,THING_ENDOFLIST);rt_word(rawChest+2,THING_ENDOFLIST);
        f.things.containers=&chest;f.things.containerCount=f.things.thingCounts[9]=f.dungeon.header.thingCounts[9]=1;
        f.things.rawThingData[9]=rawChest;
    }else{
        weapon.next=THING_ENDOFLIST;weapon.type=2;
        weapon.cursed=1;weapon.lit=1;weapon.chargeCount=4;
        rt_word(rawWeapon,THING_ENDOFLIST);rt_word(rawWeapon+2,0x9102);
        f.things.weapons=&weapon;f.things.weaponCount=f.things.thingCounts[5]=f.dungeon.header.thingCounts[5]=1;
        f.things.rawThingData[5]=rawWeapon;
    }
    RT_CHECK(dm1_v1_dungeon_get_object_weight_f0140_pc34(&f.things,thing,&weight));
    RT_CHECK(weight>=0&&weight<=50); /* Literal DEX0 load penalty stays0. */
    hero->load=(unsigned short)weight;
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
    f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT]=0;
    f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM]=0;
    f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM]=100;
    /* Source-derived edge vector:15 prefix samples ->6175f1b9, then
     * DEX3/percentage97/counter7: emptyREADY followed by ACTION theft.
     * Seed2 instead checks emptyREADY only; no runtime seed search. */
    f.world.masterRng.seed=0;
    M11_GameView_Init(&view);
    view.active=1;view.sourceKind=M11_GAME_SOURCE_DIRECT_DUNGEON;
    strcpy(view.sourceId,"dm1");strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
    view.world=f.world;view.world.ownsDungeon=0;
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&view.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&view.world.timeline,100,32));
    memset(&result,0,sizeof(result));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&view.world,&result)==1);
    RT_CHECK(view.world.things->groups[0].cells==255&&f.rawGroups[5]==0);
    if(container){
        RT_CHECK(M11_GameView_HandleInput(&view,M12_MENU_INPUT_INVENTORY_TOGGLE)!=M11_GAME_INPUT_IGNORED);
        M11_GameView_Draw(&view,framebuffer,320,200);
        RT_CHECK(view.inventoryPanelActive&&DM1_V1_M11Runtime_OpenActionHandChestPc34Compat(&view));
        RT_CHECK(view.v1OpenChestThing==thing&&view.v1OpenChestSlotsValid);
    }else{
        RT_CHECK(M11_GameView_GetV1ActionIconCellZone(0,&x,&y,&w,&h));
        RT_CHECK(M11_GameView_HandlePointerButton(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED);
        (void)M11_GameView_HandlePointerButtonRelease(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT);
        RT_CHECK(M11_GameView_GetActingChampionOrdinal(&view)==1);
    }
    RT_CHECK(view.world.gameTick==100);
    unsigned short hp=view.world.party.champions[0].hp.current;
    for(int phase=0;phase<8&&view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]!=THING_NONE;phase++){
        RT_CHECK(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED);
        RT_CHECK(!view.world.pc34NativeTimelineFault);
    }
    fprintf(stderr,"M11_GIGGLER_UI container%d leader%d GT%u fault%d hand%04x Slot%04x load%u acting%d chest%04x luckCurrent%u luckMax%u torch%d\n",container,view.world.party.activeChampionIndex,view.world.gameTick,view.world.pc34NativeTimelineFault,view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND],f.groups[0].slot,view.world.party.champions[0].load,M11_GameView_GetActingChampionOrdinal(&view),view.v1OpenChestThing,view.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT],view.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM],weapon.lit);
    RT_CHECK(view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE);
    RT_CHECK((f.groups[0].slot&0x3fff)==thing&&view.world.party.champions[0].load==0);
    RT_CHECK(view.world.party.champions[0].hp.current==hp);
    /* Frozen literal cold0 model: torch curse +3 precedes later Lucky;
     * plain chest follows all five unsuccessful Luck checks. */
    RT_CHECK(view.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT]==(container?10:9));
    if(container){
        RT_CHECK(view.v1OpenChestThing==THING_NONE&&!view.v1OpenChestSlotsValid);
        RT_CHECK(chest.next==THING_ENDOFLIST&&rt_read(rawChest)==THING_ENDOFLIST);
    }else{
        RT_CHECK(M11_GameView_GetActingChampionOrdinal(&view)==0);
        RT_CHECK(!weapon.lit&&!(rawWeapon[3]&0x80));
        RT_CHECK(view.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM]==103);
        RT_CHECK(view.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM]==3);
        RT_CHECK(weapon.next==THING_ENDOFLIST&&rt_read(rawWeapon)==THING_ENDOFLIST);
    }
    RT_CHECK(view.dm1Pc34GigglerInventoryRuntime.user==&view);
    M11_GameView_Draw(&view,framebuffer,320,200);
    M11_Audio_Shutdown(&view.audioState);
    return 1;
}
int main(void)
{
    if(!actual_ui_theft(0)||!actual_ui_theft(1))return 1;
    puts("PASS constructed M11 input native Giggler hand/modifier/menu/torch/chest removal");
    return 0;
}
