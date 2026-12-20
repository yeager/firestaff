#include "theron_v1_startup_us_tile_caller.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_vdc_device.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define C(x) do { if(!(x)) {fprintf(stderr,"line %d pc=%04x: %s\n",__LINE__,a.pc,#x); abort();} } while(0)
typedef struct { uint8_t reg[32][2], sel, vram[65536]; uint16_t wr,rd; unsigned events; uint32_t hash; } Io;
static void event(Io *i,uint32_t a,uint8_t v)
{ i->hash=(i->hash^a)*16777619u; i->hash=(i->hash^v)*16777619u; ++i->events; }
static bool io_write(void *p,uint32_t addr,uint8_t v)
{
 Io *i=p; if(addr<0x1fe000u || addr>0x1fe003u) return false;
 unsigned port=addr&3u; event(i,addr,v);
 if(!port) i->sel=v&31u;
 else if(port>=2) {
  unsigned h=port-2; i->reg[i->sel][h]=v;
  if(i->sel==2) {i->vram[(uint16_t)(i->wr*2u+h)]=v; if(h) ++i->wr;}
  else if(i->sel==0 || i->sel==1) {
   uint16_t w=i->reg[i->sel][0]|((unsigned)i->reg[i->sel][1]<<8);
   if(i->sel==0) i->wr=w; else i->rd=w;
  }
 }
 return true;
}
static bool io_read(void *p,uint32_t addr,uint8_t *v)
{
 Io *i=p; if(addr!=0x1fe002u && addr!=0x1fe003u) return false;
 unsigned h=addr&1u; *v=i->vram[(uint16_t)(i->rd*2u+h)]; if(h) ++i->rd;
 event(i,addr,*v); return true;
}
static bool scan(void *p,TheronV1HostScanEvent e,unsigned l,int f)
{ (void)p;(void)e;(void)l;(void)f;return true; }
static uint8_t rd(TheronV1SceneColdMappedBus *b,unsigned a)
{ uint8_t v; assert(theron_v1_scene_cold_bus_read(b,(uint16_t)a,&v));return v; }
static void wr(TheronV1SceneColdMappedBus *b,unsigned a,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(b,(uint16_t)a,v)); }
static uint8_t fetch(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{ return rd(b,c->pc++); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(c->p&0x7d)|(v&0x80)|(v?0:2); }
static void push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ wr(b,0x2100u|c->sp,v); --c->sp; }
static uint8_t pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{ ++c->sp;return rd(b,0x2100u|c->sp); }
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{ ram[0x100u|(uint8_t)(sp+off)]=v; ram[0x100u|(uint8_t)(sp+off+1)]=v>>8; }
/* Independent fetch/decode oracle. Transfer bus operations are performed in
 * source order; the real owner schedules their individual device cycles. */
static unsigned oracle(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
 uint8_t op=fetch(b,c),z,v,lo,hi; unsigned src,dst,len;
 switch(op) {
 case 0x03: z=fetch(b,c); wr(b,0,z); return 4;
 case 0x78: c->p|=4;return 2;
 case 0x58: c->p&=(uint8_t)~4u;return 2;
 case 0xb9: lo=fetch(b,c);hi=fetch(b,c);c->a=rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c->y));nz(c,c->a);return 5;
 case 0xb5: z=fetch(b,c);c->a=rd(b,0x2000u|(uint8_t)(z+c->x));nz(c,c->a);return 4;
 case 0x85: z=fetch(b,c);wr(b,0x2000u|z,c->a);return 4;
 case 0x95: z=fetch(b,c);wr(b,0x2000u|(uint8_t)(z+c->x),c->a);return 4;
 case 0x49: c->a^=fetch(b,c);nz(c,c->a);return 2;
 case 0x25: z=fetch(b,c);c->a&=rd(b,0x2000u|z);nz(c,c->a);return 4;
 case 0x05: z=fetch(b,c);c->a|=rd(b,0x2000u|z);nz(c,c->a);return 4;
 case 0x0f: case 0x1f: case 0x2f: case 0x3f:
 case 0x4f: case 0x5f: case 0x6f: case 0x7f:
  z=fetch(b,c);v=fetch(b,c); if(!(rd(b,0x2000u|z)&(1u<<(op>>4)))) {
   c->pc=(uint16_t)(c->pc+(int8_t)v);return 8; } return 6;
 case 0xc8: ++c->y;nz(c,c->y);return 2;
 case 0xe8: ++c->x;nz(c,c->x);return 2;
 case 0xc6: z=fetch(b,c);v=(uint8_t)(rd(b,0x2000u|z)-1u);wr(b,0x2000u|z,v);nz(c,v);return 6;
 case 0xd0: z=fetch(b,c);if(!(c->p&2)) {c->pc=(uint16_t)(c->pc+(int8_t)z);return 4;}return 2;
 case 0x60: lo=pop(b,c);hi=pop(b,c);c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);return 7;
 case 0x73: case 0xf3: case 0xe3:
  lo=fetch(b,c);hi=fetch(b,c);src=lo|((unsigned)hi<<8);
  lo=fetch(b,c);hi=fetch(b,c);dst=lo|((unsigned)hi<<8);
  lo=fetch(b,c);hi=fetch(b,c);len=lo|((unsigned)hi<<8);
  push(b,c,c->y);push(b,c,c->a);push(b,c,c->x);
  for(unsigned j=0;j<len;j++) {
   v=rd(b,(uint16_t)(src+(op==0xf3?(j&1u):j)));
   wr(b,(uint16_t)(dst+(op==0xe3?(j&1u):j)),v);
  }
  c->x=pop(b,c);c->a=pop(b,c);c->y=pop(b,c);return 17+7*len;
 default: fprintf(stderr,"unexpected opcode %02x\n",op);abort();
 }
}
int main(void)
{
 TheronV1ColdCpu a={0},z={0}; const char *path=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!path) return 77;
 FILE *f=fopen(path,"rb");C(f && !fseek(f,0,SEEK_END));long n=ftell(f);
 C(n>0 && !fseek(f,0,SEEK_SET));uint8_t *raw=malloc(n),*cd=calloc(1,262144);
 C(raw && cd && fread(raw,1,n,f)==(size_t)n);fclose(f);
 C(theron_v1_track02_raw_bytes_match_md5(raw,n,THERON_TRACK02_MD5_US_BIN));
 for(unsigned i=0;i<262144;i++) {size_t u=0x82000u+i,q=u/2048*2352+16+u%2048;
  C(q<(size_t)n);cd[i]=raw[q];}free(raw);
 uint8_t ar[8192],br[8192],ab[2048]={0},bb[2048]={0};
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x74,0x71,0x6b,0};
 Io *ai=calloc(1,sizeof *ai),*bi=calloc(1,sizeof *bi);C(ai && bi);
 TheronV1SceneColdBusStorage as={ar,8192,cd,262144,ab,2048,NULL,0,io_read,io_write,ai};
 TheronV1SceneColdBusStorage bs={br,8192,cd,262144,bb,2048,NULL,0,io_read,io_write,bi};
 TheronV1SceneColdMappedBus x={0},y={0};
 C(theron_v1_scene_cold_bus_bind(&x,&as,mpr,false));
 C(theron_v1_scene_cold_bus_bind(&y,&bs,mpr,false));
 for(unsigned mode=0;mode<2;mode++) for(unsigned sample=0;sample<32;sample++) {
  uint8_t sp=mode?0xdd:0xdf;
  for(unsigned i=0;i<8192;i++) ar[i]=(uint8_t)(i*13u+sample*71u);
  const uint8_t frame[]={0x7d,0x45,0x1e,0xc8,0x7d,0x45,0x27,0x46,0x6a,0x1e,0xce,
   0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,7,0x42,0x3f,0x40};
  memcpy(ar+0x1e8,frame,sizeof frame);ar[0x36]=0x50;
  if(mode) {ar[0x1e6]=6;ar[0x1ea]=0x27;}
  word(ar,sp,1,0x5e7a);ar[0x100u|sp]=0x53;
  ar[0x1e4-(mode?2:0)]=0x69;ar[0x1e5-(mode?2:0)]=0x70;
  word(ar,(uint8_t)(sp-2),0,0xa331);

  ar[1]=mode?0x55:0x7b;ar[2]=mode?0xc8:0xc7;ar[3]=0x63;ar[4]=0x5e;
  ar[0x92]=1+(sample&7u);ar[9]=sample*31u; ar[0x9d]=3u; ar[0x9e]=sample&7u; ar[0xa1]=8u;
  memset(ai,0,sizeof *ai);for(unsigned i=0;i<65536;i++) ai->vram[i]=(uint8_t)(i*19u+sample);
  *bi=*ai;memcpy(br,ar,sizeof ar);
  a=(TheronV1ColdCpu){.pc=0xa17a,.sp=(uint8_t)(sp-3),.a=sample*7u,.x=sample&7u,.y=sample&7u,.p=0x44};z=a;
  TheronV1HostLineClock line={0};TheronV1HostAudioClockBridge clock={0};
  TheronV1AdpcmSchedule audio={0};TheronV1VdcDisplayClock display={0};
  Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);uint8_t control=0;C(vdc);
  theron_v1_vdc_device_init(vdc);
  C(theron_v1_vdc_display_frame_begin(&display,vdc));
  C(theron_v1_adpcm_schedule_init(&audio,44100));
  C(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
  C(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
  TheronV1NativeLoadedTia t={0};unsigned cycles;
  ar[0x100u|(uint8_t)(sp-4)]^=1;
  C(!gr_us_tile_vdc_step(&x,&a,&cycles,sp));
  ar[0x100u|(uint8_t)(sp-4)]^=1;
  x.mpr[5]^=1; C(!gr_us_tile_vdc_step(&x,&a,&cycles,sp)); x.mpr[5]^=1;
  a.p|=8; C(!gr_us_tile_vdc_step(&x,&a,&cycles,sp)); a.p&=(uint8_t)~8u;

  for(unsigned steps=0;a.pc!=0xa1d3;steps++) {
   C(steps<32 && gr_us_tile_caller_step(&x,&a,&cycles,sp));
  }
  C(a.sp==(uint8_t)(sp-5u) && gr_word(&x,0x2100u|(uint8_t)(sp-4u),0xa18bu));
  ar[0x100u|(uint8_t)(sp-4u)]^=1;
  C(!gr_us_nested_tile_setup_step(&x,&a,&cycles,sp));
  ar[0x100u|(uint8_t)(sp-4u)]^=1;
  unsigned call_ix=9u*8192u+(0xa18au&8191u); cd[call_ix+1u]^=1;
  C(!gr_us_nested_tile_setup_step(&x,&a,&cycles,sp));
  cd[call_ix+1u]^=1;
  for(unsigned steps=0;a.pc!=0xa1f7;steps++) {
   C(steps<30 && gr_us_nested_tile_setup_step(&x,&a,&cycles,sp));
  }
  C(a.p&4u); z=a; memcpy(br,ar,sizeof ar); *bi=*ai;
  for(unsigned steps=0;a.pc!=0xa18c;steps++) {
   C(steps<2000); unsigned expected=oracle(&y,&z);
   if(a.pc==0xa1f9 || a.pc==0xa202 || a.pc==0xa265 || a.pc==0xa26e) {
    C(!gr_us_tile_vdc_step(&x,&a,&cycles,sp));
    unsigned ix=9u*8192u+(a.pc&8191u);cd[ix]^=1;
    C(!gr_us_tile_vdc_transfer(&t,&x,&a,sp,3));cd[ix]^=1;
    C(gr_us_tile_vdc_transfer(&t,&x,&a,sp,mode?12:3));
    uint64_t before=line.master.elapsed_master;TheronV1NativeTiaResult r;
    do {r=theron_v1_native_loaded_tia_step(&t,&x,&a,&clock,100000);}
    while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
    C(r==THERON_NATIVE_TIA_DONE && !t.active);
    C(line.master.elapsed_master-before==(uint64_t)expected*(mode?12u:3u));
   } else {C(gr_us_tile_vdc_step(&x,&a,&cycles,sp));C(cycles==expected);}
   C(a.pc==z.pc && a.sp==z.sp && a.a==z.a && a.x==z.x && a.y==z.y && a.p==z.p);
   C(!memcmp(ar,br,sizeof ar) && !memcmp(ai,bi,sizeof *ai));
  }
  C(a.sp==(uint8_t)(sp-3u)); free(vdc);
 }
 free(ai);free(bi);free(cd);return 0;
}
