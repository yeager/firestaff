#include "theron_v1_startup_49b4.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s (pc=%04x sp=%02x)\n", \
 __LINE__,#x,cpu.pc,cpu.sp); return false; } } while (0)
typedef struct { unsigned count; uint16_t port[132]; uint8_t value[132]; } Ports;
static bool write_port(void *ctx,uint32_t addr,uint8_t v)
{
 Ports *p=ctx;
 if(addr<0x1fe000u || addr>0x1fe003u || p->count>=132u) return false;
 p->port[p->count]=(uint16_t)(addr-0x1fe000u); p->value[p->count++]=v; return true;
}
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{ ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)(v>>8); }
static bool run(const char *path,bool jp)
{
 TheronV1ColdCpu cpu={0}; unsigned cycles=0;
 uint8_t ram[8192]={0},cd[262144]={0},backup[2048]={0};
 FILE *f=fopen(path,"rb"); CHECK(f);
 size_t base=(jp?0x81800u:0x82000u)+5u*8192u+0x170cu;
 for(unsigned i=0;i<43u;i++) {
  size_t o=base+i,phys=o/2048u*2352u+16u+o%2048u;
  CHECK(fseek(f,(long)phys,SEEK_SET)==0);
  int v=fgetc(f); CHECK(v!=EOF); cd[5u*8192u+0x170cu+i]=(uint8_t)v;
 }
 fclose(f);
 uint8_t mpr[]={0xff,0xf8,0x68,0x71,0x72,0x87,0x6d,0};
 Ports ports={0};
 TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,sizeof backup,
  NULL,0,NULL,write_port,&ports};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 word(ram,0xe2,1,jp?0x4621:0x4627); ram[0x1e5]=0x69;
 word(ram,0xe2,4,jp?0x4a05:0x4a0b); ram[0x1e8]=0x6b;
 word(ram,0xe8,1,jp?0x4621:0x4627); ram[0x1eb]=0x6b;
 word(ram,0xe8,4,jp?0x5dd7:0x5dd9); word(ram,0xe8,6,jp?0xccd6:0xcce4);
 word(ram,0xe8,8,jp?0x4577:0x457d); word(ram,0xe8,10,jp?0x4621:0x4627);
 ram[0x1f4]=0x6a; word(ram,0xe8,13,jp?0xcc1c:0xcc2f);
 word(ram,0xe8,15,jp?0x4577:0x457d); word(ram,0xe8,17,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0xe8,20,jp?0x4204:0x4207); word(ram,0xe8,22,0x403f);
 ram[0x8a]=jp?0x7c:0x7d; ram[0x8b]=0x2f;
 for(unsigned i=0;i<128u;i++) ram[(unsigned)ram[0x8a]+0xf00u+i]=(uint8_t)(i^0xa5u);
 cpu=(TheronV1ColdCpu){.pc=0xd70c,.sp=0xe2,.a=0x83,.x=0x5b,.y=0x31,.p=0x01};
 for(unsigned i=0;i<43u;i++) {
  cd[5u*8192u+0x170cu+i]^=1u;
  if(i!=35u && i!=36u) CHECK(!theron_v1_startup_sprite_vdc_step(&bus,&cpu,&cycles,jp));
  cd[5u*8192u+0x170cu+i]^=1u;
 }
 for(unsigned i=1;i<=29u;i++) {
  if(i==6u) continue; /* saved MPR3 byte */
  unsigned a=0x100u|(uint8_t)(0xe2u+i); ram[a]^=1u;
  CHECK(!theron_v1_startup_sprite_vdc_step(&bus,&cpu,&cycles,jp)); ram[a]^=1u;
 }
 unsigned steps=0,total=0;
 while(cpu.pc!=0x4622u && cpu.pc!=0x4628u && steps++<30u) {
  uint16_t pc=cpu.pc;
  CHECK(theron_v1_startup_sprite_vdc_step(&bus,&cpu,&cycles,jp));
  if(pc==0xd70c) {
   CHECK(cycles==29u && cd[5u*8192u+0x172fu]==ram[0x8a] &&
     cd[5u*8192u+0x1730u]==0x2f);
   for(unsigned j=0;j<2;j++) {
    unsigned a=5u*8192u+0x172fu+j; cd[a]^=1u;
    CHECK(!theron_v1_startup_sprite_vdc_step(&bus,&cpu,&cycles,jp)); cd[a]^=1u;
   }
  }
  if(pc==0xd72e) CHECK(cycles==785u);
  total+=cycles;
 }
 CHECK(steps<30u && cpu.pc==(jp?0x4622u:0x4628u) && cpu.sp==0xe4u);
 CHECK(cpu.x==0x5bu && cpu.y==0x31u && !(cpu.p&4u));
 CHECK(ports.count==132u);
 CHECK(ports.port[0]==0 && ports.value[0]==0);
 CHECK(ports.port[1]==2 && ports.value[1]==0xc0);
 CHECK(ports.port[2]==3 && ports.value[2]==0x85);
 CHECK(ports.port[3]==0 && ports.value[3]==2);
 for(unsigned i=0;i<128u;i++) {
  CHECK(ports.port[4u+i]==2u+(i&1u));
  CHECK(ports.value[4u+i]==(uint8_t)(i^0xa5u));
 }
 printf("%s: %u instructions, %u cycles, 128 VDC bytes\n",jp?"JP":"US",steps,total);
 return true;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 return run(jp,true) && run(us,false)?0:1;
}
