#include "theron_v1_startup_selected_slot.h"
#include "theron_v1_startup_selected_map.h"
#include "theron_v1_startup_selected_glyph.h"
#include "theron_v1_native_collision_glyph_address.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_native_startup_ddb3.h"
#include "theron_v1_startup_glyph_target.h"
#include "theron_v1_startup_far_return.h"
#include "theron_v1_startup_selected_caller.h"
#include "theron_v1_track02.h"
#include "theron_v1_vdc_device.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)(v>>8);
}
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
static bool vdc_read(void *ctx,uint32_t address,uint8_t *v)
{
 TheronV1VdcDisplayClock *d=ctx;
 return (address==0x1fe002u || address==0x1fe003u) &&
        theron_v1_vdc_device_read_vrr(d->device,(uint8_t)address,v);
}
static bool vdc_write(void *ctx,uint32_t address,uint8_t v)
{
 return address>=0x1fe000u && address<=0x1fe003u &&
        theron_v1_vdc_display_write(ctx,(uint8_t)address,v);
}
/* Drain the host queue and acknowledge frame boundaries as a frontend does. */
static void clock_cycles(TheronV1HostAudioClockBridge *clock,
                         TheronV1AdpcmSchedule *audio,unsigned cycles)
{
 uint64_t remaining=(uint64_t)cycles*3u;
 while(remaining) {
  uint64_t used=0;
  TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(clock,remaining,10,&used);
  assert(used<=remaining); remaining-=used;
  if(r==THERON_V1_CLOCK_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(clock));
  else assert(r==THERON_V1_CLOCK_BRIDGE_ADVANCED && !remaining);
  if(audio->pending>1024u) {
   int16_t pcm[THERON_V1_ADPCM_MIX_MAX*2u]={0};
   while(audio->pending>1024u)
    assert(theron_v1_adpcm_schedule_mix(audio,pcm,THERON_V1_ADPCM_MIX_MAX));
  }
 }
}
static void finish_transfer(TheronV1NativeLoadedTia *tia,TheronV1SceneColdMappedBus *bus,
 TheronV1ColdCpu *cpu,TheronV1HostAudioClockBridge *clock,TheronV1AdpcmSchedule *audio)
{
 for(unsigned i=0;i<1000u;i++) {
  TheronV1NativeTiaResult r=theron_v1_native_loaded_tia_step(tia,bus,cpu,clock,10);
  if(r==THERON_NATIVE_TIA_DONE) return;
  if(r==THERON_NATIVE_TIA_FRAME) assert(theron_v1_host_audio_clock_next_frame(clock));
  else assert(r==THERON_NATIVE_TIA_STEP);
  if(audio->pending>1024u) {
   int16_t pcm[THERON_V1_ADPCM_MIX_MAX*2u]={0};
   while(audio->pending>1024u)
    assert(theron_v1_adpcm_schedule_mix(audio,pcm,THERON_V1_ADPCM_MIX_MAX));
  }
 }
 assert(!"transfer exceeded bound");
}
static void finish_glyph_columns(const TheronV1GlyphTargetSource *source,
 TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu,uint8_t *ram,uint8_t *cd,
 Theron_V1_VdcDevice *vdc,TheronV1HostAudioClockBridge *clock,TheronV1AdpcmSchedule *audio)
{
 unsigned cycles=0,columns=0,rows=0;
 TheronV1NativeLoadedTia tia={0};
 /* Reject a corrupt prologue and an invalid saved row before the next
  * column. The original source and stack are restored immediately. */
 unsigned code=5u*8192u+(0xda69u&8191u);
 cd[code]^=1;
 assert(theron_v1_startup_glyph_row_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_INVALID);
 cd[code]^=1;
 unsigned row=0x100u|(uint8_t)(cpu->sp+1u);
 uint8_t saved_row=ram[row]; ram[row]=0;
 assert(theron_v1_startup_glyph_row_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_INVALID);
 ram[row]=saved_row;
 while(cpu->pc!=0x4628u && columns<48u) {
  if(cpu->pc==0xda69u || cpu->pc==0xda6au || cpu->pc==0xda6bu ||
     cpu->pc==0xda6cu || cpu->pc==0xda74u || cpu->pc==0xda75u ||
     cpu->pc==0xda76u || cpu->pc==0xda78u) {
   uint16_t pc=cpu->pc;
   TheronV1GlyphTargetResult g=theron_v1_startup_glyph_row_step(source,bus,cpu,&cycles);
   assert(g!=THERON_GLYPH_TARGET_INVALID && cycles);
   clock_cycles(clock,audio,cycles);
   if(pc==0xda69u) ++rows;
   continue;
  }
  assert(cpu->pc==0xda89u && cpu->a<8u);
  unsigned index=cpu->a; ++columns;
  assert(theron_v1_startup_glyph_tia_begin(&tia,source,bus,cpu,3));
  finish_transfer(&tia,bus,cpu,clock,audio);
  assert(cpu->pc==0xda90u);
  if(columns==1u) {
   unsigned table=5u*8192u+(0xda79u&8191u);
   cd[table]^=1;
   assert(theron_v1_startup_glyph_post_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_INVALID);
   cd[table]^=1;
  }
  do {
   TheronV1GlyphTargetResult g=theron_v1_startup_glyph_post_step(source,bus,cpu,&cycles);
   assert(g!=THERON_GLYPH_TARGET_INVALID && cycles);
   clock_cycles(clock,audio,cycles);
  } while(cpu->pc!=0xdaacu);
  unsigned sum=cd[5u*8192u+(0xda79u&8191u)+index]+0x40u;
  uint8_t x=(uint8_t)sum;
  uint8_t y=(uint8_t)(cd[5u*8192u+(0xda81u&8191u)+index]+0x65u+(sum>>8));
  for(unsigned pass=0;pass<3u;pass++) {
   assert(cpu->pc==0xdaacu && cpu->x==x && cpu->y==y && cpu->a==y);
   unsigned address=((unsigned)y<<8)|x;
   assert(2u*address+0xa0u<=sizeof vdc->vram);
   memcpy(vdc->vram+2u*address,cd+0x11du,0xa0u);
   while(cpu->pc!=0xdab7u) {
    TheronV1GlyphTargetResult g=theron_v1_startup_glyph_vdc_step(source,bus,cpu,&cycles);
    assert(g!=THERON_GLYPH_TARGET_INVALID && cycles); clock_cycles(clock,audio,cycles);
   }
   assert(theron_v1_startup_glyph_vdc_tai_begin(&tia,source,bus,cpu,3));
   finish_transfer(&tia,bus,cpu,clock,audio);
   assert(!memcmp(ram+0x500,cd+0x11d,0xa0));
   assert(theron_v1_startup_glyph_vdc_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_HANDOFF);
   clock_cycles(clock,audio,cycles);
   for(unsigned i=0;i<20u;i++) {
    assert(theron_v1_startup_glyph_tile_transfer_begin(&tia,source,bus,cpu,3));
    finish_transfer(&tia,bus,cpu,clock,audio);
   }
   while(cpu->pc!=0xdb56u) {
    TheronV1GlyphTargetResult g=theron_v1_startup_glyph_tile_step(source,bus,cpu,&cycles);
    assert(g!=THERON_GLYPH_TARGET_INVALID && cycles); clock_cycles(clock,audio,cycles);
   }
   assert(theron_v1_startup_glyph_tile_transfer_begin(&tia,source,bus,cpu,3));
   finish_transfer(&tia,bus,cpu,clock,audio);
   assert(!memcmp(vdc->vram+2u*address,ram+0x502,0xa0));
   while(cpu->pc!=0xdaa3u && cpu->pc!=0xda6eu) {
    TheronV1GlyphTargetResult g=theron_v1_startup_glyph_tile_step(source,bus,cpu,&cycles);
    assert(g!=THERON_GLYPH_TARGET_INVALID && cycles); clock_cycles(clock,audio,cycles);
   }
   if(pass<2u) {
    do {
     TheronV1GlyphTargetResult g=theron_v1_startup_glyph_adjust_step(source,bus,cpu,&cycles);
     assert(g!=THERON_GLYPH_TARGET_INVALID && cycles); clock_cycles(clock,audio,cycles);
    } while(cpu->pc!=0xdaacu);
    unsigned carry=x>=0x80u; x=(uint8_t)(x-0x80u); y=(uint8_t)(y-2u-(1u-carry));
   }
  }
  assert(cpu->pc==0xda6eu);
  do {
   TheronV1GlyphTargetResult g=theron_v1_startup_glyph_loop_step(source,bus,cpu,&cycles);
   assert(g!=THERON_GLYPH_TARGET_INVALID && cycles); clock_cycles(clock,audio,cycles);
  } while(cpu->pc!=0xda6bu && cpu->pc!=0xda74u);
 }
 /* Execute the final PLX/DEX/BNE/RTS, without entering the gateway owner. */
 while(cpu->pc!=0x4628u) {
  assert(cpu->pc==0xda74u || cpu->pc==0xda75u || cpu->pc==0xda76u || cpu->pc==0xda78u);
  TheronV1GlyphTargetResult g=theron_v1_startup_glyph_row_step(source,bus,cpu,&cycles);
  assert(g!=THERON_GLYPH_TARGET_INVALID && cycles); clock_cycles(clock,audio,cycles);
 }
 assert(columns==47u && rows==5u && cpu->x==0);
}
static void transfer(const TheronV1GlyphTargetSource *source,
                     TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu,
                     uint8_t *ram,uint8_t *cd)
{
 Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
 TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
 TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
 uint8_t control=0;
 theron_v1_vdc_device_init(vdc);
 assert(theron_v1_vdc_display_frame_begin(&display,vdc));
 assert(theron_v1_adpcm_schedule_init(&audio,44100));
 assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
 assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
 TheronV1NativeLoadedTia tia={0};
 unsigned code=5u*8192u+(0xda89u&8191u);
 cd[code]^=1;
 assert(!theron_v1_startup_glyph_tia_begin(&tia,source,bus,cpu,3));
 cd[code]^=1;
 unsigned saved=0x100u|(uint8_t)(cpu->sp+3u);
 ram[saved]^=1;
 assert(!theron_v1_startup_glyph_tia_begin(&tia,source,bus,cpu,3));
 ram[saved]^=1;
 assert(!theron_v1_startup_glyph_tia_begin(&tia,source,bus,cpu,4));
 assert(theron_v1_startup_glyph_tia_begin(&tia,source,bus,cpu,3));
 TheronV1ColdCpu before=*cpu;
 cd[code]^=1;
 assert(theron_v1_native_loaded_tia_step(&tia,bus,cpu,&clock,10)==THERON_NATIVE_TIA_ERROR);
 assert(line.master.elapsed_master==0); cd[code]^=1;
 TheronV1NativeTiaResult r; unsigned steps=0;
 do {
  r=theron_v1_native_loaded_tia_step(&tia,bus,cpu,&clock,10);
  assert(r!=THERON_NATIVE_TIA_ERROR && r!=THERON_NATIVE_TIA_FRAME && ++steps<100);
 } while(r==THERON_NATIVE_TIA_STEP);
 assert(r==THERON_NATIVE_TIA_DONE && !tia.active && cpu->pc==0xda90);
 assert(cpu->sp==before.sp && cpu->a==before.a && cpu->x==before.x &&
        cpu->y==before.y && cpu->p==before.p);
 assert(line.master.elapsed_master==(17u+6u*40u)*3u);
 assert(ram[0x5a2]==cd[0x11d+38] && ram[0x5a3]==cd[0x11d+39]);
 assert(cd[5u*8192u+(0xda90u&8191u)]==0xaa);
 /* Instruction-by-instruction expectations from the authenticated US
  * $DA90 caller. Its BSR enters the VDC helper with the real return. */
 static const uint16_t pcs[]={0xda90,0xda91,0xda92,0xda95,0xda97,
                               0xda98,0xda9b,0xda9c,0xda9e,0xda9f};
 static const uint8_t ns[]={2,2,5,2,3,5,4,2,2,8};
 static const uint8_t as[]={0,0,0,0x40,0x40,0,0,0x65,0x65,0x65};
 static const uint8_t xs[]={0,0,0,0,0,0,0x40,0x40,0x40,0x40};
 static const uint8_t ps[]={3,2,2,0,0,2,0,0,0,0};
 uint8_t sp=cpu->sp;
 cd[code+7]^=1;
 unsigned cycles=0;
 assert(theron_v1_startup_glyph_post_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_INVALID);
 cd[code+7]^=1;
 unsigned total=0;
 for(unsigned i=0;i<sizeof ns;i++) {
  assert(cpu->pc==pcs[i]);
  TheronV1GlyphTargetResult g=theron_v1_startup_glyph_post_step(source,bus,cpu,&cycles);
  assert(g==(i+1u==sizeof ns?THERON_GLYPH_TARGET_HANDOFF:THERON_GLYPH_TARGET_STEP));
  assert(cycles==ns[i] && cpu->a==as[i] && cpu->x==xs[i] && cpu->p==ps[i]);
  assert(cpu->y==(i<8?before.y:0x65));
  total+=cycles;
 }
 assert(total==35 && cpu->pc==0xdaac && cpu->sp==(uint8_t)(sp-2u));
 assert(ram[0x100u|(uint8_t)(sp-1u)]==0xa0 && ram[0x100u|sp]==0xda);
 /* The helper reads actual VDC VRR bytes into main RAM. Seed the
  * reference VRAM from authenticated track bytes. */
 memcpy(vdc->vram+2u*0x6540u,cd+0x11du,0xa0u);
 bus->storage.read_other=vdc_read; bus->storage.write_other=vdc_write;
 bus->storage.other_context=&display;
 static const uint16_t vp[]={0xdaac,0xdaad,0xdaaf,0xdab2,0xdab5};
 static const uint8_t vn[]={2,4,6,6,4};
 for(unsigned i=0;i<sizeof vn;i++) {
  assert(cpu->pc==vp[i]);
  TheronV1GlyphTargetResult g=theron_v1_startup_glyph_vdc_step(source,bus,cpu,&cycles);
  assert(g==(i+1u==sizeof vn?THERON_GLYPH_TARGET_HANDOFF:THERON_GLYPH_TARGET_STEP));
  assert(cycles==vn[i] && (cpu->p&4u));
  uint64_t used=0;
  assert(theron_v1_host_audio_clock_advance(&clock,cycles*3u,10,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
  assert(used==cycles*3u);
 }
 assert(cpu->pc==0xdab7 && vdc->ports.selected==2 && vdc->ports.registers[1]==0x6540);
 assert(theron_v1_startup_glyph_vdc_tai_begin(&tia,source,bus,cpu,3));
 unsigned tai_steps=0;
 do {
  r=theron_v1_native_loaded_tia_step(&tia,bus,cpu,&clock,10);
  assert(r!=THERON_NATIVE_TIA_ERROR && r!=THERON_NATIVE_TIA_FRAME && ++tai_steps<400);
 } while(r==THERON_NATIVE_TIA_STEP);
 assert(r==THERON_NATIVE_TIA_DONE && cpu->pc==0xdabe && cpu->sp==(uint8_t)(sp-2u));
 assert(!memcmp(ram+0x500,cd+0x11d,0xa0));
 assert(vdc->ports.registers[1]==0x6590);
 assert(theron_v1_startup_glyph_vdc_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_HANDOFF);
 assert(cycles==2 && cpu->pc==0xdabf && !(cpu->p&4u));
 uint64_t used=0;
 assert(theron_v1_host_audio_clock_advance(&clock,cycles*3u,10,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
 assert(line.master.elapsed_master==(17u+6u*40u+22u+17u+7u*0xa0u+2u)*3u);
 /* Independently interpret only the authenticated TII operands as a
  * reference for the twenty bounded RAM transfers. */
 uint8_t expected[0xc0]; memcpy(expected,ram+0x500,sizeof expected);
 for(unsigned i=0;i<20;i++) {
  uint16_t pc=(uint16_t)(0xdabfu+7u*i);
  assert(cpu->pc==pc);
  unsigned off=5u*8192u+(pc&8191u);
  assert(cd[off]==0x73 && cd[off+2]==0x25 && cd[off+4]==0x25 &&
         cd[off+5]==2 && cd[off+6]==0);
  unsigned src=cd[off+1],dst=cd[off+3];
  assert(src+1<sizeof expected && dst+1<sizeof expected);
  expected[dst]=expected[src]; expected[dst+1]=expected[src+1];
  cd[off+1]^=1;
  assert(!theron_v1_startup_glyph_tile_transfer_begin(&tia,source,bus,cpu,3));
  cd[off+1]^=1;
  assert(theron_v1_startup_glyph_tile_transfer_begin(&tia,source,bus,cpu,3));
  do {
   r=theron_v1_native_loaded_tia_step(&tia,bus,cpu,&clock,10);
   assert(r!=THERON_NATIVE_TIA_ERROR && r!=THERON_NATIVE_TIA_FRAME);
  } while(r==THERON_NATIVE_TIA_STEP);
  assert(r==THERON_NATIVE_TIA_DONE && cpu->pc==(uint16_t)(pc+7u));
  assert(!memcmp(expected,ram+0x500,sizeof expected));
 }
 assert(cpu->pc==0xdb4b);
 static const uint16_t tp[]={0xdb4b,0xdb4c,0xdb4e,0xdb51,0xdb54};
 static const uint8_t tn[]={2,4,6,6,4};
 for(unsigned i=0;i<sizeof tn;i++) {
  assert(cpu->pc==tp[i]);
  TheronV1GlyphTargetResult g=theron_v1_startup_glyph_tile_step(source,bus,cpu,&cycles);
  assert(g==(i+1u==sizeof tn?THERON_GLYPH_TARGET_HANDOFF:THERON_GLYPH_TARGET_STEP));
  assert(cycles==tn[i] && (cpu->p&4u));
  assert(theron_v1_host_audio_clock_advance(&clock,cycles*3u,10,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
 }
 assert(cpu->pc==0xdb56 && theron_v1_startup_glyph_tile_transfer_begin(&tia,source,bus,cpu,3));
 do {
  r=theron_v1_native_loaded_tia_step(&tia,bus,cpu,&clock,10);
  assert(r!=THERON_NATIVE_TIA_ERROR && r!=THERON_NATIVE_TIA_FRAME);
 } while(r==THERON_NATIVE_TIA_STEP);
 assert(r==THERON_NATIVE_TIA_DONE && cpu->pc==0xdb5d);
 assert(!memcmp(vdc->vram+2u*0x6540u,ram+0x502,0xa0u));
 assert(theron_v1_startup_glyph_tile_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_STEP);
 assert(cpu->pc==0xdb5e && cycles==2 && !(cpu->p&4u));
 assert(theron_v1_startup_glyph_tile_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_STEP);
 assert(cpu->pc==0xdaa1 && cycles==7 && cpu->sp==sp);
 assert(theron_v1_startup_glyph_tile_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_HANDOFF);
 assert(cpu->pc==0xdaa3 && cycles==8 && cpu->sp==(uint8_t)(sp-2u));
 assert(ram[0x100u|(uint8_t)(sp-1u)]==0xa2 && ram[0x100u|sp]==0xda);
 assert(theron_v1_host_audio_clock_advance(&clock,(2u+7u+8u)*3u,10,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
 assert(line.master.elapsed_master==(17u+6u*40u+22u+17u+7u*0xa0u+2u+
         20u*29u+22u+17u+7u*0xa0u+17u)*3u);
 /* $DAA3 is the second call's arithmetic, with the original
  * $DAA2 frame still below it. Compare each native instruction. */
 static const uint16_t ap[]={0xdaa3,0xdaa4,0xdaa5,0xdaa7,0xdaa8,0xdaa9,0xdaab};
 static const uint8_t aa[]={0x40,0x40,0xc0,0xc0,0x65,0x62,0x62};
 static const uint8_t ax[]={0x40,0x40,0x40,0xc0,0xc0,0xc0,0xc0};
 static const uint8_t ay[]={0x65,0x65,0x65,0x65,0x65,0x65,0x62};
 static const uint8_t af[]={0,1,0xc0,0xc0,0x40,1,1};
 unsigned adj_code=5u*8192u+(0xdaa3u&8191u);
 cd[adj_code]^=1;
 assert(theron_v1_startup_glyph_adjust_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_INVALID);
 cd[adj_code]^=1;
 for(unsigned i=0;i<sizeof af;i++) {
  assert(cpu->pc==ap[i]);
  TheronV1GlyphTargetResult g=theron_v1_startup_glyph_adjust_step(source,bus,cpu,&cycles);
  assert(g==(i+1u==sizeof af?THERON_GLYPH_TARGET_HANDOFF:THERON_GLYPH_TARGET_STEP));
  assert(cycles==2 && cpu->a==aa[i] && cpu->x==ax[i] && cpu->y==ay[i] && cpu->p==af[i]);
  assert(cpu->sp==(uint8_t)(sp-2u));
  assert(theron_v1_host_audio_clock_advance(&clock,cycles*3u,10,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
 }
 assert(cpu->pc==0xdaac);
 /* The second BSR uses a different return frame and adjusted
  * coordinates, then executes the same VDC and tile bodies. */
 assert(cpu->pc==0xdaac && cpu->a==0x62 && cpu->x==0xc0 && cpu->y==0x62);
 unsigned frame_lo=0x100u|(uint8_t)(cpu->sp+1u);
 ram[frame_lo]^=2;
 assert(theron_v1_startup_glyph_vdc_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_INVALID);
 ram[frame_lo]^=2;
 memcpy(vdc->vram+2u*0x62c0u,cd+0x200,0xa0u);
 for(unsigned i=0;i<sizeof vn;i++) {
  assert(cpu->pc==vp[i]);
  TheronV1GlyphTargetResult g=theron_v1_startup_glyph_vdc_step(source,bus,cpu,&cycles);
  assert(g==(i+1u==sizeof vn?THERON_GLYPH_TARGET_HANDOFF:THERON_GLYPH_TARGET_STEP));
  assert(cycles==vn[i]);
  assert(theron_v1_host_audio_clock_advance(&clock,cycles*3u,10,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
 }
 assert(vdc->ports.registers[1]==0x62c0u);
 assert(theron_v1_startup_glyph_vdc_tai_begin(&tia,source,bus,cpu,3));
 do { r=theron_v1_native_loaded_tia_step(&tia,bus,cpu,&clock,10);
      assert(r!=THERON_NATIVE_TIA_ERROR && r!=THERON_NATIVE_TIA_FRAME);
 } while(r==THERON_NATIVE_TIA_STEP);
 assert(cpu->pc==0xdabe && !memcmp(ram+0x500,cd+0x200,0xa0));
 assert(theron_v1_startup_glyph_vdc_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_HANDOFF);
 assert(cycles==2 && cpu->pc==0xdabf);
 assert(theron_v1_host_audio_clock_advance(&clock,6,10,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
 memcpy(expected,ram+0x500,sizeof expected);
 for(unsigned i=0;i<20;i++) {
  uint16_t pc=(uint16_t)(0xdabfu+7u*i);
  assert(cpu->pc==pc);
  unsigned off=5u*8192u+(pc&8191u),src=cd[off+1],dst=cd[off+3];
  expected[dst]=expected[src]; expected[dst+1]=expected[src+1];
  assert(theron_v1_startup_glyph_tile_transfer_begin(&tia,source,bus,cpu,3));
  do { r=theron_v1_native_loaded_tia_step(&tia,bus,cpu,&clock,10);
       assert(r!=THERON_NATIVE_TIA_ERROR && r!=THERON_NATIVE_TIA_FRAME);
  } while(r==THERON_NATIVE_TIA_STEP);
  assert(cpu->pc==(uint16_t)(pc+7u) && !memcmp(expected,ram+0x500,sizeof expected));
 }
 for(unsigned i=0;i<sizeof tn;i++) {
  assert(cpu->pc==tp[i]);
  TheronV1GlyphTargetResult g=theron_v1_startup_glyph_tile_step(source,bus,cpu,&cycles);
  assert(g==(i+1u==sizeof tn?THERON_GLYPH_TARGET_HANDOFF:THERON_GLYPH_TARGET_STEP));
  assert(cycles==tn[i]);
  assert(theron_v1_host_audio_clock_advance(&clock,cycles*3u,10,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
 }
 assert(cpu->pc==0xdb56 && theron_v1_startup_glyph_tile_transfer_begin(&tia,source,bus,cpu,3));
 do { r=theron_v1_native_loaded_tia_step(&tia,bus,cpu,&clock,10);
      assert(r!=THERON_NATIVE_TIA_ERROR && r!=THERON_NATIVE_TIA_FRAME);
 } while(r==THERON_NATIVE_TIA_STEP);
 assert(cpu->pc==0xdb5d && !memcmp(vdc->vram+2u*0x62c0u,ram+0x502,0xa0));
 assert(theron_v1_startup_glyph_tile_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_STEP && cycles==2);
 assert(theron_v1_startup_glyph_tile_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_HANDOFF && cycles==7);
 assert(cpu->pc==0xdaa3 && cpu->sp==sp);
 assert(theron_v1_host_audio_clock_advance(&clock,9u*3u,10,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);

 /* The second RTS returns to the JSR at $DAA1, whose RTS falls
  * through to the same VDC body a third time without a new frame. */
 assert(cpu->pc==0xdaa3 && cpu->sp==sp);
 assert(theron_v1_startup_glyph_adjust_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_STEP);
 assert(cpu->pc==0xdaa4 && cpu->a==0xc0);
 assert(theron_v1_host_audio_clock_advance(&clock,cycles*3u,10,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
 for(unsigned i=1;i<sizeof af;i++) {
  TheronV1GlyphTargetResult g=theron_v1_startup_glyph_adjust_step(source,bus,cpu,&cycles);
  assert(g==(i+1u==sizeof af?THERON_GLYPH_TARGET_HANDOFF:THERON_GLYPH_TARGET_STEP));
  assert(cycles==2 && theron_v1_host_audio_clock_advance(&clock,cycles*3u,10,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
 }
 assert(cpu->pc==0xdaac && cpu->a==0x60 && cpu->x==0x40 && cpu->y==0x60 && cpu->p==1);
 memcpy(vdc->vram+2u*0x6040u,cd+0x300,0xa0u);
 for(unsigned i=0;i<sizeof vn;i++) {
  assert(cpu->pc==vp[i]);
  TheronV1GlyphTargetResult g=theron_v1_startup_glyph_vdc_step(source,bus,cpu,&cycles);
  assert(g==(i+1u==sizeof vn?THERON_GLYPH_TARGET_HANDOFF:THERON_GLYPH_TARGET_STEP));
  assert(cycles==vn[i] && theron_v1_host_audio_clock_advance(&clock,cycles*3u,10,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
 }
 assert(theron_v1_startup_glyph_vdc_tai_begin(&tia,source,bus,cpu,3));
 do { r=theron_v1_native_loaded_tia_step(&tia,bus,cpu,&clock,10);
      assert(r!=THERON_NATIVE_TIA_ERROR && r!=THERON_NATIVE_TIA_FRAME);
 } while(r==THERON_NATIVE_TIA_STEP);
 assert(cpu->pc==0xdabe && !memcmp(ram+0x500,cd+0x300,0xa0));
 assert(theron_v1_startup_glyph_vdc_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_HANDOFF);
 assert(theron_v1_host_audio_clock_advance(&clock,cycles*3u,10,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
 memcpy(expected,ram+0x500,sizeof expected);
 for(unsigned i=0;i<20;i++) {
  uint16_t pc=(uint16_t)(0xdabfu+7u*i);
  assert(cpu->pc==pc);
  unsigned off=5u*8192u+(pc&8191u),src=cd[off+1],dst=cd[off+3];
  expected[dst]=expected[src]; expected[dst+1]=expected[src+1];
  assert(theron_v1_startup_glyph_tile_transfer_begin(&tia,source,bus,cpu,3));
  do { r=theron_v1_native_loaded_tia_step(&tia,bus,cpu,&clock,10);
       assert(r!=THERON_NATIVE_TIA_ERROR && r!=THERON_NATIVE_TIA_FRAME);
  } while(r==THERON_NATIVE_TIA_STEP);
  assert(cpu->pc==(uint16_t)(pc+7u) && !memcmp(expected,ram+0x500,sizeof expected));
 }
 for(unsigned i=0;i<sizeof tn;i++) {
  assert(cpu->pc==tp[i]);
  TheronV1GlyphTargetResult g=theron_v1_startup_glyph_tile_step(source,bus,cpu,&cycles);
  assert(g==(i+1u==sizeof tn?THERON_GLYPH_TARGET_HANDOFF:THERON_GLYPH_TARGET_STEP));
  assert(cycles==tn[i] && theron_v1_host_audio_clock_advance(&clock,cycles*3u,10,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
 }
 assert(cpu->pc==0xdb56 && theron_v1_startup_glyph_tile_transfer_begin(&tia,source,bus,cpu,3));
 do { r=theron_v1_native_loaded_tia_step(&tia,bus,cpu,&clock,10);
      assert(r!=THERON_NATIVE_TIA_ERROR && r!=THERON_NATIVE_TIA_FRAME);
 } while(r==THERON_NATIVE_TIA_STEP);
 assert(cpu->pc==0xdb5d && !memcmp(vdc->vram+2u*0x6040u,ram+0x502,0xa0));
 assert(theron_v1_startup_glyph_tile_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_STEP);
 assert(theron_v1_startup_glyph_tile_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_HANDOFF);
 assert(cpu->pc==0xda6e && cpu->sp==(uint8_t)(sp+2u));
 assert(theron_v1_host_audio_clock_advance(&clock,9u*3u,10,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
 static const uint16_t lp[]={0xda6e,0xda6f,0xda70,0xda72};
 static const uint8_t ln[]={4,2,2,4},la[]={0,1,1,1},lf[]={3,1,0x80,0x80};
 unsigned loop_code=5u*8192u+(0xda6eu&8191u);
 cd[loop_code]^=1;
 assert(theron_v1_startup_glyph_loop_step(source,bus,cpu,&cycles)==THERON_GLYPH_TARGET_INVALID);
 cd[loop_code]^=1;
 for(unsigned i=0;i<sizeof ln;i++) {
  assert(cpu->pc==lp[i]);
  TheronV1GlyphTargetResult g=theron_v1_startup_glyph_loop_step(source,bus,cpu,&cycles);
  assert(g==(i+1u==sizeof ln?THERON_GLYPH_TARGET_HANDOFF:THERON_GLYPH_TARGET_STEP));
  assert(cycles==ln[i] && cpu->a==la[i] && cpu->p==lf[i]);
  assert(theron_v1_host_audio_clock_advance(&clock,cycles*3u,10,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
 }
 assert(cpu->pc==0xda6b && cpu->sp==(uint8_t)(sp+3u));
 finish_glyph_columns(source,bus,cpu,ram,cd,vdc,&clock,&audio);
 bus->storage.read_other=NULL; bus->storage.write_other=NULL; bus->storage.other_context=NULL;

 free(vdc);
}
static uint8_t mapped_read(void *ctx,uint16_t address)
{
 uint8_t v=0;
 assert(theron_v1_scene_cold_bus_read(ctx,address,&v)); return v;
}
static void mapped_write(void *ctx,uint16_t address,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(ctx,address,v)); }
static void selected_caller(TheronV1SceneColdMappedBus *bus,uint8_t *ram,
 uint8_t *cd,bool jp,const TheronV1StartupFarSource *far)
{
 uint16_t base=jp?0xce19u:0xce2cu;
 TheronV1ColdCpu c={base,0,0,0,0,0xf2};
 unsigned cycles=0,steps=0,decoders=0;
 uint8_t old=bus->mpr[6]; bus->mpr[6]=0x6a;
 unsigned code=2u*8192u+(base&8191u);
 cd[code]^=1;
 assert(!theron_v1_startup_selected_caller_step(bus,&c,jp,&cycles));
 cd[code]^=1;
 unsigned frame=0x1fbu; ram[frame]^=1;
 assert(!theron_v1_startup_selected_caller_step(bus,&c,jp,&cycles)); ram[frame]^=1;
 for(unsigned nonzero=0;nonzero<2;nonzero++) {
  c=(TheronV1ColdCpu){base,0,0,0,0,0xf2}; steps=0; decoders=0;
  ram[0xba]=2; ram[jp?0xefb:0xefc]=(uint8_t)nonzero;
  while(c.pc!=base+21u && c.pc!=base+60u && steps++<20000u) {
   if(c.pc==(jp?0xce6cu:0xce7fu)) ++decoders;
   if(!theron_v1_startup_selected_caller_step(bus,&c,jp,&cycles)) {
    fprintf(stderr,"selected caller failed pc=%04x sp=%02x mpr3=%02x steps=%u\n",
        c.pc,c.sp,bus->mpr[3],steps); abort();
   }
   assert(cycles);
  }
  assert(steps<20000 && c.sp==0xf2 && c.pc==base+(nonzero?60u:21u) &&
         decoders==2 && bus->mpr[3]==0x6b);
  uint16_t start=jp?0xce2eu:0xce41u, empty=jp?0xce55u:0xce68u;
  uint16_t op1=jp?0xce46u:0xce59u, op2=jp?0xce4du:0xce60u;
  uint8_t expected=0, actual=0;
  assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)((jp?0x4f3cu:0x4f41u)+c.x),&expected));
  cd[2u*8192u+((nonzero?empty:start)&8191u)]^=1;
  assert(!theron_v1_startup_selected_slot_step(bus,&c,jp,&cycles));
  cd[2u*8192u+((nonzero?empty:start)&8191u)]^=1;
  unsigned count=0,total=0;
  while(c.pc!=(nonzero?empty+2u:start+11u)) {
   assert(++count<=4 && theron_v1_startup_selected_slot_step(bus,&c,jp,&cycles));
   total+=cycles;
  }
  assert(c.sp==0xf2 && total==(nonzero?2u:19u));
  unsigned callcycles=0;
  if(nonzero) {
   assert(c.a==0x5b);
   uint8_t x=c.x, a=c.a, old=0;
   uint16_t bitaddr=(uint16_t)((jp?0x296fu:0x2970u)+x);
   assert(theron_v1_scene_cold_bus_read(bus,bitaddr,&old));
   for(unsigned i=0;i<4;i++) {
    assert(theron_v1_startup_selected_slot_step(bus,&c,jp,&cycles));
    callcycles+=cycles;
   }
   uint8_t actualbit=0;
   assert(c.pc==empty+5u && c.sp==0xf2 && callcycles==24u);
   assert(theron_v1_scene_cold_bus_read(bus,bitaddr,&actualbit) &&
          actualbit==(uint8_t)(old|a));
   for(unsigned i=0;i<2;i++)
    assert(theron_v1_startup_selected_slot_step(bus,&c,jp,&cycles) && cycles==7);
   assert(c.pc==(jp?0x453au:0x4540u) && c.sp==0xeeu);
   assert(sc_word(bus,0xef,(uint16_t)((jp?0xd9fbu:0xda0eu)+2u)));
   unsigned k=0;
   while(c.pc!=(jp?0xd9ffu:0xda12u)) {
    assert(++k<100 && theron_v1_native_game_command_helper_step(bus,&c,jp,&cycles));
    assert(cycles);
   }
   assert(c.sp==0xeeu && sc_word(bus,0xef,jp?0x4577u:0x457du));
   uint8_t expected=0;
   assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)((jp?0x296fu:0x2970u)+c.x),&expected));
   /* Exercise the alternate RTS with an index whose original table
    * byte is zero, then restore the live caller's register and RAM. */
   TheronV1ColdCpu saved=c;
   uint8_t old_b9=ram[0xb9],old_bb=ram[0xbb],zero=1;
   unsigned zi=0;
   for(;zi<256u && zero;zi++)
    assert(theron_v1_scene_cold_bus_read(bus,
        (uint16_t)((jp?0x296fu:0x2970u)+zi),&zero));
   assert(!zero); c.x=(uint8_t)(zi-1u);
   for(unsigned j=0;j<5;j++)
    assert(theron_v1_startup_selected_empty_step(bus,&c,jp,&cycles));
   assert(c.pc==(jp?0xda0au:0xda1du) && c.a==0);
   assert(theron_v1_startup_selected_empty_step(bus,&c,jp,&cycles) && cycles==7);
   assert(c.pc==(jp?0x4578u:0x457eu) && c.sp==0xf0u);
   c=saved; ram[0xb9]=old_b9; ram[0xbb]=old_bb;
   for(unsigned j=0;j<5;j++)
    assert(theron_v1_startup_selected_empty_step(bus,&c,jp,&cycles));
   assert(c.pc==(jp?0xda0bu:0xda1eu) && c.a==expected && c.sp==0xeeu);
   assert(theron_v1_startup_selected_empty_step(bus,&c,jp,&cycles) && cycles==7);
   assert(c.pc==(jp?0x5b97u:0x5b99u) && c.sp==0xecu);

  } else {
   assert(c.a==2);
   assert(theron_v1_startup_selected_slot_step(bus,&c,jp,&cycles) && cycles==7);
   assert(c.pc==(jp?0x5d97u:0x5d99u) && c.sp==0xf0u);
   assert(sc_word(bus,0xf1,jp?0xce3bu:0xce4eu));
   assert(theron_v1_scene_cold_bus_read(bus,op1,&actual) && actual==expected);
   assert(theron_v1_scene_cold_bus_read(bus,op2,&actual) && actual==expected);
   TheronV1SystemIrq1Cpu fc={.core={c.pc,c.p,c.sp},.a=c.a,.x=c.x,.y=c.y};
   TheronV1HostCpuIrqBus io={.context=bus,.read=mapped_read,.peek=mapped_read,
                             .write=mapped_write};
   TheronV1StartupFarEntry state={0};
   assert(theron_v1_startup_far_entry_step(far,&state,&fc,bus->mpr,&io)==THERON_START_FAR_STEP);
   assert(fc.core.pc==(jp?0x45ddu:0x45e3u) && fc.core.sp==0xeeu);
   unsigned count=0;
   TheronV1StartupFarResult fr;
   do {
    fr=theron_v1_startup_far_entry_step(far,&state,&fc,bus->mpr,&io);
    assert(fr!=THERON_START_FAR_INVALID && ++count<100);
   } while(fr==THERON_START_FAR_STEP);
   assert(fc.core.pc==0xddb3u && fc.core.sp==0xebu && bus->mpr[6]==0x6eu);
   TheronV1ColdCpu dc={fc.core.pc,fc.a,fc.x,fc.y,fc.core.p,fc.core.sp};
   do {
    TheronV1StartupDdb3Result dr=theron_v1_startup_ddb3_step(bus,&dc,&cycles,jp);
    assert(dr!=THERON_DDB3_INVALID && cycles && ++count<20000);
   } while(dc.pc!=(jp?0x4622u:0x4628u));
   assert(dc.sp==0xedu);
   fc=(TheronV1SystemIrq1Cpu){.core={dc.pc,dc.p,dc.sp},.a=dc.a,.x=dc.x,.y=dc.y};
   for(unsigned i=0;i<5;i++) {
    TheronV1StartupFarReturn rr=theron_v1_startup_far_return_step(
        far,0x6a,&fc,bus->mpr,&io);
    assert(rr==(i==4?THERON_START_FRET_CALLER:THERON_START_FRET_STEP));
   }
   assert(fc.core.pc==(jp?0x5d9cu:0x5d9eu) && fc.core.sp==0xf0u && bus->mpr[6]==0x6au);
   dc=(TheronV1ColdCpu){fc.core.pc,fc.a,fc.x,fc.y,fc.core.p,fc.core.sp};
   assert(theron_v1_startup_selected_slot_step(bus,&dc,jp,&cycles) && cycles==7);
   assert(dc.pc==(jp?0xce3cu:0xce4fu) && dc.sp==0xf2u);
   TheronV1NativeLoadedTia tia={0};
   assert(theron_v1_startup_selected_slot_tii(&tia,bus,&dc,jp,3));
   uint8_t lo,hi;
   assert(theron_v1_scene_cold_bus_read(bus,0x208a,&lo));
   assert(theron_v1_scene_cold_bus_read(bus,0x208b,&hi));
   Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
   TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
   TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0}; uint8_t control=0;
   theron_v1_vdc_device_init(vdc);
   assert(theron_v1_vdc_display_frame_begin(&display,vdc));
   assert(theron_v1_adpcm_schedule_init(&audio,44100));
   assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
   assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
   finish_transfer(&tia,bus,&dc,&clock,&audio);
   assert(line.master.elapsed_master==29u*3u && dc.pc==(jp?0xce43u:0xce56u));
   uint8_t v;
   assert(theron_v1_scene_cold_bus_read(bus,jp?0xce48u:0xce5bu,&v) && v==lo);
   assert(theron_v1_scene_cold_bus_read(bus,jp?0xce49u:0xce5cu,&v) && v==hi);
   assert(theron_v1_startup_selected_slot_next(bus,&dc,jp,&cycles) && cycles==7);
   assert(dc.pc==(jp?0x5defu:0x5dfbu) && dc.sp==0xf0u);
   unsigned mc=0, helper_count=0;
   while(dc.pc!=(jp?0x44fbu:0x4501u)) {
    uint16_t pc=dc.pc;
    if(pc==(jp?0x5981u:0x5983u)) ++helper_count;
    if(!mc) {
     unsigned loc=((jp?0x5defu:0x5dfbu)&8191u);
     cd[loc]^=1;
     assert(!theron_v1_startup_selected_map_step(bus,&dc,jp,&cycles));
     cd[loc]^=1;
    }
    assert(++mc<100 && theron_v1_startup_selected_map_step(bus,&dc,jp,&cycles));
    assert(cycles);
   }
   assert(helper_count==1 && dc.sp==0xed && bus->mpr[6]==0x6a);
   assert(sc_word(bus,0xee,jp?0x5e04u:0x5e10u));
   uint8_t ml,mh;
   assert(theron_v1_scene_cold_bus_read(bus,0x2001,&ml));
   assert(theron_v1_scene_cold_bus_read(bus,0x2002,&mh));
   assert((uint16_t)(ml|((unsigned)mh<<8))==(jp?0xce45u:0xce58u));
   uint8_t old5=bus->mpr[5],old4=bus->mpr[4],base;
   assert(theron_v1_scene_cold_bus_read(bus,0x2000,&base));
   unsigned ticks=0;
   while(dc.pc!=(jp?0xa418u:0xa299u)) {
    assert(++ticks<30);
    assert(theron_v1_startup_selected_map_finish(bus,&dc,jp,&cycles) && cycles);
   }
   assert(dc.sp==0xec && bus->mpr[5]==(uint8_t)(base+9u));
   assert(sc_word(bus,0xedu,jp?0x5e0eu:0x5e1au));
   uint8_t saved;
   assert(theron_v1_scene_cold_bus_read(bus,0x21efu,&saved) && saved==old4);
   assert(theron_v1_scene_cold_bus_read(bus,0x21f0u,&saved) && saved==old5);
   unsigned glyph_ticks=0,helper_ticks=0;
   while(dc.pc!=(jp?0x5e0fu:0x5e1bu)) {
    if(dc.pc==(jp?0xa407u:0xa283u)) ++helper_ticks;
    assert(++glyph_ticks<500 && theron_v1_collision_glyph_address_step(
        bus,&dc,&cycles,jp,0xecu) && cycles);
   }
   assert(glyph_ticks>20 && (jp || helper_ticks) && dc.sp==0xeeu &&
          bus->mpr[5]==(uint8_t)(base+9u));
   unsigned tail_ticks=0;
   cd[(jp?0x5e0fu:0x5e1bu)&8191u]^=1;
   assert(!theron_v1_startup_selected_surface_return(bus,&dc,jp,&cycles));
   cd[(jp?0x5e0fu:0x5e1bu)&8191u]^=1;
   while(dc.pc!=(jp?0xa48cu:0xa2feu)) {
    assert(++tail_ticks<10 && theron_v1_startup_selected_surface_return(
        bus,&dc,jp,&cycles) && cycles);
   }
   assert(tail_ticks==(jp?6u:1u) && dc.sp==0xecu);
   assert(sc_word(bus,0xedu,jp?0x5e1bu:0x5e1du));
   if(jp) {
    uint8_t v;
    assert(theron_v1_scene_cold_bus_read(bus,0x20a0,&v) && v==0x10);
    assert(theron_v1_scene_cold_bus_read(bus,0x209f,&v) && v==0x14);
    assert(theron_v1_scene_cold_bus_read(bus,0x20a3,&v) && (v&1u));
   }
   unsigned target_code=((unsigned)bus->mpr[5]-0x68u)*8192u+
                        ((jp?0xa48cu:0xa2feu)&8191u);
   cd[target_code]^=1;
   assert(!theron_v1_startup_selected_surface_step(bus,&dc,jp,&cycles));
   cd[target_code]^=1;
   ram[0x1edu]^=1;
   assert(!theron_v1_startup_selected_surface_step(bus,&dc,jp,&cycles));
   ram[0x1edu]^=1;
   unsigned surface_ticks=0;
   while(dc.pc!=(jp?0xa4a8u:0x5e1eu) &&
         !(jp && (dc.pc==0xa4b1u || dc.pc==0xa4b5u))) {
    assert(++surface_ticks<20 && theron_v1_startup_selected_surface_step(
        bus,&dc,jp,&cycles) && cycles);
   }
   assert(surface_ticks>=4u);
   if(jp) assert(dc.sp==(dc.pc==0xa4a8u?0xebu:0xecu));
   else assert(dc.sp==0xeeu && dc.y==4u);
   if(jp) {
    /* Exercise the authentic list decoder's zero, ten and signed entries. */
    const uint8_t values[]={0,10,1,0x80};
    const uint16_t exits[]={0xa4b1,0xa4b5,0xa4a8,0xa4a8};
    for(unsigned j=0;j<sizeof values;j++) {
     TheronV1ColdCpu probe=dc;
     probe.pc=0xa497; probe.sp=0xec; probe.y=0;
     ram[0x99]=0x80; ram[0x9a]=0x20; ram[0x80]=values[j];
     unsigned limit=0;
     while(probe.pc!=exits[j]) {
      assert(++limit<12 && theron_v1_startup_selected_surface_step(
          bus,&probe,true,&cycles) && cycles);
     }
     assert(probe.sp==(exits[j]==0xa4a8?0xebu:0xecu));
    }
   }
   if(jp) {
    const uint16_t entries[]={0xa4a8,0xa4b1,0xa4b5};
    const uint16_t exits[]={0xa120,0x5e1c,0xa415};
    for(unsigned j=0;j<3;j++) {
     TheronV1ColdCpu probe=dc; probe.pc=entries[j]; probe.sp=j==0?0xeb:0xec;
     word(ram,0xec,1,0x5e1b);
     unsigned limit=0;
     while(probe.pc!=exits[j]) {
      assert(++limit<4 && theron_v1_startup_selected_list_step(
          bus,&probe,true,&cycles) && cycles);
     }
     assert(probe.sp==(j==1?0xee:0xe9));
    }
   } else {
    for(unsigned j=0;j<2;j++) {
     TheronV1ColdCpu probe=dc;
     ram[0x99]=0x80; ram[0x9a]=0x20;
     ram[0x80]=j?0x41:0; ram[0x81]=0x20; ram[0x82]=0;
     unsigned limit=0;
     while(probe.pc!=0xa31bu && probe.pc!=0x5e84u) {
      assert(++limit<100 && theron_v1_startup_selected_list_step(
          bus,&probe,false,&cycles) && cycles);
     }
     assert(probe.pc==(j?0xa31bu:0x5e84u));
    }
   }
   {
    TheronV1ColdCpu probe=dc;
    Theron_V1_VdcDevice *list_vdc=calloc(1,sizeof *list_vdc); assert(list_vdc);
    TheronV1HostLineClock list_line={0}; TheronV1HostAudioClockBridge list_clock={0};
    TheronV1AdpcmSchedule list_audio={0}; TheronV1VdcDisplayClock list_display={0};
    uint8_t list_control=0;
    theron_v1_vdc_device_init(list_vdc);
    assert(theron_v1_vdc_display_frame_begin(&list_display,list_vdc));
    assert(theron_v1_adpcm_schedule_init(&list_audio,44100));
    assert(theron_v1_host_line_clock_bind(&list_line,&list_display,&list_control,0,0,scan,NULL));
    assert(theron_v1_host_audio_clock_bind(&list_clock,&list_line,&list_audio));
    word(ram,0xec,1,jp?0x5e1b:0x5e55);
    if(jp) {
     probe.pc=0xa4b5; probe.sp=0xec;
     assert(theron_v1_startup_selected_list_step(bus,&probe,true,&cycles));
     assert(theron_v1_startup_selected_list_step(bus,&probe,true,&cycles));
     assert(probe.pc==0xa415 && probe.sp==0xe9);
     unsigned limit=0;
     while(probe.pc!=0x45ddu) {
      assert(++limit<500);
      bool ok=probe.pc>=0x5de6u && probe.pc<=0x5de9u ?
       theron_v1_collision_glyph_mapper_step(bus,&probe,&cycles,true,0xe9) :
       theron_v1_collision_glyph_address_step(bus,&probe,&cycles,true,0xe9);
      assert(ok && cycles);
     }
     probe.pc=0xa4a8; probe.sp=0xeb;
     assert(theron_v1_startup_selected_list_step(bus,&probe,true,&cycles));
     assert(probe.pc==0xa120 && probe.sp==0xe9);
     ram[7]=0; ram[0x9f]=1;
     unsigned ticks=0;
     while(probe.pc!=0xa135u) {
      assert(++ticks<20 && sc_glyph_wrapper(bus,&probe,true,&cycles) && cycles);
     }
     TheronV1NativeLoadedTia transfer_state={0};
     assert(sc_glyph_wrapper_tii(&transfer_state,bus,&probe,true,3));
     assert(transfer_state.len==2 && transfer_state.mode==3);
     ram[0x93]=0x12; ram[0x94]=0x34;
     finish_transfer(&transfer_state,bus,&probe,&list_clock,&list_audio);
     assert(probe.pc==0xa13c && ram[0x95]==0x12 && ram[0x96]==0x34);
     while(probe.pc!=0xa144u)
      if(!sc_glyph_wrapper(bus,&probe,true,&cycles)) {
       fprintf(stderr,"wrapper pc=%04x sp=%02x parent=%d raw=%d outer=%d\n",
        probe.pc,probe.sp,sc_glyph_parent(bus,true),sc_word(bus,0xea,0xa4aa),
        sc_word(bus,0xed,0x5e1b)); abort();
      }
    } else {
     probe.pc=0xa31b; probe.sp=0xec;
     ram[0x99]=0x80; ram[0x9a]=0x20; ram[0x80]=0x41;
     unsigned ticks=0;
     while(probe.pc!=0xa110u) {
      assert(++ticks<20 && sc_glyph_us_list(bus,&probe,&cycles) && cycles);
     }
     ram[7]=0; ram[0x9f]=1;
     while(probe.pc!=0xa123u) {
      assert(++ticks<40 && sc_glyph_wrapper(bus,&probe,false,&cycles) && cycles);
     }
     TheronV1NativeLoadedTia transfer_state={0};
     assert(sc_glyph_wrapper_tii(&transfer_state,bus,&probe,false,3));
     finish_transfer(&transfer_state,bus,&probe,&list_clock,&list_audio);
     while(probe.pc!=0xa132u)
      assert(sc_glyph_wrapper(bus,&probe,false,&cycles) && cycles);
     probe.pc=0x5e84; probe.sp=0xee;
     transfer_state=(TheronV1NativeLoadedTia){0};
     assert(sc_glyph_us_finish_tii(&transfer_state,bus,&probe,3));
     assert(transfer_state.len==24 && transfer_state.src==0x2f09);
     ram[0xf09]=0x5a;
     finish_transfer(&transfer_state,bus,&probe,&list_clock,&list_audio);
     assert(probe.pc==0x5e8b && ram[0x8e]==0x5a);
     while(probe.pc!=0x59a5u)
      assert(sc_glyph_us_finish(bus,&probe,&cycles) && cycles);
     assert(probe.sp==0xf0 && bus->mpr[5]==old5);
    }
    bus->mpr[5]=0x71;
    /* The alternate list path calls the optional wrapper, which may
     * make a second glyph call before its timed copy. */
    word(ram,0xec,1,jp?0x5e1b:0x5e55);
    probe=dc; probe.pc=jp?0xa4a8:0xa32f; probe.sp=0xeb;
    assert(jp?theron_v1_startup_selected_list_step(bus,&probe,true,&cycles):
              sc_glyph_us_list(bus,&probe,&cycles));
    ram[7]=0x0b; ram[0x9f]=0;
    unsigned nested_ticks=0;
    while(probe.pc!=(jp?0xa415:0xa291)) {
     assert(++nested_ticks<15 && sc_glyph_wrapper(bus,&probe,jp,&cycles) && cycles);
    }
    uint8_t nested_sp=jp?0xe5:0xe6;
    assert(probe.sp==nested_sp && collision_glyph_address_frame(bus,jp,nested_sp));
    unsigned saved=0x100u|(uint8_t)(nested_sp+1u); ram[saved]^=1;
    assert(!collision_glyph_address_frame(bus,jp,nested_sp)); ram[saved]^=1;
    while(probe.pc!=(jp?0x5de9:0x5deb)) {
     assert(++nested_ticks<500);
     bool ok=probe.pc>=(jp?0x5de6u:0x5de8u) && probe.pc<=(jp?0x5de9u:0x5debu) ?
      theron_v1_collision_glyph_mapper_step(bus,&probe,&cycles,jp,nested_sp) :
      theron_v1_collision_glyph_address_step(bus,&probe,&cycles,jp,nested_sp);
     assert(ok && cycles);
    }
    uint8_t saved_ram[8192],operand[2];
    unsigned operand_offset=(jp?0x4620u:0x4626u)&8191u;
    memcpy(saved_ram,ram,sizeof saved_ram); memcpy(operand,cd+operand_offset,2);
    uint8_t saved_bank=bus->mpr[6];
    TheronV1SystemIrq1Cpu fc={.core={probe.pc,probe.p,probe.sp},
                             .a=probe.a,.x=probe.x,.y=probe.y};
    TheronV1HostCpuIrqBus io={.context=bus,.read=mapped_read,.peek=mapped_read,
                             .write=mapped_write};
    TheronV1StartupFarEntry gateway={0};
    unsigned gateway_steps=0;
    uint8_t original=ram[0x1f3]; ram[0x1f3]^=1;
    assert(theron_v1_startup_far_entry_step(far,&gateway,&fc,bus->mpr,&io)==
           THERON_START_FAR_INVALID);
    ram[0x1f3]=original;
    TheronV1StartupFarResult result;
    do {
     result=theron_v1_startup_far_entry_step(far,&gateway,&fc,bus->mpr,&io);
     assert(result!=THERON_START_FAR_INVALID && ++gateway_steps<100);
    } while(result==THERON_START_FAR_STEP);
    assert(result==THERON_START_FAR_CALLEE && fc.core.pc==(jp?0xda2cu:0xda67u) &&
           bus->mpr[6]==0x6d);
    memcpy(ram,saved_ram,sizeof saved_ram); memcpy(cd+operand_offset,operand,2);
    bus->mpr[6]=saved_bank;
    free(list_vdc);
   }
   bus->mpr[5]=old5;
   free(vdc);
  }
 }
 bus->mpr[6]=old;
}
static void selected_glyph_return(const TheronV1StartupFarSource *source,
 TheronV1SceneColdMappedBus *bus,const TheronV1ColdCpu *cpu,uint8_t *ram)
{
 assert(cpu->pc==0x4628u && cpu->sp==0xedu && bus->mpr[6]==0x6du);
 TheronV1SystemIrq1Cpu c={.core={cpu->pc,cpu->p,cpu->sp},
                         .a=cpu->a,.x=cpu->x,.y=cpu->y};
 TheronV1HostCpuIrqBus io={.context=bus,.read=mapped_read,.peek=mapped_read,
                            .write=mapped_write};
 /* The caller saved $6A, and its raw JSR return is below that byte. */
 for(unsigned i=0;i<5;i++) {
  unsigned off=0x100u|(uint8_t)(c.core.sp+1u);
  ram[off]^=1;
  assert(theron_v1_startup_far_return_step(source,0x6a,&c,bus->mpr,&io)==
         THERON_START_FRET_INVALID);
  ram[off]^=1;
  assert(theron_v1_startup_far_return_step(source,0x6a,&c,bus->mpr,&io)==
         (i==4?THERON_START_FRET_CALLER:THERON_START_FRET_STEP));
 }
 assert(c.core.pc==0x5df0u && c.core.sp==0xf0u && bus->mpr[6]==0x6au);
 for(unsigned i=1;i<=15;i++) {
  unsigned off=0x100u|(uint8_t)(c.core.sp+i);
  ram[off]^=1;
  TheronV1NativeLoadedTia tia={0};
  assert(!theron_v1_startup_selected_glyph_resume_tii(&tia,source,bus,
      &(TheronV1ColdCpu){c.core.pc,c.a,c.x,c.y,c.core.p,c.core.sp},3));
  ram[off]^=1;
 }
 TheronV1NativeLoadedTia tia={0};
 TheronV1ColdCpu cold={c.core.pc,c.a,c.x,c.y,c.core.p,c.core.sp};
 assert(theron_v1_startup_selected_glyph_resume_tii(&tia,source,bus,&cold,3));
 Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
 TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
 TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0}; uint8_t control=0;
 theron_v1_vdc_device_init(vdc);
 assert(theron_v1_vdc_display_frame_begin(&display,vdc));
 assert(theron_v1_adpcm_schedule_init(&audio,44100));
 assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
 assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
 ram[0x931]=0x11; ram[0x932]=0x22; ram[0x933]=0x33; ram[0x934]=0x44;
 finish_transfer(&tia,bus,&cold,&clock,&audio);
 unsigned cycles=0;
 assert(cold.pc==0x5df7 && line.master.elapsed_master==(17u+6u*3u)*3u);
 assert(ram[0x931]==0x22 && ram[0x932]==0x33 && ram[0x933]==0x44 && ram[0x934]==0x44);
 c.core.pc=cold.pc; c.core.p=cold.p; c.core.sp=cold.sp;
 c.a=cold.a; c.x=cold.x; c.y=cold.y;
 assert(theron_v1_startup_selected_glyph_resume_step(source,&c,bus->mpr,&io,&cycles) && cycles==5);
 assert(c.core.pc==0x5dfa && ram[0x934]==0);
 assert(theron_v1_startup_selected_glyph_resume_step(source,&c,bus->mpr,&io,&cycles) && cycles==7);
 assert(c.core.pc==0xce2cu && c.core.sp==0xf2u && bus->mpr[6]==0x6au);
 free(vdc);
}
static void run(const char *path,const char *md5,bool jp)
{
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
 uint8_t *raw=malloc((size_t)len),*cd=calloc(1,262144);
 uint8_t ram[8192]={0},backup[2048]={0};
 assert(raw && cd && fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
 TheronV1GlyphTargetSource source;
 assert(theron_v1_startup_glyph_target_read(raw,(size_t)len,md5,&source));
 assert(source.jp==jp);
 TheronV1StartupFarSource far;
 assert(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&far) && far.jp==jp);
 size_t base=jp?0x81800u:0x82000u;
 for(unsigned i=0;i<10u*8192u;i++) {
  size_t off=base+i,physical=(off/2048u)*2352u+16u+off%2048u;
  assert(physical<(size_t)len); cd[i]=raw[physical];
 }
 free(raw);
 uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x75,0x71,0x6d,0};
 TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,262144,backup,sizeof backup,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 ram[0]=0x68;
 const uint8_t anchors[]={0xd2,0xd3,0xd5,0xeb,jp?0xde:0xdf};
 for(unsigned k=0;k<sizeof anchors;k++) {
  uint8_t sp=anchors[k]; bus.mpr[5]=sp==0xeb?0x70:0x71; bus.mpr[6]=0x6d;
  if(sp==(jp?0xde:0xdf)) {
   word(ram,sp,1,jp?0x4621:0x4627); ram[0x100u|(uint8_t)(sp+3u)]=0x6a;
   word(ram,sp,4,jp?0x5ded:0x5def); word(ram,sp,6,jp?0xa417:0xa293);
   word(ram,sp,8,jp?0xa12e:0xa11d);
   word(ram,sp,jp?12:11,jp?0xa4aa:0xa331);
   word(ram,sp,jp?15:14,jp?0x5e1b:0x5e55);
   const uint8_t outer[]={jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,
    jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
    jp?0x04:0x07,0x42,0x3f,0x40};
   for(unsigned i=0;i<sizeof outer;i++) ram[0x100u|(uint8_t)(sp+(jp?21:20)+i)]=outer[i];
  } else if(sp==0xeb) {
   word(ram,sp,1,jp?0x4621:0x4627); ram[0x100u|(uint8_t)(sp+3u)]=0x6a;
   word(ram,sp,4,jp?0x5ded:0x5def); word(ram,sp,6,jp?0xce18:0xce2b);
   const uint8_t outer[]={jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,
    jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
    jp?0x04:0x07,0x42,0x3f,0x40};
   for(unsigned i=0;i<sizeof outer;i++) ram[0x100u|(uint8_t)(sp+8u+i)]=outer[i];
  } else {
  word(ram,sp,1,jp?0x4621:0x4627); ram[0x100u|(uint8_t)(sp+3u)]=0x6b;
  word(ram,sp,4,jp?0x5deb:0x5ded);
  word(ram,sp,6,jp?0xa417:0xa293); word(ram,sp,8,jp?0xa12e:0xa11d);
  word(ram,sp,11,jp?0xa4aa:0xa331);
  }
  TheronV1ColdCpu cpu={jp?0xda2c:0xda67,0x52,0x35,0x19,0x03,sp};
  unsigned cycles=0,total=0,steps=0;
  for(unsigned i=1;i<=9;i++) {
   unsigned a=0x100u|(uint8_t)(sp+i); ram[a]^=1;
   assert(theron_v1_startup_glyph_target_step(&source,&bus,&cpu,&cycles)==THERON_GLYPH_TARGET_INVALID);
   ram[a]^=1;
  }
  unsigned code=5u*8192u+((jp?0xda2cu:0xda67u)&8191u);
  cd[code]^=1;
  assert(theron_v1_startup_glyph_target_step(&source,&bus,&cpu,&cycles)==THERON_GLYPH_TARGET_INVALID);
  cd[code]^=1;
  TheronV1GlyphTargetResult r;
  do {
   r=theron_v1_startup_glyph_target_step(&source,&bus,&cpu,&cycles);
   assert(r!=THERON_GLYPH_TARGET_INVALID && cycles && ++steps<30);
   total+=cycles;
  } while(r==THERON_GLYPH_TARGET_STEP);
  if(jp) {
   assert(cpu.pc==0xb920 && cpu.sp==(uint8_t)(sp-3u) && bus.mpr[5]==0x70);
   assert(cpu.a==8 && ram[7]==0x0b && total==61);
   assert(ram[0x100u|(uint8_t)(sp-2u)]==0x3a && ram[0x100u|(uint8_t)(sp-1u)]==0xda);
   assert(ram[0x100u|sp]==(sp==0xeb?0x70:0x71));
  } else {
   assert(cpu.pc==0xda89 && cpu.sp==(uint8_t)(sp-4u) && total==18);
   assert(cpu.a==0 && cpu.x==6 && cpu.y==0x19 && bus.mpr[5]==(sp==0xeb?0x70:0x71));
   assert(ram[0x100u|(uint8_t)(sp-3u)]==0x6d && ram[0x100u|(uint8_t)(sp-2u)]==0xda);
   transfer(&source,&bus,&cpu,ram,cd);
   if(sp==0xebu) selected_glyph_return(&far,&bus,&cpu,ram);
  }
  if(sp==0xebu) selected_caller(&bus,ram,cd,jp,&far);
  if(jp || sp!=0xebu) assert(bus.mpr[6]==0x6d);
 }
 free(cd);
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
 if(!jp || !us) return 77;
 run(jp,THERON_TRACK02_MD5_JP_BIN,true); run(us,THERON_TRACK02_MD5_US_BIN,false);
 puts("PASS: authenticated regional glyph target prefixes"); return 0;
}
