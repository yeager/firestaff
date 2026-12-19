#include "theron_v1_startup_49b4.h"
#include <stdio.h>
#include <stdlib.h>
#define C(x) do { if(!(x)) { fprintf(stderr,"line %d: %s pc=%04x sp=%02x\n", \
 __LINE__,#x,cpu.pc,cpu.sp); return false; } } while(0)
static void w(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{ ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)(v>>8); }
static bool run(const char *path,bool jp)
{
 TheronV1ColdCpu cpu={0}; unsigned n=0;
 uint8_t ram[8192]={0},cd[262144]={0},backup[2048]={0};
 FILE *f=fopen(path,"rb"); C(f);
 uint16_t pc=jp?0x4a00u:0x4a06u;
 for(unsigned i=0;i<10;i++) {
  size_t o=(jp?0x81800u:0x82000u)+(pc&8191u)+i;
  C(!fseek(f,(long)(o/2048u*2352u+16u+o%2048u),SEEK_SET));
  int v=fgetc(f); C(v!=EOF); cd[(pc&8191u)+i]=(uint8_t)v;
 }
 fclose(f);
 uint8_t mpr[]={0xff,0xf8,0x68,0x75,0x72,0x87,0x69,0};
 TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,sizeof backup,
  NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 C(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 ram[0x1e7]=0x28; ram[0x1e8]=0x6b;
 w(ram,0xe8,1,jp?0x4621:0x4627); ram[0x1eb]=0x6b;
 w(ram,0xe8,4,jp?0x5dd7:0x5dd9); w(ram,0xe8,6,jp?0xccd6:0xcce4);
 w(ram,0xe8,8,jp?0x4577:0x457d); w(ram,0xe8,10,jp?0x4621:0x4627);
 ram[0x1f4]=0x6a; w(ram,0xe8,13,jp?0xcc1c:0xcc2f);
 w(ram,0xe8,15,jp?0x4577:0x457d); w(ram,0xe8,17,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; w(ram,0xe8,20,jp?0x4204:0x4207); w(ram,0xe8,22,0x403f);
 cpu=(TheronV1ColdCpu){.pc=pc,.sp=0xe6,.p=0};
 for(unsigned i=0;i<10;i++) {
  cd[(pc&8191u)+i]^=1;
  C(!theron_v1_startup_sprite_tail_step(&bus,&cpu,&n,jp));
  cd[(pc&8191u)+i]^=1;
 }
 C(theron_v1_startup_sprite_tail_step(&bus,&cpu,&n,jp) && n==4 &&
   cpu.pc==pc+1 && cpu.sp==0xe7 && cpu.x==0x28);
 C(!theron_v1_startup_sprite_tail_step(&bus,&cpu,&n,jp)); /* JSR belongs to far owner */
 cpu.pc=pc+6u; /* second far callee and wrapper have returned */
 C(theron_v1_startup_sprite_tail_step(&bus,&cpu,&n,jp) && n==4 &&
   cpu.sp==0xe8 && cpu.a==0x6b);
 C(theron_v1_startup_sprite_tail_step(&bus,&cpu,&n,jp) && n==5 &&
   bus.mpr[3]==0x6b);
 C(theron_v1_startup_sprite_tail_step(&bus,&cpu,&n,jp) && n==7 &&
   cpu.pc==(jp?0x4622:0x4628) && cpu.sp==0xea);
 return true;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 return run(jp,true)&&run(us,false)?0:1;
}
