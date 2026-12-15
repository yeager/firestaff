/* Natural original PC34 map2 route. MOVESENS.C F0275/F0276 retain live
 * occupancy; CLIKVIEW.C F0373/F0374 and CHEST.C F0334 own UI transfers. */
#ifndef DM1_PC34_MAP2_CENTRAL_CHEST_ROUTE_REAL_H
#define DM1_PC34_MAP2_CENTRAL_CHEST_ROUTE_REAL_H
#define CENTRAL_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Central chest route: %s at %d:(%d,%d,d%d) tick%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}}while(0)
static unsigned char dm1central_square(const M11_GameViewState *s,int x,int y)
{return s->world.dungeon->tiles[2].squareData[x*s->world.dungeon->maps[2].height+y];}
static int dm1central_group_on_square(const M11_GameViewState *s,int x,int y)
{
 unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,x,y);
 for(int n=0;t!=THING_NONE&&t!=THING_ENDOFLIST&&n<4096;n++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t))if(THING_GET_TYPE(t)==THING_TYPE_GROUP)return 1;
 return 0;
}
/* Count canonical container chains only after F0334 commits the UI cache. */
static int dm1central_owners(const M11_GameViewState *s,unsigned short item)
{
 int n=key_owner_count(s,item);
 for(int c=0;c<s->world.things->containerCount;c++) {
  if(s->world.things->containers[c].next==THING_NONE)continue;
  unsigned short t=s->world.things->containers[c].slot;
  for(int guard=0;t!=THING_NONE&&t!=THING_ENDOFLIST;guard++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t)) {
   if(guard>=4096)return -1;
   n+=(t&0x3fff)==(item&0x3fff);
  }
 }
 return n;
}
static int dm1central_walk_one(M11_GameViewState *s, int gx, int gy, int gd,int execute)
{
    enum { SIDE = 32, N = SIDE * SIDE * 4 };
    static const int moves[6] = {MOVE_FORWARD, MOVE_RIGHT, MOVE_BACKWARD,
                                MOVE_LEFT, MOVE_TURN_RIGHT, MOVE_TURN_LEFT};
    static const M12_MenuInput inputs[6] = {M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_RIGHT,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_TURN_RIGHT,
        M12_MENU_INPUT_TURN_LEFT};
    int queue[N], previous[N], via[N], head = 0, tail = 0, goal = -1;
    const int width = s->world.dungeon->maps[2].width, height = s->world.dungeon->maps[2].height;
    CENTRAL_REQUIRE(s->world.party.mapIndex == 2 && width > 0 && height > 0 &&
                     width <= SIDE && height <= SIDE && s->world.party.mapX >= 0 &&
                     s->world.party.mapY >= 0 && s->world.party.mapX < width &&
                     s->world.party.mapY < height,
                 "path search remains in the actually reached map2");
#define CENTRAL_NODE(x, y, d) (((((y) * SIDE) + (x)) << 2) | ((d) & 3))
    int start = CENTRAL_NODE(s->world.party.mapX, s->world.party.mapY, s->world.party.direction);
    for (int i = 0; i < N; ++i) previous[i] = -2;
    previous[start] = -1;
    queue[tail++] = start;
    struct PartyState_Compat projectedParty = s->world.party;
    while (head < tail) {
        int node = queue[head++], d = node & 3;
        int x = (node >> 2) % SIDE, y = (node >> 7) % SIDE;
        if (x == gx && y == gy && d == gd) { goal = node; break; }
        projectedParty.mapX = x;
        projectedParty.mapY = y;
        projectedParty.direction = d;
        for (int k = 0; k < 6; ++k) {
            struct MovementResult_Compat r;
            if (!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &projectedParty, moves[k], &r) ||
                r.newMapIndex != 2 || r.newMapX < 0 || r.newMapY < 0 ||
                r.newMapX >= width || r.newMapY >= height) continue;
            if (k < 4) {
                unsigned char square = dm1central_square(s, r.newMapX, r.newMapY);
                int element = (square & DUNGEON_SQUARE_MASK_TYPE) >> 5;
                if (element == DUNGEON_ELEMENT_STAIRS ||
                    (element == DUNGEON_ELEMENT_PIT && (square & 8) && !(square & 1)) ||
                    (element == DUNGEON_ELEMENT_TELEPORTER && (square & 8)) ||
                    dm1central_group_on_square(s, r.newMapX, r.newMapY)) continue;
            }
            int next = CENTRAL_NODE(r.newMapX, r.newMapY, r.newDirection);
            if (previous[next] == -2) {
                previous[next] = node;
                via[next] = k;
                queue[tail++] = next;
            }
        }
    }
    if (goal == start) return 1;
    if (goal < 0) {
        if(execute)fprintf(stderr, "Central chest route: no current unoccupied path to %d,%d\n", gx, gy);
        return 0;
    }
    if(!execute)return 1;
    while (previous[goal] != start) goal = previous[goal];
    int k = via[goal];
    struct MovementResult_Compat expected;
    CENTRAL_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &s->world.party, moves[k], &expected),
                 "the chosen route edge is still source-passable");
    int beforeX = s->world.party.mapX, beforeY = s->world.party.mapY;
    (void)M11_GameView_HandleInput(s, inputs[k]);
    if (M11_GameView_UsesDm1SourceCommandQueue(s))
        for (int guard = 0; guard < 64 && s->dm1V1MovementPipeline.commandQueue.count; ++guard)
            (void)M11_GameView_PollDm1SourceCommands(s);
    int reached = s->world.party.mapIndex == expected.newMapIndex &&
                  s->world.party.mapX == expected.newMapX && s->world.party.mapY == expected.newMapY &&
                  s->world.party.direction == expected.newDirection;
    int realNewBlocker = !reached && k < 4 && s->world.party.mapIndex == 2 &&
        s->world.party.mapX == beforeX && s->world.party.mapY == beforeY &&
        s->lastDm1V1MovementPipelineResult.core.movementBlocked &&
        dm1central_group_on_square(s, expected.newMapX, expected.newMapY) == 1;
    for (int i = 0; i < 5; ++i) (void)M11_GameView_AdvanceIdleTick(s);
    CENTRAL_REQUIRE(reached || realNewBlocker,
                 "ordinary movement either reaches its pose or observes a real new creature blocker");
    /* A real blocked edge is not accepted as passage: the outer bounded
     * loop must read the new group owner and plan again. */
#undef CENTRAL_NODE
    return 1;
}

static int dm1central_walk(M11_GameViewState *s,int x,int y,int d)
{
    for(int step=0;step<256&&!pose(s,2,x,y,d);step++)
        CENTRAL_REQUIRE(dm1iron_party_alive(s)&&dm1central_walk_one(s,x,y,d,1),
            "replan every ordinary source movement against current physical C04 occupancy");
    return pose(s,2,x,y,d);
}

static int dm1_pc34_map2_central_chest_route_real(M11_GameViewState *s,unsigned char *fb)
{
 static const unsigned short contents[]={0x28d2,0x28d1,0x1c05,0x1c04,0x2819,0x2818};
 unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND],flask=THING_NONE;int flaskSlot=-1;
 for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
  unsigned short t=s->world.party.champions[2].inventory[slot];
  if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_POTION&&s->world.things->potions[THING_GET_INDEX(t)].type==20){flask=t;flaskSlot=slot;break;}
 }
 CENTRAL_REQUIRE(flaskSlot>=0&&key_owner_count(s,flask)==1,"preserve WUUF original empty flask before the central route");
 CENTRAL_REQUIRE(pose(s,2,1,30,1)&&dm1iron_party_alive(s),"resume the real first descent");
 CENTRAL_REQUIRE(chain_has(s,2,16,13,0x6401)&&s->world.things->containers[1].slot==contents[0],"original central chest starts on its actual map2 floor");
 for(int i=0;i<6;i++) {
  unsigned short next=i==5?THING_ENDOFLIST:contents[i+1];
  int type=THING_GET_TYPE(contents[i]),index=THING_GET_INDEX(contents[i]);
  CENTRAL_REQUIRE(F0512_DUNGEON_GetThingNext_Compat(s->world.things,contents[i])==next&&dm1topaz_word(s->world.things->rawThingData[type]+index*4)==next&&dm1central_owners(s,contents[i])==1,"exact raw/typed original chest content chain has one owner each");
 }
 CENTRAL_REQUIRE(M11_GameView_GetObjectIconIndexForThing(s,0x2819)==127&&M11_GameView_GetObjectIconIndexForThing(s,0x2818)==127,"both original gold coins are coins, not keys");
 CENTRAL_REQUIRE(s->world.things->scrolls[5].textStringThingIndex==41&&s->world.things->scrolls[4].textStringThingIndex==39&&
  (dm1topaz_word(s->world.things->rawThingData[THING_TYPE_SCROLL]+5*4+2)&0x3ff)==41&&
  (dm1topaz_word(s->world.things->rawThingData[THING_TYPE_SCROLL]+4*4+2)&0x3ff)==39&&
  s->world.things->junks[210].type==29&&s->world.things->junks[209].type==32,
  "original Apple/Cheese subtypes and both raw/typed scroll TextString identities remain exact");
 static const int route[][3]={{15,30,0},{15,20,3},{14,20,0},{14,17,1},{16,17,0},{16,14,0}};
 for(unsigned i=0;i<sizeof(route)/sizeof(route[0]);i++)CENTRAL_REQUIRE(dm1central_walk(s,route[i][0],route[i][1],route[i][2]),"walk actual corridor against live group occupancy");
 M11_Dm1FloorItemHostPresentationReceipt r;
 M11_GameView_Draw(s,fb,320,200);M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
 CENTRAL_REQUIRE(r.valid&&r.floorItemLane&&dm1heal_click(s,fb,r.destinationX+r.destinationW/2,r.destinationY+r.destinationH/2)&&
  (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x2401&&!chain_has(s,2,16,13,0x6401),"pointer picks the genuinely rendered central chest");
 CENTRAL_REQUIRE(dm1heal_open_inventory(s,fb,0)&&dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&s->v1OpenChestSlotsValid&&(s->v1OpenChestThing&0x3fff)==0x2401,"ordinary action hand equip opens the original central chest");
 for(int i=0;i<6;i++)CENTRAL_REQUIRE(s->v1OpenChestSlots[i]==contents[i],"live chest panel retains all six original contents in source order");
 for(int i=6;i<8;i++)CENTRAL_REQUIRE(s->v1OpenChestSlots[i]==THING_NONE,"remaining actual chest panel slots are empty");
 /* Preserve the outgoing original CHANI weapon through ordinary backpack UI. */
 unsigned short outgoing=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
 if(outgoing!=THING_NONE) {
  int stored=0;
  for(int slot=CHAMPION_SLOT_BACKPACK_1;slot<=CHAMPION_SLOT_BACKPACK_17&&!stored;slot++) {
   if(slot==CHAMPION_SLOT_HAND_LEFT||slot==CHAMPION_SLOT_HAND_RIGHT||s->world.party.champions[0].inventory[slot]!=THING_NONE)continue;
   stored=dm1heal_click_slot(s,fb,slot)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE;
  }
  CENTRAL_REQUIRE(stored,"preserve outgoing original weapon in a genuinely empty backpack slot");
 }
 CENTRAL_REQUIRE(dm1heal_close_inventory(s,fb,0),"closing actual chest commits source F0334 contents");
 for(int i=0;i<6;i++)CENTRAL_REQUIRE(dm1central_owners(s,contents[i])==1&&F0512_DUNGEON_GetThingNext_Compat(s->world.things,contents[i])==(i==5?THING_ENDOFLIST:contents[i+1]),"committed original chest contents keep exact chain and unique ownership");
 CENTRAL_REQUIRE(dm1topaz_word(s->world.things->rawThingData[THING_TYPE_CONTAINER]+8+2)==contents[0]&&s->world.things->containers[1].slot==contents[0],"F0334 retains exact raw and typed container Slot");
 CENTRAL_REQUIRE(dm1central_owners(s,0x6401)==1&&dm1central_walk(s,14,17,0)&&dm1iron_party_alive(s)&&s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana&&key_owner_count(s,katana)==1&&key_owner_count(s,flask)==1&&s->world.party.champions[2].inventory[flaskSlot]==flask,"central endpoint retains the real chest, Katana and living party");
 static const int doors[][3]={{13,11,23},{15,11,24},{10,14,28},{10,16,27},{18,14,25},{18,16,26}};
 for(unsigned i=0;i<sizeof(doors)/sizeof(doors[0]);i++)CENTRAL_REQUIRE((dm1central_square(s,doors[i][0],doors[i][1])&7)==4&&chain_has(s,2,doors[i][0],doors[i][1],(unsigned short)doors[i][2])&&s->world.things->doors[doors[i][2]].button&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_DOOR]+doors[i][2]*4+2)==0x60,"all six original branch button doors remain closed and unchanged");
 fprintf(stderr,"actual central chest endpoint map2=14,17,N tick%u HP%u/%u/%u\n",s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
 return 1;
}
#undef CENTRAL_REQUIRE
#endif
