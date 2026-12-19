#include "theron_v1_native_game_command.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if(!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while(0)
static void word(uint8_t *ram,unsigned offset,uint16_t v)
{ ram[offset]=(uint8_t)v; ram[offset+1u]=(uint8_t)(v>>8); }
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
 for(unsigned i=0;i<3u*8192u;i++) {
  size_t off=base+i, physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)len); cd[i]=raw[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x69,0x6a,0x6a,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 /* Explicit CPU/stack and RAM context for the source-bound gateway.
  * The saved bytes are test state, not a game asset. */
 word(ram,0x1f3,jp?0xd7d9:0xd7ec);
 word(ram,0x1f5,jp?0xcc94:0xcca7);
 word(ram,0x1f7,jp?0x4577:0x457d);
 word(ram,0x1f9,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 word(ram,0x1fc,jp?0x4204:0x4207); word(ram,0x1fe,0x403f);
 ram[0xd6]=0x68;
 for(unsigned i=0;i<7;i++) ram[0xb5+i]=(uint8_t)(0x31u+i);
 uint8_t saved[7]; memcpy(saved,ram+0xb5,7);
 TheronV1ColdCpu cpu={jp?0x453a:0x4540,0x12,0x34,0x56,0,0xf2};
 unsigned cycles=0;
 ram[0x1f5]^=1;
 CHECK(!theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&cycles));
 ram[0x1f5]^=1;
 cd[2u*8192u+((jp?0xd7d7u:0xd7eau)&8191u)+3u]^=1;
 CHECK(!theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&cycles));
 cd[2u*8192u+((jp?0xd7d7u:0xd7eau)&8191u)+3u]^=1;
 for(unsigned i=0;cpu.pc!=(jp?0xd7dbu:0xd7eeu) && i<40;i++)
  CHECK(theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&cycles));
 CHECK(cpu.pc==(jp?0xd7dbu:0xd7eeu) && cpu.sp==0xf2 && ram[0xd6]==0x70);
 CHECK(bus.mpr[6]==0x6a && bus.mpr[5]==0x6a && ram[0x36f]==7);
 unsigned wrapper=(jp?0x453au:0x4540u)&8191u;
 CHECK(cd[wrapper+0x35u]==0x6e && cd[wrapper+0x37u]==7);
 CHECK(!memcmp(ram+0x368,saved,7));
 CHECK(ram[0x1f3]==(jp?0x77:0x7d) && ram[0x1f4]==0x45);
 /* The body is a separate owner. Its RTS consumes the synthetic
  * return; exercise the reverse gateway from that architectural state. */
 cpu.pc=jp?0x4578:0x457e; cpu.sp=0xf4;
 ram[0x1f5]^=1;
 CHECK(!theron_v1_native_game_command_reference_restore_step(&bus,&cpu,jp,&cycles));
 ram[0x1f5]^=1;
 for(unsigned i=0;cpu.pc!=(jp?0xcc95u:0xcca8u) && i<30;i++)
  CHECK(theron_v1_native_game_command_reference_restore_step(&bus,&cpu,jp,&cycles));
 CHECK(cpu.pc==(jp?0xcc95u:0xcca8u) && cpu.sp==0xf6 &&
       ram[0xd6]==0x68 && !memcmp(ram+0xb5,saved,7) && cycles==7);
 CHECK(bus.mpr[6]==0x6a && bus.mpr[5]==0x6a);
 CHECK(cd[wrapper+0x5au]==0x6e && cd[wrapper+0x5eu]==7);
 ok=true;
done:
 if(f) fclose(f);
 free(raw);
 free(ram);
 free(cd);
 return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true) || !run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US selected gateway and reverse context"); return 0;
}
