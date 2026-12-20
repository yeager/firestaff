#include "theron_v1_dungeon_handoff.h"
#include "../src/theron/theron_v1_native_boot_bridge.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define C(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
/* Match each post-call wrapper instruction against the original stream. */
static bool return_opcode(TheronV1SceneColdMappedBus *bus,
    const TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 static const uint8_t wrapper[][3]={
  {27,0x68,4},{28,0x85,4},{30,0x68,4},{31,0x8d,5},{34,0xa2,2},
  {36,0x73,0},{43,0x68,4},{44,0x53,5},{46,0x68,4},{47,0x53,5},
  {49,0x8a,2},{50,0x4c,4}};
 static const uint8_t mapper[][3]={
  {0,0x18,2},{1,0x65,4},{3,0x85,4},{5,0x90,0},{7,0xe6,6},
  {9,0xa5,4},{11,0x85,4},{13,0x68,4},{14,0x85,4},
  {16,0x68,4},{17,0x85,4},{19,0x6c,7}};
 uint16_t w=jp?0x5e3a:0x5e60,h=jp?0x59a3:0x59a5,q=jp?0xc7dd:0xc7eb;
 uint8_t opcode,expected=0; bool found=false;
 for(unsigned i=0;i<sizeof wrapper/sizeof wrapper[0];i++)
  if(cpu->pc==w+wrapper[i][0]) {
   expected=wrapper[i][1]; *cycles=wrapper[i][2]; found=true;
  }
 for(unsigned i=0;i<sizeof mapper/sizeof mapper[0];i++)
  if(cpu->pc==h+mapper[i][0]) {
   expected=mapper[i][1]; *cycles=mapper[i][2]; found=true;
   if(mapper[i][0]==5) *cycles=(cpu->p&1u)?2u:4u;
  }
 if(cpu->pc==q) { expected=0x60; *cycles=7; found=true; }
 return found && theron_v1_scene_cold_bus_read(bus,cpu->pc,&opcode) &&
        opcode==expected;
}
static void w(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)(v>>8);
}
static void setup(uint8_t *ram,bool jp)
{
 uint8_t sp=0xe3;
 unsigned n=1;
 w(ram,sp,n,jp?0x4621:0x4627); ram[0x100u|(uint8_t)(sp+n+2u)]=0x6a;
 w(ram,sp,n+3u,jp?0x5da1:0x5da3); n+=5;
 w(ram,sp,n,jp?0xd665:0xd678); n+=2;
 w(ram,sp,n,jp?0x4621:0x4627); ram[0x100u|(uint8_t)(sp+n+2u)]=0x6d;
 w(ram,sp,n+3u,0xcf5b); w(ram,sp,n+5u,jp?0x4577:0x457d);
 w(ram,sp,n+7u,jp?0x4621:0x4627); ram[0x100u|(uint8_t)(sp+n+9u)]=0x6a;
 w(ram,sp,n+10u,jp?0xcc0d:0xcc20); w(ram,sp,n+12u,jp?0x4577:0x457d);
 w(ram,sp,n+14u,jp?0x4621:0x4627); ram[0x100u|(uint8_t)(sp+n+16u)]=0x69;
 w(ram,sp,n+17u,jp?0x4204:0x4207); w(ram,sp,n+19u,0x403f);
}
static bool irq_sample(void *ctx,uint8_t p,TheronV1CpuIrqSample *s)
{ (void)ctx; *s=(TheronV1CpuIrqSample){p,0,0}; return true; }
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
static bool io_read(void *context,uint32_t physical,uint8_t *value)
{
 (void)context;
 if (physical!=0x1ff402u && physical!=0x1ff403u) return false;
 *value=0;
 return true;
}
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *raw=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0};
 TheronV1NativeBootBridge b={0}; TheronV1SceneColdHost *h=&b.stage.runtime.host;
 TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge audio={.line=&line};
 C(f && !fseek(f,0,SEEK_END)); long len=ftell(f);
 C(len>0 && !fseek(f,0,SEEK_SET)); raw=malloc((size_t)len);
 ram=calloc(1,8192); cd=calloc(1,262144);
 C(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len);
 fclose(f); f=NULL;
 C(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
 size_t base=jp?0x81800u:0x82000u;
 for (unsigned i=0;i<32u*8192u;i++) {
  size_t o=base+i, physical=o/2048u*2352u+16u+o%2048u;
  C(physical<(size_t)len); cd[i]=raw[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6c,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,io_read,NULL,NULL};
 C(theron_v1_scene_cold_bus_bind(&h->bus,&storage,mpr,false));
 setup(ram,jp); ram[0x36]=ram[0x37]=0xff;
 h->cpu=(TheronV1ColdCpu){.pc=0xd3fd,.sp=0xe3,.x=0x12};
 b.stage.stage2.host=h; b.stage.stage2.audio=&audio;
 b.phase=BOOT_LOADED; b.startup_object_far=true; b.startup_far_source.jp=jp;
 b.speed=THERON_CPU_CLOCK_HIGH;
 const uint16_t pcs[]={0xd3fd,0xd3ff,0xd401,0xd403,0xd405,0xd407,0xd409,0xd40a,0xd40b};
 for (unsigned i=0;i<sizeof(pcs)/sizeof(pcs[0]);i++) {
  C(h->cpu.pc==pcs[i]);
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  C(b.remaining>0); b.remaining=0; /* instruction clock is tested separately */
 }
 C(h->cpu.pc==(jp?0x4622:0x4628) && h->cpu.sp==0xe5);
 /* Reject corrupt source and caller frame at entry, and noninstruction PCs. */
 b.remaining=0; h->cpu.pc=0xd3fd; h->cpu.sp=0xe3;
 cd[0x8000u+(0xd3fdu&8191u)]^=1u;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 cd[0x8000u+(0xd3fdu&8191u)]^=1u; b.boundary=false;
 ram[0x1e4]^=1u;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 ram[0x1e4]^=1u; b.boundary=false;
 h->cpu.pc=0xd400;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 /* The selected $5D9D/$5D9F first far call is nested in $D663/$D676.
  * It must bypass the legacy object-inner interceptor. */
 C(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&b.startup_far_source));
 memset(ram,0,8192);
 ram[0]=0x68; /* The far wrapper's mapper base. */
 h->bus.mpr[6]=0x6a;
 w(ram,0xee,1,jp?0xd665:0xd678);
 w(ram,0xee,3,jp?0xd81d:0xd830);
 w(ram,0xee,5,jp?0x4577:0x457d);
 w(ram,0xee,7,jp?0xcc94:0xcca7);
 w(ram,0xee,9,jp?0x4577:0x457d);
 w(ram,0xee,11,jp?0x4621:0x4627);
 ram[0x1fb]=0x69;
 w(ram,0xee,14,jp?0x4204:0x4207);
 w(ram,0xee,16,0x403f);
 b.startup_ready=true; b.startup_phase=START_IDLE;
 b.startup_play_far=true; b.startup_object_far=false;
 b.startup_nested_far=false; b.startup_target_far=false;
 b.remaining=0; b.boundary=false;
 h->cpu=(TheronV1ColdCpu){.pc=jp?0x5d9d:0x5d9f,.sp=0xee};
 TheronV1BootBridgeResult routed=THERON_BOOT_BRIDGE_ERROR;
 C(step_startup_scene(&b,&routed));
 if (routed!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"selected route result=%d nested=%d inner=%d phase=%u pc=%04x sp=%02x ticks=%llu\n",
  routed,b.startup_nested_far,b.startup_object_inner_far,b.startup_phase,
  h->cpu.pc,h->cpu.sp,(unsigned long long)b.remaining);
 C(routed==THERON_BOOT_BRIDGE_STEP && b.startup_nested_far &&
   !b.startup_object_inner_far && b.startup_phase==START_FAR &&
   h->cpu.pc==(jp?0x45dd:0x45e3) && h->cpu.sp==0xec && b.remaining==21);
 /* Selected scene JSR belongs to the far gateway, not the scene
  * instruction owner. Exercise the public bridge before the JSR pushes
  * its return and through the real inline descriptor and mapper. */
 memset(&b,0,sizeof b); h=&b.stage.runtime.host;
 memset(ram,0,8192);
 uint8_t reference_mpr[]={0xff,0xf8,0x68,0x75,0x69,0x6a,0x6a,0};
 C(theron_v1_scene_cold_bus_bind(&h->bus,&storage,reference_mpr,false));
 C(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&b.startup_far_source));
 ram[0]=0x68;
 w(ram,0xf2,1,jp?0x4577:0x457d);
 w(ram,0xf2,3,jp?0xcc94:0xcca7);
 w(ram,0xf2,5,jp?0x4577:0x457d);
 w(ram,0xf2,7,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 w(ram,0xf2,10,jp?0x4204:0x4207); w(ram,0xf2,12,0x403f);
 b.stage.stage2.host=h; b.stage.stage2.audio=&audio;
 b.phase=BOOT_LOADED; b.startup_ready=true; b.startup_phase=START_IDLE;
 b.startup_play_far=true; b.speed=THERON_CPU_CLOCK_HIGH;
 h->cpu=(TheronV1ColdCpu){.pc=jp?0xd839:0xd84c,.sp=0xf2};
 /* Wrong outer frame must be rejected before the gateway mutates it. */
 ram[0x1f3]^=1u;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 C(h->cpu.pc==(jp?0xd839:0xd84c) && h->cpu.sp==0xf2);
 ram[0x1f3]^=1u; b.boundary=false; b.remaining=0;
 TheronV1BootBridgeResult ref_result=theron_v1_native_boot_bridge_step(&b,32);
 if(ref_result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"ref jp=%d result=%d pc=%04x sp=%02x phase=%u far=%d active=%d remaining=%llu\n",jp,ref_result,h->cpu.pc,h->cpu.sp,b.startup_phase,b.startup_reference_far,b.startup_far.active,(unsigned long long)b.remaining);
 C(ref_result==THERON_BOOT_BRIDGE_STEP);
 C(h->cpu.pc==(jp?0x45dd:0x45e3) && h->cpu.sp==0xf0 &&
   b.startup_reference_far && b.startup_phase==START_FAR && b.remaining==21u);
 unsigned gateway_steps=0;
 while(h->cpu.pc!=0xcf91u && gateway_steps++<100u) {
  b.remaining=0;
  TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
  if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"gateway jp=%d step=%u result=%d pc=%04x sp=%02x phase=%u mpr6=%02x\n",jp,gateway_steps,r,h->cpu.pc,h->cpu.sp,b.startup_phase,h->bus.mpr[6]);
  C(r==THERON_BOOT_BRIDGE_STEP);
 }
 C(h->cpu.pc==0xcf91u && h->cpu.sp==0xedu && h->bus.mpr[6]==0x6eu);
 C(ram[0x1ee]==(jp?0x21:0x27) && ram[0x1ef]==0x46 && ram[0x1f0]==0x6a);
 C(ram[0x1f1]==(jp?0x3d:0x50) && ram[0x1f2]==(jp?0xd8:0xd8));
 /* Model only the callee's RTS handoff. The real far restore must
  * restore the saved bank and consume the original caller frame. */
 h->cpu.pc=jp?0x4622u:0x4628u; h->cpu.sp=0xefu; b.remaining=0;
 /* The adjusted return alone must not authorize a crossed outer frame. */
 ram[0x1f3]^=1u;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 C(h->cpu.pc==(jp?0x4622u:0x4628u) && h->cpu.sp==0xefu && h->bus.mpr[6]==0x6eu);
 ram[0x1f3]^=1u; b.boundary=false; b.remaining=0;
 unsigned restore_steps=0;
 while(h->cpu.pc!=(jp?0xd83eu:0xd851u) && restore_steps++<100u) {
  b.remaining=0;
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 }
 C(h->cpu.pc==(jp?0xd83eu:0xd851u) && h->cpu.sp==0xf2u &&
   h->bus.mpr[6]==0x6au && !b.startup_reference_far);
 /* Selected mapper: replay the live type-six frame through the public
  * bridge, including the final RTS that must release its active latch. */
 memset(&b,0,sizeof b); h=&b.stage.runtime.host;
 memset(ram,0,8192);
 uint8_t selected_d2ed_mpr[]={0xff,0xf8,0x68,0x75,0x69,0x6a,0x6c,0};
 C(theron_v1_scene_cold_bus_bind(&h->bus,&storage,selected_d2ed_mpr,false));
 C(theron_v1_native_scene_tile_helper_read(raw,(size_t)len,md5,&b.game.scene_tile_helper));
 ram[0]=0x68; /* MPR2 shadow used by ADC $00 */
 const uint16_t words[]={jp?0x54cc:0x54ce,0xd42a,jp?0x4621:0x4627,
  jp?0x5da1:0x5da3,jp?0xd665:0xd678,jp?0xd81d:0xd830,
  jp?0x4577:0x457d,jp?0xcc94:0xcca7,jp?0x4577:0x457d,
  jp?0x4621:0x4627,jp?0x4204:0x4207,0x403f};
 const unsigned offsets[]={1,3,6,9,11,13,15,17,19,21,24,26};
 for (unsigned i=0;i<sizeof words/sizeof words[0];i++) w(ram,0xe4,offsets[i],words[i]);
 ram[0x1e9]=0; ram[0x1ec]=0x6a; ram[0x1fb]=0x69;
 b.stage.stage2.host=h; b.stage.stage2.audio=&audio;
 b.phase=BOOT_LOADED; b.startup_far_source.jp=jp;
 b.startup_play_far=true; b.startup_nested_far=true;
 b.speed=THERON_CPU_CLOCK_HIGH;
 h->cpu=(TheronV1ColdCpu){.pc=jp?0x44f1:0x44f7,.sp=0xe4,.a=0x0b,.x=0,.y=2,.p=0};
 /* A crossed caller must not be accepted by the selected mapper. */
 ram[0x1e7]^=1u;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 ram[0x1e7]^=1u; b.boundary=false; b.startup_selected_map4_active=false;
 const unsigned offsets_pc[]={0,1,2,3,5,7,8,9};
 const unsigned clocks[]={3,3,2,4,5,4,4,7};
 const uint8_t stack_ptrs[]={0xe4,0xe3,0xe2,0xe2,0xe2,0xe2,0xe3,0xe4};
 uint16_t entry=jp?0x44f1:0x44f7;
 for (unsigned i=0;i<sizeof offsets_pc/sizeof offsets_pc[0];i++) {
  C(h->cpu.pc==entry+offsets_pc[i] && h->cpu.sp==stack_ptrs[i]);
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  C(b.remaining==clocks[i]*3u);
  C(b.startup_selected_map4_active==(i+1u<sizeof offsets_pc/sizeof offsets_pc[0]));
  b.remaining=0;
 }
 C(!b.startup_selected_map4_active && !b.startup_selected_reader_active);
 C(h->cpu.pc==(jp?0x54cd:0x54cf) && h->cpu.sp==0xe6);
 C(h->cpu.a==0x0b && h->cpu.x==0 && h->cpu.y==2 && h->cpu.p==0 && h->bus.mpr[4]==0x73);
 /* Selected $D695/$D6A8 returns through bank $6C to $D2ED.
  * The inline command is a shared helper, not a second far call. */
 memset(&b,0,sizeof b); h=&b.stage.runtime.host;
 memset(ram,0,8192);
 uint8_t selected_second_mpr[]={0xff,0xf8,0x68,0x75,0x69,0x6a,0x6c,0};
 C(theron_v1_scene_cold_bus_bind(&h->bus,&storage,selected_second_mpr,false));
 ram[0]=0x68;
 w(ram,0xe8,1,jp?0x4621:0x4627); ram[0x1eb]=0x6a;
 w(ram,0xe8,4,jp?0xd699:0xd6ac); ram[0x1ee]=0x12;
 w(ram,0xe8,7,jp?0xd81d:0xd830);
 w(ram,0xe8,9,jp?0x4577:0x457d);
 w(ram,0xe8,11,jp?0xcc94:0xcca7);
 w(ram,0xe8,13,jp?0x4577:0x457d);
 w(ram,0xe8,15,jp?0x4621:0x4627); ram[0x1f9]=0x69;
 w(ram,0xe8,18,jp?0x4204:0x4207); w(ram,0xe8,20,0x403f);
 b.stage.stage2.host=h; b.stage.stage2.audio=&audio;
 b.phase=BOOT_LOADED; b.startup_far_source.jp=jp; b.speed=THERON_CPU_CLOCK_HIGH;
 b.startup_play_far=true; b.startup_object_inner_far=true;
 h->cpu=(TheronV1ColdCpu){.pc=0xd2ed,.sp=0xe8,.a=0x0b,.x=3,.y=2};
 ram[0x1ef]^=1u;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 ram[0x1ef]^=1u; b.boundary=false; b.remaining=0;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 C(h->cpu.pc==(jp?0x453a:0x4540) && h->cpu.sp==0xe6 && b.remaining==21);
 unsigned steps=0;
 while(h->cpu.pc!=0xd2f1 && steps++<60) {
  b.remaining=0;
  if(theron_v1_native_boot_bridge_step(&b,32)!=THERON_BOOT_BRIDGE_STEP) {
   fprintf(stderr,"selected helper jp=%d pc=%04x sp=%02x step=%u\n",
       jp,h->cpu.pc,h->cpu.sp,steps); C(false);
  }
  C(b.remaining>0);
 }
 C(h->cpu.pc==0xd2f1 && h->cpu.sp==0xe6 && b.startup_object_inner_far);
 b.remaining=0;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 C(h->cpu.pc==0xd2f8 && h->cpu.sp==0xe6 && b.remaining==29u*3u);
 b.remaining=0;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 C(h->cpu.pc==0xd2f9 && h->cpu.sp==0xe5);
 /* The selected slot's inline gateway returns to $CAA2 with the
  * saved outer frame. Resume through the public bridge, not the
  * instruction helper alone. */
 memset(&b,0,sizeof b); h=&b.stage.runtime.host;
 memset(ram,0,8192);
 uint8_t slot_mpr[]={0xff,0xf8,0x68,0x75,0x69,0x6a,0x6e,0};
 C(theron_v1_scene_cold_bus_bind(&h->bus,&storage,slot_mpr,false));
 b.stage.stage2.host=h; b.stage.stage2.audio=&audio;
 b.phase=BOOT_LOADED; b.startup_ready=true; b.startup_phase=START_IDLE;
 b.startup_play_far=true; b.startup_deep_far=true;
 b.startup_far_source.jp=jp; b.speed=THERON_CPU_CLOCK_HIGH;
 w(ram,0xe8,1,jp?0x4577:0x457d);
 w(ram,0xea,1,jp?0x4621:0x4627); ram[0x1ed]=0x6a;
 w(ram,0xea,4,jp?0x5d8f:0x5d91); w(ram,0xea,6,jp?0xcdbc:0xcdcf);
 ram[0x1f2]=0x42; w(ram,0xea,9,jp?0x4577:0x457d);
 w(ram,0xea,11,jp?0xcca9:0xccbc); w(ram,0xea,13,jp?0x4577:0x457d);
 w(ram,0xea,15,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 w(ram,0xea,18,jp?0x4204:0x4207); w(ram,0xea,20,0x403f);
 for(unsigned mode=0;mode<3;mode++) {
  ram[0x36]=mode==1?0xfe:0x12; ram[0x37]=mode==1?0xff:0x05;
  h->cpu=(TheronV1ColdCpu){.pc=0xcaa2,.sp=0xe8,.x=mode==2?0x80:0x24,.y=0x20};
  b.remaining=0;
  unsigned count=0; uint16_t endpoint=mode==1?0xcc80:mode==2?0xcbeb:0xcac7;
  while(h->cpu.pc!=endpoint && count++<32u) {
   TheronV1BootBridgeResult q=theron_v1_native_boot_bridge_step(&b,32);
   if(q!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"slot route jp=%d mode=%u result=%d pc=%04x sp=%02x p=%02x mpr6=%02x deep=%d boundary=%d\n",jp,mode,q,h->cpu.pc,h->cpu.sp,h->cpu.p,h->bus.mpr[6],b.startup_deep_far,b.boundary);
   C(q==THERON_BOOT_BRIDGE_STEP);
   C(b.remaining>0); b.remaining=0;
  }
  C(count<32u && h->cpu.sp==0xe6);
 }
 /* A crossed saved caller or changed source cannot resume the prefix. */
 h->cpu=(TheronV1ColdCpu){.pc=0xcaa2,.sp=0xe8};
 ram[0x1eb]^=1;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 C(h->cpu.pc==0xcaa2 && h->cpu.sp==0xe8);
 ram[0x1eb]^=1; b.boundary=false; b.remaining=0;
 cd[6u*8192u+(0xca9au&8191u)]^=1;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 cd[6u*8192u+(0xca9au&8191u)]^=1;
 /* Selected slot builder uses the existing source tile owner. The
  * direct and pointer-nested calls have different authentic frames. */
 memset(&b,0,sizeof b); h=&b.stage.runtime.host;
 memset(ram,0,8192);
 C(theron_v1_scene_cold_bus_bind(&h->bus,&storage,slot_mpr,false));
 C(theron_v1_native_scene_tile_helper_read(raw,(size_t)len,md5,&b.game.scene_tile_helper));
 b.game.scene_scan_enabled=true; b.game.scene_reference_enabled=true;
 b.stage.stage2.host=h; b.stage.stage2.audio=&audio;
 b.phase=BOOT_LOADED; b.startup_ready=true; b.startup_phase=START_IDLE;
 b.startup_play_far=true; b.startup_deep_far=true;
 b.startup_far_source.jp=jp; b.speed=THERON_CPU_CLOCK_HIGH;
 ram[0]=0x68; ram[0x36]=0x12; ram[0x37]=0x05;
 w(ram,0xea,1,jp?0x4621:0x4627); ram[0x1ed]=0x6a;
 w(ram,0xea,4,jp?0x5d8f:0x5d91); w(ram,0xea,6,jp?0xcdbc:0xcdcf);
 ram[0x1f2]=0x42; w(ram,0xea,9,jp?0x4577:0x457d);
 w(ram,0xea,11,jp?0xcca9:0xccbc); w(ram,0xea,13,jp?0x4577:0x457d);
 w(ram,0xea,15,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 w(ram,0xea,18,jp?0x4204:0x4207); w(ram,0xea,20,0x403f);
 w(ram,0xe4,1,0xcac9); w(ram,0xe4,3,0x0512);
 w(ram,0xe4,5,jp?0x4577:0x457d);
 h->cpu=(TheronV1ColdCpu){.pc=jp?0x5142:0x5147,.sp=0xe4,.a=0x24,.x=0x24,.y=0x20};
 ram[0x1e5]^=1;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 ram[0x1e5]^=1; b.boundary=false; b.remaining=0;
 unsigned builder_steps=0;
 while(h->cpu.pc!=0xcacau && builder_steps++<1000u) {
  TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
  if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"builder jp=%d step=%u pc=%04x sp=%02x result=%d active=%d\n",
    jp,builder_steps,h->cpu.pc,h->cpu.sp,r,b.startup_slot_builder_active);
  C(r==THERON_BOOT_BRIDGE_STEP && b.remaining>0);
  b.remaining=0;
 }
 C(builder_steps<1000u && h->cpu.sp==0xe6u && !b.startup_slot_builder_active);
 /* The returned builder leaves the saved pointer and gateway frame.
  * Follow the real STA/TII/LDX/LDY/JSR and verify each clock charge. */
 {
  const uint16_t pcs[]={0xcaca,0xcacc,0xcad3,0xcad5,0xcad7};
  const unsigned clocks[]={4,29,4,4,7};
  uint8_t a=h->cpu.a,x=h->cpu.x,y=h->cpu.y,p=h->cpu.p;
  uint8_t lo=ram[0x3a],hi=ram[0x3b],ba=ram[0xba],bb=ram[0xbb];
  for(unsigned i=0;i<5u;i++) {
   C(h->cpu.pc==pcs[i] && h->cpu.sp==0xe6u);
   C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
   C(b.remaining==3u*clocks[i]); b.remaining=0;
   if(i==0u) C(ram[0xb9]==a && h->cpu.p==p);
   if(i==1u) C(ram[0xb7]==lo && ram[0xb8]==hi &&
       h->cpu.a==a && h->cpu.x==x && h->cpu.y==y && h->cpu.p==p);
  }
  C(h->cpu.pc==(jp?0x4fc2u:0x4fc7u) && h->cpu.sp==0xe4u &&
    h->cpu.x==ba && h->cpu.y==bb && ram[0x1e5]==0xd9u && ram[0x1e6]==0xcau);
 }
 /* Reject a corrupt instruction and a crossed gateway frame. */
 h->cpu=(TheronV1ColdCpu){.pc=0xcaca,.sp=0xe6};
 cd[6u*8192u+(0xcaccu&8191u)]^=1u;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 cd[6u*8192u+(0xcaccu&8191u)]^=1u; b.boundary=false; b.remaining=0;
 ram[0x1e9]^=1u;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 ram[0x1e9]^=1u; b.boundary=false; b.remaining=0;
 /* The pointer's BSR reaches the same builder with one additional frame. */
 w(ram,0xe2,1,jp?0x5186:0x518b); w(ram,0xe2,3,0xcbfb);
 w(ram,0xe2,5,0x0512); w(ram,0xe2,7,jp?0x4577:0x457d);
 h->cpu=(TheronV1ColdCpu){.pc=jp?0x5142:0x5147,.sp=0xe2,.a=0x24,.x=0x24,.y=0x20};
 ram[0x1e5]^=1;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 ram[0x1e5]^=1; b.boundary=false; b.remaining=0;
 builder_steps=0;
 while(h->cpu.pc!=(jp?0x5187u:0x518cu) && builder_steps++<1000u) {
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP && b.remaining>0);
  b.remaining=0;
 }
 C(builder_steps<1000u && h->cpu.sp==0xe4u && !b.startup_slot_builder_active);
 /* The alternate return saves A, invokes the pointer with a deeper
  * frame, maps MPR3, and invokes the builder again. */
 h->bus.mpr[3]=0x75; ram[0]=0x68;
 ram[0x1e7]=0x05; ram[0x1e8]=0x12;
 ram[0x3a]=0x40; ram[0x3b]=0x20;
 ram[0xb3]=0x12; ram[0xb4]=0x05; ram[0xb5]=0x12; ram[0xb6]=0x05;
 Theron_V1_VdcDevice vdc={0}; TheronV1VdcDisplayClock display={0};
 TheronV1VcePalettePorts vce={0}; TheronV1AdpcmSchedule adpcm={0}; uint8_t control=0;
 h->cpu=(TheronV1ColdCpu){.pc=0xcc3c,.sp=0xe6,.a=0x05,.x=0x24,.y=0x20};
 bool pointer_nested=false,mapper_seen=false,builder_seen=false;
 unsigned alt_steps=0;
 while(h->cpu.pc!=0xcc80u && alt_steps++<2000u) {
  if(h->cpu.pc==0xcc72u && !b.game.bound) {
   theron_v1_vdc_device_init(&vdc); theron_v1_vce_palette_init(&vce);
   C(theron_v1_vdc_display_frame_begin(&display,&vdc));
   C(theron_v1_adpcm_schedule_init(&adpcm,44100));
   C(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
   C(theron_v1_host_audio_clock_bind(&audio,&line,&adpcm));
   h->bound=true; b.stage.stage2.host=h; b.stage.stage2.audio=&audio; b.stage.stage2.bound=true;
   C(theron_v1_native_game_timed_bind(&b.game,&b.stage.stage2,irq_sample,NULL,0));
   C(theron_v1_native_scene_reference_read(raw,(size_t)len,md5,&b.game.scene_reference));
   C(theron_v1_native_scene_tile_lookup_read(raw,(size_t)len,md5,&b.game.scene_lookup));
   b.game.scene_scan_enabled=true; b.game.scene_reference_enabled=true; b.game.scene_chain_enabled=true;
  }
  if(h->cpu.pc==(jp?0x5179u:0x517eu) && h->cpu.sp==0xe3u) pointer_nested=true;
  if(h->cpu.pc==(jp?0x510cu:0x5111u)) mapper_seen=true;
  if(h->cpu.pc==(jp?0x5142u:0x5147u)) builder_seen=true;
  uint64_t before_master=line.master.elapsed_master;
  uint16_t before_pc=h->cpu.pc;
  bool timed=b.startup_scene_active;
  TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
  if(r!=THERON_BOOT_BRIDGE_STEP || (!b.remaining && line.master.elapsed_master==before_master))
   fprintf(stderr,"alternate jp=%d step=%u pc=%04x->%04x sp=%02x result=%d rem=%llu elapsed=%llu->%llu timed=%d->%d\n",
    jp,alt_steps,before_pc,h->cpu.pc,h->cpu.sp,r,(unsigned long long)b.remaining,
    (unsigned long long)before_master,(unsigned long long)line.master.elapsed_master,timed,b.startup_scene_active);
  C(r==THERON_BOOT_BRIDGE_STEP && (b.remaining>0 || (timed && line.master.elapsed_master>before_master))); b.remaining=0;
 }
 C(alt_steps<2000u && pointer_nested && mapper_seen && builder_seen && h->cpu.sp==0xe6u);
 C(h->bus.mpr[3]>=0x68u && h->bus.mpr[3]<=0x87u && !b.startup_slot_builder_active);
 for(unsigned i=0;i<5;i++) {
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP && b.remaining>0);
  b.remaining=0;
 }
 C(h->cpu.pc==(jp?0x4578u:0x457eu) && h->cpu.sp==0xeau);
 /* The selected inline helper hands its real frame to scene-main.
  * Exercise the public startup dispatch before the indirect JMP. */
 memset(&b,0,sizeof b); h=&b.stage.runtime.host;
 C(theron_v1_scene_cold_bus_bind(&h->bus,&storage,(uint8_t[]){0xff,0xf8,0x68,0x74,0x75,0x70,0x6b,0},false));
 memset(ram,0,8192);
 const uint8_t c7frame[]={jp?0x21:0x27,0x46,0x6b,jp?0xe9:0xf7,0xc7,
   jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
   jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
   jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
 memcpy(ram+0x1e7,c7frame,sizeof c7frame);
 ram[1]=jp?0x35:0x3b; ram[2]=0x49;
 ram[3]=jp?0x56:0xd9; ram[4]=0xba;
 ram[0x1e5]=0x34; ram[0x1e6]=0x12;
 cd[0x36]=jp?0x4a:0x50;
 C(theron_v1_startup_c7_prefix_read(raw,(size_t)len,md5,&b.startup_c7_source));
 C(theron_v1_native_scene_main_read(raw,(size_t)len,md5,&b.game.scene_main_source));
 b.game.bound=true; b.game.scene_main_enabled=true;
 b.stage.stage2.host=h; b.phase=BOOT_LOADED; b.startup_ready=true;
 b.startup_far_source.jp=jp; b.startup_c7_prefix_active=true;
 b.startup_phase=START_C7_PREFIX; b.speed=THERON_CPU_CLOCK_HIGH;
 h->cpu=(TheronV1ColdCpu){.pc=jp?0x59a0:0x59a2,.sp=0xe4};
 routed=THERON_BOOT_BRIDGE_ERROR;
 C(step_startup_scene(&b,&routed));
 C(routed==THERON_BOOT_BRIDGE_STEP && b.startup_scene_active &&
   !b.startup_c7_prefix_active && b.startup_phase==START_IDLE &&
   b.startup_scene_sp==0xe6 && b.startup_scene_game.scene_main_active &&
   h->cpu.pc==(jp?0xba56:0xbad9) && h->cpu.sp==0xe4 && b.remaining==21);
 /* The selected C7 inline helper shares its address with the bitmap
  * helper. The public bridge must retain the selected caller's frame. */
 memset(&b,0,sizeof b); h=&b.stage.runtime.host;
 memset(ram,0,8192);
 C(theron_v1_scene_cold_bus_bind(&h->bus,&storage,
   (uint8_t[]){0xff,0xf8,0x68,0x74,0x75,0x70,0x6b,0},false));
 C(theron_v1_startup_c7_prefix_read(raw,(size_t)len,md5,&b.startup_c7_source));
 memcpy(ram+0x1e7,c7frame,sizeof c7frame);
 w(ram,0xe2,1,jp?0xba55:0xbad8);
 w(ram,0xe2,3,jp?0x4935:0x493b);
 b.stage.stage2.host=h; b.stage.stage2.audio=&audio;
 b.phase=BOOT_LOADED; b.startup_ready=true; b.startup_play_far=true;
 b.startup_c7_prefix_active=true; b.startup_far_source.jp=jp;
 b.speed=THERON_CPU_CLOCK_HIGH;
 h->cpu=(TheronV1ColdCpu){.pc=jp?0x5981:0x5983,.sp=0xe2};
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 C(h->cpu.pc==(jp?0x5982:0x5984) && h->cpu.sp==0xe3 &&
   h->cpu.x==(jp?0x55:0xd8) && b.remaining==12);
 /* The selected sprite shares the clip continuation with the older
  * startup path, while retaining its own selected far frame. */
 memset(&b,0,sizeof b); h=&b.stage.runtime.host;
 memset(ram,0,8192);
 C(theron_v1_scene_cold_bus_bind(&h->bus,&storage,
   (uint8_t[]){0xff,0xf8,0x68,0x69,0x75,0x70,0x69,0},false));
 C(theron_v1_native_scene_far_call_read(raw,(size_t)len,md5,&b.game.scene_far));
 memcpy(ram+0x1e7,c7frame,sizeof c7frame);
 b.stage.stage2.host=h; b.stage.stage2.audio=&audio;
 b.phase=BOOT_LOADED; b.startup_ready=true; b.startup_play_far=true;
 b.startup_c7_far=true; b.startup_c7_sprite_active=true;
 b.startup_sprite_clip_phase=3; b.startup_far_source.jp=jp;
 b.speed=THERON_CPU_CLOCK_HIGH;
 h->cpu=(TheronV1ColdCpu){.pc=0xc1e5,.sp=0xe4,.p=2};
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 C(h->cpu.pc==0xc1f7 && h->cpu.sp==0xe4 && b.remaining==12);
 /* Ground bitmap return re-enters the first band caller. The second
  * band and its $5DE1 setup retain the complete selected trampoline. */
 memset(&b,0,sizeof b); h=&b.stage.runtime.host;
 memset(ram,0,8192);
 C(theron_v1_scene_cold_bus_bind(&h->bus,&storage,
   (uint8_t[]){0xff,0xf8,0x68,0x6b,0x75,0x70,0x6b,0},false));
 C(theron_v1_startup_c7_prefix_read(raw,(size_t)len,md5,&b.startup_c7_source));
 w(ram,0xe7,1,jp?0x4577:0x457d); w(ram,0xe7,3,jp?0xc810:0xc81e);
 w(ram,0xe7,5,jp?0x4577:0x457d); w(ram,0xe7,7,jp?0x4621:0x4627);
 ram[0x1f0]=0x6a; w(ram,0xe7,10,jp?0xce0b:0xce1e);
 w(ram,0xe7,12,jp?0x4577:0x457d); w(ram,0xe7,14,jp?0xcca9:0xccbc);
 w(ram,0xe7,16,jp?0x4577:0x457d); w(ram,0xe7,18,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; w(ram,0xe7,21,jp?0x4204:0x4207); w(ram,0xe7,23,0x403f);
 cd[0x36]=jp?0x4a:0x50; ram[0]=0x68; ram[0xbb]=2;
 b.stage.stage2.host=h; b.stage.stage2.audio=&audio;
 b.phase=BOOT_LOADED; b.startup_ready=true; b.startup_play_far=true;
 b.startup_c7_prefix_active=true; b.startup_far_source.jp=jp;
 b.speed=THERON_CPU_CLOCK_HIGH;
 h->cpu=(TheronV1ColdCpu){.pc=jp?0xc746:0xc754,.sp=0xe7};
 ram[0x1e8]^=1u;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 ram[0x1e8]^=1u; b.boundary=false; b.remaining=0;
 unsigned band_steps=0;
 while(h->cpu.pc!=(jp?0xb920:0xb9a3) && band_steps++<100u) {
  uint16_t pc=h->cpu.pc; uint8_t sp=h->cpu.sp;
  TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
  if(r!=THERON_BOOT_BRIDGE_STEP || !b.remaining)
   fprintf(stderr,"ground jp=%d step=%u pc=%04x sp=%02x r=%d rem=%llu phase=%u\n",
    jp,band_steps,pc,sp,r,(unsigned long long)b.remaining,b.startup_phase);
  C(r==THERON_BOOT_BRIDGE_STEP && b.remaining>0);
  b.remaining=0;
 }
 C(band_steps<100u && h->cpu.sp==0xe3u && !b.startup_c7_prefix_active);
 C(ram[0x1e4]==(jp?0x97:0x9d) && ram[0x1e5]==0x49 && ram[0x1e6]==(jp?0x4f:0x5d) && ram[0x1e7]==0xc7);
 /* The bitmap owner independently verifies the return to $C750/$C75E. */
 h->cpu.pc=jp?0xc750u:0xc75eu; h->cpu.sp=0xe7u;
 b.startup_c7_prefix_active=true; b.startup_phase=START_IDLE;
 const uint16_t ground_pc_jp[]={0xc750,0xc752,0xc755,0xc758,0xc75a,0xc75c,
    0x5de1,0x5de3,0x5de5,0xc75f,0xc761};
 const uint16_t ground_pc_us[]={0xc75e,0xc760,0xc763,0xc766,0xc768,0xc76a,
    0x5de3,0x5de5,0x5de7,0xc76d,0xc76f};
 const unsigned ground_clocks[]={4,5,5,2,2,7,4,4,7,4,7};
 for(unsigned i=0;i<sizeof(ground_clocks)/sizeof(ground_clocks[0]);i++) {
  C(h->cpu.pc==(jp?ground_pc_jp[i]:ground_pc_us[i]));
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  C(b.remaining==3u*ground_clocks[i]); b.remaining=0;
 }
 C(h->cpu.pc==(jp?0x5d97:0x5d99) && h->cpu.sp==0xe5 &&
   ram[0x1e6]==(jp?0x63:0x71) && ram[0x1e7]==0xc7 && ram[7]==8 && ram[9]==8);
 /* The ground band's next far call uses the selected $6B frame.
  * Test admission, mapper, and restoration using the original wrapper. */
 C(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&b.startup_far_source));
 for(unsigned i=0x1e6u;i<=0x1ffu;i++) {
  ram[i]^=1u;
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
  C(h->cpu.pc==(jp?0x5d97u:0x5d99u) && h->cpu.sp==0xe5u);
  ram[i]^=1u; b.boundary=false; b.remaining=0; b.startup_phase=START_FAR;
 }
 h->bus.mpr[6]=0x6a;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 h->bus.mpr[6]=0x6b; b.boundary=false; b.remaining=0; b.startup_phase=START_FAR;
 unsigned far_steps=0;
 while(h->cpu.pc!=0xddb3u && far_steps++<100u) {
  TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
  if(r!=THERON_BOOT_BRIDGE_STEP || !b.remaining)
   fprintf(stderr,"ground far jp=%d step=%u pc=%04x sp=%02x result=%d phase=%u mpr6=%02x\n",
    jp,far_steps,h->cpu.pc,h->cpu.sp,r,b.startup_phase,h->bus.mpr[6]);
  C(r==THERON_BOOT_BRIDGE_STEP && b.remaining>0); b.remaining=0;
 }
 C(far_steps<100u && h->cpu.sp==0xe0u && h->bus.mpr[6]==0x6eu &&
   b.startup_ground_far && ram[0x1e1]==(jp?0x21:0x27) && ram[0x1e2]==0x46 &&
   ram[0x1e3]==0x6b && ram[0x1e4]==(jp?0x9b:0x9d) && ram[0x1e5]==0x5d);
 /* Execute the real DDB3 child, including its table-directed loops.
  * The frame is produced by the real far wrapper above. */
 h->cpu.a=0;
 unsigned tab=6u*8192u+(0xddf1u&8191u);
 unsigned p1=cd[tab]|((unsigned)cd[tab+1u]<<8);
 unsigned p2=cd[tab+8u]|((unsigned)cd[tab+9u]<<8);
 C(p1>=0x2000u && p1<0x3fffu && p2>=0x2000u && p2<0x3ffdu && p1+1u<p2);
 ram[p1&8191u]=cd[6u*8192u+(0xddb3u&8191u)];
 ram[p2&8191u]=ram[(p2&8191u)+1u]=cd[6u*8192u+(0xddb3u&8191u)];
 for(unsigned i=0x1e1u;i<=0x1ffu;i++) {
  ram[i]^=1u;
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
  C(h->cpu.pc==0xddb3u && h->cpu.sp==0xe0u);
  ram[i]^=1u; b.boundary=false; b.remaining=0; b.startup_phase=START_IDLE;
 }
 far_steps=0;
 while(h->cpu.pc!=(jp?0x4622u:0x4628u) && far_steps++<100u) {
  TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
  if(r!=THERON_BOOT_BRIDGE_STEP || !b.remaining)
   fprintf(stderr,"ground ddb3 jp=%d step=%u pc=%04x sp=%02x result=%d phase=%u mpr6=%02x\n",
    jp,far_steps,h->cpu.pc,h->cpu.sp,r,b.startup_phase,h->bus.mpr[6]);
  C(r==THERON_BOOT_BRIDGE_STEP && b.remaining>0); b.remaining=0;
 }
 C(far_steps<100u && h->cpu.sp==0xe2u && b.startup_ground_far);
 C(ram[0xa0]==1 && ram[0xa1]==6 && ram[0xa2]==2 && ram[0xa3]==12);
 far_steps=0;
 while(h->cpu.pc!=(jp?0x5d9cu:0x5d9eu) && far_steps++<30u) {
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  b.remaining=0;
 }
 C(far_steps<30u && h->cpu.sp==0xe5u && h->bus.mpr[6]==0x6bu &&
   b.startup_ground_far);
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 C(h->cpu.pc==(jp?0xc764u:0xc772u) && h->cpu.sp==0xe7u && b.startup_ground_far);
 b.remaining=0;
 /* The following TII writes the inline descriptor in mapped CD RAM.
  * Clock it through the public bridge before the renderer JSR. */
 C(audio.line==&line && audio.audio==&adpcm);
 unsigned tailcode=3u*8192u+((jp?0xc764u:0xc772u)&8191u);
 cd[tailcode]^=1u;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 cd[tailcode]^=1u; b.boundary=false; b.remaining=0;
 ram[0x1e8]^=1u;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 ram[0x1e8]^=1u; b.boundary=false; b.remaining=0;
 uint64_t tail_master=line.master.elapsed_master;
 far_steps=0;
 do {
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  b.remaining=0;
 } while(b.tia.active && far_steps++<100u);
 C(far_steps<100u && h->cpu.pc==(jp?0xc76bu:0xc779u) && h->cpu.sp==0xe7u);
 /* TII costs 17 + 6 cycles per byte and CD RAM incurs no VDC wait. */
 C(line.master.elapsed_master-tail_master==29u*3u);
 C(cd[tailcode+12u]==ram[0x8a] && cd[tailcode+13u]==ram[0x8b]);
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 C(h->cpu.pc==(jp?0x5e3au:0x5e60u) && h->cpu.sp==0xe5u && !b.startup_ground_far);
 C(ram[0x1e6]==(jp?0x6d:0x7b) && ram[0x1e7]==0xc7);
 C(b.startup_ground_renderer_active);
 uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
 uint8_t old_mpr5=h->bus.mpr[5];
 h->bus.mpr[5]=0x70;
 uint8_t old1=ram[1],old2=ram[2];
 unsigned render_steps=0;
 while(b.startup_ground_renderer_active && render_steps++<100u) {
  b.remaining=0;
  uint16_t pc=h->cpu.pc;
  if(pc==(jp?0x5e3au:0x5e60u) || pc==(jp?0x5981u:0x5983u) ||
     pc==(jp?0x44fbu:0x4501u)) {
   unsigned code=pc&8191u;
   cd[code]^=1u;
   C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
   cd[code]^=1u; b.boundary=false; b.remaining=0;
   ram[0x1e8]^=1u;
   C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
   ram[0x1e8]^=1u; b.boundary=false; b.remaining=0;
  }
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  C(b.remaining>0); b.remaining=0;
 }
 C(render_steps<100u && h->cpu.pc==(jp?0xa47du:0xa30au) && h->cpu.sp==0xdfu);
 C(h->bus.mpr[5]==0x71 && ram[1]==(jp?0x6d:0x7b) && ram[2]==0xc7);
 unsigned inline_pos=3u*8192u+((jp?0xc76eu:0xc77cu)&8191u);
 C(h->cpu.x==cd[inline_pos] && h->cpu.y==cd[inline_pos+1u]);
 C(ram[0x1e6]==old1 && ram[0x1e7]==old2);
 C(ram[0x1e0]==(jp?0x51:0x77) && ram[0x1e1]==(jp?0x5e:0x5e));
 /* Public bridge owns the first glyph's timed TII and short prefix. */
 TheronV1ColdCpu glyph_cpu=h->cpu;
 for(unsigned i=0;i<24;i++) { ram[0x8e + i]=(uint8_t)(i^0x5a); ram[(jp?0xf2cu:0xf09u)+i]=0; }
 C(b.startup_ground_glyph_active);
 ram[0x1e5]^=1u;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 ram[0x1e5]^=1u; b.boundary=false; b.remaining=0;
 cd[9u*8192u+((jp?0xa47du:0xa30au)&8191u)]^=1u;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 cd[9u*8192u+((jp?0xa47du:0xa30au)&8191u)]^=1u; b.boundary=false; b.remaining=0;
 uint64_t glyph_master=line.master.elapsed_master;
 unsigned glyph_steps=0;
 while(h->cpu.pc==(jp?0xa47du:0xa30au) && glyph_steps++<100u) {
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  C(!b.remaining);
 }
 C(glyph_steps<100u && line.master.elapsed_master-glyph_master==(17u+6u*24u)*3u);
 C(h->cpu.pc==(jp?0xa484u:0xa311u) && h->cpu.sp==glyph_cpu.sp &&
   h->cpu.a==glyph_cpu.a && h->cpu.x==glyph_cpu.x && h->cpu.y==glyph_cpu.y &&
   h->cpu.p==glyph_cpu.p);
 for(unsigned i=0;i<24;i++) C(ram[(jp?0xf2cu:0xf09u)+i]==(uint8_t)(i^0x5a));
 for(unsigned i=0;i<4;i++) {
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  C(b.remaining==12u); b.remaining=0;
 }
 C(h->cpu.pc==(jp?0xa421u:0xa2a4u) && h->cpu.sp==0xdfu && b.startup_ground_glyph_active && b.startup_ground_glyph_loop);
 C(ram[0x9d]==glyph_cpu.x && ram[0x9e]==glyph_cpu.y);

 /* Exercise the shared glyph loop after the actual timed prefix. The
  * constructed coordinates cover zero and multiple row additions. */
 TheronV1ColdCpu saved_cpu=h->cpu;
 uint8_t glyph_saved_ram[8192]; memcpy(glyph_saved_ram,ram,sizeof glyph_saved_ram);
 for(unsigned rows=0;rows<=6;rows+=3) {
  memcpy(ram,glyph_saved_ram,sizeof glyph_saved_ram); h->cpu=saved_cpu;
  h->cpu.a=0x21; ram[0x9d]=0x19; ram[0x9e]=(uint8_t)(rows*8u+2u);
  b.startup_ground_glyph_active=true; b.startup_ground_glyph_loop=true;
  b.boundary=false; b.remaining=0;
  C(theron_v1_startup_ground_glyph_loop_begin(&h->bus,&h->cpu,jp));
  cd[9u*8192u+((h->cpu.pc)&8191u)]^=1;
  C(!theron_v1_startup_ground_glyph_loop_begin(&h->bus,&h->cpu,jp));
  cd[9u*8192u+((h->cpu.pc)&8191u)]^=1;
  ram[0x1e5]^=1;
  C(!theron_v1_startup_ground_glyph_loop_begin(&h->bus,&h->cpu,jp));
  ram[0x1e5]^=1;
  uint8_t l,hv,delta;
  C(theron_v1_scene_cold_bus_read(&h->bus,(jp?0x4844:0x484a)+8,&l));
  C(theron_v1_scene_cold_bus_read(&h->bus,(jp?0x4845:0x484b)+8,&hv));
  C(theron_v1_scene_cold_bus_read(&h->bus,(jp?0x4842:0x4848)+8,&delta));
  uint16_t expected=(uint16_t)((l|((unsigned)hv<<8))+0x30u+rows*delta*16u);
  unsigned steps=0,total=0;
  while(h->cpu.pc!=(jp?0x5e52u:0x5e78u) && steps++<200u) {
   C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
   C(b.remaining>0 && b.remaining%3u==0);
   total+=(unsigned)(b.remaining/3u); b.remaining=0;
  }
  C(steps<200u && total>0 && h->cpu.sp==0xe1u &&
    b.startup_ground_glyph_active && b.startup_ground_return && !b.startup_ground_glyph_loop);
  C(ram[0x93]==(uint8_t)expected && ram[0x94]==(uint8_t)(expected>>8));
  C(ram[0x9d]==1 && ram[0x9e]==2 && ram[0x9f]==0x35 && ram[0xa0]==6 && ram[0xa3]==0);
  C(h->cpu.a==6 && (!jp || h->cpu.y==3));
  /* The inline offset lands on RTS. The next source instruction calls
   * the separate glyph helper before the reverse transfer. */
  C(gr_return_begin(&h->bus,&h->cpu,jp));
  ram[0x1e5]^=1u;
  C(!gr_return_begin(&h->bus,&h->cpu,jp));
  ram[0x1e5]^=1u;
  /* The saved MPR4 and current mapping can differ after the glyph. */
  {
   TheronV1SceneColdMappedBus view=h->bus;
   TheronV1ColdCpu probe=h->cpu;
   uint8_t saved=ram[0x1e4];
   probe.pc=jp?0x5e66u:0x5e8cu; probe.sp=0xe4u; probe.a=saved;
   view.mpr[4]=(uint8_t)(saved^1u);
   unsigned ticks=0;
   C(gr_return_step(&view,&probe,&ticks,jp) && ticks==5u &&
     view.mpr[4]==saved && probe.pc==(jp?0x5e68u:0x5e8eu));
  }
  cd[(jp?0x5e52u:0x5e78u)-0x4000u]^=1u;
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  C(h->cpu.pc==(jp?0xa48cu:0xa319u) && h->cpu.sp==0xdfu);
  /* Isolate the post-call tail with a controlled RTS frame. The helper
   * has its own source-bound tests and remains a separate handoff here. */
  uint8_t retlo,rethi;
  C(gr_pop(&h->bus,&h->cpu,&retlo) && gr_pop(&h->bus,&h->cpu,&rethi));
  C((uint16_t)(retlo|((unsigned)rethi<<8))==(jp?0x5e54u:0x5e7au));
  h->cpu.pc=(uint16_t)((retlo|((unsigned)rethi<<8))+1u);
  b.remaining=0;
  C(!gr_return_begin(&h->bus,&h->cpu,jp));
  cd[(jp?0x5e52u:0x5e78u)-0x4000u]^=1u;
  for(unsigned i=0;i<24;i++) { ram[(jp?0xf2cu:0xf09u)+i]=(uint8_t)(i^0xa5); ram[0x8e + i]=0; }
  unsigned tail=0;
  while(h->cpu.pc!=(jp?0xc772u:0xc780u) && tail++<40u) {
   uint16_t pc=h->cpu.pc;
   unsigned expected_cycles=0;
   C(return_opcode(&h->bus,&h->cpu,jp,&expected_cycles));
   uint64_t before=line.master.elapsed_master;
   TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(&b,100000u);
   if(result!=THERON_BOOT_BRIDGE_STEP)
    fprintf(stderr,"return tail rejected pc=%04x sp=%02x result=%d\n",pc,h->cpu.sp,result);
   C(result==THERON_BOOT_BRIDGE_STEP);
   if(pc==(jp?0x5e5eu:0x5e84u))
    C(line.master.elapsed_master-before==(17u+6u*24u)*3u);
   else C(b.remaining==expected_cycles*3u);
   b.remaining=0;
  }
  C(tail<40u && h->cpu.pc==(jp?0xc772u:0xc780u) &&
    h->cpu.sp==0xe7u && h->bus.mpr[5]==0x70u);
  C(ram[1]==glyph_saved_ram[0x1e6] && ram[2]==glyph_saved_ram[0x1e7]);
  C(ram[3]==(jp?0x72u:0x80u) && ram[4]==0xc7u);
  for(unsigned i=0;i<24;i++) C(ram[0x8e + i]==(uint8_t)(i^0xa5));
  /* The computed target enters the selected-slot owner. Isolate its
   * eventual RTS to test the enclosing far restore separately. */
  C(b.startup_ground_cont_phase==7u && !b.startup_ground_glyph_active);
  h->cpu.pc=(jp?0xc772u:0xc780u)+60u;
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  b.remaining=0;
  C(h->cpu.pc==(jp?0x4578u:0x457eu) && h->cpu.sp==0xe9u &&
    h->bus.mpr[5]==0x70u &&
    b.startup_ground_glyph_active && b.startup_ground_return);
  /* The inline gateway stored its descriptor length in the stack
   * work area indexed by $D6. Exercise its real restore and RTS. */
  ram[0xd6]=0x80u; ram[0x37f]=5u;
  ram[0x1ea]^=1u;
  C(theron_v1_native_boot_bridge_step(&b,100000u)==THERON_BOOT_BRIDGE_BOUNDARY);
  ram[0x1ea]^=1u; b.boundary=false; b.remaining=0;
  tail=0;
  while(b.startup_ground_return && tail++<40u) {
   TheronV1BootBridgeResult z=theron_v1_native_boot_bridge_step(&b,100000u);
   C(z==THERON_BOOT_BRIDGE_STEP); b.remaining=0;
  }
  C(tail<40u && h->cpu.pc==(jp?0xc811u:0xc81fu) && h->cpu.sp==0xebu &&
    !b.startup_ground_glyph_active && !b.startup_ground_return &&
    b.startup_ground_caller_active);
  if(rows==0) {
   ram[jp?0xe39u:0xe3au]=2;
   ram[0x959u+(jp?0u:1u)]=0x35;
   for(unsigned j=0;j<3;j++) {
    C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
    b.remaining=0;
   }
   C(h->cpu.pc==(jp?0xc81eu:0xc82cu) && h->cpu.sp==0xe9u &&
     h->cpu.x==2 && h->cpu.a==0x35);
  }
  b.startup_ground_caller_active=false;
  h->bus.mpr[5]=0x71u;
 }
 memcpy(ram,glyph_saved_ram,sizeof glyph_saved_ram); h->cpu=saved_cpu;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 b.boundary=false; b.remaining=0;
 memcpy(ram,saved_ram,sizeof saved_ram);
 h->bus.mpr[5]=old_mpr5;
 b.remaining=0; b.startup_ground_renderer_active=false;

 /* The second band enters with the previous sprite X still in the CPU.
  * TAX at $4958/$495E replaces it with the new band index. */
 h->cpu=(TheronV1ColdCpu){.pc=jp?0xc746u:0xc754u,.sp=0xe7u,.x=0x10u};
 ram[0xbb]=0; b.startup_c7_prefix_active=true; b.startup_phase=START_IDLE;
 for(unsigned i=0;i<5u;i++) {
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  b.remaining=0;
 }
 C(h->cpu.pc==(jp?0x4958u:0x495eu) && h->cpu.a==1u && h->cpu.x==0x10u);
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 b.remaining=0;
 C(h->cpu.x==1u && h->cpu.pc==(jp?0x4959u:0x495fu));
 /* The out-of-range stage branch returns through the synthetic frame. */
 h->cpu=(TheronV1ColdCpu){.pc=jp?0xc746:0xc754,.sp=0xe7};
 ram[0xbb]=4; b.startup_c7_prefix_active=true; b.startup_phase=START_IDLE;
 for(unsigned i=0;i<4;i++) {
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  b.remaining=0;
 }
 C(h->cpu.pc==(jp?0x4578:0x457e) && h->cpu.sp==0xe9 && !b.startup_c7_prefix_active);
 /* Ground bitmap uses the same $B920/$B9A3 body with a distinct
  * $4997/$499D inline return and an extra trampoline frame. */
 memset(&b,0,sizeof b); h=&b.stage.runtime.host;
 memset(ram,0,8192);
 C(theron_v1_scene_cold_bus_bind(&h->bus,&storage,
   (uint8_t[]){0xff,0xf8,0x68,0x74,0x75,0x70,0x6b,0},false));
 C(theron_v1_selected_bitmap_read(raw,(size_t)len,md5,&b.startup_bitmap_source));
 cd[0x36]=jp?0x4a:0x50;
 w(ram,0xe3,1,jp?0x4997:0x499d); w(ram,0xe3,3,jp?0xc745:0xc753);
 w(ram,0xe3,5,jp?0x4577:0x457d); w(ram,0xe3,7,jp?0xc810:0xc81e);
 w(ram,0xe3,9,jp?0x4577:0x457d); w(ram,0xe3,11,jp?0x4621:0x4627);
 ram[0x1f0]=0x6a; w(ram,0xe3,14,jp?0xce0b:0xce1e);
 w(ram,0xe3,16,jp?0x4577:0x457d); w(ram,0xe3,18,jp?0xcca9:0xccbc);
 w(ram,0xe3,20,jp?0x4577:0x457d); w(ram,0xe3,22,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; w(ram,0xe3,25,jp?0x4204:0x4207); w(ram,0xe3,27,0x403f);
 b.stage.stage2.host=h; b.stage.stage2.audio=&audio;
 b.phase=BOOT_LOADED; b.startup_ready=true; b.startup_play_far=true;
 b.startup_far_source.jp=jp; b.speed=THERON_CPU_CLOCK_HIGH;
 h->cpu=(TheronV1ColdCpu){.pc=jp?0xb920:0xb9a3,.sp=0xe3};
 ram[0x1e6]^=1u;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 ram[0x1e6]^=1u; b.boundary=false; b.remaining=0;
 unsigned ground_steps=0;
 while(h->cpu.pc!=(jp?0xb92a:0xb9ad) && ground_steps++<35u) {
  uint16_t pc=h->cpu.pc; uint8_t sp=h->cpu.sp;
  TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(&b,32);
  if(rr!=THERON_BOOT_BRIDGE_STEP || !b.remaining)
   fprintf(stderr,"ground jp=%d step=%u pc=%04x sp=%02x result=%d rem=%llu\n",jp,ground_steps,pc,sp,rr,(unsigned long long)b.remaining);
  C(rr==THERON_BOOT_BRIDGE_STEP && b.remaining>0);
  b.remaining=0;
 }
 C(ground_steps<35u && h->cpu.sp==0xe3 && ram[1]==(jp?0x97:0x9d) && ram[2]==0x49);
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP && b.remaining==12);
 /* The selected C7 bitmap shares the older bitmap's instruction PCs.
  * Its qualified JSR must be dispatched before the generic bitmap owner. */
 memset(&b,0,sizeof b); h=&b.stage.runtime.host;
 memset(ram,0,8192);
 C(theron_v1_scene_cold_bus_bind(&h->bus,&storage,
   (uint8_t[]){0xff,0xf8,0x68,0x6b,0x75,0x70,0x6b,0},false));
 cd[0x36]=jp?0x4a:0x50;
 w(ram,0xe9,1,jp?0xc800:0xc80e); w(ram,0xe9,3,jp?0x4577:0x457d);
 w(ram,0xe9,5,jp?0x4621:0x4627); ram[0x1f0]=0x6a;
 w(ram,0xe9,8,jp?0xce0b:0xce1e); w(ram,0xe9,10,jp?0x4577:0x457d);
 w(ram,0xe9,12,jp?0xcca9:0xccbc); w(ram,0xe9,14,jp?0x4577:0x457d);
 w(ram,0xe9,16,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 w(ram,0xe9,19,jp?0x4204:0x4207); w(ram,0xe9,21,0x403f);
 b.stage.stage2.host=h; b.stage.stage2.audio=&audio;
 b.phase=BOOT_LOADED; b.startup_ready=true; b.startup_play_far=true;
 b.startup_far_source.jp=jp; b.speed=THERON_CPU_CLOCK_HIGH;
 h->cpu=(TheronV1ColdCpu){.pc=jp?0xb927:0xb9aa,.sp=0xe9};
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 C(h->cpu.pc==(jp?0x5981:0x5983) && h->cpu.sp==0xe7 && b.remaining==21);
 /* The selected ground helper must report the step as handled after each
  * instruction, keeping the startup owner through its inline transfer. */
 memset(&b,0,sizeof b); h=&b.stage.runtime.host;
 memset(ram,0,8192);
 C(theron_v1_scene_cold_bus_bind(&h->bus,&storage,
   (uint8_t[]){0xff,0xf8,0x68,0x6b,0x75,0x70,0x6b,0},false));
 cd[0x36]=jp?0x4a:0x50;
 w(ram,0xe7,1,jp?0xc712:0xc720); w(ram,0xe7,3,jp?0xc810:0xc81e);
 w(ram,0xe7,5,jp?0x4577:0x457d); w(ram,0xe7,7,jp?0x4621:0x4627);
 ram[0x1f0]=0x6a; w(ram,0xe7,10,jp?0xce0b:0xce1e);
 w(ram,0xe7,12,jp?0x4577:0x457d); w(ram,0xe7,14,jp?0xcca9:0xccbc);
 w(ram,0xe7,16,jp?0x4577:0x457d); w(ram,0xe7,18,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; w(ram,0xe7,21,jp?0x4204:0x4207); w(ram,0xe7,23,0x403f);
 b.stage.stage2.host=h; b.startup_ready=true; b.startup_phase=START_C7_PREFIX;
 b.startup_c7_prefix_active=true; b.startup_far_source.jp=jp;
 b.speed=THERON_CPU_CLOCK_HIGH;
 h->cpu=(TheronV1ColdCpu){.pc=jp?0x453a:0x4540,.sp=0xe7};
 for(unsigned i=0;i<2;i++) {
  routed=THERON_BOOT_BRIDGE_ERROR;
  C(step_startup_scene(&b,&routed) && routed==THERON_BOOT_BRIDGE_STEP);
  C(h->cpu.pc==(jp?0x453cu:0x4542u)+2u*i && b.remaining==12);
  b.remaining=0;
 }
 cd[(jp?0x453eu:0x4544u)&0x1fffu]^=1u;
 routed=THERON_BOOT_BRIDGE_ERROR;
 C(step_startup_scene(&b,&routed) && routed==THERON_BOOT_BRIDGE_BOUNDARY);
 cd[(jp?0x453eu:0x4544u)&0x1fffu]^=1u;
 /* Selected command far calls yield before the JSR. The public bridge
  * executes the gateway, inline helper and reverse trampoline. The first
  * target stops at its timed TII; the second has an actual RTS path. */
 for(unsigned kind=0;kind<2;kind++) for(unsigned branch=0;branch<2;branch++) {
  memset(&b,0,sizeof b); h=&b.stage.runtime.host; memset(ram,0,8192);
  uint8_t cm[]={0xff,0xf8,0x68,0x75,0x69,0x6a,0x6e,0};
  C(theron_v1_scene_cold_bus_bind(&h->bus,&storage,cm,false));
  C(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&b.startup_far_source));
  ram[0]=0x68;
  w(ram,0xe6,1,jp?0xcdbc:0xcdcf);
  w(ram,0xe6,5,jp?0x4621:0x4627); ram[0x1ed]=0x6a;
  w(ram,0xe6,8,jp?0x5d8f:0x5d91); w(ram,0xe6,10,jp?0xcdbc:0xcdcf);
  w(ram,0xe6,13,jp?0x4577:0x457d); w(ram,0xe6,15,jp?0xcca9:0xccbc);
  w(ram,0xe6,17,jp?0x4577:0x457d); w(ram,0xe6,19,jp?0x4621:0x4627);
  ram[0x1fb]=0x69; w(ram,0xe6,22,jp?0x4204:0x4207); w(ram,0xe6,24,0x403f);
  cd[7u*8192u+(0xcac7u&8191u)]=branch?1u:0u;
  C(theron_v1_native_scene_tile_helper_read(raw,(size_t)len,md5,&b.game.scene_tile_helper));
  b.game.scene_scan_enabled=true; b.game.scene_reference_enabled=true;
  ram[0x36]=0x12; ram[0x37]=0x34; ram[0x7cd]=0x56; ram[0x7ce]=0x78;
  b.stage.stage2.host=h; b.stage.stage2.audio=&audio;
  b.phase=BOOT_LOADED; b.startup_ready=true; b.startup_deep_far=true;
  b.startup_scene_active=true; b.startup_scene_sp=0xe6;
  b.startup_scene_game.scene_phase=73;
  b.startup_scene_game.scene_command_reference_active=true;
  b.speed=THERON_CPU_CLOCK_HIGH;
  h->cpu=(TheronV1ColdCpu){.pc=kind?0xc466:0xc458,.sp=0xe6,.a=0x12,.x=0x34,.y=0x56};
  ram[0x1ed]^=1u;
  C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
  ram[0x1ed]^=1u; b.boundary=false; b.remaining=0;
  unsigned steps=0;
  uint16_t endpoint=kind && !branch ? 0xc46bu : (jp?0x5142u:0x5147u);
  while(h->cpu.pc!=endpoint && steps++<200u) {
   TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
   if(r!=THERON_BOOT_BRIDGE_STEP)
    fprintf(stderr,"command jp=%d kind=%u branch=%u step=%u pc=%04x sp=%02x phase=%u result=%d far=%d mpr=%02x stack=%02x %02x %02x %02x %02x\n",
       jp,kind,branch,steps,h->cpu.pc,h->cpu.sp,b.startup_phase,r,b.startup_command_far,
       h->bus.mpr[6],ram[0x1e4],ram[0x1e5],ram[0x1e6],ram[0x1e7],ram[0x1e8]);
   C(r==THERON_BOOT_BRIDGE_STEP);
   b.remaining=0;
  }
  C(steps<200u && h->cpu.pc==endpoint);
  if(kind && !branch) {
   C(h->cpu.sp==0xe6u && h->bus.mpr[6]==0x6eu && !b.startup_command_far);
   C(b.startup_scene_active && b.startup_scene_game.scene_phase==75u);
   /* This fixture entered the far gateway directly. Its timed scene was
    * not initialized, so stop at the verified resume handoff. */
   b.startup_scene_active=false;
   b.startup_scene_game.scene_phase=0;
  } else {
   C(h->bus.mpr[6]==0x6fu && b.startup_command_far && h->cpu.sp==0xddu);
   /* The first command performs both clocked TII copies. The second
    * prepares the same builder through its nonzero branch. */
   if(!kind) {
    C(ram[0x0ba]==0x12 && ram[0x0bb]==0x34);
    C(ram[0x36]==0x56 && ram[0x37]==0x78);
   }
   C(ram[0x1de]==(kind?0x8e:0xd9) && ram[0x1df]==(kind?0xd0:0xda));
   /* An invalid builder return frame must not enter the helper. */
   ram[0x1de]^=1u;
   C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
   ram[0x1de]^=1u; b.boundary=false; b.remaining=0;
   TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(&b,32);
   if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"command builder jp=%d kind=%u branch=%u result=%d pc=%04x sp=%02x active=%d frame=%d\n",
       jp,kind,branch,rr,h->cpu.pc,h->cpu.sp,b.startup_command_builder_active,
       theron_v1_native_game_command_far_target_frame(&h->bus,jp));
   if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"mpr6=%02x far=%d phase=%d boundary=%d tag=%u p=%02x\n",
       h->bus.mpr[6],b.startup_command_far,b.startup_phase,b.boundary,b.game.scene_tile_helper.tag,h->cpu.p);
   C(rr==THERON_BOOT_BRIDGE_STEP);
   C(b.startup_command_builder_active && h->cpu.pc==(jp?0x510cu:0x5111u) &&
       h->cpu.sp==0xdbu && b.remaining==21u);
   /* Continue the actual selected builder through its type and mapper
    * calls. The builder owns their JSR/RTS frames until its own return. */
   b.remaining=0;
   unsigned n=0;
   bool type_seen=false,mapper_seen=false,builder_resume=false;
   uint16_t ret=kind?0xd08fu:0xdadau;
   while(h->cpu.pc!=ret && n++<2000u) {
    if(h->cpu.pc==(jp?0x510cu:0x5111u)) type_seen=true;
    if(h->cpu.pc==(jp?0x44e7u:0x44edu)) mapper_seen=true;
    if(h->cpu.pc>(jp?0x5142u:0x5147u) &&
        h->cpu.pc<(jp?0x5179u:0x517eu) && h->cpu.sp==0xddu) builder_resume=true;
    uint16_t at=h->cpu.pc;
    TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(&b,32);
    if(result!=THERON_BOOT_BRIDGE_STEP)
     fprintf(stderr,"builder jp=%d kind=%u step=%u at=%04x sp=%02x result=%d\n",
       jp,kind,n,at,h->cpu.sp,result);
    C(result==THERON_BOOT_BRIDGE_STEP && b.remaining>0);
    b.remaining=0;
   }
   C(n<2000u && h->cpu.pc==ret && h->cpu.sp==0xdfu &&
       !b.startup_command_builder_active && type_seen && mapper_seen && builder_resume);
   C(b.startup_command_post_active);
   ram[0x3a]=0x40; ram[0x3b]=0x20; ram[0x44]=0x35;
   uint16_t post_target=kind?0xcf8fu:jp?0x44e7u:0x44edu;
   for(unsigned i=0;h->cpu.pc!=post_target && i<20u;i++) {
    C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
    C(b.remaining>0); b.remaining=0;
   }
   C(h->cpu.pc==post_target && h->cpu.sp==0xddu && !b.startup_command_post_active);
   if(!kind) {
    C(b.startup_command_post_mapper_active);
    for(unsigned i=0;h->cpu.pc!=0xdae5u && i<12u;i++) {
     C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
     C(b.remaining>0); b.remaining=0;
    }
    C(h->cpu.pc==0xdae5u && h->cpu.sp==0xdfu &&
        !b.startup_command_post_mapper_active && h->bus.mpr[3]==0x74u);
    C(b.startup_command_scan_active);
    /* The source table selects either the empty scan or a matching row. */
    ram[0xb9]=0; ram[0xb8]=0x35; ram[0x40]=0x11; ram[0x41]=0x35;
    cd[12u*8192u+((jp?0x6939u:0x690du)&8191u)]=branch?3u:0u;
    cd[12u*8192u+((jp?0x6a84u:0x6a58u)&8191u)]=0x40;
    cd[12u*8192u+((jp?0x6a85u:0x6a59u)&8191u)]=0x20;
    unsigned scan_steps=0;
    while(h->cpu.pc!=0xdb0au && scan_steps++<100u) {
     C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
     C(b.remaining>0); b.remaining=0;
    }
    C(scan_steps<100u && h->cpu.a==(branch?1u:0u));
    uint8_t src0=ram[0xba],src1=ram[0xbb];
    for(unsigned i=0;h->cpu.pc!=0xdb11u && i<100u;i++) {
     C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
     C(!b.remaining);
    }
    C(h->cpu.pc==0xdb11u && ram[0x36]==src0 && ram[0x37]==src1);
    C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
    C(h->cpu.pc==(jp?0x4578u:0x457eu) && h->cpu.sp==0xe1u &&
        !b.startup_command_scan_active);
    unsigned restore_steps=0;
    while(b.startup_command_far && restore_steps++<100u) {
     C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
     b.remaining=0;
    }
    C(restore_steps<100u && !b.startup_command_far && h->cpu.pc==0xc45du &&
        h->cpu.sp==0xe6u && h->bus.mpr[6]==0x6eu);
   }
  }
 }
 /* A loaded RTS drains before the selected ground return is routed.
  * Use the original mapped code and the live selected-frame shape. */
 memset(&b,0,sizeof b); h=&b.stage.runtime.host;
 for(unsigned i=0;i<32u*8192u;i++) {
  size_t o=base+i, q=o/2048u*2352u+16u+o%2048u;
  cd[i]=raw[q];
 }
 memset(ram,0,8192);
 C(theron_v1_scene_cold_bus_bind(&h->bus,&storage,
    (uint8_t[]){0xff,0xf8,0x68,0x6b,0x6a,0x70,0x6b,0},false));
 cd[0x36]=jp?0x4a:0x50;
 ram[0x1e6]=6;
 w(ram,0xe3,5,jp?0x4577:0x457d);
 w(ram,0xe3,7,jp?0xc819:0xc827);
 w(ram,0xe3,9,jp?0x4577:0x457d);
 w(ram,0xe3,11,jp?0x4621:0x4627); ram[0x1f0]=0x6a;
 w(ram,0xe3,14,jp?0xce0b:0xce1e);
 w(ram,0xe3,16,jp?0x4577:0x457d);
 w(ram,0xe3,18,jp?0xcca9:0xccbc);
 w(ram,0xe3,20,jp?0x4577:0x457d);
 w(ram,0xe3,22,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 w(ram,0xe3,25,jp?0x4204:0x4207); w(ram,0xe3,27,0x403f);
 ram[1]=jp?0x47:0x55; ram[2]=0xc8;
 ram[3]=jp?0x3d:0x63; ram[4]=0x5e;
 b.stage.stage2.host=h; b.stage.stage2.audio=&audio;
 b.phase=BOOT_LOADED_DRAIN; b.startup_far_source.jp=jp;
 b.speed=THERON_CPU_CLOCK_HIGH; b.previous=0x04;
 h->cpu=(TheronV1ColdCpu){.pc=jp?0x59a3:0x59a5,.sp=0xe3,.a=5,.x=5,.y=1};
 ram[0x1e8]^=1u;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 C(b.phase==BOOT_LOADED_DRAIN && !b.startup_ground_cont_phase);
 ram[0x1e8]^=1u; b.boundary=false;
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 C(b.phase==BOOT_LOADED && b.startup_ground_cont_phase==4u &&
   b.previous==0x04 && h->cpu.pc==(jp?0x59a3:0x59a5) && h->cpu.sp==0xe3);
 /* The bitmap tail also recognizes this helper address. The selected ground
  * return owns it while phase 4 is active. */
 b.startup_play_far=true;
 b.startup_bitmap_source.jp=jp;
 C(theron_v1_selected_bitmap_tail_owns(&b.startup_bitmap_source,&h->bus,&h->cpu));
 C(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP &&
   h->cpu.pc==(jp?0x59a4:0x59a6) && b.remaining==6);
 ok=true;
done: if(f) fclose(f); free(raw); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true) || !run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: original JP/US bridge object sentinel continuation"); return 0;
}
