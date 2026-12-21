#include "theron_v1_selected_bitmap_prefix.h"
#include "theron_v1_selected_rect_address.h"
#include "theron_v1_selected_bitmap_tail.h"
#include "theron_v1_selected_pixel.h"
#include "theron_v1_selected_bitmap_mask.h"
#include "theron_v1_startup_46f9_caller.h"
#include "theron_v1_startup_ground_cont_renderer.h"
#include "theron_v1_startup_real_slot.h"
#include "theron_v1_startup_ground_second.h"
#include "theron_v1_startup_ground_second_renderer.h"
#include "theron_v1_startup_ground_second_glyph.h"
#include "theron_v1_startup_ground_return.h"
#include "theron_v1_startup_far_return.h"
#include "theron_v1_startup_extra_glyph.h"
#include "theron_v1_startup_us_extra_tail.h"
#include "theron_v1_startup_nested_glyph.h"
#include "theron_v1_startup_jp_nested_dispatch.h"
#include "theron_v1_startup_us_nested_address.h"
#include "theron_v1_native_collision_glyph_address.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_scene_media_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) {fprintf(stderr,"FAIL line %d pc=%04x sp=%02x: %s\n",__LINE__,a.pc,a.sp,#x); goto done;} } while(0)
static uint8_t rd(TheronV1SceneColdMappedBus *b,uint16_t p)
{ uint8_t v=0; if(!theron_v1_scene_cold_bus_read(b,p,&v)) abort(); return v; }
static void wr(TheronV1SceneColdMappedBus *b,uint16_t p,uint8_t v)
{ if(!theron_v1_scene_cold_bus_write(b,p,v)) abort(); }
static uint8_t fetch(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{ return rd(b,c->pc++); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&0x7d)|(v&0x80)|(v?0:2)); }
static void push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ wr(b,0x2100u|c->sp,v); --c->sp; }
static uint8_t pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{ return rd(b,0x2100u|++c->sp); }
/* Independent fetch/decode oracle, used only by the test. */
static unsigned oracle(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
 uint8_t op=fetch(b,c),v,lo,hi,old; unsigned sum; uint16_t p;
 switch(op) {
 case 0x85: v=fetch(b,c); wr(b,0x2000u|v,c->a); return 4;
 case 0xa5: v=fetch(b,c); c->a=rd(b,0x2000u|v); nz(c,c->a); return 4;
 case 0x86: v=fetch(b,c); wr(b,0x2000u|v,c->x); return 4;
 case 0x8d: lo=fetch(b,c); hi=fetch(b,c); wr(b,lo|((unsigned)hi<<8),c->a); return 5;
 case 0xda: push(b,c,c->x); return 3;
 case 0x0a: c->p=(uint8_t)((c->p&0xfe)|(c->a>>7)); c->a<<=1; nz(c,c->a); return 2;
 case 0x65: case 0x69:
  v=fetch(b,c); if(op==0x65) v=rd(b,0x2000u|v);
  old=c->a; sum=old+v+(c->p&1); c->a=(uint8_t)sum;
  c->p=(uint8_t)((c->p&0xbe)|(sum>255)|
    ((~(old^v)&(old^c->a)&0x80)?0x40:0)); nz(c,c->a);
  return op==0x65?4:2;
 case 0xa9: c->a=fetch(b,c); nz(c,c->a); return 2;
 case 0xa2: c->x=fetch(b,c); nz(c,c->x); return 2;
 case 0xe6: v=fetch(b,c); p=0x2000u|v; v=(uint8_t)(rd(b,p)+1);
  wr(b,p,v); nz(c,v); return 6;
 case 0x20: lo=fetch(b,c); hi=fetch(b,c); p=(uint16_t)(c->pc-1);
  push(b,c,p>>8); push(b,c,p); c->pc=lo|((unsigned)hi<<8); return 7;
 case 0x60: lo=pop(b,c); hi=pop(b,c); c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1); return 7;
 default: fprintf(stderr,"unexpected opcode %02x\n",op); abort();
 }
}
static void word(uint8_t *ram,unsigned a,unsigned v)
{ ram[a&8191]=v; ram[(a+1)&8191]=v>>8; }
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
static bool vdc_read(void *ctx,uint32_t physical,uint8_t *value)
{
 if ((physical>>13)!=0xffu || (physical&0x1ffcu)!=0) return false;
 return theron_v1_vdc_device_read_vrr(ctx,(uint8_t)(physical&3u),value);
}
static bool vdc_write(void *ctx,uint32_t physical,uint8_t value)
{
 uint16_t address=0;
 if ((physical>>13)!=0xffu || (physical&0x1ffcu)!=0) return false;
 (void)theron_v1_vdc_device_write(ctx,(uint8_t)(physical&3u),value,&address);
 return true;
}
static uint8_t nested_io_read(void *ctx,uint16_t p)
{ return rd(ctx,p); }
static void nested_io_write(void *ctx,uint16_t p,uint8_t v)
{ wr(ctx,p,v); }
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; TheronV1ColdCpu a={0},z={0}; FILE *f=fopen(path,"rb");
 uint8_t *raw=NULL,*ar=NULL,*br=NULL,*ac=NULL,*bc=NULL,ab[2048]={0},bb[2048]={0};
 CHECK(f && !fseek(f,0,SEEK_END)); long n=ftell(f);
 CHECK(n>0 && !fseek(f,0,SEEK_SET)); raw=malloc(n);
 ar=calloc(1,8192); br=calloc(1,8192); ac=calloc(1,262144); bc=calloc(1,262144);
 CHECK(raw && ar && br && ac && bc && fread(raw,1,n,f)==(size_t)n);
 fclose(f); f=NULL; CHECK(theron_v1_track02_raw_bytes_match_md5(raw,n,md5));
 size_t base=jp?0x81800:0x82000;
 for(unsigned i=0;i<262144;i++) {
  size_t o=base+i,q=o/2048*2352+16+o%2048; CHECK(q<(size_t)n); ac[i]=raw[q];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x69,0x70,0x6b,0};
 for(unsigned sample=0;sample<8;sample++) {
  memset(ar,0,8192); memcpy(bc,ac,262144);
  word(ar,0x1e8,jp?0x4577:0x457d); word(ar,0x1ea,jp?0xc819:0xc827);
  word(ar,0x1ec,jp?0x4577:0x457d); word(ar,0x1ee,jp?0x4621:0x4627);
  ar[0x1f0]=0x6a; word(ar,0x1f1,jp?0xce0b:0xce1e);
  word(ar,0x1f3,jp?0x4577:0x457d); word(ar,0x1f5,jp?0xcca9:0xccbc);
  word(ar,0x1f7,jp?0x4577:0x457d); word(ar,0x1f9,jp?0x4621:0x4627);
  ar[0x1fb]=0x69; word(ar,0x1fc,jp?0x4204:0x4207); word(ar,0x1fe,0x403f);
  ar[0xba]=0x23; ar[0]=0x68;
  memcpy(br,ar,8192);
  TheronV1SceneColdBusStorage as={ar,8192,ac,262144,ab,2048,NULL,0,NULL,NULL,NULL};
  TheronV1SceneColdBusStorage bs={br,8192,bc,262144,bb,2048,NULL,0,NULL,NULL,NULL};
  TheronV1SceneColdMappedBus x={0},y={0};
  CHECK(theron_v1_scene_cold_bus_bind(&x,&as,mpr,false));
  CHECK(theron_v1_scene_cold_bus_bind(&y,&bs,mpr,false));
  a=(TheronV1ColdCpu){.pc=jp?0xc822:0xc830,.sp=0xe7,.a=(uint8_t)(sample*37),
       .x=(uint8_t)(sample*31),.p=(uint8_t)(sample&1)}; z=a;
  ar[0x1e8]^=1; unsigned cycles;
  CHECK(!theron_v1_startup_ground_continue_step(&x,&a,&cycles,jp)); ar[0x1e8]^=1;
  ac[3*8192+((jp?0xc822:0xc830)&8191)]^=1;
  CHECK(!theron_v1_startup_ground_continue_step(&x,&a,&cycles,jp));
  ac[3*8192+((jp?0xc822:0xc830)&8191)]^=1;
  unsigned i;
  for(i=0;i<50 && a.pc!=(jp?0x5e3a:0x5e60);i++) {
   CHECK(theron_v1_startup_ground_continue_step(&x,&a,&cycles,jp));
   unsigned expected=oracle(&y,&z);
   CHECK(cycles==expected && a.pc==z.pc && a.sp==z.sp && a.p==z.p &&
     a.a==z.a && a.x==z.x && a.y==z.y &&
     !memcmp(ar,br,8192) && !memcmp(ac,bc,262144));
  }
  CHECK(i<50 && a.sp==0xe3 && rd(&x,0x21e4)==(jp?0x47:0x55));
  if(sample==0) {
   unsigned count=0;
   /* The selected-slot loop decrements the original six-entry counter.
    * All live iterations retain the same caller frame. */
   for(unsigned slot=0;slot<=7;slot++) {
    ar[0x1e6]=(uint8_t)slot;
    CHECK(gr_cont_outer(&x,jp)==(slot>=1u && slot<=6u));
   }
   ar[0x1e6]=6;
   ar[0x1e6]^=1; CHECK(!theron_v1_startup_ground_cont_renderer_step(&x,&a,&cycles,jp));
   ar[0x1e6]^=1;
   while(a.pc!=(jp?0xa47du:0xa30au) && count++<150u)
    CHECK(theron_v1_startup_ground_cont_renderer_step(&x,&a,&cycles,jp));
   CHECK(a.pc==(jp?0xa47du:0xa30au) && a.sp==0xddu && x.mpr[5]==0x71u);
   Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); CHECK(vdc);
   TheronV1VdcDisplayClock display={0}; TheronV1HostLineClock line={0};
   TheronV1AdpcmSchedule adpcm={0}; TheronV1HostAudioClockBridge clock={0};
   uint8_t control=0;
   theron_v1_vdc_device_init(vdc);
   CHECK(theron_v1_vdc_display_frame_begin(&display,vdc));
   CHECK(theron_v1_adpcm_schedule_init(&adpcm,44100));
   CHECK(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
   CHECK(theron_v1_host_audio_clock_bind(&clock,&line,&adpcm));
   TheronV1NativeLoadedTia tia={0};
   CHECK(theron_v1_startup_ground_cont_glyph_begin(&tia,&x,&a,jp,3));
   TheronV1NativeTiaResult tr;
   do { tr=theron_v1_native_loaded_tia_step(&tia,&x,&a,&clock,100000u); }
   while(tr==THERON_NATIVE_TIA_STEP);
   CHECK(tr==THERON_NATIVE_TIA_DONE);
   count=0;
   while(a.pc!=(jp?0xa421u:0xa2a4u) && count++<30u)
    CHECK(theron_v1_startup_ground_cont_glyph_step(&x,&a,&cycles,jp));
   CHECK(theron_v1_startup_ground_cont_glyph_loop_begin(&x,&a,jp));
   count=0;
   while(a.pc!=(jp?0x5e52u:0x5e78u) && count++<500u)
    CHECK(theron_v1_startup_ground_cont_glyph_loop_step(&x,&a,&cycles,jp));
   CHECK(gr_cont_return_begin(&x,&a,jp));
   CHECK(gr_cont_return_step(&x,&a,&cycles,jp) && cycles==7 &&
         a.pc==(jp?0xa48cu:0xa319u) && a.sp==0xddu);
   /* Isolate the post-call tail using the saved JSR return. The
    * additional glyph helper is checked independently. */
   uint8_t retlo,rethi;
   CHECK(gr_pop(&x,&a,&retlo) && gr_pop(&x,&a,&rethi));
   CHECK((uint16_t)(retlo|((unsigned)rethi<<8))==(jp?0x5e54u:0x5e7au));
   a.pc=(uint16_t)((retlo|((unsigned)rethi<<8))+1u);
   count=0;
   while(a.pc!=(jp?0x5e5eu:0x5e84u) && count++<40u)
    CHECK(gr_cont_return_step(&x,&a,&cycles,jp));
   CHECK(gr_cont_return_tii(&tia,&x,&a,jp,3));
   do { tr=theron_v1_native_loaded_tia_step(&tia,&x,&a,&clock,100000u); }
   while(tr==THERON_NATIVE_TIA_STEP);
   CHECK(tr==THERON_NATIVE_TIA_DONE);
   count=0;
   while(a.pc!=(jp?0xc84cu:0xc85au) && count++<100u) {
    if(a.pc==(jp?0x59a3u:0x59a5u)) {
     TheronV1SceneColdMappedBus view=x;
     TheronV1ColdCpu probe=a;
     CHECK(gr_cont_return_resume(&x,&a,jp));
     view.mpr[5]^=1u;
     CHECK(!gr_cont_return_resume(&view,&probe,jp));
     ar[0x1e8]^=1u;
     CHECK(!gr_cont_return_resume(&x,&a,jp));
     ar[0x1e8]^=1u;
    }
    if(a.pc==(jp?0x5e66u:0x5e8cu)) {
     TheronV1SceneColdMappedBus view=x;
     TheronV1ColdCpu probe=a;
     view.mpr[4]^=1u;
     CHECK(gr_cont_return_step(&view,&probe,&cycles,jp) &&
           view.mpr[4]==a.a && probe.pc==a.pc+2u);
    }
    CHECK(gr_cont_return_step(&x,&a,&cycles,jp));
   }
   CHECK(a.pc==(jp?0xc84cu:0xc85au) && a.sp==0xe5u && x.mpr[5]==0x70u);
   /* Last slot returns through the second inline gateway, then calls
    * the next regional ground owner. */
   ar[0x1e6]=1; count=0;
   while(a.pc!=(jp?0x4578u:0x457eu) && count++<20u)
    CHECK(gr_real_slot_second_step(&x,&a,&cycles,jp));
   CHECK(a.pc==(jp?0x4578u:0x457eu) && a.sp==0xe9u);
   ar[0xd6]=0x80; ar[0x37f]=2; count=0;
   while(a.pc!=(jp?0xc81au:0xc828u) && count++<40u)
    CHECK(theron_v1_native_game_command_reference_restore_step(&x,&a,jp,&cycles));
   CHECK(a.pc==(jp?0xc81au:0xc828u) && a.sp==0xebu);
   CHECK(gr_real_slot_caller_finish_step(&x,&a,&cycles,jp) && cycles==7 &&
         a.pc==(jp?0xc85du:0xc86bu) && a.sp==0xe9u);
   /* The second draw caller copies two inline bytes. Its return and
    * retained caller frame differ from the first draw caller. */
   CHECK(gr_jsr(&x,&a,jp?0x453au:0x4540u) && a.sp==0xe7u);
   ar[0x1ea]^=1u;
   CHECK(!theron_v1_native_game_command_helper_step(&x,&a,jp,&cycles));
   ar[0x1ea]^=1u;
   count=0;
   while(a.pc!=(jp?0xc861u:0xc86fu) && count++<80u)
    CHECK(theron_v1_native_game_command_helper_step(&x,&a,jp,&cycles) && cycles);
   CHECK(count<80u && a.sp==0xe7u);
   ar[0x1ea]^=1u;
   CHECK(!gr_second_setup_step(&x,&a,&cycles,jp));
   ar[0x1ea]^=1u;
   count=0;
   while(a.pc!=(jp?0xc86cu:0xc87au) && count++<20u)
    CHECK(gr_second_setup_step(&x,&a,&cycles,jp) && cycles);
   CHECK(count<20u && a.sp==0xe7u && ar[7]==8 && ar[9]==0x80 &&
         a.a==8 && a.x==0x80);
   ar[0]=0x68; count=0;
   while(a.pc!=(jp?0xb920u:0xb9a3u) && count++<25u)
    CHECK(gr_second_setup_step(&x,&a,&cycles,jp) && cycles);
   CHECK(count<25u && a.sp==0xe5u && x.mpr[5]==0x70 && a.a==8);
   CHECK(theron_v1_startup_row_bitmap_owns(&x,&a,jp));
   ar[0x1ea]^=1u;
   CHECK(!theron_v1_startup_row_bitmap_owns(&x,&a,jp));
   ar[0x1ea]^=1u;
   /* Execute the inline trampoline after the bitmap's TII. */
   a.pc=jp?0xb927u:0xb9aau; count=0;
   while(a.pc!=(jp?0xb92au:0xb9adu) && count++<50u)
    CHECK(theron_v1_startup_46f9_caller_step(&x,&a,&cycles,jp) && cycles);
   CHECK(count<50u && a.sp==0xe5u &&
         theron_v1_selected_bitmap_second_frame(&x,jp));
   TheronV1SelectedBitmapSource bitmap;
   CHECK(theron_v1_selected_bitmap_read(raw,n,md5,&bitmap));
   ar[0x1ea]^=1u;
   CHECK(!theron_v1_selected_bitmap_body_step(&bitmap,&x,&a,&cycles));
   ar[0x1ea]^=1u;
   count=0;
   while(a.pc!=(jp?0xb8c3u:0xb946u) && count++<30u)
    CHECK(theron_v1_selected_bitmap_body_step(&bitmap,&x,&a,&cycles) && cycles);
   CHECK(count<30u && a.sp==0xe3u);
   /* The second ground bitmap shares the rectangle code, but its
    * return frame is six bytes deeper than the scene-main caller. */
   CHECK(theron_v1_selected_bitmap_stack_offset(&x,jp)==6u);
   CHECK(theron_v1_selected_bitmap_caller(&x,jp)==(jp?0xc871u:0xc87fu));
   TheronV1SelectedRectAddressSource rect;
   CHECK(theron_v1_selected_rect_address_read(raw,n,md5,&rect));
   count=0;
   while(a.pc!=(jp?0xb946u:0xb9c9u) && count++<40u)
    CHECK(theron_v1_selected_bitmap_body_step(&bitmap,&x,&a,&cycles) && cycles);
   CHECK(count<40u && a.sp==0xe5u);
   TheronV1SelectedPixelSource pixel;
   CHECK(theron_v1_selected_pixel_read(raw,n,md5,&pixel));
   x.storage.write_other=vdc_write; x.storage.read_other=vdc_read; x.storage.other_context=vdc;
   ar[0x1ea]^=1u;
   CHECK(!theron_v1_selected_rect_address_step(&rect,&x,&a,&cycles));
   ar[0x1ea]^=1u;
   CHECK(theron_v1_selected_rect_address_step(&rect,&x,&a,&cycles) && cycles==8u);
   /* Continue through the shared rectangle, arithmetic and inline return.
    * The second caller resumes after the inline data without an RTS there. */
   count=0;
   while(a.pc!=(jp?0xc877u:0xc885u) && count++<100000u) {
    unsigned q=(unsigned)(uint16_t)(a.pc-(jp?0u:0x83u));
    if(a.pc==(jp?0xb985u:0xba08u)) {
     TheronV1NativeLoadedTia transfer={0};
     CHECK(theron_v1_selected_bitmap_zero_begin(&bitmap,&transfer,&x,&a,3));
     TheronV1NativeTiaResult tr;
     do { tr=theron_v1_native_loaded_tia_step(&transfer,&x,&a,&clock,100000u); }
     while(tr==THERON_NATIVE_TIA_STEP || tr==THERON_NATIVE_TIA_FRAME);
     CHECK(tr==THERON_NATIVE_TIA_DONE);
    } else if(a.pc==(jp?0xb9bcu:0xba3fu) || a.pc==(jp?0xb9c5u:0xba48u)) {
     TheronV1NativeLoadedTia transfer={0};
     CHECK(theron_v1_selected_pixel_transfer_begin(&transfer,&pixel,&x,&a,3));
     TheronV1NativeTiaResult tr;
     do { tr=theron_v1_native_loaded_tia_step(&transfer,&x,&a,&clock,100000u); }
     while(tr==THERON_NATIVE_TIA_STEP || tr==THERON_NATIVE_TIA_FRAME);
     CHECK(tr==THERON_NATIVE_TIA_DONE);
    } else if((a.pc>=(jp?0xb9a1u:0xba24u) && a.pc<=(jp?0xb9ccu:0xba4fu)) ||
              (a.pc>=(jp?0xba05u:0xba88u) && a.pc<=(jp?0xba49u:0xbaccu))) {
     CHECK(theron_v1_selected_pixel_step(&pixel,&x,&a,&cycles) && cycles);
    } else if(a.pc>=(jp?0xb9cdu:0xba50u) && a.pc<=(jp?0xba04u:0xba87u)) {
     unsigned base=jp?0xb9cdu:0xba50u;
     if(a.pc==base+38u || a.pc==base+47u) {
      TheronV1NativeLoadedTia transfer={0};
      CHECK(theron_v1_selected_bitmap_transfer_begin(&bitmap,&transfer,&x,&a,3));
      TheronV1NativeTiaResult tr;
      do { tr=theron_v1_native_loaded_tia_step(&transfer,&x,&a,&clock,100000u); }
      while(tr==THERON_NATIVE_TIA_STEP || tr==THERON_NATIVE_TIA_FRAME);
      CHECK(tr==THERON_NATIVE_TIA_DONE);
     } else CHECK(theron_v1_selected_bitmap_mask_step(&bitmap,&x,&a,&cycles) && cycles);
    } else if((q>=0xb8a9u && q<=0xb91fu) || (q>=0xb946u && q<=0xb959u)) {
     CHECK(theron_v1_selected_rect_address_step(&rect,&x,&a,&cycles) && cycles);
    } else {
     CHECK(theron_v1_selected_bitmap_tail_step(&rect,&bitmap,&x,&a,&cycles) && cycles);
    }
   }
   CHECK(count<100000u && a.sp==0xe7u);
   CHECK(!theron_v1_selected_bitmap_tail_owns(&bitmap,&x,&a));
   /* Continue through the new caller's index and inline gateway. */
   ar[0xbb]=0; ar[0x0cfb+(jp?0:1)]=1;
   ar[0x1ea]^=1u;
   CHECK(!gr_second_return_step(&x,&a,&cycles,jp));
   ar[0x1ea]^=1u;
   count=0;
   while(a.pc!=(jp?0x5e3au:0x5e60u) && count++<40u)
    CHECK(gr_second_return_step(&x,&a,&cycles,jp) && cycles);
   CHECK(count<40u && a.sp==0xe5u && rd(&x,0x21e6)==(jp?0x93:0xa1));
   CHECK(rd(&x,jp?0xc894:0xc8a2)==0x0f);
   count=0;
   while(a.pc!=(jp?0xa47du:0xa30au) && count++<100u)
    CHECK(gr_second_renderer_step(&x,&a,&cycles,jp) && cycles);
   CHECK(count<100u && a.sp==0xdfu && x.mpr[5]==0x71u);
   CHECK(rd(&x,0x2001)==(jp?0x93:0xa1));
   /* Second renderer retains its own frame through the glyph's TII
    * and bounded arithmetic loop. */
   CHECK(gr_second_glyph_frame(&x,jp));
   TheronV1NativeLoadedTia glyph_tia={0};
   ar[0x1e5]^=1u;
   CHECK(!theron_v1_startup_ground_second_glyph_begin(&glyph_tia,&x,&a,jp,3));
   ar[0x1e5]^=1u;
   CHECK(theron_v1_startup_ground_second_glyph_begin(&glyph_tia,&x,&a,jp,3));
   TheronV1NativeTiaResult glyph_result;
   do { glyph_result=theron_v1_native_loaded_tia_step(
       &glyph_tia,&x,&a,&clock,100000u); }
   while(glyph_result==THERON_NATIVE_TIA_STEP || glyph_result==THERON_NATIVE_TIA_FRAME);
   CHECK(glyph_result==THERON_NATIVE_TIA_DONE);
   count=0;
   while(a.pc!=(jp?0xa421u:0xa2a4u) && count++<8u)
    CHECK(theron_v1_startup_ground_second_glyph_step(&x,&a,&cycles,jp) && cycles);
   CHECK(count<8u && theron_v1_startup_ground_second_glyph_loop_begin(&x,&a,jp));
   count=0;
   while(a.pc!=(jp?0x5e52u:0x5e78u) && count++<100000u)
    CHECK(theron_v1_startup_ground_second_glyph_loop_step(&x,&a,&cycles,jp) && cycles);
   CHECK(count<100000u && a.sp==0xe1u);
   ar[0x1e5]^=1u;
   CHECK(!gr_second_glyph_return_call(&x,&a,&cycles,jp));
   ar[0x1e5]^=1u;
   CHECK(gr_second_glyph_return_call(&x,&a,&cycles,jp) && cycles==7u);
   CHECK(a.pc==(jp?0xa48cu:0xa319u) && a.sp==0xdfu);
   if(!jp) {
    /* The second US wrapper may select a direct address call rather than
     * the optional glyph. Execute its real BSR and list through that JSR. */
    uint8_t saved_ram[8192]; memcpy(saved_ram,ar,sizeof saved_ram);
    TheronV1ColdCpu saved_cpu=a;
    count=0;
    while(a.pc!=0xa31bu && count++<20u)
     CHECK(gr_extra_glyph_step(&x,&a,&cycles,false,0xdfu) && cycles);
    CHECK(count<20u && a.sp==0xdfu);
    word(ar,0x99,0x20b0); ar[0xb0]=0x0d;
    count=0;
    while(a.pc!=0xa291u && count++<30u)
     CHECK(gr_extra_glyph_step(&x,&a,&cycles,false,0xdfu) && cycles);
    CHECK(count<30u && a.sp==0xdcu && collision_glyph_direct_frame(&x,false,0xdcu));
    ar[0x1e0]^=1u;
    CHECK(!collision_glyph_direct_frame(&x,false,0xdcu));
    ar[0x1e0]^=1u;
    CHECK(theron_v1_collision_glyph_address_step(&x,&a,&cycles,false,0xdcu));
    CHECK(a.pc==0x5de8u && a.sp==0xdau);
    CHECK(theron_v1_collision_glyph_mapper_step(&x,&a,&cycles,false,0xdcu));
    CHECK(a.pc==0x5debu && collision_glyph_mapper_frame(&x,false,0xdcu));
    /* Execute the real gateway. The independently tested glyph target
     * is represented here by its authentic RTS to $4628. */
    TheronV1StartupFarSource far;
    CHECK(theron_v1_startup_far_source_read(raw,(size_t)n,md5,&far));
    TheronV1StartupFarEntry gateway={0};
    TheronV1SystemIrq1Cpu fc={.core={a.pc,a.p,a.sp},.a=a.a,.x=a.x,.y=a.y};
    TheronV1HostCpuIrqBus io={.context=&x,.read=nested_io_read,
       .peek=nested_io_read,.write=nested_io_write};
    TheronV1StartupFarResult fr;
    count=0;
    do { fr=theron_v1_startup_far_entry_step(&far,&gateway,&fc,x.mpr,&io); }
    while(fr==THERON_START_FAR_STEP && count++<100u);
    CHECK(fr==THERON_START_FAR_CALLEE && fc.core.pc==0xda67u && x.mpr[6]==0x6du);
    a=(TheronV1ColdCpu){fc.core.pc,fc.a,fc.x,fc.y,fc.core.p,fc.core.sp};
    uint8_t lo,hi;
    CHECK(gr_pop(&x,&a,&lo) && gr_pop(&x,&a,&hi));
    CHECK((lo|((unsigned)hi<<8))==0x4627u);
    fc.core.pc=0x4628u; fc.core.sp=a.sp;
    TheronV1StartupFarReturn ret=THERON_START_FRET_STEP;
    count=0;
    while(ret==THERON_START_FRET_STEP && count++<10u)
     ret=theron_v1_startup_far_return_step(&far,0x6bu,&fc,x.mpr,&io);
    CHECK(ret==THERON_START_FRET_CALLER && fc.core.pc==0x5df0u &&
          fc.core.sp==0xdau && x.mpr[6]==0x6bu);
    a=(TheronV1ColdCpu){fc.core.pc,fc.a,fc.x,fc.y,fc.core.p,fc.core.sp};
    TheronV1NativeLoadedTia copy={0};
    CHECK(theron_v1_collision_glyph_mapper_transfer_begin(&copy,&x,&a,0xdcu,3));
    TheronV1NativeTiaResult tr;
    do { tr=theron_v1_native_loaded_tia_step(&copy,&x,&a,&clock,100000u); }
    while(tr==THERON_NATIVE_TIA_STEP || tr==THERON_NATIVE_TIA_FRAME);
    CHECK(tr==THERON_NATIVE_TIA_DONE && a.pc==0x5df7u);
    CHECK(theron_v1_collision_glyph_mapper_step(&x,&a,&cycles,false,0xdcu));
    CHECK(theron_v1_collision_glyph_mapper_step(&x,&a,&cycles,false,0xdcu));
    CHECK(a.pc==0xa294u);
    count=0;
    while(a.pc!=0xa32cu && a.pc!=0xa340u && count++<1000u)
     CHECK(theron_v1_collision_glyph_address_step(&x,&a,&cycles,false,0xdcu));
    CHECK(count<1000u && a.sp==0xdeu);
    CHECK(gr_us_direct_glyph_return_step(&x,&a,&cycles,0xdfu) && a.pc==0xa334u);
    memcpy(ar,saved_ram,sizeof saved_ram); a=saved_cpu;
    a.pc=0xa332u; a.sp=0xdeu;
    CHECK(gr_us_extra_tail_parent(&x,0xdfu));
    CHECK(gr_us_extra_tail_step(&x,&a,&cycles,0xdfu) && cycles==8u);
    CHECK(a.pc==0xa342u && a.sp==0xdcu);
    memcpy(ar,saved_ram,sizeof saved_ram); a=saved_cpu;
   }
   if(!jp) {
    /* Drive the actual second wrapper back through its reverse TII and
     * inline return into the next row. Use a controlled terminator. */
    uint8_t saved_ram[8192], *saved_cd=malloc(262144);
    CHECK(saved_cd);
    memcpy(saved_ram,ar,sizeof saved_ram); memcpy(saved_cd,ac,262144);
    TheronV1ColdCpu saved_cpu=a;
    TheronV1SceneColdMappedBus saved_bus=x;
    count=0;
    while(a.pc!=0xa31bu && count++<20u)
     CHECK(gr_extra_glyph_step(&x,&a,&cycles,false,0xdfu) && cycles);
    CHECK(count<20u);
    word(ar,0x99,0x20b0); ar[0xb0]=0;
    count=0;
    while(a.pc!=0x5e7bu && count++<30u)
     CHECK(gr_extra_glyph_step(&x,&a,&cycles,false,0xdfu) && cycles);
    CHECK(count<30u && a.sp==0xe1u);
    count=0;
    while(a.pc!=0x5e84u && count++<10u)
     CHECK(gr_second_glyph_return_step(&x,&a,&cycles) && cycles);
    CHECK(count<10u && a.sp==0xe3u);
    TheronV1NativeLoadedTia reverse={0};
    CHECK(gr_second_glyph_return_tii(&reverse,&x,&a,3));
    TheronV1NativeTiaResult rr;
    do { rr=theron_v1_native_loaded_tia_step(&reverse,&x,&a,&clock,100000u); }
    while(rr==THERON_NATIVE_TIA_STEP || rr==THERON_NATIVE_TIA_FRAME);
    CHECK(rr==THERON_NATIVE_TIA_DONE);
    count=0;
    while(a.pc!=0xc8a6u && count++<30u)
     CHECK(gr_second_glyph_return_step(&x,&a,&cycles) && cycles);
    CHECK(count<30u && a.sp==0xe7u && x.mpr[5]==0x70u);
    count=0;
    while(a.pc!=0xc88cu && count++<10u)
     CHECK(gr_second_return_step(&x,&a,&cycles,false) && cycles);
    CHECK(count<10u && ar[0xba]==1u && rd(&x,0xc8a2)==0x18u);
    CHECK(gr_second_return_step(&x,&a,&cycles,false) && cycles==4u);
    memcpy(ar,saved_ram,sizeof saved_ram); memcpy(ac,saved_cd,262144);
    x=saved_bus; a=saved_cpu; free(saved_cd);
   }
   /* Exercise the second wrapper's actual extra glyph and nested call.
    * The old first-wrapper frame must not be accepted for this state. */
   CHECK(gr_nested_glyph_outer(&x,jp,0xdfu));
   ar[0x1fb]^=1u;
   CHECK(!gr_nested_glyph_outer(&x,jp,0xdfu));
   ar[0x1fb]^=1u;
   count=0;
   while(a.pc!=(jp?0xa120u:0xa110u) && a.pc!=(jp?0x5e55u:0x5e7bu) && count++<1000u)
    CHECK(gr_extra_glyph_step(&x,&a,&cycles,jp,0xdfu) && cycles);
   CHECK(count<1000u);
   CHECK(a.pc==(jp?0xa120u:0xa110u));
   if(a.pc==(jp?0xa120u:0xa110u)) {
    CHECK(a.sp==0xdcu && gr_nested_glyph_frame(&x,jp,0xdfu));
    count=0;
    while(a.pc!=(jp?0xa135u:0xa123u) && a.pc!=(jp?0xa4abu:0xa333u) && count++<100u)
     CHECK(gr_nested_glyph_step(&x,&a,&cycles,jp,0xdfu) && cycles);
    CHECK(count<100u);
    if(a.pc==(jp?0xa135u:0xa123u)) {
     TheronV1NativeLoadedTia nested={0};
     CHECK(gr_nested_glyph_tii(&nested,&x,&a,jp,0xdfu,3));
     TheronV1NativeTiaResult nr;
     do { nr=theron_v1_native_loaded_tia_step(&nested,&x,&a,&clock,100000u); }
     while(nr==THERON_NATIVE_TIA_STEP || nr==THERON_NATIVE_TIA_FRAME);
     CHECK(nr==THERON_NATIVE_TIA_DONE);
     while(a.pc==(jp?0xa13cu:0xa12au) || a.pc==(jp?0xa13eu:0xa12cu) ||
           a.pc==(jp?0xa140u:0xa12eu) || a.pc==(jp?0xa142u:0xa130u))
      CHECK(gr_nested_glyph_tail_step(&x,&a,&cycles,jp,0xdfu) && cycles);
     /* Dispatch the selected nested glyph to its next real tile,
      * BIOS transfer, or mapper handoff. */
     count=0;
     while(a.pc!=(jp?0xa2b6u:0x44f7u) && a.pc!=0xa190u &&
           a.pc!=(jp?0x5de9u:0x5debu) && count++<1000u) {
      if(jp && a.pc>=0xa144u && a.pc<=0xa18eu)
       CHECK(gr_jp_nested_dispatch_step(&x,&a,&cycles,0xdfu) && cycles);
      else if(!jp && a.pc>=0xa132u && a.pc<=0xa153u)
       CHECK(gr_us_nested_glyph_address_step(&x,&a,&cycles,0xdfu) && cycles);
      else if(a.pc==(jp?0x5de6u:0x5de8u))
       CHECK(theron_v1_collision_glyph_mapper_step(&x,&a,&cycles,jp,0xdcu) && cycles);
      else
       CHECK(theron_v1_collision_glyph_address_step(&x,&a,&cycles,jp,0xdcu) && cycles);
     }
     CHECK(count>0u && count<1000u);
     CHECK(a.pc==(jp?0xa2b6u:0x44f7u) || a.pc==0xa190u ||
           a.pc==(jp?0x5de9u:0x5debu));
    }
   }

   /* Re-enter the alternate BCS exit with an independent CPU state. */
   CHECK(theron_v1_scene_cold_bus_set_mpr(&x,5,0x70u));
   a=(TheronV1ColdCpu){.pc=jp?0xc880u:0xc88eu,.sp=0xe7u};
   ar[0xba]=4;
   wr(&x,jp?0xc894u:0xc8a2u,0x33u);
   count=0;
   while(a.pc!=(jp?0x4578u:0x457eu) && count++<12u)
    CHECK(gr_second_return_step(&x,&a,&cycles,jp) && cycles);
   CHECK(count<12u && a.sp==0xe9u);
   /* Second local JSR return is $C81C/$C82A, with the synthetic
    * gateway and selected caller still below it. */
   word(ar,0x1ea,jp?0xc81c:0xc82a);
   ar[0xd6]=0x80; ar[0x37f]=2;
   ar[0x1ea]^=1u;
   CHECK(!theron_v1_native_game_command_reference_restore_step(&x,&a,jp,&cycles));
   ar[0x1ea]^=1u;
   count=0;
   while(a.pc!=(jp?0xc81du:0xc82bu) && count++<40u)
    CHECK(theron_v1_native_game_command_reference_restore_step(&x,&a,jp,&cycles) && cycles);
   CHECK(count<40u && a.sp==0xebu);
   ar[0x1ec]^=1u;
   CHECK(!gr_second_inline_rts(&x,&a,&cycles,jp));
   ar[0x1ec]^=1u;
   CHECK(gr_second_inline_rts(&x,&a,&cycles,jp) && cycles==7u &&
         a.pc==(jp?0x4578u:0x457eu) && a.sp==0xedu);
   /* The enclosing gateway restores the selected $C7C6/$C7D4
    * context, whose saved descriptor has length one. The current
    * $C710/$C71E descriptor has length five. */
   ar[0xd6]=0x80; ar[0x37f]=1; ar[0x1f0]^=1u;
   CHECK(!theron_v1_native_game_command_reference_restore_step(&x,&a,jp,&cycles));
   ar[0x1f0]^=1u;
   /* The old current-context length must not be accepted as the
    * previous descriptor. Reach the actual LDA before testing it. */
   for (unsigned i=0;i<3u;i++)
    CHECK(theron_v1_native_game_command_reference_restore_step(&x,&a,jp,&cycles) && cycles);
   CHECK(a.pc==(jp?0x457eu:0x4584u));
   ar[0x37f]=5;
   CHECK(!theron_v1_native_game_command_reference_restore_step(&x,&a,jp,&cycles));
   ar[0x37f]=1; count=0;
   while(a.pc!=(jp?0x4622u:0x4628u) && count++<40u)
    CHECK(theron_v1_native_game_command_reference_restore_step(&x,&a,jp,&cycles) && cycles);
   CHECK(count<40u && a.sp==0xefu);




   free(vdc);
  }
  /* Restore the two source bytes modified by the caller before the next case. */
  memcpy(ac,bc,262144);
  size_t off=base+3*8192+(jp?0xc848:0xc856)%8192;
  size_t q=off/2048*2352+16+off%2048; ac[3*8192+((jp?0xc848:0xc856)&8191)]=raw[q];
  off=base+3*8192+((jp?0xc85b:0xc869)&8191);
  q=off/2048*2352+16+off%2048; ac[3*8192+((jp?0xc85b:0xc869)&8191)]=raw[q];
 }
 ok=true;
done:
 if(f) fclose(f); free(raw); free(ar); free(br); free(ac); free(bc); return ok;
}
int main(void)
{
 const char *j=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*u=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!j||!u) return 77;
 return !(run(j,THERON_TRACK02_MD5_JP_BIN,true)&&run(u,THERON_TRACK02_MD5_US_BIN,false));
}
