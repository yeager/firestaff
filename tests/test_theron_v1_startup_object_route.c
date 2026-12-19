#include "theron_v1_dungeon_handoff.h"
#include "../src/theron/theron_v1_native_boot_bridge.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define C(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
static void w(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)(v>>8);
}
static void setup(uint8_t *ram,bool jp)
{
 uint8_t sp=0xe3;
 unsigned n=1;
 w(ram,sp,n,jp?0x4621:0x4627); ram[0x100u|(uint8_t)(sp+n+2u)]=0x6a;
 w(ram,sp,n+3u,jp?0x5da1:0x5da3); n+=5;
 w(ram,sp,n,jp?0xd665:0xd678); n+=2;
 w(ram,sp,n,jp?0x4621:0x4627); ram[0x100u|(uint8_t)(sp+n+2u)]=0x6d;
 w(ram,sp,n+3u,0xcf5b); w(ram,sp,n+5u,jp?0x4577:0x457d);
 w(ram,sp,n+7u,jp?0x4621:0x4627); ram[0x100u|(uint8_t)(sp+n+9u)]=0x6a;
 w(ram,sp,n+10u,jp?0xcc0d:0xcc20); w(ram,sp,n+12u,jp?0x4577:0x457d);
 w(ram,sp,n+14u,jp?0x4621:0x4627); ram[0x100u|(uint8_t)(sp+n+16u)]=0x69;
 w(ram,sp,n+17u,jp?0x4204:0x4207); w(ram,sp,n+19u,0x403f);
}
static bool io_read(void *context,uint32_t physical,uint8_t *value)
{
 (void)context;
 if (physical!=0x1ff402u && physical!=0x1ff403u) return false;
 *value=0;
 return true;
}
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *raw=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0};
 TheronV1NativeBootBridge b={0}; TheronV1SceneColdHost *h=&b.stage.runtime.host;
 TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge audio={.line=&line};
 C(f && !fseek(f,0,SEEK_END)); long len=ftell(f);
 C(len>0 && !fseek(f,0,SEEK_SET)); raw=malloc((size_t)len);
 ram=calloc(1,8192); cd=calloc(1,262144);
 C(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len);
 fclose(f); f=NULL;
 C(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
 size_t base=jp?0x81800u:0x82000u;
 for (unsigned i=0;i<5u*8192u;i++) {
  size_t o=base+i, physical=o/2048u*2352u+16u+o%2048u;
  C(physical<(size_t)len); cd[i]=raw[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6c,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,io_read,NULL,NULL};
 C(theron_v1_scene_cold_bus_bind(&h->bus,&storage,mpr,false));
 setup(ram,jp); ram[0x36]=ram[0x37]=0xff;
 h->cpu=(TheronV1ColdCpu){.pc=0xd3fd,.sp=0xe3,.x=0x12};
 b.stage.stage2.host=h; b.stage.stage2.audio=&audio;
 b.phase=BOOT_LOADED; b.startup_object_far=true; b.startup_far_source.jp=jp;
 b.speed=THERON_CPU_CLOCK_HIGH;
 const uint16_t pcs[]={0xd3fd,0xd3ff,0xd401,0xd403,0xd405,0xd407,0xd409,0xd40a,0xd40b};
 for (unsigned i=0;i<sizeof(pcs)/sizeof(pcs[0]);i++) {
  C(h->cpu.pc==pcs[i]);
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  C(b.remaining>0); b.remaining=0; /* instruction clock is tested separately */
 }
 C(h->cpu.pc==(jp?0x4622:0x4628) && h->cpu.sp==0xe5);
 /* Reject corrupt source and caller frame at entry, and noninstruction PCs. */
 b.remaining=0; h->cpu.pc=0xd3fd; h->cpu.sp=0xe3;
 cd[0x8000u+(0xd3fdu&8191u)]^=1u;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 cd[0x8000u+(0xd3fdu&8191u)]^=1u; b.boundary=false;
 ram[0x1e4]^=1u;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 ram[0x1e4]^=1u; b.boundary=false;
 h->cpu.pc=0xd400;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 /* The selected $5D9D/$5D9F first far call is nested in $D663/$D676.
  * It must bypass the legacy object-inner interceptor. */
 C(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&b.startup_far_source));
 memset(ram,0,8192);
 ram[0]=0x68; /* The far wrapper's mapper base. */
 h->bus.mpr[6]=0x6a;
 w(ram,0xee,1,jp?0xd665:0xd678);
 w(ram,0xee,3,jp?0xd81d:0xd830);
 w(ram,0xee,5,jp?0x4577:0x457d);
 w(ram,0xee,7,jp?0xcc94:0xcca7);
 w(ram,0xee,9,jp?0x4577:0x457d);
 w(ram,0xee,11,jp?0x4621:0x4627);
 ram[0x1fb]=0x69;
 w(ram,0xee,14,jp?0x4204:0x4207);
 w(ram,0xee,16,0x403f);
 b.startup_ready=true; b.startup_phase=START_IDLE;
 b.startup_play_far=true; b.startup_object_far=false;
 b.startup_nested_far=false; b.startup_target_far=false;
 b.remaining=0; b.boundary=false;
 h->cpu=(TheronV1ColdCpu){.pc=jp?0x5d9d:0x5d9f,.sp=0xee};
 TheronV1BootBridgeResult routed=THERON_BOOT_BRIDGE_ERROR;
 C(step_startup_scene(&b,&routed));
 if (routed!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"selected route result=%d nested=%d inner=%d phase=%u pc=%04x sp=%02x ticks=%llu\n",
  routed,b.startup_nested_far,b.startup_object_inner_far,b.startup_phase,
  h->cpu.pc,h->cpu.sp,(unsigned long long)b.remaining);
 C(routed==THERON_BOOT_BRIDGE_STEP && b.startup_nested_far &&
   !b.startup_object_inner_far && b.startup_phase==START_FAR &&
   h->cpu.pc==(jp?0x45dd:0x45e3) && h->cpu.sp==0xec && b.remaining==21);
 ok=true;
done: if(f) fclose(f); free(raw); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true) || !run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: original JP/US bridge object sentinel continuation"); return 0;
}
