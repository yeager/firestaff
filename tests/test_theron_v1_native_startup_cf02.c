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
static bool run(const char *path,const char *md5,bool jp,bool mismatch,bool selected)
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
 for(unsigned i=0;i<6u*8192u;i++) {
   size_t off=base+i, physical=off/2048u*2352u+16u+off%2048u;
   CHECK(physical<(size_t)size); cd[i]=track[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6d,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 /* Constructed ABI frame; code is read from authenticated Track02. */
 uint8_t sp=selected?0xedu:0xf1u, delta=selected?4u:0u;
 word(ram,sp,0,jp?0x4621:0x4627); ram[0x1f4u-delta]=0x6a;
 if (selected) {
   cd[0x36]=jp?0x4a:0x50;
   word(ram,sp,3,jp?0xce06:0xce19);
   word(ram,sp,5,jp?0x4577:0x457d);
   word(ram,sp,7,jp?0xcca9:0xccbc);
   word(ram,sp,9,jp?0x4577:0x457d);
   word(ram,sp,11,jp?0x4621:0x4627); ram[0x1fb]=0x69;
   word(ram,sp,14,jp?0x4204:0x4207); word(ram,sp,16,0x403f);
   bus.mpr[3]=0x74;
 } else {
   word(ram,sp,3,jp?0xcc0d:0xcc20); word(ram,sp,5,jp?0x4577:0x457d);
   word(ram,sp,7,jp?0x4621:0x4627); ram[0x1fb]=0x69;
   word(ram,sp,10,jp?0x4204:0x4207); word(ram,sp,12,0x403f);
 }
 /* Exercise ORA/STA preservation in the selected flags byte. */
 ram[jp?0x96fu:0x970u]=0x80;
 ram[jp?0xdf4u:0xdf5u]=0x5a;
 cpu=(TheronV1ColdCpu){0xcf02,0x35,mismatch?0xff:0,0x02,0,sp};
 unsigned cycles=0;
 if (selected) {
   for (unsigned i=1;i<=18u;i++) {
     ram[0x100u|(uint8_t)(sp+i)]^=1;
     CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
     CHECK(cpu.pc==0xcf02 && cpu.sp==sp);
     ram[0x100u|(uint8_t)(sp+i)]^=1;
   }
 }
 cd[5u*8192u+0xf02u]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
 cd[5u*8192u+0xf02u]^=1; ram[0x1f4u-delta]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
 ram[0x1f4u-delta]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
 CHECK(cpu.pc==(jp?0x453a:0x4540) && cpu.sp==(uint8_t)(0xefu-delta) && cycles==7);
 unsigned steps=0;
 while(cpu.pc!=0xcf06 && steps++<100u)
   CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
 CHECK(cpu.pc==0xcf06 && cpu.sp==(uint8_t)(0xefu-delta));
 steps=0;
 while(cpu.pc!=0x4578 && cpu.pc!=0x457e && cpu.pc!=0xcf2d && steps++<40u) {
   if (cpu.pc==(jp?0x5ba3u:0x5ba5u)) {
     unsigned index=(jp?0x5ba3u:0x5ba5u)&8191u;
     cd[index]^=1;
     CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
     cd[index]^=1;
     ram[0x1eeu-delta]^=1;
     CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
     ram[0x1eeu-delta]^=1;
   }
   CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
 }
 if (mismatch) {
   CHECK(cpu.pc==0xcf2d && cpu.sp==(uint8_t)(0xefu-delta) && cpu.a==0x81);
   CHECK(ram[0x36]==0 && ram[0x37]==0x5a);
   CHECK(ram[jp?0x96fu:0x970u]==0x81);
   CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
 } else {
   CHECK(cpu.pc==(jp?0x4578:0x457e) && cpu.sp==sp);
   CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
   if (selected) {
     steps=0;
     while(cpu.pc!=(jp?0x4622u:0x4628u) && steps++<40u)
       CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
     CHECK(cpu.pc==(jp?0x4622u:0x4628u) && cpu.sp==0xef && bus.mpr[6]==0x6d);
   }
 }
 ok=true;
done:
 if(f) fclose(f); free(track); free(ram); free(cd); return ok;
}
static bool run_selected_next(const char *path,const char *md5,bool jp,unsigned mode)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *track=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0}; TheronV1ColdCpu cpu={0}; unsigned cycles=0;
 CHECK(f && !fseek(f,0,SEEK_END)); long size=ftell(f);
 CHECK(size>0 && !fseek(f,0,SEEK_SET)); track=malloc((size_t)size);
 ram=calloc(1,8192); cd=calloc(1,262144);
 CHECK(track && ram && cd && fread(track,1,(size_t)size,f)==(size_t)size);
 fclose(f); f=NULL;
 CHECK(theron_v1_track02_raw_bytes_match_md5(track,(size_t)size,md5));
 size_t base=jp?0x81800u:0x82000u;
 for(unsigned i=0;i<6u*8192u;i++) {
   size_t off=base+i, physical=off/2048u*2352u+16u+off%2048u;
   CHECK(physical<(size_t)size); cd[i]=track[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x73,0x70,0x6b,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 cd[0x36]=jp?0x4a:0x50;
 uint8_t sp=0xed;
 word(ram,sp,0,jp?0x4621:0x4627); ram[0x1f0]=0x6a;
 word(ram,sp,3,jp?0xce0b:0xce1e); word(ram,sp,5,jp?0x4577:0x457d);
 word(ram,sp,7,jp?0xcca9:0xccbc); word(ram,sp,9,jp?0x4577:0x457d);
 word(ram,sp,11,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 word(ram,sp,14,jp?0x4204:0x4207); word(ram,sp,16,0x403f);
 ram[jp?0xe39:0xe3a]=mode==0?0:mode==1?0xff:0x42;
 ram[jp?0x977:0x978]=0x80;
 cpu=(TheronV1ColdCpu){jp?0xc7c6:0xc7d4,0x35,0,2,0,sp};
 uint16_t start=cpu.pc, helper=jp?0x453a:0x4540;
 unsigned index=3u*8192u+(start&8191u);
 cd[index]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
 cd[index]^=1;
 for(unsigned i=1;i<=18u;i++) {
   ram[0x100u|(uint8_t)(sp+i)]^=1;
   CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
   ram[0x100u|(uint8_t)(sp+i)]^=1;
 }
 unsigned steps=0;
 while(cpu.pc!=start+6u && steps++<100u)
   CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
 CHECK(cpu.pc==start+6u && cpu.sp==0xebu);
 steps=0;
 if(mode==3) {
   unsigned limit=0;
   while(cpu.pc!=start+36u && limit++<20u)
     CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
   CHECK(cpu.pc==start+36u); ram[0xbb]=0xff;
 }
 while(cpu.pc!=0x4578u && cpu.pc!=0x457eu &&
       cpu.pc!=start+31u && cpu.pc!=start+72u && cpu.pc!=start+56u && steps++<60u)
   CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
 CHECK(cpu.pc==(mode==0?(jp?0x4578u:0x457eu):mode==1?start+31u:mode==3?start+56u:start+72u));
 if(mode==2) CHECK(ram[jp?0xe39:0xe3a]==0 && cpu.x==0);
 if(mode==3) CHECK(ram[jp?0xe39:0xe3a]==0xff && ram[7]==8 &&
     cpu.a==8 && cpu.y==8 && bus.mpr[5]==8 && cpu.sp==0xeb);
 if(!mode) CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
 if(mode) CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
 ok=true;
done:
 if(f) fclose(f); free(track); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true,false,false) ||
    !run(us,THERON_TRACK02_MD5_US_BIN,false,false,false) ||
    !run(jp,THERON_TRACK02_MD5_JP_BIN,true,true,false) ||
    !run(us,THERON_TRACK02_MD5_US_BIN,false,true,false) ||
    !run(jp,THERON_TRACK02_MD5_JP_BIN,true,false,true) ||
    !run(us,THERON_TRACK02_MD5_US_BIN,false,false,true) ||
    !run(jp,THERON_TRACK02_MD5_JP_BIN,true,true,true) ||
    !run(us,THERON_TRACK02_MD5_US_BIN,false,true,true)) return 1;
 for(unsigned mode=0;mode<4;mode++)
   if(!run_selected_next(jp,THERON_TRACK02_MD5_JP_BIN,true,mode) ||
      !run_selected_next(us,THERON_TRACK02_MD5_US_BIN,false,mode)) return 1;
 puts("PASS: authentic JP/US $6D:$CF02 and $6B selected startup callers"); return 0;
}
