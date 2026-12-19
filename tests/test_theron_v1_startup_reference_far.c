#include "theron_v1_startup_far_entry.h"
#include "theron_v1_startup_reference_far_frame.h"
#include "theron_v1_startup_far_return.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t memory[65536];
static uint8_t peek(void *ctx,uint16_t a) { (void)ctx; return memory[a]; }
static void write_byte(void *ctx,uint16_t a,uint8_t v)
{ (void)ctx; memory[a]=v; }
static void word(uint8_t sp,unsigned off,uint16_t value)
{
 memory[0x2100u|(uint8_t)(sp+off)]=(uint8_t)value;
 memory[0x2100u|(uint8_t)(sp+off+1u)]=(uint8_t)(value>>8);
}
static uint8_t pop(TheronV1SystemIrq1Cpu *c)
{ ++c->core.sp; return memory[0x2100u|c->core.sp]; }
static void check(const char *path,const char *md5,bool jp)
{
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
 uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
 fclose(f);
 TheronV1StartupFarSource source={0};
 assert(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&source));
 size_t base=jp?0x81800u:0x82000u;
 uint16_t caller=jp?0xd839u:0xd84cu,wrapper=jp?0x45ddu:0x45e3u;
 uint16_t ret=jp?0x4622u:0x4628u;
 memset(memory,0,sizeof memory);
 assert(scene_media_copy_user(raw,(size_t)len,md5,base+2u*8192u+(caller&8191u),
    memory+caller,5));
 assert(scene_media_copy_user(raw,(size_t)len,md5,base+(wrapper&8191u),
    memory+wrapper,sizeof source.wrapper));
 assert(scene_media_copy_user(raw,(size_t)len,md5,base+(ret&8191u),memory+ret,8));
 assert(scene_media_copy_user(raw,(size_t)len,md5,base+6u*8192u+(0xcf91u&8191u),
    memory+0xcf91,sizeof source.reference_target));
 assert(scene_media_copy_user(raw,(size_t)len,md5,base+0x36u,memory+0x4036,1));
 assert(scene_media_copy_user(raw,(size_t)len,md5,base+((jp?0x5d9du:0x5d9fu)&8191u),
    memory+(jp?0x5d9du:0x5d9fu),5));
 /* Original terminator and caller instructions following the inline list. */
 assert(scene_media_copy_user(raw,(size_t)len,md5,base+((jp?0x494au:0x4950u)&8191u),
    memory+(jp?0x494a:0x4950),6));
 memory[0x2000]=0x68;
 word(0xf2,1,jp?0x4577:0x457d); word(0xf2,3,jp?0xcc94:0xcca7);
 word(0xf2,5,jp?0x4577:0x457d); word(0xf2,7,jp?0x4621:0x4627);
 memory[0x21fb]=0x69; word(0xf2,10,jp?0x4204:0x4207); word(0xf2,12,0x403f);
 /* The outline return leaves the two selected far frames intact. */
 uint8_t saved_stack[25]; memcpy(saved_stack,memory+0x21e7,sizeof saved_stack);
 const uint8_t outline_frame[]={
  jp?0x21:0x27,0x46,0x6b,jp?0xe9:0xf7,0xc7,
  jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
  jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
  jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
 memcpy(memory+0x21e7,outline_frame,sizeof outline_frame);
 TheronV1HostCpuIrqBus outline_bus={.peek=peek,.read=peek,.write=write_byte};
 assert(theron_v1_startup_selected_outline_return_frame(&outline_bus,0xe6,jp));
 assert(!theron_v1_startup_selected_outline_return_frame(&outline_bus,0xe5,jp));
 for (unsigned i=0xe7;i<=0xff;i++) {
  memory[0x2100u|i]^=1;
  assert(!theron_v1_startup_selected_outline_return_frame(&outline_bus,0xe6,jp));
  memory[0x2100u|i]^=1;
 }
 for (unsigned i=0;i<6;i++) {
  unsigned pc=(jp?0x494au:0x4950u)+i; memory[pc]^=1;
  assert(!theron_v1_startup_selected_outline_return_frame(&outline_bus,0xe6,jp));
  memory[pc]^=1;
 }
 memcpy(memory+0x21e7,saved_stack,sizeof saved_stack);
 free(raw);
 uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x69,0x6a,0x6a,0};
 TheronV1HostCpuIrqBus bus={.peek=peek,.read=peek,.write=write_byte};
 TheronV1SystemIrq1Cpu cpu={.core={.pc=caller,.sp=0xf2,.p=0},.a=0x22,.x=0x33,.y=0x44};
 TheronV1StartupFarEntry state={0};
 for(unsigned i=0;i<5;i++) {
  memory[caller+i]^=1;
  assert(theron_v1_startup_far_entry_step(&source,&state,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
  assert(cpu.core.pc==caller && cpu.core.sp==0xf2 && !state.active);
  memory[caller+i]^=1;
 }
 for(unsigned i=0xf3;i<=0xff;i++) {
  memory[0x2100u|i]^=1;
  assert(theron_v1_startup_far_entry_step(&source,&state,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
  memory[0x2100u|i]^=1;
 }
 mpr[6]=0x69;
 assert(theron_v1_startup_far_entry_step(&source,&state,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
 mpr[6]=0x6a;
 unsigned steps=0; TheronV1StartupFarResult r;
 do {
  uint16_t pc=cpu.core.pc;
  if (pc==(uint16_t)(wrapper+0x42u)) {
   for(unsigned i=0;i<sizeof source.reference_target;i++) {
    memory[0xcf91u+i]^=1;
    assert(theron_v1_startup_far_entry_step(&source,&state,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
    assert(cpu.core.pc==pc);
    memory[0xcf91u+i]^=1;
   }
  }
  r=theron_v1_startup_far_entry_step(&source,&state,&cpu,mpr,&bus);
  if(r==THERON_START_FAR_INVALID) fprintf(stderr,"jp=%d pc=%04x sp=%02x a=%02x y=%02x mpr6=%02x steps=%u\n",jp,pc,cpu.core.sp,cpu.a,cpu.y,mpr[6],steps);
  assert(r!=THERON_START_FAR_INVALID && ++steps<60);
 } while(r==THERON_START_FAR_STEP);
 assert(cpu.core.pc==0xcf91 && cpu.core.sp==0xed && mpr[6]==0x6e);
 assert(memory[0x21ee]==(jp?0x21:0x27) && memory[0x21ef]==0x46 &&
        memory[0x21f0]==0x6a && memory[0x21f1]==(uint8_t)(caller+4u) &&
        memory[0x21f2]==(uint8_t)((caller+4u)>>8));
 /* Simulate the callee RTS; its body is outside this gateway test. */
 uint16_t lo=pop(&cpu),hi=pop(&cpu);
 cpu.core.pc=(uint16_t)((lo|(hi<<8u))+1u);
 assert(cpu.core.pc==ret && cpu.core.sp==0xef);
 for(unsigned i=0xf0;i<=0xff;i++) {
  memory[0x2100u|i]^=1;
  assert(theron_v1_startup_far_return_step(&source,0x6a,&cpu,mpr,&bus)==THERON_START_FRET_INVALID);
  memory[0x2100u|i]^=1;
 }
 TheronV1StartupFarReturn rr;
 do {
  rr=theron_v1_startup_far_return_step(&source,0x6a,&cpu,mpr,&bus);
  if(rr==THERON_START_FRET_INVALID) fprintf(stderr,"return jp=%d pc=%04x sp=%02x mpr6=%02x\n",jp,cpu.core.pc,cpu.core.sp,mpr[6]);
  assert(rr!=THERON_START_FRET_INVALID);
 } while(rr==THERON_START_FRET_STEP);
 assert(cpu.core.pc==caller+5u && cpu.core.sp==0xf2 && mpr[6]==0x6a);
 /* The selected $D663/$D676 calls $5D9D/$5D9F, whose far
  * descriptor targets $6C:$D3FD. The D663 caller frame remains live. */
 uint16_t nested=jp?0x5d9du:0x5d9fu;
 word(0xee,1,jp?0xd665:0xd678);
 word(0xee,3,jp?0xd81d:0xd830);
 cpu=(TheronV1SystemIrq1Cpu){.core={.pc=nested,.sp=0xee,.p=0},.a=0x22,.x=0x33,.y=0x44};
 state=(TheronV1StartupFarEntry){0}; steps=0;
 for(unsigned i=0xef;i<=0xff;i++) {
  memory[0x2100u|i]^=1;
  assert(theron_v1_startup_far_entry_step(&source,&state,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
  memory[0x2100u|i]^=1;
 }
 do {
  r=theron_v1_startup_far_entry_step(&source,&state,&cpu,mpr,&bus);
  assert(r!=THERON_START_FAR_INVALID && ++steps<60);
 } while(r==THERON_START_FAR_STEP);
 assert(cpu.core.pc==0xd3fd && cpu.core.sp==0xe9 && mpr[6]==0x6c);
 lo=pop(&cpu); hi=pop(&cpu); cpu.core.pc=(uint16_t)((lo|(hi<<8u))+1u);
 assert(cpu.core.pc==ret && cpu.core.sp==0xeb);
 for(unsigned i=0xec;i<=0xff;i++) {
  memory[0x2100u|i]^=1;
  assert(theron_v1_startup_far_return_step(&source,0x6a,&cpu,mpr,&bus)==THERON_START_FRET_INVALID);
  memory[0x2100u|i]^=1;
 }
 do {
  rr=theron_v1_startup_far_return_step(&source,0x6a,&cpu,mpr,&bus);
  assert(rr!=THERON_START_FRET_INVALID);
 } while(rr==THERON_START_FRET_STEP);
 assert(cpu.core.pc==nested+5u && cpu.core.sp==0xee && mpr[6]==0x6a);
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
 if(!jp || !us) return 77;
 check(jp,THERON_TRACK02_MD5_JP_BIN,true); check(us,THERON_TRACK02_MD5_US_BIN,false);
 puts("PASS: authentic JP/US selected-scene far gateway and return"); return 0;
}
