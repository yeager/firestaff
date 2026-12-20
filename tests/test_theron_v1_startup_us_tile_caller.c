#include "theron_v1_startup_us_tile_adjust.h"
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
#define C(x) do {if(!(x)){fprintf(stderr,"line %d pc=%04x: %s\n",__LINE__,a.pc,#x);abort();}}while(0)
static bool scan(void *p,TheronV1HostScanEvent e,unsigned l,int f)
{(void)p;(void)e;(void)l;(void)f;return true;}
static uint8_t rd(TheronV1SceneColdMappedBus *b,unsigned a)
{uint8_t v;assert(theron_v1_scene_cold_bus_read(b,(uint16_t)a,&v));return v;}
static void wr(TheronV1SceneColdMappedBus *b,unsigned a,uint8_t v)
{assert(theron_v1_scene_cold_bus_write(b,(uint16_t)a,v));}
static uint8_t fetch(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{return rd(b,c->pc++);}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{c->p=(c->p&0x7d)|(v&0x80)|(v?0:2);}
static void push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{wr(b,0x2100u|c->sp,v);--c->sp;}
static uint8_t pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{++c->sp;return rd(b,0x2100u|c->sp);}
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{ram[0x100u|(uint8_t)(sp+off)]=v;ram[0x100u|(uint8_t)(sp+off+1)]=v>>8;}
/* Independent fetch/decode oracle for the original caller and its helpers. */
static unsigned oracle(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
 uint8_t op=fetch(b,c),z,v,lo,hi; unsigned sum,addr;
 switch(op) {
 case 0x98: c->a=c->y;nz(c,c->a);return 2;
 case 0xa8: c->y=c->a;nz(c,c->y);return 2;
 case 0x38: c->p|=1u;return 2;
 case 0x49: c->a^=fetch(b,c);nz(c,c->a);return 2;
 case 0x82: c->x=0;return 2;
 case 0x80: z=fetch(b,c);c->pc=(uint16_t)(c->pc+(int8_t)z);return 4;
 case 0xe5: case 0xad: {
  bool sub=op==0xe5;
  if(sub) {z=fetch(b,c);v=rd(b,0x2000|z);}
  else {lo=fetch(b,c);hi=fetch(b,c);c->a=rd(b,lo|((unsigned)hi<<8));nz(c,c->a);return 5;}
  lo=c->a;sum=(unsigned)lo+(uint8_t)~v+(c->p&1u);c->a=sum;
  c->p=(c->p&~0x41u)|(sum>255u?1u:0u)|(((lo^v)&(lo^c->a)&128)?64u:0u);
  nz(c,c->a);return 4;
 }
 case 0xf0: z=fetch(b,c);
  if(c->p&2u) {c->pc=(uint16_t)(c->pc+(int8_t)z);return 4;} return 2;
 case 0x78: c->p|=4u;return 2;
 case 0xa5: z=fetch(b,c); c->a=rd(b,0x2000|z);nz(c,c->a);return 4;
 case 0xa6: z=fetch(b,c); c->x=rd(b,0x2000|z);nz(c,c->x);return 4;
 case 0xa9: c->a=fetch(b,c);nz(c,c->a);return 2;
 case 0xa0: c->y=fetch(b,c);nz(c,c->y);return 2;
 case 0xbd: lo=fetch(b,c);hi=fetch(b,c);addr=(lo|((unsigned)hi<<8))+c->x;
  c->a=rd(b,(uint16_t)addr);nz(c,c->a);return 5;
 case 0xc9: z=fetch(b,c);c->p=(c->p&~1u)|(c->a>=z);nz(c,(uint8_t)(c->a-z));return 2;
 case 0x90: case 0xd0: z=fetch(b,c);
  if((op==0x90 && !(c->p&1)) || (op==0xd0 && !(c->p&2))) {
   c->pc=(uint16_t)(c->pc+(int8_t)z);return 4; } return 2;
 case 0x18: c->p&=(uint8_t)~1u;return 2;
 case 0x65: z=fetch(b,c);v=rd(b,0x2000|z);lo=c->a;sum=(unsigned)lo+v+(c->p&1u);
  c->a=sum;c->p=(c->p&~0x41u)|(sum>255u?1u:0u)|((~(lo^v)&(lo^c->a)&128)?64u:0u);
  nz(c,c->a);return 4;
 case 0x85: z=fetch(b,c);wr(b,0x2000|z,c->a);return 4;
 case 0xe6: z=fetch(b,c);v=(uint8_t)(rd(b,0x2000|z)+1);wr(b,0x2000|z,v);nz(c,v);return 6;
 case 0x20: case 0x44: {
  uint16_t target,raw;
  if(op==0x20) {lo=fetch(b,c);hi=fetch(b,c);target=lo|((unsigned)hi<<8);}
  else {z=fetch(b,c);target=(uint16_t)(c->pc+(int8_t)z);}
  raw=(uint16_t)(c->pc-1u);push(b,c,raw>>8);push(b,c,raw);
  c->pc=target;return op==0x20?7:8;
 }
 case 0x60: lo=pop(b,c);hi=pop(b,c);c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);return 7;
 case 0x73: {
  lo=fetch(b,c);hi=fetch(b,c);unsigned src=lo|((unsigned)hi<<8);
  lo=fetch(b,c);hi=fetch(b,c);unsigned dst=lo|((unsigned)hi<<8);
  lo=fetch(b,c);hi=fetch(b,c);unsigned len=lo|((unsigned)hi<<8);
  push(b,c,c->y);push(b,c,c->a);push(b,c,c->x);
  for(unsigned i=0;i<len;i++) wr(b,dst+i,rd(b,src+i));
  c->x=pop(b,c);c->a=pop(b,c);c->y=pop(b,c);return 17+6*len;
 }
 default: fprintf(stderr,"unexpected opcode %02x\\n",op);abort();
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
 TheronV1SceneColdBusStorage as={ar,8192,cd,262144,ab,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdBusStorage bs={br,8192,cd,262144,bb,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus x={0},y={0};
 C(theron_v1_scene_cold_bus_bind(&x,&as,mpr,false));
 C(theron_v1_scene_cold_bus_bind(&y,&bs,mpr,false));
 unsigned adjusted=0,clamped=0,unclamped=0,enabled=0,disabled=0;
 for(unsigned mode=0;mode<2;mode++) for(unsigned sample=0;sample<64;sample++) {
  uint8_t sp=mode?0xdd:0xdf;
  for(unsigned i=0;i<8192;i++) ar[i]=(uint8_t)(i*13u+sample*71u);
  const uint8_t frame[]={0x7d,0x45,0x1e,0xc8,0x7d,0x45,0x27,0x46,0x6a,0x1e,0xce,
   0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,7,0x42,0x3f,0x40};
  memcpy(ar+0x1e8,frame,sizeof frame);ar[0x36]=0x50;
  if(mode) {ar[0x1e6]=6;ar[0x1ea]=0x27;}
  word(ar,sp,1,0x5e7a); ar[0x100u|sp]=0x53;
  ar[0x1e4-(mode?2:0)]=0x69;ar[0x1e5-(mode?2:0)]=0x70;
  word(ar,(uint8_t)(sp-2),0,0xa331);
  ar[1]=mode?0x55:0x7b;ar[2]=mode?0xc8:0xc7;ar[3]=0x63;ar[4]=0x5e;
  ar[0x9d]=sample%5u;ar[0x9e]=(sample/5u)%5u;
  ar[0x93]=(uint8_t)(sample*19u);ar[0x94]=(uint8_t)(sample*7u);
  memcpy(br,ar,sizeof ar);
  a=(TheronV1ColdCpu){.pc=0xa17a,.sp=(uint8_t)(sp-3u),.a=sample*7u,
   .x=sample*3u,.y=sample*5u,.p=sample&0xc7u};z=a;
  TheronV1HostLineClock line={0};TheronV1HostAudioClockBridge clock={0};
  TheronV1AdpcmSchedule audio={0};TheronV1VdcDisplayClock display={0};
  Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);uint8_t control=0;C(vdc);
  theron_v1_vdc_device_init(vdc);
  C(theron_v1_vdc_display_frame_begin(&display,vdc));
  C(theron_v1_adpcm_schedule_init(&audio,44100));
  C(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
  C(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
  TheronV1NativeLoadedTia t={0};unsigned cycles;
  ar[0x100u|(uint8_t)(sp-2)]^=1;
  C(!gr_us_tile_caller_step(&x,&a,&cycles,sp));
  ar[0x100u|(uint8_t)(sp-2)]^=1;
  unsigned ix=9u*8192u+(0xa17au&8191u);cd[ix]^=1;
  C(!gr_us_tile_caller_step(&x,&a,&cycles,sp));cd[ix]^=1;
  for(unsigned steps=0;a.pc!=0xa1d3 && a.pc!=0xa1f7 && a.pc!=0xa332;steps++) {
   C(steps<100);unsigned expected=oracle(&y,&z);
   if(a.pc==0xa1b2) {
    C(!gr_us_tile_caller_step(&x,&a,&cycles,sp));
    C(gr_us_tile_caller_transfer(&t,&x,&a,sp,mode?12:3));
    uint64_t before=line.master.elapsed_master;TheronV1NativeTiaResult r;
    do {r=theron_v1_native_loaded_tia_step(&t,&x,&a,&clock,100000);}
    while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
    C(r==THERON_NATIVE_TIA_DONE && line.master.elapsed_master-before==
       (uint64_t)expected*(mode?12u:3u));
   } else if(a.pc>=0xa1bau && a.pc<=0xa1d1u) {
    if(a.pc==0xa1bau) {
     ++adjusted;
     unsigned at=9u*8192u+(0xa1bau&8191u);cd[at]^=1;
     C(!gr_us_tile_adjust_step(&x,&a,&cycles,sp));cd[at]^=1;
     unsigned st=0x100u|(uint8_t)(a.sp+1u);ar[st]^=1;
     C(!gr_us_tile_adjust_step(&x,&a,&cycles,sp));ar[st]^=1;
    }
    if(a.pc==0xa1ccu) {if(a.p&1u) ++clamped; else ++unclamped;}
    C(gr_us_tile_adjust_step(&x,&a,&cycles,sp));C(cycles==expected);
   } else if(a.pc>=0xa1e9u && a.pc<=0xa1f6u) {
    if(a.pc==0xa1eeu) {if(a.p&2u) ++disabled; else ++enabled;}
    C(gr_us_nested_tile_setup_step(&x,&a,&cycles,sp));C(cycles==expected);
   } else {C(gr_us_tile_caller_step(&x,&a,&cycles,sp));C(cycles==expected);}
   C(a.pc==z.pc && a.sp==z.sp && a.a==z.a && a.x==z.x && a.y==z.y && a.p==z.p);
   C(!memcmp(ar,br,sizeof ar));
  }
  free(vdc);
 }
 C(adjusted && clamped && unclamped && (enabled || disabled));
 free(cd);return 0;
}
