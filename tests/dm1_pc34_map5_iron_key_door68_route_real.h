/* Actual PC34 Iron-key pickup and Door68 passage after the Riddle Room.
 * Counter135 owns Door68 SET; counter616 owns the C06/local549 rotation.
 * No invented button, destructive door action or placed key is permitted. */
#ifndef DM1_PC34_MAP5_IRON_KEY_DOOR68_ROUTE_REAL_H
#define DM1_PC34_MAP5_IRON_KEY_DOOR68_ROUTE_REAL_H
#define IK_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Iron68 route: %s map%d:%d,%d,d%d GT%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);dm1m4_frontier(s);return 0;}}while(0)
static int dm1_pc34_map5_iron_key_door68_route_real(M11_GameViewState *s,unsigned char *fb)
{
 IK_REQUIRE(pose(s,5,12,18,0)&&dm1wt_poison(s)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,"resume the actual Riddle endpoint with the living party and empty cursor");
 dm1m4_frontier(s);
 unsigned short retained[3*CHAMPION_SLOT_COUNT];int count=0;
 for(int h=0;h<3;h++)for(int k=0;k<CHAMPION_SLOT_COUNT;k++){unsigned short t=s->world.party.champions[h].inventory[k];if(t!=THING_NONE){IK_REQUIRE(dm1cavern_owners(s,t)==1,"all prior genuine inventory owners remain unique");retained[count++]=t;}}
 unsigned char *door=s->world.things->rawThingData[0]+68*4,doorBefore[4];memcpy(doorBefore,door,4);
 unsigned char *sq=&s->world.dungeon->tiles[5].squareData[13*s->world.dungeon->maps[5].height+20];
 IK_REQUIRE(chain_has(s,5,13,20,0x0044)&&dm1topaz_word(door+2)==0x0020&&!s->world.things->doors[68].button&&!s->world.things->doors[68].meleeDestructible&&!s->world.things->doors[68].magicDestructible&&(*sq&7)==0,"counter135's actual C10/C01 sequence opened the original buttonless nondestructible Door68");
 IK_REQUIRE(dm1rr_walk(s,12,19,1)&&F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,5,13,19)==0xce25&&dm1g3_sensor(s,549,0xce26,0x0005,0x0880,0x0010)&&dm1g3_sensor(s,550,0xe911,0x0000,0xe880,0x0000)&&s->world.things->sensors[549].next==0xce26&&s->world.things->sensors[550].next==0xe911,"actual counter616 C06 triggered source local549 rotation with exact native raw/typed links");
 unsigned char *key=s->world.things->rawThingData[10]+273*4;unsigned char payload[2];memcpy(payload,key+2,2);
 IK_REQUIRE(chain_has(s,5,13,19,0xe911)&&dm1topaz_word(key+2)==0x0089&&s->world.things->junks[273].type==9&&M11_GameView_GetObjectIconIndexForThing(s,0xe911)==176&&dm1cavern_owners(s,0xe911)==1,"the actual original JUNK273/subtype9 Iron176 has one physical alcove owner");
 M11_Dm1FloorItemHostPresentationReceipt receipt;M11_GameView_Draw(s,fb,320,200);M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&receipt);
 IK_REQUIRE(receipt.valid&&receipt.destinationPixelsChanged&&dm1heal_click(s,fb,receipt.destinationX+receipt.destinationW/2,receipt.destinationY+receipt.destinationH/2)&&(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x2911&&!chain_has(s,5,13,19,0xe911)&&dm1cavern_owners(s,0xe911)==1&&dm1topaz_word(key)==s->world.things->junks[273].next&&memcmp(payload,key+2,2)==0,"actual F0115 alcove pixels transfer the exact original Iron key to one real cursor owner");
 IK_REQUIRE(s->world.things->sensors[550].next==THING_ENDOFLIST&&dm1topaz_word(s->world.things->rawThingData[3]+550*8)==THING_ENDOFLIST&&dm1gem_store(s,fb)&&dm1cavern_owners(s,0xe911)==1,"genuine unlink preserves the source alcove list and ordinary inventory input stows the same Iron lifetime");
 IK_REQUIRE(dm1rr_walk(s,12,20,1)&&dm1rr_walk(s,14,20,1)&&(*sq&7)==0&&memcmp(doorBefore,door,4)==0,"ordinary fresh-C04-aware movement crosses the genuinely open Door68 without altering its native C00");
 for(int k=0;k<count;k++)IK_REQUIRE(dm1cavern_owners(s,retained[k])==1,"the next Iron/passage checkpoint preserves every previous carried lifetime");
 const int icons[4]={49,129,134,127};for(int k=0;k<4;k++){unsigned short t;IK_REQUIRE(dm1m4_find_carried_icon(s,icons[k],&t),"all four recovered original riddle items stay genuinely carried");}
 IK_REQUIRE(dm1wt_poison(s)&&dm1cavern_owners(s,0x2911)==1,"the actual new Iron key remains unique beyond Door68");
 dm1m4_stats(s,"actualIron68");fprintf(stderr,"Iron68 PASS actual Iron2911/icon176 carried and buttonless Door68 passage map5:14,20E GT%u\n",s->world.gameTick);return 1;
}
#undef IK_REQUIRE
#endif
