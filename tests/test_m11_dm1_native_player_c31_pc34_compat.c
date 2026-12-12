/* Constructed native player-melee routing proof; no private core include,
 * original media, seed search, exact damage or whole-world RNG oracle. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_combat_pc34_compat.h"
#include "dm1_v1_skill_experience_pc34_compat.h"
#include "dm1_skill_accumulator_policy.h"
#include "m11_game_view.h"
#include "firestaff/dm1/v1/G0492_pc34_compat.h"
static ResidentTpFixture f;
static M11_GameViewState view;
static struct DungeonWeapon_Compat weapon;
static unsigned char rawWeapon[4];
static int source_equal(const struct DM1_Event_V1 *a,const struct DM1_Event_V1 *b)
{
    return a->map_time==b->map_time&&a->type==b->type&&a->priority==b->priority&&
        a->b_mapX==b->b_mapX&&a->b_mapY==b->b_mapY&&
        a->c_cell==b->c_cell&&a->c_effect==b->c_effect;
}
static int player_c31_case(int frozen)
{
    struct TickResult_Compat boot={0};
    struct DM1CreatureInfo_Compat info;
    struct DM1_Event_V1 c37={0},source={0};
    struct TimelineEvent_Compat c37Payload={0},payload={0};
    DM1RuntimeEventReceipt_Compat receipts[16];
    DM1_WeaponInfo weaponInfo;
    uint64_t cursor=0,dropped=0;
    unsigned char actions[3];
    int ok=0,row=-1,c37Slot=-1,c31Count=0,attacks=0;
    RT_CHECK(rt_init(&f,0));
    /* Original DEFS creature10 is Mummy: ordinary material, single centered
     * formation255. All source declarations precede native admission. */
    f.groups[0].creatureType=10;f.groups[0].health[0]=1000;rt_group_raw(&f,0);
    f.maps[0].allowedCreatureTypes[0]=f.maps[1].allowedCreatureTypes[0]=10;
    f.world.party.mapX=1;f.world.party.mapY=0;f.world.party.direction=DIR_SOUTH;
    f.world.masterRng.seed=2;f.world.freezeLifeTicks=frozen?4:0;
    memset(&weapon,0,sizeof(weapon));weapon.next=THING_ENDOFLIST;weapon.type=8;
    rt_word(rawWeapon,weapon.next);rt_word(rawWeapon+2,weapon.type);
    f.things.weapons=&weapon;f.things.weaponCount=f.things.thingCounts[THING_TYPE_WEAPON]=1;
    f.dungeon.header.thingCounts[THING_TYPE_WEAPON]=1;f.things.rawThingData[THING_TYPE_WEAPON]=rawWeapon;
    struct ChampionState_Compat *hero=&f.world.party.champions[0];
    F0600_CHAMPION_InitEmpty_Compat(hero);hero->present=1;hero->cell=0;hero->direction=DIR_SOUTH;
    memcpy(hero->name,"TEST",5);hero->hp.current=hero->hp.maximum=500;
    hero->stamina.current=hero->stamina.maximum=500;hero->food=hero->water=1500;
    for(int stat=0;stat<CHAMPION_ATTR_COUNT;stat++)hero->attributes[stat]=hero->attributeMaximums[stat]=50;
    hero->inventory[CHAMPION_SLOT_ACTION_HAND]=THING_TYPE_WEAPON<<10;
    RT_CHECK(dm1_weapon_info_pc34(weapon.type,&weaponInfo));hero->load=weaponInfo.weight;
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
    f.world.lifecycle.champions[0].skills20[DM1_SKILL_IDX_FIGHTER].experience=500;
    f.world.lifecycle.champions[0].skills20[DM1_SKILL_IDX_SWING].experience=500;
    f.world.skillAccumulatorPolicy=DM1_SKILL_ACCUMULATOR_UNSIGNED_LATE;
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,8));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&boot)==1);
    RT_CHECK(f.rawGroups[5]==0&&f.groups[0].cells==255&&rt_ai_owners(&f)==1);
    RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world,10,&info));
    RT_CHECK(F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,0,&c37Slot,&c37,&c37Payload)&&
        c37.type==DM1_EVENT_UPDATE_BEHAVIOR_GROUP&&c37.map_time==DM1_MAP_TIME_MAKE(0,101));
    M11_GameView_Init(&view);view.active=1;view.world=f.world;view.world.ownsDungeon=0;
    view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");
    strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
#define C31_REQUIRE(c) do {if(!(c)){fprintf(stderr,"C31 frozen%d line%d T%u fault%d\n",frozen,__LINE__,view.world.gameTick,view.world.pc34NativeTimelineFault);goto cleanup;}}while(0)
    C31_REQUIRE(M11_GameView_SetActingChampion(&view,0)&&M11_GameView_GetActingActionIndices(&view,actions));
    for(int i=0;i<3;i++)if(actions[i]!=DM1_ACTION_BLOCK&&
        dm1_v1_graphic560_action_damage_factor_get_pc34(actions[i])>0){row=i;break;}
    C31_REQUIRE(row>=0);
    unsigned commandTick=view.world.gameTick;
    int stamina=view.world.party.champions[0].stamina.current;
    C31_REQUIRE(M11_GameView_TriggerActionRow(&view,row)&&!view.world.pc34NativeTimelineFault);
    C31_REQUIRE(view.world.party.champions[0].stamina.current<stamina&&
        f.groups[0].health[0]>0&&f.groups[0].health[0]<=1000&&
        rt_read(f.rawGroups+6)==f.groups[0].health[0]&&f.rawGroups[5]==0&&f.groups[0].cells==255&&
        view.world.creatureAICount==1&&view.world.pc34ActiveGroupSourceSlotValid[0]&&
        view.world.pc34ActiveGroupSourceSlot[0]==0&&
        rt_group_owners(&f,0,1,1)==1);
    size_t count=DM1_RuntimeEventReceiptsSince_Compat(&view.world,&cursor,receipts,16,&dropped);
    C31_REQUIRE(!dropped);
    for(size_t i=0;i<count;i++)if(receipts[i].kind==DM1_RUNTIME_EVENT_PLAYER_ATTACK){
        ++attacks;
        C31_REQUIRE(receipts[i].championIndex==0&&receipts[i].groupIndex==0&&receipts[i].creatureType==10&&
            receipts[i].hpBefore==1000&&receipts[i].hpAfter==f.groups[0].health[0]&&
            receipts[i].damage==1000-f.groups[0].health[0]);
    }
    C31_REQUIRE(attacks==1);
    C31_REQUIRE(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,c37Slot,&source,&payload)&&
        source_equal(&c37,&source)&&!memcmp(&c37Payload,&payload,sizeof(payload)));
    for(int first=0,slot=-1;F0732_TIMELINE_NativeNextSlot_Compat(
            &view.world.timeline,first,&slot,&source,&payload);first=slot+1){
        if(source.type!=DM1_EVENT_REACTION_PARTY_IS_ADJACENT)continue;
        ++c31Count;
        C31_REQUIRE(source.map_time==DM1_MAP_TIME_MAKE(0,commandTick+1)&&
            source.priority==255-info.movementTicks&&source.b_mapX==1&&source.b_mapY==1&&
            source.c_cell==0&&source.c_effect==0&&payload.kind==TIMELINE_EVENT_CREATURE_REACTION&&
            payload.aux0==0&&payload.aux1==10&&payload.aux2==DM1_EVENT_REACTION_PARTY_IS_ADJACENT&&
            payload.aux3==0&&(payload.aux4&TIMELINE_AUX4_SOURCE_PRIORITY_VALID));
    }
    C31_REQUIRE(c31Count==(frozen?0:1)&&F0729a_TIMELINE_ValidateNativePC34_Compat(&view.world.timeline));
    ok=1;
cleanup:
    M11_GameView_Shutdown(&view);
#undef C31_REQUIRE
    RT_CHECK(ok);return 1;
}
int main(void)
{
    if(!player_c31_case(0)||!player_c31_case(1))return 1;
    puts("PASS offered native M11 survivor melee C31 and frozen ordinary suppression");return 0;
}
