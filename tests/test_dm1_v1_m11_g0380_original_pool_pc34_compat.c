/* Local-only private adoption fixture, NOT a natural gameplay route.
 * Actual admitted PC34 media/save stay local. The old Type mutation is an
 * explicit fixture distinction between old/new pool bytes, never game input. */
#include "m11_game_view.h"
#include "dm1_g0380_bounded_reader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned short G2157_;
unsigned char *G2159_puc_Bitmap_Source,*G2160_puc_Bitmap_Destination;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d %s action[%s] outcome[%s]\n",__LINE__,#x,view.lastAction,view.lastOutcome);return 1;}}while(0)
static M11_GameViewState view;
static int raw_allowed(int type)
{
 DM1G0380RawPool p[16];DM1G0380ReadReceipt r;uint8_t a=(uint8_t)type;
 memset(p,0,sizeof(p));p[4].bytes=view.world.things->rawThingData[4];
 p[4].recordCount=view.world.things->groupCount;p[4].stride=16;
 p[4].byteCount=(size_t)p[4].recordCount*16;
 return dm1_g0380_read_allowed(p,view.world.pc34F0209CurrentGroupThing,
  DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_LE,&a,1,&r)&&r.allowed;
}
int main(int argc,char **argv)
{
 FILE *f;long length;unsigned char *bytes,*oldPool;int gi=-1,typeB,typeA;
 CHECK(argc==3); /* admitted PC34 data directory; original PC34 save */
 f=fopen(argv[2],"rb");CHECK(f);CHECK(fseek(f,0,SEEK_END)==0);
 length=ftell(f);CHECK(length>0&&length<64*1024*1024);
 CHECK(fseek(f,0,SEEK_SET)==0);bytes=malloc((size_t)length);CHECK(bytes);
 CHECK(fread(bytes,1,(size_t)length,f)==(size_t)length);CHECK(fclose(f)==0);
 M11_GameView_Init(&view);CHECK(M11_GameView_StartDm1(&view,argv[1]));
 CHECK(view.world.pc34F0209CurrentGroupThing==0&&view.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_BOOT_ZERO);
 CHECK(M11_GameView_LoadDm1OriginalPc34SaveBytes(&view,bytes,(size_t)length,argv[2]));
 CHECK(view.world.ownsDungeon&&view.world.things&&view.world.things->rawThingData[4]);
 for(int i=0;i<view.world.things->groupCount;i++){
  const unsigned char *r=view.world.things->rawThingData[4]+16*i;
  if((r[0]|((unsigned)r[1]<<8))!=THING_NONE){gi=i;break;}
 }
 CHECK(gi>=0);oldPool=view.world.things->rawThingData[4];typeB=oldPool[gi*16+4];
 CHECK(view.world.things->groups[gi].creatureType==typeB);
 typeA=typeB==17?19:17;
 oldPool[gi*16+4]=(unsigned char)typeA;view.world.things->groups[gi].creatureType=(unsigned char)typeA;
 view.world.pc34F0209CurrentGroupThing=(uint16_t)(0x9000|gi);
 view.world.pc34F0209CurrentGroupPhase=DM1_G0380_PHASE_PARTY_1997;
 CHECK(raw_allowed(typeA)&&!raw_allowed(typeB));
 CHECK(M11_GameView_LoadDm1OriginalPc34SaveBytes(&view,bytes,(size_t)length,argv[2]));
 CHECK(view.world.ownsDungeon&&view.world.things->rawThingData[4]!=oldPool);
 CHECK(view.world.pc34F0209CurrentGroupThing==(uint16_t)(0x9000|gi));
 CHECK(view.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_PARTY_1997);
 CHECK(view.world.things->groups[gi].creatureType==typeB);
 CHECK(raw_allowed(typeB)&&!raw_allowed(typeA));
 fprintf(stderr,"PASS actual original-byte M11 adoption Thing%04x oldType%d newType%d new-owned-pool\n",view.world.pc34F0209CurrentGroupThing,typeA,typeB);
 free(bytes);M11_GameView_Shutdown(&view);return 0;
}
