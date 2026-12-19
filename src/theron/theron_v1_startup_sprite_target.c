#include "theron_v1_startup_sprite_target.h"
#include "theron_v1_startup_sprite_frame.h"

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
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned extra,bool jp)
{
 unsigned d=4u+extra;
 return eq(b,st(sp,d),0x6b) &&
  eq(b,st(sp,d+1),jp?0x21:0x27) && eq(b,st(sp,d+2),0x46) &&
  eq(b,st(sp,d+3),0x6b) && eq(b,st(sp,d+4),jp?0xd5:0xd7) &&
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
 uint16_t base=jp?0x5981:0x5983, caller=jp?0x49e1:0x49e7;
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
 uint16_t caller=jp?0x49e3:0x49e9;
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
bool theron_v1_startup_sprite_target_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0x00,0x53,0x40,0x68,0x28,0x60};
 static const uint8_t entry_jp[]={0x20,0x81,0x59,0x20,0x9e,0xc3};
 static const uint8_t entry_us[]={0x20,0x83,0x59,0x20,0x9e,0xc3};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
  b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
  b->mpr[3]!=0x75 || b->mpr[7]!=0) return false;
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
