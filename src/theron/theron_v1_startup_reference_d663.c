#include "theron_v1_startup_reference_d663.h"
#include "theron_v1_startup_reference_scene_entry.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool eq(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return rd(b,a,&x) && x==v; }
static uint16_t st(uint8_t sp,unsigned n)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+n)); }
static bool word(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned n,uint16_t v)
{ return eq(b,st(sp,n),(uint8_t)v) && eq(b,st(sp,n+1u),(uint8_t)(v>>8)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if(!wr(b,st(c->sp,0),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,st(c->sp,0),v); }
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t dst)
{
 uint16_t raw=(uint16_t)(c->pc+2u);
 if(!push(b,c,(uint8_t)(raw>>8)) || !push(b,c,(uint8_t)raw)) return false;
 c->pc=dst; return true;
}
static bool ret(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
 uint8_t lo,hi;
 if(!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
 c->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
 uint8_t a=c->a; unsigned sum=(unsigned)a+v+(c->p&1u);
 c->a=(uint8_t)sum;
 c->p=(uint8_t)((c->p&~0x41u)|(sum>255u)|
    ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u)); nz(c,c->a);
}
static void cmp(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(c->a>=v)); nz(c,(uint8_t)(c->a-v)); }

bool theron_v1_startup_reference_d663_frame(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned d,bool jp)
{
 return b && b->bound &&
  word(b,sp,d+1u,jp?0xd81du:0xd830u) &&
  word(b,sp,d+3u,jp?0x4577u:0x457du) &&
  word(b,sp,d+5u,jp?0xcc94u:0xcca7u) &&
  word(b,sp,d+7u,jp?0x4577u:0x457du) &&
  word(b,sp,d+9u,jp?0x4621u:0x4627u) &&
  eq(b,st(sp,d+11u),0x69u) &&
  word(b,sp,d+12u,jp?0x4204u:0x4207u) &&
  word(b,sp,d+14u,0x403fu);
}
bool theron_v1_startup_reference_d663_pc(uint16_t pc,bool jp)
{
 if(pc==(jp?0x5da2u:0x5da4u)) return true;
 unsigned off=(uint16_t)(pc-(jp?0xd663u:0xd676u));
 switch(off) {
 case 0: case 3: case 4: case 7: case 10: case 11: case 14: case 17:
 case 19: case 22: case 24: case 26: case 29: case 30: case 32: case 35:
 case 38: case 40: case 43: case 44: case 47: case 48: case 55: case 56:
  return true;
 default: break;
 }
 off=(uint16_t)(pc-(jp?0x5b97u:0x5b99u));
 return off==0u || off==1u || off==2u || off==3u || off==5u ||
        off==7u || off==9u || off==10u || off==11u;
}

bool theron_v1_startup_reference_d663_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_reference_d663_pc(cpu->pc,jp) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[6]!=0x6a ||
    b->mpr[7]!=0 || !eq(b,0x4036,jp?0x4a:0x50)) return false;
 if(cpu->pc==(jp?0x5da2u:0x5da4u)) {
  /* The selected first far call returns to the RTS in $5D9D/$5D9F.
   * Its caller is still $D663/$D676, above the selected-scene frame. */
  uint16_t callsite=jp?0x5d9du:0x5d9fu;
  if(cpu->sp!=0xeeu || !word(b,cpu->sp,1,jp?0xd665u:0xd678u) ||
     !theron_v1_startup_reference_d663_frame(b,cpu->sp,2,jp) ||
     !eq(b,callsite,0x20) || !eq(b,callsite+1u,jp?0xddu:0xe3u) ||
     !eq(b,callsite+2u,0x45) || !eq(b,callsite+3u,0xfd) ||
     !eq(b,callsite+4u,0x93) || !eq(b,callsite+5u,0x60)) return false;
  TheronV1ColdCpu c=*cpu;
  if(!ret(b,&c)) return false;
  *cpu=c; *cycles=7; return true;
 }
 uint16_t start=jp?0xd663u:0xd676u, test=jp?0x5b97u:0x5b99u;
 uint16_t low=jp?0x29bfu:0x29c0u, high=jp?0x29c3u:0x29c4u;
 uint8_t code[]={
  0x20,jp?0x9d:0x9f,0x5d,0x18,0x7d,(uint8_t)low,0x29,0x9d,(uint8_t)low,0x29,
  0x98,0x7d,(uint8_t)high,0x29,0x9d,(uint8_t)high,0x29,0x80,0x18,
  0x20,jp?0x9d:0x9f,0x5d,0x85,0x8a,0x84,0x8b,0xbd,(uint8_t)low,0x29,
  0x38,0xe5,0x8a,0x9d,(uint8_t)low,0x29,0xbd,(uint8_t)high,0x29,
  0xe5,0x8b,0x9d,(uint8_t)high,0x29,0xda,0x20,(uint8_t)test,0x5b,
   0xa8,0xf0,0x05,0x20,jp?0xdd:0xe3,0x45,0xed,0x92,0xfa,0x60};
 static const uint8_t testcode[]={0x8a,0x1a,0xa8,0xc5,0xdb,0xd0,0x03,0xa9,1,0x60,0x62,0x60};
 unsigned off=(uint16_t)(cpu->pc-start), toff=(uint16_t)(cpu->pc-test), len=0,n=0;
 bool predicate=toff<sizeof testcode;
 if(predicate) {
  bool selected_draw=cpu->sp==0xecu &&
    word(b,cpu->sp,1,jp?0xd6b3u:0xd6c6u) &&
    word(b,cpu->sp,3,jp?0x4577u:0x457du) &&
    theron_v1_startup_scene_draw_frame(b,jp);
  if(!selected_draw && (cpu->sp!=0xed || !word(b,cpu->sp,1,(uint16_t)(start+46u)) ||
     !theron_v1_startup_reference_d663_frame(b,cpu->sp,3,jp))) return false;
  switch(toff) {
  case 0: case 1: case 2: case 9: case 10: case 11: len=1; break;
  case 3: case 5: case 7: len=2; break;
  default: return false;
  }
  for(unsigned i=0;i<len;i++) if(!eq(b,(uint16_t)(cpu->pc+i),testcode[toff+i])) return false;
 } else {
  uint8_t sp=off==44u || off==47u || off==48u || off==50u || off==55u ? 0xefu:0xf0u;
  if(cpu->sp!=sp || !theron_v1_startup_reference_d663_frame(b,cpu->sp,(unsigned)(0xf0u-sp),jp))
   return false;
  switch(off) {
  case 3: case 10: case 29: case 43: case 47: case 55: case 56: len=1; break;
  case 17: case 22: case 24: case 30: case 38: case 48: len=2; break;
  case 0: case 4: case 7: case 11: case 14: case 19: case 26:
  case 32: case 35: case 40: case 44: len=3; break;
  default: return false;
  }
  /* Offsets 31/37 are SBC zp; 32/35/39 are store/load/store. */
  for(unsigned i=0;i<len;i++) if(!eq(b,(uint16_t)(cpu->pc+i),code[off+i])) return false;
 }
 TheronV1ColdCpu c=*cpu; uint8_t v;
#define G(x) do { if(!(x)) return false; } while(0)
 if(predicate) {
  switch(toff) {
  case 0: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
  case 1: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
  case 2: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
  case 3: G(rd(b,0x20db,&v)); cmp(&c,v); c.pc+=2; n=4; break;
  case 5:
   if(!(c.p&2u)) { c.pc+=5; n=4; } else { c.pc+=2; n=2; } break;
  case 7: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
  case 9: G(ret(b,&c)); n=7; break;
  case 10: c.a=0; ++c.pc; n=2; break; /* CLA */
  case 11: G(ret(b,&c)); n=7; break;
  default: return false;
  }
 } else {
  switch(off) {
  case 0: case 19: G(call(b,&c,jp?0x5d9du:0x5d9fu)); n=7; break;
  case 3: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 4: case 11: G(rd(b,(uint16_t)((off==4u?low:high)+c.x),&v));
   adc(&c,v); c.pc+=3; n=5; break;
  case 7: case 14: G(wr(b,(uint16_t)((off==7u?low:high)+c.x),c.a));
   c.pc+=3; n=5; break;
  case 10: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
  case 17: c.pc+=26; n=4; break; /* BRA to PHX */
  case 22: G(wr(b,0x208a,c.a)); c.pc+=2; n=4; break;
  case 24: G(wr(b,0x208b,c.y)); c.pc+=2; n=4; break;
  case 26: case 35: G(rd(b,(uint16_t)((off==26u?low:high)+c.x),&c.a));
   nz(&c,c.a); c.pc+=3; n=5; break;
  case 29: c.p|=1u; ++c.pc; n=2; break;
  case 30: case 38: G(rd(b,off==30u?0x208a:0x208b,&v));
   adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
  case 32: case 40: G(wr(b,(uint16_t)((off==32u?low:high)+c.x),c.a));
   c.pc+=3; n=5; break;
  case 43: G(push(b,&c,c.x)); ++c.pc; n=3; break;
  case 44: G(call(b,&c,test)); n=7; break;
  case 47: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
  case 48: if(c.p&2u) { c.pc+=7; n=4; } else { c.pc+=2; n=2; } break;
  case 55: G(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
  case 56: G(ret(b,&c)); n=7; break;
  default: return false;
  }
 }
#undef G
 *cpu=c; *cycles=n; return true;
}
