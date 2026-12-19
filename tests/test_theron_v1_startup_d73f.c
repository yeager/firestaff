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
static bool run(const char *path,const char *md5,bool jp,bool selected)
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
 word(ram,sp,17,0xcf31); word(ram,sp,19,jp?0x4577:0x457d);
 word(ram,sp,21,jp?0x4621:0x4627); ram[0x1f4]=0x6a;
 word(ram,sp,24,jp?0xcc0d:0xcc20); word(ram,sp,26,jp?0x4577:0x457d);
 word(ram,sp,28,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 word(ram,sp,31,jp?0x4204:0x4207); word(ram,sp,33,0x403f);
 cpu=(TheronV1ColdCpu){0xd73b,1,0,2,0,sp}; unsigned cycles=0;
 cd[6u*8192u+0x173bu]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
 cd[6u*8192u+0x173bu]^=1; ram[0x1df]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
 ram[0x1df]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
 CHECK(cpu.pc==(jp?0x453a:0x4540) && cpu.sp==0xda && cycles==7);
 unsigned steps=0;
 while(cpu.pc!=0xd73f && steps++<100u) {
   CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
 }
 CHECK(cpu.pc==0xd73f && cpu.sp==0xda);
 CHECK(ram[0x1db]==(jp?0x77:0x7d) && ram[0x1dc]==0x45);
 /* Exercise carry and no-carry with bounded arithmetic inputs. */
 uint8_t input=selected?0xffu:0u;
 ram[(jp?0x9f7u:0x9f8u)+cpu.y]=input;
 cd[6u*8192u+0x173fu]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
 cd[6u*8192u+0x173fu]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
 CHECK(cpu.pc==0xd740 && cpu.sp==0xd9 && cycles==3);
 ram[0x1da]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
 ram[0x1da]^=1;
 unsigned prior=0;
 while(cpu.pc!=0xd75e && prior++<40u)
   CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
 CHECK(cpu.pc==0xd75e && cpu.sp==0xd9 && cycles==29);
 unsigned expected=(unsigned)input*8u+0x64u;
 CHECK(ram[0xba]==(uint8_t)expected && ram[0xbb]==(uint8_t)(expected>>8));
 CHECK(ram[0x8a]==ram[0xba] && ram[0x8b]==ram[0xbb]);
 ok=true;
done:
 if(f) fclose(f); free(track); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 for(unsigned branch=0;branch<2;branch++)
  if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true,branch!=0) ||
     !run(us,THERON_TRACK02_MD5_US_BIN,false,branch!=0)) return 1;
 puts("PASS: authentic JP/US $D73B inline target dispatch"); return 0;
}
