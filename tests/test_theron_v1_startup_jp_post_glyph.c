#include "theron_v1_startup_jp_post_glyph.h"
#include "theron_v1_native_collision_glyph_address.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CK(q) do {if(!(q)) {fprintf(stderr,"line %d pc=%04x sp=%02x: %s\n",__LINE__,cpu.pc,cpu.sp,#q);return 1;}}while(0)
static void word(uint8_t *r,unsigned p,unsigned v)
{r[p&8191]=v; r[(p+1)&8191]=v>>8;}
static int oracle(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *n)
{
 uint8_t op,l=0,h=0,v=0,w=0;uint16_t p=c->pc,a;
 #define RD(x,y) do {if(!theron_v1_scene_cold_bus_read(b,(x),&(y))) return 0;}while(0)
 #define WR(x,y) do {if(!theron_v1_scene_cold_bus_write(b,(x),(y))) return 0;}while(0)
 #define PUSH(x) do {WR(0x2100u|c->sp,(x));--c->sp;}while(0)
 #define POP(x) do {++c->sp;RD(0x2100u|c->sp,x);}while(0)
 RD(p,op);++p;
 switch(op) {
 case 0x82: c->x=0; *n=2;break;
 case 0xca: --c->x;gr_nz(c,c->x);*n=2;break;
 case 0x0a: gr_shift(c,false);*n=2;break;
 case 0x4a: gr_shift(c,true);*n=2;break;
 case 0x26:
  RD(p,l);++p;a=0x2000u|l;RD(a,v);w=(uint8_t)((v<<1)|(c->p&1u));
  c->p=(c->p&~1u)|(v>>7);WR(a,w);gr_nz(c,w);*n=6;break;
 case 0x64:
  RD(p,l);++p;WR(0x2000u|l,0);*n=4;break;
 case 0xa0: case 0xa2:
  RD(p,l);++p;if(op==0xa0) c->y=l;else c->x=l;
  gr_nz(c,l);*n=2;break;
 case 0xbd:
  RD(p,l);RD(p+1,h);p+=2;a=(l|((unsigned)h<<8))+c->x;
  RD(a,c->a);gr_nz(c,c->a);*n=5;break;
 case 0x62: c->a=0; *n=2;break;
 case 0x98: c->a=c->y;gr_nz(c,c->a);*n=2;break;
 case 0xa8: c->y=c->a;gr_nz(c,c->y);*n=2;break;
 case 0xaa: c->x=c->a;gr_nz(c,c->x);*n=2;break;
 case 0xc8: ++c->y;gr_nz(c,c->y);*n=2;break;
 case 0x18: c->p&=~1u;*n=2;break;
 case 0x38: c->p|=1u;*n=2;break;
 case 0x5a: PUSH(c->y);*n=3;break;
 case 0x48: PUSH(c->a);*n=3;break;
 case 0x7a: POP(c->y);gr_nz(c,c->y);*n=4;break;
 case 0x68: POP(c->a);gr_nz(c,c->a);*n=4;break;
 case 0x60: POP(l);POP(h);p=(uint16_t)((l|((unsigned)h<<8))+1u);*n=7;break;
 case 0x44: case 0x20: {
  RD(p,l);++p;
  if(op==0x20) {RD(p,h);++p;a=l|((unsigned)h<<8);}
  else a=(uint16_t)(p+(int8_t)l);
  uint16_t raw=p-1u;PUSH(raw>>8);PUSH(raw);p=a;*n=op==0x20?7:8;break;
 }
 case 0xb1:
  RD(p,l);++p;RD(0x2000u|l,v);RD(0x2000u|(uint8_t)(l+1),h);
  RD((uint16_t)((v|((unsigned)h<<8))+c->y),c->a);gr_nz(c,c->a);*n=7;break;
 case 0x85: case 0xa5: case 0xa9: case 0x49: case 0x29: case 0xc9:
 case 0x65: case 0xe5: case 0xe9: case 0xc6: case 0xe6:
  RD(p,l);++p;
  if(op==0x85) {WR(0x2000u|l,c->a);*n=4;break;}
  if(op==0xa9 || op==0x49 || op==0x29 || op==0xc9 || op==0xe9) v=l;
  else RD(0x2000u|l,v);
  *n=(op==0xa9||op==0x49||op==0x29||op==0xc9||op==0xe9)?2:4;
  if(op==0xa5 || op==0xa9) {c->a=v;gr_nz(c,v);}
  if(op==0x49) {c->a^=v;gr_nz(c,c->a);}
  if(op==0x29) {c->a&=v;gr_nz(c,c->a);}
  if(op==0xc9) {c->p=(c->p&~1u)|(c->a>=v);gr_nz(c,(uint8_t)(c->a-v));}
  if(op==0x65 || op==0xe5 || op==0xe9) {
   uint8_t old=c->a,add=(op==0xe5 || op==0xe9)?(uint8_t)~v:v;
   unsigned sum=old+add+(c->p&1u);c->a=sum;
   c->p=(c->p&~0x41u)|(sum>255u?1u:0u)|((~(old^add)&(old^c->a)&128)?64u:0u);
   gr_nz(c,c->a);
  }
  if(op==0xc6 || op==0xe6) {v+=op==0xc6?-1:1;WR(0x2000u|l,v);gr_nz(c,v);*n=6;}
  break;
 case 0xad: case 0x8d: case 0x8c: case 0x9c:
  RD(p,l);RD(p+1,h);p+=2;a=l|((unsigned)h<<8);*n=5;
  if(op==0xad) {RD(a,c->a);gr_nz(c,c->a);}
  else WR(a,op==0x9c?0:op==0x8d?c->a:c->y);
  break;
 case 0x80: case 0xf0: case 0xd0: case 0x10: case 0x90: case 0xb0: {
  RD(p,l);++p;int take=op==0x80 || (op==0xf0 && (c->p&2)) ||
   (op==0xd0 && !(c->p&2)) || (op==0x10 && !(c->p&128)) ||
   (op==0x90 && !(c->p&1)) || (op==0xb0 && (c->p&1));
  if(take) p=(uint16_t)(p+(int8_t)l);*n=take?4:2;break;
 }
 default:fprintf(stderr,"unknown %02x at %04x\n",op,c->pc);return 0;
 }
 c->pc=p;return 1;
 #undef RD
 #undef WR
 #undef PUSH
 #undef POP
}
int main(void)
{
 TheronV1ColdCpu cpu={0};const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 if(!path) return 77;
 FILE *f=fopen(path,"rb");CK(f && !fseek(f,0,SEEK_END));long n=ftell(f);
 CK(n>0 && !fseek(f,0,SEEK_SET));uint8_t *raw=malloc(n),*cd=calloc(1,262144);
 CK(raw && cd && fread(raw,1,n,f)==(size_t)n);fclose(f);
 CK(theron_v1_track02_raw_bytes_match_md5(raw,n,THERON_TRACK02_MD5_JP_BIN));
 for(unsigned i=0;i<262144;i++){size_t u=0x81800u+i,q=u/2048*2352+16+u%2048;
  CK(q<(size_t)n);cd[i]=raw[q];}
 free(raw);
 uint8_t ram[8192]={0},other[8192]={0},backup[2048]={0},backup2[2048]={0};
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x74,0x71,0x6b,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdBusStorage storage2={other,8192,cd,262144,backup2,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus={0},ref={0};
 const uint8_t frame[]={0x77,0x45,0x10,0xc8,0x77,0x45,0x21,0x46,0x6a,0x0b,0xce,
  0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,4,0x42,0x3f,0x40};
 const uint8_t outer[]={0x77,0x45,0x19,0xc8,0x77,0x45,0x21,0x46,0x6a,0x0b,0xce,
  0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,4,0x42,0x3f,0x40};
 for(unsigned mode=0;mode<2;mode++) for(unsigned sample=0;sample<32;sample++)
 for(unsigned pathcase=0;pathcase<4;pathcase++) {
  unsigned sp=mode?0xdd:0xdf;
  memset(ram,0,sizeof ram);memcpy(ram+0x1e8,mode?outer:frame,sizeof frame);
  if(mode) ram[0x1e6]=6;
  word(ram,0x100+sp+1,0x5e54);ram[0x100+sp]=0x53;
  ram[0x1e4-(mode?2:0)]=0x69;ram[0x1e5-(mode?2:0)]=0x70;
  /* A4AB follows RTS: an IRQ may reuse the popped JSR slot. */
  word(ram,0x100+sp-2,pathcase==1?0xdead:0xa4aa);word(ram,1,mode?0xc847:0xc76d);word(ram,3,0x5e3d);
  ram[0]=0x68;ram[0x9e]=sample;ram[0xa2]=sample>>1;
  ram[0x9d]=sample&15;ram[0xa4]=sample&7;
  word(ram,0x873,0x1234+sample);word(ram,0x99,0xa4ab);
  if(!pathcase) word(ram,0x100+sp-4,(sample&1u)?0xa323:0xa335);
  if(pathcase==2) {
   static const unsigned source[]={0xa483,0xa49c,0xa4ab,0xa4b1};
   word(ram,0x99,source[sample&3u]);
  }
  memcpy(other,ram,sizeof ram);
  CK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
  CK(theron_v1_scene_cold_bus_bind(&ref,&storage2,mpr,false));
  cpu=(TheronV1ColdCpu){.pc=pathcase==3?0xa4b5:pathcase==2?0xa496:pathcase?0xa4ab:0xa33e,
   .sp=(uint8_t)(sp-(pathcase>=2?0:pathcase?1:5)),.a=sample,.x=sample*7,.y=sample,.p=sample&0xc7};
  TheronV1ColdCpu expected=cpu;unsigned cycles,want;
  cd[9*8192+(pathcase==3?0x4b5:pathcase==2?0x496:pathcase?0x4ab:0x33e)]^=1;
  CK(!(pathcase?gr_jp_post_glyph_step(&bus,&cpu,&cycles,sp):
                gr_jp_third_tile_step(&bus,&cpu,&cycles,sp)));
  cd[9*8192+(pathcase==3?0x4b5:pathcase==2?0x496:pathcase?0x4ab:0x33e)]^=1;
  if(pathcase==3) {
   for(unsigned steps=0;cpu.pc!=0xa415;steps++) {
    CK(steps<8 && gr_jp_post_glyph_step(&bus,&cpu,&cycles,sp));
    CK(oracle(&ref,&expected,&want));
    CK(cycles==want && cpu.pc==expected.pc && cpu.sp==expected.sp && cpu.a==expected.a &&
       cpu.x==expected.x && cpu.y==expected.y && cpu.p==expected.p && !memcmp(ram,other,sizeof ram));
   }
   uint8_t glyph_sp=(uint8_t)(sp-3u);
   for(unsigned steps=0;cpu.pc!=0x45dd;steps++) {
    CK(steps<8);
    CK(cpu.pc>=0x5de6 && cpu.pc<=0x5dee?theron_v1_collision_glyph_mapper_step(&bus,&cpu,&cycles,true,glyph_sp):
       theron_v1_collision_glyph_address_step(&bus,&cpu,&cycles,true,glyph_sp));
    CK(oracle(&ref,&expected,&want));
    CK(cycles==want && cpu.pc==expected.pc && cpu.sp==expected.sp && cpu.a==expected.a &&
       cpu.x==expected.x && cpu.y==expected.y && cpu.p==expected.p && !memcmp(ram,other,sizeof ram));
   }
   /* The far gateway owns its execution. Supply its returned state here
    * to test the mapper RTS and direct glyph body independently. */
   CK(cpu.sp==(uint8_t)(glyph_sp-4u));
   cpu.sp+=2;expected.sp+=2;cpu.pc=expected.pc=0x5dee;
   CK(theron_v1_collision_glyph_mapper_step(&bus,&cpu,&cycles,true,glyph_sp));
   CK(oracle(&ref,&expected,&want));
   CK(cycles==want && cpu.pc==expected.pc && cpu.sp==expected.sp && cpu.p==expected.p);
   ram[0x100u+glyph_sp+1u]^=1;
   CK(!theron_v1_collision_glyph_address_step(&bus,&cpu,&cycles,true,glyph_sp));
   ram[0x100u+glyph_sp+1u]^=1;
   for(unsigned steps=0;cpu.pc!=0xa4b9;steps++) {
    CK(steps<4000 && theron_v1_collision_glyph_address_step(&bus,&cpu,&cycles,true,glyph_sp));
    CK(oracle(&ref,&expected,&want));
    CK(cycles==want && cpu.pc==expected.pc && cpu.sp==expected.sp && cpu.a==expected.a &&
       cpu.x==expected.x && cpu.y==expected.y && cpu.p==expected.p && !memcmp(ram,other,sizeof ram));
   }
   CK(cpu.sp==(uint8_t)(sp-1u));
   for(unsigned steps=0;cpu.pc!=0xa496 && cpu.pc!=0xa4b6 &&
        cpu.pc!=0xa4a8 && cpu.pc!=0xa4bb;steps++) {
    CK(steps<10 && gr_jp_post_glyph_step(&bus,&cpu,&cycles,sp));
    CK(oracle(&ref,&expected,&want));
    CK(cycles==want && cpu.pc==expected.pc && cpu.sp==expected.sp && cpu.a==expected.a &&
       cpu.x==expected.x && cpu.y==expected.y && cpu.p==expected.p && !memcmp(ram,other,sizeof ram));
   }
   continue;
  }
  for(unsigned steps=0;;steps++) {
   if(!pathcase && cpu.pc==0xa36d) break;
   if(pathcase && (cpu.pc==0xa120 || cpu.pc==0xa415 || cpu.pc==0x5e55)) break;
   CK(steps<1000);
   CK(oracle(&ref,&expected,&want));
   CK(pathcase?gr_jp_post_glyph_step(&bus,&cpu,&cycles,sp):
               gr_jp_third_tile_step(&bus,&cpu,&cycles,sp));
   CK(cycles==want && cpu.pc==expected.pc && cpu.sp==expected.sp && cpu.a==expected.a &&
      cpu.x==expected.x && cpu.y==expected.y && cpu.p==expected.p);
   CK(!memcmp(ram,other,sizeof ram));
  }
  if(!pathcase) CK(gr_jp_tile_call_frame(&bus,(uint8_t)sp));
 }
 free(cd);return 0;
}
