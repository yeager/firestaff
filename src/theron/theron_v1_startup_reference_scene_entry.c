#include "theron_v1_startup_reference_scene_entry.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool byte(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return rd(b,a,&x) && x==v; }
static bool word(TheronV1SceneColdMappedBus *b,uint16_t a,uint16_t v)
{ return byte(b,a,(uint8_t)v) && byte(b,(uint16_t)(a+1u),(uint8_t)(v>>8)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if(!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(c->a>=v)); nz(c,(uint8_t)(c->a-v)); }

static bool scene_call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t dst)
{
 uint16_t raw=(uint16_t)(c->pc+2u);
 if(!push(b,c,(uint8_t)(raw>>8)) || !push(b,c,(uint8_t)raw)) return false;
 c->pc=dst; return true;
}
static bool scene_ret(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
 uint8_t lo,hi;
 if(!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
 c->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); return true;
}

bool theron_v1_startup_reference_scene_entry_pc(uint16_t pc,bool jp)
{
 switch((uint16_t)(pc-(jp?0xd7dbu:0xd7eeu))) {
 case 0: case 2: case 4: case 5: case 6: case 8:
 case 15: case 17: case 19: case 21: case 22: case 24: case 26:
 case 28: case 30: case 31: case 33: case 34: case 35: case 37:
 case 40: case 42: case 45: case 47: case 49: case 52: case 54:
 case 57: case 59: case 62: case 64:
 case 67: case 70: case 72: case 74: case 76: case 78: case 80:
 case 82: case 84: case 86: case 88: case 90: case 92: case 94:
 case 99: case 101: case 103: case 105: case 107: case 109:
 case 111: case 113: case 115: case 118: case 121: case 123: case 130:
 case 196: case 198: case 200: case 202: case 204:
 case 240: case 242: case 244: case 247: case 249: case 251:
 case 253: case 255: case 258: case 261:
  return true;
 default: return false;
 }
}
bool theron_v1_startup_reference_scene_entry_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_reference_scene_entry_pc(cpu->pc,jp) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
    cpu->sp!=0xf2 || !byte(b,0x4036,jp?0x4a:0x50) ||
    !word(b,0x21f3,jp?0x4577:0x457d) ||
    !word(b,0x21f5,jp?0xcc94:0xcca7) ||
    !word(b,0x21f7,jp?0x4577:0x457d) ||
    !word(b,0x21f9,jp?0x4621:0x4627) || !byte(b,0x21fb,0x69) ||
    !word(b,0x21fc,jp?0x4204:0x4207) || !word(b,0x21fe,0x403f)) return false;
 uint16_t gateway=jp?0xd7d7u:0xd7eau, base=(uint16_t)(gateway+4u);
 unsigned off_branch=(uint16_t)(cpu->pc-base);
 /* The selected draw returns here with the original far frame intact. */
 if(off_branch>=247u) {
  static const uint8_t tail[]={0xa5,0xb8,0xf0,0x07,0xa6,0xba,0xa9,0x00,
      0x20,0,0x5b,0xee,0x26,0x29,0x60};
  unsigned at=off_branch-247u;
  unsigned len=off_branch==255u || off_branch==258u?3u:
      off_branch==261u?1u:2u;
  if(at+len>sizeof tail) return false;
  for(unsigned i=0;i<len;i++) {
   uint8_t v=tail[at+i];
   if(at+i==9u) v=jp?0xa3:0xa5;
   if(!byte(b,(uint16_t)(cpu->pc+i),v)) return false;
  }
  TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
  switch(off_branch) {
  case 247: if(!rd(b,0x20b8,&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=4; break;
  case 249: if(c.p&2u) { c.pc+=9; n=4; } else { c.pc+=2; n=2; } break;
  case 251: if(!rd(b,0x20ba,&c.x)) return false;
   nz(&c,c.x); c.pc+=2; n=4; break;
  case 253: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
  case 255: if(!scene_call(b,&c,jp?0x5ba3u:0x5ba5u)) return false; n=7; break;
  case 258: if(!rd(b,0x2926,&v)) return false;
   ++v; if(!wr(b,0x2926,v)) return false; nz(&c,v); c.pc+=3; n=6; break;
  case 261: if(!scene_ret(b,&c)) return false; n=7; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 if(off_branch>=196u) {
  /* $D89F/$D8B2 dispatches stage $0A separately. Other stages
   * converge on $D8CB/$D8DE with the same selected-scene frame. */
  static const uint8_t head[]={0xa5,0xbb,0xc9,0x0a,0xd0,0x26,0xa5,0xb9};
  static const uint8_t join[]={0xa6,0xba,0xa5,0xbb,0x20,0,0xd6};
  unsigned at=off_branch>=240u?off_branch-240u:off_branch-196u;
  const uint8_t *bytes=off_branch>=240u?join:head;
  unsigned size=off_branch>=240u?sizeof join:sizeof head;
  unsigned len=off_branch==244u?3u:off_branch==204u?0u:2u;
  if(off_branch==204u) {
   if(!byte(b,cpu->pc,0x20) || !byte(b,cpu->pc+1u,jp?0xf7:0xf9) ||
      !byte(b,cpu->pc+2u,0x58)) return false;
  } else if(at+len>size) return false;
  for(unsigned i=0;i<len;i++) {
   uint8_t expected=bytes[at+i];
   if(off_branch==244u && i==1u) expected=jp?0x9c:0xaf;
   if(!byte(b,(uint16_t)(cpu->pc+i),expected)) return false;
  }
  TheronV1ColdCpu c=*cpu; unsigned n=0;
  switch(off_branch) {
  case 196: case 202: case 242:
   if(!rd(b,off_branch==202?0x20b9:0x20bb,&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=4; break;
  case 198: cmp(&c,0x0a); c.pc+=2; n=2; break;
  case 200:
   if(!(c.p&2u)) { c.pc=(uint16_t)(base+240u); n=4; }
   else { c.pc+=2; n=2; } break;
  case 240: if(!rd(b,0x20ba,&c.x)) return false;
   nz(&c,c.x); c.pc+=2; n=4; break;
  case 204: case 244: {
   uint16_t raw=(uint16_t)(c.pc+2u);
   if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
   c.pc=off_branch==204?(jp?0x58f7:0x58f9):(jp?0xd69c:0xd6af);
   n=7; break;
  }
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 const uint8_t code[]={0x85,0xbb,0x86,0xba,0x8a,0x1a,0x85,0xb7,
    0x73,0x36,0x20,0xb5,0x20,0x02,0x00,0xa5,0x36,0xc9,0xff,
    0xd0,0x01,0x60,0xa5,0xbb,0xc9,0x1e,0x90,0x13,
    0xa5,0xbb,0x38,0xe9,0x1e,0x0a,0xaa,0xa5,0x36,
    0x9d,jp?0x0a:0x0b,0x2e,0xa5,0x37,0x9d,jp?0x0b:0x0c,0x2e,
    0x80,0x0f,0xa6,0xba,0x20,jp?0x8d:0x8f,0x5b,
    0xa5,0x36,0x99,jp?0x0b:0x0c,0x2c,0xa5,0x37,
    0x99,jp?0x83:0x84,0x2c,0xa6,0xba,
    0x20,jp?0x63:0x76,0xd6,
    0x20,jp?0xe4:0xe6,0x5b,0x85,0xb9,0x64,0xb8,
    0xa5,0xb7,0xc5,0xdb,0xd0,0x02,0xe6,0xb8,
    0xa5,0xb9,0x85,0x8a,0xa9,0x01,0x85,0x8b,
    0xa5,0xbb,0xa6,0xba,0x20,jp?0xdd:0xe3,0x45,
    0x91,0xcf,0xa5,0xbb,0xc9,0x02,0xb0,0x5b,0xa5,0xbb,0xc9,0x01,
    0xd0,0x23,0xa6,0xba,0xa9,0x80,0x20,jp?0xa3:0xa5,0x5b,
    0xad,jp?0x1c:0x1d,0x2e,0xc5,0xb7,0xd0,0x05,
    0x20,jp?0xdd:0xe3,0x45,0xe0,0x6d,0xa5,0xb9};
 if(!byte(b,gateway,0x20) || !word(b,(uint16_t)(gateway+1u),jp?0x453a:0x4540) ||
    !byte(b,(uint16_t)(gateway+3u),0x07)) return false;
 unsigned off=(uint16_t)(cpu->pc-base),len;
 if(off>=sizeof code) return false;
 switch(code[off]) {
 case 0x8a: case 0x1a: case 0x60: case 0x38: case 0x0a: case 0xaa:
  len=1; break;
 case 0x85: case 0x86: case 0xa5: case 0xc9: case 0xd0: case 0x90:
 case 0xe9: case 0x80: case 0xb0: case 0xa6: case 0x64: case 0xc5:
 case 0xe6: case 0xa9: len=2; break;
 case 0xad: case 0x9d: case 0x99: case 0x20: len=3; break;
 case 0x73: len=7; break;
 default: return false;
 }
 if(off+len>sizeof code) return false;
 for(unsigned i=0;i<len;i++)
  if(!byte(b,(uint16_t)(cpu->pc+i),code[off+i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch((uint16_t)(c.pc-base)) {
 case 0: if(!wr(b,0x20bb,c.a)) return false; c.pc+=2; n=4; break;
 case 2: if(!wr(b,0x20ba,c.x)) return false; c.pc+=2; n=4; break;
 case 4: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
 case 5: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
 case 6: if(!wr(b,0x20b7,c.a)) return false; c.pc+=2; n=4; break;
 case 8:
  /* TII retains the registers through three stack writes. */
  if(!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
  for(unsigned i=0;i<2;i++)
   if(!rd(b,(uint16_t)(0x2036u+i),&v) || !wr(b,(uint16_t)(0x20b5u+i),v))
    return false;
  if(!pop(b,&c,&c.x) || !pop(b,&c,&c.a) || !pop(b,&c,&c.y)) return false;
  c.pc+=7; n=29; break;
 case 15: if(!rd(b,0x2036,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 17: cmp(&c,0xff); c.pc+=2; n=2; break;
 case 19: if(!(c.p&2u)) { c.pc+=3; n=4; } else { c.pc+=2; n=2; } break;
 case 21: {
  uint8_t lo,hi;
  if(!rd(b,0x21f3,&lo) || !rd(b,0x21f4,&hi)) return false;
  c.sp+=2; c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
 }
 case 22: if(!rd(b,0x20bb,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 24: cmp(&c,0x1e); c.pc+=2; n=2; break;
 case 26: if(!(c.p&1u)) { c.pc+=21; n=4; } else { c.pc+=2; n=2; } break;
 case 28: if(!rd(b,0x20bb,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 30: c.p|=1u; ++c.pc; n=2; break;
 case 31: {
  /* SEC followed by SBC #$1E selects the direct slot window. */
  unsigned sum=c.a+(uint8_t)~0x1eu+(c.p&1u);
  uint8_t out=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u)|
      (((c.a^0x1eu)&(c.a^out)&0x80u)?0x40u:0u));
  c.a=out; nz(&c,c.a); c.pc+=2; n=2; break;
 }
 case 33: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  nz(&c,c.a); ++c.pc; n=2; break;
 case 34: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
 case 35: case 40: case 52: case 57:
  if(!rd(b,(uint16_t)(0x2036u+(((uint16_t)(c.pc-base)==40u ||
      (uint16_t)(c.pc-base)==57u)?1u:0u)),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 37: case 42: {
  uint16_t addr=(uint16_t)((jp?0x2e0au:0x2e0bu)+
      ((c.pc-base)==42u?1u:0u)+c.x);
  if(!wr(b,addr,c.a)) return false;
  c.pc+=3; n=5; break;
 }
 case 45: c.pc+=17; n=4; break;
 case 47: case 62:
  if(!rd(b,0x20ba,&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 49: {
  /* The indexed path calls the shared slot-index routine. */
  uint16_t raw=(uint16_t)(c.pc+2u);
  if(!wr(b,0x21f2,(uint8_t)(raw>>8)) || !wr(b,0x21f1,(uint8_t)raw))
   return false;
  c.sp-=2; c.pc=jp?0x5b8du:0x5b8fu; n=7; break;
 }
 case 54: case 59: {
  uint16_t addr=(uint16_t)(((c.pc-base)==54u?
      (jp?0x2c0bu:0x2c0cu):(jp?0x2c83u:0x2c84u))+c.y);
  if(!wr(b,addr,c.a)) return false;
  c.pc+=3; n=5; break;
 }
 case 64: case 67: case 94: case 115: {
  uint16_t raw=(uint16_t)(c.pc+2u);
  uint16_t target=(uint16_t)(((uint16_t)code[off+2u]<<8)|code[off+1u]);
  if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw))
   return false;
  c.pc=target; n=7; break;
 }
 case 70: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 case 72: if(!wr(b,0x20b8,0)) return false; c.pc+=2; n=4; break;
 case 74: if(!rd(b,0x20b7,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 76:
  if(!rd(b,0x20db,&v)) return false;
  cmp(&c,v); c.pc+=2; n=4; break;
 case 78: if(!(c.p&2u)) { c.pc+=4; n=4; } else { c.pc+=2; n=2; } break;
 case 80:
  if(!rd(b,0x20b8,&v)) return false;
  ++v; if(!wr(b,0x20b8,v)) return false;
  nz(&c,v); c.pc+=2; n=6; break;
 case 82: if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 84: if(!wr(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
 case 86: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
 case 88: if(!wr(b,0x208b,c.a)) return false; c.pc+=2; n=4; break;
 case 90: if(!rd(b,0x20bb,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 92: if(!rd(b,0x20ba,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
 case 99: if(!rd(b,0x20bb,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 101: cmp(&c,2); c.pc+=2; n=2; break;
 case 103: if(c.p&1u) { c.pc+=0x5du; n=4; } else { c.pc+=2; n=2; } break;
 case 105: if(!rd(b,0x20bb,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 107: cmp(&c,1); c.pc+=2; n=2; break;
 case 109: if(!(c.p&2u)) { c.pc+=0x25u; n=4; } else { c.pc+=2; n=2; } break;
 case 111: if(!rd(b,0x20ba,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
 case 113: c.a=0x80; nz(&c,c.a); c.pc+=2; n=2; break;
 /* Return from the selected bit setter. The next JSR is a separate
  * gateway handoff when the slot count matches. */
 case 118:
  if(!rd(b,jp?0x2e1c:0x2e1d,&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 121: if(!rd(b,0x20b7,&v)) return false; cmp(&c,v); c.pc+=2; n=4; break;
 case 123:
  if(!(c.p&2u)) { c.pc+=7; n=4; } else { c.pc+=2; n=2; } break;
 case 130: if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

#include "theron_v1_native_game_command.h"

bool theron_v1_startup_scene_draw_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0) return false;
 uint16_t call=jp?0xd8cf:0xd8e2;
 return byte(b,0x4036,jp?0x4a:0x50) &&
  byte(b,call,0x20) && word(b,call+1u,jp?0xd69c:0xd6af) &&
  word(b,0x21f1,(uint16_t)(call+2u)) &&
  word(b,0x21f3,jp?0x4577:0x457d) &&
  word(b,0x21f5,jp?0xcc94:0xcca7) &&
  word(b,0x21f7,jp?0x4577:0x457d) &&
  word(b,0x21f9,jp?0x4621:0x4627) && byte(b,0x21fb,0x69) &&
  word(b,0x21fc,jp?0x4204:0x4207) && word(b,0x21fe,0x403f);
}

#include "theron_v1_startup_reference_d663.h"

static void draw_adc(TheronV1ColdCpu *c,uint8_t v)
{
 uint8_t a=c->a; unsigned sum=(unsigned)a+v+(c->p&1u);
 c->a=(uint8_t)sum;
 c->p=(uint8_t)((c->p&~0x41u)|(sum>255u)|
    ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u)); nz(c,c->a);
}
static bool draw_tail(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    unsigned *cycles,bool jp)
{
 uint16_t base=jp?0xd69cu:0xd6afu;
 unsigned off=(uint16_t)(cpu->pc-base),len=0;
 static const uint8_t code[]={
  0x84,0xb8,0x85,0xb9,0xa5,0xb9,0xd0,0x17,0xa9,1,0xc5,0xbb,
  0xb0,1,0x60,0xad,0,0x2d,0xc5,0xb8,0xd0,1,0x60,0xa5,0xba,
  0x0a,0x18,0x65,0xbb,0x80,5,0xa5,0xbb,0x18,0x69,8,0x85,0xb7,
  0xa5,0xbb,0xc9,0x1e,0x90,0x13,0xa5,0xbb,0x38,0xe9,0x1e,
  0x0a,0xaa,0xbd,0,0x2e,0x85,0x36,0xbd,0,0x2e,0x85,0x37,
  0x80,0x11,0xa6,0xba,0xa5,0xbb,0x20,0,0x5b};
 unsigned k=off-24u;
 switch(off) {
 case 24: case 26: case 28: case 30: case 32: case 34: case 36:
 case 42: case 44: case 47: case 51: case 53: case 55: case 58:
 case 60: case 62: case 64: case 66: case 68: case 71: case 78:
 case 85: case 87: case 89: len=2; break;
 case 38: case 46: case 49: case 50: case 57: case 70: case 73: case 74: len=1; break;
 case 39: case 75: case 80: case 91: len=3; break;
 default: return false;
 }
 if(cpu->sp!=0xeeu || !word(b,0x21ef,jp?0x4577:0x457d)) return false;
 for(unsigned i=0;i<len;i++) {
  unsigned at=k+i; uint8_t v=code[at];
  if(at==16u) v=jp?0xf9:0xfa;
  if(at==52u) v=jp?0x0a:0x0b;
  if(at==57u) v=jp?0x0b:0x0c;
  if(at==68u) v=jp?0x8d:0x8f;
  if(!byte(b,(uint16_t)(cpu->pc+i),v)) return false;
 }
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 switch(off) {
 case 24: if(!wr(b,0x20b8,c.y)) return false; c.pc+=2; n=4; break;
 case 26: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 case 28: case 55: case 68: case 89:
  if(!rd(b,off==28?0x20b9:0x20bb,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 30: if(!(c.p&2u)) { c.pc+=0x19u; n=4; } else { c.pc+=2; n=2; } break;
 case 32: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
 case 34: if(!rd(b,0x20bb,&v)) return false; cmp(&c,v); c.pc+=2; n=4; break;
 case 36: if(c.p&1u) { c.pc+=3; n=4; } else { c.pc+=2; n=2; } break;
 case 38: case 46:
  if(!rd(b,0x21ef,&lo) || !rd(b,0x21f0,&hi)) return false;
  c.sp+=2; c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
 case 39: if(!rd(b,jp?0x2df9:0x2dfa,&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 42: if(!rd(b,0x20b8,&v)) return false; cmp(&c,v); c.pc+=2; n=4; break;
 case 44: if(!(c.p&2u)) { c.pc+=3; n=4; } else { c.pc+=2; n=2; } break;
 case 47: if(!rd(b,0x20ba,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 49: case 73: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  nz(&c,c.a); ++c.pc; n=2; break;
 case 50: case 57: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 51: if(!rd(b,0x20bb,&v)) return false; draw_adc(&c,v); c.pc+=2; n=4; break;
 case 53: c.pc+=7; n=4; break;
 case 58: case 71: draw_adc(&c,off==58?8u:(uint8_t)~0x1eu);
  c.pc+=2; n=2; break;
 case 60: if(!wr(b,0x20b7,c.a)) return false; c.pc+=2; n=4; break;
 case 62: if(!rd(b,0x20bb,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 64: cmp(&c,0x1e); c.pc+=2; n=2; break;
 case 66: if(!(c.p&1u)) { c.pc+=0x15u; n=4; } else { c.pc+=2; n=2; } break;
 case 70: c.p|=1u; ++c.pc; n=2; break;
 case 74: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
 case 75: case 80:
  if(!rd(b,(uint16_t)((jp?0x2e0a:0x2e0b)+(off==80)+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 78: case 83: if(!wr(b,off==78?0x2036:0x2037,c.a)) return false;
  c.pc+=2; n=4; break;
 case 85: c.pc+=0x13u; n=4; break;
 case 87: if(!rd(b,0x20ba,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
 case 91: {
  uint16_t raw=(uint16_t)(c.pc+2u);
  if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
  c.pc=jp?0x5b8d:0x5b8f; n=7; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_startup_scene_draw_owns(TheronV1SceneColdMappedBus *b,uint16_t pc,bool jp)
{
 if(!theron_v1_startup_scene_draw_frame(b,jp)) return false;
 uint16_t restore=jp?0x4578u:0x457eu;
 unsigned roff=(uint16_t)(pc-restore);
 switch(roff) {
 case 0: case 2: case 4: case 6: case 9: case 12: case 13: case 14:
 case 16: case 19: case 21: case 22: case 25: case 27: case 34: case 36: case 38:
  return true;
 default: break;
 }
 uint16_t base=jp?0xd69c:0xd6af;
 unsigned off=(uint16_t)(pc-base);
 switch(off) {
 case 0: case 4: case 6: case 8: case 10: case 12: case 15: case 18: case 20: case 21:
 case 24: case 26: case 28: case 30: case 32: case 34: case 36: case 38:
 case 39: case 42: case 44: case 46: case 47: case 49: case 50: case 51:
 case 53: case 55: case 57: case 58: case 60: case 62: case 64: case 66:
 case 68: case 70: case 71: case 73: case 74: case 75: case 78: case 80:
 case 83: case 85: case 87: case 89: case 91:
  return true;
 default:
  if(pc>=(jp?0x5b97u:0x5b99u) && pc<=(jp?0x5ba2u:0x5ba4u))
   return theron_v1_startup_reference_d663_pc(pc,jp);
  return theron_v1_native_game_command_helper_owns(b,pc,jp);
 }
}

bool theron_v1_startup_scene_draw_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_scene_draw_owns(b,cpu->pc,jp)) return false;
 uint16_t pred=jp?0x5b97u:0x5b99u;
 if(cpu->pc>=pred && cpu->pc<=pred+11u)
  return theron_v1_startup_reference_d663_step(b,cpu,cycles,jp);
 unsigned tail=(uint16_t)(cpu->pc-(jp?0xd69cu:0xd6afu));
 if(tail>=24u && tail<=91u) return draw_tail(b,cpu,cycles,jp);
 uint16_t restore=jp?0x4578u:0x457eu;
 if(cpu->pc>=restore && cpu->pc<=restore+38u)
  return theron_v1_native_game_command_reference_restore_step(b,cpu,jp,cycles);
 if(theron_v1_native_game_command_helper_owns(b,cpu->pc,jp))
  return theron_v1_native_game_command_helper_step(b,cpu,jp,cycles);
 uint16_t base=jp?0xd69c:0xd6af;
 unsigned off=(uint16_t)(cpu->pc-base);
 static const uint8_t code[]={0x20,0,0x45,0x07,0x85,0xbb,0x86,0xba,
  0xa9,0xff,0x85,0xb5,0xbd,0,0x29,0x1d,0,0x29,0xd0,0x01,0x60,0x20,0,0x5b};
 unsigned len=off==0||off==12||off==15||off==21?3u:
  off==20?1u:2u;
 /* Authenticate inline length as well as the instruction at gateway entry. */
 if(off==0) len=4;
 for(unsigned i=0;i<len;i++) {
  unsigned at=off+i; uint8_t v=code[at];
  if(at==1) v=jp?0x3a:0x40;
  if(at==13) v=jp?0x77:0x78;
  if(at==16) v=jp?0x7b:0x7c;
  if(at==22) v=jp?0x97:0x99;
  if(!byte(b,(uint16_t)(cpu->pc+i),v)) return false;
 }
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 if(off==0 ? c.sp!=0xf0u :
    (c.sp!=0xeeu || !word(b,0x21ef,jp?0x4577:0x457d))) return false;
 switch(off) {
 case 0: case 21: {
  uint16_t raw=(uint16_t)(c.pc+2u);
  if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
  c.pc=off==0?(jp?0x453a:0x4540):(jp?0x5b97:0x5b99); n=7; break;
 }
 case 4: if(!wr(b,0x20bb,c.a)) return false; c.pc+=2; n=4; break;
 case 6: if(!wr(b,0x20ba,c.x)) return false; c.pc+=2; n=4; break;
 case 8: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
 case 10: if(!wr(b,0x20b5,c.a)) return false; c.pc+=2; n=4; break;
 case 12: if(!rd(b,(uint16_t)((jp?0x2977:0x2978)+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 15: if(!rd(b,(uint16_t)((jp?0x297b:0x297c)+c.x),&v)) return false;
  c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
 case 18: if(!(c.p&2u)) { c.pc+=3; n=4; } else { c.pc+=2; n=2; } break;
 case 20: if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
