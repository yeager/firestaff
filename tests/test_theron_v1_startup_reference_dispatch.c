#include "theron_v1_startup_reference_dispatch.h"
#include "theron_v1_native_startup_index.h"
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
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *raw=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0};
 CHECK(f && !fseek(f,0,SEEK_END)); long len=ftell(f);
 CHECK(len>0 && !fseek(f,0,SEEK_SET)); raw=malloc((size_t)len);
 ram=calloc(1,8192); cd=calloc(1,262144);
 CHECK(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len);
 fclose(f); f=NULL;
 CHECK(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
 size_t base=jp?0x81800u:0x82000u;
 for(unsigned i=0;i<4u*8192u;i++) {
  size_t off=base+i, physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)len); cd[i]=raw[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x69,0x6a,0x6a,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 word(ram,0xf6,1,jp?0x4577:0x457d); word(ram,0xf6,3,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0xf6,6,jp?0x4204:0x4207); word(ram,0xf6,8,0x403f);
 /* Each executable instruction and operand must match the authenticated
  * track before it can run. Other bytes are checked when reached. */
 unsigned start_pc=jp?0xccb7u:0xcccau;
 for(unsigned off=0;off<0x88u;off++) {
  if(!theron_v1_startup_reference_dispatch_pc((uint16_t)(start_pc+off),jp)) continue;
  unsigned index=2u*8192u+((start_pc+off)&8191u);
  uint8_t op=cd[index];
  unsigned len=op==0x0a || op==0xa8?1u:
      op==0x39 || op==0x4c || op==0x20?3u:2u;
  for(unsigned k=0;k<len;k++) {
   TheronV1ColdCpu cpu={(uint16_t)(start_pc+off),0,0,0,0,0xf6};
   unsigned n=0; cd[index+k]^=1;
   CHECK(!theron_v1_startup_reference_dispatch_step(&bus,&cpu,&n,jp));
   CHECK(cpu.pc==start_pc+off && cpu.sp==0xf6);
   cd[index+k]^=1;
  }
 }
 {
  TheronV1ColdCpu cpu={(uint16_t)start_pc,0,0,0,0,0xf6};
  unsigned n=0, index=2u*8192u+((start_pc+2u)&8191u);
  cd[index]^=1;
  CHECK(theron_v1_startup_reference_dispatch_step(&bus,&cpu,&n,jp));
  CHECK(cpu.pc==start_pc+2u && !theron_v1_startup_reference_dispatch_step(&bus,&cpu,&n,jp));
  cd[index]^=1;
 }
 static const unsigned offsets[]={61,0,75,75,100,100};
 static const unsigned calls[]={67,34,81,81,106,106};
 unsigned start=jp?0xccb7u:0xcccau, cycles=0;
 uint16_t table=jp?0xccabu:0xccbeu;
 for(unsigned i=0;i<6;i++) {
  uint8_t lo,hi;
  CHECK(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(table+2u*i),&lo) &&
        theron_v1_scene_cold_bus_read(&bus,(uint16_t)(table+2u*i+1u),&hi));
  CHECK((unsigned)(lo|((unsigned)hi<<8))==start+offsets[i]);
 }
 for(unsigned i=0;i<6;i++) {
  TheronV1ColdCpu cpu={(uint16_t)(start+offsets[i]),0,0,0,0,0xf6};
  ram[0xb3]=0; ram[0xb4]=0; ram[0xba]=0;
  unsigned first=cpu.pc;
  CHECK(theron_v1_startup_reference_dispatch_pc(cpu.pc,jp));
  ram[0x1f9]^=1;
  CHECK(!theron_v1_startup_reference_dispatch_step(&bus,&cpu,&cycles,jp) && cpu.pc==first);
  ram[0x1f9]^=1;
  bus.mpr[6]=0x69;
  CHECK(!theron_v1_startup_reference_dispatch_step(&bus,&cpu,&cycles,jp));
  bus.mpr[6]=0x6a;
  unsigned code=(start&8191u)+offsets[i];
  cd[2u*8192u+code]^=1;
  CHECK(!theron_v1_startup_reference_dispatch_step(&bus,&cpu,&cycles,jp));
  cd[2u*8192u+code]^=1;
  for(unsigned steps=0;steps<200;steps++) {
   uint16_t pc=cpu.pc;
   CHECK(theron_v1_startup_reference_dispatch_step(&bus,&cpu,&cycles,jp));
   CHECK(cycles>=2 && cycles<=7);
   if(cpu.pc==(jp?0xcb8a:0xcb9d)) {
    uint16_t raw=(uint16_t)(pc+2u);
    CHECK(pc==start+calls[i] && cpu.sp==0xf4 &&
      ram[0x1f5]==(uint8_t)raw && ram[0x1f6]==(uint8_t)(raw>>8) && cycles==7);
    break;
   }
   CHECK(steps<199);
  }
  /* Rebuild outer frame because the JSR consumed two stack bytes. */
  word(ram,0xf6,1,jp?0x4577:0x457d); word(ram,0xf6,3,jp?0x4621:0x4627);
 }
 /* A free stage-2 slot takes the selected continuation rather than
  * calling occupancy. The input is CPU/RAM state, not a game fixture. */
 TheronV1ColdCpu selected={(uint16_t)start,0,0,0,0,0xf6};
 ram[0xb3]=ram[0xb4]=0xff; ram[0xba]=0;
 for(unsigned steps=0; selected.pc!=(jp?0xcc82u:0xcc95u) && steps<20;steps++)
  CHECK(theron_v1_startup_reference_dispatch_step(&bus,&selected,&cycles,jp));
 CHECK(selected.pc==(jp?0xcc82u:0xcc95u) && selected.sp==0xf6 && ram[0xb6]==2);
 /* Validate every selected instruction and operand at its execution
  * boundary. Unrelated code may change until it is reached. */
 {
  static const unsigned offsets[]={0,2,4,7,9,12,14,16};
  static const unsigned lengths[]={2,2,3,2,3,2,2,3};
  uint16_t selected_base=jp?0xcc82u:0xcc95u;
  for(unsigned i=0;i<8;i++) for(unsigned k=0;k<lengths[i];k++) {
   TheronV1ColdCpu c={(uint16_t)(selected_base+offsets[i]),0,0,0,0,0xf6};
   unsigned pos=2u*8192u+((selected_base+offsets[i]+k)&8191u);
   cd[pos]^=1;
   CHECK(!theron_v1_startup_reference_selected_step(&bus,&c,&cycles,jp));
   CHECK(c.pc==selected_base+offsets[i] && c.sp==0xf6);
   cd[pos]^=1;
  }
  unsigned pos=2u*8192u+((selected_base+2u)&8191u);
  TheronV1ColdCpu c={selected_base,0,0,0,0,0xf6};
  cd[pos]^=1;
  CHECK(theron_v1_startup_reference_selected_step(&bus,&c,&cycles,jp));
  CHECK(c.pc==selected_base+2u &&
        !theron_v1_startup_reference_selected_step(&bus,&c,&cycles,jp));
  cd[pos]^=1;
 }
 /* Recheck the selected slot using the actual occupancy and index
  * owners. Both outcomes reach the same caller with the real JSR frame. */
 for(unsigned free_slot=0;free_slot<2;free_slot++) {
  selected=(TheronV1ColdCpu){jp?0xcc82u:0xcc95u,0,0,0,0,0xf6};
  ram[0xb6]=2; ram[0xba]=0;
  ram[(jp?0xc0bu:0xc0cu)+8u]=free_slot?0xff:0;
  ram[(jp?0xc83u:0xc84u)+8u]=0xff;
  for(unsigned steps=0;steps<40;steps++) {
   bool okstep;
   uint16_t pc=selected.pc;
   if(pc==(jp?0xcb8au:0xcb9du) ||
      (pc>(jp?0xcb8au:0xcb9du) && pc<=(jp?0xcb99u:0xcbacu)))
    okstep=theron_v1_native_startup_reference_occupancy_step(&bus,&selected,&cycles,jp);
   else if(pc>=(jp?0x5b8du:0x5b8fu) && pc<=(jp?0x5b96u:0x5b98u))
    okstep=theron_v1_native_startup_index_step(&bus,&selected,&cycles,jp);
   else okstep=theron_v1_startup_reference_selected_step(&bus,&selected,&cycles,jp);
   CHECK(okstep);
   if(selected.pc==(jp?0xcd1bu:0xcd2eu)) {
    CHECK(!free_slot && selected.sp==0xf6); break;
   }
   if(selected.pc==(jp?0xd7d7u:0xd7eau)) {
    CHECK(free_slot && selected.sp==0xf4 &&
          ram[0x1f5]==(jp?0x94:0xa7) && ram[0x1f6]==0xcc);
    ram[0x1f5]^=1;
    CHECK(!theron_v1_startup_reference_selected_step(&bus,&selected,&cycles,jp));
    ram[0x1f5]^=1;
    unsigned gateway=2u*8192u+((jp?0xd7d7u:0xd7eau)&8191u);
    cd[gateway]^=1;
    CHECK(!theron_v1_startup_reference_selected_step(&bus,&selected,&cycles,jp));
    cd[gateway]^=1;
    CHECK(theron_v1_startup_reference_selected_step(&bus,&selected,&cycles,jp) &&
          selected.pc==(jp?0x453au:0x4540u) && selected.sp==0xf2 && cycles==7);
    CHECK(ram[0x1f3]==(jp?0xd9:0xec) && ram[0x1f4]==0xd7);
    break;
   }
   CHECK(steps<39);
  }
  word(ram,0xf6,1,jp?0x4577:0x457d); word(ram,0xf6,3,jp?0x4621:0x4627);
 }
 /* The projector returns into a distinct bank-$6A tail. */
 {
  uint16_t tail=jp?0xcbcbu:0xcbdeu;
  static const unsigned offsets[]={0,2,4,6,8,10,12,15,17,19,22,24,25};
  for(unsigned i=0;i<sizeof offsets/sizeof offsets[0];i++) {
   unsigned off=offsets[i],len=off==12u || off==19u?3u:off==24u?1u:2u;
   for(unsigned k=0;k<len;k++) {
    TheronV1ColdCpu c={(uint16_t)(tail+off),0,0,0,0,0xf6};
    unsigned at=2u*8192u+((tail+off+k)&8191u);
    cd[at]^=1;
    CHECK(!theron_v1_startup_reference_selected_step(&bus,&c,&cycles,jp));
    CHECK(c.pc==tail+off && c.sp==0xf6);
    cd[at]^=1;
   }
  }
  for(unsigned mode=0;mode<3;mode++) {
   TheronV1ColdCpu c={tail,0,0,0,0,0xf6};
   ram[0x36]=mode==0?0xfe:1; ram[0x37]=mode==0?0xff:0;
   for(unsigned k=0;k<8u;k++) {
    CHECK(theron_v1_startup_reference_selected_step(&bus,&c,&cycles,jp));
    if(c.pc==(jp?0x510cu:0x5111u) || c.pc==(jp?0x4578u:0x457eu)) break;
   }
   if(mode==0) CHECK(c.pc==(jp?0x4578u:0x457eu) && c.sp==0xf8 && cycles==7);
   else {
    CHECK(c.pc==(jp?0x510cu:0x5111u) && c.sp==0xf4 &&
          ram[0x1f5]==(uint8_t)(tail+14u) && ram[0x1f6]==0xcb);
    c.pc=tail+15u; c.sp=0xf6; c.a=mode==1?2:1;
    CHECK(theron_v1_startup_reference_selected_step(&bus,&c,&cycles,jp));
    CHECK(theron_v1_startup_reference_selected_step(&bus,&c,&cycles,jp));
    CHECK(c.pc==(mode==1?tail+25u:tail+19u));
    if(mode==1) {
     CHECK(theron_v1_startup_reference_selected_step(&bus,&c,&cycles,jp) &&
           c.pc==tail+27u && c.sp==0xf6u && c.a==0x82 &&
           (c.p&0x82u)==0x80u && cycles==2);
     CHECK(!theron_v1_startup_reference_selected_pc(c.pc,jp));
    }
    if(mode==2) {
     CHECK(theron_v1_startup_reference_selected_step(&bus,&c,&cycles,jp));
     CHECK(c.pc==(jp?0x5179u:0x517eu) && c.sp==0xf4 &&
           ram[0x1f5]==(uint8_t)(tail+21u));
     c.pc=tail+22u; c.sp=0xf6;
     CHECK(theron_v1_startup_reference_selected_step(&bus,&c,&cycles,jp) &&
           c.pc==tail && cycles==4);
    }
   }
   word(ram,0xf6,1,jp?0x4577:0x457d);
  }
 }
 CHECK(!theron_v1_startup_reference_dispatch_pc((uint16_t)(start+1u),jp));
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
 puts("PASS: authentic JP/US equal-type slot dispatch"); return 0;
}
