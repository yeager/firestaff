#include "theron_v1_native_startup_ddb3.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+2u)]=(uint8_t)(v>>8);
}
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *track=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0};
 CHECK(f && !fseek(f,0,SEEK_END)); long size=ftell(f);
 CHECK(size>0 && !fseek(f,0,SEEK_SET)); track=malloc((size_t)size);
 ram=calloc(1,8192); cd=calloc(1,262144);
 CHECK(track && ram && cd && fread(track,1,(size_t)size,f)==(size_t)size);
 fclose(f); f=NULL;
 CHECK(theron_v1_track02_raw_bytes_match_md5(track,(size_t)size,md5));
 /* The source is projected from the authenticated Track02 user sectors.
  * The frame is a constructed ABI fixture, not a captured gameplay state. */
 size_t base=jp?0x81800u:0x82000u;
 for (unsigned i=0;i<7u*8192u;i++) {
  size_t off=base+i, physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)size); cd[i]=track[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6e,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 for (unsigned shift=0;shift<=2;shift+=2) {
 memset(ram,0,8192);
 const uint8_t sp=(uint8_t)(0xeau-shift);
 word(ram,sp,0,jp?0x4621:0x4627); ram[0x1ed-shift]=0x6c;
 word(ram,sp,3,jp?0x5d9b:0x5d9d); word(ram,sp,5,0xd569);
 word(ram,sp,7,jp?0x4577:0x457d);
 word(ram,sp,9,jp?0x4621:0x4627); ram[0x1f6-shift]=0x6a;
 word(ram,sp,12,jp?(shift?0xcbf1:0xcbef):0xcc04); word(ram,sp,14,jp?0x4577:0x457d);
 word(ram,sp,16,jp?0x4621:0x4627); ram[0x1fd-shift]=0x69;
 word(ram,sp,19,jp?0x4204:0x4207); word(ram,sp,21,0x403f);
 TheronV1ColdCpu cpu={0xddb3,0,0x42,0x77,0,sp};
 unsigned cycles=0;
 ram[0x1ed-shift]^=1;
 CHECK(theron_v1_startup_ddb3_step(&bus,&cpu,&cycles,jp)==THERON_DDB3_INVALID);
 ram[0x1ed-shift]^=1;
 unsigned code_index=6u*8192u+(0xddb3u&8191u);
 cd[code_index]^=1;
 CHECK(theron_v1_startup_ddb3_step(&bus,&cpu,&cycles,jp)==THERON_DDB3_INVALID);
 cd[code_index]^=1;
 /* Use the actual source table to locate two test strings in RAM.
  * The bytes copied into the strings are original instruction bytes.
  * This is a bounded semantic fixture, not a live game-state capture. */
 unsigned tab=6u*8192u+(0xddf1u&8191u);
 unsigned p1=cd[tab]|((unsigned)cd[tab+1u]<<8);
 unsigned p2=cd[tab+8u]|((unsigned)cd[tab+9u]<<8);
 CHECK(p1>=0x2000u && p1<0x3fffu && p2>=0x2000u && p2<0x3ffdu && p1+1u<p2);
 ram[p1&8191u]=cd[code_index];
 ram[(p2&8191u)]=cd[code_index]; ram[(p2&8191u)+1u]=cd[code_index+1u];
 TheronV1StartupDdb3Result result=THERON_DDB3_STEP;
 unsigned steps=0;
 while(result==THERON_DDB3_STEP && steps++<100)
     result=theron_v1_startup_ddb3_step(&bus,&cpu,&cycles,jp);
 CHECK(result==THERON_DDB3_RETURN && cpu.pc==(jp?0x4622:0x4628) &&
       cpu.sp==(uint8_t)(0xec-shift) && cycles==7 && cpu.y==0);
 CHECK(ram[0xa0]==1 && ram[0xa1]==6 && ram[0xa2]==2 && ram[0xa3]==12);
 }
 /* Selected pose bitmap -> $5C73/$5C75 -> $5D97/$5D99.
  * The caller frame is a controlled fixture, with the original code bank. */
 memset(ram,0,8192);
 {
 const uint8_t sp=0xdc;
 word(ram,sp,0,jp?0x4621:0x4627); ram[0x1df]=0x6a;
 word(ram,sp,3,jp?0x5d9b:0x5d9d);
 word(ram,sp,5,jp?0x5c82:0x5c84);
 word(ram,sp,7,jp?0xdc2a:0xdc3d);
 word(ram,sp,9,jp?0x4577:0x457d);
 word(ram,sp,11,jp?0xd91d:0xd930);
 word(ram,sp,13,jp?0x4621:0x4627); ram[0x1ec]=0x6e;
 word(ram,sp,16,0xc2d9);
 TheronV1ColdCpu cpu={0xddb3,0,0x42,0x77,0,sp};
 unsigned cycles=0;
 ram[0x1e2]^=1;
 CHECK(theron_v1_startup_ddb3_step(&bus,&cpu,&cycles,jp)==THERON_DDB3_INVALID);
 ram[0x1e2]^=1;
 TheronV1StartupDdb3Result result=THERON_DDB3_STEP;
 unsigned steps=0;
 while(result==THERON_DDB3_STEP && steps++<100)
     result=theron_v1_startup_ddb3_step(&bus,&cpu,&cycles,jp);
 CHECK(result==THERON_DDB3_RETURN && cpu.pc==(jp?0x4622:0x4628) &&
       cpu.sp==0xde && cycles==7);
 }
 ok=true;
done:
 if(f) fclose(f); free(track); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true) || !run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US $6E:DDB3 startup child"); return 0;
}
