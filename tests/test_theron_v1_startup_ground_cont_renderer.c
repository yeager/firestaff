#include "theron_v1_selected_bitmap_prefix.h"
#include "theron_v1_startup_46f9_caller.h"
#include "theron_v1_startup_ground_cont_renderer.h"
#include "theron_v1_startup_real_slot.h"
#include "theron_v1_startup_ground_second.h"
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
