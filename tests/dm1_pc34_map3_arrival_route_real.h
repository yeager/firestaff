/* Natural Ra-key alcove and next PC34 descent after a fourth genuine Gold.
 * Arrival remains conditional on its independently verified Time branch.
 * CLIKVIEW.C F0377:419-469/F0373:78-136 uses the actually rendered alcove
 * object; MOVESENS.C F0267 and DUNGEON.C F0157/F0158 own raw list transfer.
 * No arrival is claimed from an unverified geometric shortcut. */
#ifndef DM1_PC34_MAP3_ARRIVAL_ROUTE_REAL_H
#define DM1_PC34_MAP3_ARRIVAL_ROUTE_REAL_H
#define ARRIVAL_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Map3 preparation: %s at %d:(%d,%d,d%d) tick%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}}while(0)
static int dm1arrival_event(const M11_GameViewState *s,int slot,struct TimelineEvent_Compat *out)
{
 if(F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline)) {
  struct DM1_Event_V1 source;
  return F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,slot,&source,out);
 }
 if(slot<0||slot>=s->world.timeline.count)return 0;
 *out=s->world.timeline.events[slot];return 1;
}
static int dm1arrival_event_rows(const M11_GameViewState *s)
{
 return F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline)?
  F0720c_TIMELINE_GetCapacity_Compat(&s->world.timeline):s->world.timeline.count;
}

static int dm1_pc34_map3_ra_key_pickup_real(M11_GameViewState *s,unsigned char *fb)
{
    ARRIVAL_REQUIRE(pose(s,2,26,30,1)&&dm1iron_party_alive(s)&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
        "resume the authenticated third Gold exit with the real living party and empty cursor");
    unsigned char closedExit[4],fourthLock[8];
    unsigned char *doorRaw=s->world.things->rawThingData[THING_TYPE_DOOR]+32*4;
    unsigned char *lockRaw=s->world.things->rawThingData[THING_TYPE_SENSOR]+46*8;
    memcpy(closedExit,doorRaw,4);memcpy(fourthLock,lockRaw,8);
    ARRIVAL_REQUIRE(dm1topaz_word(doorRaw)==THING_ENDOFLIST&&dm1topaz_word(doorRaw+2)==0x0008&&
        !s->world.things->doors[32].button&&(dm1central_square(s,31,25)&7)==4&&
        dm1gem_raw_sensor(s,46,0xfffe,0x5c04,0x50c4,0xcfc0)&&
        s->world.things->sensors[46].sensorType==4&&s->world.things->sensors[46].sensorData==184&&
        s->world.things->sensors[46].onceOnly&&s->world.things->sensors[46].value==1,
        "the separate original eastern Door32 remains closed and its actual OnceOnly Gold184 lock is not a free button");
    /* Original RAM: map2(25,23)=00 and (24,22)=07 are WALL. The draft
     * Creature23,25 ->24,23 ->25,23 shortcut cannot reach the next stairs. */
    ARRIVAL_REQUIRE(dm1central_square(s,25,23)==0x00&&dm1central_square(s,24,22)==0x07&&
        dm1central_square(s,25,21)==0x68,
        "original walls rule out the rejected shortcut while preserving the genuine next down stair");
    ARRIVAL_REQUIRE(dm1cavern_walk(s,fb,27,30,1)&&chain_has(s,2,28,30,0xce6b)&&
        chain_has(s,2,28,30,0xe8fe)&&F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,28,30)==0xce6b&&
        s->world.things->sensors[619].sensorType==0&&s->world.things->sensors[619].next==0xe8fe&&
        s->world.things->junks[254].type==23&&dm1_v1_dungeon_get_object_type_pc34(s->world.things,0xe8fe)==190&&
        dm1cavern_owners(s,0xe8fe)==1,
        "ordinary travel reaches the original disabled-sensor alcove containing the real subtype23 canonical190 Ra key");
    unsigned char *keyRaw=s->world.things->rawThingData[THING_TYPE_JUNK]+254*4;
    unsigned char *alcoveRaw=s->world.things->rawThingData[THING_TYPE_SENSOR]+619*8;
    unsigned char keyPayload[2],alcoveExpected[8];memcpy(keyPayload,keyRaw+2,2);memcpy(alcoveExpected,alcoveRaw,8);
    ARRIVAL_REQUIRE(dm1topaz_word(keyRaw)==THING_ENDOFLIST&&dm1topaz_word(keyRaw+2)==0x0097&&
        dm1gem_raw_sensor(s,619,0xe8fe,0x0000,0x2080,0xf730),
        "the actual Ra and disabled alcove record retain their exact original raw source chain and payload");
    alcoveExpected[0]=0xfe;alcoveExpected[1]=0xff;
    M11_Dm1FloorItemHostPresentationReceipt receipt;M11_GameView_Draw(s,fb,320,200);
    M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&receipt);
    ARRIVAL_REQUIRE(receipt.valid&&!receipt.floorItemLane&&receipt.destinationPixelsChanged&&
        receipt.destinationW>0&&receipt.destinationH>0&&
        dm1heal_click(s,fb,receipt.destinationX+receipt.destinationW/2,receipt.destinationY+receipt.destinationH/2)&&
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x28fe&&
        !chain_has(s,2,28,30,0xe8fe)&&dm1cavern_owners(s,0xe8fe)==1&&
        dm1topaz_word(keyRaw)==s->world.things->junks[254].next&&memcmp(keyPayload,keyRaw+2,2)==0&&
        s->world.things->sensors[619].next==THING_ENDOFLIST&&memcmp(alcoveExpected,alcoveRaw,8)==0,
        "actual F0115 alcove pixels supply the normal pointer pickup and exact raw/typed floor-to-cursor list transfer");
    ARRIVAL_REQUIRE(dm1gem_store(s,fb)&&dm1cavern_owners(s,0xe8fe)==1&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&dm1iron_party_alive(s)&&
        memcmp(closedExit,doorRaw,4)==0&&memcmp(fourthLock,lockRaw,8)==0&&(dm1central_square(s,31,25)&7)==4,
        "ordinary backpack stow preserves the unique genuine Ra owner and leaves the separate fourth-Gold gate untouched");
    fprintf(stderr,"actual Ra190 alcove pickup endpoint map2=27,30,E tick%u HP%u/%u/%u Ra28fe owners%d Door32closed\n",s->world.gameTick,
        s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,dm1cavern_owners(s,0xe8fe));
    return 1;
}

/* Natural continuation after a separately authenticated fourth Gold.
 * CLIKMENU.C F0364:135-139 calls F0154/F0155 then F0284; NEWMAP.C F0003
 * and GROUP.C F0195:1098-1132 admit the genuine destination C04 owners. */
static int dm1_pc34_map3_arrival_route_real(M11_GameViewState *s,unsigned char *fb)
{
    ARRIVAL_REQUIRE(pose(s,2,14,17,0)&&dm1iron_party_alive(s)&&dm1cavern_owners(s,0x28fe)==1&&dm1cavern_owners(s,0x281d)==1&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
        "resume the authenticated Time fourth-Gold central return with its real key and the separately preserved original Ra");
    unsigned short carried[3*CHAMPION_SLOT_COUNT];unsigned char carriedFood[3*CHAMPION_SLOT_COUNT];int carriedCount=0;
    for(int hero=0;hero<3;hero++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
        unsigned short t=s->world.party.champions[hero].inventory[slot];if(t==THING_NONE)continue;
        ARRIVAL_REQUIRE(dm1cavern_owners(s,t)==1&&carriedCount<3*CHAMPION_SLOT_COUNT,"every genuine carried key and equipment object has a unique owner before the fourth exit");
        carriedFood[carriedCount]=(THING_GET_TYPE(t)==THING_TYPE_JUNK&&dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(s,t))>0);
        carried[carriedCount++]=t;
    }
    unsigned char optionalDoor[4],optionalLock[8];memcpy(optionalDoor,s->world.things->rawThingData[THING_TYPE_DOOR]+77*4,4);
    memcpy(optionalLock,s->world.things->rawThingData[THING_TYPE_SENSOR]+175*8,8);
    static const int eastern[][3]={{14,20,1},{15,20,2},{15,30,1},{27,30,0},{27,28,1},{31,28,0},{31,26,3}};
    ARRIVAL_REQUIRE(dm1cavern_path(s,fb,eastern,7)&&dm1gem_retrieve(s,fb,0x281d),
        "actual opened Gold corridors and original east-side floors carry the authentic fourth Gold to its real wall lock");
    unsigned char *lockRaw=s->world.things->rawThingData[THING_TYPE_SENSOR]+46*8,*keyRaw=s->world.things->rawThingData[THING_TYPE_JUNK]+29*4;
    unsigned char *doorRaw=s->world.things->rawThingData[THING_TYPE_DOOR]+32*4,expectedLock[8],keyPayload[2],doorBefore[4];
    memcpy(expectedLock,lockRaw,8);expectedLock[2]&=0x80;memcpy(keyPayload,keyRaw+2,2);memcpy(doorBefore,doorRaw,4);
    const struct DungeonSensor_Compat original=s->world.things->sensors[46];
    ARRIVAL_REQUIRE(dm1gem_raw_sensor(s,46,0xfffe,0x5c04,0x50c4,0xcfc0)&&chain_has(s,2,30,26,0x4c2e)&&
        original.sensorType==4&&original.sensorData==184&&original.onceOnly&&!original.localEffect&&!original.revertEffect&&
        original.effect==0&&original.value==1&&original.targetMapX==31&&original.targetMapY==25&&
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x281d&&
        dm1_v1_dungeon_get_object_type_pc34(s->world.things,0x281d)==184&&dm1topaz_word(doorRaw+2)==0x0008&&
        !s->world.things->doors[32].button&&(dm1central_square(s,31,25)&7)==4,
        "original C00446 removes actual Gold184 for Door32; canonical190 Ra and the buttonless source gate are not substituted");
    uint32_t clickTick=s->world.gameTick;
    ARRIVAL_REQUIRE(dm1gem_wall_click(s,fb)&&s->world.gameTick==clickTick+1&&dm1matrix_events(s,31,25,0,clickTick+1)==1&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&dm1cavern_owners(s,0x281d)==0&&
        dm1topaz_word(keyRaw)==THING_NONE&&s->world.things->junks[29].next==THING_NONE&&memcmp(keyPayload,keyRaw+2,2)==0&&
        s->world.things->sensors[46].sensorType==0&&memcmp(expectedLock,lockRaw,8)==0&&dm1cavern_owners(s,0x28fe)==1,
        "ordinary fourth Gold use retires its exact raw/typed item owner, disables only OnceOnly46 and queues source delay1 SET");
    for(int event=0;event<dm1arrival_event_rows(s);event++) {
        struct TimelineEvent_Compat payload;
        if(!dm1arrival_event(s,event,&payload))continue;
        const struct TimelineEvent_Compat *e=&payload;
        if(e->kind==TIMELINE_EVENT_SQUARE_STATE&&e->mapIndex==2&&e->mapX==31&&e->mapY==25&&e->fireAtTick==clickTick+1)
            ARRIVAL_REQUIRE(e->cell==0,"F0272 non-wall remote effects carry source cell0 rather than the clicked wall face");
    }
    idle(s,16);
    ARRIVAL_REQUIRE((dm1central_square(s,31,25)&7)==0&&memcmp(doorBefore,doorRaw,4)==0&&dm1cavern_face(s,0)&&
        dm1cavern_command(s,M12_MENU_INPUT_UP)&&pose(s,2,31,25,0),
        "real delayed SET and original Door32 animation permit the genuine living party to cross the fourth Gold exit north");
    static const int north[][3]={{31,24,3},{27,24,0},{27,22,3},{25,22,0}};
    ARRIVAL_REQUIRE(dm1cavern_path(s,fb,north,4)&&dm1cavern_wait_step_gate(s)&&
        dm1central_square(s,25,21)==0x68&&memcmp(optionalDoor,s->world.things->rawThingData[THING_TYPE_DOOR]+77*4,4)==0&&
        memcmp(optionalLock,s->world.things->rawThingData[THING_TYPE_SENSOR]+175*8,8)==0,
        "every original north corridor edge reaches the actual next down stair without the rejected wall shortcut or the optional Gold175 side room");
    struct PartyState_Compat projected=s->world.party;projected.mapX=25;projected.mapY=21;
    struct StairsTransitionResult_Compat stairs;
    ARRIVAL_REQUIRE(F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&projected,&stairs)&&stairs.transitioned&&!stairs.stairUp&&
        stairs.fromMapIndex==2&&stairs.toMapIndex==3&&stairs.newMapX==30&&stairs.newMapY==31&&stairs.newDirection==0&&
        s->world.dungeon->maps[2].offsetMapX==5&&s->world.dungeon->maps[2].offsetMapY==10&&
        s->world.dungeon->maps[3].offsetMapX==0&&s->world.dungeon->maps[3].offsetMapY==0,
        "source F0154/F0155 stairs projection uses actual map offsets and north exit to map3(30,31,N)");
    unsigned char cells[3],directions[3];int delta=(stairs.newDirection+4-s->world.party.direction)&3;
    for(int hero=0;hero<3;hero++){cells[hero]=s->world.party.champions[hero].cell;directions[hero]=s->world.party.champions[hero].direction;}
    uint32_t beforeStairs=s->world.gameTick;
    ARRIVAL_REQUIRE(dm1cavern_command(s,M12_MENU_INPUT_UP)&&pose(s,3,30,31,0)&&s->world.gameTick==beforeStairs+1&&
        s->world.partyMapIndex==3&&s->world.newPartyMapIndex==-1&&dm1iron_party_alive(s)&&dm1cavern_owners(s,0x28fe)==1,
        "one source-admitted stair input performs the actual F0003 map3 handoff with living party and original Ra owner");
    for(int hero=0;hero<3;hero++)ARRIVAL_REQUIRE(s->world.party.champions[hero].cell==((cells[hero]+delta)&3)&&
        s->world.party.champions[hero].direction==((directions[hero]+delta)&3),
        "F0284 rotates every genuine champion cell and individual direction by the independently derived native stairs delta");
    int groups=0;
    for(int x=0;x<32;x++)for(int y=0;y<32;y++) {
        unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,3,x,y);
        for(int guard=0;t!=THING_NONE&&t!=THING_ENDOFLIST;guard++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t)) {
            ARRIVAL_REQUIRE(guard<64,"destination native group activation walks a bounded genuine SFT chain");
            if(THING_GET_TYPE(t)!=THING_TYPE_GROUP)continue;
            int gi=THING_GET_INDEX(t),active=0,events=0;
            ARRIVAL_REQUIRE(dm1cavern_owners(s,t)==1,"each actually arrived map3 C04 has one real physical native owner");
            for(int i=0;i<s->world.creatureAICount;i++)active+=s->world.creatureAI[i].reserved0==gi&&s->world.creatureAI[i].groupMapIndex==3&&
                s->world.creatureAI[i].groupMapX==x&&s->world.creatureAI[i].groupMapY==y;
            for(int i=0;i<dm1arrival_event_rows(s);i++) {
                struct TimelineEvent_Compat payload;
                if(!dm1arrival_event(s,i,&payload))continue;
                const struct TimelineEvent_Compat *e=&payload;
                if(e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->mapIndex==3&&e->aux0==gi) {
                    ARRIVAL_REQUIRE(e->aux2==37&&e->aux3==0&&(e->aux4&0x100)&&e->mapX==x&&e->mapY==y&&e->fireAtTick==beforeStairs+1,
                        "original F0195/F0180 activation owns one native C37 at source stairs-command T+1 before any extra idle");
                    ++events;
                }
            }
            ARRIVAL_REQUIRE(active==1&&events==1,"one genuine current-map ACTIVE_GROUP and C37 own each physical map3 group");++groups;break;
        }
    }
    ARRIVAL_REQUIRE(groups>0&&s->world.creatureAICount==groups,"real F0003 activates exactly the actual destination-map C04 census");
    for(int item=0;item<carriedCount;item++)if((carried[item]&0x3fff)!=0x281d) {
        unsigned short t=carried[item];int i=THING_GET_INDEX(t);
        ARRIVAL_REQUIRE(dm1cavern_owners(s,t)==1||(carriedFood[item]&&dm1cavern_consumed_food[i]&&dm1cavern_owners(s,t)==0&&
            s->world.things->junks[i].next==THING_NONE&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+i*4)==THING_NONE),
            "every other genuine initial gear, flask, food and Ra owner survives or has an exact actual source-proven food eating retirement");
    }
    fprintf(stderr,"actual fourth Gold/map3 arrival30,31N tick%u HP%u/%u/%u Ra28feowners1 nativeGroups%d\n",s->world.gameTick,
        s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,groups);
    return 1;
}
#undef ARRIVAL_REQUIRE
#endif
