#include "theron_v1_native_boot_bridge.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_startup_nested_glyph.h"
#include "theron_v1_startup_jp_post_glyph.h"
#include "theron_v1_startup_jp_selected_return.h"
#include "theron_v1_startup_jp_live_glyph.h"
#include "theron_v1_startup_extra_glyph.h"
#include "theron_v1_startup_jp_nested_dispatch.h"
#include "theron_v1_startup_jp_post_glyph.h"
#include "theron_v1_startup_jp_normalize.h"
#include "theron_v1_startup_jp_glyph_copy.h"
#include "theron_v1_startup_jp_bios_tai.h"
#include "theron_v1_startup_jp_compact_address.h"
#include "theron_v1_startup_jp_compact_mapper.h"
#include "theron_v1_startup_jp_compact_rows.h"
#include "theron_v1_startup_jp_compact_tile_setup.h"
#include "theron_v1_scene_media_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %d pc=%04x sp=%02x: %s\n",__LINE__,a.pc,a.sp,#x);goto done;}}while(0)
static uint8_t rd(TheronV1SceneColdMappedBus *b,unsigned p)
{uint8_t v;if(!theron_v1_scene_cold_bus_read(b,(uint16_t)p,&v)){fprintf(stderr,"bad read %04x\n",p);abort();}return v;}
static void wr(TheronV1SceneColdMappedBus *b,unsigned p,uint8_t v)
{if(!theron_v1_scene_cold_bus_write(b,(uint16_t)p,v)){fprintf(stderr,"bad write %04x\n",p);abort();}}
static uint8_t fetch(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c){return rd(b,c->pc++);}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{c->p=(c->p&0x7d)|(v&0x80)|(v?0:2);}
static void push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{wr(b,0x2100u|c->sp--,v);}
static uint8_t pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{return rd(b,0x2100u|++c->sp);}
/* Independent fetch/decode oracle, including branch and JSR stack writes. */
static unsigned oracle(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
 uint8_t op=fetch(b,c),v,lo,hi; uint16_t p;
 switch(op){
 case 0xda:push(b,c,c->x);return 3;
 case 0x48:push(b,c,c->a);return 3;
 case 0x68:c->a=pop(b,c);nz(c,c->a);return 4;
 case 0xfa:c->x=pop(b,c);nz(c,c->x);return 4;
 case 0xa5:v=fetch(b,c);c->a=rd(b,0x2000u|v);nz(c,c->a);return 4;
 case 0xa4:v=fetch(b,c);c->y=rd(b,0x2000u|v);nz(c,c->y);return 4;
 case 0x84:v=fetch(b,c);wr(b,0x2000u|v,c->y);return 4;
 case 0xc9:v=fetch(b,c);c->p=(c->p&~1u)|(c->a>=v);nz(c,(uint8_t)(c->a-v));return 2;
 case 0xd0:v=fetch(b,c);if(!(c->p&2)){c->pc=(uint16_t)(c->pc+(int8_t)v);return 4;}return 2;
 case 0x20:lo=fetch(b,c);hi=fetch(b,c);p=c->pc-1;push(b,c,p>>8);push(b,c,p);
  c->pc=lo|((unsigned)hi<<8);return 7;
 default:fprintf(stderr,"bad op %02x\n",op);abort();
 }
}
static void word(uint8_t *ram,unsigned a,unsigned v)
{ram[a&8191]=v;ram[(a+1)&8191]=v>>8;}
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
static bool live_vdc_write(void *ctx,uint32_t addr,uint8_t v)
{
 (void)ctx; (void)addr; (void)v; return true;
}
static bool live_vdc_read(void *ctx,uint32_t addr,uint8_t *v)
{
 (void)ctx; (void)addr; *v=0; return true;
}
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; TheronV1ColdCpu a={0},z={0};FILE *f=fopen(path,"rb");
 uint8_t *raw=NULL,*ar=NULL,*br=NULL,*ac=NULL,*bc=NULL,ab[2048]={0},bb[2048]={0};
 CHECK(f && !fseek(f,0,SEEK_END));long n=ftell(f);CHECK(n>0 && !fseek(f,0,SEEK_SET));
 raw=malloc(n);ar=calloc(1,8192);br=calloc(1,8192);ac=calloc(1,262144);bc=calloc(1,262144);
 CHECK(raw&&ar&&br&&ac&&bc&&fread(raw,1,n,f)==(size_t)n);fclose(f);f=NULL;
 CHECK(theron_v1_track02_raw_bytes_match_md5(raw,n,md5));
 size_t base=jp?0x81800:0x82000;
 for(unsigned i=0;i<262144;i++){size_t o=base+i,q=o/2048*2352+16+o%2048;CHECK(q<(size_t)n);ac[i]=raw[q];}
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x69,0x71,0x6b,0};
 TheronV1SceneColdBusStorage as={ar,8192,ac,262144,ab,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdBusStorage bs={br,8192,bc,262144,bb,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus x={0},y={0};
 CHECK(theron_v1_scene_cold_bus_bind(&x,&as,mpr,false));
 CHECK(theron_v1_scene_cold_bus_bind(&y,&bs,mpr,false));
 x.storage.write_other=live_vdc_write;
 x.storage.read_other=live_vdc_read;
 for(unsigned mode=0;mode<(jp?3u:2u);mode++) for(unsigned sample=0;sample<4;sample++){
  memset(ar,0,8192);memcpy(bc,ac,262144);
  unsigned shift=mode?2:0,w=jp?0x5e3a:0x5e60;
  const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x10:0x1e,0xc8,
   jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
   jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
   jp?0x21:0x27,0x46,0x69,jp?4:7,0x42,0x3f,0x40};
  if(mode==2) {
   const uint8_t nested[]={0xcd,0xd1,0x77,0x45,0x5c,0xd1,
    0x77,0x45,0x21,0x46,0x6a,0x30,0xdb,0x77,0x45,0x5c,0xce,
    0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
   memcpy(ar+0x1e2,nested,sizeof nested);
   CHECK(theron_v1_scene_cold_bus_set_mpr(&x,3,0x6f));
   CHECK(theron_v1_scene_cold_bus_set_mpr(&x,4,0x70));
   CHECK(theron_v1_scene_cold_bus_set_mpr(&x,5,0x71));
   CHECK(theron_v1_scene_cold_bus_set_mpr(&x,6,0x6c));
   CHECK(theron_v1_scene_cold_bus_set_mpr(&y,3,0x6f));
   CHECK(theron_v1_scene_cold_bus_set_mpr(&y,4,0x70));
   CHECK(theron_v1_scene_cold_bus_set_mpr(&y,5,0x71));
   CHECK(theron_v1_scene_cold_bus_set_mpr(&y,6,0x6c));
  } else if(!mode)memcpy(ar+0x1e8,frame,sizeof frame);
  else {
   const uint8_t outer[]={jp?0x77:0x7d,0x45,jp?0x19:0x27,0xc8,
    jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
    jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
    jp?0x21:0x27,0x46,0x69,jp?4:7,0x42,0x3f,0x40};
   memcpy(ar+0x1e8,outer,sizeof outer);ar[0x1e6]=6;
  }
  unsigned sp=mode==2?0xd9u:mode?0xddu:0xdfu;
  word(ar,0x100u+sp+1,w+26);
  if(mode!=2) {ar[0x1e4-shift]=0x69;ar[0x1e5-shift]=0x70;}
  word(ar,0x100u+sp-2,jp?0xa4aa:0xa331);
  ar[0x100u+sp]=0x53;
  word(ar,1,mode==2?0xd1ea:mode?(jp?0xc847:0xc855):(jp?0xc76d:0xc77b));word(ar,3,w+3);
  if(mode==2) {
   CHECK(gr_nested_glyph_frame(&x,true,0xd9));
   for(unsigned k=0x1e2;k<0x200;k++) {
    ar[k]^=1; CHECK(!gr_nested_glyph_frame(&x,true,0xd9)); ar[k]^=1;
   }
  }
  ar[7]=sample==0?0:11;ar[0x9f]=sample==1?0:4;
  memcpy(br,ar,8192);
  a=(TheronV1ColdCpu){.pc=jp?0xa120:0xa110,.sp=sp-3,.a=0x93,.x=0x75,.y=0x53,.p=1};z=a;
  unsigned cycles;
  ar[0x100u+sp-2]^=1;CHECK(!gr_nested_glyph_step(&x,&a,&cycles,jp,sp));ar[0x100u+sp-2]^=1;
  for(unsigned i=0;i<20;i++){
   if(a.pc==(jp?0xa135:0xa123))break;
   if(!gr_nested_glyph_step(&x,&a,&cycles,jp,sp)) {
    fprintf(stderr,"mode=%u sample=%u frame=%d hash=%d outer=%d raw=%04x\n",mode,sample,gr_nested_glyph_frame(&x,jp,sp),gr_glyph_hash(&x,jp?0xa120:0xa110,jp?22:20,jp?0x36254607:0x1764d943),gr_outer(&x,jp),rd(&x,0x2100+sp-2)|(rd(&x,0x2100+sp-1)<<8));goto done;
   }
   unsigned expected=oracle(&y,&z);
   if(cycles!=expected || a.pc!=z.pc || a.sp!=z.sp || a.p!=z.p || a.a!=z.a ||
      a.x!=z.x || a.y!=z.y || memcmp(ar,br,8192)) {
    fprintf(stderr,"mode=%u sample=%u cycles=%u/%u pc=%04x/%04x sp=%02x/%02x p=%02x/%02x a=%02x/%02x x=%02x/%02x y=%02x/%02x mem=%d\n",
       mode,sample,cycles,expected,a.pc,z.pc,a.sp,z.sp,a.p,z.p,a.a,z.a,a.x,z.x,a.y,z.y,memcmp(ar,br,8192));
    goto done;
   }
   if(a.pc==(jp?0xa415:0xa291)){
    /* Resume after the nested owner's RTS with its authentic JSR frame. */
    unsigned r=pop(&x,&a);r|=(unsigned)pop(&x,&a)<<8;a.pc=r+1;
    unsigned t=pop(&y,&z);t|=(unsigned)pop(&y,&z)<<8;z.pc=t+1;
   }
  }
  CHECK(a.pc==(jp?0xa135:0xa123));
  if(sample==0) {
   Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
   TheronV1VdcDisplayClock display={0}; TheronV1HostLineClock line={0};
   TheronV1AdpcmSchedule audio={0}; TheronV1HostAudioClockBridge clock={0};
   TheronV1NativeLoadedTia tia={0}; uint8_t control=0;
   CHECK(vdc); theron_v1_vdc_device_init(vdc);
   CHECK(theron_v1_vdc_display_frame_begin(&display,vdc));
   CHECK(theron_v1_adpcm_schedule_init(&audio,44100));
   CHECK(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
   CHECK(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
   ar[0x93]=0x12; ar[0x94]=0x34; ar[0x95]=ar[0x96]=0;
   TheronV1ColdCpu before=a;
   CHECK(gr_nested_glyph_tii(&tia,&x,&a,jp,sp,mode?12u:3u));
   TheronV1NativeTiaResult r;
   do { r=theron_v1_native_loaded_tia_step(&tia,&x,&a,&clock,100000u); }
   while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
   CHECK(r==THERON_NATIVE_TIA_DONE && a.pc==(jp?0xa13cu:0xa12au) &&
         a.sp==before.sp && a.a==before.a && a.x==before.x && a.y==before.y &&
         ar[0x95]==0x12 && ar[0x96]==0x34);
   const unsigned expected[]={2,4,2,4};
   for(unsigned k=0;k<4;k++)
    CHECK(gr_nested_glyph_tail_step(&x,&a,&cycles,jp,sp) && cycles==expected[k]);
   CHECK(a.pc==(jp?0xa144u:0xa132u) && ar[0xa1]==7 && ar[0xa2]==0xfe);
   if(mode==2) {
    /* Resume the selected JP compact address with the live mapper save.
     * Its first tile must retain the BSR return below the glyph frame. */
    a.pc=0xa2b6u; ar[0]=0x64u;
    unsigned steps=0;
    while(a.pc!=0xa357u && steps++<2000u) {
     uint16_t pc=a.pc; bool worked;
     if(pc>=0xa2b6u && pc<0xa2d9u)
      worked=gr_jp_compact_address_step(&x,&a,&cycles,sp);
     else if(pc>=0x44f1u && pc<=0x44fau)
      worked=gr_jp_compact_mapper_step(&x,&a,&cycles,sp);
     else if(pc>=0xa2dau && pc<0xa2f6u)
      worked=gr_jp_compact_rows_step(&x,&a,&cycles,sp);
     else if(pc>=0xa2f6u && pc<=0xa2fcu)
      worked=gr_jp_compact_tile_entry_step(&x,&a,&cycles,sp);
     else worked=false;
     CHECK(worked && cycles);
    }
    CHECK(a.pc==0xa357u && a.sp==0xd4u && x.mpr[4]==0x70u &&
          gr_jp_tile_call_frame(&x,sp));
    ar[0x1d5]^=1; CHECK(!gr_jp_tile_call_frame(&x,sp)); ar[0x1d5]^=1;
    /* The alternate zero-tile branch copies two bytes, then returns
     * directly to the selected character loop. */
    a.pc=0xa336u; a.sp=0xd6u;
    ar[0x95]=0x12u; ar[0x96]=0x34u; ar[0x93]=ar[0x94]=0;
    CHECK(gr_jp_tile_caller_transfer(&tia,&x,&a,sp,3u));
    do { r=theron_v1_native_loaded_tia_step(&tia,&x,&a,&clock,100000u); }
    while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
    CHECK(r==THERON_NATIVE_TIA_DONE && a.pc==0xa33du &&
          ar[0x93]==0x12u && ar[0x94]==0x34u);
    CHECK(gr_jp_tile_caller_step(&x,&a,&cycles,sp) && cycles==7u &&
          a.pc==0xa4abu && a.sp==0xd8u);
    CHECK(gr_jp_post_glyph_frame(&x,sp));
    CHECK(gr_jp_post_glyph_step(&x,&a,&cycles,sp) &&
          a.pc==0xa4bbu && a.sp==0xd6u && cycles==8u);
    /* Restore the selected wrapper with the original code and the saved
     * registers at their actual stack offsets. */
    a.pc=0x5e55u; a.sp=0xdbu;
    ar[0x1dc]=7; ar[0x1dd]=0; ar[0x1de]=0x70; ar[0x1df]=0x70;
    ar[0x1e0]=ar[0x1e1]=0;
    for(unsigned k=0;k<24;k++) ar[0xf2c+k]=rd(&x,0xa100u+k);
    unsigned limit=0;
    while(a.pc!=0xd1efu && limit++<80u) {
     if(a.pc==0x5e5eu) {
      CHECK(gr_jp_selected_return_tii(&tia,&x,&a,3u));
      do {r=theron_v1_native_loaded_tia_step(&tia,&x,&a,&clock,100000u);}
      while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
      CHECK(r==THERON_NATIVE_TIA_DONE && !memcmp(ar+0xf2c,ar+0x8e,24));
     } else CHECK(gr_jp_selected_return_step(&x,&a,&cycles) && cycles);
    }
    CHECK(a.pc==0xd1efu && a.sp==0xe1u && x.mpr[5]==0x70u &&
          rd(&x,0x2003)==0xef && rd(&x,0x2004)==0xd1);
    /* The inline descriptor is writable CD RAM. The display has
     * already changed its high byte before this second invocation. */
    uint8_t prior_inline=rd(&x,0xd1d2u);
    wr(&x,0xd1d2u,0x72u);
    CHECK(gr_jp_selected_caller_step(&x,&a,&cycles) &&
          a.pc==0xd1ceu && a.sp==0xe3u && cycles==7u);
    ar[0x1e2]^=1; /* A popped stack slot is no longer live. */
    { TheronV1ColdCpu first={.pc=0x5e3a,.sp=0xdf};
      CHECK(!gr_jp_selected_wrapper_owns(&first));
      first.pc=0x5981; first.sp=0xdd;
      CHECK(!gr_jp_selected_wrapper_owns(&first));
      first.pc=0x44fb; first.sp=0xdc;
      CHECK(!gr_jp_selected_wrapper_owns(&first));
      first.pc=0x5e3d; first.sp=0xdf;
      CHECK(!gr_jp_selected_wrapper_owns(&first)); }
    CHECK(gr_jp_selected_caller_step(&x,&a,&cycles) &&
          a.pc==0x5e3au && a.sp==0xe1u && cycles==7u &&
          rd(&x,0x21e2)==0xd0 && rd(&x,0x21e3)==0xd1);
    CHECK(rd(&x,0xd1d2u)==0x72u);
    ar[0]=0x68u; /* $44FB maps $09 + live $2000 to bank $71. */
    unsigned wrapper_steps=0;
    while(a.pc!=0xa47du && wrapper_steps++<100u)
     CHECK(gr_jp_selected_wrapper_owns(&a) &&
           gr_jp_selected_wrapper_step(&x,&a,&cycles) && cycles);
    CHECK(a.pc==0xa47du && a.sp==0xdbu && x.mpr[5]==0x71u &&
          rd(&x,0x21dc)==0x51u && rd(&x,0x21dd)==0x5eu &&
          rd(&x,0x2003)==0x3du && rd(&x,0x2004)==0x5eu);
    CHECK(gr_jp_selected_tile_frame(&x,&a));
    ar[0x1dc]^=1; CHECK(!gr_jp_selected_tile_frame(&x,&a)); ar[0x1dc]^=1;
    ar[0x1e1]^=1; CHECK(!gr_jp_selected_tile_frame(&x,&a)); ar[0x1e1]^=1;
    for(unsigned k=0;k<24;k++)
     wr(&x,0x2f2cu+k,(uint8_t)~rd(&x,0x208eu+k));
    tia=(TheronV1NativeLoadedTia){.src=0x208e,.dst=0x2f2c,.mode=3,
      .len=24,.ratio=3,.left=51,.cpu=a,.active=true};
    memcpy(tia.mpr,x.mpr,sizeof tia.mpr);
    do {r=theron_v1_native_loaded_tia_step(&tia,&x,&a,&clock,100000u);}
    while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
    CHECK(r==THERON_NATIVE_TIA_DONE && a.pc==0xa484u && a.sp==0xdbu);
    for(unsigned k=0;k<24;k++) CHECK(rd(&x,0x2f2cu+k)==rd(&x,0x208eu+k));
    a.pc=0xa484u;
    CHECK(gr_jp_selected_tile_frame(&x,&a));
    /* Execute the tile tail using the authentic clocked transfer above,
     * then the shared character loop with the selected entry stack. */
    a.pc=0xa421u;
    unsigned glyph_steps=0;
    while(a.pc!=0x5e52u && glyph_steps++<10000u)
     CHECK(gr_glyph_loop_execute(&x,&a,&cycles,true,0xdbu) && cycles);
    CHECK(a.pc==0x5e52u && a.sp==0xddu && gr_jp_selected_extra_frame(&x));
    ar[0x1dc]^=1; CHECK(!gr_jp_selected_extra_frame(&x)); ar[0x1dc]^=1;
    CHECK(gr_jsr(&x,&a,0xa48cu) && a.sp==0xdbu &&
          rd(&x,0x21dc)==0x54u && rd(&x,0x21dd)==0x5eu);
    unsigned extra_steps=0;
    while(a.pc!=0xa120u && a.pc!=0xa415u && a.pc!=0x5e55u && extra_steps++<100u)
     CHECK(gr_extra_glyph_step(&x,&a,&cycles,true,0xdbu) && cycles);
    CHECK((a.pc==0xa120u || a.pc==0xa415u || a.pc==0x5e55u));
    if(a.pc!=0x5e55u) {
     CHECK(a.sp==0xd8u && rd(&x,0x21dcu)==0x54u &&
           gr_nested_glyph_frame(&x,true,0xdbu));
     ar[0x1d9]^=1; CHECK(!gr_nested_glyph_frame(&x,true,0xdbu)); ar[0x1d9]^=1;
     unsigned nested_steps=0;
     while(a.pc!=0xa135u && a.pc!=0xa415u && nested_steps++<100u)
      CHECK(gr_nested_glyph_step(&x,&a,&cycles,true,0xdbu) && cycles);
     CHECK(a.pc==0xa135u || a.pc==0xa415u);
     if(a.pc==0xa135u) {
      CHECK(gr_nested_glyph_tii(&tia,&x,&a,true,0xdbu,3u));
      do {r=theron_v1_native_loaded_tia_step(&tia,&x,&a,&clock,100000u);}
      while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
      CHECK(r==THERON_NATIVE_TIA_DONE && a.pc==0xa13cu);
      for(unsigned k=0;k<4;k++)
       CHECK(gr_nested_glyph_tail_step(&x,&a,&cycles,true,0xdbu) && cycles);
      CHECK(a.pc==0xa144u);
      unsigned dispatch_steps=0;
      while(a.pc!=0xa190u && a.pc!=0xa2b6u && dispatch_steps++<100u)
       CHECK(gr_jp_nested_dispatch_step(&x,&a,&cycles,0xdbu) && cycles);
      CHECK(a.pc==0xa190u || a.pc==0xa2b6u);
      if(a.pc==0xa190u) {
       CHECK(gr_jp_bios_tai_begin(&tia,&x,&a,0xdbu,3u));
       do {r=theron_v1_native_loaded_tia_step(&tia,&x,&a,&clock,100000u);}
       while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
       CHECK(r==THERON_NATIVE_TIA_DONE && a.pc==0xa197u &&
             gr_jp_bios_call_step(&x,&a,&cycles,0xdbu) && a.pc==0xe060u);
       /* Return from the separately owned firmware with the original
        * selected glyph frame, then execute the normalization. */
       a.pc=0xa19au; a.sp=(uint8_t)(0xdb-3);
      }
      if(a.pc!=0xa19au) {
       CHECK(gr_jp_compact_address_step(&x,&a,&cycles,0xdbu) && cycles);
       /* The separately owned compact branch is checked at its entry.
        * Exercise the BIOS-return branch with the same original glyph. */
       a.pc=0xa19au;
      }
      uint8_t bank=rd(&x,0x2000u);
      CHECK(theron_v1_scene_cold_bus_set_mpr(&x,4,(uint8_t)(bank+12u)));
      CHECK(gr_jp_post_glyph_frame(&x,0xdbu));
      unsigned normalize_steps=0;
      while(a.pc!=0xa236u && normalize_steps++<100000u) {
       bool ok=a.pc<=0xa208u ? gr_jp_normalize_step(&x,&a,&cycles,0xdbu) :
          gr_jp_glyph_copy_step(&x,&a,&cycles,0xdbu);
       CHECK(ok && cycles);
      }
      CHECK(a.pc==0xa236u && gr_jp_glyph_copy_step(&x,&a,&cycles,0xdbu) &&
            a.pc==0xa357u && a.sp==0xd6u && gr_jp_tile_call_frame(&x,0xdbu));
     }
     /* The nested glyph is a separate owner. Resume its caller with
      * the original wrapper saves still in their live slots. */
     a.pc=0x5e55u; a.sp=0xddu;
    }
    CHECK(a.sp==0xddu);
    while(a.pc!=0xd1d5u && extra_steps++<200u) {
     if(a.pc==0x5e5eu) {
      CHECK(gr_jp_selected_return_tii(&tia,&x,&a,3u));
      do {r=theron_v1_native_loaded_tia_step(&tia,&x,&a,&clock,100000u);}
      while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
      CHECK(r==THERON_NATIVE_TIA_DONE);
     } else CHECK(gr_jp_selected_return_step(&x,&a,&cycles) && cycles);
    }
    CHECK(a.pc==0xd1d5u && a.sp==0xe3u && x.mpr[5]==0x70u);
    /* The descriptor byte is writable. Preserve it and poison the
     * destination independently of the original source bytes. */
    {
     uint8_t prior=rd(&x,0xd1ebu), lo=rd(&x,0x20bau), hi=rd(&x,0x20bbu);
     uint8_t before=rd(&x,0x2089u), after=rd(&x,0x208cu);
     uint8_t sum=(uint8_t)(prior+0x18u);
     wr(&x,0x208au,(uint8_t)~lo); wr(&x,0x208bu,(uint8_t)~hi);
     CHECK(gr_jp_selected_caller_step(&x,&a,&cycles) && cycles==5 && a.pc==0xd1d8u);
     CHECK(gr_jp_selected_caller_step(&x,&a,&cycles) && cycles==2 && a.pc==0xd1d9u);
     CHECK(gr_jp_selected_caller_step(&x,&a,&cycles) && cycles==2 && a.pc==0xd1dbu && a.a==sum);
     CHECK(gr_jp_selected_caller_step(&x,&a,&cycles) && cycles==5 && a.pc==0xd1deu &&
           rd(&x,0xd1ebu)==sum);
     CHECK(gr_jp_selected_caller_tii(&tia,&x,&a,3u));
     do {r=theron_v1_native_loaded_tia_step(&tia,&x,&a,&clock,100000u);}
     while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
     CHECK(r==THERON_NATIVE_TIA_DONE && a.pc==0xd1e5u &&
           rd(&x,0x208au)==lo && rd(&x,0x208bu)==hi &&
           rd(&x,0x2089u)==before && rd(&x,0x208cu)==after);
     CHECK(gr_jp_selected_caller_step(&x,&a,&cycles) && cycles==7 &&
           a.pc==0xd0eau && a.sp==0xe1u && rd(&x,0x21e2u)==0xe7u &&
           rd(&x,0x21e3u)==0xd1u);
     /* Return the actual JSR frame, then enter the next selected glyph
      * wrapper with its distinct $D1EA return word. */
     {
      uint8_t saved=rd(&x,0x21e2u);
      wr(&x,0x21e2u,(uint8_t)(saved^1u));
      CHECK(!theron_v1_native_selected_display_step(&x,&a,&cycles,true));
      wr(&x,0x21e2u,saved);
      unsigned display_steps=0;
      while(a.pc!=0xd1e8u && display_steps++<10000u)
       CHECK(theron_v1_native_selected_display_step(&x,&a,&cycles,true) && cycles);
      CHECK(a.pc==0xd1e8u && a.sp==0xe3u);
     }
     CHECK(gr_jp_selected_caller_step(&x,&a,&cycles) && cycles==7 &&
           a.pc==0x5e3au && a.sp==0xe1u && rd(&x,0x21e2u)==0xeau);
     {unsigned n=0;
      while(a.pc!=0xa47du && n++<100u)
       CHECK(gr_jp_selected_wrapper_step(&x,&a,&cycles) && cycles);
      CHECK(a.pc==0xa47du && gr_jp_selected_tile_frame(&x,&a));
      {uint8_t v=rd(&x,0x21dcu); wr(&x,0x21dcu,(uint8_t)(v^1u));
       CHECK(!gr_jp_selected_tile_tii(&tia,&x,&a,3u)); wr(&x,0x21dcu,v);}
      CHECK(gr_jp_selected_tile_tii(&tia,&x,&a,3u));
      do {r=theron_v1_native_loaded_tia_step(&tia,&x,&a,&clock,100000u);}
      while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
      CHECK(r==THERON_NATIVE_TIA_DONE && a.pc==0xa484u);
      unsigned glyph_steps=0;
      while(a.pc!=0x5e52u && glyph_steps++<10000u)
       CHECK(gr_jp_selected_tile_step(&x,&a,&cycles) && cycles);
      CHECK(a.pc==0x5e52u && a.sp==0xddu && gr_jp_selected_extra_frame(&x));
      CHECK(gr_jsr(&x,&a,0xa48cu));
      if(mode==2u) {
       TheronV1SceneColdMappedBus saved=x;
       TheronV1ColdCpu saved_cpu=a;
       uint8_t saved_ram[8192]; memcpy(saved_ram,ar,sizeof saved_ram);
       unsigned steps=0; bool far=false;
       while(steps++<20000u) {
        if(a.pc==0x5e55u) break;
        /* Exercise the alternate nested address branch with controlled
         * zero-page inputs; the code and enclosing frame remain authentic. */
        if((sample&1u) && a.pc==0xa120u && a.sp==0xd8u) {
         wr(&x,0x2007u,0x0bu); wr(&x,0x209fu,0u);
        }
        unsigned n=0; GrJpLiveResult z=gr_jp_live_glyph_step(&x,&a,&n);
        if(z==GR_JP_LIVE_TRANSFER) {
         CHECK(gr_jp_live_glyph_transfer(&tia,&x,&a,3u));
         do {r=theron_v1_native_loaded_tia_step(&tia,&x,&a,&clock,100000u);}
         while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
         CHECK(r==THERON_NATIVE_TIA_DONE);
        } else if(z==GR_JP_LIVE_FAR) {
         CHECK(n==7 && a.pc==0x45ddu && a.sp==0xd0u &&
               rd(&x,0x21d1u)==0xebu && rd(&x,0x21d2u)==0x5du);
         far=true; break;
        } else {
         CHECK(z==GR_JP_LIVE_STEP && n);
        }
       }
       CHECK((sample&1u) ? far : (!far && a.pc==0x5e55u && a.sp==0xddu));
       x=saved; a=saved_cpu; memcpy(ar,saved_ram,sizeof saved_ram);
      }
      a.pc=0x5e55u; a.sp=0xddu; /* separately owned extra glyph */
      unsigned ret_steps=0;
      while(a.pc!=0xd1efu && ret_steps++<100u) {
       if(a.pc==0x5e5eu) {
        CHECK(gr_jp_selected_return_tii(&tia,&x,&a,3u));
        do {r=theron_v1_native_loaded_tia_step(&tia,&x,&a,&clock,100000u);}
        while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
        CHECK(r==THERON_NATIVE_TIA_DONE);
       } else CHECK(gr_jp_selected_return_step(&x,&a,&cycles) && cycles);
      }
      CHECK(a.pc==0xd1efu && a.sp==0xe3u);
      CHECK(gr_jp_selected_caller_step(&x,&a,&cycles) && cycles==7 &&
            a.pc==0x4578u && a.sp==0xe5u);
      /* The enclosing far trampoline restores its inline descriptor. */
      wr(&x,0x20d6u,0x20u); wr(&x,0x231fu,7u);
      unsigned restore_steps=0;
      while(a.pc!=0xd15du && restore_steps++<80u)
       CHECK(theron_v1_native_game_command_reference_restore_step(&x,&a,true,&cycles) && cycles);
      CHECK(a.pc==0xd15du && a.sp==0xe7u);
      unsigned prefix_steps=0;
      while(a.pc!=0xd181u && prefix_steps++<10000u) {
       if(a.pc>=0x5a74u && a.pc<=0x5abcu)
        CHECK(theron_v1_native_selected_display_step(&x,&a,&cycles,true) && cycles);
       else CHECK(gr_jp_selected_post_reverse_step(&x,&a,&cycles) && cycles);
      }
      CHECK(a.pc==0xd181u && a.sp==0xe7u);
      {uint8_t v=rd(&x,0xd181u); wr(&x,0xd181u,(uint8_t)(v^1u));
       CHECK(!gr_jp_selected_post_setup_step(&x,&a,&cycles)); wr(&x,0xd181u,v);}
      for(unsigned call=0;call<2;call++) {
       unsigned setup_steps=0;
       while(a.pc!=0x453au && setup_steps++<100u)
        CHECK(gr_jp_selected_post_setup_step(&x,&a,&cycles) && cycles);
       CHECK(a.pc==0x453au && a.sp==0xe3u &&
             rd(&x,0x21e4u)==0xa8u && rd(&x,0x21e5u)==0xd1u &&
             rd(&x,0x21e6u)==(call?0x9eu:0x84u) && rd(&x,0x21e7u)==0xd1u);
       unsigned helper_steps=0;
       while(a.pc!=0xd1aau && helper_steps++<100u)
        CHECK(theron_v1_native_game_command_helper_step(&x,&a,true,&cycles) && cycles);
       CHECK(a.pc==0xd1aau && a.sp==0xe3u);
       /* The following local body owns the synthetic mapper and BSR
        * return frames. Check both before resuming the second caller. */
       if(!call) { uint8_t lo=pop(&x,&a),hi=pop(&x,&a);
        CHECK((lo|((unsigned)hi<<8))==0x4577u);
        lo=pop(&x,&a); hi=pop(&x,&a);
        CHECK((lo|((unsigned)hi<<8))==0xd184u);
        a.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); }
      }
      /* Execute the real post-helper body and clock the two-byte TII.
       * The source and stack originate in the preceding composed path. */
      {uint8_t v=rd(&x,0xd1aau); wr(&x,0xd1aau,(uint8_t)(v^1u));
       CHECK(!gr_jp_selected_post_body_step(&x,&a,&cycles)); wr(&x,0xd1aau,v);}
      {unsigned n=0;
       while(a.pc!=0xd1c2u && n++<32u)
        CHECK(gr_jp_selected_post_body_step(&x,&a,&cycles) && cycles);}
      CHECK(a.pc==0xd1c2u && a.sp==0xe3u);
      {uint8_t s0=rd(&x,0x208cu),s1=rd(&x,0x208du);
       uint8_t before=rd(&x,0x20b9u),after=rd(&x,0x20bcu);
       wr(&x,0x20bau,(uint8_t)~s0); wr(&x,0x20bbu,(uint8_t)~s1);
       CHECK(gr_jp_selected_post_body_tii(&tia,&x,&a,3u));
       do {r=theron_v1_native_loaded_tia_step(&tia,&x,&a,&clock,100000u);}
       while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
       CHECK(r==THERON_NATIVE_TIA_DONE && a.pc==0xd1c9u &&
             rd(&x,0x20bau)==s0 && rd(&x,0x20bbu)==s1 &&
             rd(&x,0x20b9u)==before && rd(&x,0x20bcu)==after);}
      CHECK(gr_jp_selected_post_body_step(&x,&a,&cycles) && cycles==7 &&
            a.pc==0x43bfu && a.sp==0xe1u && rd(&x,0x21e2u)==0xcbu &&
            rd(&x,0x21e3u)==0xd1u);
      {uint8_t v=rd(&x,0x43bfu); wr(&x,0x43bfu,(uint8_t)(v^1u));
       CHECK(!gr_jp_selected_post_map_step(&x,&a,&cycles)); wr(&x,0x43bfu,v);}
      CHECK(a.pc==0x43bfu && a.sp==0xe1u);
      {uint8_t v=rd(&x,0x27a1u);
       CHECK(gr_jp_selected_post_map_step(&x,&a,&cycles) && cycles==5 &&
             a.pc==0x43c2u && a.a==v);
       CHECK(gr_jp_selected_post_map_step(&x,&a,&cycles) && cycles==4 && a.pc==0x43c4u);
       CHECK(gr_jp_selected_post_map_step(&x,&a,&cycles) && cycles==7 &&
             a.pc==0xd1ccu && a.sp==0xe3u);
       CHECK(gr_jp_selected_post_map_step(&x,&a,&cycles) && cycles==8 &&
             a.pc==0xd1e5u && a.sp==0xe1u && rd(&x,0x21e2u)==0xcdu &&
             rd(&x,0x21e3u)==0xd1u);
       CHECK(gr_jp_selected_post_map_step(&x,&a,&cycles) && cycles==7 &&
             a.pc==0xd0eau && a.sp==0xdfu && rd(&x,0x21e0u)==0xe7u &&
             rd(&x,0x21e1u)==0xd1u);}
      }
     wr(&x,0xd1ebu,prior);
    }
    wr(&x,0xd1d2u,prior_inline);
   }
   free(vdc);
  }
 }
 ok=true;
done:if(f)fclose(f);free(raw);free(ar);free(br);free(ac);free(bc);return ok;
}
int main(void)
{const char *j=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*u=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!j||!u)return 77;
 return !(run(j,THERON_TRACK02_MD5_JP_BIN,true)&&run(u,THERON_TRACK02_MD5_US_BIN,false));}
