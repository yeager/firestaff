#include "theron_v1_startup_46f9.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while(0)
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)(v>>8);
}
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *raw=NULL,*ram=NULL,*cd=NULL,*expected=NULL;
 uint8_t backup[2048]={0};
 CHECK(f && !fseek(f,0,SEEK_END)); long len=ftell(f);
 CHECK(len>0 && !fseek(f,0,SEEK_SET)); raw=malloc((size_t)len);
 ram=calloc(1,8192); cd=calloc(1,262144); expected=malloc(262144);
 CHECK(raw && ram && cd && expected && fread(raw,1,(size_t)len,f)==(size_t)len);
 fclose(f); f=NULL;
 CHECK(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
 size_t base=jp?0x81800u:0x82000u;
 for(unsigned i=0;i<5u*8192u;i++) {
  size_t off=base+i,physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)len); cd[i]=raw[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x69,0x6a,0x6b,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 ram[0]=0x68; ram[0x8a]=jp?0x93:0xa1; ram[0x8b]=0x78;
 word(ram,0xed,1,jp?0xcc9d:0xccab); word(ram,0xed,3,jp?0x4577:0x457d);
 word(ram,0xed,5,jp?0x4621:0x4627); ram[0x1f4]=0x6a;
 word(ram,0xed,8,jp?0xcc1c:0xcc2f); word(ram,0xed,10,jp?0x4577:0x457d);
 word(ram,0xed,12,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 word(ram,0xed,15,jp?0x4204:0x4207); word(ram,0xed,17,0x403f);
 uint16_t pc=jp?0x46f9:0x46ff;
 TheronV1ColdCpu cpu={pc,0x80,2,0x35,0x01,0xed}; unsigned cycles=0;
 for(unsigned i=0;i<18;i++) {
  unsigned a=0x100u|(uint8_t)(0xeeu+i); ram[a]^=1;
  CHECK(!theron_v1_startup_46f9_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc);
  ram[a]^=1;
 }
 for(unsigned i=0;i<45;i++) {
  unsigned a=(jp?0x6d4u:0x6dau)+i; cd[a]^=1;
  CHECK(!theron_v1_startup_46f9_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc);
  cd[a]^=1;
 }
 for(unsigned i=0;i<10;i++) {
  unsigned a=(jp?0x4e7u:0x4edu)+i; cd[a]^=1;
  CHECK(!theron_v1_startup_46f9_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc);
  cd[a]^=1;
 }
 bus.mpr[6]=0x6a; CHECK(!theron_v1_startup_46f9_step(&bus,&cpu,&cycles,jp)); bus.mpr[6]=0x6b;
 memcpy(expected,cd,262144);
 /* Independent list effect for the original table, with a starting count of 2. */
 unsigned y=0,x=3,skip=2,steps=0; size_t table=jp?0x7893u:0x78a1u;
 while(expected[table+(uint8_t)y] && steps++<256) {
  uint8_t tag=expected[table+(uint8_t)y]; y+=2;
  if(tag!=0xff) {
   skip=(uint8_t)(skip-1);
   if(skip&0x80) expected[table+(uint8_t)y]=(expected[table+(uint8_t)y]&0x7f)|0x80;
   if(!--x) break;
  }
  ++y;
 }
 CHECK(steps<256);
 unsigned count=0; bool mapped=false;
 while(cpu.pc!= (jp?0xcc9eu:0xccacu) && count++<5000) {
  uint16_t before=cpu.pc;
  CHECK(theron_v1_startup_46f9_step(&bus,&cpu,&cycles,jp));
  CHECK(cycles>0 && cycles<=8);
  if(before==(jp?0x44ecu:0x44f2u)) { CHECK(bus.mpr[3]==0x6b && cycles==5); mapped=true; }
 }
 CHECK(count<5000 && mapped && cpu.sp==0xef && cpu.x==2 && cpu.y==(uint8_t)y);
 CHECK(!memcmp(cd+table,expected+table,256));
 CHECK(cpu.a==0x80 || cpu.a==0 || cpu.a==0xff);
 ok=true;
done:
 if(f) fclose(f);
 free(raw); free(ram); free(cd); free(expected); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true)||!run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US $46F9/$46FF startup scan"); return 0;
}
