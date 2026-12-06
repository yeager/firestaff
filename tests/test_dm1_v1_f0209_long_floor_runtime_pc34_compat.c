/* Source-shaped synthetic dispatch, not original-media evidence. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_offparty_edition_policy.h"
static ResidentTpFixture f;
static struct DungeonTextString_Compat texts[64];
static unsigned char rawTexts[64*4];
static int setup(int flux)
{
 DM1OffPartySourcePolicy p;int bound;struct TickResult_Compat r;
 RT_CHECK(rt_init(&f,0));
 RT_CHECK(dm1_v1_offparty_source_policy_bind_admitted_graphics(1,"fa6b1aa29e191418713bf2cda93d962e",&bound,&p));
 f.dungeon.dm1OffPartyEditionPolicyBound=bound;f.dungeon.dm1OffPartyEditionPolicy=p.timing;
 f.dungeon.dm1G0380AddressMode=p.addressMode;f.dungeon.dm1G0380NativeEndian=p.nativeEndian;
 if(flux){f.groups[0].creatureType=CREATURE_TYPE_LORD_CHAOS;rt_group_raw(&f,0);f.world.creatureAI[0].creatureType=CREATURE_TYPE_LORD_CHAOS;f.maps[0].allowedCreatureTypes[0]=f.maps[1].allowedCreatureTypes[0]=CREATURE_TYPE_LORD_CHAOS;}
 f.world.masterRng.seed=6; /* F0732: raw0x63856519 -> shifted0x8565 %4 == east. */
 f.tp.targetMapIndex=1;rt_word(f.rawTp+4,1<<8);
 RT_CHECK(rt_c08(&f,100,DM1_EFFECT_SET));RT_CHECK(rt_dispatch(&f,100,&r)==1);
 RT_CHECK(rt_ai_owners(&f)==0&&rt_group_owners(&f,1,1,0)==1);
 RT_CHECK(f.world.masterRng.seed==6&&f.world.timeline.count==1&&f.world.timeline.events[0].fireAtTick==101);
 memset(texts,0,sizeof(texts));memset(rawTexts,0,sizeof(rawTexts));
 f.things.textStrings=texts;f.things.textStringCount=f.things.thingCounts[2]=f.dungeon.header.thingCounts[2]=64;
 f.things.rawThingData[2]=rawTexts;
 for(int i=0;i<64;i++){texts[i].next=THING_ENDOFLIST;rt_word(rawTexts+4*i,THING_ENDOFLIST);}
 if(!flux)RT_CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(&f.dungeon,&f.things,0x1000,THING_ENDOFLIST,1,1,0));
 for(int i=0;i<64;i++)RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,(unsigned short)(0x0800|i),THING_ENDOFLIST,1,flux?2:1,0));
 if(flux){
  f.c15.next=THING_ENDOFLIST;f.c15.type=50;f.c15.centered=1;f.c15.attack=0;
  rt_word(f.rawC15,THING_ENDOFLIST);rt_word(f.rawC15+2,50|0x80);
  RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,0x3c00,THING_ENDOFLIST,1,2,0));
 }else RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,0x1000,THING_ENDOFLIST,1,1,0));
 RT_CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,1,flux?2:1,0)==0x0800);
 RT_CHECK(texts[63].next==(flux?0x3c00:0x1000)&&rt_read(rawTexts+63*4)==texts[63].next);
 return 1;
}
/* Independent complete physical census; legacy rt_group_owners has a
 * deliberately smaller fixture bound and is not used for long-chain proof. */
static int complete_census(int flux)
{
 unsigned char seen[16*1024]={0};int groups=0,nodes=0,textCount=0,cages=0,sourceGroups=0,destinationGroups=0,sourceTexts=0;
 for(int m=0;m<2;m++)for(int x=0;x<f.maps[m].width;x++)for(int y=0;y<f.maps[m].height;y++){
  unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,m,x,y);
  while(t!=THING_ENDOFLIST){
   int type=THING_GET_TYPE(t),i=THING_GET_INDEX(t);unsigned short next;const unsigned char *raw;
   RT_CHECK(t!=THING_NONE&&nodes++<16*1024&&!seen[t&0x3fff]);seen[t&0x3fff]=1;
   RT_CHECK(i<f.things.thingCounts[type]);
   switch(type){
    case THING_TYPE_TELEPORTER:raw=f.rawTp+6*i;next=f.tp.next;break;
    case THING_TYPE_TEXTSTRING:raw=rawTexts+4*i;next=texts[i].next;textCount++;if(m==1&&x==1&&y==0)sourceTexts++;break;
    case THING_TYPE_GROUP:raw=f.rawGroups+16*i;next=f.groups[i].next;groups++;if(m==1&&x==1&&y==0)sourceGroups++;if(m==1&&x==2&&y==0)destinationGroups++;RT_CHECK(m==1&&x==(flux?1:2)&&y==0);break;
    case THING_TYPE_EXPLOSION:raw=f.rawC15+4*i;next=f.c15.next;cages++;RT_CHECK(flux&&m==1&&x==2&&y==0);break;
    default:RT_CHECK(0);return 0;
   }
   RT_CHECK(next==rt_read(raw)&&next==F0512_DUNGEON_GetThingNext_Compat(&f.things,t));t=next;
  }
 }
 RT_CHECK(groups==1&&textCount==64&&cages==flux);
 RT_CHECK(sourceGroups==(flux?1:0)&&destinationGroups==(flux?0:1));
 if(!flux)RT_CHECK(sourceTexts==64&&texts[63].next==THING_ENDOFLIST&&rt_read(rawTexts+63*4)==THING_ENDOFLIST);
 fprintf(stderr,"complete physical census sourceGroups%d destinationGroups%d sourceTexts%d totalC04%d uniqueRows%d\n",sourceGroups,destinationGroups,sourceTexts,groups,nodes);
 return 1;
}
static int run(const char *mode)
{
 int flux=strstr(mode,"flux")!=NULL,bad=strstr(mode,"bad")!=NULL,cycle=strstr(mode,"cycle")!=NULL;
 struct TickResult_Compat r;struct DM1CreatureInfo_Compat info;struct RngState_Compat rng;
 unsigned char savedTexts[sizeof(rawTexts)],savedGroups[sizeof(f.rawGroups)],savedC15[4],savedSquares[sizeof(f.squares)];unsigned short savedHeads[8],savedColumns[7];
 RT_CHECK(setup(flux));
 if(bad||cycle){texts[63].next=bad?THING_NONE:0x0800;rt_word(rawTexts+63*4,texts[63].next);}
 rng=f.world.masterRng;memcpy(savedTexts,rawTexts,sizeof(rawTexts));memcpy(savedGroups,f.rawGroups,sizeof(f.rawGroups));memcpy(savedC15,f.rawC15,4);memcpy(savedSquares,f.squares,sizeof(f.squares));memcpy(savedHeads,f.heads,sizeof(f.heads));memcpy(savedColumns,f.columns,sizeof(f.columns));
 RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world,f.groups[0].creatureType,&info));
 (void)rt_dispatch(&f,101,&r); /* Public dispatch pops its own timer on rejection. */
 if(bad||cycle){
  RT_CHECK(f.world.masterRng.seed==rng.seed&&r.emissionCount==0&&f.world.timeline.count==0);
  RT_CHECK(!memcmp(savedTexts,rawTexts,sizeof(rawTexts))&&!memcmp(savedGroups,f.rawGroups,sizeof(f.rawGroups))&&!memcmp(savedC15,f.rawC15,4));
  RT_CHECK(!memcmp(savedSquares,f.squares,sizeof(f.squares))&&!memcmp(savedHeads,f.heads,sizeof(f.heads))&&!memcmp(savedColumns,f.columns,sizeof(f.columns)));
  RT_CHECK(f.world.pc34F0202FluxCageCount==0&&rt_ai_owners(&f)==0);return 1;
 }
 RT_CHECK(f.world.masterRng.seed==rng.seed*UINT32_C(0xBB40E62D)+UINT32_C(11));
 RT_CHECK(f.world.timeline.count==1&&f.world.timeline.events[0].aux2==37);
 int delay=info.movementTicks*2;if(delay<16)delay=16;
 RT_CHECK(f.world.timeline.events[0].fireAtTick==(uint32_t)(101+delay));
 RT_CHECK(f.world.timeline.events[0].mapIndex==1&&f.world.timeline.events[0].mapX==(flux?1:2)&&f.world.timeline.events[0].mapY==0);
 RT_CHECK(rt_group_owners(&f,1,flux?1:2,0)==1&&rt_ai_owners(&f)==0);
 RT_CHECK(f.world.pc34F0202FluxCageCount==(flux?1:0));
 if(flux)RT_CHECK(f.world.pc34F0202FluxCages[1]==1&&f.c15.next==THING_ENDOFLIST&&rt_read(f.rawC15)==THING_ENDOFLIST);
 RT_CHECK(f.groups[0].health[0]==100&&f.groups[0].count==0);
 RT_CHECK(complete_census(flux));
 return 1;
}
int main(int argc,char **argv){return run(argc>1?argv[1]:"group65")?0:1;}
