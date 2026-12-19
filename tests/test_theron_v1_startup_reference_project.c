#undef NDEBUG
#include "theron_v1_native_scene_tile_helper.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The source projection uses TAX, a bank mapper, a table byte, and
 * five times that byte plus a regional base. Test the live instruction owner
 * with the original table in every possible index position. */
static unsigned instruction_cycles(uint8_t op)
{
 switch(op) {
 case 0xaa: case 0xa9: case 0x0a: case 0x18: case 0x62: return 2;
 case 0x85: case 0x64: case 0x65: return 4;
 case 0xbd: case 0x53: return 5;
 case 0x26: return 6;
 case 0x20: case 0x60: return 7;
 case 0x08: case 0x48: return 3;
 case 0x68: case 0x28: return 4;
 default: return 0;
 }
}
static void run(const char *path,const char *md5,bool jp)
{
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
 uint8_t *raw=malloc((size_t)len),*ram=calloc(1,8192),*cd=calloc(1,262144);
 assert(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
 TheronV1NativeSceneTileHelperSource source;
 assert(theron_v1_native_scene_tile_helper_read(raw,(size_t)len,md5,&source));
 for(unsigned bank=0;bank<32;bank++)
  assert(scene_media_copy_user(raw,(size_t)len,md5,(jp?0x81800u:0x82000u)+8192u*bank,cd+8192u*bank,8192));
 uint8_t backup[2048]={0},mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6a,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 uint16_t entry=jp?0x5434:0x5436, resume=jp?0xcc58:0xcc6b;
 for(unsigned index=0;index<256;index++) {
  memset(ram,0,8192); memcpy(bus.mpr,mpr,8); ram[0]=0x68;
  /* Actual $CC55/$CC68 JSR return and enclosing play frame. */
  const uint8_t frame[]={jp?0x57:0x6a,0xcc,0x77,0x45,jp?0x21:0x27,0x46,0x69,
      jp?0x04:0x07,0x42,0x3f,0x40};
  uint8_t live[sizeof frame]; memcpy(live,frame,sizeof live);
  live[2]=jp?0x77:0x7d; memcpy(ram+0x1f5,live,sizeof live);
  TheronV1ColdCpu cpu={.pc=entry,.a=(uint8_t)index,.x=0x92,.y=0x45,.p=0x45,.sp=0xf4};
  unsigned steps=0;
  while(cpu.pc!=resume && steps++<40) {
   uint8_t op; unsigned cycles=0;
   assert(theron_v1_scene_cold_bus_read(&bus,cpu.pc,&op));
   TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(&source,&bus,&cpu,&cycles);
   assert(r!=THERON_NATIVE_TILE_HELPER_INVALID && cycles==instruction_cycles(op));
  }
  assert(cpu.pc==resume && cpu.sp==0xf6 && cpu.x==index && cpu.y==0x45);
  assert(bus.mpr[3]==0x75 && !memcmp(ram+0x1f7,live+2,sizeof live-2));
  unsigned value=cd[(0x75u-0x68u)*8192u+(((jp?0x7abcu:0x7a13u)+index)&8191u)];
  unsigned address=(jp?0x7b70u:0x7ac7u)+5u*value;
  if((unsigned)(ram[0x14]|((unsigned)ram[0x15]<<8))!=address)
   fprintf(stderr,"jp%d index%u value%02x expected%04x actual%02x%02x A%02x\n",jp,index,value,address,ram[0x15],ram[0x14],cpu.a);
  assert((unsigned)(ram[0x14]|((unsigned)ram[0x15]<<8))==address);
  assert(cpu.a==(address>>8));
  assert((cpu.p&0xc3u)==((address&0x8000u)?0xc0u:0u));
 }
 bus.mpr[2]=0x68; cd[entry&8191u]^=1u;
 TheronV1ColdCpu cpu={.pc=entry,.sp=0xf4}; unsigned cycles=0;
 assert(theron_v1_native_scene_tile_helper_step(&source,&bus,&cpu,&cycles)==THERON_NATIVE_TILE_HELPER_INVALID);
 free(raw); free(ram); free(cd);
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 run(jp,THERON_TRACK02_MD5_JP_BIN,true); run(us,THERON_TRACK02_MD5_US_BIN,false);
 puts("PASS: original JP/US projection and mapper"); return 0;
}
