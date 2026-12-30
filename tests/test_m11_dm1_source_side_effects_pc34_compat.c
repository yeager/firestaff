/* Constructed PC34 English profile, no original media: M11 controls that
 * change a champion slot, the party square or a floor object must keep every
 * effect of the ReDMCSB function they stand for.
 *   CHAMPION.C F0299-F0302 (status hands, inventory, drop key, attack menu)
 *   MENU.C F0407:1548-1561 + MOVESENS.C F0267 + GAMELOOP.C:58-63 (rope)
 *   CLIKMENU.C F0364/F0365 (stairs key)
 *   CLIKVIEW.C F0377:404,452-512 (illusory wall), F0373:99-116 (pickup) */
#include "m11_game_view.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_champion_status_layout_pc34_compat.h"
#include "dm1_v1_resident_tp_fixture.h"
static ResidentTpFixture f;
static M11_GameViewState view;
static struct DungeonWeapon_Compat weapons[2];
static unsigned char rawWeapons[8];
enum { STAFF = THING_TYPE_WEAPON << 10, TORCH = (THING_TYPE_WEAPON << 10) | 1 };

static int nativeTimeline=1;
static int start(void)
{
    struct TickResult_Compat result;
    int type;
    RT_CHECK(rt_init(&f,0));
    f.things.teleporterCount=f.things.thingCounts[1]=f.dungeon.header.thingCounts[1]=0;
    memset(f.columns,0,sizeof(f.columns));
    f.heads[0]=THING_NONE;
    memset(f.squares[0],DUNGEON_ELEMENT_CORRIDOR<<5,9);
    f.maps[1].level=1;
    f.groups[0].creatureType=10;f.groups[0].count=0;f.groups[0].cells=255;
    f.maps[0].allowedCreatureTypes[0]=f.maps[1].allowedCreatureTypes[0]=10;
    rt_group_raw(&f,0);
    f.world.creatureAICount=f.world.pc34ActiveGroupSourceCount=0;
    f.world.pc34ActiveGroupHistory[0].valid=0;
    memset(weapons,0,sizeof(weapons));memset(rawWeapons,0,sizeof(rawWeapons));
    weapons[0].next=weapons[1].next=THING_ENDOFLIST;
    f.things.weapons=weapons;
    f.things.weaponCount=f.things.thingCounts[5]=f.dungeon.header.thingCounts[5]=2;
    f.things.rawThingData[5]=rawWeapons;
    rt_word(rawWeapons,THING_ENDOFLIST);rt_word(rawWeapons+4,THING_ENDOFLIST);
    /* C061: a staff worth +4 maximum mana in the action hand (F0299). */
    for(type=0;type<46;type++) {
        weapons[0].type=(unsigned char)type;rawWeapons[2]=(unsigned char)type;
        if(dm1_v1_dungeon_get_object_icon_index_pc34(&f.things,STAFF,0)==61)break;
    }
    RT_CHECK(type<46);
    weapons[1].type=2;weapons[1].chargeCount=4;rt_word(rawWeapons+6,0x1002);
    RT_CHECK(dm1_v1_dungeon_get_object_icon_index_pc34(&f.things,TORCH,0)==4);
    f.world.party.mapX=1;f.world.party.mapY=1;f.world.party.direction=0;
    f.world.party.championCount=1;f.world.party.activeChampionIndex=0;
    for(int i=0;i<CHAMPION_MAX_PARTY;i++)F0600_CHAMPION_InitEmpty_Compat(&f.world.party.champions[i]);
    {
        struct ChampionState_Compat *hero=&f.world.party.champions[0];
        hero->present=1;hero->hp.current=hero->hp.maximum=200;
        hero->stamina.current=hero->stamina.maximum=400;
        hero->mana.current=5;hero->mana.maximum=20;
        hero->food=hero->water=1500;
        for(int i=0;i<CHAMPION_ATTR_COUNT;i++)hero->attributes[i]=hero->attributeMaximums[i]=40;
    }
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
    f.world.lifecycle.champions[0].maxMana=20;
    f.world.masterRng.seed=1;
    M11_GameView_Init(&view);
    view.active=1;view.sourceKind=M11_GAME_SOURCE_DIRECT_DUNGEON;
    strcpy(view.sourceId,"dm1");strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
    view.world=f.world;view.world.ownsDungeon=0;
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&view.world));
    if(nativeTimeline)RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&view.world.timeline,100,32));
    memset(&result,0,sizeof(result));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&view.world,&result)==0);
    return 1;
}
static int click(int x,int y)
{
    int r=M11_GameView_HandlePointerButton(&view,x,y,M11_DM1_MOUSE_MASK_LEFT);
    (void)M11_GameView_HandlePointerButtonRelease(&view,x,y,M11_DM1_MOUSE_MASK_LEFT);
    /* The host loop polls the source command queue once per frame. */
    for(int frame=0;frame<4;frame++)(void)M11_GameView_PollDm1SourceCommands(&view);
    return r;
}
static int status_action_hand(void)
{
    return click(24+8,10+8); /* C212, champion 0. */
}
static int hold(unsigned short thing)
{return DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(&view,thing);}
#define HERO view.world.party.champions[0]
#define LEADER DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)

static int status_hands(void)
{
    int x,y,w,h;
    RT_CHECK(start()&&hold(STAFF));
    (void)status_action_hand();
    RT_CHECK(HERO.inventory[CHAMPION_SLOT_ACTION_HAND]==STAFF&&LEADER==THING_NONE);
    RT_CHECK(HERO.mana.maximum==24&&view.world.lifecycle.champions[0].maxMana==24);
    /* The attack menu belongs to the staff: taking it away closes the menu. */
    RT_CHECK(M11_GameView_GetV1ActionIconCellZone(0,&x,&y,&w,&h));
    (void)click(x+w/2,y+h/2);
    RT_CHECK(M11_GameView_GetActingChampionOrdinal(&view)==1);
    (void)status_action_hand();
    RT_CHECK(HERO.inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE&&LEADER==STAFF);
    RT_CHECK(HERO.mana.maximum==20&&view.world.lifecycle.champions[0].maxMana==20);
    RT_CHECK(M11_GameView_GetActingChampionOrdinal(&view)==0);
    /* A torch lights in the hand and goes out when it leaves it. */
    DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(&view);
    RT_CHECK(hold(TORCH));
    (void)status_action_hand();
    RT_CHECK(HERO.inventory[CHAMPION_SLOT_ACTION_HAND]==TORCH&&weapons[1].lit&&(rawWeapons[7]&0x80));
    /* Exchange: old modifiers off, new ones on, in one click. */
    RT_CHECK(hold(STAFF));
    (void)status_action_hand();
    RT_CHECK(HERO.inventory[CHAMPION_SLOT_ACTION_HAND]==STAFF&&LEADER==TORCH);
    RT_CHECK(!weapons[1].lit&&!(rawWeapons[7]&0x80)&&HERO.mana.maximum==24);
    return 1;
}
static int drop_key(void)
{
    RT_CHECK(start()&&hold(STAFF));
    (void)status_action_hand();
    RT_CHECK(HERO.mana.maximum==24);
    RT_CHECK(M11_GameView_DropItem(&view));
    RT_CHECK(HERO.inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE);
    RT_CHECK(HERO.mana.maximum==20&&view.world.lifecycle.champions[0].maxMana==20);
    return 1;
}
static int rope(int creatureOnLanding)
{
    int landing=1*3+0; /* map 1 (1,0), below the pit north of the party */
    RT_CHECK(start());
    /* map 0 (1,0): open pit. */
    f.squares[0][landing]=(DUNGEON_ELEMENT_PIT<<5)|0x08 /* open */;
    if(creatureOnLanding) {
        f.squares[1][landing]|=DUNGEON_SQUARE_MASK_THING_LIST;
        f.columns[5]=1;
    } else {
        f.squares[1][2*3+2]|=DUNGEON_SQUARE_MASK_THING_LIST;
    }
    f.heads[0]=THING_TYPE_GROUP<<10;
    RT_CHECK(view.world.creatureAICount==0);
    RT_CHECK(M11_GameView_TriggerNonMeleeActionByIndex(&view,0,DM1_ACTION_CLIMB_DOWN));
    RT_CHECK(!view.world.pc34NativeTimelineFault);
    RT_CHECK(view.world.party.mapIndex==1&&view.world.partyMapIndex==1);
    RT_CHECK(view.world.newPartyMapIndex==-1);
    RT_CHECK(view.world.party.mapX==1&&view.world.party.mapY==0);
    RT_CHECK(HERO.hp.current==200); /* the rope prevents fall damage */
    if(creatureOnLanding) {
        /* F0267:813-816 removes the group under the arriving party. */
        RT_CHECK(rt_group_owners(&f,1,1,0)==0&&view.world.creatureAICount==0);
    } else {
        /* F0003/F0195: the new level's creatures wake up. */
        RT_CHECK(rt_group_owners(&f,1,2,2)==1&&view.world.creatureAICount==1);
    }
    return 1;
}
/* CLIKMENU.C F0365:167-170: turning on stairs takes them. The host stairs
 * key must leave the same world as that source command. */
static int stairs(M12_MenuInput input,struct PartyState_Compat *party,
    unsigned *tick,int *scents,uint32_t *hash)
{
    RT_CHECK(start());
    f.squares[0][1*3+1]=DUNGEON_ELEMENT_STAIRS<<5;
    f.squares[1][1*3+1]=(DUNGEON_ELEMENT_STAIRS<<5)|4;
    f.squares[1][2*3+2]|=DUNGEON_SQUARE_MASK_THING_LIST;
    f.heads[0]=THING_TYPE_GROUP<<10;
    RT_CHECK(M11_GameView_HandleInput(&view,input)==M11_GAME_INPUT_REDRAW);
    RT_CHECK(!view.world.pc34NativeTimelineFault);
    RT_CHECK(view.world.party.mapIndex==1&&view.world.partyMapIndex==1&&
             view.world.newPartyMapIndex==-1&&view.world.creatureAICount==1);
    *party=view.world.party;*tick=view.world.gameTick;
    *scents=(int)view.world.pc34PartyScentReceiptFingerprint;*hash=0;
    RT_CHECK(F0891_ORCH_WorldHash_Compat(&view.world,hash));
    return 1;
}
static int stairs_key(void)
{
    struct PartyState_Compat key,turn;
    unsigned keyTick,turnTick;int keyScents,turnScents;uint32_t keyHash,turnHash;
    memset(&key,0,sizeof(key));memset(&turn,0,sizeof(turn));
    RT_CHECK(stairs(M12_MENU_INPUT_USE_STAIRS,&key,&keyTick,&keyScents,&keyHash));
    RT_CHECK(stairs(M12_MENU_INPUT_TURN_LEFT,&turn,&turnTick,&turnScents,&turnHash));
    RT_CHECK(keyTick==turnTick&&keyScents==turnScents&&keyHash==turnHash);
    RT_CHECK(key.direction==turn.direction&&key.mapX==turn.mapX&&key.mapY==turn.mapY);
    return 1;
}
static int illusory_wall(int imaginary)
{
    RT_CHECK(start()&&hold(TORCH));
    f.squares[0][1*3+0]=(unsigned char)((DUNGEON_ELEMENT_FAKEWALL<<5)|(imaginary?1:0));
    (void)click(100,80);
    if(imaginary) {
        RT_CHECK(LEADER==THING_NONE&&view.world.projectiles.count==1);
    } else {
        RT_CHECK(LEADER==TORCH&&view.world.projectiles.count==0);
    }
    return 1;
}
static int pickup(int creature,int sameCell)
{
    int north=1*3+0;
    unsigned short item;
    RT_CHECK(start());
    /* Near right cell of the front square; one creature there or beside it. */
    item=(unsigned short)(TORCH|(2<<14));
    f.squares[0][north]|=DUNGEON_SQUARE_MASK_THING_LIST;
    for(int i=2;i<7;i++)f.columns[i]=1;
    f.heads[0]=item;
    if(creature) {
        struct TickResult_Compat result;
        weapons[1].next=THING_TYPE_GROUP<<10;rt_word(rawWeapons+4,THING_TYPE_GROUP<<10);
        f.groups[0].cells=(unsigned char)(sameCell?2:3);rt_group_raw(&f,0);
        memset(&result,0,sizeof(result));
        RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&view.world,&result)==1);
    }
    RT_CHECK(M11_GameView_ProbeDm1RenderedPileGrab(&view,item,1,0)==!(creature&&sameCell));
    RT_CHECK((LEADER==THING_NONE)==(creature&&sameCell));
    return 1;
}
int main(void)
{
    int ok=1;
    ok&=status_hands();ok&=drop_key();
    ok&=rope(0);ok&=rope(1);
    nativeTimeline=0;ok&=rope(0);ok&=rope(1);nativeTimeline=1;
    ok&=stairs_key();
    ok&=illusory_wall(1);ok&=illusory_wall(0);
    ok&=pickup(0,0);ok&=pickup(1,0);ok&=pickup(1,1);
    M11_Audio_Shutdown(&view.audioState);
    if(!ok)return 1;
    puts("PASS DM1 status hands, drop key, rope descent, stairs key, illusory wall and pickup keep source effects");
    return 0;
}
