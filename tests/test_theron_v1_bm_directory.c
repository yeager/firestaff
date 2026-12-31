#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_syscard_bm_read_empty.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static bool read_other(void *ctx,uint32_t a,uint8_t *v)
{ (void)ctx; (void)a; *v=0; return true; }
static bool write_other(void *ctx,uint32_t a,uint8_t v)
{ (void)ctx; (void)a; (void)v; return true; }
static void frame(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+2u)]=(uint8_t)(v>>8);
}
static void run(const char *path,const char *md5,bool jp,const uint8_t *backup)
{
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
 uint8_t *raw=malloc(len),*ram=calloc(1,8192),*cd=calloc(1,262144);
 uint8_t bram[2048];
 assert(raw && ram && cd && fread(raw,1,len,f)==(size_t)len); fclose(f);
 assert(theron_v1_track02_raw_bytes_match_md5(raw,len,md5));
 memcpy(bram,backup,sizeof bram);
 size_t base=jp ? 0x265800u : 0x266000u;
 for(unsigned i=0;i<8192;i++) {
   size_t u=base+i,p=u/2048u*2352u+16u+u%2048u;
   assert(p<(size_t)len); cd[0x32000u+i]=raw[p];
 }
 const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,bram,2048,NULL,0,
                                    read_other,write_other,NULL};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 uint8_t sp=0xf1;
 frame(ram,sp,0,jp ? 0x7d00 : 0x7cfe);
 frame(ram,sp,2,jp ? 0x7c87 : 0x7c85);
 frame(ram,sp,4,0x432a); frame(ram,sp,6,0x146d);
 frame(ram,sp,8,0x42bc); frame(ram,sp,10,0x429c); frame(ram,sp,12,0x4d60);
 uint8_t args[]={jp ? 0x74 : 0x72,0x7c,jp ? 0x4b : 0x49,0x7e,0x88,0,0x88,0};
 memcpy(ram+0xf8,args,8); ram[0x78c]=1;
 TheronV1ColdCpu cpu={.pc=0xe04e,.sp=sp,.p=2};
 TheronV1BmPrefix prefix={0};
 assert(theron_v1_syscard_bm_prefix_begin(&prefix,&bus,&cpu,false,THERON_CPU_CLOCK_HIGH));
 prefix=(TheronV1BmPrefix){0};
 ram[0x100u|(uint8_t)(sp+1u)]^=1;
 assert(!theron_v1_syscard_bm_prefix_begin(&prefix,&bus,&cpu,false,THERON_CPU_CLOCK_HIGH));
 ram[0x100u|(uint8_t)(sp+1u)]^=1;
 cd[0x32000u+((jp ? 0x7ce3u : 0x7ce1u)&8191u)]^=1;
 assert(!theron_v1_syscard_bm_prefix_begin(&prefix,&bus,&cpu,false,THERON_CPU_CLOCK_HIGH));
 cd[0x32000u+((jp ? 0x7ce3u : 0x7ce1u)&8191u)]^=1;
 ram[0xfe]^=1;
 assert(!theron_v1_syscard_bm_prefix_begin(&prefix,&bus,&cpu,false,THERON_CPU_CLOCK_HIGH));
 ram[0xfe]^=1;
 assert(!memcmp(bram,backup,sizeof bram));
 free(raw); free(ram); free(cd);
}
int main(void)
{
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW"),*jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *br=getenv("FIRESTAFF_THERON_BRAM_RESTART_US");
 if(!us || !jp || !br) return 77;
 FILE *f=fopen(br,"rb"); uint8_t backup[2048];
 assert(f && fread(backup,1,sizeof backup,f)==sizeof backup); fclose(f);
 run(us,THERON_TRACK02_MD5_US_BIN,false,backup);
 run(jp,THERON_TRACK02_MD5_JP_BIN,true,backup);
 puts("PASS: authentic US/JP directory request and rejection guards"); return 0;
}
