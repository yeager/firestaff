#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_scene_media_internal.h"
#include "../src/theron/theron_v1_native_boot_bridge.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static bool irq_sample(void *ctx,uint8_t p,TheronV1CpuIrqSample *s)
{ (void)ctx; *s=(TheronV1CpuIrqSample){p,0,0}; return true; }
static bool io_read(void *ctx,uint32_t a,uint8_t *v)
{ (void)ctx; if(a<0x1fe000u || a>0x1fffffu) return false; *v=0; return true; }
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
static void run(const char *path,const char *md5,bool jp)
{
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
 uint8_t *raw=malloc((size_t)len),*ram=calloc(1,8192),*cd=calloc(1,262144);
 assert(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
 assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
 for(unsigned i=0;i<32u;i++)
  assert(scene_media_copy_user(raw,(size_t)len,md5,(jp?0x81800u:0x82000u)+8192u*i,cd+8192u*i,8192));
 TheronV1NativeBootBridge b={0}; TheronV1SceneColdHost *h=&b.stage.runtime.host;
 uint8_t backup[2048]={0},mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6a,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,io_read,NULL,NULL};
 assert(theron_v1_scene_cold_bus_bind(&h->bus,&storage,mpr,false)); h->bound=true;
 Theron_V1_VdcDevice vdc={0}; TheronV1VdcDisplayClock display={0};
 TheronV1VcePalettePorts vce={0}; TheronV1AdpcmSchedule adpcm={0};
 TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge audio={0}; uint8_t control=0;
 theron_v1_vdc_device_init(&vdc); theron_v1_vce_palette_init(&vce);
 assert(theron_v1_vdc_display_frame_begin(&display,&vdc));
 assert(theron_v1_adpcm_schedule_init(&adpcm,44100));
 assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
 assert(theron_v1_host_audio_clock_bind(&audio,&line,&adpcm));
 b.stage.stage2.host=h; b.stage.stage2.audio=&audio; b.stage.stage2.bound=true;
 assert(theron_v1_native_game_timed_bind(&b.game,&b.stage.stage2,irq_sample,NULL,0));
 assert(theron_v1_native_scene_reference_read(raw,(size_t)len,md5,&b.game.scene_reference));
 assert(theron_v1_native_scene_tile_helper_read(raw,(size_t)len,md5,&b.game.scene_tile_helper));
 assert(theron_v1_native_scene_tile_lookup_read(raw,(size_t)len,md5,&b.game.scene_lookup));
 b.game.scene_reference_enabled=true; b.game.scene_chain_enabled=true;
 assert(theron_v1_native_game_timed_enable_scene_scan_prefix(&b.game));
 b.phase=BOOT_LOADED; b.startup_play_far=true; b.startup_far_source.jp=jp;
 b.speed=THERON_CPU_CLOCK_HIGH;
 /* A timed reference RTS can resume the selected bank-$6A tail.
  * The public bridge must release the timed owner before the next opcode. */
 {
  uint16_t tail=jp?0xcbcbu:0xcbdeu;
  const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
   jp?0x04:0x07,0x42,0x3f,0x40};
  ram[0x1f5]=(uint8_t)(tail-1u); ram[0x1f6]=(uint8_t)((tail-1u)>>8);
  memcpy(ram+0x1f7,frame,sizeof frame);
  b.startup_scene_game=b.game;
  b.startup_scene_game.scene_phase=36;
  b.startup_scene_sp=0xf6;
  b.startup_scene_active=true;
  h->bus.mpr[6]=0x6a;
  h->cpu=(TheronV1ColdCpu){.pc=(uint16_t)((jp?0x5034u:0x5039u)+6u),.sp=0xf4};
  assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  assert(!b.startup_scene_active && !b.startup_scene_game.scene_phase &&
         h->cpu.pc==tail && h->cpu.sp==0xf6u);
 }
 /* Projector tail has a distinct type/pointer caller frame. Exercise
  * the public bridge, including child returns and rejected frames. */
 {
  uint16_t tail=jp?0xcbcbu:0xcbdeu, type=jp?0x510cu:0x5111u;
  uint16_t pointer=jp?0x5179u:0x517eu;
  const uint8_t outer[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
   jp?0x04:0x07,0x42,0x3f,0x40};
  memcpy(ram+0x1f7,outer,sizeof outer);
  ram[0]=0x68; ram[0x34]=0; ram[0x35]=0x60; ram[0x2a]=0; ram[0x2b]=0x60; ram[0x2c]=8; ram[0x2d]=45; ram[0x2e]=46; ram[0x36]=0; ram[0x37]=0x07; ram[0xb8]=0;
  ram[0x3a]=0x80; ram[0x3b]=0x20; ram[0x82]=0; ram[0x83]=0;
  h->cpu=(TheronV1ColdCpu){.pc=tail+12u,.sp=0xf6};
  bool saw_type=false,saw_pointer=false,finished=false;
  for(unsigned steps=0;steps<50000u;steps++) {
   if(!b.remaining && h->cpu.sp==0xf4u && (h->cpu.pc==type || h->cpu.pc==pointer)) {
    if(h->cpu.pc==type) saw_type=true; else saw_pointer=true;
    for(unsigned i=h->cpu.pc==type?3u:1u;i<=11u;i++) {
     unsigned a=0x100u|(uint8_t)(h->cpu.sp+i);
     ram[a]^=1;
     TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(&b,32); if(rr!=THERON_BOOT_BRIDGE_BOUNDARY) {fprintf(stderr,"guard pc=%04x i=%u result=%d\n",h->cpu.pc,i,rr); abort();}
     ram[a]^=1; b.boundary=false;
    }
   }
   if(saw_pointer && !b.startup_reference_pointer_active &&
      h->cpu.pc==tail+22u && h->cpu.sp==0xf6u) {
    finished=true; break;
   }
   TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
   if(r==THERON_BOOT_BRIDGE_FRAME) { assert(theron_v1_native_boot_bridge_next_frame(&b)); continue; }
   if(r!=THERON_BOOT_BRIDGE_STEP) {
    fprintf(stderr,"tail child jp=%d r=%d pc=%04x sp=%02x step=%u\n",
     jp,r,h->cpu.pc,h->cpu.sp,steps); abort();
   }
  }
  assert(saw_type && saw_pointer && finished);
  while(b.remaining) assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 }
 /* Full selected-slot JSR has a distinct raw return and outer frame.
  * Execute the public bridge through the real projector and its square. */
 {
  uint16_t full=jp?0xcdc8u:0xcddbu, entry=jp?0x5034u:0x5039u;
  const uint8_t selected[]={jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,
   jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
  memcpy(ram+0x1f3,selected,sizeof selected);
  ram[0]=0x68; ram[0x34]=0; ram[0x35]=0x60; ram[0x2a]=0; ram[0x2b]=0x60;
  ram[0x2c]=8; ram[0x2d]=45; ram[0x2e]=46; ram[0x1ef]=0xff; ram[0x1f0]=0x8f;
  h->cpu=(TheronV1ColdCpu){.pc=full+4u,.sp=0xf2};
  assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  assert(h->cpu.pc==entry && h->cpu.sp==0xf0 && b.remaining==21u);
  /* Drain the JSR before testing admission, preserving its clock. */
  assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  assert(!b.remaining);
  for(unsigned i=0;i<3u;i++) {
   unsigned a=2u*8192u+((full+4u)&8191u)+i; cd[a]^=1;
   assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
   cd[a]^=1; b.boundary=false;
  }
  for(unsigned i=1;i<=15u;i++) {
   unsigned a=0x100u|(uint8_t)(h->cpu.sp+i); ram[a]^=1;
   assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
   ram[a]^=1; b.boundary=false;
  }
  assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  assert(b.startup_scene_active && b.startup_scene_sp==0xf2u);
  unsigned steps=0;
  while(b.startup_scene_active && steps++<50000u) {
   TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
   if(r==THERON_BOOT_BRIDGE_FRAME) { assert(theron_v1_native_boot_bridge_next_frame(&b)); continue; }
   if(r!=THERON_BOOT_BRIDGE_STEP) {
    fprintf(stderr,"full projector jp=%d r=%d pc=%04x sp=%02x phase=%u steps=%u\n",
     jp,r,h->cpu.pc,h->cpu.sp,b.startup_scene_game.scene_phase,steps); abort();
   }
  }
  assert(steps<50000u && !b.startup_scene_active && h->cpu.pc==full+7u && h->cpu.sp==0xf2);
  assert(b.remaining==0 || b.remaining==21u);
  while(b.remaining) assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 }
 /* Full-slot type chooses either the shared builder or pointer.
  * Both run with the selected-slot caller still on the stack. */
 for(unsigned mode=0;mode<2u;mode++) {
  uint16_t full=jp?0xcdc8u:0xcddbu;
  const uint8_t outer[]={jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,
   jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
  memcpy(ram+0x1f3,outer,sizeof outer);
  ram[0x36]=0; ram[0x37]=mode?0x0c:0;
  ram[0x3a]=0x80; ram[0x3b]=0x20; ram[0x82]=0; ram[0x83]=0;
  ram[0]=0x68; ram[0x34]=0; ram[0x35]=0x60; ram[0x2a]=0; ram[0x2b]=0x60;
  ram[0x2c]=8; ram[0x2d]=45; ram[0x2e]=46; ram[0x1ef]=0xff; ram[0x1f0]=0x8f;
  h->cpu=(TheronV1ColdCpu){.pc=full+19u,.sp=0xf2};
  bool entered=false,returned=false; unsigned count=0;
  while(count++<50000u) {
   uint16_t pc=h->cpu.pc;
   if(pc==(mode?(jp?0x5142u:0x5147u):(jp?0x5179u:0x517eu)) && !b.startup_scene_active) {
    entered=true;
    for(unsigned i=1;i<=15u;i++) {
     unsigned a=0x100u|(uint8_t)(h->cpu.sp+i);
     uint64_t debt=b.remaining; b.remaining=0; ram[a]^=1;
     assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
     ram[a]^=1; b.boundary=false; b.remaining=debt;
    }
   }
   if(entered && !b.startup_scene_active && h->cpu.sp==0xf2u &&
      h->cpu.pc==full+(mode?29u:42u)) { returned=true; break; }
   TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
   if(r==THERON_BOOT_BRIDGE_FRAME) { assert(theron_v1_native_boot_bridge_next_frame(&b)); continue; }
   if(r!=THERON_BOOT_BRIDGE_STEP) {
    fprintf(stderr,"slot child jp=%d mode=%u r=%d pc=%04x sp=%02x phase=%u count=%u\n",
     jp,mode,r,h->cpu.pc,h->cpu.sp,b.startup_scene_game.scene_phase,count); abort();
   }
  }
  assert(entered && returned && count<50000u);
  while(b.remaining) assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  if(mode) {
   /* Continue the actual builder return through the indirect write and
    * both scene-state outcomes. Stop before the far-call JSR. */
   for(unsigned state=0;state<2u;state++) {
    ram[0xda]=(uint8_t)state; ram[0x3a]=0x80; ram[0x3b]=0x20; ram[0x82]=0xff;
    h->cpu.pc=full+29u; h->cpu.sp=0xf2;
    uint16_t tail=(uint16_t)(full+44u);
    unsigned source=2u*8192u+(tail&8191u);
    for(unsigned i=0;i<14u;i++) {
     unsigned at=source+i; cd[at]^=1; h->cpu.pc=tail;
     assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
     cd[at]^=1; b.boundary=false;
    }
    h->cpu.pc=full+29u;
    bool transferred=false;
    for(unsigned i=0;i<20u && h->cpu.pc!=full+(state?58u:73u);i++) {
     uint16_t pc=h->cpu.pc;
     uint8_t a=h->cpu.a,x=h->cpu.x,y=h->cpu.y,p=h->cpu.p,sp=h->cpu.sp;
     uint8_t src[3]; memcpy(src,ram+0x92b,3);
     TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(&b,32);
     if(result!=THERON_BOOT_BRIDGE_STEP) {
      fprintf(stderr,"tail jp=%d state=%u pc=%04x sp=%02x result=%d\n",jp,state,pc,sp,result); abort();
     }
     if(pc==full+70u) assert(h->cpu.x==ram[jp?0xe39u:0xe3au] && b.remaining==15u);
     if(pc==full+50u) {
      transferred=true; assert(b.remaining==105u && h->cpu.sp==sp &&
       h->cpu.a==a && h->cpu.x==x && h->cpu.y==y && h->cpu.p==p);
      assert(!memcmp(ram+0x92e,src,3));
     }
     while(b.remaining) assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
    }
    assert(transferred==(state!=0) && ram[0x82]==0x80);
    assert(h->cpu.pc==full+(state?58u:73u) && h->cpu.sp==0xf2u);
   }
  }
  if(!mode) {
   assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
   assert(h->cpu.pc==full+7u);
   while(b.remaining) assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
  }
 }
 const uint8_t frame[]={jp?0x31:0x44,0xcc,jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
 memcpy(ram+0x1f5,frame,sizeof frame);
 ram[0]=0x68; ram[0x34]=0; ram[0x35]=0x60; ram[0x2a]=0; ram[0x2b]=0x60;
 ram[0x2c]=8; ram[0x2d]=45; ram[0x2e]=46; ram[0x1ef]=0xff; ram[0x1f0]=0x8f;
 h->cpu=(TheronV1ColdCpu){.pc=jp?0x5034:0x5039,.sp=0xf4};
 assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 assert(b.startup_scene_active && b.startup_scene_game.scene_phase==36);
 unsigned steps=0; bool returned=false;
 while(steps++<50000) {
  TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
  if(r!=THERON_BOOT_BRIDGE_STEP) {fprintf(stderr,"reference r%d pc%04x step%u\n",r,h->cpu.pc,steps); abort();}
  if(!b.startup_scene_active) {returned=true; break;}
 }
 assert(returned && h->cpu.pc==(jp?0xcc32:0xcc45) && h->cpu.sp==0xf6);
 /* A low type takes the pointer/builder path, then loops back
  * to the reference selector. Keep the source return frame live. */
 ram[0x36]=0; ram[0x37]=0x07; ram[0xb8]=0;
 uint16_t pointer=jp?0x5179u:0x517eu, loop=jp?0xcc36u:0xcc49u;
 bool branch=false,ptr=false,build=false,ret=false;
 unsigned pointer_steps=0;
 for(;pointer_steps++<50000;) {
  uint16_t pc=h->cpu.pc;
  if(pc==(jp?0xcc95u:0xcca8u)) {
   branch=true;
   /* Corrupt each outer frame byte at the branch boundary. */
   for(unsigned i=1;i<=9;i++) {
    unsigned a=0x100u|(uint8_t)(h->cpu.sp+i);
    uint64_t debt=b.remaining; b.remaining=0; b.boundary=false; ram[a]^=1;
    assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
    ram[a]^=1; b.boundary=false; b.remaining=debt;
   }
  }
  if(pc==pointer && !ptr) {
   ptr=true; assert(h->cpu.sp==0xf4 && b.remaining==21u);
  }
  if(pc==(jp?0x5142u:0x5147u)) build=true;
  if(pc==(jp?0xcc98u:0xccabu) && b.remaining) {
   assert(h->cpu.sp==0xf6 && b.remaining==21u && !b.startup_reference_pointer_active);
   /* The loop branch must still reject a damaged outer frame. */
   unsigned a=0x100u|(uint8_t)(h->cpu.sp+5u);
   uint64_t debt=b.remaining; b.remaining=0; b.boundary=false; ram[a]^=1;
   assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
   ram[a]^=1; b.boundary=false; b.remaining=debt;
  }
  if(branch && pc==loop && h->cpu.sp==0xf6) {ret=true; break;}
  TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
  if(r==THERON_BOOT_BRIDGE_FRAME) {assert(theron_v1_native_boot_bridge_next_frame(&b));continue;}
  if(r!=THERON_BOOT_BRIDGE_STEP) {
   fprintf(stderr,"pointer jp=%d r=%d pc=%04x sp=%02x active=%d steps=%u\n",
    jp,r,h->cpu.pc,h->cpu.sp,b.startup_reference_pointer_active,pointer_steps); abort();
  }
 }
 assert(branch && ptr && build && ret && !b.startup_reference_pointer_active);
 /* Supply a source-defined facing case, leaving the real reference return intact. */
 ram[0x36]=0; ram[0x37]=0x17; ram[0xb8]=0;
 bool type=false,facing=false,after=false;
 for(unsigned k=0;k<200;k++) {
  uint16_t pc=h->cpu.pc;
  if(pc==(jp?0x510c:0x5111)) {type=true; assert(h->cpu.sp==0xf4);}
  if(pc==(jp?0x5104:0x5109)) {facing=true; assert(h->cpu.sp==0xf4);}
  if(facing && pc==(jp?0xcc4eu:0xcc61u)) {after=true; break;}
  TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
  if(r!=THERON_BOOT_BRIDGE_STEP) {fprintf(stderr,"tail r%d pc%04x step%u\n",r,h->cpu.pc,k); abort();}
 }
 assert(type && facing && after);
 /* Equal facing selects the source item lookup after the reference. */
 ram[0xb8]=h->cpu.a;
 uint16_t item=jp?0x53ef:0x53f1, resume=jp?0xcc55:0xcc68;
 unsigned item_steps=0;
 while(h->cpu.pc!=item && item_steps++<100)
  assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 assert(h->cpu.pc==item && h->cpu.sp==0xf4);
 /* Admission must reject each corrupted live caller-frame byte. */
 for(unsigned i=1;i<=11;i++) {
  unsigned a=0x100u|(uint8_t)(h->cpu.sp+i);
  uint64_t debt=b.remaining; b.remaining=0; b.boundary=false;
  ram[a]^=1;
  assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
  ram[a]^=1; b.boundary=false; b.remaining=debt;
 }
 bool extract=false,reader=false,builder=false;
 unsigned clocked=0;
 for(item_steps=0;h->cpu.pc!=resume && item_steps++<50000;) {
  uint16_t pc=h->cpu.pc;
  uint64_t debt=b.remaining, elapsed=line.master.elapsed_master;
  if(pc==(jp?0x5262u:0x5267u)) extract=true;
  if(pc==(jp?0x51c5u:0x51cau)) reader=true;
  if(pc==(jp?0x5142u:0x5147u)) builder=true;
  TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
  if(r==THERON_BOOT_BRIDGE_FRAME) {
   assert(theron_v1_native_boot_bridge_next_frame(&b));
   continue;
  }
  if(debt && r==THERON_BOOT_BRIDGE_STEP) {
   assert(h->cpu.pc==pc && !b.remaining);
   assert(line.master.elapsed_master-elapsed==debt);
   ++clocked;
  }
  if(r!=THERON_BOOT_BRIDGE_STEP) {
   fprintf(stderr,"item jp=%d r=%d pc=%04x sp=%02x active=%d mpr3=%02x mpr6=%02x steps=%u\n",
    jp,r,h->cpu.pc,h->cpu.sp,b.startup_reference_item_active,h->bus.mpr[3],h->bus.mpr[6],item_steps);
   abort();
  }
 }
 assert(h->cpu.pc==resume && h->cpu.sp==0xf6 && !b.startup_reference_item_active);
 assert(extract && reader && builder && clocked>20u && h->cpu.x==5u);
 /* The final RTS is still owed seven CPU cycles on the host clock. */
 assert(b.remaining==21u);
 uint64_t elapsed=line.master.elapsed_master;
 assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 assert(!b.remaining && h->cpu.pc==resume && line.master.elapsed_master-elapsed==21u);
 /* Crossed saved-MPR frame must not be accepted by the public bridge. */
 b.remaining=0; b.boundary=false; h->cpu.pc=jp?0xcc32:0xcc45; h->cpu.sp=0xf6;
 ram[0x1fb]=0x6a;
 assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
 /* Direct selected slot calls the square routine from $CAD7.
  * The callee borrows the scene owner and returns to $CADA. */
 for(unsigned mode=0;mode<2u;mode++) {
 memset(ram,0,8192);
 h->bus.mpr[3]=0x69; h->bus.mpr[6]=0x6e;
 b.startup_deep_far=true; b.startup_nested_far=false;
 b.startup_scene_active=false; b.startup_scene_irq=false;
 b.boundary=false; b.remaining=0;
 b.game.scene_phase=0; b.game.scene_prelude_active=false;
 b.game.scene_prelude_call=false; b.game.scene_prelude_remaining=0;
 b.game.scene_command_square_active=false;
 ram[0]=0x68; ram[0x2a]=0; ram[0x2b]=0x60; ram[0x2c]=8;
 ram[0x2d]=45; ram[0x2e]=46; ram[0x34]=0; ram[0x35]=0x60;
 const uint8_t outer[]={jp?0x21:0x27,0x46,0x6a,jp?0x8f:0x91,0x5d,
     jp?0xbc:0xcf,0xcd,0x42,jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,
     jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
 memcpy(ram+0x1eb,outer,sizeof outer);
 ram[0x1e9]=jp?0x77:0x7d; ram[0x1ea]=0x45;
 h->cpu=(TheronV1ColdCpu){.pc=0xcad7,.sp=0xe6,.x=mode?0xff:0,.y=mode?0xff:0};
 assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 assert(h->cpu.pc==(jp?0x4fc2:0x4fc7) && h->cpu.sp==0xe4);
 /* The caller return and the saved gateway must both be intact. */
 const unsigned bad[]={0x1e5,0x1e6,0x1eb,0x1f3,0x1fb,0x1fe};
 for(unsigned i=0;i<sizeof bad/sizeof bad[0];i++) {
  b.remaining=0; b.boundary=false; ram[bad[i]]^=1;
  assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_BOUNDARY);
  ram[bad[i]]^=1;
 }
 b.boundary=false; b.remaining=0;
 assert(theron_v1_native_boot_bridge_step(&b,32)==THERON_BOOT_BRIDGE_STEP);
 assert(b.startup_scene_active && b.startup_scene_game.scene_command_square_active);
 bool square_returned=false,visited_lookup=false,visited_trampoline=false;
 for(unsigned i=0;i<50000;i++) {
  uint16_t pc=h->cpu.pc;
  if(pc==(jp?0x50c7:0x50cc)) visited_lookup=true;
  if(pc==(jp?0x453a:0x4540)) visited_trampoline=true;
  TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
  if(r==THERON_BOOT_BRIDGE_FRAME) { assert(theron_v1_native_boot_bridge_next_frame(&b)); continue; }
  if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"square jp=%d pc=%04x sp=%02x r=%d\n",
      jp,h->cpu.pc,h->cpu.sp,r);
  assert(r==THERON_BOOT_BRIDGE_STEP);
  if(!b.startup_scene_active) { square_returned=true; break; }
 }
 assert(square_returned && visited_lookup==!mode && visited_trampoline &&
     h->cpu.pc==0xcada && h->cpu.sp==0xe6);
 if(mode) assert(h->cpu.x==0xff && h->cpu.y==0xff);
 /* The direct ground call enters the middle of the original reference
  * routine, then returns to $CAE1 rather than unwinding the square. */
 bool ground_returned=false,visited_ground=false,visited_mapper=false;
 for(unsigned i=0;i<5000;i++) {
  uint16_t pc=h->cpu.pc;
  if(pc==(jp?0x504bu:0x5050u)) visited_ground=true;
  if(pc==(jp?0x44e7u:0x44edu)) visited_mapper=true;
  TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
  if(r==THERON_BOOT_BRIDGE_FRAME) { assert(theron_v1_native_boot_bridge_next_frame(&b)); continue; }
  if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"ground jp=%d pc=%04x sp=%02x r=%d\n",
       jp,h->cpu.pc,h->cpu.sp,r);
  assert(r==THERON_BOOT_BRIDGE_STEP);
  if(!b.startup_scene_active && h->cpu.pc==0xcae1u) { ground_returned=true; break; }
 }
 assert(ground_returned && visited_ground && visited_mapper && h->cpu.sp==0xe6u);
 /* The next JSR maps the tile bank while preserving the loaded A/P
  * and returning to $CAE6 with the selected slot frame intact. */
 uint8_t expected_a=ram[0xb9],expected_bank=(uint8_t)(ram[0]+ram[0xb9]);
 bool mapper_entered=false,mapper_returned=false; uint8_t expected_p=0;
 for(unsigned i=0;i<100u;i++) {
  if(h->cpu.pc==(jp?0x44e7u:0x44edu)) {
   mapper_entered=true; expected_p=h->cpu.p;
   assert(h->cpu.sp==0xe4u && ram[0x1e5]==0xe5u && ram[0x1e6]==0xcau);
  }
  TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
  if(r==THERON_BOOT_BRIDGE_FRAME) { assert(theron_v1_native_boot_bridge_next_frame(&b)); continue; }
  assert(r==THERON_BOOT_BRIDGE_STEP);
  if(!b.startup_scene_active && h->cpu.pc==0xcae6u) { mapper_returned=true; break; }
 }
 assert(mapper_entered && mapper_returned && h->cpu.sp==0xe6u &&
     h->cpu.a==expected_a && h->cpu.p==(uint8_t)(expected_p&~0x10u) &&
     h->bus.mpr[3]==expected_bank);
 /* Exercise both sentinel exits, both ground comparisons and the
  * matching path up to the next square JSR. The bytes are from the
  * authenticated regional tracks already bound above. */
 for(unsigned branch=0;branch<5u;branch++) {
  b.remaining=0; b.boundary=false; b.startup_scene_active=false;
  h->cpu=(TheronV1ColdCpu){.pc=0xcae6u,.sp=0xe6u};
  ram[0xb7]=0; ram[0xb8]=0x26;
  ram[0x3a]=0; ram[0x3b]=0x27;
  ram[0x36]=0x11; ram[0x37]=0x22;
  ram[0x600]=branch?0xfe:0;
  ram[0x601]=branch==1u?0:0xff;
  ram[0x700]=branch==2u?0x10:0x11;
  ram[0x701]=branch==3u?0x23:0x22;
  bool second_mapper=false,finished=false;
  for(unsigned i=0;i<200u;i++) {
   if(h->cpu.pc==(jp?0x44e7u:0x44edu)) second_mapper=true;
   if(h->cpu.pc==0xcbaau || h->cpu.pc==0xcb11u) { finished=true; break; }
   TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
   if(r==THERON_BOOT_BRIDGE_FRAME) { assert(theron_v1_native_boot_bridge_next_frame(&b)); continue; }
   if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"compare jp=%d branch=%u pc=%04x sp=%02x r=%d\n",
       jp,branch,h->cpu.pc,h->cpu.sp,r);
   assert(r==THERON_BOOT_BRIDGE_STEP);
  }
  assert(finished && second_mapper==(branch>=2u) &&
      h->cpu.pc==(branch==4u?0xcb11u:0xcbaau) && h->cpu.sp==0xe6u);
  if(branch==4u) assert(h->cpu.x==ram[0xba] && h->cpu.y==ram[0xbb]);
  if(branch!=4u) {
   bool remapped=false;
   for(unsigned i=0;i<100u;i++) {
    if(h->cpu.pc==(jp?0x44e7u:0x44edu)) remapped=true;
    if(h->cpu.pc==0xcbc2u || h->cpu.pc==0xcbe1u) break;
    TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
    if(r==THERON_BOOT_BRIDGE_FRAME) { assert(theron_v1_native_boot_bridge_next_frame(&b)); continue; }
    assert(r==THERON_BOOT_BRIDGE_STEP);
   }
   assert(remapped && h->cpu.pc==(branch<2u?0xcbc2u:0xcbe1u));
   uint8_t expected_low=ram[0x600],expected_high=ram[0x601];
   if(branch>=2u) { expected_low=ram[0x700]; expected_high=ram[0x701]; }
   unsigned visits=0;
   for(unsigned i=0;i<100u;i++) {
    if(h->cpu.pc==(jp?0x44e7u:0x44edu)) ++visits;
    if(h->cpu.pc==(branch<2u?0xcc70u:0xcbebu)) break;
    TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
    if(r==THERON_BOOT_BRIDGE_FRAME) { assert(theron_v1_native_boot_bridge_next_frame(&b)); continue; }
    if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"ground jp=%d branch=%u pc=%04x sp=%02x r=%d\n",
       jp,branch,h->cpu.pc,h->cpu.sp,r);
    assert(r==THERON_BOOT_BRIDGE_STEP);
   }
   assert(h->cpu.pc==(branch<2u?0xcc70u:0xcbebu) && h->cpu.sp==0xe6u);
   assert(visits==(branch<2u?2u:0u));
   if(branch<2u) {
    assert(ram[0x700]==expected_low && ram[0x701]==expected_high);
    ram[0x1e7]=0x12; ram[0x1e8]=0x34;
    unsigned calls=0;
    for(unsigned i=0;i<200u && h->cpu.pc!=(jp?0x4578u:0x457eu);i++) {
     if(h->cpu.pc==(jp?0x44e7u:0x44edu)) ++calls;
     TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
     if(r==THERON_BOOT_BRIDGE_FRAME) { assert(theron_v1_native_boot_bridge_next_frame(&b)); continue; }
     assert(r==THERON_BOOT_BRIDGE_STEP);
    }
    assert(calls==1u && h->cpu.pc==(jp?0x4578u:0x457eu) && h->cpu.sp==0xeau);
    assert(ram[0x600]==0xfe && ram[0x601]==0xff && ram[0x37]==0x12 && ram[0x36]==0x34);
   } else assert(ram[0x38]==expected_low && ram[0x39]==expected_high);
  } else {
   /* The matching path calls the tile lookup and resumes at
    * $CB14. Stop before the next external drawing JSR. */
   h->cpu.x=0; h->cpu.y=0; ram[0xba]=0; ram[0xbb]=0;
   bool lookup=false,resumed=false,remapped=false;
   uint8_t low=0,high=0;
   for(unsigned i=0;i<5000u;i++) {
    uint16_t pc=h->cpu.pc;
    if(pc==(jp?0x50c7u:0x50ccu)) {
     lookup=true;
     assert(h->cpu.sp==0xe4u && ram[0x1e5]==0x13 && ram[0x1e6]==0xcb);
    }
    if(pc==0xcb14u) { resumed=true; low=ram[0x3a]; high=ram[0x3b]; }
    if(pc==(jp?0x44e7u:0x44edu)) remapped=true;
    if(pc==0xcb46u) break;
    TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(&b,32);
    if(r==THERON_BOOT_BRIDGE_FRAME) { assert(theron_v1_native_boot_bridge_next_frame(&b)); continue; }
    if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"square2 jp=%d pc=%04x sp=%02x r=%d\n",
       jp,h->cpu.pc,h->cpu.sp,r);
    assert(r==THERON_BOOT_BRIDGE_STEP);
   }
   uint8_t l0,l1,h0,h1;
   assert(theron_v1_scene_cold_bus_read(&h->bus,jp?0x5b39:0x5b3b,&l0) &&
      theron_v1_scene_cold_bus_read(&h->bus,jp?0x5b3a:0x5b3c,&h0) &&
      theron_v1_scene_cold_bus_read(&h->bus,jp?0x5b3b:0x5b3d,&l1) &&
      theron_v1_scene_cold_bus_read(&h->bus,jp?0x5b3c:0x5b3e,&h1));
   assert(lookup && resumed && remapped && h->cpu.pc==0xcb46u &&
      l0==(uint8_t)(low+2u) && h0==(uint8_t)(high+(low>0xfdu)) &&
      l1==low && h1==high);
  }
 }

 }
 free(raw); free(ram); free(cd);
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 run(jp,THERON_TRACK02_MD5_JP_BIN,true); run(us,THERON_TRACK02_MD5_US_BIN,false);
 puts("PASS: public bridge reference and facing"); return 0;
}
