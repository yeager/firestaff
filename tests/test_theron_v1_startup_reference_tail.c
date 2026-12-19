#include "theron_v1_startup_cde0.h"
#include "theron_v1_native_startup_index.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_native_scene_tile_helper.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
 for(unsigned bank=0;bank<7;bank++) if(bank==0 || bank==2 || bank==6)
  for(unsigned i=0;i<8192;i++) {
  size_t o=(jp?0x81800u:0x82000u)+bank*8192u+i;
  C(!fseek(f,(long)(o/2048u*2352u+16u+o%2048u),SEEK_SET));
  int v=fgetc(f); C(v!=EOF); cd[bank*8192u+i]=(uint8_t)v;
 }
 fclose(f);
 uint8_t mpr[]={0xff,0xf8,0x68,0x75,0x72,0x87,0x6a,0};
 TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,sizeof backup,
  NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 C(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 w(ram,0xf6,1,jp?0x4577:0x457d); w(ram,0xf6,3,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; w(ram,0xf6,6,jp?0x4204:0x4207); w(ram,0xf6,8,0x403f);
 uint16_t base=jp?0xcc32:0xcc45, type=jp?0x510c:0x5111, facing=jp?0x5104:0x5109;
 cpu=(TheronV1ColdCpu){.pc=base,.sp=0xf6,.p=0};
 for(unsigned i=0;i<35;i++) {
  unsigned a=2u*8192u+(base&8191u)+i; cd[a]^=1;
  C(!theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp)); cd[a]^=1;
 }
 for(unsigned i=0;i<8;i++) {
  unsigned a=(facing&8191u)+i; cd[a]^=1;
  C(!theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp)); cd[a]^=1;
 }
 for(unsigned i=0;i<7;i++) {
  unsigned a=(type&8191u)+i; cd[a]^=1;
  C(!theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp)); cd[a]^=1;
 }
 for(unsigned i=1;i<=9;i++) {
  unsigned a=0x100u|(uint8_t)(0xf6u+i); ram[a]^=1;
  C(!theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp)); ram[a]^=1;
 }
 for(unsigned mode=0;mode<4;mode++) {
  cpu=(TheronV1ColdCpu){.pc=base,.sp=0xf6,.p=0};
  ram[0x36]=mode==0?0xfe:0; ram[0x37]=mode==0?0xff:mode==1?0x0c:0x10;
  ram[0xb8]=mode==3?1:0;
  unsigned steps=0;
  while(cpu.pc!=base+0x68u && cpu.pc!=base+0x63u &&
        cpu.pc!=(jp?0x53efu:0x53f1u) && steps++<40) {
   if(cpu.pc==facing) {
    ram[0x1f5]^=1; C(!theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp)); ram[0x1f5]^=1;
   }
   if(cpu.pc==type) {
    ram[0x1f5]^=1; C(!theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp)); ram[0x1f5]^=1;
   }
   C(theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp) && n);
  }
  C(steps<40 && ram[0xb9]==0x0d);
  if(mode==0) C(cpu.pc==base+0x68u && cpu.sp==0xf6);
  if(mode==1) C(cpu.pc==base+0x63u && cpu.sp==0xf6);
  if(mode==2) C(cpu.pc==(jp?0x53ef:0x53f1) && cpu.sp==0xf4 && ram[0xb7]==4);
  if(mode==3) C(cpu.pc==base+0x63u && cpu.sp==0xf6 && ram[0xb7]==4);
 }
 /* The taken branch exits through either the zero-state service or
  * the $CD3F/$CD52 far gateway. Both calls push the real return. */
 for(unsigned nonzero=0;nonzero<2;nonzero++) {
  uint16_t exit_pc=jp?0xcc9a:0xccad;
  ram[jp?0xefb:0xefc]=(uint8_t)nonzero;
  cpu=(TheronV1ColdCpu){.pc=exit_pc,.sp=0xf6};
  unsigned at=2u*8192u+(exit_pc&8191u);
  cd[at]^=1; C(!theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp)); cd[at]^=1;
  C(theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp) && n==5);
  C(theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp) && n==(nonzero?4u:2u));
  C(theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp) && n==(nonzero?2u:4u));
  C(theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp) && n==7);
  C(cpu.pc==(nonzero?(jp?0xcd3fu:0xcd52u):0xc002u) && cpu.sp==0xf4);
  uint16_t raw=(uint16_t)(exit_pc+(nonzero?15u:9u));
  C(ram[0x1f5]==(uint8_t)raw && ram[0x1f6]==(uint8_t)(raw>>8));
  cpu.pc=(uint16_t)(raw+1u); cpu.sp=0xf6;
  C(theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp) && n==7 &&
    cpu.pc==0x4578u+(jp?0u:6u) && cpu.sp==0xf8);
 }
 /* The nonzero exit's nested inline gateway saves a real trampoline
  * frame, returns to the inline STA, then evaluates the source branch. */
 {
  uint16_t exit_pc=jp?0xcc9au:0xccadu, entry=jp?0xcd3fu:0xcd52u;
  uint16_t helper=jp?0x453au:0x4540u, next=jp?0xcd43u:0xcd56u;
  ram[jp?0xefb:0xefc]=1; ram[0xda]=2;
  cpu=(TheronV1ColdCpu){.pc=exit_pc,.sp=0xf6};
  unsigned count=0;
  while(cpu.pc!=entry && count++<8u)
   C(theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp) && n);
  C(cpu.pc==entry && cpu.sp==0xf4);
  C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) &&
    n==7 && cpu.pc==helper && cpu.sp==0xf2);
  ram[0x1f5]^=1;
  C(!theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&n)); ram[0x1f5]^=1;
  count=0;
  while(cpu.pc!=next && count++<60u)
   C(theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&n) && n);
  C(cpu.pc==next && cpu.sp==0xf2 && cpu.a==0xa0);
  count=0;
  while(cpu.pc!=next+73u && count++<12u)
   C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n);
  C(cpu.pc==(jp?0xcd8cu:0xcd9fu) && cpu.sp==0xf2 && ram[0xbb]==0xa0);
  /* Real nonzero branch: nested neighbor, then return to the index JSR.
   * Keep the outer frame from the preceding gateway intact. */
  ram[0x3f]=1; ram[0x40]=0x20; ram[0x41]=0x30;
  uint16_t neighbor=jp?0x50af:0x50b4, start=cpu.pc;
  uint16_t ret=(uint16_t)(start+12u);
  unsigned source=2u*8192u+(start&8191u);
  cd[source]^=1; C(!theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp)); cd[source]^=1;
  C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==5);
  C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==4);
  C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==4);
  C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==4);
  C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==7 &&
    cpu.pc==neighbor && cpu.sp==0xf0);
  C(ram[0x1f1]==(uint8_t)(ret-1u) && ram[0x1f2]==(uint8_t)((ret-1u)>>8));
  ram[0x1f3]^=1; C(!theron_v1_startup_cde0_neighbor_step(&bus,&cpu,&n,jp)); ram[0x1f3]^=1;
  unsigned hops=0;
  while(cpu.pc!=ret && hops++<32u)
   C(theron_v1_startup_cde0_neighbor_step(&bus,&cpu,&n,jp) && n);
  C(hops<32u && cpu.pc==ret && cpu.sp==0xf2);
  C(ram[0x32]==0x21 && ram[0x33]==0x30);
  C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==4);
  C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==4);
  C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==4);
  C(cpu.pc==(jp?0xcd9eu:0xcdb1u) && cpu.sp==0xf2);
  /* Execute the real index JSR and retain its nested frame. */
  uint16_t index=jp?0x5b8du:0x5b8fu, call=cpu.pc;
  uint8_t expected=(uint8_t)(cpu.x+(unsigned)cpu.a*4u);
  unsigned callbyte=2u*8192u+(call&8191u);
  cd[callbyte+1u]^=1;
  C(!theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp)); cd[callbyte+1u]^=1;
  C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==7 &&
    cpu.pc==index && cpu.sp==0xf0u);
  for(unsigned i=1;i<=13;i++) {
   unsigned a=0x100u|(uint8_t)(cpu.sp+i); ram[a]^=1;
   C(!theron_v1_native_startup_index_step(&bus,&cpu,&n,jp)); ram[a]^=1;
  }
  for(unsigned i=0;i<10;i++) {
   unsigned a=index&8191u; cd[a+i]^=1;
   C(!theron_v1_native_startup_index_step(&bus,&cpu,&n,jp)); cd[a+i]^=1;
  }
  unsigned ticks=0,steps=0;
  while(cpu.pc!=call+3u && steps++<8u) {
   C(theron_v1_native_startup_index_step(&bus,&cpu,&n,jp)); ticks+=n;
  }
  C(steps==8u && ticks==25u && cpu.pc==call+3u && cpu.sp==0xf2u);
  C(cpu.a==expected && cpu.y==expected);
  /* Source slot table in mapped work RAM. Exercise both sentinel bytes
   * and the nonempty branch through the saved-Y JSR frame. */
  TheronV1ColdCpu after_index=cpu;
  for(unsigned mode=0;mode<3;mode++) {
   cpu=after_index;
   ram[(jp?0xc0bu:0xc0cu)+cpu.y]=mode==2?0x12:0xff;
   ram[(jp?0xc83u:0xc84u)+cpu.y]=mode==0?0xff:0x34;
   unsigned count=0;
   while(cpu.pc!=(jp?0x5d8bu:0x5d8du) &&
         cpu.pc!=(jp?0xcd9au:0xcdadu) && count++<15u)
    C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n);
   C(count<15u);
   if(mode==0) C(cpu.pc==(jp?0xcd9au:0xcdadu) && cpu.sp==0xf2 && ram[0xb9]==1);
   else {
    C(cpu.pc==(jp?0x5d8bu:0x5d8du) && cpu.sp==0xefu);
    C(ram[0x1f0]==(uint8_t)(jp?0xcdbcu:0xcdcfu) &&
      ram[0x1f1]==(uint8_t)((jp?0xcdbcu:0xcdcfu)>>8) &&
      ram[0x1f2]==ram[0x33]);
   }
  }
  /* Corrupt every byte of the new source window and outer frame. */
  uint16_t slot=jp?0xcda1u:0xcdb4u;
  cpu=after_index;
  for(unsigned i=0;i<39;i++) {
   unsigned a=2u*8192u+(slot&8191u)+i; cd[a]^=1;
   C(!theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp)); cd[a]^=1;
  }
  for(unsigned i=3;i<=13;i++) {
   unsigned a=0x100u|(uint8_t)(cpu.sp+i); ram[a]^=1;
   C(!theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp)); ram[a]^=1;
  }



 }
 /* Selected $CA9A slot target, from original bank $6E. The outer
  * gateway frame is constructed; the helper and restore run normally. */
 {
  bus.mpr[6]=0x6e;
  w(ram,0xea,1,jp?0x4621:0x4627); ram[0x1ed]=0x6a;
  w(ram,0xea,4,jp?0x5d8f:0x5d91); w(ram,0xea,6,jp?0xcdbc:0xcdcf);
  ram[0x1f2]=0x42; w(ram,0xea,9,jp?0x4577:0x457d);
  w(ram,0xea,11,jp?0xcca9:0xccbc); w(ram,0xea,13,jp?0x4577:0x457d);
  w(ram,0xea,15,jp?0x4621:0x4627); ram[0x1fb]=0x69;
  w(ram,0xea,18,jp?0x4204:0x4207); w(ram,0xea,20,0x403f);
  cpu=(TheronV1ColdCpu){.pc=0xca9a,.sp=0xea,.a=0x35,.x=0x24,.y=0x20};
  for(unsigned i=1;i<=20;i++) {
   if(i==8u) continue; /* saved Y */
   unsigned a=0x100u|(uint8_t)(cpu.sp+i); ram[a]^=1;
   C(!theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n)); ram[a]^=1;
  }
  for(unsigned i=0;i<48;i++) {
   unsigned a=6u*8192u+(0xca9au&8191u)+i; cd[a]^=1;
   C(!theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n)); cd[a]^=1;
  }
  for(unsigned i=0;i<3;i++)
   C(theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n) && n);
  C(cpu.pc==(jp?0x453a:0x4540) && cpu.sp==0xe8);
  unsigned steps=0; uint16_t restore=jp?0x4578:0x457e;
  while(cpu.pc!=0xcaa2 && steps++<80)
   C(theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&n) && n);
  C(steps<80 && cpu.sp==0xe8);
  /* Exercise the three actual slot-prefix outcomes. The nested target
   * at the ensuing JSR/JMP remains a separate handoff. */
  TheronV1ColdCpu after=cpu;
  uint8_t stack_copy[32]; memcpy(stack_copy,ram+0x1e0,sizeof stack_copy);
  for(unsigned mode=0;mode<3;mode++) {
   cpu=after; memcpy(ram+0x1e0,stack_copy,sizeof stack_copy);
   ram[0x36]=mode==1?0xfe:0x12; ram[0x37]=mode==1?0xff:0x05;
   if(mode==2) cpu.x=0x80;
   uint16_t endpoint=mode==1?0xcc80u:mode==2?0xcbebu:0xcac7u;
   unsigned count=0;
   while(cpu.pc!=endpoint && count++<32)
    C(theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n) && n);
   C(count<32 && cpu.sp==0xe6);
   if(mode!=1) C(ram[0xba]==cpu.x && ram[0xbb]==cpu.y && ram[0x37]==5);
   if(mode==0) {
    C(theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n) && n==7);
    C(cpu.pc==(jp?0x5142u:0x5147u) && cpu.sp==0xe4 &&
      ram[0x1e5]==0xc9 && ram[0x1e6]==0xca);
   } else if(mode==2) {
    TheronV1ColdCpu at_cb=cpu;
    uint8_t cb_stack[32]; memcpy(cb_stack,ram+0x1e0,sizeof cb_stack);
    for(unsigned sentinel=0;sentinel<2;sentinel++) {
     cpu=at_cb; memcpy(ram+0x1e0,cb_stack,sizeof cb_stack);
     ram[0x36]=0x12; ram[0x37]=0x05;
     ram[0x38]=sentinel?0xfe:0x12; ram[0x39]=sentinel?0xff:0x05;
     for(unsigned i=0;i<17;i++) {
      unsigned a=6u*8192u+(0xcbebu&8191u)+i; cd[a]^=1;
      C(!theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n)); cd[a]^=1;
     }
     C(theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n) && n==29);
     C(cpu.pc==0xcbf2u && cpu.sp==0xe6u && ram[0xb5]==0x12 && ram[0xb6]==0x05);
     C(theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n) && n==29);
     C(cpu.pc==0xcbf9u && ram[0x36]==ram[0x38] && ram[0x37]==ram[0x39]);
     C(theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n) && n==7);
     uint16_t pointer=jp?0x5179u:0x517eu;
     C(cpu.pc==pointer && cpu.sp==0xe4u);
     for(unsigned i=0;i<25;i++) {
      unsigned a=(pointer&8191u)+i; cd[a]^=1;
      C(!theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n)); cd[a]^=1;
     }
     ram[0x1e5]^=1;
     C(!theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n)); ram[0x1e5]^=1;
     unsigned count=0;
     while(cpu.pc!=0xcbfcu && cpu.pc!=(jp?0x5142u:0x5147u) && count++<8u)
      C(theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n) && n);
     C(count<8u);
     if(sentinel) C(cpu.pc==0xcbfcu && cpu.sp==0xe6u);
     else C(cpu.pc==(jp?0x5142u:0x5147u) && cpu.sp==0xe2u);
    }
   } else if(mode==1) {
    uint8_t high=ram[0x1e7],low=ram[0x1e8];
    for(unsigned i=0;i<7;i++) {
     unsigned a=6u*8192u+(0xcc80u&8191u)+i; cd[a]^=1;
     C(!theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n)); cd[a]^=1;
    }
    unsigned count=0;
    while(cpu.pc!=(jp?0x4578u:0x457eu) && count++<8u)
     C(theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n) && n);
    C(count==5u && cpu.sp==0xeau && ram[0x37]==high && ram[0x36]==low);
   }
  }
  /* Compare the pointer against the saved slot. Exercise equality,
   * both sentinel values, and the loop back to the pointer reader. */
  for(unsigned mode=0;mode<5;mode++) {
   memcpy(ram+0x1e0,stack_copy,sizeof stack_copy);
   cpu=(TheronV1ColdCpu){.pc=0xcbfc,.sp=0xe6,.a=0x5a,.x=0x24,.y=0x20};
   ram[0x36]=mode==1?0xfe:mode==2?0xff:0x12;
   ram[0x37]=mode==1 || mode==2?0xff:mode==0?0xc5:0x05;
   ram[0xb5]=mode==0?0x12:0x34; ram[0xb6]=0x05;
   if(mode==0) for(unsigned i=0;i<64;i++) {
    unsigned a=6u*8192u+(0xcbfcu&8191u)+i; cd[a]^=1;
    C(!theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n)); cd[a]^=1;
   }
   uint16_t endpoint=mode==0?0xcc2bu:mode==1 || mode==2?0xcc70u:0xcbf9u;
   unsigned count=0;
   while(cpu.pc!=endpoint && count++<32u)
    C(theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n) && n);
   C(count<32 && cpu.sp==0xe6u);
   if(mode==0) {
    C(theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n) && n==29);
    C(ram[0xb3]==0x12 && ram[0xb4]==0xc5);
    C(theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n) && n==29);
    C(theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n) && n==7);
    C(cpu.pc==(jp?0x5142u:0x5147u) && cpu.sp==0xe4u);
   }
  }
  /* Alternate post-builder path: save A, call the pointer and mapper,
   * write the two-byte slot, then hand off to the second builder. */
  memcpy(ram+0x1e0,stack_copy,sizeof stack_copy);
  ram[0]=0x68; ram[0x1e7]=0x05; ram[0x1e8]=0x12;
  ram[0x3a]=0x40; ram[0x3b]=0x20;
  ram[0xb3]=0xfe; ram[0xb4]=0xff; ram[0xb5]=0x12; ram[0xb6]=0x05;
  cpu=(TheronV1ColdCpu){.pc=0xcc3c,.sp=0xe6,.a=0x05,.x=0x24,.y=0x20};
  for(unsigned i=0;i<68;i++) {
   unsigned a=6u*8192u+(0xcc3cu&8191u)+i; cd[a]^=1;
   C(!theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n)); cd[a]^=1;
  }
  unsigned count=0; bool mapped=false, pointer_return=false;
  while(cpu.pc!=0xcc64u && count++<60u) {
   if(cpu.pc==(jp?0x44e7u:0x44edu)) {
    mapped=true;
    unsigned a=(cpu.pc&8191u); cd[a]^=1;
    C(!theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n)); cd[a]^=1;
   }
   if(cpu.pc==0xcc4eu) pointer_return=true;
   C(theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n) && n);
  }
  C(count<60u && mapped && pointer_return && cpu.sp==0xe6u &&
    bus.mpr[3]==0x6du && ram[0x40]==0xfe && ram[0x41]==0xff);
  C(theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n) && n==7);
  C(cpu.pc==(jp?0x5142u:0x5147u) && cpu.sp==0xe4u &&
    ram[0x1e5]==0x66 && ram[0x1e6]==0xcc);
  /* Supply the second builder's RTS; the remaining source restores
   * the selected slot pointer and returns to the gateway. */
  cpu.pc=0xcc67; cpu.sp=0xe6; cpu.a=0x05; count=0;
  while(cpu.pc!=0xcc80u && count++<40u)
   C(theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n) && n);
  C(count<40u && ram[0x40]==0xfe && ram[0x41]==0xff);
  for(unsigned i=0;i<5;i++)
   C(theron_v1_native_game_command_slot_step(&bus,&cpu,jp,&n) && n);
  C(cpu.pc==restore && cpu.sp==0xeau && ram[0x36]==0x12 && ram[0x37]==0x05);
  bus.mpr[3]=0x75;
  cpu=after; memcpy(ram+0x1e0,stack_copy,sizeof stack_copy);
  /* Supply the target RTS to test trampoline restoration with the saved frame. */
  ++cpu.sp; uint16_t lo=ram[0x100u|cpu.sp];
  ++cpu.sp; uint16_t hi=ram[0x100u|cpu.sp];
  cpu.pc=(uint16_t)((lo|(hi<<8))+1u);
  C(cpu.pc==restore && cpu.sp==0xea);
  steps=0;
  while(cpu.pc!=0x4622u && cpu.pc!=0x4628u && steps++<20)
   C(theron_v1_native_game_command_reference_restore_step(&bus,&cpu,jp,&n) && n);
  C(steps<20 && cpu.sp==0xec && cpu.pc==(jp?0x4622:0x4628) &&
    cpu.a==0x35 && cpu.x==0x24 && cpu.y==0x20);
  bus.mpr[6]=0x6a;
 }
 /* Selected reference: real pointer entry, its inline BSR and the
  * sentinel path. The builder owns the non-sentinel nested instructions. */
 TheronV1NativeSceneTileHelperSource tile={0};
 tile.tag=UINT32_C(0x54485031);
 tile.trampoline_pc=jp?0x453a:0x4540;
 tile.pointer_pc=jp?0x5179:0x517e;
 tile.builder_pc=jp?0x5142:0x5147;
 memcpy(tile.pointer,cd+(tile.pointer_pc&8191u),sizeof tile.pointer);
 memcpy(tile.builder,cd+(tile.builder_pc&8191u),sizeof tile.builder);
 bus.mpr[3]=0x74;
 uint16_t at=jp?0xcc95:0xcca8;
 for(unsigned i=0;i<5;i++) {
  unsigned a=2u*8192u+(at&8191u)+i; cd[a]^=1;
  cpu=(TheronV1ColdCpu){.pc=at,.sp=0xf6};
  C(!theron_v1_startup_reference_pointer_step(&bus,&cpu,&n,jp)); cd[a]^=1;
 }
 for(unsigned i=1;i<=9;i++) {
  unsigned a=0x100u|(uint8_t)(0xf6u+i); ram[a]^=1;
  cpu=(TheronV1ColdCpu){.pc=at,.sp=0xf6};
  C(!theron_v1_startup_reference_pointer_step(&bus,&cpu,&n,jp)); ram[a]^=1;
 }
 for(unsigned sentinel=0;sentinel<2;sentinel++) {
  cpu=(TheronV1ColdCpu){.pc=at,.sp=0xf6};
  ram[0x36]=sentinel?0xfe:0; ram[0x37]=sentinel?0xff:0;
  C(theron_v1_startup_reference_pointer_step(&bus,&cpu,&n,jp) && n==7 &&
    cpu.pc==tile.pointer_pc && cpu.sp==0xf4);
  unsigned steps=0;
  while(cpu.pc!=tile.pointer_pc+12u && cpu.pc!=at+3u && steps++<8) {
   C(theron_v1_native_scene_tile_helper_step(&tile,&bus,&cpu,&n)!=
     THERON_NATIVE_TILE_HELPER_INVALID && n);
  }
  C(steps<8);
  if(!sentinel) {
   C(cpu.pc==tile.pointer_pc+12u);
   C(theron_v1_native_scene_tile_helper_step(&tile,&bus,&cpu,&n)==
     THERON_NATIVE_TILE_HELPER_POINTER_MAP && n==8 && cpu.pc==tile.builder_pc);
  } else {
   C(cpu.pc==at+3u && cpu.sp==0xf6);
   C(theron_v1_startup_reference_pointer_step(&bus,&cpu,&n,jp) &&
     n==4 && cpu.pc==base+4u);
  }
 }
 /* Equal-type continuation uses the source projection and mapper,
  * then selects a table entry or branches to the next reference path. */
 for(unsigned i=0;i<45;i++) {
  unsigned a=2u*8192u+((base+35u)&8191u)+i; cd[a]^=1;
  cpu=(TheronV1ColdCpu){.pc=base+35u,.sp=0xf6};
  C(!theron_v1_startup_reference_project_step(&bus,&cpu,&n,jp)); cd[a]^=1;
 }
 tile.map3_pc=jp?0x44e7:0x44ed;
 memcpy(tile.map3,cd+(tile.map3_pc&8191u),sizeof tile.map3);
 uint16_t project=jp?0x5434:0x5436;
 memcpy(tile.actor_project,cd+(project&8191u),sizeof tile.actor_project);
 for(unsigned mode=0;mode<4;mode++) {
  bus.mpr[3]=0x75; ram[0]=0x70; ram[0xb7]=(uint8_t[]){4,5,10,11}[mode];
  cpu=(TheronV1ColdCpu){.pc=base+35u,.sp=0xf6};
  unsigned steps=0; bool projected=false,mapped=false,direct=false;
  while(cpu.pc!=base+99u && cpu.pc!=(jp?0xcc7fu:0xcc92u) && steps++<100u) {
   if(theron_v1_startup_reference_project_frame(&bus,&cpu,jp)) {
    if(cpu.pc==project) {
     projected=true;
     ram[0x1f5]^=1; C(!theron_v1_startup_reference_project_frame(&bus,&cpu,jp)); ram[0x1f5]^=1;
    }
    if(cpu.pc==tile.map3_pc) {
     mapped=true; if(cpu.sp==0xf4u) direct=true;
     unsigned a=0x100u|(uint8_t)(cpu.sp+1u); ram[a]^=1;
     C(!theron_v1_startup_reference_project_frame(&bus,&cpu,jp)); ram[a]^=1;
    }
    C(theron_v1_native_scene_tile_helper_step(&tile,&bus,&cpu,&n)==
      THERON_NATIVE_TILE_HELPER_STEP && n);
   } else C(theron_v1_startup_reference_project_step(&bus,&cpu,&n,jp) && n);
  }
  C(steps<100 && projected && mapped);
  if(mode==0 || mode==3) C(cpu.pc==base+99u && !direct);
  else {
   C(cpu.pc==(jp?0xcc7fu:0xcc92u) && direct);
   C(theron_v1_startup_reference_project_step(&bus,&cpu,&n,jp) && n==7);
   C(cpu.sp==0xf6 && cpu.pc==(uint16_t)(ram[0x8a]|((unsigned)ram[0x8b]<<8)));
  }
 }
 /* Full selected-slot loop falls through to the projector. The JSR
  * owns its own frame; model only the completed child return here. */
 {
  uint16_t at=jp?0xcdc8u:0xcddbu;
  cpu=(TheronV1ColdCpu){.pc=at,.sp=0xf2};
  w(ram,0xf2,1,jp?0x4577:0x457d);
  w(ram,0xf2,3,jp?0xcca9:0xccbc);
  w(ram,0xf2,5,jp?0x4577:0x457d);
  w(ram,0xf2,7,jp?0x4621:0x4627);
  ram[0x1fb]=0x69; w(ram,0xf2,10,jp?0x4204:0x4207);
  w(ram,0xf2,12,0x403f);
  ram[0x32]=0x12; ram[0x33]=0x34;
  unsigned a=2u*8192u+(at&8191u);
  for(unsigned i=0;i<22;i++) {
   cd[a+i]^=1; C(!theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp)); cd[a+i]^=1;
  }
  for(unsigned i=1;i<=13;i++) {
   unsigned q=0x100u|(uint8_t)(0xf2u+i); ram[q]^=1;
   C(!theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp)); ram[q]^=1;
  }
  C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==4 && cpu.x==0x12);
  C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==4 && cpu.y==0x34);
  C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==7 &&
    cpu.pc==(jp?0x5034u:0x5039u) && cpu.sp==0xf0);
  C(ram[0x1f1]==(uint8_t)(at+6u) && ram[0x1f2]==(uint8_t)((at+6u)>>8));
  for(unsigned mode=0;mode<3;mode++) {
   cpu.pc=at+7u; cpu.sp=0xf2;
   ram[0x36]=mode==0?0:0xfe; ram[0x37]=mode==1?0xff:0;
   unsigned steps=0;
   while(cpu.pc!=at+19u && cpu.pc!=at+44u && steps++<8u)
    C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n);
   C(steps<8u);
   if(mode==1) C(cpu.pc==at+44u && cpu.sp==0xf2);
   else {
    C(cpu.pc==at+19u);
    C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==7 &&
      cpu.pc==(jp?0x510cu:0x5111u) && cpu.sp==0xf0);
   }
  }
 }
 /* Full-slot type helper and its two distinct downstream calls. */
 {
  uint16_t full=jp?0xcdc8u:0xcddbu, type=jp?0x510cu:0x5111u;
  w(ram,0xf2,1,jp?0x4577:0x457d); w(ram,0xf2,3,jp?0xcca9:0xccbc);
  w(ram,0xf2,5,jp?0x4577:0x457d); w(ram,0xf2,7,jp?0x4621:0x4627);
  ram[0x1fb]=0x69; w(ram,0xf2,10,jp?0x4204:0x4207); w(ram,0xf2,12,0x403f);
  cpu=(TheronV1ColdCpu){.pc=full+19u,.sp=0xf2,.p=0};
  for(unsigned i=0;i<42u;i++) {
   unsigned a=2u*8192u+(full&8191u)+i; cd[a]^=1;
   C(!theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp)); cd[a]^=1;
  }
  for(unsigned value=0;value<256u;value++) {
   cpu=(TheronV1ColdCpu){.pc=full+19u,.sp=0xf2,.p=0};
   ram[0x37]=(uint8_t)value;
   C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==7 &&
     cpu.pc==type && cpu.sp==0xf0);
   unsigned a=type&8191u;
   for(unsigned i=0;i<7u;i++) {
    cd[a+i]^=1; C(!theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp)); cd[a+i]^=1;
   }
   for(unsigned i=1;i<=2u;i++) {
    unsigned q=0x100u|(uint8_t)(cpu.sp+i); ram[q]^=1;
    C(!theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp)); ram[q]^=1;
   }
   const unsigned cycles[]={4,2,2,2,7};
   for(unsigned i=0;i<5u;i++)
    C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==cycles[i]);
   C(cpu.pc==full+22u && cpu.sp==0xf2 && cpu.a==((value&0x3cu)>>2));
   C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==2);
   bool small=cpu.a<3u;
   C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==(small?4u:2u));
   C(cpu.pc==full+(small?39u:26u));
   C(theron_v1_startup_reference_exit_step(&bus,&cpu,&n,jp) && n==7 &&
     cpu.pc==(small?(jp?0x5179u:0x517eu):(jp?0x5142u:0x5147u)) && cpu.sp==0xf0);
  }
 }
 return true;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 return run(jp,true)&&run(us,false)?0:1;
}
