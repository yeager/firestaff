#include "theron_v1_startup_46f9_caller.h"
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool eq(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return rd(b,a,&x) && x==v; }
static uint16_t st(uint8_t sp,unsigned off)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+off)); }
static bool sw(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t v)
{ return eq(b,st(sp,off),(uint8_t)v) && eq(b,st(sp,off+1),(uint8_t)(v>>8)); }
static bool outer(TheronV1SceneColdMappedBus *b,uint8_t sp,bool jp)
{
 return sw(b,sp,1,jp?0x4577:0x457d) && sw(b,sp,3,jp?0x4621:0x4627) &&
  eq(b,st(sp,5),0x6a) && sw(b,sp,6,jp?0xcc1c:0xcc2f) &&
  sw(b,sp,8,jp?0x4577:0x457d) && sw(b,sp,10,jp?0x4621:0x4627) &&
  eq(b,st(sp,12),0x69) && sw(b,sp,13,jp?0x4204:0x4207) &&
  sw(b,sp,15,0x403f);
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(c->a>=v)); nz(c,(uint8_t)(c->a-v)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if(!wr(b,st(c->sp,0),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,st(c->sp,0),v); }
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t to)
{
 uint16_t raw=(uint16_t)(c->pc+2);
 if(!push(b,c,(uint8_t)(raw>>8)) || !push(b,c,(uint8_t)raw)) return false;
 c->pc=to; return true;
}
static bool ret(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
 uint8_t lo,hi;
 if(!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
 c->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); return true;
}
bool theron_v1_startup_46f9_caller_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
  b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
  b->mpr[3]!=0x6b || b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
  cpu->sp!=0xef || !outer(b,cpu->sp,jp)) return false;
 uint16_t base=jp?0xcc9e:0xccac;
 static const uint8_t code_jp[]={
  0xbd,0x77,0x29,0x1d,0x7b,0x29,0xd0,0x07,0x62,0x20,0x3c,0x4c,
  0xa6,0xbb,0x60,0xa9,0x01,0x85,0xb8,0xa6,0xbb,0x20,0x60,0x5b,
  0x85,0xb9,0xa5,0x36,0xc9,0xff,0xd0,0x06,0xa5,0x37,0xc9,0xff,
  0xf0,0x08,0xa0,0x02,0xb1,0x14,0xf0,0x33,0x80,0x04,0xa9,0x66,
  0x85,0xb9,0xa6,0xba,0xa5,0xb9,0x20,0xd3,0x5d
 };
 static const uint8_t code_us[]={
  0xbd,0x78,0x29,0x1d,0x7c,0x29,0xd0,0x07,0x62,0x20,0x42,0x4c,
  0xa6,0xbb,0x60,0xa9,0x01,0x85,0xb8,0xa6,0xbb,0x20,0x62,0x5b,
  0x85,0xb9,0xa5,0x36,0xc9,0xff,0xd0,0x06,0xa5,0x37,0xc9,0xff,
  0xf0,0x08,0xa0,0x02,0xb1,0x14,0xf0,0x33,0x80,0x04,0xa9,0x66,
  0x85,0xb9,0xa6,0xba,0xa5,0xb9,0x20,0xd5,0x5d
 };
 const uint8_t *code=jp?code_jp:code_us;
 for(unsigned i=0;i<sizeof code_jp;i++) if(!eq(b,(uint16_t)(base+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 switch((uint16_t)(c.pc-base)) {
 case 0:
  if(!rd(b,(uint16_t)((jp?0x2977:0x2978)+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 3:
  if(!rd(b,(uint16_t)((jp?0x297b:0x297c)+c.x),&v)) return false;
  c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
 case 6: if(!(c.p&2u)) { c.pc=base+15; n=4; } else { c.pc+=2; n=2; } break;
 case 8: c.a=0; ++c.pc; n=2; break; /* CLA */
 case 9: if(!call(b,&c,jp?0x4c3c:0x4c42)) return false; n=7; break;
 case 12: if(!rd(b,0x20bb,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
 case 14: if(!ret(b,&c)) return false; n=7; break;
 case 15: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
 case 17: if(!wr(b,0x20b8,c.a)) return false; c.pc+=2; n=4; break;
 case 19: if(!rd(b,0x20bb,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
 case 21: if(!call(b,&c,jp?0x5b60:0x5b62)) return false; n=7; break;
 case 24: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 case 26: if(!rd(b,0x2036,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 28: cmp(&c,0xff); c.pc+=2; n=2; break;
 case 30: if(!(c.p&2u)) { c.pc=base+38; n=4; } else { c.pc+=2; n=2; } break;
 case 32: if(!rd(b,0x2037,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 34: cmp(&c,0xff); c.pc+=2; n=2; break;
 case 36: if(c.p&2u) { c.pc=base+46; n=4; } else { c.pc+=2; n=2; } break;
 case 38: c.y=2; nz(&c,c.y); c.pc+=2; n=2; break;
 case 40:
  if(!rd(b,0x2014,&lo) || !rd(b,0x2015,&hi) ||
   !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=7; break;
 case 42: if(c.p&2u) { c.pc=base+95; n=4; } else { c.pc+=2; n=2; } break;
 case 44: c.pc=base+50; n=4; break;
 case 46: c.a=0x66; nz(&c,c.a); c.pc+=2; n=2; break;
 case 48: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 case 50: if(!rd(b,0x20ba,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
 case 52: if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 54: if(!call(b,&c,jp?0x5dd3:0x5dd5)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
