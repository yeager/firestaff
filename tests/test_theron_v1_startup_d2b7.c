#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s pc=%04x sp=%02x\n",__LINE__,#x,cpu.pc,cpu.sp); goto done; } } while (0)
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+2u)]=(uint8_t)(v>>8);
}
static bool run(const char *path,const char *md5,bool jp,unsigned selected,bool cf57)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *track=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0}; TheronV1ColdCpu cpu={0};
 CHECK(f && !fseek(f,0,SEEK_END)); long size=ftell(f);
 CHECK(size>0 && !fseek(f,0,SEEK_SET)); track=malloc((size_t)size);
 ram=calloc(1,8192); cd=calloc(1,262144);
 CHECK(track && ram && cd && fread(track,1,(size_t)size,f)==(size_t)size);
 fclose(f); f=NULL;
 CHECK(theron_v1_track02_raw_bytes_match_md5(track,(size_t)size,md5));
 size_t base=jp?0x81800u:0x82000u;
 for(unsigned i=0;i<8u*8192u;i++) {
   size_t off=base+i, physical=off/2048u*2352u+16u+off%2048u;
   CHECK(physical<(size_t)size); cd[i]=track[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6e,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 /* The $D304 far wrapper leaves its saved X and nested return frames. */
 uint8_t sp=0xdc;
 word(ram,sp,0,jp?0x4621:0x4627); ram[0x1df]=0x6c;
 word(ram,sp,3,0xd308); ram[0x1e2]=0x12;
 word(ram,sp,6,jp?0x4577:0x457d); word(ram,sp,8,jp?0x4621:0x4627);
 ram[0x1e7]=0x6a; word(ram,sp,11,jp?0xd699:0xd6ac); ram[0x1ea]=0x12;
 word(ram,sp,14,jp?0x4621:0x4627); ram[0x1ed]=0x6d;
 word(ram,sp,17,cf57?0xcf5b:0xcf31); word(ram,sp,19,jp?0x4577:0x457d);
 word(ram,sp,21,jp?0x4621:0x4627); ram[0x1f4]=0x6a;
 word(ram,sp,24,jp?0xcc0d:0xcc20); word(ram,sp,26,jp?0x4577:0x457d);
 word(ram,sp,28,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 word(ram,sp,31,jp?0x4204:0x4207); word(ram,sp,33,0x403f);
 /* A constructed far-entry frame, with source bytes from original media. */
 word(ram,0xd4,0,jp?0x4621:0x4627); ram[0x1d7]=0x6e;
 word(ram,0xd4,3,0xd762); ram[0x1da]=0x78;
 word(ram,0xd4,6,jp?0x4577:0x457d);
 mpr[6]=0x6a; bus.mpr[6]=0x6a;
 uint16_t start=jp?0xd2b7:0xd2ca;
 cpu=(TheronV1ColdCpu){start,1,0,2,0,0xd4}; unsigned cycles=0;
 cd[2u*8192u+(start&8191u)]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
 cd[2u*8192u+(start&8191u)]^=1; ram[0x1d7]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
 ram[0x1d7]^=1;
 /* Reject an unrecognized outer return in either legitimate context. */
 ram[0x1ee]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
 ram[0x1ee]^=1;
 /* Three arithmetic boundary vectors, not game data. */
 ram[(jp?0x98fu:0x990u)+cpu.y]=0;
 ram[(jp?0x993u:0x994u)+cpu.y]=selected==1?2:0;
 ram[(jp?0x98bu:0x98cu)+cpu.y]=selected==2?2:0;
 unsigned steps=0;
 while(cpu.pc>=start && cpu.pc<start+29u && steps++<20u)
   CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
 CHECK(cpu.pc==(uint16_t)(start+(selected==1?33u:selected==2?77u:29u)));
 CHECK(cpu.sp==0xd4);
 if(selected==0 || selected==3) {
   /* Exercise both outcomes of CPX/BCS with scalar comparison inputs. */
   ram[0x8c]=1; cpu.x=selected==0?1:0;
   CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
   CHECK(cpu.pc==start+31 && cycles==4);
   CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
   CHECK(cpu.pc==start+(selected==0?77:33) && cycles==(selected==0?4:2));
 }
 if(selected==2 || selected==0) {
   CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
   CHECK(cpu.pc==(jp?0x4622:0x4628) && cpu.sp==0xd6 && cycles==7);
 } else {
   CHECK(cpu.pc==start+33);
   uint8_t y=cpu.y;
   for(unsigned k=0;k<8 && cpu.pc!=start+45;k++)
     CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
   CHECK(cpu.pc==start+45 && cpu.sp==0xd3 && ram[0x1d4]==y);
   CHECK(ram[0x14]==ram[0x8a] && ram[0x15]==ram[0x8b]);
   CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
   CHECK(cpu.pc==(jp?0x59b9:0x59bb) && cpu.sp==0xd1 && cycles==7);
   CHECK(ram[0x1d2]==(uint8_t)(start+47) && ram[0x1d3]==(uint8_t)((start+47)>>8));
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
 for(unsigned cf57=0;cf57<2;cf57++)
 for(unsigned branch=0;branch<4;branch++)
  if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true,branch,cf57!=0) ||
     !run(us,THERON_TRACK02_MD5_US_BIN,false,branch,cf57!=0)) return 1;
 puts("PASS: authentic JP/US $D2B7/$D2CA comparison and child-call branches"); return 0;
}
