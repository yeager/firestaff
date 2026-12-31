#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void frame(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+2u)]=(uint8_t)(v>>8);
}
static void run(const char *path,const char *md5,bool jp)
{
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
 uint8_t *raw=malloc(len),*ram=calloc(1,8192),*cd=calloc(1,262144);
 uint8_t backup[2048]={0};
 assert(raw && ram && cd && fread(raw,1,len,f)==(size_t)len); fclose(f);
 assert(theron_v1_track02_raw_bytes_match_md5(raw,len,md5));
 size_t base=jp ? 0x265800u : 0x266000u;
 for(unsigned i=0;i<8192;i++) {
   size_t u=base+i,p=u/2048u*2352u+16u+u%2048u;
   assert(p<(size_t)len); cd[0x32000u+i]=raw[p];
 }
 const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 uint8_t sp=0xf2;
 frame(ram,sp,0,jp ? 0x75d3 : 0x75d1);
 ram[0x100u|(uint8_t)(sp+3u)]=1;
 frame(ram,sp,3,0x432a); frame(ram,sp,7,0x42bc);
 frame(ram,sp,9,0x429c); frame(ram,sp,11,0x4d60);
 TheronV1ColdCpu c={.pc=jp ? 0x7648 : 0x7646,.sp=sp,.p=3},before=c;
 unsigned n=0;
 cd[0x32000u+((jp ? 0x7648u : 0x7646u)&8191u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 cd[0x32000u+((jp ? 0x7648u : 0x7646u)&8191u)]^=1;
 ram[0x100u|(uint8_t)(sp+1u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 ram[0x100u|(uint8_t)(sp+1u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==(jp ? 0x75d4 : 0x75d2) && c.sp==(uint8_t)(sp+2u) && n==7);
 free(raw); free(ram); free(cd);
}
int main(void)
{
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW"),*jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 if(!us || !jp) return 77;
 run(us,THERON_TRACK02_MD5_US_BIN,false); run(jp,THERON_TRACK02_MD5_JP_BIN,true);
 puts("PASS: authentic US/JP panel renderer RTS dispatch"); return 0;
}
