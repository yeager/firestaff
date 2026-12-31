#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_native_boot_pointer.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { unsigned count; uint32_t address[16]; uint8_t value[16]; } VdcWrites;
static bool record_vdc_write(void *context,uint32_t address,uint8_t value)
{
 VdcWrites *w=context;
 if(!w || w->count>=16u) return false;
 w->address[w->count]=address; w->value[w->count++]=value; return true;
}
static void run(const char *path,const char *md5,size_t base)
{
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
 uint8_t *raw=malloc(len),*ram=calloc(1,8192),*cd=calloc(1,262144);
 uint8_t backup[2048]={0};
 assert(raw && ram && cd && fread(raw,1,len,f)==(size_t)len); fclose(f);
 assert(theron_v1_track02_raw_bytes_match_md5(raw,len,md5));
 for(unsigned i=0;i<8192;i++) {
   size_t u=base+i,p=u/2048u*2352u+16u+u%2048u;
   assert(p<(size_t)len); cd[0x30000u+i]=raw[p];
 }
 for(unsigned i=0;i<8192;i++) {
   size_t u=base+8192u+i,p=u/2048u*2352u+16u+u%2048u;
   assert(p<(size_t)len); cd[0x32000u+i]=raw[p];
 }
 const uint8_t mpr[]={0xff,0xf8,0x82,0x68,0x69,0x6a,0x6b,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 unsigned sp=0xe7,off=3;
 const uint8_t frames[]={0xbc,0x42,0x9c,0x42,0x60,0x4d};
 memcpy(ram+0x100+sp+off+1,frames,sizeof frames);
 assert(theron_v1_native_stage_root_frame(&bus,sp,off));
 ram[0x100+sp+off+5]^=1;
 assert(!theron_v1_native_stage_root_frame(&bus,sp,off));
 ram[0x100+sp+off+5]^=1;
 cd[0x30000+((0x42ba)&8191)]^=1;
 assert(!theron_v1_native_stage_root_frame(&bus,sp,off));
 cd[0x30000+((0x42ba)&8191)]^=1;
 bus.mpr[3]=0x69;
 assert(!theron_v1_native_stage_root_frame(&bus,sp,off));
 size_t mapped_trampoline=base==0x264000u ? 0x2bd4a0u : 0x2bcb70u;
 assert(mapped_trampoline+69u<(size_t)len);
 memcpy(ram+0x1aa0u,raw+mapped_trampoline,69u);
 bus.mpr[2]=0x80; bus.mpr[3]=0x81;
 memset(ram+0x100u,0,256);
 const uint8_t mapped_far_stack[]={0x6f,0x43,0xbc,0x42,0x9c,0x42,0x60,0x4d};
 memcpy(ram+0x100u+0xf8u,mapped_far_stack,sizeof mapped_far_stack);
 TheronV1ColdCpu far_cpu={.pc=0x3ae4,.sp=0xf7,.p=0};
 unsigned far_cycles=0;
 assert(theron_v1_native_stage_far_step(&bus,&far_cpu,&far_cycles));
 assert(far_cpu.pc==0x4370 && far_cpu.sp==0xf9 && far_cycles==7);
 far_cpu=(TheronV1ColdCpu){.pc=0x3ae4,.sp=0xf7,.p=0};
 ram[0x1fa]^=1;
 assert(!theron_v1_native_stage_far_step(&bus,&far_cpu,&far_cycles));
 ram[0x1fa]^=1;
 cd[0x30000u+(0x436du&8191u)]^=1;
 assert(!theron_v1_native_stage_far_step(&bus,&far_cpu,&far_cycles));
 cd[0x30000u+(0x436du&8191u)]^=1;
 memset(ram,0,8192);
 const uint8_t world_descriptor_stack[]={0xbc,0x42,0x9c,0x42,0x60,0x4d};
 memcpy(ram+0x100u+0xfau,world_descriptor_stack,sizeof world_descriptor_stack);
 ram[0x1c]=0; ram[0x1d]=0x20;
 ram[1]=1; ram[2]=2; ram[3]=3; ram[4]=4;
 TheronV1ColdCpu world_cpu={.pc=0x4345,.sp=0xf9,.p=0};
 unsigned world_cycles=0;
 cd[0x30000u+(0x4345u&8191u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&world_cpu,&world_cycles)==THERON_LOADED_ENTRY_INVALID);
 cd[0x30000u+(0x4345u&8191u)]^=1;
 ram[0x1fa]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&world_cpu,&world_cycles)==THERON_LOADED_ENTRY_INVALID);
 ram[0x1fa]^=1;
 for(unsigned k=0;k<32u && world_cpu.pc!=0x3ab7u;k++)
    assert(theron_v1_native_loaded_entry_step(&bus,&world_cpu,&world_cycles)==THERON_LOADED_ENTRY_STEP);
 memcpy(ram+0x1aa0u,raw+mapped_trampoline,69u);
 assert(world_cpu.pc==0x3ab7u && ram[0x0e]==1 && ram[0x10]==2 && ram[0x11]==3 && ram[0x12]==4);
 assert(theron_v1_native_stage_far_step(&bus,&world_cpu,&world_cycles));
 assert(world_cpu.pc==0x3ab8u);
 bus.mpr[2]=0x82; bus.mpr[3]=0x68;

 memset(ram,0,8192);
 const uint8_t stack[]={0xc8,0x3a,0x6b,0x6a,0x69,0x81,0x80,0x86,0x6e,
    0x1d,0x6e,0x01,0xd9,0x6d,0x2a,0x43,0x6d,0x74,0xbc,0x42,
    0x9c,0x42,0x60,0x4d};
 sp=0xe7;
 memcpy(ram+0x100u+sp+1u,stack,sizeof stack);
 bus.mpr[3]=0x68;
 assert(theron_v1_native_stage_far_cursor_frame(&bus,sp,9,0x6e86));
 ram[0x100u+sp+6u]^=1;
 assert(!theron_v1_native_stage_far_cursor_frame(&bus,sp,9,0x6e86));
 ram[0x100u+sp+6u]^=1;
 cd[0x32000u+(0x6dd8u&8191u)]^=1;
 assert(!theron_v1_native_stage_far_cursor_frame(&bus,sp,9,0x6e86));
 cd[0x32000u+(0x6dd8u&8191u)]^=1;
 /* Install the authentic far trampoline from the identified track. */
 size_t trampoline=base==0x264000u ? 0x2bd4a0u : 0x2bcb70u;
 assert(trampoline+69u<(size_t)len);
 memcpy(ram+0x1aa0u,raw+trampoline,69u);
 memset(ram+0x100u,0,256);
 const uint8_t restore[]={0x80,0x86,0x6e,0x1d,0x6e,0x01,0xd9,0x6d,
    0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d};
 memcpy(ram+0x100u+sp+1u,restore,sizeof restore);
 TheronV1ColdCpu c={.pc=0x3adf,.sp=sp,.a=0x81,.p=0x80},before=c;
 unsigned cycles=0;
 c.a=0x82;
 assert(!theron_v1_native_stage_far_step(&bus,&c,&cycles));
 c=before;
 assert(theron_v1_native_stage_far_step(&bus,&c,&cycles));
 assert(c.pc==0x3ae1 && bus.mpr[3]==0x81 && cycles==5);
 bus.mpr[3]=0x68;
 const uint8_t restore_no_index[]={0x80,0x8e,0x6e,0x21,0x6e,0xd9,0x6d,
    0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d};
 memcpy(ram+0x100u+sp+1u,restore_no_index,sizeof restore_no_index);
 c=before;
 assert(theron_v1_native_stage_far_step(&bus,&c,&cycles));
 assert(c.pc==0x3ae1 && bus.mpr[3]==0x81);

 bus.mpr[2]=0x80; bus.mpr[3]=0x81;
 memset(ram,0,8192);
 const uint8_t stream_frame[]={0xbc,0x42,0x9c,0x42,0x60,0x99};
 memcpy(ram+0x100u+0xfau,stream_frame,sizeof stream_frame);
 ram[0x1c]=0x00; ram[0x1d]=0x23; ram[0x301]=0x5a; ram[0x302]=0xa5;
 c=(TheronV1ColdCpu){.pc=0x4361,.sp=0xf9,.p=0};
 before=c;
 cd[0x30000u+(0x4361u&8191u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 cd[0x30000u+(0x4361u&8191u)]^=1;
 ram[0x100u+0xfau]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 ram[0x100u+0xfau]^=1;
 const uint16_t pcs[]={0x4361,0x4362,0x4364,0x4366,0x4367,0x4369,0x436b,0x436d};
 for(unsigned i=0;i<sizeof pcs/sizeof pcs[0];i++) {
    assert(c.pc==pcs[i]);
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 }
 assert(c.pc==0x3ab7 && c.sp==0xf7 && ram[0x15]==0x5a && ram[0x14]==0xa5);
 memcpy(ram+0x1aa0u,raw+trampoline,69u);
 before=c;
 cd[0x30000u+(0x436du&8191u)]^=1;
 assert(!theron_v1_native_stage_far_step(&bus,&c,&cycles));
 cd[0x30000u+(0x436du&8191u)]^=1;
 c=before;
 assert(theron_v1_native_stage_far_step(&bus,&c,&cycles));
 assert(c.pc==0x3ab8);
 const uint8_t far_stack[]={0xd4,0x3a,0x6b,0x6a,0x69,0x81,0x80,0x6f,0x43,
    0xbc,0x42,0x9c,0x42,0x60,0x99};
 memcpy(ram+0x100u+0xf1u,far_stack,sizeof far_stack);
 bus.mpr[2]=0x82; bus.mpr[3]=0x68;
 memcpy(ram+0x1ae5u,raw+trampoline+69u,42u);
 c=(TheronV1ColdCpu){.pc=0x3ad2,.sp=0xf0,.p=0,.x=40};

 assert(theron_v1_native_stage_far_step(&bus,&c,&cycles));


 for(unsigned i=0;i<8192;i++) {
   size_t u=base+16384u+i,p=u/2048u*2352u+16u+u%2048u;
   assert(p<(size_t)len); cd[0x34000u+i]=raw[p];
 }
 memset(ram,0,8192);
 memcpy(ram+0x1aa0u,raw+mapped_trampoline,69u+56u);
 const uint8_t world_far_frame[]={0xd4,0x3a,0x6b,0x6a,0x69,0x81,0x80,
    0x5d,0x43,0xbc,0x42,0x9c,0x42,0x60,0x4d};
 memcpy(ram+0x1f1u,world_far_frame,sizeof world_far_frame);
 bus.mpr[2]=0x82; bus.mpr[3]=0x68;
 c=(TheronV1ColdCpu){.pc=0x3ad2,.sp=0xf0,.x=8,.p=0};
 assert(theron_v1_native_stage_far_step(&bus,&c,&cycles));
 assert(c.pc==0x40c4u);
 before=c;
 cd[0x34000u+(0x40c4u&8191u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 cd[0x34000u+(0x40c4u&8191u)]^=1;
 ram[0x52]=0x80; ram[0x0e]=1;
 unsigned world_steps=0;
 while(c.pc!=0x4148u && world_steps++<100u)
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x4148u && cd[0x347d5u]==0x10 && cd[0x347d6u]==0x10);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x41a2u);
 cd[0x34000u+(0x41a2u&8191u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 cd[0x34000u+(0x41a2u&8191u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x41a6u && ram[0x59]==1);
 ram[0x59]=0; cd[0x347c3u]=1;
 world_steps=0;
 while(c.pc!=0x4175u && world_steps++<100u)
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x4175u);
 world_steps=0;
 while(c.pc!=0x4215u && world_steps++<100u)
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x4215u);
 before=c;
 ram[0x100u+(uint8_t)(c.sp+3u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 ram[0x100u+(uint8_t)(c.sp+3u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x4217u);
 world_steps=0;
 while(c.pc!=0x44a2u && world_steps++<20u)
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x44a2u);
 before=c;
 ram[0x100u+(uint8_t)(c.sp+5u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 ram[0x100u+(uint8_t)(c.sp+5u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);



 memset(ram,0,8192);
 const uint8_t sprite_frame[]={0xd4,0x3a,0x6b,0x6a,0x69,0x81,0x80,
     0x6f,0x43,0xbc,0x42,0x9c,0x42,0x60,0x99};
 memcpy(ram+0x100u+0xf1u,sprite_frame,sizeof sprite_frame);
 bus.mpr[2]=0x82; bus.mpr[3]=0x68;
 c=(TheronV1ColdCpu){.pc=0x40bc,.sp=0xf0,.p=0}; before=c;
 cd[0x34000u+(0x40bcu&8191u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 cd[0x34000u+(0x40bcu&8191u)]^=1;
 ram[0x0e]=1;ram[0x0f]=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x40be && ram[0x0e]==0);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x40c0 && ram[0x0f]==0);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x41ab && c.sp==0xee);
 before=c;
 cd[0x34000u+(0x41abu&8191u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 cd[0x34000u+(0x41abu&8191u)]^=1;
 unsigned steps=0;
 while(c.pc!=0x4175 && steps++<100u)
     assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x4175 && ram[0x50]==1 && c.x==8 && c.y==64);
 before=c;
 cd[0x34000u+(0x4175u&8191u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 cd[0x34000u+(0x4175u&8191u)]^=1;
 ram[0x100u+(uint8_t)(c.sp+1u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 ram[0x100u+(uint8_t)(c.sp+1u)]^=1;
 TheronV1ColdCpu saved_scroll=c;
 c.pc=0x4186; ram[0x50]=0xff;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x418a);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.y==0xe9);
 c=saved_scroll; ram[0x50]=1;
 steps=0;
 while(c.pc!=0x4215 && steps++<100u)
     assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x4215 && cd[0x34000u+(0x4199u&8191u)]==0x69);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x4217);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x4219);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x44a2);
 before=c;
 cd[0x34000u+(0x44a2u&8191u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 cd[0x34000u+(0x44a2u&8191u)]^=1;
 ram[0x100u+(uint8_t)(c.sp+1u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 ram[0x100u+(uint8_t)(c.sp+1u)]^=1;
 steps=0;
 while(c.pc!=0x421c && steps++<2000u)
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x421c && cd[0x34000u+(0x47d4u&8191u)]==1);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x42db);
 before=c;
 cd[0x34000u+(0x42dbu&8191u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 cd[0x34000u+(0x42dbu&8191u)]^=1;
 ram[0x100u+(uint8_t)(c.sp+1u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 ram[0x100u+(uint8_t)(c.sp+1u)]^=1;
 steps=0;
 while(c.pc>=0x42dbu && c.pc<=0x4357u && steps++<2000u)
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x43d6u);
 before=c;
 cd[0x34000u+(0x43d6u&8191u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 cd[0x34000u+(0x43d6u&8191u)]^=1;
 ram[0x100u+(uint8_t)(c.sp+1u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 ram[0x100u+(uint8_t)(c.sp+1u)]^=1;
 steps=0;
 while(c.pc>=0x43d6u && c.pc<=0x4416u && steps++<2000u)
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x430bu);
 ram[0x4e]=0; ram[0x4f]=0x20; /* readable mapped descriptor for indirect load */
 steps=0;
 while(c.pc!=0x43a1u && steps++<2000u) {
    TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&cycles);
    if(r!=THERON_LOADED_ENTRY_STEP) fprintf(stderr,"position failure pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
    assert(r==THERON_LOADED_ENTRY_STEP);
 }
 assert(c.pc==0x43a1u);
 before=c;
 cd[0x34000u+(0x43a1u&8191u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 cd[0x34000u+(0x43a1u&8191u)]^=1;
 ram[0x100u+(uint8_t)(c.sp+1u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 ram[0x100u+(uint8_t)(c.sp+1u)]^=1;
 steps=0;
 while(c.pc>=0x43a1u && c.pc<=0x43d5u && steps++<2000u)
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x431du);
 steps=0;
 while(c.pc!=0x4386u && steps++<2000u)
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x4386u);
 before=c;
 cd[0x34000u+(0x4386u&8191u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 cd[0x34000u+(0x4386u&8191u)]^=1;
 ram[0x100u+(uint8_t)(c.sp+1u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 ram[0x100u+(uint8_t)(c.sp+1u)]^=1;
 ram[0]=0; ram[1]=0x20;
 steps=0;
 while(c.pc>=0x4386u && c.pc<=0x43a0u && steps++<2000u) {
    TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&cycles);
    if(r!=THERON_LOADED_ENTRY_STEP) fprintf(stderr,"copy failure pc=%04x sp=%02x x=%02x y=%02x result=%d\n",c.pc,c.sp,c.x,c.y,r);
    assert(r==THERON_LOADED_ENTRY_STEP);
 }
 assert(c.pc==0x432au);
 steps=0;
 while(c.pc!=0x4358u && steps++<2000u)
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x4358u);
 ram[0x57]=15; /* exercise the cursor wrap and nested tile-address call */
 before=c;
 cd[0x34000u+(0x4358u&8191u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 cd[0x34000u+(0x4358u&8191u)]^=1;
 ram[0x100u+(uint8_t)(c.sp+1u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 ram[0x100u+(uint8_t)(c.sp+1u)]^=1;
 steps=0;
 while(c.pc!=0x43d6u && steps++<2000u)
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x43d6u);
 steps=0;
 while(c.pc>=0x43d6u && c.pc<=0x4416u && steps++<2000u)
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x4381u);
 steps=0;
 while(c.pc>=0x4358u && c.pc<=0x4385u && steps++<2000u)
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x4332u || c.pc==0x4355u);




 const uint8_t cursor_stack[]={0x3f,0x42,0xa0,0x41,0xea,0x41,0x08,0x40,0xc2,0x40,0xd4,0x3a,
    0x6b,0x6a,0x69,0x81,0x80,0x6f,0x43,0xbc,0x42,0x9c,0x42,0x60,0x99};
 memset(ram+0x100u,0,256);
 memcpy(ram+0x100u+0xe7u,cursor_stack,sizeof cursor_stack);
 ram[0x0e]=7; ram[0x0f]=1;
 c=(TheronV1ColdCpu){.pc=0x458e,.sp=0xe6,.p=0};
 before=c;
 cd[0x34000u+(0x458eu&8191u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 cd[0x34000u+(0x458eu&8191u)]^=1;
 ram[0x100u+(uint8_t)(c.sp+1u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 ram[0x100u+(uint8_t)(c.sp+1u)]^=1;
 steps=0;
 while(c.pc>=0x458eu && c.pc<=0x45a5u && steps++<2000u)
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x4240u && ram[2]==0xc1u && ram[3]==1u);
 const uint8_t render_stack[]={0xed,0x41,0x08,0x40,0xc2,0x40,0xd4,0x3a,
    0x6b,0x6a,0x69,0x81,0x80,0x6f,0x43,0xbc,0x42,0x9c,0x42,0x60,0x99};
 memset(ram+0x100u,0,256);
 memcpy(ram+0x100u+0xebu,render_stack,sizeof render_stack);
 ram[0x50]=0;ram[0x51]=0;
 c=(TheronV1ColdCpu){.pc=0x49fa,.sp=0xea,.p=0};
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x4a01);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x4a08);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x41ee);
 ram[0x50]=1;
 c=(TheronV1ColdCpu){.pc=0x49fa,.sp=0xea,.p=0};
 for(unsigned i=0;i<5;i++)
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x4a84);
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);




 /* Sprite palette words go through the VCE device callbacks. */
 bus.mpr[2]=0x82; bus.mpr[3]=0x68;
 VdcWrites palette_writes={0};
 bus.storage.write_other=record_vdc_write; bus.storage.other_context=&palette_writes;
 const uint8_t palette_frame[]={0xba,0x40,0xd4,0x3a,0x6b,0x6a,0x69,0x81,0x80,
    0x42,0x44,0xbc,0x42,0x9c,0x42,0x60,0x4d};
 memset(ram+0x100u,0,256);
 memcpy(ram+0x1efu,palette_frame,sizeof palette_frame);
 ram[0]=0; ram[1]=0x54; ram[2]=7; ram[3]=8; ram[0x5a]=1;
 c=(TheronV1ColdCpu){.pc=0x48fc,.sp=0xee,.x=2,.p=0};
 before=c;
 cd[0x34000u+(0x48fcu&8191u)]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 assert(!memcmp(&c,&before,sizeof c));
 cd[0x34000u+(0x48fcu&8191u)]^=1;
 ram[0x1efu]^=1;
 assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
 ram[0x1efu]^=1;
 unsigned palette_steps=0;
 while(c.pc!=0x3ad5u && palette_steps++<100u)
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
 assert(c.pc==0x3ad5u && ram[0x5a]==0 && palette_writes.count==6);
 assert(palette_writes.address[0]==0x1fe402u && palette_writes.value[0]==7);
 assert(palette_writes.address[1]==0x1fe403u && palette_writes.value[1]==8);
 for(unsigned k=0;k<4;k++) {
    assert(palette_writes.address[k+2u]==0x1fe404u+(k&1u));
    assert(palette_writes.value[k+2u]==cd[0x34000u+0x1400u+k]);
 }
 /* The stream's three VDC control entries share a source-owned tail. */
 bus.mpr[2]=0x80; bus.mpr[3]=0x81;
 VdcWrites writes={0};
 bus.storage.write_other=record_vdc_write; bus.storage.other_context=&writes;
 const uint8_t vdc_frame[]={0x2a,0x43,0x6b,0x9c,0xbc,0x42,0x9c,0x42,0x60,0x4d};
 const unsigned entries[]={0,8,18};
 const uint8_t expected[]={0x7f,0xbf,0xff};
 for(unsigned k=0;k<3;k++) {
    memset(ram+0x100u,0,256);
    memcpy(ram+0x1f6u,vdc_frame,sizeof vdc_frame);
    ram[0xf3]=0xff; ram[0x5a]=4; writes=(VdcWrites){0};
    uint16_t base_pc=base==0x264000u ? 0x7495u : 0x7497u;
    c=(TheronV1ColdCpu){.pc=(uint16_t)(base_pc+entries[k]),.sp=0xf5,.p=0};
    before=c;
    cd[0x32000u+(base_pc&8191u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c));
    cd[0x32000u+(base_pc&8191u)]^=1;
    ram[0x1f6]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    ram[0x1f6]^=1;
    for(unsigned n=0;n<32u && c.pc!=0x432bu;n++)
       assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x432bu && ram[0xf3]==expected[k] && ram[0x5a]==0);
    assert(writes.count==2 && writes.address[0]==0x1fe000u && writes.value[0]==5 &&
       writes.address[1]==0x1fe002u && writes.value[1]==expected[k]);
 }
 free(raw); free(ram); free(cd);
}
int main(void)
{
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW"),*jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 if(!us || !jp) return 77;
 run(us,THERON_TRACK02_MD5_US_BIN,0x264000);
 run(jp,THERON_TRACK02_MD5_JP_BIN,0x263800);
 puts("PASS: authentic US/JP regional root and rejection tests");
}
