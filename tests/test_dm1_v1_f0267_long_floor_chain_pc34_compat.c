/* Source-only native runtime regression. Include the actual M10 TU to reach
 * its existing static F0267 boundary; no public engine wrapper is introduced.
 * MOVESENS.C F0266:286-305 and PROJEXPL.C F0218:630-640 traverse through END. */
#ifndef UNLINK_REVIEW_CORE
#define UNLINK_REVIEW_CORE "../src/memory/memory_tick_orchestrator_pc34_compat.c"
#endif
#include UNLINK_REVIEW_CORE
#include "dm1_v1_resident_tp_fixture.h"
static ResidentTpFixture f;
static unsigned char collisionReceipt[sizeof(ResidentTpFixture)+sizeof(struct TickResult_Compat)];
static size_t collisionReceiptLength;
static struct DungeonTextString_Compat texts[64];
static unsigned char rawTexts[256];
static int setup(int textCount)
{
 RT_CHECK(rt_init(&f,0));
 /* Move the unrelated original TP through actual list operations so the
  * admitted source really is64 Text rows followed by its one live C04. */
 RT_CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(&f.dungeon,&f.things,0x1000,THING_ENDOFLIST,0,1,1));
 RT_CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(&f.dungeon,&f.things,0x0400,THING_ENDOFLIST,0,1,1));
 f.squares[0][0]=DUNGEON_ELEMENT_CORRIDOR<<5;
 RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,0x0400,THING_ENDOFLIST,0,0,0));
 f.squares[0][4]=DUNGEON_ELEMENT_CORRIDOR<<5;
 f.squares[0][7]=DUNGEON_ELEMENT_CORRIDOR<<5; /* destination2,1 */
 memset(texts,0,sizeof(texts));memset(rawTexts,0,sizeof(rawTexts));
 f.things.textStrings=texts;f.things.textStringCount=f.things.thingCounts[2]=f.dungeon.header.thingCounts[2]=textCount;f.things.rawThingData[2]=rawTexts;
 for(int i=0;i<textCount;i++){texts[i].next=THING_ENDOFLIST;rt_word(rawTexts+i*4,THING_ENDOFLIST);RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,(unsigned short)(0x0800|i),THING_ENDOFLIST,0,1,1));}
 RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,0x1000,THING_ENDOFLIST,0,1,1));
 if(textCount)RT_CHECK(texts[textCount-1].next==0x1000);
 return 1;
}
static int census(int expectedSource,int expectedDestination,int raw)
{
 unsigned char seen[16*1024]={0};int source=0,dest=0,total=0,nodes=0;
 for(int m=0;m<2;m++)for(int x=0;x<f.maps[m].width;x++)for(int y=0;y<f.maps[m].height;y++){
  unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,m,x,y);
  while(t!=THING_ENDOFLIST){
   int type=THING_GET_TYPE(t),i=THING_GET_INDEX(t);unsigned short next;const unsigned char *r=NULL;
   RT_CHECK(t!=THING_NONE&&nodes++<16*1024&&!seen[t&0x3fff]);seen[t&0x3fff]=1;
   if(type==THING_TYPE_TEXTSTRING){RT_CHECK(i<64);next=texts[i].next;r=rawTexts+4*i;}
   else if(type==THING_TYPE_GROUP){RT_CHECK(i==0);next=f.groups[0].next;r=f.rawGroups;total++;source+=m==0&&x==1&&y==1;dest+=m==0&&x==2&&y==1;}
   else if(type==THING_TYPE_TELEPORTER){RT_CHECK(i==0);next=f.tp.next;r=f.rawTp;}
   else if(type==THING_TYPE_PROJECTILE){RT_CHECK(i==0);next=f.c14.next;r=f.rawC14;}
   else {RT_CHECK(0);return 0;}
   if(raw)RT_CHECK(next==F0512_DUNGEON_GetThingNext_Compat(&f.things,t)&&next==rt_read(r));t=next;
  }
 }
 RT_CHECK(source==expectedSource&&dest==expectedDestination&&total==expectedSource+expectedDestination);return 1;
}

/* Synthetic public-API launch; source MOVESENS F0266 excludes initial C48.
 * Advance it genuinely to C49 before testing creature/projectile contact. */
static int birth(void)
{
 struct ProjectileCreateInput_Compat in;struct TickResult_Compat r;int slot=-1;
 memset(&in,0,sizeof(in));csb_v1_projectile_speed_normalization_set(0);
 in.category=PROJECTILE_CATEGORY_MAGICAL;in.subtype=PROJECTILE_SUBTYPE_POISON_BOLT;
 in.ownerKind=PROJECTILE_OWNER_CHAMPION;in.ownerIndex=0;in.mapIndex=0;in.mapX=in.mapY=1;
 in.direction=DIR_EAST;in.cell=0;in.kineticEnergy=12;in.attack=4;in.stepEnergy=1;
 in.currentTick=100;in.firstMoveGraceFlag=1;in.associatedThing=0xff86;
 RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot)&&slot==0);
 RT_CHECK(rt_dispatch(&f,101,&r));
 fprintf(stderr,"birth GT%d cell%d XY%d,%d KE%d attack%d rawNext%04x C49%d\n",f.world.gameTick,f.world.projectiles.entries[0].cell,f.world.projectiles.entries[0].mapX,f.world.projectiles.entries[0].mapY,f.c14.kineticEnergy,f.c14.attack,f.c14.next,rt_c49_index(&f));
 RT_CHECK(rt_c49_index(&f)>=0&&f.world.projectiles.entries[0].mapX==1&&f.world.projectiles.entries[0].mapY==1&&f.world.projectiles.entries[0].cell==1);
 RT_CHECK(census(1,0,1));return 1;
}
static int physicalC14(void)
{
 int n=0,s=0;unsigned char seen[16384]={0};
 for(int m=0;m<2;m++)for(int x=0;x<f.maps[m].width;x++)for(int y=0;y<f.maps[m].height;y++){
 unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,m,x,y);
 while(t!=THING_ENDOFLIST){RT_CHECK(t!=THING_NONE&&s++<16384&&!seen[t&0x3fff]);seen[t&0x3fff]=1;n+=THING_GET_TYPE(t)==THING_TYPE_PROJECTILE;t=F0512_DUNGEON_GetThingNext_Compat(&f.things,t);}}
 return n;
}
static int impact_run(int textCount,int auth,int cycle)
{
 struct TimelineEvent_Compat ev;struct TickResult_Compat r;int count=-1;
 RT_CHECK(setup(textCount)&&birth()&&physicalC14()==1);
 if(cycle){
  /* Malformed synthetic input after genuine launch: cycle through the exact
   * allocated C14. Authentication must reject before any impact mutation. */
  f.c14.next=0x0800;rt_word(f.rawC14,0x0800);
  struct GameWorld_Compat before=f.world;unsigned char raw[8];memcpy(raw,f.rawC14,8);
  struct DungeonProjectile_Compat typed=f.c14;unsigned short heads[8];memcpy(heads,f.heads,sizeof(heads));
  int ok=dm1_v1_f0218_count_authenticated_c14_at_cell_pc34(&f.dungeon,&f.things,&f.world.projectiles,0,1,1,1,&count);
  fprintf(stderr,"CYCLE auth%d count%d\n",ok,count);
  RT_CHECK(!ok&&count==0&&!memcmp(&before,&f.world,sizeof(before))&&!memcmp(raw,f.rawC14,8)&&!memcmp(&typed,&f.c14,sizeof(typed))&&!memcmp(heads,f.heads,sizeof(heads)));
  return 1;
 }
 if(auth){int ok=dm1_v1_f0218_count_authenticated_c14_at_cell_pc34(&f.dungeon,&f.things,&f.world.projectiles,0,1,1,1,&count);fprintf(stderr,"AUTH ok%d count%d\n",ok,count);RT_CHECK(ok&&count==1);return 1;}
 memset(&ev,0,sizeof(ev));memset(&r,0,sizeof(r));ev.kind=TIMELINE_EVENT_CREATURE_REACTION;ev.mapIndex=0;ev.mapX=ev.mapY=1;ev.aux0=0;ev.aux1=f.groups[0].creatureType;ev.aux2=37;ev.fireAtTick=101;
 int outcome=orch_apply_creature_tick_group_move_f0267_compat(&f.world,&ev,&r,DIR_EAST,1,NULL);
 fprintf(stderr,"IMPACT texts%d outcome%d HP%d RNG%08x C14next%04x event%04x live%d physical%d queue%d\n",textCount,outcome,f.groups[0].health[0],f.world.masterRng.seed,f.c14.next,f.c14.eventIndex,f.world.projectiles.entries[0].reserved3,physicalC14(),f.world.timeline.count);
 RT_CHECK(f.groups[0].health[0]>0&&f.groups[0].health[0]<100);
 RT_CHECK(f.c14.next==THING_NONE&&rt_read(f.rawC14)==THING_NONE&&f.c14.eventIndex==THING_NONE&&rt_read(f.rawC14+6)==THING_NONE);
 RT_CHECK(!f.world.projectiles.entries[0].reserved3&&physicalC14()==0&&rt_c49_index(&f)<0);
 RT_CHECK(outcome==ORCH_REACTION_MOVE_LOCAL&&census(0,1,1));
 RT_CHECK(f.groups[0].count==0&&f.groups[0].slot==THING_ENDOFLIST&&f.world.creatureAICount==1&&f.world.creatureAI[0].reserved0==0&&f.world.creatureAI[0].groupMapX==2&&f.world.creatureAI[0].groupMapY==1);
 for(int i=0;i<f.world.timeline.count;i++){const struct TimelineEvent_Compat *e=f.world.timeline.events+i;RT_CHECK(e->kind!=TIMELINE_EVENT_PROJECTILE_MOVE);}
 RT_CHECK(rt_read(f.rawGroups)==f.groups[0].next&&rt_read(f.rawGroups+2)==f.groups[0].slot&&rt_read(f.rawGroups+6)==f.groups[0].health[0]);
 RT_CHECK(f.world.pc34ActiveGroupSourceSlotValid[0]&&f.world.pc34ActiveGroupSourceSlot[0]==3);
 /* Full deterministic collision receipts: runner compares byte-for-byte short
  * and long chains, rather than recoding the impact solver as its oracle. */
 collisionReceiptLength=0;
 #define PUT(object) do { RT_CHECK(collisionReceiptLength+sizeof(object)<=sizeof(collisionReceipt)); memcpy(collisionReceipt+collisionReceiptLength,&(object),sizeof(object));collisionReceiptLength+=sizeof(object); } while(0)
 PUT(f.groups[0]);PUT(f.rawGroups);PUT(f.c14);PUT(f.rawC14);PUT(f.world.projectiles.entries[0]);PUT(f.world.creatureAI[0]);PUT(f.world.masterRng);PUT(f.world.timeline.count);PUT(f.tp);PUT(f.rawTp);PUT(r);
 for(int i=0;i<f.world.timeline.count;i++)PUT(f.world.timeline.events[i]);
 #undef PUT
 printf("RESULT HP%d RNG%08x queue%d\n",f.groups[0].health[0],f.world.masterRng.seed,f.world.timeline.count);
 return 1;
}
static int unlink_run(const char *mode)
{
 struct TimelineEvent_Compat ev;struct TickResult_Compat result;
 struct RngState_Compat rng;int typed=!strcmp(mode,"typed-only"),cycle=!strcmp(mode,"cycle"),rawUnlink=!strcmp(mode,"raw-unlink");
 RT_CHECK(setup(64)&&census(1,0,1));rng=f.world.masterRng;
 if(typed){for(int i=0;i<16;i++){f.things.rawThingData[i]=NULL;f.things.thingCounts[i]=0;}}
 if(cycle){texts[63].next=0x0800;rt_word(rawTexts+252,0x0800);}
 memset(&ev,0,sizeof(ev));memset(&result,0,sizeof(result));
 ev.kind=TIMELINE_EVENT_CREATURE_REACTION;ev.mapIndex=0;ev.mapX=ev.mapY=1;
 ev.aux0=0;ev.aux1=f.groups[0].creatureType;ev.aux2=37;ev.fireAtTick=100;
 if(typed||cycle||rawUnlink){
  struct OrchThingUnlinkReceipt_Compat receipt;struct DungeonTextString_Compat before[64];unsigned char beforeRaw[256];unsigned short beforeHeads[8],beforeColumns[7];memcpy(before,texts,sizeof(texts));memcpy(beforeRaw,rawTexts,sizeof(rawTexts));memcpy(beforeHeads,f.heads,sizeof(f.heads));memcpy(beforeColumns,f.columns,sizeof(f.columns));
  int ok=orch_unlink_thing_from_square_with_receipt_compat(&f.world,0,1,1,0x1000,&receipt);
  if(cycle){RT_CHECK(!ok&&!memcmp(before,texts,sizeof(texts))&&texts[63].next==0x0800&&!memcmp(beforeRaw,rawTexts,sizeof(rawTexts))&&!memcmp(beforeHeads,f.heads,sizeof(f.heads))&&!memcmp(beforeColumns,f.columns,sizeof(f.columns)));}
  else {RT_CHECK(ok&&receipt.valid&&receipt.previousThing==0x083f&&receipt.nextThing==THING_ENDOFLIST&&census(0,0,!typed));RT_CHECK(texts[63].next==THING_ENDOFLIST);if(rawUnlink)RT_CHECK(rt_read(rawTexts+252)==THING_ENDOFLIST&&f.groups[0].next==THING_ENDOFLIST&&rt_read(f.rawGroups)==THING_ENDOFLIST);}
 }else{
  (void)F0732_COMBAT_RngRandom_Compat(&rng,65536); /* F0266:273 */
  int outcome=orch_apply_creature_tick_group_move_f0267_compat(&f.world,&ev,&result,DIR_EAST,1,NULL);
  fprintf(stderr,"directF0267 outcome%d expectedLOCAL%d emissions%d\n",outcome,ORCH_REACTION_MOVE_LOCAL,result.emissionCount);
  RT_CHECK(outcome==ORCH_REACTION_MOVE_LOCAL&&census(0,1,1));
  RT_CHECK(texts[63].next==THING_ENDOFLIST&&rt_read(rawTexts+252)==THING_ENDOFLIST);
  RT_CHECK(f.world.creatureAICount==1&&f.world.creatureAI[0].reserved0==0&&f.world.creatureAI[0].groupMapIndex==0&&f.world.creatureAI[0].groupMapX==2&&f.world.creatureAI[0].groupMapY==1);
  RT_CHECK(f.groups[0].health[0]==100&&f.groups[0].count==0&&f.groups[0].slot==THING_ENDOFLIST&&f.groups[0].next==THING_ENDOFLIST);
 }
 RT_CHECK(rng.seed==f.world.masterRng.seed);return 1;
}

static int compare(void)
{
 static unsigned char shortReceipt[sizeof(collisionReceipt)];size_t length;
 RT_CHECK(impact_run(0,0,0));length=collisionReceiptLength;memcpy(shortReceipt,collisionReceipt,length);
 RT_CHECK(impact_run(64,0,0));RT_CHECK(length==collisionReceiptLength&&!memcmp(shortReceipt,collisionReceipt,length));return 1;
}
int main(int argc,char **argv)
{
 const char *mode=argc>1?argv[1]:"compare";
 if(!strcmp(mode,"compare"))return compare()?0:1;
 if(!strcmp(mode,"group")||!strcmp(mode,"typed-only")||!strcmp(mode,"raw-unlink")||!strcmp(mode,"cycle"))return unlink_run(mode)?0:1;
 return impact_run(strstr(mode,"long")?64:0,strstr(mode,"auth")!=NULL,strstr(mode,"cycle")!=NULL)?0:1;
}
