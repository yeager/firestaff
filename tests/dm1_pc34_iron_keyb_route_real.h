/* Natural continuation after the inverted HOLD pit. PANEL.C F0349 owns
 * actual local Vi healing; MOVESENS.C F0275/F0272 owns reusable C004 locks;
 * GROUP.C F0186 owns the single original Screamer's 1..2 food drops.
 * No pose, statistics, inventory, AI, original record or RNG injection. */
#ifndef DM1_PC34_IRON_KEYB_ROUTE_REAL_H
#define DM1_PC34_IRON_KEYB_ROUTE_REAL_H
#define KEYB_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Iron/KeyOfB route: %s at %d:(%d,%d,d%d) tick%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}}while(0)

static int dm1keyb_reusable_lock(M11_GameViewState *s,unsigned char *fb,
                                unsigned short key,int type,int sensor,int wx,int wy,int tx,int ty)
{
    const struct DungeonSensor_Compat original=s->world.things->sensors[sensor];
    unsigned char *raw=s->world.things->rawThingData[THING_TYPE_SENSOR]+sensor*8;
    unsigned char *keyRaw=s->world.things->rawThingData[THING_TYPE_JUNK]+THING_GET_INDEX(key)*4;
    unsigned char sensorBefore[8],keyPayload[2];
    KEYB_REQUIRE(original.sensorType==4&&original.sensorData==type&&!original.onceOnly&&
        !original.localEffect&&!original.revertEffect&&original.effect==0&&original.value==1&&
        original.audible&&original.targetMapX==tx&&original.targetMapY==ty&&
        chain_has(s,1,wx,wy,(unsigned short)(0xc00|sensor))&&(dm1gold_square(s,tx,ty)&7)==4&&
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==key&&
        key_owner_count(s,key)==1&&dm1_v1_dungeon_get_object_type_pc34(s->world.things,key)==type&&
        dm1topaz_word(keyRaw)==THING_ENDOFLIST,
        "same original key and unchanged reusable C004 select their genuine closed door");
    memcpy(sensorBefore,raw,8);memcpy(keyPayload,keyRaw+2,2);
    M11_GameView_Draw(s,fb,320,200);
    int x,y,w,h;uint32_t due=s->world.gameTick+1;
    KEYB_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s,&x,&y,&w,&h)&&
        dm1gold_events(s,tx,ty,0,due)==0&&dm1heal_click(s,fb,x+w/2,33+y+h/2)&&
        dm1gold_events(s,tx,ty,0,due)==1&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
        key_owner_count(s,key)==0&&dm1topaz_word(keyRaw)==THING_NONE&&
        s->world.things->junks[THING_GET_INDEX(key)].next==THING_NONE&&
        memcmp(keyPayload,keyRaw+2,2)==0&&memcmp(sensorBefore,raw,8)==0&&
        s->world.things->sensors[sensor].sensorType==4,
        "ordinary keyhole click consumes exactly that key and schedules one delay1 SET without disabling C004");
    for(int tick=0;tick<16&&(dm1gold_square(s,tx,ty)&7);tick++)(void)M11_GameView_AdvanceIdleTick(s);
    KEYB_REQUIRE((dm1gold_square(s,tx,ty)&7)==0&&dm1iron_party_alive(s),
        "actual source door animation opens while all original heroes remain alive");
    fprintf(stderr,"actual reusable lock%d key%04x type%d target%d,%d open tick%u\n",sensor,key,type,tx,ty,s->world.gameTick);
    return 1;
}

/* The single Screamer can die on either viewed floor. Preserve genuinely
 * picked food before the fixed original key, without assuming the last
 * F0115 material receipt names the requested Thing. */
static int dm1keyb_pick(M11_GameViewState *s,unsigned char *fb,int x,int y,
                       unsigned short key,int type)
{
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    for(int attempt=0;attempt<12;attempt++) {
        unsigned short members[32];int count=0;
        int px=s->world.party.mapX,py=s->world.party.mapY,d=s->world.party.direction&3;
        KEYB_REQUIRE(px+dx[d]==x&&py+dy[d]==y,
            "the original key floor is actually directly ahead of the live party view");
        for(int cell=0;cell<2;cell++) {
            int cx=cell?x:px,cy=cell?y:py;
            unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,1,cx,cy);
            for(int guard=0;t!=THING_NONE&&t!=THING_ENDOFLIST;guard++) {
                KEYB_REQUIRE(guard<64&&count<32,"both actual visible floor lists admit a bounded original object census");
                if(THING_GET_TYPE(t)>=THING_TYPE_WEAPON&&THING_GET_TYPE(t)<=THING_TYPE_JUNK)members[count++]=t;
                t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t);
            }
        }
        M11_GameView_Draw(s,fb,320,200);M11_Dm1FloorItemHostPresentationReceipt r;
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
        KEYB_REQUIRE(r.valid&&r.floorItemLane&&dm1heal_click(s,fb,r.destinationX+r.destinationW/2,r.destinationY+r.destinationH/2),
            "normal pointer selects the actual original floor material receipt");
        unsigned short picked=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);int found=0;
        for(int n=0;n<count;n++)found|=(members[n]&0x3fff)==(picked&0x3fff);
        KEYB_REQUIRE(picked!=THING_NONE&&found&&key_owner_count(s,picked)==1&&
            !chain_has(s,1,x,y,picked)&&!chain_has(s,1,px,py,picked),
            "actual pickup transfers one real censused floor object to its only hand owner");
        if((picked&0x3fff)==key) {
            KEYB_REQUIRE(dm1_v1_dungeon_get_object_type_pc34(s->world.things,picked)==type&&
                dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+THING_GET_INDEX(key)*4)==THING_ENDOFLIST,
                "the same original Iron or Key Of B has its source type and detached raw owner");
            return 1;
        }
        KEYB_REQUIRE(THING_GET_TYPE(picked)==THING_TYPE_JUNK&&s->world.things->junks[THING_GET_INDEX(picked)].type==33&&
            dm1gold_store_hand(s,fb)&&key_owner_count(s,picked)==1,
            "genuine intervening Screamer Slice is retained through ordinary inventory UI");
    }
    KEYB_REQUIRE(0,"bounded real pile pickup exposes the original required key");
}

static int dm1_pc34_iron_keyb_route_real(M11_GameViewState *s,unsigned char *fb)
{
    unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
    unsigned short flask=THING_NONE;int flaskSlot=-1;
    for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
        unsigned short t=s->world.party.champions[2].inventory[slot];
        if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_POTION&&s->world.things->potions[THING_GET_INDEX(t)].type==20){flask=t;flaskSlot=slot;break;}
    }
    KEYB_REQUIRE(pose(s,1,24,6,2)&&dm1iron_party_alive(s)&&flaskSlot>=0&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&key_owner_count(s,katana)==1&&key_owner_count(s,flask)==1&&
        chain_has(s,1,31,6,0x2815)&&chain_has(s,1,31,10,0x2816)&&
        s->world.things->groups[4].creatureType==6&&s->world.things->groups[4].count==0&&s->world.things->groups[4].health[0]>0,
        "resume the real HOLD endpoint with original empty flask, gear, keys and single living Screamer4");
    for(int ci=0;ci<3;ci++) {
        const struct ChampionState_Compat *c=&s->world.party.champions[ci];
        fprintf(stderr,"KEYB_CENSUS T%u hero%d HP%u/%u mana%u/%u stamina%u/%u food%d water%d wounds%u cell%u dir%u action%04x ready%04x\n",
            s->world.gameTick,ci,c->hp.current,c->hp.maximum,c->mana.current,c->mana.maximum,
            c->stamina.current,c->stamina.maximum,c->food,c->water,c->wounds,c->cell,c->direction,
            c->inventory[CHAMPION_SLOT_ACTION_HAND],c->inventory[CHAMPION_SLOT_HAND_LEFT]);
    }
    fprintf(stderr,"KEYB_CENSUS flask%04x slot%d owner%d typedSubtype%d rawNext%04x/rawProps%04x Katana%04x owner%d cursor%04x RNG%08x\n",
        flask,flaskSlot,key_owner_count(s,flask),s->world.things->potions[THING_GET_INDEX(flask)].type,
        dm1topaz_word(s->world.things->rawThingData[8]+4*THING_GET_INDEX(flask)),
        dm1topaz_word(s->world.things->rawThingData[8]+4*THING_GET_INDEX(flask)+2),
        katana,key_owner_count(s,katana),DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),s->world.masterRng.seed);
    unsigned short beforeHeal=s->world.party.champions[0].hp.current;
    if(beforeHeal<s->world.party.champions[0].hp.maximum) {
        KEYB_REQUIRE(beforeHeal>0&&beforeHeal<s->world.party.champions[0].hp.maximum&&
            s->world.party.champions[1].mana.current>=4&&dm1heal_vi_resource_loop(s,fb,0)&&
            pose(s,1,24,6,2)&&s->world.party.champions[0].hp.current>beforeHeal&&dm1iron_party_alive(s)&&
            s->world.party.champions[2].inventory[flaskSlot]==flask&&s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana,
            "a real local Lo Vi dose heals naturally hurt CHANI and returns the same WUUF flask/Katana without recruitment or movement");
    } else {
        /* Healthy CHANI needs no optional preparation. This is NOT a
         * positive-healing receipt; do not manufacture a wound or spend
         * mana merely to satisfy the old fixed-RNG route precondition. */
        const unsigned char *flaskRaw=dm1_v1_dungeon_get_thing_data_pc34(s->world.things,flask);
        const unsigned char *katanaRaw=dm1_v1_dungeon_get_thing_data_pc34(s->world.things,katana);
        unsigned char partyBefore[sizeof(s->world.party)],timelineBefore[sizeof(s->world.timeline)];
        unsigned char flaskBefore[4],katanaBefore[4];
        uint32_t tickBefore=s->world.gameTick,rngBefore=s->world.masterRng.seed;
        KEYB_REQUIRE(beforeHeal>0&&beforeHeal==s->world.party.champions[0].hp.maximum&&flaskRaw&&katanaRaw,
            "optional Vi prep is unnecessary only for the actually full living recipient with genuine gear");
        memcpy(partyBefore,&s->world.party,sizeof(partyBefore));
        memcpy(timelineBefore,&s->world.timeline,sizeof(timelineBefore));
        memcpy(flaskBefore,flaskRaw,4);memcpy(katanaBefore,katanaRaw,4);
        KEYB_REQUIRE(pose(s,1,24,6,2)&&dm1iron_party_alive(s)&&
            !memcmp(partyBefore,&s->world.party,sizeof(partyBefore))&&
            !memcmp(timelineBefore,&s->world.timeline,sizeof(timelineBefore))&&
            s->world.gameTick==tickBefore&&s->world.masterRng.seed==rngBefore&&
            !memcmp(flaskBefore,flaskRaw,4)&&!memcmp(katanaBefore,katanaRaw,4)&&
            s->world.party.champions[2].inventory[flaskSlot]==flask&&
            s->world.things->potions[THING_GET_INDEX(flask)].type==20&&
            s->world.things->potions[THING_GET_INDEX(flask)].next==dm1topaz_word(flaskRaw)&&
            s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana&&
            s->world.things->weapons[THING_GET_INDEX(katana)].next==dm1topaz_word(katanaRaw)&&
            key_owner_count(s,flask)==1&&key_owner_count(s,katana)==1&&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
            "full-HP optional prep consumes no input, time, RNG, mana, vitals or gear; raw/typed owners remain exact");
        fprintf(stderr,"optional Vi prep not needed: actual CHANI HP%u/%u, unchangedT%u RNG%08x flask%04x/Katana%04x owners1/1; no positive-healing claim\n",
            beforeHeal,s->world.party.champions[0].hp.maximum,tickBefore,rngBefore,flask,katana);
    }
    KEYB_REQUIRE(dm1heal_walk(s,1,31,7,0)&&dm1keyb_pick(s,fb,31,6,0x2815,176)&&
        dm1heal_walk(s,1,30,7,2)&&dm1keyb_reusable_lock(s,fb,0x2815,176,49,30,8,31,8),
        "walk the original winding corridor, obtain Iron and open its reusable source49 door");
    unsigned char *ironRaw=s->world.things->rawThingData[THING_TYPE_JUNK]+21*4;
    KEYB_REQUIRE(dm1topaz_word(ironRaw)==THING_NONE&&s->world.things->junks[21].next==THING_NONE&&
        key_owner_count(s,0x2815)==0,"consumed Iron slot is genuinely free before the real Screamer drop allocator runs");
    KEYB_REQUIRE(dm1iron_fight_screamer(s,fb,4,katana),
        "follow the actual single Screamer through ordinary combat and prove its real food drop");
    int ironReused=s->world.things->junks[21].next!=THING_NONE;
    unsigned char reusedPayload[2];memcpy(reusedPayload,ironRaw+2,2);
    if(ironReused) {
        int dropFloorOwners=0;
        for(int x=0;x<s->world.dungeon->maps[1].width;x++)for(int y=0;y<s->world.dungeon->maps[1].height;y++)
            dropFloorOwners+=chain_has(s,1,x,y,0x2815);
        KEYB_REQUIRE(s->world.things->junks[21].type==33&&(dm1topaz_word(ironRaw+2)&0x7f)==33&&
            dm1topaz_word(ironRaw)==s->world.things->junks[21].next&&dropFloorOwners==1&&key_owner_count(s,0x2815)==1&&
            dm1_v1_dungeon_get_object_type_pc34(s->world.things,0x2815)!=176,
            "source F0186/F0166 may reuse the actually freed Iron slot only as one genuine raw/typed Screamer Slice on its real death floor");
    }
    KEYB_REQUIRE(dm1heal_walk(s,1,31,9,2)&&dm1keyb_pick(s,fb,31,10,0x2816,177),
        "acquire original Key Of B through ordinary floor input after the actual Screamer dies");
    KEYB_REQUIRE(dm1heal_walk(s,1,24,10,2)&&dm1keyb_reusable_lock(s,fb,0x2816,177,50,24,11,25,11),
        "consume that same Key Of B through reusable source50");
    {
        /* Another edition's damage rolls can bring Mummy5 into the doorway. */
        int mx=-1,my=-1;unsigned cells=0;
        if(s->world.things->groups[5].health[0]&&locate_group(s,5,&mx,&my,&cells)==1&&mx==25&&my<=12)
            KEYB_REQUIRE(dm1hold_mummy_group(s,fb,5),"kill the Mummy that blocks the opened door");
    }
    KEYB_REQUIRE(dm1heal_walk(s,1,25,12,2),
        "actually cross door25,11");
    KEYB_REQUIRE(pose(s,1,25,12,2)&&dm1iron_party_alive(s)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
        ((!ironReused&&key_owner_count(s,0x2815)==0&&dm1topaz_word(ironRaw)==THING_NONE)||
         (ironReused&&key_owner_count(s,0x2815)==1&&s->world.things->junks[21].type==33&&
          dm1topaz_word(ironRaw)==s->world.things->junks[21].next&&memcmp(ironRaw+2,reusedPayload,2)==0&&
          dm1_v1_dungeon_get_object_type_pc34(s->world.things,0x2815)!=176))&&
        key_owner_count(s,0x2816)==0&&key_owner_count(s,katana)==1&&key_owner_count(s,flask)==1&&
        s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana&&s->world.party.champions[2].inventory[flaskSlot]==flask&&
        s->world.things->potions[THING_GET_INDEX(flask)].type==20&&(dm1gold_square(s,31,8)&7)==0&&(dm1gold_square(s,25,11)&7)==0,
        "both real reusable locks remain enabled/open, consumed key lifetimes end before any verified Slice-slot reuse and original party/gear/flask survive passage");
    fprintf(stderr,"Iron/KeyOfB endpoint map1=25,12,S tick%u HP=%u/%u/%u food=%d/%d/%d water=%d/%d/%d\n",s->world.gameTick,
        s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,
        s->world.party.champions[0].food,s->world.party.champions[1].food,s->world.party.champions[2].food,
        s->world.party.champions[0].water,s->world.party.champions[1].water,s->world.party.champions[2].water);
    return 1;
}
#undef KEYB_REQUIRE
#endif
