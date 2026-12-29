#include "theron_v1_startup_sprite_target.h"
#include "theron_v1_startup_low_us_wait_nested.h"
#include "theron_v1_startup_cf3a.h"
#include "theron_v1_startup_sprite_frame.h"
#include "theron_v1_startup_sprite_clip_frame.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool eq(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return rd(b,a,&x) && x==v; }
static uint16_t st(uint8_t sp,unsigned off)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+off)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if(!wr(b,st(c->sp,0),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,st(c->sp,0),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static bool code(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,unsigned n)
{ for(unsigned i=0;i<n;i++) if(!eq(b,(uint16_t)(a+i),p[i])) return false; return true; }
/* The direct selected-C7 call retains the far trampoline at $E7.
 * The saved pointer at $E5/$E6 is data. */
static bool selected_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
 const uint8_t expected[]={
  jp?0x21:0x27,0x46,0x6b,jp?0xe9:0xf7,0xc7,
  jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
  jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
  jp?0x21:0x27,0x46,0x69,jp?4:7,0x42,0x3f,0x40};
 static const uint8_t call[]={0x20,0xdf,0xc1};
 if(!code(b,jp?0x4950u:0x4956u,call,sizeof call) ||
    !eq(b,0x4036u,jp?0x4a:0x50)) return false;
 for(unsigned i=0;i<sizeof expected;i++)
  if(!eq(b,st(0xe4,3u+i),expected[i])) return false;
 return true;
}
static bool sprite_c100(TheronV1SceneColdMappedBus *b,bool jp)
{
 return jp ? theron_v1_startup_jp_c100_bitmap_frame(b) :
             theron_v1_startup_us_c100_outer(b);
}
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned extra,bool jp)
{
 if ((uint8_t)(sp+extra)==0xe4u &&
     (selected_frame(b,jp) || sprite_c100(b,jp))) return true;
 unsigned d=4u+extra;
 return eq(b,st(sp,d),0x6b) &&
  eq(b,st(sp,d+1),jp?0x21:0x27) && eq(b,st(sp,d+2),0x46) &&
  eq(b,st(sp,d+3),0x6b) && eq(b,st(sp,d+4),jp?0xd7:0xd9) &&
  eq(b,st(sp,d+5),0x5d) &&
  eq(b,st(sp,d+6),jp?0xd6:0xe4) && eq(b,st(sp,d+7),0xcc) &&
  eq(b,st(sp,d+8),jp?0x77:0x7d) && eq(b,st(sp,d+9),0x45) &&
  eq(b,st(sp,d+10),jp?0x21:0x27) && eq(b,st(sp,d+11),0x46) &&
  eq(b,st(sp,d+12),0x6a) &&
  eq(b,st(sp,d+13),jp?0x1c:0x2f) && eq(b,st(sp,d+14),0xcc) &&
  eq(b,st(sp,d+15),jp?0x77:0x7d) && eq(b,st(sp,d+16),0x45) &&
  eq(b,st(sp,d+17),jp?0x21:0x27) && eq(b,st(sp,d+18),0x46) &&
  eq(b,st(sp,d+19),0x69) && eq(b,st(sp,d+20),jp?4:7) &&
  eq(b,st(sp,d+21),0x42) && eq(b,st(sp,d+22),0x3f) &&
  eq(b,st(sp,d+23),0x40);
}
static bool jsr(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t to)
{
 uint16_t raw=(uint16_t)(c->pc+2u);
 if(!push(b,c,(uint8_t)(raw>>8)) || !push(b,c,(uint8_t)raw)) return false;
 c->pc=to; return true;
}
/* $5981/$5983 consumes both JSR frames, retaining the outer return in
 * $01/$02 and the helper continuation in $03/$04. The old $01/$02
 * remain on the stack for $59A3/$59A5 to restore. */
static bool outline(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,
    unsigned *cycles,bool jp)
{
 static const uint8_t bytes[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 uint16_t base=jp?0x5981:0x5983;
 bool selected=selected_frame(b,jp);
 uint16_t caller=sprite_c100(b,jp)?0xc13d:
  selected?(jp?0x4950:0x4956):(jp?0x49e1:0x49e7);
 unsigned off=(uint16_t)(c->pc-base), n=0;
 uint8_t sp=off==0?0xe2:off==1?0xe3:
  (off>=15 && off<=17)?0xe5:
  (off>=18 && off<=20)?0xe6:off==21?0xe5:0xe4;
 if(off>=sizeof bytes || c->sp!=sp || !frame(b,0xe4,0,jp) ||
    !code(b,base,bytes,sizeof bytes)) return false;
 if(off<=1 && (!eq(b,st(0xe2,1),0xe1) || !eq(b,st(0xe2,2),0xc1))) return false;
 if(off<=14 && (!eq(b,st(0xe4,1),(uint8_t)(caller+2u)) ||
                 !eq(b,st(0xe4,2),(uint8_t)((caller+2u)>>8)))) return false;
 if(off>=10 && (!eq(b,0x2003,0xe2) || !eq(b,0x2004,0xc1))) return false;
 if(off>=20 && (!eq(b,0x2001,(uint8_t)(caller+2u)) ||
                 !eq(b,0x2002,(uint8_t)((caller+2u)>>8)))) return false;
 TheronV1ColdCpu t=*c; uint8_t lo,hi,v;
 switch(off) {
 case 0: if(!pop(b,&t,&t.x)) return false; nz(&t,t.x); ++t.pc; n=4; break;
 case 1: if(!pop(b,&t,&t.y)) return false; nz(&t,t.y); ++t.pc; n=4; break;
 case 2: ++t.x; nz(&t,t.x); ++t.pc; n=2; break;
 case 3: t.pc+=(t.p&2u)?2u:3u; n=(t.p&2u)?2u:4u; break;
 case 5: ++t.y; nz(&t,t.y); ++t.pc; n=2; break;
 case 6: if(!wr(b,0x2003,t.x)) return false; t.pc+=2; n=4; break;
 case 8: if(!wr(b,0x2004,t.y)) return false; t.pc+=2; n=4; break;
 case 10: case 12:
  if(!rd(b,off==10?0x2001:0x2002,&v)) return false;
  if(off==10) t.x=v; else t.y=v; nz(&t,v); t.pc+=2; n=4; break;
 case 14: case 17:
  if(!pop(b,&t,&t.a)) return false;
  nz(&t,t.a); ++t.pc; n=4; break;
 case 15: case 18:
  if(!wr(b,off==15?0x2001:0x2002,t.a)) return false;
  t.pc+=2; n=4; break;
 case 20: case 21:
  if(!push(b,&t,off==20?t.y:t.x)) return false;
  ++t.pc; n=3; break;
 case 22: t.y=1; nz(&t,t.y); t.pc+=2; n=2; break;
 case 24: case 28:
  if(!rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
   !rd(b,(uint16_t)(((unsigned)hi<<8|lo)+t.y),&t.a)) return false;
  nz(&t,t.a); t.pc+=2; n=7; break;
 case 26: t.x=t.a; nz(&t,t.x); ++t.pc; n=2; break;
 case 27: ++t.y; nz(&t,t.y); ++t.pc; n=2; break;
 case 30: t.y=t.a; nz(&t,t.y); ++t.pc; n=2; break;
 case 31:
  if(!rd(b,0x2003,&lo) || !rd(b,0x2004,&hi) ||
     lo!=0xe2 || hi!=0xc1) return false;
  t.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
 default: return false;
 }
 *c=t; *cycles=n; return true;
}
/* $C39E is a TAI, with writable source operands. The CPU saves Y/A/X
 * before the transfer and restores X/A/Y afterward, even when the source
 * aliases the stack. No IRQ is sampled inside the instruction. */
static bool clip_entry(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,
    unsigned *cycles,bool jp)
{
 static const uint8_t tail[]={0x62,0x20,0x20,0x00,0x20,0x00,0xc2};
 uint16_t caller=sprite_c100(b,jp)?0xc13f:
  selected_frame(b,jp)?(jp?0x4952:0x4958):(jp?0x49e3:0x49e9);
 if(b->mpr[6]!=0x69 || c->sp!=0xe2 || !frame(b,0xe4,0,jp) ||
    !eq(b,st(c->sp,1),0xe4) || !eq(b,st(c->sp,2),0xc1) ||
    !eq(b,0x2001,caller&255u) || !eq(b,0x2002,caller>>8) ||
    !eq(b,0x2003,0xe2) || !eq(b,0x2004,0xc1) ||
    !eq(b,0xc39e,0xf3) || !code(b,0xc3a1,tail,sizeof tail)) return false;
 TheronV1ColdCpu t=*c;
 if(t.pc==0xc39e) {
  uint8_t lo,hi,v;
  if(!push(b,&t,t.y) || !push(b,&t,t.a) || !push(b,&t,t.x) ||
     !rd(b,0xc39f,&lo) || !rd(b,0xc3a0,&hi)) return false;
  uint16_t src=(uint16_t)(lo|((unsigned)hi<<8));
  for(unsigned i=0;i<32;i++)
   if(!rd(b,(uint16_t)(src+(i&1u)),&v) ||
      !wr(b,(uint16_t)(0x2062u+i),v)) return false;
  if(!pop(b,&t,&t.x) || !pop(b,&t,&t.a) || !pop(b,&t,&t.y)) return false;
  t.pc=0xc3a5; *cycles=17u+6u*32u;
 } else if(t.pc==0xc3a5) {
  if(!jsr(b,&t,0xc200)) return false;
  *cycles=7;
 } else return false;
 *c=t; return true;
}
/* $B368's second $ADB1 call reaches the same renderer with a
 * different saved pointer and return frame. */
static bool jp_b368_render_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
 return jp && b && b->bound && b->mpr[2]==0x68 &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 &&
  eq(b,0x21ee,0x16) && eq(b,0x21ef,0xce) &&
  eq(b,0x21f0,0xf8) && eq(b,0x21f1,0xcd) &&
  eq(b,0x21f2,0x17) && eq(b,0x21f3,0xa2) &&
  eq(b,0x21f6,0x91) && eq(b,0x21f7,0xb3) &&
  eq(b,0x21f8,0x27) && eq(b,0x21f9,0xb0) &&
  eq(b,0x21fa,0) && eq(b,0x21fb,0) &&
  eq(b,0x21fc,0x29) && eq(b,0x21fd,0x42) &&
  eq(b,0x21fe,0x76) && eq(b,0x21ff,0x40) &&
  eq(b,0x2001,0xbf) && eq(b,0x2002,0xae) &&
  eq(b,0x2003,0xf7) && eq(b,0x2004,0xcd) &&
  code(b,0xb025,(const uint8_t[]){0x20,0x68,0xb3},3) &&
  code(b,0xb368,(const uint8_t[]){0xad,0x13,0x27,0x8d,0x1d,0x27},6) &&
  code(b,0xaebd,(const uint8_t[]){0x20,0xf4,0xcd},3);
}
/* $C200 descriptor setup. The two mapper calls execute as ordinary
 * instructions, so IRQs may be sampled at each returned step. */
static bool descriptor(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    unsigned *cycles,bool jp)
{
 static const uint8_t original[]={
  0x64, 0x27, 0x86, 0xa0, 0x84, 0xa1, 0xa0, 0x03, 0xb1, 0x01, 0xaa, 0xc8, 0xb1, 0x01, 0x85, 0x98, 0x10, 0x11, 0x29, 0x01, 0x9f, 0x98, 0x07, 0xa5, 0x28, 0x8f, 0x98, 0x02, 0x49, 0x01, 0x85, 0x27, 0x8a, 0x80, 0x1b, 0xc5, 0x28, 0xd0, 0x06, 0xc8, 0xc8, 0xc8, 0x8a, 0x80, 0x11, 0xa9, 0x01, 0x85, 0x27, 0xc8, 0xb1, 0x01, 0x85, 0xa0, 0xc8, 0xb1, 0x01, 0x85, 0xa1, 0xc8, 0xb1, 0x01, 0x85, 0x9f, 0x20, 0xe7, 0x44, 0x1a, 0x20, 0xf1, 0x44
 };
 static const uint8_t maps[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60,
                              0x08,0x48,0x18,0x65,0x00,0x53,0x10,0x68,0x28,0x60};
 uint8_t expected[sizeof original];
 for(unsigned i=0;i<sizeof original;i++) expected[i]=original[i];
 if(!jp) { expected[0x41]=0xed; expected[0x45]=0xf7; }
 uint16_t m0=jp?0x44e7:0x44ed, m1=(uint16_t)(m0+10u);
 bool wait=!jp && lub_wait_clip_descriptor_frame(b,cpu);
 /* The second low-US bitmap reaches the same clip with $C1E4 above
  * its saved $4B35/$4B3E pointer and the $4627 far return. */
 bool low_clip=!jp && b->mpr[5]==0x70 && b->mpr[6]==0x69 &&
  eq(b,0x21e1,0xe4) && eq(b,0x21e2,0xc1) &&
  ((eq(b,0x2001,0x35) && eq(b,0x2002,0x4b)) ||
   (eq(b,0x2001,0x3e) && eq(b,0x2002,0x4b))) &&
  eq(b,0x21e6,0x27) && eq(b,0x21e7,0x46) &&
  eq(b,0x21e8,0x6a) && eq(b,0x21e9,0x5a) && eq(b,0x21ea,0xc6) &&
  eq(b,0x21eb,0xc0) && eq(b,0x21ec,0xc6) &&
  code(b,0x4b33,(const uint8_t[]){0x20,0xdf,0xc1},3) &&
  code(b,0x4b3c,(const uint8_t[]){0x20,0xdf,0xc1},3) &&
  code(b,0xc1e2,(const uint8_t[]){0x20,0x9e,0xc3},3);
 /* JP $CDF4's renderer uses the same descriptor with a BSR $CE14
  * frame and a live self-modified descriptor at $AEC0. */
 /* The US second descriptor saves $A225 and calls $ADBF from
  * $B414. Its $CDF4/$CE14 continuation shares the same $C200 body. */
 bool us_second_render=!jp && b->mpr[5]==0x70 && b->mpr[6]==0x69 &&
  eq(b,0x21f2,0x25) && eq(b,0x21f3,0xa2) &&
  eq(b,0x21f4,0x09) && eq(b,0x21f6,0x14) && eq(b,0x21f7,0xb4) &&
  code(b,0xa223,(const uint8_t[]){0x20,0x6b,0xb0,0x73,0xa0,2,1,0xeb,0xb3},9) &&
  code(b,0xb40b,(const uint8_t[]){0x20,0xbf,0xad,0xa5,0x4f,0xa2,0x09,0x20,0xbf,0xad},10);
 /* The third $A22C descriptor reaches the same renderer via $B4C5. */
 bool us_fourth_render=!jp && b->mpr[5]==0x70 && b->mpr[6]==0x69 &&
  eq(b,0x21f2,0x37) && eq(b,0x21f3,0xa2) &&
  eq(b,0x21f4,0x0a) && eq(b,0x21f6,0xa6) && eq(b,0x21f7,0xb5) &&
  code(b,0xa235,(const uint8_t[]){0x20,0x6b,0xb0,0x4a,0xa0,1,0xff,0x84,0xb5},9) &&
  code(b,0xb5a4,(const uint8_t[]){0x20,0xbf,0xad},3);
 bool us_third_render=!jp && b->mpr[5]==0x70 && b->mpr[6]==0x69 &&
  eq(b,0x21f2,0x2e) && eq(b,0x21f3,0xa2) &&
  eq(b,0x21f4,0x08) && eq(b,0x21f6,0xc7) && eq(b,0x21f7,0xb4) &&
  code(b,0xa22c,(const uint8_t[]){0x20,0x6b,0xb0,0x90,0xa0,2,0,0xb4,0xb4},9) &&
  code(b,0xb4c5,(const uint8_t[]){0x20,0xbf,0xad},3);
 bool render_clip=b->mpr[5]==0x70 && b->mpr[6]==0x69 &&
  eq(b,0x21ee,0x16) && eq(b,0x21ef,0xce) &&
  eq(b,0x21f0,0xf8) && eq(b,0x21f1,0xcd) &&
  ((eq(b,0x21f2,jp?0x0e:0x1c) && eq(b,0x21f3,0xa2) &&
    eq(b,0x21f4,0x07) && eq(b,0x21f6,jp?0xc8:0x4b) && eq(b,0x21f7,jp?0xb2:0xb3)) ||
   jp_b368_render_frame(b,jp) || us_second_render || us_third_render || us_fourth_render) &&
  eq(b,0x21f8,jp?0x27:0xaa) && eq(b,0x21f9,0xb0) &&
  eq(b,0x2001,jp?0xbf:0x42) && eq(b,0x2002,jp?0xae:0xaf) &&
  eq(b,0x2003,0xf7) && eq(b,0x2004,0xcd) &&
  code(b,0xcdf4,(const uint8_t[]){0x20,jp?0x81:0x83,0x59,0x44,0x1b,0xf0},6) &&
  code(b,0xce14,(const uint8_t[]){0x20,0x00,0xc2},3) &&
  code(b,jp?0xaebd:0xaf40,(const uint8_t[]){0x20,0xf4,0xcd},3);
 /* The second scanner row calls $C39E through $C188. Its
  * $C200 descriptor retains the caller's saved $A24D pointer. */
 bool jp_row=jp && b->mpr[5]==0x70 && b->mpr[6]==0x69 &&
  eq(b,0x21f2,0xa7) && eq(b,0x21f3,0xc3) &&
  eq(b,0x21f4,0x99) && eq(b,0x21f5,0xc1) &&
  eq(b,0x21f6,0x4d) && eq(b,0x21f7,0xa2) &&
  eq(b,0x21f8,0x27) && eq(b,0x21f9,0xb0) &&
  eq(b,0x2001,0xfc) && eq(b,0x2002,0xb7) &&
  eq(b,0x2003,0x97) && eq(b,0x2004,0xc1) &&
  code(b,0xb7fa,(const uint8_t[]){0x20,0x88,0xc1,0xc8,0x7a,0x10,0x82,0x60},8) &&
  code(b,0xc3a5,(const uint8_t[]){0x20,0x00,0xc2},3);
 uint8_t anchor=jp_row?0xf1u:render_clip?0xedu:wait?0xe2u:low_clip?0xdeu:0xe0u;
 if(b->mpr[6]!=0x69 || (!jp_row && !render_clip && !wait && !low_clip && !frame(b,0xe4,0,jp)) ||
    !eq(b,st(anchor,1),render_clip?0x16:0xa7) ||
    !eq(b,st(anchor,2),render_clip?0xce:0xc3) ||
    !eq(b,0x2001,jp_row?0xfc:render_clip?(jp?0xbf:0x42):low_clip?(eq(b,0x2001,0x35)?0x35:0x3e):
        wait?0x10:sprite_c100(b,jp)?0x3f:
        selected_frame(b,jp)?(jp?0x52:0x58):(jp?0xe3:0xe9)) ||
    !eq(b,0x2002,jp_row?0xb7:render_clip?(jp?0xae:0xaf):low_clip?0x4b:wait?0x49:sprite_c100(b,jp)?0xc1:0x49) ||
    !eq(b,0x2003,jp_row?0x97:render_clip?0xf7:0xe2) || !eq(b,0x2004,render_clip?0xcd:0xc1) ||
    !code(b,0xc200,expected,sizeof expected) || !code(b,m0,maps,sizeof maps))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 if((c.pc>=m0 && c.pc<=m0+9u) || (c.pc>=m1 && c.pc<=m1+9u)) {
  bool second=c.pc>=m1; uint16_t base=second?m1:m0;
  unsigned off=(unsigned)(c.pc-base);
  if(off==4 || off==6) return false;
  unsigned extra=off==0?0u:off==1?1u:off==8?1u:off==9?0u:2u;
  uint8_t map_sp=jp_row?0xefu:render_clip?0xebu:wait?0xe0u:low_clip?0xdcu:0xdeu;
  if(c.sp!=(uint8_t)(map_sp-extra) ||
     !eq(b,st(map_sp,1),second?0x46:0x42) ||
     !eq(b,st(map_sp,2),0xc2) )
   return false;
  switch(off) {
  case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!rd(b,0x2000,&v)) return false;
   unsigned sum=c.a+v+(c.p&1u); uint8_t old=c.a; c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
   nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,second?4:3,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9:
   if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else {
  if(c.sp!=anchor) return false;
  switch(c.pc) {
  case 0xc200: if(!wr(b,0x2027,0)) return false; c.pc+=2; n=4; break;
  case 0xc202: if(!wr(b,0x20a0,c.x)) return false; c.pc+=2; n=4; break;
  case 0xc204: if(!wr(b,0x20a1,c.y)) return false; c.pc+=2; n=4; break;
  case 0xc206: c.y=3; nz(&c,c.y); c.pc+=2; n=2; break;
  case 0xc208: case 0xc20c: case 0xc232: case 0xc237: case 0xc23c:
   if(!rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
      !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=7; break;
  case 0xc20a: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
  case 0xc20b: case 0xc227: case 0xc228: case 0xc229:
  case 0xc231: case 0xc236: case 0xc23b:
   ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
  case 0xc20e: if(!wr(b,0x2098,c.a)) return false; c.pc+=2; n=4; break;
  case 0xc210: c.pc=(c.p&0x80u)?0xc212:0xc223; n=(c.p&0x80u)?2:4; break;
  case 0xc212: c.a&=1u; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xc214: case 0xc219:
   if(!rd(b,0x2098,&v)) return false;
   if(v&(c.pc==0xc214?2u:1u)) { c.pc=0xc21e; n=8; }
   else { c.pc+=3; n=6; } break;
  case 0xc217: if(!rd(b,0x2028,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xc21c: c.a^=1u; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xc21e: case 0xc22f: if(!wr(b,0x2027,c.a)) return false; c.pc+=2; n=4; break;
  case 0xc220: case 0xc22a: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
  case 0xc221: case 0xc22b: c.pc=0xc23e; n=4; break;
  case 0xc223:
   if(!rd(b,0x2028,&v)) return false;
   c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
   c.pc+=2; n=4; break;
  case 0xc225: c.pc=(c.p&2u)?0xc227:0xc22d; n=(c.p&2u)?2:4; break;
  case 0xc22d: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xc234: case 0xc239: case 0xc23e: {
   uint16_t dest=c.pc==0xc234?0x20a0:c.pc==0xc239?0x20a1:0x209f;
   if(!wr(b,dest,c.a)) return false;
   c.pc+=2; n=4; break;
  }
  case 0xc240: if(!jsr(b,&c,m0)) return false; n=7; break;
  case 0xc243: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
  case 0xc244: if(!jsr(b,&c,m1)) return false; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
bool theron_v1_startup_sprite_target_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0x00,0x53,0x40,0x68,0x28,0x60};
 static const uint8_t entry_jp[]={0x20,0x81,0x59,0x20,0x9e,0xc3};
 static const uint8_t entry_us[]={0x20,0x83,0x59,0x20,0x9e,0xc3};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
  b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
  b->mpr[7]!=0) return false;
 uint16_t m0=jp?0x44e7:0x44ed;
 if((cpu->pc>=0xc200u && cpu->pc<0xc247u) ||
    (cpu->pc>=m0 && cpu->pc<=m0+19u))
  return descriptor(b,cpu,cycles,jp);
 /* The selected-C7 call reaches the same sprite routines with a
  * different, fully checked outer frame and a live MPR3. */
 if(b->mpr[6]==0x69u && b->mpr[5]==0x70u &&
    b->mpr[3]>=0x68u && b->mpr[3]<=0x87u &&
    (selected_frame(b,jp) || sprite_c100(b,jp) || jp_b368_render_frame(b,jp))) {
  TheronV1ColdCpu c=*cpu; unsigned n=0;
  if(c.pc==0xc1dfu || c.pc==0xc1e2u) {
   if(c.sp!=0xe4u || !code(b,0xc1dfu,jp?entry_jp:entry_us,sizeof entry_jp)) return false;
   if(c.pc==0xc1dfu) {
    bool sprite=sprite_c100(b,jp);
    if(!eq(b,st(c.sp,1),sprite?0x3f:jp?0x52:0x58) ||
       !eq(b,st(c.sp,2),sprite?0xc1:0x49) ||
       !jsr(b,&c,jp?0x5981:0x5983)) return false;
   } else {
    bool sprite=sprite_c100(b,jp);
    if(!eq(b,0x2001,sprite?0x3f:jp?0x52:0x58) ||
       !eq(b,0x2002,sprite?0xc1:0x49) ||
       !eq(b,0x2003,0xe2) || !eq(b,0x2004,0xc1) ||
       !jsr(b,&c,0xc39e)) return false;
   }
   *cpu=c; *cycles=7; return true;
  }
  if(c.pc>= (jp?0x5981u:0x5983u) && c.pc<(jp?0x59a3u:0x59a5u))
   return outline(b,cpu,cycles,jp);
  if(c.pc==0xc39eu || c.pc==0xc3a5u)
   return clip_entry(b,cpu,cycles,jp);
  if((c.pc>=0xc200u && c.pc<0xc247u) ||
     (c.pc>=(jp?0x44e7u:0x44edu) && c.pc<=(jp?0x44fbu:0x4501u)))
   return descriptor(b,cpu,cycles,jp);
  (void)n;
  return false;
 }
 if(b->mpr[3]!=0x75) return false;
 uint16_t mapper=jp?0x4505:0x450b, caller=jp?0x49de:0x49e4;
 static const uint8_t callmap_jp[]={0x20,0x05,0x45,0x20,0xdf,0xc1};
 static const uint8_t callmap_us[]={0x20,0x0b,0x45,0x20,0xdf,0xc1};
 if(!code(b,mapper,map,sizeof map) ||
  !code(b,caller,jp?callmap_jp:callmap_us,sizeof callmap_jp)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 if(c.pc>=mapper && c.pc<=mapper+9u) {
  unsigned off=(unsigned)(c.pc-mapper);
  if(off==4 || off==6) return false;
  unsigned extra=off==0?0u:off==1?1u:off==8?1u:off==9?0u:2u;
  if(c.sp!=(uint8_t)(0xe4u-extra) || !frame(b,c.sp,extra,jp) ||
   !eq(b,st(c.sp,extra+1),(uint8_t)(caller+2u)) ||
   !eq(b,st(c.sp,extra+2),(uint8_t)((caller+2u)>>8)) ||
   b->mpr[6]!=(off>=7u?0x69:0x6b)) return false;
  switch(off) {
  case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!rd(b,0x2000,&v) || v!=0x68) return false;
   unsigned sum=c.a+v+(c.p&1u); uint8_t old=c.a; c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u)); nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 5: if(c.a!=0x69 || !theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9:
   if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else if(c.pc==0xc39e || c.pc==0xc3a5) {
  return clip_entry(b,cpu,cycles,jp);
 } else if(c.pc>=(jp?0x5981u:0x5983u) && c.pc<(jp?0x59a3u:0x59a5u)) {
  if(b->mpr[6]!=0x69 || !code(b,0xc1df,jp?entry_jp:entry_us,sizeof entry_jp)) return false;
  return outline(b,cpu,cycles,jp);
 } else if(c.pc==0xc1df || c.pc==0xc1e2) {
  if(b->mpr[6]!=0x69 || c.sp!=0xe4 || !frame(b,c.sp,0,jp) ||
   !code(b,0xc1df,jp?entry_jp:entry_us,sizeof entry_jp)) return false;
  if(c.pc==0xc1df) {
   if(!eq(b,st(c.sp,1),(uint8_t)(caller+5u)) ||
      !eq(b,st(c.sp,2),(uint8_t)((caller+5u)>>8)) ||
      !jsr(b,&c,jp?0x5981:0x5983)) return false;
  } else {
   if(!eq(b,0x2001,(uint8_t)(caller+5u)) ||
      !eq(b,0x2002,(uint8_t)((caller+5u)>>8)) ||
      !eq(b,0x2003,0xe2) || !eq(b,0x2004,0xc1) ||
      !jsr(b,&c,0xc39e)) return false;
  }
  n=7;
 } else return false;
 *cpu=c; *cycles=n; return true;
}

/* $49E8/$49EE is the source-selected continuation for extent $05.
 * The VDC data ports are read on every TAI byte, including their latch
 * side effects. The block transfer is one interrupt-atomic instruction. */
bool theron_v1_startup_sprite_suffix_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 static const uint8_t jp_code[]={
  0xe6,0x08,0x03,0x01,0x13,0x40,0x23,0x65,0x03,0x02,
  0xf3,0x02,0x00,0xfc,0x2e,0x80,0x00,0xc6,0x08,0x20,0xdd,0x45
 };
 static const uint8_t us_code[]={
  0xe6,0x08,0x03,0x01,0x13,0xc0,0x23,0x67,0x03,0x02,
  0xf3,0x02,0x00,0xfd,0x2e,0x80,0x00,0xc6,0x08,0x20,0xe3,0x45
 };
 const uint8_t *code=jp?jp_code:us_code;
 uint16_t base=jp?0x49e8u:0x49eeu;
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 || cpu->sp!=0xe6) return false;
 TheronV1ColdCpu anchor=*cpu; anchor.sp=0xe0;
 if(!theron_v1_startup_sprite_clip_parent_from(b,&anchor,jp,7u)) return false;
 for(unsigned i=0;i<sizeof jp_code;i++) if(!eq(b,(uint16_t)(base+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned off=(uint16_t)(c.pc-base),n=0; uint8_t v;
 switch(off) {
 case 0:
  if(!rd(b,0x2008,&v)) return false;
  ++v; nz(&c,v); if(!wr(b,0x2008,v)) return false; c.pc+=2; n=6; break;
 case 2: case 4: case 6: case 8: {
  unsigned port=off==2 || off==8?0u:off==4?2u:3u;
  if(!b->storage.write_other || !b->storage.write_other(b->storage.other_context,
      0x1fe000u+port,code[off+1u])) return false;
  c.pc+=2; n=4; break;
 }
 case 10: {
  if(!b->storage.read_other || !b->storage.write_other) return false;
  uint16_t dest=jp?0x2efcu:0x2efdu;
  if(!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
  for(unsigned i=0;i<128;i++) {
   uint8_t byte;
   if(!rd(b,(uint16_t)(2u+(i&1u)),&byte) ||
      !wr(b,(uint16_t)(dest+i),byte)) return false;
  }
  if(!pop(b,&c,&c.x) || !pop(b,&c,&c.a) || !pop(b,&c,&c.y)) return false;
  c.pc+=7; n=17u+6u*128u; break;
 }
 case 17:
  if(!rd(b,0x2008,&v)) return false;
  --v; nz(&c,v); if(!wr(b,0x2008,v)) return false; c.pc+=2; n=6; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_startup_c100_sprite_transfer_begin(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,unsigned ratio)
{
 static const uint8_t tail[]={0x62,0x20,0x20,0x00,0x20,0x00,0xc2};
 if(!t || t->active || !b || !c || (ratio!=3 && ratio!=12) ||
    c->pc!=0xc39eu || b->mpr[5]!=0x70 ||
    !(jp ? theron_v1_startup_jp_sprite_clip_frame(b,c,false) :
          theron_v1_startup_us_sprite_clip_frame(b,c,false)) ||
    !eq(b,0x2001,0x3f) || !eq(b,0x2002,0xc1) ||
    !eq(b,0x2003,0xe2) || !eq(b,0x2004,0xc1) ||
    !eq(b,0xc39e,0xf3) || !code(b,0xc3a1,tail,sizeof tail)) return false;
 uint8_t lo,hi;
 if(!rd(b,0xc39f,&lo) || !rd(b,0xc3a0,&hi)) return false;
 *t=(TheronV1NativeLoadedTia){.src=(uint16_t)(lo|((unsigned)hi<<8)),
    .dst=0x2062u,.mode=1u,.len=32u,.ratio=ratio,.left=17u*ratio,
    .cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}

bool theron_v1_startup_us_sprite_transfer_begin(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{ return theron_v1_startup_c100_sprite_transfer_begin(t,b,c,false,ratio); }

bool theron_v1_startup_c7_sprite_transfer_begin(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,unsigned ratio)
{
 static const uint8_t tail[]={0x62,0x20,0x20,0x00,0x20,0x00,0xc2};
 if(!t || t->active || !b || !b->bound || !c || (ratio!=3 && ratio!=12) ||
    c->pc!=0xc39eu || c->sp!=0xe2u || (c->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !selected_frame(b,jp) || !eq(b,0x21e3,0xe4) || !eq(b,0x21e4,0xc1) ||
    !eq(b,0x2001,jp?0x52:0x58) || !eq(b,0x2002,0x49) ||
    !eq(b,0x2003,0xe2) || !eq(b,0x2004,0xc1) ||
    !eq(b,0xc39e,0xf3) || !code(b,0xc3a1,tail,sizeof tail)) return false;
 uint8_t lo,hi;
 if(!rd(b,0xc39f,&lo) || !rd(b,0xc3a0,&hi)) return false;
 *t=(TheronV1NativeLoadedTia){.src=(uint16_t)(lo|((unsigned)hi<<8)),
    .dst=0x2062u,.mode=1u,.len=32u,.ratio=ratio,.left=17u*ratio,
    .cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}

/* $4957/$495D is the RTS following the five-byte selected sprite
 * descriptor. The far wrapper's return and saved MPR6 remain live. */
bool theron_v1_startup_c7_sprite_return_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    cpu->pc!=(jp?0x4957u:0x495du) || cpu->sp!=0xe6u ||
    !theron_v1_startup_sprite_post_frame(b,cpu,jp) ||
    !selected_frame(b,jp) || !eq(b,cpu->pc,0x60u)) return false;
 uint8_t lo,hi;
 if(!rd(b,st(cpu->sp,1),&lo) || !rd(b,st(cpu->sp,2),&hi) ||
    lo!=(jp?0x21u:0x27u) || hi!=0x46u) return false;
 cpu->sp=(uint8_t)(cpu->sp+2u);
 cpu->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
 *cycles=7; return true;
}
