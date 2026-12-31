#define THERON_TEST_VDC_REFERENCE 1
#include "../src/theron/theron_v1_native_scene_jp_render_vdc.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { uint8_t ports[4]; uint32_t events[8]; unsigned count; } Io;
static bool io_read(void *ctx,uint32_t addr,uint8_t *v)
{
 Io *io=ctx; unsigned p=addr&0x1fffu;
 if(p>=4 || io->count>=8) return false;
 *v=io->ports[p]; io->events[io->count++]=(0x10000u|p<<8|*v); return true;
}
static bool io_write(void *ctx,uint32_t addr,uint8_t v)
{
 Io *io=ctx; unsigned p=addr&0x1fffu;
 if(p>=4 || io->count>=8) return false;
 io->ports[p]=v; io->events[io->count++]=(0x20000u|p<<8|v); return true;
}
static bool same(TheronV1ColdCpu a,TheronV1ColdCpu b)
{ return a.pc==b.pc && a.sp==b.sp && a.a==b.a && a.x==b.x && a.y==b.y && a.p==b.p; }
static bool compare(TheronV1SceneColdMappedBus *b,uint8_t *ram,Io *io,TheronV1ColdCpu *cpu)
{
 uint8_t before[8192],after[8192]; Io old=*io;
 TheronV1ColdCpu gen=*cpu,ref=*cpu; unsigned gc=99,rc=99;
 memcpy(before,ram,8192);
 bool g=jb29_render_vdc_step(b,&gen,&gc);
 memcpy(after,ram,8192); Io result=*io;
 memcpy(ram,before,8192); *io=old;
 bool r=jb29_render_vdc_reference_step(b,&ref,&rc);
 if(g!=r || !same(gen,ref) || gc!=rc || memcmp(after,ram,8192) || memcmp(&result,io,sizeof *io)) {
  fprintf(stderr,"mismatch at %04x x=%02x\n",cpu->pc,cpu->x); abort();
 }
 *cpu=ref; return r;
}
int main(int argc,char **argv)
{
 assert(argc==2); FILE *f=fopen(argv[1],"rb"); assert(f);
 uint8_t ram[8192]={0},cd[262144]={0},bram[2048]={0};
 assert(!fseek(f,0x11800,SEEK_SET)); assert(fread(cd,1,sizeof cd,f)==sizeof cd); fclose(f);
 Io io={0};
 TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
  .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram,
  .read_other=io_read,.write_other=io_write,.other_context=&io};
 const uint8_t mpr[]={0xff,0xf8,0x68,0x77,0x78,0x69,0x69,0};
 TheronV1SceneColdMappedBus bus; assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 const uint8_t frame[]={0xd3,0xd0,0,0,0x07,0xce,0x70,0x0e,0xa2};
 unsigned steps=0;
 for(unsigned bank=0;bank<2;bank++) for(unsigned seed=0;seed<32;seed++) {
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,bank?0x71:0x69));
  memcpy(ram+0x1eb,frame,sizeof frame);
  for(unsigned i=0;i<32;i++) { ram[0x82+i]=(uint8_t)(seed*19+i*7); ram[0x62+i]=(uint8_t)(seed+i*3); }
  TheronV1ColdCpu cpu={.pc=0xc758,.sp=0xea,.p=0};
  unsigned n=0;
  while(cpu.pc!=0xd0d4 && n++<1000) { io.count=0; assert(compare(&bus,ram,&io,&cpu)); }
  assert(cpu.pc==0xd0d4); steps+=n;
 }
 for(unsigned pc=0xc758;pc<=0xc798;pc++) for(unsigned x=0;x<=8;x++) {
  memcpy(ram+0x1eb,frame,sizeof frame); io.count=0;
  TheronV1ColdCpu cpu={.pc=(uint16_t)pc,.sp=0xea,.x=(uint8_t)x,.y=0x9a,.a=0x83,.p=(x&1)?2:0};
  compare(&bus,ram,&io,&cpu);
 }
 memcpy(ram+0x1eb,frame,sizeof frame);
 TheronV1ColdCpu cpu={.pc=0xc758,.sp=0xea,.p=8},before=cpu; unsigned n=99;
 assert(!jb29_render_vdc_step(&bus,&cpu,&n) && same(cpu,before) && n==99);
 cpu.p=0; before=cpu; cd[0x2758]^=1;
 assert(!jb29_render_vdc_step(&bus,&cpu,&n) && same(cpu,before) && n==99);
 printf("PASS: VDC lift, %u routine steps, %u single-step cases, IO events checked\n",steps,65*9);
 return 0;
}
