/* Natural AND55 continuation. MOVESENS.C F0267 scope1 excludes party,
 * scope0 admits ordinary objects; F0276/F0272 queues original CLEAR56.
 * No pose, Thing, statistic, AI or RNG injection. */
#ifndef DM1_PC34_OBJECT_GOLD_ROUTE_REAL_H
#define DM1_PC34_OBJECT_GOLD_ROUTE_REAL_H
#define OBJ_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Object/Gold route: %s at %d:(%d,%d,d%d) tick%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}}while(0)
static int dm1_pc34_object_gold_route_real(M11_GameViewState *s,unsigned char *fb)
{
    unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
    OBJ_REQUIRE(pose(s,1,18,20,2)&&dm1iron_party_alive(s)&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
        "resume the genuinely crossed AND55 door with an empty real mouse hand");
    const struct DungeonTeleporter_Compat tp18=s->world.things->teleporters[18],tp16=s->world.things->teleporters[16];
    const struct DungeonSensor_Compat pad=s->world.things->sensors[56];
    unsigned char portalPayload[4],padPayload[6];
    unsigned char *portalRaw=s->world.things->rawThingData[THING_TYPE_TELEPORTER]+16*6;
    unsigned char *padRaw=s->world.things->rawThingData[THING_TYPE_SENSOR]+56*8;
    memcpy(portalPayload,portalRaw+2,4);memcpy(padPayload,padRaw+2,6);
    /* Keep the actually crossed AND-door side when a genuine owned Slice
     * is already available. Chasing another drop can leave that real gate
     * behind after live creatures change its floor-sensor inputs. */
    int hasSlice=0;
    for(int i=CHAMPION_SLOT_BACKPACK_1;i<=CHAMPION_SLOT_BACKPACK_17;i++) {
        unsigned short t=s->world.party.champions[1].inventory[i];
        if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_JUNK&&
            s->world.things->junks[THING_GET_INDEX(t)].type==33&&key_owner_count(s,t)==1)hasSlice=1;
    }
    if(!hasSlice)OBJ_REQUIRE(dm1hold_collect_food(s,fb)&&dm1heal_walk(s,1,18,20,2),
        "recover genuine food only when no owned Slice is available and really return to the AND-door side");
    OBJ_REQUIRE(chain_has(s,1,18,21,0x0412)&&tp18.scope==1&&tp18.targetMapX==19&&tp18.targetMapY==21&&
        !dm1iron_group_on_square(s,18,21)&&input(s,M12_MENU_INPUT_UP)&&pose(s,1,18,21,2),
        "ordinary party enters the actual creatures-only TP18 without teleporting");
    OBJ_REQUIRE(dm1heal_walk(s,1,12,16,1),
        "walk the real western corridor and retain genuine food for the object portal");
    OBJ_REQUIRE(chain_has(s,1,13,16,0x0410)&&tp16.scope==0&&tp16.targetMapIndex==1&&
        tp16.targetMapX==14&&tp16.targetMapY==14&&!tp16.absoluteRotation&&!tp16.rotation&&
        chain_has(s,1,14,14,0x0c38)&&pad.sensorType==1&&pad.effect==1&&!pad.onceOnly&&pad.value==1&&
        pad.targetMapX==13&&pad.targetMapY==15&&(dm1gold_square(s,13,15)&8)&&chain_has(s,1,13,14,0x2817),
        "unchanged scope0 portal and original C001/CLEAR56 own the actually open pit and original Gold");
    int slot=-1;unsigned short weight=THING_NONE;
    for(int i=CHAMPION_SLOT_BACKPACK_1;i<=CHAMPION_SLOT_BACKPACK_17;i++) {
        unsigned short t=s->world.party.champions[1].inventory[i];
        if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_JUNK&&s->world.things->junks[THING_GET_INDEX(t)].type==33){slot=i;weight=t;break;}
    }
    OBJ_REQUIRE(slot>=0&&key_owner_count(s,weight)==1&&dm1heal_open_inventory(s,fb,1)&&
        dm1heal_click_slot(s,fb,slot)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==weight&&
        dm1heal_close_inventory(s,fb,1),"retrieve one actual owned food Slice through inventory UI, preserving Katana");
    unsigned char *raw=s->world.things->rawThingData[THING_TYPE_JUNK]+THING_GET_INDEX(weight)*4;
    unsigned char payload[2];memcpy(payload,raw+2,2);
    uint32_t tick=s->world.gameTick,due=tick+1;
    OBJ_REQUIRE(dm1gold_events(s,13,15,1,due)==0&&dm1heal_click(s,fb,120,133)&&
        s->world.gameTick==tick+1&&pose(s,1,12,16,1)&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
        !chain_has(s,1,13,16,weight)&&chain_has(s,1,14,14,weight)&&key_owner_count(s,weight)==1&&
        dm1topaz_word(raw)==s->world.things->junks[THING_GET_INDEX(weight)].next&&memcmp(payload,raw+2,2)==0&&
        memcmp(portalPayload,portalRaw+2,4)==0&&memcmp(padPayload,padRaw+2,6)==0&&
        dm1gold_events(s,13,15,1,due)==1,
        "ordinary front-floor food drop traverses real scope0, preserves raw/typed unique owner and queues exact delay1 CLEAR56");
    idle(s,5);
    OBJ_REQUIRE(!(dm1gold_square(s,13,15)&8)&&chain_has(s,1,14,14,weight)&&key_owner_count(s,weight)==1&&
        input(s,M12_MENU_INPUT_UP)&&pose(s,1,13,16,1),
        "actual delayed CLEAR closes the pit; party enters scope0 square without being transported");
    OBJ_REQUIRE(dm1heal_walk(s,1,13,15,0)&&dm1gold_pick_key(s,fb,13,14,0x2817,184)&&
        input(s,M12_MENU_INPUT_DOWN)&&pose(s,1,13,16,0)&&dm1heal_walk(s,1,12,16,1),
        "actually cross the closed original pit, pick original Gold from its real pile and return through ordinary input");
    OBJ_REQUIRE(dm1heal_walk(s,1,18,22,0)&&input(s,M12_MENU_INPUT_UP)&&pose(s,1,18,21,0)&&
        dm1heal_walk(s,1,21,21,2)&&dm1keyb_reusable_lock(s,fb,0x2817,184,57,21,22,22,21)&&
        dm1heal_walk(s,1,23,21,1),
        "walk the existing corridor, consume that Gold through reusable57 and actually cross door22,21");
    OBJ_REQUIRE(pose(s,1,23,21,1)&&dm1iron_party_alive(s)&&key_owner_count(s,0x2817)==0&&
        key_owner_count(s,weight)==1&&chain_has(s,1,14,14,weight)&&key_owner_count(s,katana)==1&&
        s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&!(dm1gold_square(s,13,15)&8),
        "original party and Katana survive Gold passage while real food stays uniquely owned on the destination pad");
    fprintf(stderr,"Object/Gold endpoint map1=23,21,E tick%u HP=%u/%u/%u foodWeight%04x owners%d\n",s->world.gameTick,
        s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,weight,key_owner_count(s,weight));
    return 1;
}
#undef OBJ_REQUIRE
#endif
