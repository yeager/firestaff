/* Natural continuation from22,3N. MOVESENS.C F0276:1666-1669 and
 *1774-1778: C001 occupancy plus HOLD/revert. F0267:444-486 owns actual
 * party portal scope/destination/rotation. Only real input and owned loot. */
#ifndef DM1_PC34_HOLD_TELEPORTER_ROUTE_REAL_H
#define DM1_PC34_HOLD_TELEPORTER_ROUTE_REAL_H
#define HOLD_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"HOLD/portal route: %s at %d:(%d,%d,d%d) tick%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}}while(0)

/* The original single Mummy3 patrols the teleport-loop corridor. Follow
 * its live owner through ordinary moves and original IAIDO/Katana actions. */
static int dm1hold_mummy_group(M11_GameViewState *s,unsigned char *fb,int mummy)
{
    struct DungeonGroup_Compat *g=&s->world.things->groups[mummy];
    HOLD_REQUIRE(g->creatureType==10&&g->count==0&&g->health[0]>0&&key_owner_count(s,0x1000|mummy)==1,
        "the authentic single Mummy remains alive and physically owned");
    for(int turn=0;turn<1024&&g->health[0];turn++) {
        HOLD_REQUIRE(dm1iron_party_alive(s),"party survives the actual corridor Mummy");
        for(int i=0;i<256&&s->actionDisabledTicks[1];i++)(void)M11_GameView_AdvanceIdleTick(s);
        int x=-1,y=-1;unsigned cells=0;int map=locate_group(s,mummy,&x,&y,&cells);
        struct ChampionState_Compat *actor=&s->world.party.champions[1];
        static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
        HOLD_REQUIRE(map==1&&dm1iron_actor_can_reach(s)&&actor->hp.current>0&&
            dm1_v1_dungeon_get_object_subtype_pc34(s->world.things,actor->inventory[CHAMPION_SLOT_ACTION_HAND])==13,
            "actual Mummy position and source-unblocked IAIDO retain the real Katana");
        int d=actor->direction&3;
        if(s->world.party.mapX+dx[d]!=x||s->world.party.mapY+dy[d]!=y) {
            HOLD_REQUIRE(dm1iron_approach_one_input(s,x,y),"follow the actual corridor Mummy through normal collision-aware input");
            continue;
        }
        int zx,zy,w,h;unsigned char actions[3];unsigned before=g->health[0];
        HOLD_REQUIRE(M11_GameView_GetV1ActionIconCellZone(1,&zx,&zy,&w,&h)&&
            dm1heal_click(s,fb,zx+w/2,zy+h/2)&&M11_GameView_GetActingChampionOrdinal(s)==2&&
            M11_GameView_GetActingActionIndices(s,actions)&&actions[0]==DM1_ACTION_SLASH&&
            M11_GameView_GetV1ActionMenuRowZone(0,&zx,&zy,&w,&h)&&dm1heal_click(s,fb,zx+w/2,zy+h/2)&&
            s->actionDisabledTicks[1]>0,"normal action icon and row0 dispatch original Katana SLASH");
        fprintf(stderr,"actual corridor Mummy%d %d,%d cells%02x HP%u->%u tick%u\n",mummy,x,y,cells,before,g->health[0],s->world.gameTick);
        idle(s,5);
    }
    if(g->health[0]||g->next!=THING_NONE)
        fprintf(stderr,"Mummy%d HP%u next%04x tick%u pose%d,%d,d%d\n",mummy,g->health[0],g->next,
            s->world.gameTick,s->world.party.mapX,s->world.party.mapY,s->world.party.direction);
    HOLD_REQUIRE(!g->health[0]&&g->next==THING_NONE&&key_owner_count(s,0x1000|mummy)==0&&
        dm1topaz_word(s->world.things->rawThingData[THING_TYPE_GROUP]+mummy*16)==THING_NONE&&dm1iron_party_alive(s),
        "the actual Mummy dies through ordinary actions and loses raw/typed physical ownership");
    return 1;
}
static int dm1hold_mummy(M11_GameViewState *s,unsigned char *fb)
{
    return dm1hold_mummy_group(s,fb,3);
}

/* Food may die on a different floor when legitimate action RNG changes.
 * Recover actual uniquely owned food through movement/PICKUP/inventory UI;
 * no fixed drop Thing index, death cell, or fabricated backpack is assumed. */
static int dm1hold_collect_food(M11_GameViewState *s,unsigned char *fb)
{
    for(int attempt=0;attempt<4;attempt++) {
        int stored=0;
        for(int slot=CHAMPION_SLOT_BACKPACK_1;slot<=CHAMPION_SLOT_BACKPACK_17;slot++) {
            unsigned short t=s->world.party.champions[1].inventory[slot];
            stored+=t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_JUNK&&s->world.things->junks[THING_GET_INDEX(t)].type==33;
        }
        if(stored>=2)return 1;
        int best=9999,bx=-1,by=-1;
        for(int x=0;x<s->world.dungeon->maps[1].width;x++)for(int y=0;y<s->world.dungeon->maps[1].height;y++) {
            if((dm1gold_square(s,x,y)>>5)!=DUNGEON_ELEMENT_CORRIDOR||dm1iron_group_on_square(s,x,y))continue;
            unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,1,x,y);
            int food=0,other=0,guard=0;
            for(;t!=THING_NONE&&t!=THING_ENDOFLIST&&guard<64;guard++) {
                int type=THING_GET_TYPE(t);
                if(type>=THING_TYPE_WEAPON) {
                    if(type==THING_TYPE_JUNK&&s->world.things->junks[THING_GET_INDEX(t)].type==33&&key_owner_count(s,t)==1)food++;
                    else other++;
                }
                t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t);
            }
            int distance=abs(x-s->world.party.mapX)+abs(y-s->world.party.mapY);
            if(food&&!other&&guard<64&&distance<best){best=distance;bx=x;by=y;}
        }
        HOLD_REQUIRE(bx>=0&&dm1heal_walk(s,1,bx,by,0)&&dm1iron_party_alive(s)&&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
            "walk normally to a real unoccupied food-only death-floor pile");
        unsigned short members[16];int count=0;
        unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,1,bx,by);
        for(int guard=0;t!=THING_NONE&&t!=THING_ENDOFLIST;guard++) {
            HOLD_REQUIRE(guard<64&&count<16,"actual food pile census is bounded before keyboard pickup");
            if(THING_GET_TYPE(t)==THING_TYPE_JUNK&&s->world.things->junks[THING_GET_INDEX(t)].type==33)members[count++]=t;
            t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t);
        }
        HOLD_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED,
            "ordinary keyboard pickup takes an actual object from the party floor");
        unsigned short picked=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);int found=0;
        for(int n=0;n<count;n++)found|=(members[n]&0x3fff)==(picked&0x3fff);
        HOLD_REQUIRE(picked!=THING_NONE&&found&&THING_GET_TYPE(picked)==THING_TYPE_JUNK&&
            s->world.things->junks[THING_GET_INDEX(picked)].type==33&&!chain_has(s,1,bx,by,picked)&&
            key_owner_count(s,picked)==1&&dm1gold_store_hand(s,fb)&&key_owner_count(s,picked)==1,
            "genuine food moves from its censused death floor through hand to one real inventory owner");
        fprintf(stderr,"actual HOLD food recovery floor%d,%d Thing%04x storedBefore%d tick%u\n",bx,by,picked,stored,s->world.gameTick);
    }
    HOLD_REQUIRE(0,"two actual food weights are legitimately stored before the HOLD puzzles");
}

static int dm1hold_food_weight(M11_GameViewState *s,unsigned char *fb,int sensor,int px,int py,
                               int tx,int ty,int reverted,unsigned short *outWeight)
{
    const struct DungeonSensor_Compat original=s->world.things->sensors[sensor];
    unsigned char sensorPayload[6],foodPayload[2];
    unsigned char *sensorRaw=s->world.things->rawThingData[THING_TYPE_SENSOR]+sensor*8;
    HOLD_REQUIRE(original.sensorType==1&&original.sensorData==0&&original.effect==3&&
        !original.onceOnly&&!original.localEffect&&original.revertEffect==reverted&&
        original.targetMapX==tx&&original.targetMapY==ty&&original.value==(sensor==8?0:1)&&
        chain_has(s,1,px,py,(unsigned short)(0xc00|sensor))&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
        "unchanged original floor C001 owns the expected HOLD/revert target and delay");
    memcpy(sensorPayload,sensorRaw+2,6);
    int slot=-1;unsigned short weight=THING_NONE;
    for(int i=CHAMPION_SLOT_BACKPACK_1;i<=CHAMPION_SLOT_BACKPACK_17;i++) {
        unsigned short t=s->world.party.champions[1].inventory[i];
        if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_JUNK&&s->world.things->junks[THING_GET_INDEX(t)].type==33){slot=i;weight=t;break;}
    }
    HOLD_REQUIRE(slot>=0&&key_owner_count(s,weight)==1&&dm1heal_open_inventory(s,fb,1)&&
        dm1heal_click_slot(s,fb,slot)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==weight&&
        s->world.party.champions[1].inventory[slot]==THING_NONE&&dm1heal_close_inventory(s,fb,1),
        "ordinary inventory retrieves one genuine previously looted Screamer Slice");
    unsigned char *foodRaw=s->world.things->rawThingData[THING_TYPE_JUNK]+THING_GET_INDEX(weight)*4;
    memcpy(foodPayload,foodRaw+2,2);
    uint32_t due=s->world.gameTick+original.value;int effect=reverted?1:0;
    int partyOnPad=s->world.party.mapX==px&&s->world.party.mapY==py;
    int eventsBefore=dm1gold_events(s,tx,ty,effect,due);
    uint32_t beforeDropTick=s->world.gameTick;
    /* Source G0462 cell0 drops on the party square; cell2 is in front. */
    int drop=dm1heal_click(s,fb,partyOnPad?64:120,partyOnPad?158:133);
    fprintf(stderr,"actual HOLD%d drop partyOnPad%d weight%04x tick%u->%u delay%u target%d,%d effect%d queued%d->%d owners%d\n",
        sensor,partyOnPad,weight,beforeDropTick,s->world.gameTick,original.value,tx,ty,effect,eventsBefore,
        dm1gold_events(s,tx,ty,effect,due),key_owner_count(s,weight));
    HOLD_REQUIRE(drop&&s->world.gameTick==beforeDropTick+1&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
        chain_has(s,1,px,py,weight)&&key_owner_count(s,weight)==1&&
        dm1topaz_word(foodRaw)==s->world.things->junks[THING_GET_INDEX(weight)].next&&
        memcmp(foodPayload,foodRaw+2,2)==0&&memcmp(sensorPayload,sensorRaw+2,6)==0&&
        dm1gold_events(s,tx,ty,effect,due)==eventsBefore+(!partyOnPad&&original.value>0?1:0),
        "real drop links food/raw owner; an existing party suppresses the event, otherwise exact HOLD fires");
    idle(s,16);
    HOLD_REQUIRE((sensor==8?(dm1gold_square(s,tx,ty)&7)==0:(dm1gold_square(s,tx,ty)&8)==0)&&
        chain_has(s,1,px,py,weight)&&key_owner_count(s,weight)==1&&dm1iron_party_alive(s),
        "real source door/pit closes its obstruction while the genuine weight remains on the pad");
    *outWeight=weight;
    return 1;
}

static int dm1hold_portal(M11_GameViewState *s,M12_MenuInput command,int index,
                         int entryX,int entryY,int targetX,int targetY,int direction)
{
    const struct DungeonTeleporter_Compat original=s->world.things->teleporters[index];
    unsigned char raw[6];memcpy(raw,s->world.things->rawThingData[THING_TYPE_TELEPORTER]+index*6,6);
    HOLD_REQUIRE(chain_has(s,1,entryX,entryY,(unsigned short)(0x400|index))&&original.scope==3&&
        original.absoluteRotation&&original.rotation==direction&&original.targetMapIndex==1&&
        original.targetMapX==targetX&&original.targetMapY==targetY&&(dm1gold_square(s,entryX,entryY)&8),
        "the active original party portal owns its exact absolute target and rotation");
    unsigned char beforeCells[3],beforeDirections[3];
    int delta=(direction+4-s->world.party.direction)&3;
    for(int i=0;i<3;i++){beforeCells[i]=s->world.party.champions[i].cell;beforeDirections[i]=s->world.party.champions[i].direction;}
    HOLD_REQUIRE(input(s,command)&&pose(s,1,targetX,targetY,direction)&&
        memcmp(raw,s->world.things->rawThingData[THING_TYPE_TELEPORTER]+index*6,6)==0&&dm1iron_party_alive(s),
        "ordinary movement actually teleports the living party and preserves the original raw portal");
    for(int i=0;i<3;i++) {
        fprintf(stderr,"actual TP%d hero%d delta%d cell%u->%u direction%u->%u\n",index,i,delta,beforeCells[i],s->world.party.champions[i].cell,beforeDirections[i],s->world.party.champions[i].direction);
    }
    for(int i=0;i<3;i++) {
        HOLD_REQUIRE(s->world.party.champions[i].cell==((beforeCells[i]+delta)&3)&&
            s->world.party.champions[i].direction==((beforeDirections[i]+delta)&3),
            "source F0284 rotates every present champion cell and individual direction by the same party delta");
    }
    fprintf(stderr,"actual party TP%d entry%d,%d -> map1%d,%d,d%d tick%u\n",index,entryX,entryY,targetX,targetY,direction,s->world.gameTick);
    return 1;
}

static int dm1_pc34_hold_teleporter_route_real(M11_GameViewState *s,unsigned char *fb)
{
    unsigned short weightDoor=THING_NONE,weightPit=THING_NONE;
    unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
    HOLD_REQUIRE(pose(s,1,22,3,0)&&dm1iron_party_alive(s)&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
        "resume the genuinely reached six-Screamer Gold-gate endpoint");
    HOLD_REQUIRE(dm1hold_collect_food(s,fb)&&dm1heal_walk(s,1,25,1,0),
        "walk onto the actual unweighted HOLD pad through ordinary input");
    idle(s,16);
    HOLD_REQUIRE((dm1gold_square(s,27,0)&7)==0&&
        dm1hold_food_weight(s,fb,8,25,1,27,0,0,&weightDoor),
        "real party opens the original zero-delay HOLD door and genuine food supplies its weight");
    HOLD_REQUIRE(dm1gold_steps(s,M12_MENU_INPUT_UP,1)&&pose(s,1,25,0,0)&&
        dm1emerald_pad_effects(&s->lastDm1V1MovementPipelineResult.core.leaveEffects,8)==0&&
        (dm1gold_square(s,27,0)&7)==0&&chain_has(s,1,25,1,weightDoor),
        "ordinary departure with actual weight sends no CLEAR and leaves the door truly open");
    HOLD_REQUIRE(dm1hold_mummy(s,fb)&&dm1heal_walk(s,1,29,3,1)&&chain_has(s,1,25,1,weightDoor)&&
        (dm1gold_square(s,27,0)&7)==0&&dm1hold_portal(s,M12_MENU_INPUT_UP,3,30,3,30,1,0),
        "leave the real weight behind, cross door27,0 and enter party portal3");
    HOLD_REQUIRE(chain_has(s,1,30,1,0x283a)&&key_owner_count(s,0x283a)==1&&
        dm1gold_pick_key(s,fb,30,1,0x283a,184)&&
        dm1hold_portal(s,M12_MENU_INPUT_STRAFE_RIGHT,4,31,1,29,4,1),
        "pick the actual original Gold from its Apple pile and traverse party portal4");
    HOLD_REQUIRE(dm1heal_walk(s,1,28,4,2)&&dm1iron_use_key(s,fb,0x283a,184,4,28,5,27,4)&&
        dm1heal_walk(s,1,24,3,1),
        "consume that same original Gold and pass its real OnceOnly door to the inverted pad approach");
    HOLD_REQUIRE(dm1gold_square(s,24,5)==0x48&&dm1heal_walk(s,1,25,3,1)&&
        !(dm1gold_square(s,24,5)&8)&&dm1hold_food_weight(s,fb,140,25,3,24,5,1,&weightPit)&&
        dm1gold_steps(s,M12_MENU_INPUT_DOWN,1)&&pose(s,1,24,3,1)&&
        dm1emerald_pad_effects(&s->lastDm1V1MovementPipelineResult.core.leaveEffects,140)==0&&
        dm1heal_walk(s,1,24,6,2),
        "a second real food weight holds the inverted pit shut before the actual safe crossing");
    HOLD_REQUIRE(pose(s,1,24,6,2)&&dm1iron_party_alive(s)&&weightDoor!=weightPit&&
        chain_has(s,1,25,1,weightDoor)&&chain_has(s,1,25,3,weightPit)&&
        key_owner_count(s,weightDoor)==1&&key_owner_count(s,weightPit)==1&&
        key_owner_count(s,0x283a)==0&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
        key_owner_count(s,katana)==1&&s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana&&
        (dm1gold_square(s,27,0)&7)==0&&(dm1gold_square(s,27,4)&7)==0&&!(dm1gold_square(s,24,5)&8),
        "both original HOLD targets stay traversable with distinct genuine floor weights and original gear");
    fprintf(stderr,"HOLD/portal endpoint map1=24,6,S tick%u HP=%u/%u/%u weights=%04x/%04x\n",s->world.gameTick,
        s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,weightDoor,weightPit);
    return 1;
}
#undef HOLD_REQUIRE
#endif
