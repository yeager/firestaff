#include "theron_v1_startup_bram_list.h"
#include "theron_v1_startup_bram_menu.h"
#include "theron_v1_syscard_bm_read_empty.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t ram[8192],cd[262144],bram[2048];
static bool rd_io(void *p,uint32_t a,uint8_t *v) { (void)p;(void)a;*v=0;return true; }
static bool wr_io(void *p,uint32_t a,uint8_t v) { (void)p;(void)a;(void)v;return true; }
static void write_at(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(b,a,v)); }
static uint8_t read_at(TheronV1SceneColdMappedBus *b,uint16_t a)
{ uint8_t v;assert(theron_v1_scene_cold_bus_read(b,a,&v));return v; }
static void stack(unsigned off,uint16_t v)
{ ram[0x100u+((0xd0u+off+1u)&255u)]=v;ram[0x100u+((0xd0u+off+2u)&255u)]=v>>8; }
static void region(const char *track,bool jp)
{
 memset(ram,0,sizeof ram); memset(cd,0,sizeof cd);
 FILE *f=fopen(track,"rb");assert(f && !fseek(f,0x1d1800,SEEK_SET));
 assert(fread(cd+24u*8192u,1,8192,f)==8192);fclose(f);
 uint32_t hash=2166136261u;
 for(unsigned i=0;i<8192;i++) hash=(hash^cd[24u*8192u+i])*16777619u;
 assert(hash==(jp ? 0x199afaa7u : 0xb0358083u));
 TheronV1SceneColdBusStorage st={.main_ram=ram,.main_size=sizeof ram,
  .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram,
  .read_other=rd_io,.write_other=wr_io};
 uint8_t mpr[]={0xff,0xf8,0x80,0x81,0xf7,0x83,0x84,0};
 TheronV1SceneColdHost h={.bound=true,.waiting=true,.cpu={.pc=0xe057,.sp=0xfd},
  .external_target=0xe057,.external_resume=0x4343,.external_sp=0xff};
 assert(theron_v1_scene_cold_bus_bind(&h.bus,&st,mpr,false));
 ram[0x1fe]=0x42;ram[0x1ff]=0x43;ram[0xf8]=1;
 uint16_t index=jp ? 0x4ebe : 0x5179;
 write_at(&h.bus,index,1);
 TheronV1BmPrefix prefix={0};
 assert(theron_v1_syscard_bm_startup_prefix_begin(&prefix,&h,THERON_CPU_CLOCK_HIGH));
 prefix=(TheronV1BmPrefix){0};
 write_at(&h.bus,index,2);
 assert(!theron_v1_syscard_bm_startup_prefix_begin(&prefix,&h,THERON_CPU_CLOCK_HIGH));
 write_at(&h.bus,index,1);
 uint8_t op=read_at(&h.bus,0x4367);
 write_at(&h.bus,0x4367,(uint8_t)(op^1));
 prefix=(TheronV1BmPrefix){0};
 assert(!theron_v1_syscard_bm_startup_prefix_begin(&prefix,&h,THERON_CPU_CLOCK_HIGH));
 write_at(&h.bus,0x4367,op);

 /* $4343 after an unsuccessful scan restores Y/X and tries the next
  * descriptor. The original JSR $42C7 frame also retains the stream word. */
 h.cpu=(TheronV1ColdCpu){.pc=0x4343,.sp=0xd0,.a=0};
 stack(3,0x42c9);stack(5,0x1234);stack(7,0x401d);
 ram[0x1d1]=2;ram[0x1d2]=3;ram[0x1d3]=9;
 write_at(&h.bus,0x2000,0xf8);write_at(&h.bus,0x2001,0x12);
 unsigned cycles=0,n=0;
 while(h.cpu.pc!=0x4340 && n++<100) {
  assert(theron_v1_startup_bram_list_step(&h.bus,&h.cpu,&cycles) && cycles);
 }
 assert(h.cpu.pc==0x4340 && h.cpu.sp==0xd0 && h.cpu.x==2 && h.cpu.y==3);
 assert(read_at(&h.bus,index)==2 && read_at(&h.bus,0x2000)==4 &&
        read_at(&h.bus,0x2001)==0x13 && read_at(&h.bus,0x20fa)==4 &&
        read_at(&h.bus,0x20fb)==0x13 && read_at(&h.bus,0x20f8)==2);
 assert(!theron_v1_startup_bram_list_owns(0x4340));
 /* Success stops the scan, writes the count, restores the original index
  * and returns to the next source JSR. */
 h.cpu=(TheronV1ColdCpu){.pc=0x4343,.sp=0xd0,.a=1};
 ram[0x1d1]=2;ram[0x1d2]=3;ram[0x1d3]=9;
 n=0;
 while(h.cpu.pc!=0x42ca && n++<100)
  assert(theron_v1_startup_bram_list_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==0x42ca && h.cpu.sp==0xd5 &&
        read_at(&h.bus,index)==9 && read_at(&h.bus,(uint16_t)(index+1))==2);
 /* $42CA initializes the menu and enters the first $43A5 call.
  * The stream word, outer return and saved X remain on the live stack. */
 n=0;
 while(h.cpu.pc!=0x4391 && n++<30)
  assert(theron_v1_startup_bram_menu_step(&h.bus,&h.cpu,&cycles) && cycles);
 uint16_t menu=jp ? 0x4ec1 : 0x517c;
 assert(h.cpu.pc==0x4391 && h.cpu.sp==0xd0 && h.cpu.a==8 && h.cpu.x==9);
 assert(read_at(&h.bus,menu)==0 && read_at(&h.bus,menu+1)==9 &&
        read_at(&h.bus,menu+2)==8 && read_at(&h.bus,menu+3)==9);
 assert(!theron_v1_startup_bram_menu_owns(&h.bus,0x4391));
 h.cpu=(TheronV1ColdCpu){.pc=0x42ca,.sp=0xd5};
 op=read_at(&h.bus,0x437b);
 write_at(&h.bus,0x437b,(uint8_t)(op^1));
 assert(!theron_v1_startup_bram_menu_step(&h.bus,&h.cpu,&cycles));
 write_at(&h.bus,0x437b,op);
 h.cpu=(TheronV1ColdCpu){.pc=0x4343,.sp=0xd0,.a=1};
 write_at(&h.bus,0x21d4,0);
 assert(!theron_v1_startup_bram_list_step(&h.bus,&h.cpu,&cycles));
 stack(3,0x42c9);
 op=read_at(&h.bus,0x4344);write_at(&h.bus,0x4344,(uint8_t)(op^1));
 assert(!theron_v1_startup_bram_list_step(&h.bus,&h.cpu,&cycles));
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_STARTUP_TRACK_JP");
 const char *us=getenv("FIRESTAFF_THERON_STARTUP_TRACK_US");
 const char *bp=getenv("FIRESTAFF_THERON_BRAM_US");
 if (!jp || !us || !bp) return 77;
 FILE *f=fopen(bp,"rb");assert(f && fread(bram,1,2048,f)==2048 && fgetc(f)==EOF);fclose(f);
 uint32_t hash=2166136261u;for(unsigned i=0;i<2048;i++) hash=(hash^bram[i])*16777619u;
 assert(hash==0xbc90dd08u);
 region(jp,true);region(us,false);
 puts("Original JP/US startup directory list and regional BM prefix passed");return 0;
}
