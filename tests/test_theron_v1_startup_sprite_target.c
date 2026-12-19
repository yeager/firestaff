#include "theron_v1_startup_sprite_target.h"
#include "theron_v1_startup_49b4.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while(0)
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+1)]=(uint8_t)(v>>8);
}
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *raw=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0};
 CHECK(f && !fseek(f,0,SEEK_END)); long len=ftell(f);
 CHECK(len>0 && !fseek(f,0,SEEK_SET)); raw=malloc((size_t)len);
 ram=calloc(1,8192); cd=calloc(1,262144);
 CHECK(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len);
 fclose(f); f=NULL;
 CHECK(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
 size_t base=jp?0x81800u:0x82000u;
 for(unsigned i=0;i<14u*8192u;i++) {
  size_t off=base+i,physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)len); cd[i]=raw[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x86,0x87,0x6b,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 ram[0]=0x68;
 /* $49B4 self-modifies its three STA operands. */
 unsigned operand=jp?0x620u:0x626u;
 cd[operand]=jp?0xb4:0xba; cd[operand+1]=0x49;
 word(ram,0xe8,1,jp?0x4621:0x4627); ram[0x1eb]=0x6b;
 word(ram,0xe8,4,jp?0x5dd5:0x5dd7); word(ram,0xe8,6,jp?0xccd6:0xcce4);
 word(ram,0xe8,8,jp?0x4577:0x457d); word(ram,0xe8,10,jp?0x4621:0x4627);
 ram[0x1f4]=0x6a; word(ram,0xe8,13,jp?0xcc1c:0xcc2f);
 word(ram,0xe8,15,jp?0x4577:0x457d); word(ram,0xe8,17,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0xe8,20,jp?0x4204:0x4207); word(ram,0xe8,22,0x403f);
 TheronV1ColdCpu cpu={jp?0x49b4:0x49ba,0x10,0x28,0x41,0,0xe8};
 unsigned cycles=0,count=0;
 while(cpu.pc!=(jp?0x4505:0x450b) && count++<100)
  CHECK(theron_v1_startup_49b4_step(&bus,&cpu,&cycles,jp));
 CHECK(count<100 && cpu.sp==0xe4 && bus.mpr[3]==0x75);
 for(unsigned i=0;i<27;i++) {
  if(i==2) continue; /* saved X is data */
  unsigned a=0x100u|(uint8_t)(cpu.sp+1u+i); ram[a]^=1;
  CHECK(!theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp)); ram[a]^=1;
 }
 count=0;
 while(cpu.pc!=(jp?0x49e1:0x49e7) && count++<20)
  CHECK(theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp) && cycles>0);
 CHECK(count==8 && bus.mpr[6]==0x69 && cpu.sp==0xe6 && cpu.a==1);
 CHECK(theron_v1_startup_49b4_step(&bus,&cpu,&cycles,jp) && cpu.pc==0xc1df && cpu.sp==0xe4);
 /* Guard the mapped target code, including the second call. */
 unsigned target=8192u+(0xc1dfu&8191u);
 for(unsigned i=0;i<6;i++) {
  cd[target+i]^=1;
  CHECK(!theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp));
  cd[target+i]^=1;
 }
 CHECK(theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp) &&
  cycles==7 && cpu.pc==(jp?0x5981:0x5983) && cpu.sp==0xe2);
 CHECK(ram[0x1e3]==0xe1 && ram[0x1e4]==0xc1);
 /* $5981 consumes both return frames and retains the old $01/$02. */
 ram[1]=0x34; ram[2]=0x12;
 unsigned helper=(jp?0x5981u:0x5983u)&8191u;
 for(unsigned i=0;i<33;i++) {
  cd[helper+i]^=1;
  CHECK(!theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp));
  cd[helper+i]^=1;
 }
 count=0;
 while(cpu.pc!=0xc1e2 && count++<40)
  CHECK(theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp) && cycles>0);
 CHECK(count<40 && cpu.sp==0xe4 && ram[1]==(uint8_t)(jp?0xe3:0xe9) &&
  ram[2]==0x49 && ram[3]==0xe2 && ram[4]==0xc1 &&
  ram[0x1e5]==0x34 && ram[0x1e6]==0x12);
 CHECK(theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp) &&
  cycles==7 && cpu.pc==0xc39e && cpu.sp==0xe2);
 CHECK(ram[0x1e3]==0xe4 && ram[0x1e4]==0xc1);
 /* $C39E TAI copies alternating bytes and restores the live registers. */
 unsigned clip=8192u+0x39eu;
 const uint8_t offsets[]={0,3,4,5,6,7,8,9};
 for(unsigned i=0;i<sizeof offsets;i++) {
  cd[clip+offsets[i]]^=1;
  CHECK(!theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp));
  cd[clip+offsets[i]]^=1;
 }
 TheronV1ColdCpu before=cpu;
 uint8_t v0=cd[0x11d],v1=cd[0x11e];
 CHECK(theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp) &&
  cycles==209 && cpu.pc==0xc3a5 && cpu.sp==before.sp &&
  cpu.a==before.a && cpu.x==before.x && cpu.y==before.y && cpu.p==before.p);
 for(unsigned i=0;i<32;i++) CHECK(ram[0x62+i]==((i&1u)?v1:v0));
 CHECK(ram[0x1e2]==before.y && ram[0x1e1]==before.a && ram[0x1e0]==before.x);
 CHECK(theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp) &&
  cycles==7 && cpu.pc==0xc200 && cpu.sp==0xe0);
 CHECK(ram[0x1e1]==0xa7 && ram[0x1e2]==0xc3);
 ok=true;
done:
 if(f) fclose(f); free(raw); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true)||!run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US startup mapper and $C1DF prefix"); return 0;
}
