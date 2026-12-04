/* Natural continuation after the three-pad puzzle. MOVESENS.C F0267
 * gates corporeal party transport by scope bit2. GROUP.C F0191 compacts
 * surviving creature slots; F0186 drops possessions for each actual death.
 * C004 sensor43 is reusable (not OnceOnly). No runtime-state injection. */
#ifndef DM1_PC34_FOUR_SCREAMER_GOLD_ROUTE_REAL_H
#define DM1_PC34_FOUR_SCREAMER_GOLD_ROUTE_REAL_H
#define NEXT_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Six-Screamer/Gold route: %s at %d:(%d,%d,d%d) tick%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}}while(0)

/* F0115 draws several real floor cells. Its last material receipt can
 * belong to food on our death-floor square before the Gold ahead. Pick and
 * stow only genuinely owned source food until the original Gold is exposed. */
static int dm1next_pick_gold(M11_GameViewState *s,unsigned char *fb)
{
    for(int attempt=0;attempt<12;attempt++) {
        unsigned short members[32];int count=0;
        for(int y=4;y<=5;y++) {
            unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,1,13,y);
            for(int guard=0;t!=THING_NONE&&t!=THING_ENDOFLIST;guard++) {
                NEXT_REQUIRE(guard<64&&count<32,"actual two-cell loot census remains bounded");
                if(THING_GET_TYPE(t)>=THING_TYPE_WEAPON&&THING_GET_TYPE(t)<=THING_TYPE_JUNK)members[count++]=t;
                t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t);
            }
        }
        M11_GameView_Draw(s,fb,320,200);
        M11_Dm1FloorItemHostPresentationReceipt r;M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
        NEXT_REQUIRE(r.valid&&r.floorItemLane&&dm1heal_click(s,fb,r.destinationX+r.destinationW/2,r.destinationY+r.destinationH/2),
            "ordinary pointer uses an actually rendered floor-item receipt");
        unsigned short picked=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);int found=0;
        for(int n=0;n<count;n++)found|=(members[n]&0x3fff)==(picked&0x3fff);
        fprintf(stderr,"six-Screamer loot attempt%d actualHand=%04x floor13,4=%d floor13,5=%d receiptZone=%d\n",attempt,picked,chain_has(s,1,13,4,picked),chain_has(s,1,13,5,picked),r.sourceZone);
        NEXT_REQUIRE(picked!=THING_NONE&&found&&key_owner_count(s,picked)==1&&
            !chain_has(s,1,13,4,picked)&&!chain_has(s,1,13,5,picked),
            "actual pickup transfers one censused floor object to its unique real hand owner");
        if((picked&0x3fff)==0x2812) {
            NEXT_REQUIRE(dm1_v1_dungeon_get_object_type_pc34(s->world.things,picked)==184&&
                dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+0x12*4)==THING_ENDOFLIST,
                "the actual Gold has its original canonical type and detached raw owner");
            return 1;
        }
        NEXT_REQUIRE(THING_GET_TYPE(picked)==THING_TYPE_JUNK&&s->world.things->junks[THING_GET_INDEX(picked)].type==33&&
            dm1gold_store_hand(s,fb)&&key_owner_count(s,picked)==1,
            "the genuine intervening Screamer Slice is stowed through ordinary inventory UI");
    }
    NEXT_REQUIRE(0,"bounded legitimate loot pickup exposes the original Gold");
}

static int dm1next_gold_lock(M11_GameViewState *s,unsigned char *fb)
{
    const int sensor=43;
    struct DungeonSensor_Compat original=s->world.things->sensors[sensor];
    unsigned char *raw=s->world.things->rawThingData[THING_TYPE_SENSOR]+sensor*8;
    unsigned char *keyRaw=s->world.things->rawThingData[THING_TYPE_JUNK]+0x12*4;
    unsigned char preserved[8],payload[2];
    NEXT_REQUIRE(pose(s,1,22,5,1)&&original.sensorType==4&&original.sensorData==184&&
        !original.onceOnly&&!original.localEffect&&original.effect==0&&original.audible&&
        original.value==1&&original.targetMapX==22&&original.targetMapY==4&&
        chain_has(s,1,23,5,0xcc2b)&&(dm1gold_square(s,22,4)&7)==4&&
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x2812&&
        key_owner_count(s,0x2812)==1&&dm1topaz_word(keyRaw)==THING_ENDOFLIST,
        "actual Gold and reusable source sensor43 select the still-closed door22,4");
    memcpy(preserved,raw,8);memcpy(payload,keyRaw+2,2);
    M11_GameView_Draw(s,fb,320,200);
    int x,y,w,h;uint32_t due=s->world.gameTick+1;
    NEXT_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s,&x,&y,&w,&h)&&
        dm1gold_events(s,22,4,0,due)==0&&dm1heal_click(s,fb,x+w/2,33+y+h/2)&&
        dm1gold_events(s,22,4,0,due)==1&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
        key_owner_count(s,0x2812)==0&&dm1topaz_word(keyRaw)==THING_NONE&&
        s->world.things->junks[0x12].next==THING_NONE&&memcmp(payload,keyRaw+2,2)==0&&
        memcmp(preserved,raw,8)==0&&s->world.things->sensors[sensor].sensorType==4,
        "real keyhole consumes only Gold, schedules exact delay1 SET and retains reusable raw sensor");
    for(int i=0;i<16&&(dm1gold_square(s,22,4)&7);i++)(void)M11_GameView_AdvanceIdleTick(s);
    NEXT_REQUIRE((dm1gold_square(s,22,4)&7)==0&&dm1iron_party_alive(s),
        "the genuine Gold door actually opens while the party survives");
    return 1;
}

static int dm1_pc34_four_screamer_gold_route_real(M11_GameViewState *s,unsigned char *fb)
{
    unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
    unsigned short flask=THING_NONE;int flaskSlot=-1;
    for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
        unsigned short t=s->world.party.champions[2].inventory[slot];
        if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_POTION&&s->world.things->potions[THING_GET_INDEX(t)].type==20){flask=t;flaskSlot=slot;break;}
    }
    NEXT_REQUIRE(pose(s,1,20,1,1)&&dm1iron_party_alive(s)&&flaskSlot>=0&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
        key_owner_count(s,katana)==1&&key_owner_count(s,flask)==1&&
        chain_has(s,1,13,5,0xa812)&&key_owner_count(s,0x2812)==1&&
        s->world.things->groups[0].creatureType==6&&s->world.things->groups[0].count==3&&
        s->world.things->groups[1].creatureType==6&&s->world.things->groups[1].count==1,
        "resume original endpoint with four plus two actual Screamers and untouched Gold");
    const struct DungeonTeleporter_Compat *tp=&s->world.things->teleporters[7];
    NEXT_REQUIRE(chain_has(s,1,20,4,0x0407)&&tp->scope==1&&tp->targetMapIndex==1&&
        tp->targetMapX==19&&tp->targetMapY==4&&!tp->absoluteRotation&&tp->rotation==0&&
        dm1gold_square(s,20,4)==0xb8&&dm1iron_party_safe_teleporter(s,20,4),
        "the actual active TP7 is creatures-only, not a corporeal-party portal");
    NEXT_REQUIRE(dm1gold_steps(s,M12_MENU_INPUT_TURN_RIGHT,1)&&
        dm1gold_steps(s,M12_MENU_INPUT_UP,2)&&pose(s,1,20,3,2),
        "ordinary input reaches the original creatures-only portal approach");
    NEXT_REQUIRE(!dm1iron_group_on_square(s,20,4)&&input(s,M12_MENU_INPUT_UP)&&pose(s,1,20,4,2),
        "corporeal party actually enters TP7 and stays20,4 rather than teleporting19,4");
    NEXT_REQUIRE(dm1iron_fight_screamer_count(s,fb,0,katana,4)&&
        dm1heal_walk(s,1,13,4,2)&&dm1next_pick_gold(s,fb),
        "follow four actual Screamers, verify each food drop and obtain original Gold via floor UI");
    NEXT_REQUIRE(dm1iron_fight_screamer_count(s,fb,1,katana,2)&&
        dm1heal_walk(s,1,22,5,1)&&dm1next_gold_lock(s,fb)&&
        dm1heal_walk(s,1,22,3,0),
        "defeat the second two-creature group and pass the real reusable Gold lock");
    NEXT_REQUIRE(pose(s,1,22,3,0)&&dm1iron_party_alive(s)&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
        key_owner_count(s,0x2812)==0&&key_owner_count(s,katana)==1&&key_owner_count(s,flask)==1&&
        s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana&&
        s->world.party.champions[2].inventory[flaskSlot]==flask&&s->world.things->potions[THING_GET_INDEX(flask)].type==20,
        "six genuine creature deaths and Gold passage retain the living party and original gear owners");
    fprintf(stderr,"six-Screamer Gold endpoint map1=22,3,N tick%u HP=%u/%u/%u food=%d/%d/%d water=%d/%d/%d\n",
        s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,
        s->world.party.champions[0].food,s->world.party.champions[1].food,s->world.party.champions[2].food,
        s->world.party.champions[0].water,s->world.party.champions[1].water,s->world.party.champions[2].water);
    return 1;
}
#undef NEXT_REQUIRE
#endif
