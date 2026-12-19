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
 case 111: case 113: case 115:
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
    0xd0,0x23,0xa6,0xba,0xa9,0x80,0x20,jp?0xa3:0xa5,0x5b};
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
 case 0x9d: case 0x99: case 0x20: len=3; break;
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
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
