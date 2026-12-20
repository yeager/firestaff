#include "theron_v1_startup_draw_cc87.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_scene_media_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define C(x) do { if(!(x)) {fprintf(stderr,"FAIL %d %s pc=%04x sp=%02x\n",__LINE__,#x,c.pc,c.sp); goto done;} } while(0)
static void w(uint8_t *r,unsigned a,unsigned v)
{r[a&8191]=v; r[(a+1)&8191]=v>>8;}
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
/* Independent opcode oracle for the original $CE68 drawing loop.
 * Calls leave the loop and are compared at their actual entry points. */
static uint8_t oracle_read(TheronV1SceneColdMappedBus *b,uint16_t a)
{
 uint8_t v=0;
 if(!theron_v1_scene_cold_bus_read(b,a,&v)) abort();
 return v;
}
static void oracle_write(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ if(!theron_v1_scene_cold_bus_write(b,a,v)) abort(); }
static uint8_t oracle_fetch(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{ return oracle_read(b,c->pc++); }
static void oracle_nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&0x7du)|(v&0x80u)|(v?0u:2u)); }
static void oracle_push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ oracle_write(b,(uint16_t)(0x2100u|c->sp),v); --c->sp; }
static uint8_t oracle_pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{ return oracle_read(b,(uint16_t)(0x2100u|++c->sp)); }
static unsigned oracle_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
 uint8_t op=oracle_fetch(b,c),z,v,old; unsigned sum; uint16_t a,ret;
 switch(op) {
 case 0xc2: c->y=0; return 2; /* CLY */
 case 0xb1:
  z=oracle_fetch(b,c);
  a=(uint16_t)(oracle_read(b,0x2000u|z)|
      ((unsigned)oracle_read(b,0x2000u|(uint8_t)(z+1u))<<8));
  c->a=oracle_read(b,(uint16_t)(a+c->y)); oracle_nz(c,c->a); return 7;
 case 0xc9: case 0xe0:
  v=oracle_fetch(b,c); old=op==0xc9?c->a:c->x;
  c->p=(uint8_t)((c->p&0xfeu)|(old>=v));
  oracle_nz(c,(uint8_t)(old-v)); return 2;
 case 0xd0: case 0xf0: case 0x90: case 0xb0: case 0x80: case 0x10: {
  int8_t delta=(int8_t)oracle_fetch(b,c);
  bool take=op==0x80 || (op==0x10 && !(c->p&0x80u)) || (op==0xd0 && !(c->p&2u)) ||
      (op==0xf0 && (c->p&2u)) || (op==0x90 && !(c->p&1u)) ||
      (op==0xb0 && (c->p&1u));
  if(take) { c->pc=(uint16_t)(c->pc+delta); return 4; }
  return 2;
 }
 case 0xc8: ++c->y; oracle_nz(c,c->y); return 2;
 case 0xa0: c->y=oracle_fetch(b,c); oracle_nz(c,c->y); return 2;
 case 0xa6: case 0xa4:
  z=oracle_fetch(b,c); v=oracle_read(b,0x2000u|z);
  if(op==0xa6) c->x=v; else c->y=v;
  oracle_nz(c,v); return 4;
 case 0xaa: c->x=c->a; oracle_nz(c,c->x); return 2;
 case 0xca: --c->x; oracle_nz(c,c->x); return 2;
 case 0x29: z=oracle_fetch(b,c); c->a&=z; oracle_nz(c,c->a); return 2;
 case 0x4a: c->p=(uint8_t)((c->p&0xfeu)|(c->a&1u)); c->a>>=1;
  oracle_nz(c,c->a); return 2;
 case 0x64: z=oracle_fetch(b,c); oracle_write(b,0x2000u|z,0); return 4;
 case 0x26:
  z=oracle_fetch(b,c); a=(uint16_t)(0x2000u|z); v=oracle_read(b,a);
  old=(uint8_t)(v<<1)|(c->p&1u);
  c->p=(uint8_t)((c->p&0xfeu)|(v>>7)); oracle_write(b,a,old);
  oracle_nz(c,old); return 6;
 case 0xe4:
  z=oracle_fetch(b,c); v=oracle_read(b,0x2000u|z);
  c->p=(uint8_t)((c->p&0xfeu)|(c->x>=v)); oracle_nz(c,(uint8_t)(c->x-v)); return 4;
 case 0xa5:
  z=oracle_fetch(b,c); c->a=oracle_read(b,0x2000u|z); oracle_nz(c,c->a); return 4;
 case 0x85:
  z=oracle_fetch(b,c); oracle_write(b,0x2000u|z,c->a); return 4;
 case 0x38: c->p|=1u; return 2;
 case 0x18: c->p&=0xfeu; return 2;
 case 0x65: case 0xe5: case 0xe9: case 0x69:
  z=oracle_fetch(b,c); v=(op==0xe9 || op==0x69)?z:oracle_read(b,0x2000u|z); old=c->a;
  if(op!=0x65 && op!=0x69) v=(uint8_t)~v;
  sum=old+v+(c->p&1u); c->a=(uint8_t)sum;
  c->p=(uint8_t)((c->p&0xbeu)|(sum>255u?1u:0u)|
      ((~(old^v)&(old^c->a)&0x80u)?0x40u:0u));
  oracle_nz(c,c->a); return (op==0xe9 || op==0x69)?2:4;
 case 0xa8: c->y=c->a; oracle_nz(c,c->y); return 2;
 case 0xb9:
  z=oracle_fetch(b,c); v=oracle_fetch(b,c);
  a=(uint16_t)((z|((unsigned)v<<8))+c->y);
  c->a=oracle_read(b,a); oracle_nz(c,c->a); return 5;
 case 0x08: oracle_push(b,c,c->p|0x10u); return 3;
 case 0x48: oracle_push(b,c,c->a); return 3;
 case 0x68: c->a=oracle_pop(b,c); oracle_nz(c,c->a); return 4;
 case 0x28: c->p=oracle_pop(b,c)&(uint8_t)~0x10u; return 4;
 case 0x53:
  v=oracle_fetch(b,c);
  for(unsigned i=0;i<8;i++) if(v&(1u<<i))
   if(!theron_v1_scene_cold_bus_set_mpr(b,i,c->a)) abort();
  return 5;
 case 0x0a:
  c->p=(uint8_t)((c->p&0xfeu)|(c->a>>7)); c->a<<=1;
  oracle_nz(c,c->a); return 2;
 case 0x05:
  z=oracle_fetch(b,c); c->a|=oracle_read(b,0x2000u|z); oracle_nz(c,c->a); return 4;
 case 0xc6: case 0xe6:
  z=oracle_fetch(b,c); a=(uint16_t)(0x2000u|z);
  v=(uint8_t)(oracle_read(b,a)+(op==0xe6?1:-1));
  oracle_write(b,a,v); oracle_nz(c,v); return 6;
 case 0xa9: c->a=oracle_fetch(b,c); oracle_nz(c,c->a); return 2;
 case 0x20:
  v=oracle_fetch(b,c); z=oracle_fetch(b,c); ret=(uint16_t)(c->pc-1u);
  oracle_push(b,c,(uint8_t)(ret>>8)); oracle_push(b,c,(uint8_t)ret);
  c->pc=(uint16_t)(v|((unsigned)z<<8)); return 7;
 case 0x4c:
  v=oracle_fetch(b,c); z=oracle_fetch(b,c);
  c->pc=(uint16_t)(v|((unsigned)z<<8)); return 4;
 case 0x60:
  v=oracle_pop(b,c); z=oracle_pop(b,c);
  c->pc=(uint16_t)((v|((unsigned)z<<8))+1u); return 7;
 default: fprintf(stderr,"unexpected oracle opcode %02x\n",op); abort();
 }
}
static bool compare_ce68(const uint8_t *ram,const uint8_t *cd,
    const uint8_t *backup,const uint8_t *mpr,bool jp)
{
 uint8_t *ar=malloc(8192),*br=malloc(8192),*ac=malloc(262144),*bc=malloc(262144);
 uint8_t ab[2048],bb[2048]; bool ok=false;
 if(!ar||!br||!ac||!bc) goto done;
 for(unsigned scenario=0;scenario<9;scenario++) {
  memcpy(ar,ram,8192); memcpy(ac,cd,262144); memcpy(ab,backup,2048);
  ar[0x3a]=0; ar[0x3b]=0x28;
  ar[0x800]=scenario==0?0xff:0; ar[0x801]=scenario==0?0xff:0;
  ar[0x802]=scenario==1?0:0xff; ar[0x803]=scenario==1?0:0xff;
  ar[0x804]=ar[0x805]=0xff;
  ar[0xb6]=(uint8_t)(scenario==2?0:3); ar[0xb7]=(uint8_t)(scenario==3?0xff:1);
  ar[0xb8]=3; ar[0xb9]=1; ar[0xba]=1; ar[0xbb]=(uint8_t)scenario;
  /* Exercise mixed marker bytes and pointer carry across a page. */
  if(scenario>=5) {
   unsigned off=scenario==5?0x8feu:0x800u;
   ar[0x3a]=(uint8_t)off; ar[0x3b]=(uint8_t)((0x2000u|off)>>8);
   ar[off]=(scenario==7)?0:0xff; ar[off+1u]=(scenario==8)?0xff:0;
   ar[off+2u]=ar[off+3u]=0xff;
   if(scenario==5) {
    ar[0xb6]=0; ar[0xb7]=0; ar[0xb8]=1; ar[0xb9]=0; ar[0xba]=3;
    ar[0x901]=ar[0x902]=0xff;
   }
  }
  memcpy(br,ar,8192); memcpy(bc,ac,262144); memcpy(bb,ab,2048);
  TheronV1SceneColdBusStorage as={ar,8192,ac,262144,ab,2048,NULL,0,NULL,NULL,NULL};
  TheronV1SceneColdBusStorage bs={br,8192,bc,262144,bb,2048,NULL,0,NULL,NULL,NULL};
  TheronV1SceneColdMappedBus a={0},b={0};
  if(!theron_v1_scene_cold_bus_bind(&a,&as,mpr,false) ||
     !theron_v1_scene_cold_bus_bind(&b,&bs,mpr,false)) goto done;
  TheronV1ColdCpu x={.pc=0xce68,.sp=0xd4,.p=0},y=x;
  unsigned i;
  for(i=0;i<200 && x.pc>=0xce68u && x.pc<=0xcebcu;i++) {
   unsigned actual=0;
   if(!theron_v1_startup_draw_ce68_step(&a,&x,jp,&actual)) goto done;
   unsigned expected=oracle_step(&b,&y);
   if(actual!=expected || x.pc!=y.pc || x.sp!=y.sp || x.p!=y.p ||
      x.a!=y.a || x.x!=y.x || x.y!=y.y ||
      memcmp(ar,br,8192) || memcmp(ac,bc,262144) || memcmp(ab,bb,2048)) {
    fprintf(stderr,"CE68 differential mismatch scenario=%u step=%u pc=%04x/%04x cycles=%u/%u\n",
       scenario,i,x.pc,y.pc,actual,expected); goto done;
   }
  }
  if(i==200) goto done;
 }
 ok=true;
done:
 free(ar); free(br); free(ac); free(bc); return ok;
}

static bool compare_ce29(const uint8_t *ram,const uint8_t *cd,
    const uint8_t *backup,const uint8_t *mpr,TheronV1ColdCpu initial,bool jp)
{
 uint8_t *ar=malloc(8192),*br=malloc(8192),*ac=malloc(262144),*bc=malloc(262144);
 uint8_t ab[2048],bb[2048]; bool ok=false;
 if(!ar||!br||!ac||!bc) goto done;
 for(unsigned scenario=0;scenario<8;scenario++) {
  memcpy(ar,ram,8192); memcpy(ac,cd,262144); memcpy(ab,backup,2048);
  ar[0xbb]=(uint8_t)(scenario==7?0x80:scenario);
  ar[0xb8]=(uint8_t)(scenario==6?2:7); ar[0xb9]=(uint8_t)(scenario==7?0:3);
  memcpy(br,ar,8192); memcpy(bc,ac,262144); memcpy(bb,ab,2048);
  TheronV1SceneColdBusStorage as={ar,8192,ac,262144,ab,2048,NULL,0,NULL,NULL,NULL};
  TheronV1SceneColdBusStorage bs={br,8192,bc,262144,bb,2048,NULL,0,NULL,NULL,NULL};
  TheronV1SceneColdMappedBus a={0},b={0};
  if(!theron_v1_scene_cold_bus_bind(&a,&as,mpr,false) ||
     !theron_v1_scene_cold_bus_bind(&b,&bs,mpr,false)) goto done;
  TheronV1ColdCpu x=initial;
  x.a=(uint8_t)(scenario==7?0x80:scenario);
  x.x=(uint8_t)(scenario==6?0x80:0);
  TheronV1ColdCpu y=x;
  unsigned i;
  for(i=0;i<100 && x.pc!=0xce51u;i++) {
   unsigned actual=0;
   if(!theron_v1_startup_draw_ce24_step(&a,&x,jp,&actual)) goto done;
   unsigned expected=oracle_step(&b,&y);
   if(actual!=expected || x.pc!=y.pc || x.sp!=y.sp || x.p!=y.p ||
      x.a!=y.a || x.x!=y.x || x.y!=y.y || memcmp(a.mpr,b.mpr,8) ||
      memcmp(ar,br,8192) || memcmp(ac,bc,262144) || memcmp(ab,bb,2048)) {
    fprintf(stderr,"CE29 differential mismatch scenario=%u step=%u pc=%04x/%04x cycles=%u/%u\n",
       scenario,i,x.pc,y.pc,actual,expected); goto done;
   }
  }
  if(i==100) goto done;
 }
 ok=true;
done:
 free(ar); free(br); free(ac); free(bc); return ok;
}
/* Compare the US positive command against independently fetched source
 * instructions. Controlled descriptors exercise both coordinate branches and
 * selector shifts. Stop at the next separately owned drawing call or exit. */
static bool compare_us_positive(const uint8_t *ram,const uint8_t *cd,
    const uint8_t *backup)
{
 uint8_t *ar=malloc(8192),*br=malloc(8192),*ac=malloc(262144),*bc=malloc(262144);
 uint8_t ab[2048],bb[2048]; bool ok=false;
 if(!ar||!br||!ac||!bc) goto done;
 const uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x69,0x6a,0x6f,0};
 for(unsigned scenario=0;scenario<10;scenario++) {
  memcpy(ar,ram,8192); memcpy(ac,cd,262144); memcpy(ab,backup,2048);
  w(ar,0x1e2,0x4627); ar[0x1e4]=0x6e; w(ar,0x1e5,0xc478);
  w(ar,0x1dc,0x457d); w(ar,0x1de,0xd107); w(ar,0x1e0,0x457d); w(ar,0x1eb,0x4627); ar[0x1ed]=0x6a;
  w(ar,0x1ee,0x5d91); w(ar,0x1f0,0xcdcf); w(ar,0x1f3,0x457d);
  w(ar,0x1f5,0xccbc); w(ar,0x1f7,0x457d); w(ar,0x1f9,0x4627);
  ar[0x1fb]=0x69; w(ar,0x1fc,0x4207); w(ar,0x1fe,0x403f);
  ar[0x3a]=0x40; ar[0x3b]=0x20; ar[0x4e]=(uint8_t)(scenario%4u<<3);
  ar[0x45]=0x0c; ar[0x3e]=(scenario&1u)?0x0c:0x0d;
  ar[0x29]=(scenario==9)?0xff:(uint8_t)(scenario%4u); ar[0xb8]=0;
  memcpy(br,ar,8192); memcpy(bc,ac,262144); memcpy(bb,ab,2048);
  TheronV1SceneColdBusStorage as={ar,8192,ac,262144,ab,2048,NULL,0,NULL,NULL,NULL};
  TheronV1SceneColdBusStorage bs={br,8192,bc,262144,bb,2048,NULL,0,NULL,NULL,NULL};
  TheronV1SceneColdMappedBus a={0},b={0};
  if(!theron_v1_scene_cold_bus_bind(&a,&as,mpr,false) ||
     !theron_v1_scene_cold_bus_bind(&b,&bs,mpr,false)) goto done;
  TheronV1ColdCpu x={.pc=0xd0e2,.sp=0xdf},y=x;
  unsigned i;
  for(i=0;i<200 && x.pc!=0xcf8fu && x.pc!=0xd10cu;i++) {
   unsigned actual=0;
   if(!theron_v1_native_game_command_third_positive_step(&a,&x,&actual)) {
    fprintf(stderr,"US positive rejected scenario=%u pc=%04x sp=%02x\n",scenario,x.pc,x.sp);
    goto done;
   }
   unsigned expected=oracle_step(&b,&y);
   if(actual!=expected || x.pc!=y.pc || x.sp!=y.sp || x.p!=y.p ||
      x.a!=y.a || x.x!=y.x || x.y!=y.y || memcmp(a.mpr,b.mpr,8) ||
      memcmp(ar,br,8192) || memcmp(ac,bc,262144) || memcmp(ab,bb,2048)) {
    fprintf(stderr,"US positive differential mismatch scenario=%u step=%u pc=%04x/%04x cycles=%u/%u\n",
       scenario,i,x.pc,y.pc,actual,expected); goto done;
   }
  }
  if(i==200) goto done;
 }
 ok=true;
done:
 free(ar); free(br); free(ac); free(bc); return ok;
}
/* Compare the post-helper path with independently fetched original opcodes. */
static bool compare_cc87(const uint8_t *ram,uint8_t *cd,uint8_t *backup,
    const uint8_t *mpr,TheronV1ColdCpu initial,bool jp)
{
 uint8_t ar[8192],br[8192];
 for(unsigned branch=0;branch<2;branch++) {
  memcpy(ar,ram,sizeof ar); memcpy(br,ram,sizeof br);
  TheronV1SceneColdBusStorage as={ar,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
  TheronV1SceneColdBusStorage bs={br,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
  TheronV1SceneColdMappedBus a={0},b={0};
  if(!theron_v1_scene_cold_bus_bind(&a,&as,mpr,false) ||
     !theron_v1_scene_cold_bus_bind(&b,&bs,mpr,false)) return false;
  TheronV1ColdCpu x=initial,y=initial;
  x.a=y.a=branch?0x0f:0;
  unsigned i;
  for(i=0;i<5 && x.pc>=0xcc8bu && x.pc<=0xcc91u;i++) {
   unsigned actual;
   if(!theron_v1_startup_draw_cc87_step(&a,&x,jp,&actual)) return false;
   unsigned expected=oracle_step(&b,&y);
   if(actual!=expected || x.pc!=y.pc || x.sp!=y.sp || x.p!=y.p ||
      x.a!=y.a || x.x!=y.x || x.y!=y.y || memcmp(ar,br,sizeof ar)) return false;
  }
  if(x.pc!=(branch?(jp?0x5026u:0x502bu):0xcc94u)) return false;
 }
 return true;
}
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; TheronV1ColdCpu c={.pc=0xce24,.sp=0xd6,.a=0x44,.p=0};
 FILE *f=fopen(path,"rb"); uint8_t *raw=NULL,*ram=NULL,*cd=NULL; uint8_t backup[2048]={0};
 C(f && !fseek(f,0,SEEK_END)); long n=ftell(f);
 C(n>0 && !fseek(f,0,SEEK_SET)); raw=malloc(n); ram=calloc(1,8192); cd=calloc(1,262144);
 C(raw && ram && cd && fread(raw,1,n,f)==(size_t)n);
 fclose(f); f=NULL;
 C(theron_v1_track02_raw_bytes_match_md5(raw,n,md5));
 size_t base=jp?0x81800:0x82000;
 for(unsigned i=0;i<32*8192;i++) {size_t o=base+i, q=o/2048*2352+16+o%2048; C(q<(size_t)n); cd[i]=raw[q];}
 uint8_t mpr[]={0xff,0xf8,0x68,0x75,0x69,0x6a,0x6e,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus b={0}; C(theron_v1_scene_cold_bus_bind(&b,&storage,mpr,false));
 if(!jp) C(compare_us_positive(ram,cd,backup));
 w(ram,0x1d7,jp?0x4621:0x4627); ram[0x1d9]=0x6f;
 w(ram,0x1da,0xd01c); w(ram,0x1dc,jp?0x4577:0x457d); w(ram,0x1de,0xd0a9);
 ram[0]=0x68; ram[0xd6]=0x80; unsigned cyc; uint8_t lo,hi;
 C(theron_v1_startup_draw_ce24_step(&b,&c,jp,&cyc) && c.pc==0xce25 && c.x==0 && cyc==2);
 C(theron_v1_startup_draw_ce24_step(&b,&c,jp,&cyc) && c.pc==(jp?0x453a:0x4540) && c.sp==0xd4 && cyc==7);
 unsigned steps=0;
 while(c.pc!=(jp?0x4578:0x457e) && steps++<100) {
  C(theron_v1_native_game_command_helper_step(&b,&c,jp,&cyc));
  if(c.pc==0xce29) break;
 }
 C(c.pc==0xce29 && c.sp==0xd4);
 C(compare_ce29(ram,cd,backup,b.mpr,c,jp));
 /* The inline length is skipped. The helper leaves its synthetic
  * return beneath the resumed instruction stream. */
 C(dc_word(&b,0x21d5,jp?0x4577:0x457d));
 steps=0;
 while(c.pc!=0xce51u && steps++<100u)
  C(theron_v1_startup_draw_ce24_step(&b,&c,jp,&cyc));
 C(c.pc==0xce51u && c.sp==0xd4u);
 Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); C(vdc);
 TheronV1VdcDisplayClock display={0}; TheronV1HostLineClock line={0};
 TheronV1AdpcmSchedule adpcm={0}; TheronV1HostAudioClockBridge clock={0};
 uint8_t control=0; theron_v1_vdc_device_init(vdc);
 C(theron_v1_vdc_display_frame_begin(&display,vdc));
 C(theron_v1_adpcm_schedule_init(&adpcm,44100));
 C(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
 C(theron_v1_host_audio_clock_bind(&clock,&line,&adpcm));
 ram[0xb8]=0x12; ram[0xb9]=0x34;
 TheronV1NativeLoadedTia tia={0};
 C(theron_v1_startup_draw_ce24_transfer_begin(&tia,&b,&c,jp,3));
 TheronV1NativeTiaResult tr;
 unsigned ticks=0;
 do { tr=theron_v1_native_loaded_tia_step(&tia,&b,&c,&clock,100000u); }
 while(tr==THERON_NATIVE_TIA_STEP && ticks++<50u);
 C(tr==THERON_NATIVE_TIA_DONE && c.pc==0xce58u && c.sp==0xd4u);
 C(line.master.elapsed_master==29u*3u && ram[0xb6]==0x12 && ram[0xb7]==0x34);
 free(vdc);
 steps=0;
 while(c.pc!=(jp?0x5146u:0x514bu) && steps++<20u)
  C(theron_v1_startup_draw_ce24_step(&b,&c,jp,&cyc));
 C(c.sp==0xd2u && dc_word(&b,0x21d3,0xce67u));
 /* Enter the real interior builder and retain the selected
  * caller frame across mapper and product subroutines. */
 TheronV1NativeSceneTileHelperSource tile={0};
 C(theron_v1_native_scene_tile_helper_read(raw,n,md5,&tile));
 ram[0x1d3]^=1u; bool finished=false;
 C(!theron_v1_startup_draw_ce24_builder_step(&tile,&b,&c,jp,&cyc,&finished));
 ram[0x1d3]^=1u;
 steps=0;
 while(!finished && steps++<20000u)
  C(theron_v1_startup_draw_ce24_builder_step(&tile,&b,&c,jp,&cyc,&finished));
 C(finished && c.pc==0xce68u && c.sp==0xd4u);
 C(compare_ce68(ram,cd,backup,b.mpr,jp));
 /* An empty marker takes the graphics handoff, not an RTS. */
 ram[0x3a]=0; ram[0x3b]=0x28; ram[0x800]=0xff; ram[0x801]=0xff;
 ram[0xb8]=ram[0xb6]=3; ram[0xb9]=ram[0xb7]=1; ram[0xbb]=0;
 ram[0x1d5]^=1; C(!theron_v1_startup_draw_ce68_step(&b,&c,jp,&cyc)); ram[0x1d5]^=1;
 uint8_t *code=cd+6*8192+(0xce68&8191);
 *code^=1; C(!theron_v1_startup_draw_ce68_step(&b,&c,jp,&cyc)); *code^=1;
 steps=0;
 while(c.pc!=0xcebfu && steps++<50u)
  C(theron_v1_startup_draw_ce68_step(&b,&c,jp,&cyc));
 C(c.pc==0xcebfu && c.sp==0xd4u && ram[0x36]==0 && ram[0x37]==0);
 /* A nonempty slot advances the pointer and count, then calls the
  * next slot service. Re-enter at its actual return to exercise RTS. */
 c.pc=0xce68; ram[0x3a]=0; ram[0x3b]=0x28;
 ram[0x800]=0; ram[0x801]=0; ram[0xb6]=2; ram[0xb7]=0; ram[0xba]=1;
 steps=0;
 while(c.pc!=0xcc87u && steps++<80u)
  C(theron_v1_startup_draw_ce68_step(&b,&c,jp,&cyc));
 C(c.pc==0xcc87u && c.sp==0xd2u && dc_word(&b,0x21d3,0xceacu));
 C(ram[0x3a]==1 && ram[0xb6]==0);
 /* The selected slot's inline helper retains its synthetic gateway word. */
 ram[0x1d3]^=1;
 C(!theron_v1_startup_draw_cc87_step(&b,&c,jp,&cyc));
 ram[0x1d3]^=1;
 C(theron_v1_startup_draw_cc87_step(&b,&c,jp,&cyc) &&
   c.pc==(jp?0x453au:0x4540u) && c.sp==0xd0u && cyc==7);
 steps=0;
 while(c.pc!=0xcc8bu && steps++<100u)
  C(theron_v1_native_game_command_helper_step(&b,&c,jp,&cyc));
 C(c.pc==0xcc8bu && c.sp==0xd0u && dc_word(&b,0x21d1,jp?0x4577:0x457d));
 C(compare_cc87(ram,cd,backup,b.mpr,c,jp));
 c.sp=0xd4; c.pc=0xcead; ram[0x36]=0xff; ram[0x37]=0xff;
 steps=0;
 while(c.pc!=(jp?0x4578u:0x457eu) && steps++<20u)
  C(theron_v1_startup_draw_ce68_step(&b,&c,jp,&cyc));
 C(c.pc==(jp?0x4578u:0x457eu) && c.sp==0xd6u);
 /* Resume the selected routine's RTS to its synthetic return. */
 ram[0]=0x68; ram[0xd6]=0x80; ram[0x37f]=6;
 steps=0;
 while(c.pc!=(jp?0x4622u:0x4628u) && steps++<50u)
  C(theron_v1_native_game_command_reference_restore_step(&b,&c,jp,&cyc));
 C(c.pc==(jp?0x4622u:0x4628u) && c.sp==0xd8u);
 /* Alternate ground caller: two saved bytes, same inline helper. */
 memset(ram,0,8192); b.mpr[6]=0x6b;
 w(ram,0x1ea,jp?0xc819:0xc827); w(ram,0x1ec,jp?0x4577:0x457d);
 w(ram,0x1ee,jp?0x4621:0x4627); ram[0x1f0]=0x6a;
 w(ram,0x1f1,jp?0xce0b:0xce1e); w(ram,0x1f3,jp?0x4577:0x457d);
 w(ram,0x1f5,jp?0xcca9:0xccbc); w(ram,0x1f7,jp?0x4577:0x457d);
 w(ram,0x1f9,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 w(ram,0x1fc,jp?0x4204:0x4207); w(ram,0x1fe,0x403f);
 ram[0xd6]=0x80; c=(TheronV1ColdCpu){.pc=jp?0xc81e:0xc82c,.sp=0xe9};
 C(dc_push(&b,&c,jp?0xc8:0xc8)&&dc_push(&b,&c,jp?0x20:0x2e));
 c.pc=jp?0x453a:0x4540;
 ram[0x1ea]^=1;
 C(!theron_v1_native_game_command_helper_step(&b,&c,jp,&cyc));
 ram[0x1ea]^=1;
 steps=0;
 while(c.pc!=(jp?0xc822u:0xc830u) && steps++<100u)
  C(theron_v1_native_game_command_helper_step(&b,&c,jp,&cyc));
 C(c.sp==0xe7u && dc_word(&b,0x21e8,jp?0x4577:0x457d));
 C(dc_pop(&b,&c,&lo)&&dc_pop(&b,&c,&hi));
 c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
 C(c.pc==(jp?0x4578u:0x457eu) && c.sp==0xe9u);
 ram[0xd6]=0x80; ram[0x37f]=2;
 steps=0;
 while(c.pc!=(jp?0xc81au:0xc828u) && steps++<50u)
  C(theron_v1_native_game_command_reference_restore_step(&b,&c,jp,&cyc));
 C(c.sp==0xebu);
 ok=true;
done:
 if(f) fclose(f); free(raw); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *j=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*u=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!j||!u) return 77;
 return !(run(j,THERON_TRACK02_MD5_JP_BIN,true)&&run(u,THERON_TRACK02_MD5_US_BIN,false));
}
