#include "theron_v1_startup_glyph_target.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)(v>>8);
}
static void run(const char *path,const char *md5,bool jp)
{
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
 uint8_t *raw=malloc((size_t)len),*cd=calloc(1,262144);
 uint8_t ram[8192]={0},backup[2048]={0};
 assert(raw && cd && fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
 TheronV1GlyphTargetSource source;
 assert(theron_v1_startup_glyph_target_read(raw,(size_t)len,md5,&source));
 assert(source.jp==jp);
 size_t base=jp?0x81800u:0x82000u;
 for(unsigned i=0;i<10u*8192u;i++) {
  size_t off=base+i,physical=(off/2048u)*2352u+16u+off%2048u;
  assert(physical<(size_t)len); cd[i]=raw[physical];
 }
 free(raw);
 uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x75,0x71,0x6d,0};
 TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,262144,backup,sizeof backup,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 ram[0]=0x68;
 const uint8_t anchors[]={0xd2,0xd3,0xd5};
 for(unsigned k=0;k<sizeof anchors;k++) {
  uint8_t sp=anchors[k]; bus.mpr[5]=0x71;
  word(ram,sp,1,jp?0x4621:0x4627); ram[0x100u|(uint8_t)(sp+3u)]=0x6b;
  word(ram,sp,4,jp?0x5deb:0x5ded);
  word(ram,sp,6,jp?0xa417:0xa293); word(ram,sp,8,jp?0xa12e:0xa11d);
  word(ram,sp,11,jp?0xa4aa:0xa331);
  TheronV1ColdCpu cpu={jp?0xda2c:0xda67,0x52,0x35,0x19,0x03,sp};
  unsigned cycles=0,total=0,steps=0;
  for(unsigned i=1;i<=9;i++) {
   unsigned a=0x100u|(uint8_t)(sp+i); ram[a]^=1;
   assert(theron_v1_startup_glyph_target_step(&source,&bus,&cpu,&cycles)==THERON_GLYPH_TARGET_INVALID);
   ram[a]^=1;
  }
  unsigned code=5u*8192u+((jp?0xda2cu:0xda67u)&8191u);
  cd[code]^=1;
  assert(theron_v1_startup_glyph_target_step(&source,&bus,&cpu,&cycles)==THERON_GLYPH_TARGET_INVALID);
  cd[code]^=1;
  TheronV1GlyphTargetResult r;
  do {
   r=theron_v1_startup_glyph_target_step(&source,&bus,&cpu,&cycles);
   assert(r!=THERON_GLYPH_TARGET_INVALID && cycles && ++steps<30);
   total+=cycles;
  } while(r==THERON_GLYPH_TARGET_STEP);
  if(jp) {
   assert(cpu.pc==0xb920 && cpu.sp==(uint8_t)(sp-3u) && bus.mpr[5]==0x70);
   assert(cpu.a==8 && ram[7]==0x0b && total==61);
   assert(ram[0x100u|(uint8_t)(sp-2u)]==0x3a && ram[0x100u|(uint8_t)(sp-1u)]==0xda);
   assert(ram[0x100u|sp]==0x71);
  } else {
   assert(cpu.pc==0xda89 && cpu.sp==(uint8_t)(sp-4u) && total==18);
   assert(cpu.a==0 && cpu.x==6 && cpu.y==0x19 && bus.mpr[5]==0x71);
   assert(ram[0x100u|(uint8_t)(sp-3u)]==0x6d && ram[0x100u|(uint8_t)(sp-2u)]==0xda);
  }
  assert(bus.mpr[6]==0x6d);
 }
 free(cd);
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
 if(!jp || !us) return 77;
 run(jp,THERON_TRACK02_MD5_JP_BIN,true); run(us,THERON_TRACK02_MD5_US_BIN,false);
 puts("PASS: authenticated regional glyph target prefixes"); return 0;
}
