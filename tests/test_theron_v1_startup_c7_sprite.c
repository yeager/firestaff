#include "theron_v1_native_game_command.h"
#include "theron_v1_startup_c7_prefix.h"
#include "theron_v1_startup_far_return.h"
#include "theron_v1_native_scene_far_call.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "theron_v1_native_scene_clip_descriptor.h"
#include "theron_v1_native_scene_clip_bounds.h"
#include "theron_v1_native_scene_draw_prefix.h"
#include "theron_v1_native_scene_clip_finish.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_startup_sprite_clip_frame.h"
#include "theron_v1_vdc_device.h"
#include "theron_v1_startup_sprite_target.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t peek(void *ctx,uint16_t addr)
{
 uint8_t v=0;
 assert(theron_v1_scene_cold_bus_read(ctx,addr,&v));
 return v;
}
static void write_byte(void *ctx,uint16_t addr,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(ctx,addr,v)); }
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
static void run(const char *path,const char *md5,bool jp)
{
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
 uint8_t *raw=malloc((size_t)len),*cd=calloc(1,262144),*ram=calloc(1,8192);
 uint8_t backup[2048]={0}; assert(raw && cd && ram);
 assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
 assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
 size_t base=jp?0x81800u:0x82000u;
 for(unsigned i=0;i<14u*8192u;i++) {
  size_t off=base+i,phys=(off/2048u)*2352u+16u+off%2048u;
  assert(phys<(size_t)len); cd[i]=raw[phys];
 }
 TheronV1NativeSceneClipDescriptorSource desc;
 TheronV1NativeSceneClipBoundsSource bounds;
 TheronV1NativeSceneDrawPrefixSource draw;
 TheronV1NativeSceneClipFinishSource finish;
 TheronV1NativeSceneFarCallSource far;
 assert(theron_v1_native_scene_far_call_read(raw,(size_t)len,md5,&far));
 TheronV1StartupFarSource wrapper;
 assert(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&wrapper));
 TheronV1StartupC7PrefixSource prefix;
 assert(theron_v1_startup_c7_prefix_read(raw,(size_t)len,md5,&prefix));
 assert(theron_v1_native_scene_clip_descriptor_read(raw,(size_t)len,md5,&desc));
 assert(theron_v1_native_scene_clip_bounds_read(raw,(size_t)len,md5,&bounds));
 assert(theron_v1_native_scene_draw_prefix_read(raw,(size_t)len,md5,&draw));
 assert(theron_v1_native_scene_clip_finish_read(raw,(size_t)len,md5,&finish));
 free(raw);
 uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x75,0x70,0x69,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 const uint8_t frame[]={jp?0x21:0x27,0x46,0x6b,jp?0xe9:0xf7,0xc7,
  jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
  jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
  jp?0x21:0x27,0x46,0x69,jp?4:7,0x42,0x3f,0x40};
 memcpy(ram+0x1e7,frame,sizeof frame);
 ram[0]=0x68;
 ram[0x1e5]=jp?0x52:0x58; ram[0x1e6]=0x49;
 ram[1]=0x34; ram[2]=0x12;
 TheronV1ColdCpu cpu={.pc=0xc1df,.sp=0xe4,.p=2,.a=1,.x=14,.y=22};
 unsigned cycles=0,n=0;
 for(unsigned i=0;i<sizeof frame;i++) {
  ram[0x1e7+i]^=1;
  assert(!theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp));
  ram[0x1e7+i]^=1;
 }
 while(cpu.pc!=0xc39e && n++<60)
  assert(theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp) && cycles);
 assert(n<60 && cpu.sp==0xe2);
 TheronV1NativeLoadedTia tia={0};
 assert(theron_v1_startup_c7_sprite_transfer_begin(&tia,&bus,&cpu,jp,3));
 TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
 TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
 Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
 theron_v1_vdc_device_init(vdc);
 assert(theron_v1_vdc_display_frame_begin(&display,vdc));
 assert(theron_v1_adpcm_schedule_init(&audio,44100));
 uint8_t control=0;
 assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
 assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
 TheronV1NativeTiaResult r;
 do { r=theron_v1_native_loaded_tia_step(&tia,&bus,&cpu,&clock,50); }
 while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
 assert(r==THERON_NATIVE_TIA_DONE && cpu.pc==0xc3a5);
 assert(theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp) && cpu.pc==0xc200);
 n=0;
 while(cpu.pc!=0xc247 && n++<200) {
  if(!theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp)) {
   fprintf(stderr,"jp=%d pc=%04x sp=%02x mpr3=%02x mpr4=%02x\n",jp,cpu.pc,cpu.sp,bus.mpr[3],bus.mpr[4]);
   abort();
  }
 }
 assert(n<200 && cpu.sp==0xe0);
 assert(theron_v1_startup_sprite_clip_frame(&bus,&cpu,jp));
 for(unsigned i=7;i<=31;i++) {
  unsigned at=0x100u|(uint8_t)(cpu.sp+i); ram[at]^=1;
  assert(!theron_v1_startup_sprite_clip_frame(&bus,&cpu,jp)); ram[at]^=1;
 }
 n=0;
 while(cpu.pc!=0xc3a8 && n++<200) {
  assert(theron_v1_startup_sprite_clip_frame(&bus,&cpu,jp));
  unsigned pc=cpu.pc;
  if(theron_v1_native_scene_clip_descriptor_step(&desc,&bus,&cpu,&cycles)==THERON_NATIVE_CLIP_DESCRIPTOR_INVALID) { fprintf(stderr,"desc jp=%d pc=%04x sp=%02x mpr3=%02x mpr4=%02x p=%02x\n",jp,pc,cpu.sp,bus.mpr[3],bus.mpr[4],cpu.p); abort(); }
 }
 assert(n<200 && cpu.sp==0xe2);
 n=0;
 while(cpu.pc!=0xc3f8 && cpu.pc!=0xc1e5 && n++<150) {
  assert(theron_v1_startup_sprite_bounds_frame(&bus,&cpu,jp));
  assert(theron_v1_native_scene_clip_bounds_step(&bounds,&bus,&cpu,&cycles)
    !=THERON_NATIVE_CLIP_BOUNDS_INVALID);
 }
 assert(n<150);
 unsigned phase=cpu.pc==0xc3f8?1u:3u;
 n=0;
 while(phase!=3u && n++<500) {
  assert(theron_v1_startup_sprite_post_frame(&bus,&cpu,jp));
  if(phase==1u) {
   TheronV1NativeDrawPrefixResult r=theron_v1_native_scene_draw_prefix_step(
    &draw,&bus,&cpu,&cycles);
   assert(r!=THERON_NATIVE_DRAW_PREFIX_INVALID && cycles);
   if(r==THERON_NATIVE_DRAW_PREFIX_CLIP_CALL) phase=2;
   if(r==THERON_NATIVE_DRAW_PREFIX_RETURN) phase=3;
  } else {
   TheronV1NativeSceneClipFinishResult r=theron_v1_native_scene_clip_finish_step(
    &finish,&bus,&cpu,&cycles);
   assert(r!=THERON_NATIVE_CLIP_FINISH_INVALID && cycles);
   if(r==THERON_NATIVE_CLIP_FINISH_REJECT || r==THERON_NATIVE_CLIP_FINISH_DRAW)
    phase=3;
  }
 }
 assert(n<500 && cpu.pc==0xc1e5 && cpu.sp==0xe4);
 /* Exercise the opposite branch with a test-only flag override.
  * The original code and live stack remain in place. */
 {
  TheronV1ColdCpu saved=cpu;
  uint8_t ram_saved[8192]; memcpy(ram_saved,ram,sizeof ram_saved);
  cpu.p&=(uint8_t)~2u;
  n=0;
  while(cpu.pc!=0xc515u && n++<20) {
   assert(theron_v1_startup_sprite_post_frame(&bus,&cpu,jp));
   TheronV1NativeSceneFarCallResult r=
    theron_v1_native_scene_far_call_step(&far,&bus,&cpu,&cycles);
   assert(r!=THERON_NATIVE_FAR_INVALID && cycles);
  }
  assert(n<20 && cpu.sp==0xe1u);
  assert(theron_v1_startup_sprite_draw_frame(&bus,&cpu,jp,bus.mpr[5]));
  memcpy(ram,ram_saved,sizeof ram_saved); cpu=saved;
 }
 assert(cpu.p&2u); /* Natural descriptor rejects drawing on this path. */
 uint16_t target=0;
 n=0;
 while(n++<40) {
  assert(theron_v1_startup_sprite_post_frame(&bus,&cpu,jp));
  TheronV1NativeSceneFarCallResult r=
    theron_v1_native_scene_far_call_step(&far,&bus,&cpu,&cycles);
  assert(r!=THERON_NATIVE_FAR_INVALID && cycles);
  if(cpu.pc==far.resume_pc) { target=(uint16_t)((jp?0x4952u:0x4958u)+cpu.a); break; }
 }
 assert(n<40 && target==(jp?0x4957u:0x495du));
 n=0;
 while(n++<30) {
  assert(theron_v1_startup_sprite_resume_frame(&bus,&cpu,jp,target));
  TheronV1NativeSceneFarCallResult r=
    theron_v1_native_scene_far_call_step(&far,&bus,&cpu,&cycles);
  assert(r!=THERON_NATIVE_FAR_INVALID && cycles);
  if(r==THERON_NATIVE_FAR_RETURN) break;
 }
 assert(n<30 && cpu.pc==target && cpu.sp==0xe6);
 /* $4957/$495D executes RTS into the original far wrapper. */
 for(unsigned i=1;i<=25;i++) {
  unsigned at=0x100u|(uint8_t)(cpu.sp+i); ram[at]^=1;
  assert(!theron_v1_startup_c7_sprite_return_step(&bus,&cpu,&cycles,jp));
  ram[at]^=1;
 }
 assert(theron_v1_startup_c7_sprite_return_step(&bus,&cpu,&cycles,jp) && cycles==7);
 assert(cpu.pc==(jp?0x4622u:0x4628u) && cpu.sp==0xe8u);
 TheronV1HostCpuIrqBus io={.context=&bus,.read=peek,.peek=peek,.write=write_byte};
 TheronV1SystemIrq1Cpu c={.core={.pc=cpu.pc,.sp=cpu.sp,.p=cpu.p},.a=cpu.a,.x=cpu.x,.y=cpu.y};
 n=0;
 while(n++<10) {
  TheronV1StartupFarReturn r=theron_v1_startup_far_return_step(
   &wrapper,0x6b,&c,bus.mpr,&io);
  if(r==THERON_START_FRET_INVALID) {
   fprintf(stderr,"FRET invalid pc=%04x sp=%02x mpr6=%02x a=%02x",c.core.pc,c.core.sp,bus.mpr[6],c.a);
   puts(""); abort();
  }
  if(r==THERON_START_FRET_CALLER) break;
 }
 assert(n<10 && c.core.pc==(jp?0xc7eau:0xc7f8u) &&
  c.core.sp==0xebu && bus.mpr[6]==0x6bu);
 /* Both source branches are exercised with test-only values of $BB.
  * The caller, mapper, and stack frames remain original. */
 {
  TheronV1SystemIrq1Cpu saved=c;
  uint8_t saved_ram[8192],saved_mpr[8];
  memcpy(saved_ram,ram,sizeof saved_ram); memcpy(saved_mpr,bus.mpr,sizeof saved_mpr);
  for(unsigned full=0;full<2;full++) {
   c=saved; memcpy(ram,saved_ram,sizeof saved_ram); memcpy(bus.mpr,saved_mpr,sizeof saved_mpr);
   ram[0xbb]=full?0xff:3; bus.mpr[5]=0x6f;
   for(unsigned i=1;i<=20;i++) {
    unsigned at=0x100u|(uint8_t)(c.core.sp+i); ram[at]^=1;
    assert(theron_v1_startup_c7_prefix_step(&prefix,&io,&c,bus.mpr,&cycles)
      ==THERON_START_C7_INVALID);
    ram[at]^=1;
   }
   TheronV1StartupC7PrefixResult r;
   n=0;
   do {
    r=theron_v1_startup_c7_prefix_step(&prefix,&io,&c,bus.mpr,&cycles);
    assert(r!=THERON_START_C7_INVALID && cycles && ++n<30);
   } while(r==THERON_START_C7_STEP);
   assert(c.core.sp==0xe9u);
   assert(c.core.pc==(full?(jp?0xb920u:0xb9a3u):(jp?0xc710u:0xc71eu)));
   assert(r==(full?THERON_START_C7_POST_BITMAP:THERON_START_C7_POST_GROUND));
   assert(bus.mpr[5]==(full?0x70u:0x6fu));
   assert(peek(&bus,jp?0x2e39u:0x2e3au)==(full?0xffu:3u));
   assert(peek(&bus,0x21eau)==(uint8_t)(full?(jp?0xc800u:0xc80eu):(jp?0xc810u:0xc81eu)));
   if (!full) {
    /* The selected caller and all original callee bytes qualify admission. */
    for(unsigned i=0xea;i<=0xff;i++) {
     unsigned at=0x100u|i; ram[at]^=1;
     assert(theron_v1_startup_c7_prefix_step(&prefix,&io,&c,bus.mpr,&cycles)
       ==THERON_START_C7_INVALID);
     ram[at]^=1;
    }
    for(unsigned i=0;i<sizeof prefix.ground;i++) {
     unsigned at=3u*8192u+((jp?0xc710u:0xc71eu)&8191u)+i; cd[at]^=1;
     assert(theron_v1_startup_c7_prefix_step(&prefix,&io,&c,bus.mpr,&cycles)
       ==THERON_START_C7_INVALID);
     cd[at]^=1;
    }
    unsigned steps=0;
    while(c.core.pc!=(jp?0x46d2u:0x46d8u) && steps++<200) {
     uint16_t pc=c.core.pc;
     uint16_t helper=jp?0x453au:0x4540u;
     if(pc>=helper && pc<=helper+61u) {
      TheronV1ColdCpu cold={.pc=c.core.pc,.sp=c.core.sp,.p=c.core.p,
                           .a=c.a,.x=c.x,.y=c.y};
      if(!theron_v1_native_game_command_helper_step(&bus,&cold,jp,&cycles)) {
       fprintf(stderr,"ground helper jp=%d pc=%04x sp=%02x\n",jp,pc,c.core.sp); abort();
      }
      c.core.pc=cold.pc; c.core.sp=cold.sp; c.core.p=cold.p;
      c.a=cold.a; c.x=cold.x; c.y=cold.y;
     } else {
      TheronV1StartupC7PrefixResult gr=
       theron_v1_startup_c7_prefix_step(&prefix,&io,&c,bus.mpr,&cycles);
      if(gr==THERON_START_C7_INVALID) {
       fprintf(stderr,"ground jp=%d pc=%04x sp=%02x\n",jp,pc,c.core.sp); abort();
      }
      if(gr==THERON_START_C7_GROUND_CALL) break;
      assert(gr==THERON_START_C7_STEP);
     }
     assert(cycles);
    }
    assert(steps<200 && c.core.pc==(jp?0x46d2u:0x46d8u) && c.core.sp==0xe5u);
    assert(c.a==0x80 && c.x==6 && peek(&bus,0x208a)==(jp?0x57:0x65) &&
           peek(&bus,0x208b)==0x78 && peek(&bus,0x20bb)==3);
    assert(peek(&bus,0x21e6)==(jp?0x2a:0x38) && peek(&bus,0x21e7)==0xc7);
    /* The original mapped bytes are the input to the map transform.
     * Model its six writes independently, including $00/$FF terminators. */
    unsigned offset=3u*8192u+((jp?0x7857u:0x7865u)&8191u);
    uint8_t expected[256]; memcpy(expected,cd+offset,sizeof expected);
    unsigned y=0,x=6,limit=0;
    while(x && limit++<512) {
     if(!expected[y]) break;
     y=(y+1u)&255u; y=(y+1u)&255u;
     if(expected[y]!=0xffu) { expected[y]=(uint8_t)((expected[y]&0x7fu)|0x80u); --x; }
     if(x) y=(y+1u)&255u;
    }
    assert(limit<512);
    for(unsigned i=0xe6;i<=0xff;i++) {
     unsigned at=0x100u|i; ram[at]^=1;
     assert(theron_v1_startup_c7_prefix_step(&prefix,&io,&c,bus.mpr,&cycles)
       ==THERON_START_C7_INVALID);
     ram[at]^=1;
    }
    for(unsigned i=0;i<sizeof prefix.ground_body;i++) {
     unsigned at=((jp?0x46d2u:0x46d8u)&8191u)+i; cd[at]^=1;
     assert(theron_v1_startup_c7_prefix_step(&prefix,&io,&c,bus.mpr,&cycles)
       ==THERON_START_C7_INVALID);
     cd[at]^=1;
    }
    n=0;
    TheronV1StartupC7PrefixResult gr;
    do {
     gr=theron_v1_startup_c7_prefix_step(&prefix,&io,&c,bus.mpr,&cycles);
     if(gr==THERON_START_C7_INVALID) {
      fprintf(stderr,"ground body jp=%d pc=%04x sp=%02x mpr3=%02x\n",
       jp,c.core.pc,c.core.sp,bus.mpr[3]); abort();
     }
     assert(cycles && ++n<2000);
    } while(gr==THERON_START_C7_STEP && c.core.pc!=(jp?0xc72bu:0xc739u));
    assert(gr==THERON_START_C7_STEP &&
     c.core.pc==(jp?0xc72bu:0xc739u) && c.core.sp==0xe7u &&
     bus.mpr[3]==0x6bu && !memcmp(expected,cd+offset,sizeof expected));
    /* Exercise live stage-count and slot-value branches without changing
     * the authenticated instruction bytes or the selected caller frame. */
    TheronV1SystemIrq1Cpu saved_c=c;
    uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
    for(unsigned count=0;count<=5;count++) {
     c=saved_c; memcpy(ram,saved_ram,sizeof saved_ram);
     write_byte(&bus,0x20dau,(uint8_t)count);
     for(unsigned i=0;i<8;i++)
      write_byte(&bus,(uint16_t)((jp?0x2977u:0x2978u)+i),(uint8_t)(i==1?0:1));
     uint8_t expected_flags[4];
     for(unsigned i=0;i<4;i++)
      expected_flags[i]=(uint8_t)(i<count &&
       (peek(&bus,(uint16_t)((jp?0x2977u:0x2978u)+i)) |
        peek(&bus,(uint16_t)((jp?0x297bu:0x297cu)+i))) ? 1:0);
     n=0;
     do {
      gr=theron_v1_startup_c7_prefix_step(&prefix,&io,&c,bus.mpr,&cycles);
      assert(gr!=THERON_START_C7_INVALID && cycles && ++n<200);
     } while(gr==THERON_START_C7_STEP);
     assert(gr==THERON_START_C7_GROUND_BAND_CALL &&
       c.core.pc==(jp?0x4958u:0x495eu) && c.core.sp==0xe5u && c.a==0 && c.x==4);
     /* The first band uses A=0; the original instruction writes the
      * inline descriptor and calls the mapped rectangle owner. */
     for(unsigned i=0xe6;i<=0xff;i++) {
      unsigned at=0x100u|i; ram[at]^=1;
      assert(theron_v1_startup_c7_prefix_step(&prefix,&io,&c,bus.mpr,&cycles)
        ==THERON_START_C7_INVALID);
      ram[at]^=1;
     }
     for(unsigned i=0;i<sizeof prefix.ground_band;i++) {
      unsigned at=((jp?0x4958u:0x495eu)&8191u)+i; cd[at]^=1;
      assert(theron_v1_startup_c7_prefix_step(&prefix,&io,&c,bus.mpr,&cycles)
        ==THERON_START_C7_INVALID);
      cd[at]^=1;
     }
     uint8_t bx=peek(&bus,jp?0x499eu:0x49a4u);
     uint8_t bw=peek(&bus,jp?0x49a9u:0x49afu);
     unsigned band_steps=0;
     do {
      gr=theron_v1_startup_c7_prefix_step(&prefix,&io,&c,bus.mpr,&cycles);
      assert(gr!=THERON_START_C7_INVALID && cycles && ++band_steps<30);
     } while(gr==THERON_START_C7_STEP && c.core.pc!=(jp?0x48a8u:0x48aeu));
     assert(gr==THERON_START_C7_STEP && c.core.pc==(jp?0x48a8u:0x48aeu) &&
       c.core.sp==0xe3u && c.y==8 && peek(&bus,0x2007u)==8 &&
       peek(&bus,jp?0x4998u:0x499eu)==0 &&
       peek(&bus,jp?0x4999u:0x499fu)==bx &&
       peek(&bus,jp?0x499bu:0x49a1u)==bw &&
       peek(&bus,jp?0x499cu:0x49a2u)==8);

     /* The selected ground mapper preserves A/P and returns before JMP
      * to the bitmap. Reject mutations of its actual source and frame. */
     for(unsigned i=0;i<sizeof prefix.ground_rect_map;i++) {
      unsigned at=((jp?0x44fbu:0x4501u)&8191u)+i; cd[at]^=1;
      assert(theron_v1_startup_c7_prefix_step(&prefix,&io,&c,bus.mpr,&cycles)
        ==THERON_START_C7_INVALID);
      cd[at]^=1;
     }
     gr=theron_v1_startup_c7_prefix_step(&prefix,&io,&c,bus.mpr,&cycles);
     assert(gr==THERON_START_C7_STEP && cycles==2 && c.a==8);
     uint8_t rect_p=c.core.p;
     unsigned rect_steps=0, rect_cycles=0;
     do {
      gr=theron_v1_startup_c7_prefix_step(&prefix,&io,&c,bus.mpr,&cycles);
      assert(gr!=THERON_START_C7_INVALID && cycles && ++rect_steps<20);
      rect_cycles+=cycles;
     } while(gr==THERON_START_C7_STEP);
     assert(gr==THERON_START_C7_GROUND_BITMAP_CALL && c.core.pc==(jp?0xb920u:0xb9a3u) &&
       c.core.sp==0xe3u && c.a==8 && c.core.p==rect_p && bus.mpr[5]==0x70u &&
       rect_cycles==43u);
     for(unsigned i=0;i<4;i++) assert(peek(&bus,(uint16_t)(0x20b7u+i))==expected_flags[i]);
     assert(peek(&bus,0x21e6)==(jp?0x45:0x53) && peek(&bus,0x21e7)==0xc7);
    }

   }
  }
 }

 free(vdc); free(cd); free(ram);
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 run(jp,THERON_TRACK02_MD5_JP_BIN,true); run(us,THERON_TRACK02_MD5_US_BIN,false);
 puts("PASS: authentic selected C7 sprite through post-sprite caller handoff"); return 0;
}
