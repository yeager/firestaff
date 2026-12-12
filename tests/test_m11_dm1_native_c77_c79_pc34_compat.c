/* Constructed native status owners. Public offered/rune input and real pops;
 * no original media, seed search, private core include or layout observer. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_pc34_c77_c79_native_timeline.h"
#include "dm1_v1_skill_experience_pc34_compat.h"
#include "dm1_v1_combat_pc34_compat.h"
#include "m11_game_view.h"
static ResidentTpFixture f;
static M11_GameViewState view;
static struct DungeonWeapon_Compat staff;
static unsigned char rawStaff[4];
static int setup(int capacity,int mana,int defense,int byteCount)
{
    RT_CHECK(rt_init(&f,0));
    f.tp.next=THING_ENDOFLIST;rt_word(f.rawTp,THING_ENDOFLIST);
    f.things.groupCount=f.things.thingCounts[4]=f.dungeon.header.thingCounts[4]=0;
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    f.world.party.mapX=f.world.party.mapY=0;f.world.party.championCount=1;
    f.world.party.activeChampionIndex=0;
    struct ChampionState_Compat *hero=&f.world.party.champions[0];
    F0600_CHAMPION_InitEmpty_Compat(hero);hero->present=1;hero->cell=0;
    memcpy(hero->name,"TEST",5);hero->hp.current=hero->hp.maximum=500;
    hero->stamina.current=hero->stamina.maximum=500;
    hero->mana.current=(uint16_t)mana;hero->mana.maximum=1000;hero->food=hero->water=1500;
    for(int stat=0;stat<CHAMPION_ATTR_COUNT;stat++)hero->attributes[stat]=hero->attributeMaximums[stat]=50;
    /* Original ObjectInfo weapon36→ActionSet29, MENU.C:121 offers33/34.
     * Raw source charges and required skills are declared before admission. */
    memset(&staff,0,sizeof(staff));staff.next=THING_ENDOFLIST;staff.type=36;staff.chargeCount=3;
    rt_word(rawStaff,staff.next);rt_word(rawStaff+2,36|(3<<10));
    f.things.weapons=&staff;f.things.weaponCount=f.things.thingCounts[5]=f.dungeon.header.thingCounts[5]=1;
    f.things.rawThingData[5]=rawStaff;hero->inventory[CHAMPION_SLOT_ACTION_HAND]=THING_TYPE_WEAPON<<10;
    DM1_WeaponInfo weapon;RT_CHECK(dm1_weapon_info_pc34(36,&weapon));hero->load=(uint16_t)weapon.weight;
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
    for(int skill=0;skill<20;skill++)f.world.lifecycle.champions[0].skills20[skill].experience=10000000;
    f.world.masterRng.seed=2;
    f.world.magic.spellShieldDefense=f.world.magic.fireShieldDefense=defense;
    f.world.lifecycle.status.partySpellShieldDefense=f.world.lifecycle.status.partyFireShieldDefense=(int16_t)defense;
    f.world.magic.event79CountFootprints=byteCount;f.world.lifecycle.status.footprintsCount=(uint16_t)byteCount;
    f.world.magic.magicFootprintsActive=byteCount!=0;
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,capacity));
    struct TickResult_Compat boot={0};
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&boot)==0);
    M11_GameView_Init(&view);view.active=1;view.world=f.world;view.world.ownsDungeon=0;
    view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");
    strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");return 1;
}
static int find(int type,struct DM1_Event_V1 *source,struct TimelineEvent_Compat *payload,int *physical)
{
    int count=0,slot;
    struct DM1_Event_V1 s;struct TimelineEvent_Compat e;
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&view.world.timeline,first,&slot,&s,&e);first=slot+1)
        if(s.type==type){count++;if(source)*source=s;if(payload)*payload=e;if(physical)*physical=slot;}
    return count;
}
#define REQUIRE(c) do {if(!(c)){fprintf(stderr,"C77-79 fail line%d T%u fault%d\n",__LINE__,view.world.gameTick,view.world.pc34NativeTimelineFault);goto done;}}while(0)
static int source_shape(int type,int defense,unsigned due)
{
    struct DM1_Event_V1 s={0};struct TimelineEvent_Compat e={0};int slot=-1;
    RT_CHECK(find(type,&s,&e,&slot)==1&&slot>=0&&s.priority==0&&s.map_time==DM1_MAP_TIME_MAKE(0,due));
    RT_CHECK(s.b_mapX==(unsigned char)defense&&s.b_mapY==(unsigned char)((unsigned)defense>>8)&&
        !s.c_cell&&!s.c_effect&&e.kind==TIMELINE_EVENT_STATUS_TIMEOUT&&e.aux0==type&&e.aux2==type&&
        e.aux1==defense&&!e.aux3&&!e.aux4&&!e.mapX&&!e.mapY&&!e.cell);
    return 1;
}
static int shield_action(int type,int mana,int old,int withProjectile,int expire)
{
    int ok=0,row=-1,projectileSlot=-1;unsigned char actions[3];
    struct DungeonProjectile_Compat typed;struct ProjectileList_Compat live;
    unsigned char raw[8];struct DM1_Event_V1 before={0},after={0};
    struct TimelineEvent_Compat beforePayload={0},afterPayload={0};
    RT_CHECK(setup(8,mana,old,0));
    if(withProjectile) {
        struct ProjectileCreateInput_Compat input={0};int slot=-1;
        input.category=PROJECTILE_CATEGORY_MAGICAL;input.subtype=PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
        input.ownerKind=PROJECTILE_OWNER_CHAMPION;input.ownerIndex=0;input.mapIndex=1;input.direction=1;input.cell=1;
        input.kineticEnergy=80;input.attack=40;input.stepEnergy=10;input.firstMoveGraceFlag=1;
        input.currentTick=100;input.associatedThing=0xff83;
        REQUIRE(F0212_ORCH_CreateSourceProjectile_Compat(&view.world,&input,&slot)&&slot==0);
        REQUIRE(find(DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS,&before,&beforePayload,&projectileSlot)==1);
        typed=f.c14;live=view.world.projectiles;memcpy(raw,f.rawC14,8);
    }
    REQUIRE(M11_GameView_SetActingChampion(&view,0)&&M11_GameView_GetActingActionIndices(&view,actions));
    for(int i=0;i<3;i++)if(actions[i]==(type==77?33:34))row=i;
    REQUIRE(row>=0);
    int performed=M11_GameView_TriggerActionRow(&view,row);
    REQUIRE(!view.world.pc34NativeTimelineFault&&performed==(mana>=4));
    REQUIRE(view.world.party.champions[0].mana.current==(mana>=4?mana-4:0));
    if(!mana) {
        REQUIRE(find(type,NULL,NULL,NULL)==0&&view.world.magic.spellShieldDefense==old&&view.world.magic.fireShieldDefense==old);
        ok=1;goto done;
    }
    unsigned ticks=mana<4?140:280;int delta=(int)(ticks>>5);if(old>50)delta>>=2;
    unsigned sum=((unsigned)old+(unsigned)delta)&65535u;
    int expected=sum>=32768u?(int)sum-65536:(int)sum;
    REQUIRE(source_shape(type,delta,100+ticks));
    REQUIRE((type==77?view.world.magic.spellShieldDefense:view.world.magic.fireShieldDefense)==expected&&
        (type==77?view.world.lifecycle.status.partySpellShieldDefense:view.world.lifecycle.status.partyFireShieldDefense)==expected);
    if(withProjectile) {
        REQUIRE(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,projectileSlot,&after,&afterPayload)&&
            !memcmp(&before,&after,sizeof(before))&&!memcmp(&beforePayload,&afterPayload,sizeof(beforePayload))&&
            !memcmp(&typed,&f.c14,sizeof(typed))&&!memcmp(&live,&view.world.projectiles,sizeof(live))&&!memcmp(raw,f.rawC14,8));
    }
    if(expire) {
        for(unsigned phases=0;phases<400&&view.world.gameTick<=100+ticks;phases++)
            REQUIRE(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED&&!view.world.pc34NativeTimelineFault);
        REQUIRE(view.world.gameTick==101+ticks&&find(type,NULL,NULL,NULL)==0&&
            (type==77?view.world.magic.spellShieldDefense:view.world.magic.fireShieldDefense)==old);
    }
    ok=1;
done:
    M11_GameView_Shutdown(&view);RT_CHECK(ok);return 1;
}
static int enter_spell(int type)
{
    if(!M11_GameView_OpenSpellPanel(&view)||!M11_GameView_EnterRune(&view,0))return 0;
    if(type==79)return M11_GameView_EnterRune(&view,0)&&M11_GameView_EnterRune(&view,4)&&M11_GameView_EnterRune(&view,1);
    return M11_GameView_EnterRune(&view,3)&&M11_GameView_EnterRune(&view,4)&&M11_GameView_EnterRune(&view,3);
}
static int rune_spell(int type,int oldCount,int full)
{
    int ok=0;
    struct DM1_Event_V1 before={0},after={0};struct TimelineEvent_Compat beforePayload={0},afterPayload={0};
    RT_CHECK(setup(full?1:8,1000,0,oldCount));
    if(full) {
        REQUIRE(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&view.world,0));
        REQUIRE(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,0,&before,&beforePayload));
    }
    REQUIRE(enter_spell(type));
    uint32_t packed;int table;struct SpellDefinition_Compat spell;
    REQUIRE(F0750_MAGIC_EncodeRuneSequence_Compat(&view.spellBuffer,&packed)&&
        F0752_MAGIC_LookupSpellInTable_Compat(packed,&table,&spell)&&
        spell.kind==C3_SPELL_KIND_OTHER_COMPAT&&spell.type==(type==79?6:8));
    int mana=view.world.party.champions[0].mana.current;
    if(full) {
        REQUIRE(!M11_GameView_CastSpell(&view)&&view.world.pc34NativeTimelineFault&&view.world.gameTick==100&&
            view.world.magic.event79CountFootprints==1&&view.world.lifecycle.status.footprintsCount==1&&
            view.world.magic.magicFootprintsActive&&view.world.party.champions[0].mana.current==mana&&
            find(79,NULL,NULL,NULL)==0&&F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,0,&after,&afterPayload)&&
            !memcmp(&before,&after,sizeof(before))&&!memcmp(&beforePayload,&afterPayload,sizeof(beforePayload)));
        ok=1;goto done;
    }
    REQUIRE(M11_GameView_CastSpell(&view)&&!view.world.pc34NativeTimelineFault);
    unsigned ticks=type==79?64:164;int delta=type==79?0:5;
    REQUIRE(source_shape(type,delta,100+ticks));
    if(type==79)REQUIRE(view.world.magic.event79CountFootprints==((oldCount+1)&255)&&
        view.world.lifecycle.status.footprintsCount==((oldCount+1)&255)&&
        view.world.magic.firstScentIndex==0&&view.world.magic.lastScentIndex==0);
    else REQUIRE(view.world.magic.fireShieldDefense==5&&view.world.lifecycle.status.partyFireShieldDefense==5);
    for(unsigned phases=0;phases<200&&view.world.gameTick<=100+ticks;phases++)
        REQUIRE(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED&&!view.world.pc34NativeTimelineFault);
    REQUIRE(view.world.gameTick==101+ticks&&find(type,NULL,NULL,NULL)==0);
    if(type==79)REQUIRE(view.world.magic.event79CountFootprints==oldCount&&view.world.lifecycle.status.footprintsCount==oldCount);
    else REQUIRE(view.world.magic.fireShieldDefense==0&&view.world.lifecycle.status.partyFireShieldDefense==0);
    ok=1;
done:
    M11_GameView_Shutdown(&view);RT_CHECK(ok);return 1;
}
static int shield_full_prefix(void)
{
    int ok=0,successful=1;struct DM1_Event_V1 before={0},after={0};
    struct TimelineEvent_Compat beforePayload={0},afterPayload={0};
    RT_CHECK(setup(1,2,0,0));
    REQUIRE(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&view.world,0)&&
        F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,0,&before,&beforePayload));
    REQUIRE(!DM1_PC34_C77C78CreateShield(&view.world,0,1,280,1,&successful)&&
        view.world.pc34NativeTimelineFault&&!successful&&!view.world.party.champions[0].mana.current&&
        view.world.magic.spellShieldDefense==4&&view.world.lifecycle.status.partySpellShieldDefense==4&&
        F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,0,&after,&afterPayload)&&
        !memcmp(&before,&after,sizeof(before))&&!memcmp(&beforePayload,&afterPayload,sizeof(beforePayload)));
    ok=1;
done:
    M11_GameView_Shutdown(&view);RT_CHECK(ok);return 1;
}
#undef REQUIRE
int main(void)
{
    if(!shield_action(77,10,0,1,0)||!shield_action(77,2,51,0,1)||
       !shield_action(78,10,32767,0,1)||!shield_action(77,0,0,0,0)||
       !rune_spell(78,0,0)||!rune_spell(79,0,0)||!rune_spell(79,255,0)||
       !rune_spell(79,0,1)||!shield_full_prefix())return 1;
    puts("PASS native C77/C78 offered shields and C78/C79 paid rune publication/expiry contracts");return 0;
}
