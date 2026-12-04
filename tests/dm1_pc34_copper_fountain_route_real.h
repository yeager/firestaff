/* Natural Copper/fontain continuation. CLIKVIEW.C F0377 fills before
 * F0372/F0275 wall sensing; PANEL.C F0349 selects inventory drink recipient.
 * No pose, statistics, AI, original Thing or RNG injection. */
#ifndef DM1_PC34_COPPER_FOUNTAIN_ROUTE_REAL_H
#define DM1_PC34_COPPER_FOUNTAIN_ROUTE_REAL_H
#include "dm1_v1_throw_shoot_pc34_compat.h"
#define COP_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Copper/fountain route: %s at %d:(%d,%d,d%d) tick%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}}while(0)
static int dm1copper_mummies(M11_GameViewState *s,unsigned char *fb)
{
    struct DungeonGroup_Compat *g=&s->world.things->groups[6];
    COP_REQUIRE(g->creatureType==10&&g->count==2&&g->health[0]>0&&key_owner_count(s,0x1006)==1,
        "the authentic three-creature Mummy6 remains alive and physically owned");
    int deaths=0;
    for(int turn=0;turn<256&&g->health[0];turn++) {
        COP_REQUIRE(dm1iron_party_alive(s),"party survives the actual corridor Mummy");
        for(int i=0;i<256&&s->actionDisabledTicks[1];i++)(void)M11_GameView_AdvanceIdleTick(s);
        int x=-1,y=-1;unsigned cells=0;int map=locate_group(s,6,&x,&y,&cells);
        struct ChampionState_Compat *actor=&s->world.party.champions[1];
        static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
        COP_REQUIRE(map==1&&dm1iron_actor_can_reach(s)&&actor->hp.current>0&&
            dm1_v1_dungeon_get_object_subtype_pc34(s->world.things,actor->inventory[CHAMPION_SLOT_ACTION_HAND])==13,
            "actual Mummy position and source-unblocked IAIDO retain the real Katana");
        int d=actor->direction&3;
        if(s->world.party.mapX+dx[d]!=x||s->world.party.mapY+dy[d]!=y) {
            COP_REQUIRE(dm1iron_approach_one_input(s,x,y),"follow the actual corridor Mummy through normal collision-aware input");
            continue;
        }
        int zx,zy,w,h;unsigned char actions[3];unsigned before=g->health[0];int beforeCount=g->count+1;
        COP_REQUIRE(M11_GameView_GetV1ActionIconCellZone(1,&zx,&zy,&w,&h)&&
            dm1heal_click(s,fb,zx+w/2,zy+h/2)&&M11_GameView_GetActingChampionOrdinal(s)==2&&
            M11_GameView_GetActingActionIndices(s,actions)&&actions[0]==DM1_ACTION_SLASH&&
            M11_GameView_GetV1ActionMenuRowZone(0,&zx,&zy,&w,&h)&&dm1heal_click(s,fb,zx+w/2,zy+h/2)&&
            s->actionDisabledTicks[1]>0,"normal action icon and row0 dispatch original Katana SLASH");
        fprintf(stderr,"actual corridor Mummy6 %d,%d cells%02x HP%u->%u tick%u\n",x,y,cells,before,g->health[0],s->world.gameTick);
        int afterCount=g->health[0]?g->count+1:0;
        COP_REQUIRE(afterCount==beforeCount||afterCount==beforeCount-1,"one real Katana action kills at most one original Mummy");
        deaths+=beforeCount-afterCount;
        idle(s,5);
    }
    COP_REQUIRE(deaths==3&&!g->health[0]&&g->next==THING_NONE&&key_owner_count(s,0x1006)==0&&
        dm1topaz_word(s->world.things->rawThingData[THING_TYPE_GROUP]+6*16)==THING_NONE&&dm1iron_party_alive(s),
        "the actual Mummy dies through ordinary actions and loses raw/typed physical ownership");
    return 1;
}

static int dm1_pc34_copper_fountain_route_real(M11_GameViewState *s,unsigned char *fb)
{
    unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
    COP_REQUIRE(pose(s,1,23,21,1)&&dm1iron_party_alive(s)&&chain_has(s,1,30,19,0x280a)&&
        dm1_v1_dungeon_get_object_subtype_pc34(s->world.things,0x280a)==6&&
        dm1_v1_dungeon_get_object_type_pc34(s->world.things,0x280a)==125&&key_owner_count(s,0x280a)==1,
        "resume original Gold57 endpoint with the genuine Copper subtype6/type125 on its floor");
    COP_REQUIRE(dm1copper_mummies(s,fb)&&dm1heal_walk(s,1,31,21,0)&&
        input(s,M12_MENU_INPUT_UP)&&pose(s,1,31,20,0)&&dm1heal_walk(s,1,30,20,0)&&
        dm1gold_pick_key(s,fb,30,19,0x280a,125)&&dm1gold_store_hand(s,fb),
        "follow three real Mummies and pick/stow the exact original Copper through floor/inventory UI");
    COP_REQUIRE(input(s,M12_MENU_INPUT_STRAFE_RIGHT)&&pose(s,1,31,20,0)&&
        dm1heal_walk(s,1,18,26,0),"party crosses creatures-only TP17 and walks the actual lower maze to the fountain");
    int copperSlot=-1,flaskSlot=-1;unsigned short flask=THING_NONE;
    for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
        unsigned short t=s->world.party.champions[1].inventory[slot];
        if(t!=THING_NONE&&(t&0x3fff)==0x280a)copperSlot=slot;
        t=s->world.party.champions[2].inventory[slot];
        if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_POTION&&s->world.things->potions[THING_GET_INDEX(t)].type==20){flask=t;flaskSlot=slot;}
    }
    unsigned char *sensorRaw=s->world.things->rawThingData[THING_TYPE_SENSOR]+10*8;unsigned char sensor[8];memcpy(sensor,sensorRaw,8);
    COP_REQUIRE(copperSlot>=0&&flaskSlot>=0&&key_owner_count(s,flask)==1&&chain_has(s,1,18,25,0x8c0a)&&
        s->world.things->sensors[10].sensorData==125&&!s->world.things->sensors[10].onceOnly&&
        (dm1gold_square(s,17,26)&7)==4&&dm1heal_open_inventory(s,fb,2)&&
        dm1heal_click_slot(s,fb,flaskSlot)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==flask&&dm1heal_close_inventory(s,fb,2),
        "the genuine reusable Copper fountain and existing WUUF flask retain their real source owners");
    unsigned char *raw=s->world.things->rawThingData[THING_TYPE_POTION]+THING_GET_INDEX(flask)*4;
    unsigned char power=raw[2],flag=raw[3]&0x80;int weightBefore=0,weightFull=0;
    int leader=s->world.party.activeChampionIndex;unsigned load=s->world.party.champions[leader].load;
    int x,y,w,h;uint32_t due=s->world.gameTick+1;
    COP_REQUIRE(dm1_v1_dungeon_get_object_weight_f0140_pc34(s->world.things,flask,&weightBefore)&&
        M11_GameView_GetD1CWallOrnamentZone(s,&x,&y,&w,&h)&&dm1gold_events(s,17,26,0,due)==0&&
        dm1heal_click(s,fb,x+w/2,33+y+h/2)&&s->world.things->potions[THING_GET_INDEX(flask)].type==15&&
        (raw[3]&0x7f)==15&&raw[2]==power&&(raw[3]&0x80)==flag&&
        DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(s)==163&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==flask&&key_owner_count(s,flask)==1&&
        dm1_v1_dungeon_get_object_weight_f0140_pc34(s->world.things,flask,&weightFull)&&
        s->world.party.champions[leader].load==load+weightFull-weightBefore&&
        dm1gold_events(s,17,26,0,due)==0&&memcmp(sensor,sensorRaw,8)==0&&key_owner_count(s,0x280a)==1,
        "actual fountain fills the same flask before nonmatching wall sensor; raw power/flags/load/cursor agree without Copper event");
    int recipient=-1;unsigned short water[3];
    for(int i=0;i<3;i++){water[i]=s->world.party.champions[i].water;if(recipient<0&&water[i]<2048)recipient=i;}
    COP_REQUIRE(recipient>=0&&dm1heal_open_inventory(s,fb,recipient),"select an actually living below-cap water recipient through original inventory UI");
    load=s->world.party.champions[leader].load;
    COP_REQUIRE(dm1heal_click(s,fb,64,54),"ordinary mouth input drinks the actual fountain-filled flask");
    int expected=water[recipient]+1600;if(expected>2048)expected=2048;
    for(int i=0;i<3;i++)COP_REQUIRE(s->world.party.champions[i].water==(i==recipient?expected:water[i]),"selected inventory recipient alone gains exact source water1600 capped2048");
    COP_REQUIRE(s->world.things->potions[THING_GET_INDEX(flask)].type==20&&(raw[3]&0x7f)==20&&raw[2]==power&&
        (raw[3]&0x80)==flag&&DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(s)==195&&
        s->world.party.champions[leader].load==load+weightBefore-weightFull&&key_owner_count(s,flask)==1&&
        dm1heal_open_inventory(s,fb,2)&&dm1heal_click_slot(s,fb,flaskSlot)&&s->world.party.champions[2].inventory[flaskSlot]==flask&&
        dm1heal_close_inventory(s,fb,2)&&dm1heal_open_inventory(s,fb,1)&&dm1heal_click_slot(s,fb,copperSlot)&&
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x280a&&dm1heal_close_inventory(s,fb,1),
        "same empty flask/raw/load/cursor returns to WUUF while original stored Copper is retrieved normally");
    COP_REQUIRE(dm1keyb_reusable_lock(s,fb,0x280a,125,10,18,25,17,26)&&dm1heal_walk(s,1,16,26,3)&&
        dm1iron_party_alive(s)&&key_owner_count(s,0x280a)==0&&key_owner_count(s,flask)==1&&
        s->world.party.champions[2].inventory[flaskSlot]==flask&&key_owner_count(s,katana)==1&&
        s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana,
        "exact original Copper consumes through reusable10 and real door17,26 is crossed with original party/flask/Katana intact");
    fprintf(stderr,"Copper/fountain endpoint map1=16,26,W tick%u HP=%u/%u/%u flask%04x recipient%d water%u->%u\n",s->world.gameTick,
        s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,flask,recipient,water[recipient],expected);
    return 1;
}
#undef COP_REQUIRE
#endif
