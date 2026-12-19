#include "theron_v1_startup_cde0.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool byte(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return rd(b,a,&x) && x==v; }
static bool word(TheronV1SceneColdMappedBus *b,uint16_t a,uint16_t v)
{ return byte(b,a,(uint8_t)v) && byte(b,(uint16_t)(a+1u),(uint8_t)(v>>8)); }
static uint16_t stack(uint8_t sp,unsigned off)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+off)); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,bool jp)
{
 return word(b,stack(sp,off+1u),jp?0x4621u:0x4627u) &&
  byte(b,stack(sp,off+3u),0x6au) &&
  word(b,stack(sp,off+4u),jp?0xcc14u:0xcc27u) &&
  word(b,stack(sp,off+6u),jp?0x4577u:0x457du) &&
  word(b,stack(sp,off+8u),jp?0x4621u:0x4627u) &&
  byte(b,stack(sp,off+10u),0x69u) &&
  word(b,stack(sp,off+11u),jp?0x4204u:0x4207u) &&
  word(b,stack(sp,off+13u),0x403fu);
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(c->a>=v)); nz(c,(uint8_t)(c->a-v)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
 if (!wr(b,stack(c->sp,0),v)) return false;
 --c->sp; return true;
}
static bool jsr(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t to)
{
 uint16_t raw=(uint16_t)(c->pc+2u);
 if (!push(b,c,(uint8_t)(raw>>8)) || !push(b,c,(uint8_t)raw)) return false;
 c->pc=to; return true;
}
static bool rts(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
 uint8_t lo,hi;
 ++c->sp; if (!rd(b,stack(c->sp,0),&lo)) return false;
 ++c->sp; if (!rd(b,stack(c->sp,0),&hi)) return false;
 c->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); return true;
}
bool theron_v1_startup_cde0_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
     b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
     b->mpr[6]!=0x6b || b->mpr[7]!=0 || !byte(b,0x4036,jp?0x4a:0x50))
  return false;
 uint16_t base=jp?0xcde0u:0xcdeeu, child=jp?0x5ba3u:0x5ba5u;
 uint16_t wait=jp?0x4526u:0x452cu, next=jp?0x5d50u:0x5d52u;
 uint8_t slot=jp?0x1cu:0x1du, count=jp?0x1eu:0x1fu;
 const uint8_t code[]={
  0xad,slot,0x2e,0xf0,0x31,0xee,0x22,0x29,0xee,0x25,0x29,
  0x20,(uint8_t)wait,(uint8_t)(wait>>8),0xae,slot,0x2e,0xca,
  0x9c,slot,0x2e,0xa9,0x90,0x20,(uint8_t)child,(uint8_t)(child>>8),
  0x20,(uint8_t)next,(uint8_t)(next>>8),0xee,count,0x2e,
  0xad,0x0d,0x29,0xc9,0x07,0x90,0x0c,0xc9,0x0b,0xb0,0x08,
  0xa9,0x06,0x8d,0x0d,0x29,0x8e,0x0e,0x29,0xee,0x23,0x29,0x60};
 const uint8_t child_code[]={0x1d,jp?0x6f:0x70,0x29,0x9d,jp?0x6f:0x70,0x29,0x60};
 for (unsigned i=0;i<sizeof code;i++) if (!byte(b,(uint16_t)(base+i),code[i])) return false;
 for (unsigned i=0;i<sizeof child_code;i++) if (!byte(b,(uint16_t)(child+i),child_code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 if (c.pc>=child && c.pc<=child+6u) {
  /* $CDF7/$CE05 JSR leaves its real return above the far frame. */
  if (c.sp!=0xefu || !word(b,stack(c.sp,1u),(uint16_t)(base+25u)) ||
      !frame(b,c.sp,2u,jp)) return false;
  uint16_t addr=(uint16_t)((jp?0x296fu:0x2970u)+c.x);
  switch ((unsigned)(c.pc-child)) {
  case 0:
   if (!rd(b,addr,&v)) return false;
   c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
  case 3: if (!wr(b,addr,c.a)) return false; c.pc+=3; n=5; break;
  case 6: if (!rts(b,&c)) return false; n=7; break;
  default: return false;
  }
 } else {
  if (c.sp!=0xf1u || !frame(b,c.sp,0,jp)) return false;
  switch ((unsigned)(uint16_t)(c.pc-base)) {
  case 0: if (!rd(b,(uint16_t)(0x2e00u|slot),&c.a)) return false;
   nz(&c,c.a); c.pc+=3; n=5; break;
  case 3: if(c.p&2u) { c.pc=(uint16_t)(base+0x36u); n=4; }
   else { c.pc+=2; n=2; } break;
  case 5: case 8: case 29: case 51: {
   uint16_t addr=(uint16_t)(code[(uint16_t)(c.pc-base)+1u]|
       ((uint16_t)code[(uint16_t)(c.pc-base)+2u]<<8));
   if (!rd(b,addr,&v)) return false;
   ++v; if (!wr(b,addr,v)) return false;
   nz(&c,v); c.pc+=3; n=7; break;
  }
  case 11: if (!jsr(b,&c,wait)) return false; n=7; break;
  case 14: if (!rd(b,(uint16_t)(0x2e00u|slot),&c.x)) return false;
   nz(&c,c.x); c.pc+=3; n=5; break;
  case 17: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
  case 18: if (!wr(b,(uint16_t)(0x2e00u|slot),0)) return false;
   c.pc+=3; n=5; break;
  case 21: c.a=0x90; nz(&c,c.a); c.pc+=2; n=2; break;
  case 23: if (!jsr(b,&c,child)) return false; n=7; break;
  case 26: if (!jsr(b,&c,next)) return false; n=7; break;
  case 32: if (!rd(b,0x290d,&c.a)) return false;
   nz(&c,c.a); c.pc+=3; n=5; break;
  case 35: case 39: cmp(&c,code[(uint16_t)(c.pc-base)+1u]); c.pc+=2; n=2; break;
  case 37: case 41: {
   unsigned off=(uint16_t)(c.pc-base);
   bool take=off==37?!(c.p&1u):!!(c.p&1u);
   c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)code[off+1u]:0)); n=take?4:2; break;
  }
  case 43: c.a=6; nz(&c,c.a); c.pc+=2; n=2; break;
  case 45: if (!wr(b,0x290d,c.a)) return false; c.pc+=3; n=5; break;
  case 48: if (!wr(b,0x290e,c.x)) return false; c.pc+=3; n=5; break;
  case 54: if (!rts(b,&c)) return false; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_startup_cde0_caller_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
     b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
     b->mpr[6]!=0x6a || b->mpr[7]!=0 || cpu->sp!=0xf6 ||
     !byte(b,0x4036,jp?0x4a:0x50) ||
     !word(b,stack(cpu->sp,1),jp?0x4577:0x457d) ||
     !word(b,stack(cpu->sp,3),jp?0x4621:0x4627) ||
     !byte(b,stack(cpu->sp,5),0x69) ||
     !word(b,stack(cpu->sp,6),jp?0x4204:0x4207) ||
     !word(b,stack(cpu->sp,8),0x403f)) return false;
 uint16_t base=jp?0xcc09u:0xcc1cu, trampoline=jp?0x45ddu:0x45e3u;
 const uint8_t code[]={0x20,(uint8_t)trampoline,(uint8_t)(trampoline>>8),0x02,0xaf,
  0x80,0x0d,0x20,(uint8_t)trampoline,(uint8_t)(trampoline>>8),jp?0xe0:0xee,0x6d,
  0xa6,0xda,0xca,0x20,(uint8_t)trampoline,(uint8_t)(trampoline>>8),jp?0x77:0x85,0x6c,0xa6,0x40};
 for (unsigned i=0;i<sizeof code;i++)
  if (!byte(b,(uint16_t)(base+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch ((uint16_t)(c.pc-base)) {
 case 5: c.pc=(uint16_t)(c.pc+2u+0x0du); n=4; break;
 case 12:
  if (!rd(b,0x20da,&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 14: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
