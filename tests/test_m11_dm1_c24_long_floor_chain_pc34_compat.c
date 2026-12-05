/* Source-shaped public F0224/C24 regression; no original-media claim.
 * PROJEXPL.C F0221:895-901 scans through END; TIMELINE.C F0261:1906-1916
 * retires the exact linked C15 through F0164 before marking Next free. */
#define main unused_action_fixture_main
#include "test_m11_action_stamina_runtime_pc34_compat.c"
#undef main
#include "dm1_v1_viewport_runtime_materialization_pc34_compat.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);close_fixture_audio();return 1;}}while(0)
static M11_GameViewState s;
static struct DungeonDatState_Compat d;
static struct DungeonMapDesc_Compat maps[1];
static struct DungeonMapTiles_Compat tiles[1];
static struct DungeonThings_Compat things;
static struct DungeonExplosion_Compat cages[2];
static struct DungeonTextString_Compat texts[64];
static unsigned char raw[8],rawText[256],squares[25];
static unsigned short heads[26],columns[5];
int main(int argc,char **argv){
 const char *mode=argc>1?argv[1]:"due-long";int negative=strstr(mode,"cycle")||strstr(mode,"bad");int n=(strstr(mode,"long")||negative)?64:0;
 seed_state(&s,100,41);attach_fluxcage_c15_source_fixture(&s,&d,maps,tiles,squares,heads,columns,&things,cages,raw,5,5);
 for(int i=0;i<26;i++)heads[i]=THING_NONE;
 s.world.party.mapIndex=s.world.partyMapIndex=0;s.world.party.mapX=s.world.party.mapY=2;s.world.party.direction=s.world.party.champions[0].direction=0;
 CHECK(M11_GameView_TriggerNonMeleeActionByIndex(&s,0,DM1_ACTION_FLUXCAGE));
 struct TimelineEvent_Compat ev;int owners=0;for(int i=0;i<s.world.timeline.count;i++)if(s.world.timeline.events[i].kind==TIMELINE_EVENT_REMOVE_FLUXCAGE){ev=s.world.timeline.events[i];owners++;}
 CHECK(owners==1);unsigned short cage=(unsigned short)ev.aux2;int index=THING_GET_INDEX(cage);
 /* Actual native unlink/relink preserves the real birth and original C24;
  * no fabricated cage/timer or direct chain rewrite substitutes for F0224. */
 CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(&d,&things,cage,THING_ENDOFLIST,0,2,1));
 things.textStrings=texts;things.textStringCount=things.thingCounts[2]=d.header.thingCounts[2]=n;things.rawThingData[2]=rawText;
 for(int i=0;i<n;i++){texts[i].next=THING_ENDOFLIST;rawText[4*i]=0xfe;rawText[4*i+1]=0xff;CHECK(F0514_DUNGEON_LinkThingToList_Compat(&d,&things,(unsigned short)(0x0800|i),THING_ENDOFLIST,0,2,1));}
 CHECK(F0514_DUNGEON_LinkThingToList_Compat(&d,&things,cage,THING_ENDOFLIST,0,2,1));
 CHECK(cages[index].next==THING_ENDOFLIST&&dm1_v1_c24_fluxcage_owner_fingerprint_pc34(raw+index*4,4)==(uint32_t)ev.aux3);
 fprintf(stderr,"Actual C24 after%d Text rows Thing%04x slot%d due%u\n",n,cage,ev.aux0,ev.fireAtTick);
 if(strstr(mode,"cycle")&&!strstr(mode,"rawcycle")){cages[index].next=0x0800;raw[4*index]=0;raw[4*index+1]=8;}
 if(strstr(mode,"rawcycle")){rawText[4*63]=0;rawText[4*63+1]=8;}
 if(strstr(mode,"bad"))raw[4*index+3]^=1;
 struct DungeonExplosion_Compat beforeCage=cages[index];unsigned char beforeRaw[4];memcpy(beforeRaw,raw+4*index,4);
 if(strstr(mode,"snapshot")){
  int size=F0899_WORLD_SerializedSize_Compat(&s.world),written=0;unsigned char *bytes=size>0?malloc((size_t)size):NULL;CHECK(bytes);
  int ok=F0897_WORLD_Serialize_Compat(&s.world,bytes,size,&written);free(bytes);CHECK(negative?!ok:(ok&&written==size));
 }else if(strstr(mode,"visible"))CHECK(dm1_v1_viewport_runtime_fluxcage_source_bound_pc34(&d,&things,&s.world.explosions,0,2,1));
 else if(strstr(mode,"f0221")){int has=0;CHECK(dm1_v1_f0221_fluxcage_on_square_pc34(&d,&things,0,2,1,&has)&&has);}
 else{
  int guard=0;while(s.world.gameTick<=ev.fireAtTick&&guard++<150)(void)M11_GameView_AdvanceIdleTick(&s);
  int pending=0;for(int i=0;i<s.world.timeline.count;i++)pending+=s.world.timeline.events[i].kind==TIMELINE_EVENT_REMOVE_FLUXCAGE&&s.world.timeline.events[i].aux2==cage;
  fprintf(stderr,"due actualNext%04x raw%04x live%d pending%d GT%u\n",cages[index].next,read_u16_le_for_test(raw+index*4),s.world.explosions.entries[ev.aux0].reserved0,pending,s.world.gameTick);
  if(negative){CHECK(!memcmp(&beforeCage,&cages[index],sizeof(beforeCage))&&!memcmp(beforeRaw,raw+4*index,4)&&s.world.explosions.entries[ev.aux0].reserved0&&!pending);}
  else{CHECK(cages[index].next==THING_NONE&&read_u16_le_for_test(raw+index*4)==THING_NONE&&!s.world.explosions.entries[ev.aux0].reserved0&&!pending);
  unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&d,&things,0,2,1);for(int i=0;i<n;i++){CHECK(t==(unsigned short)(0x0800|i)&&texts[i].next==read_u16_le_for_test(rawText+4*i));t=F0512_DUNGEON_GetThingNext_Compat(&things,t);}CHECK(t==THING_ENDOFLIST);}
 }
 close_fixture_audio();fprintf(stderr,"PASS %s\n",mode);return 0;
}
