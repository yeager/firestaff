#include "theron_v1_startup_reference_dispatch.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static uint16_t stack(uint8_t sp,unsigned off)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+off)); }
static bool byte(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return rd(b,a,&x) && x==v; }
static bool word(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t v)
{ return byte(b,stack(sp,off),(uint8_t)v) && byte(b,stack(sp,off+1),(uint8_t)(v>>8)); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }

/* The source region comprises only the slot-selection instructions. The
 * instruction boundaries are shared by both editions. */
bool theron_v1_startup_reference_dispatch_pc(uint16_t pc,bool jp)
{
 uint16_t base=jp?0xccb7u:0xcccau;
 unsigned off=(uint16_t)(pc-base);
 switch(off) {
 case 0: case 2: case 4: case 5: case 6: case 8: case 11:
 case 13: case 15: case 18: case 20: case 22: case 24:
 case 26: case 28: case 30: case 32: case 34: case 37:
 case 39: case 41: case 43: case 46: case 48: case 50:
 case 53: case 55: case 58: case 61: case 63: case 65:
 case 67: case 70: case 72: case 75: case 77: case 79:
 case 81: case 84: case 86: case 88: case 90: case 92:
 case 95: case 97: case 100: case 102: case 104: case 106:
 case 109: case 111: case 113: case 115: case 118: case 120:
 case 122: case 125: case 127: case 129: case 131: case 133:
  return true;
 default: return false;
 }
}

/* Exact instruction bytes from the authenticated JP/US Track02 regions.
 * Check the instruction and all operands before each execution. The original
 * full-region FNV-1a receipts are 0a52f013 and 41ebafdb respectively. */
static const uint8_t reference_code[2][0x88]={
 {
  0xa9,0x02,0x85,0xb6,0x0a,0xa8,0xa5,0xb3,0x39,0x7a,0x77,0xd0,0x2d,0xa5,0xb4,0x39,
  0x7b,0x77,0xd0,0x26,0xe6,0xb6,0xa5,0xb6,0xc9,0x06,0x90,0xe8,0xa9,0x0a,0x85,0xb6,
  0xa6,0xba,0x20,0x8a,0xcb,0xd0,0x3d,0xa0,0x14,0xa5,0xb3,0x39,0x7a,0x77,0xd0,0x0a,
  0xa5,0xb4,0x39,0x7b,0x77,0xd0,0x03,0x4c,0x1b,0xcd,0x4c,0x82,0xcc,0xa9,0x01,0x85,
  0xb6,0xa6,0xba,0x20,0x8a,0xcb,0xf0,0xf2,0x4c,0x1b,0xcd,0xa9,0x0b,0x85,0xb6,0xa6,
  0xba,0x20,0x8a,0xcb,0xf0,0xe4,0xa9,0x06,0x85,0xb6,0xa6,0xba,0x20,0x8a,0xcb,0xf0,
  0xd9,0x4c,0x1b,0xcd,0xa9,0x0a,0x85,0xb6,0xa6,0xba,0x20,0x8a,0xcb,0xd0,0x10,0xa0,
  0x14,0xa5,0xb3,0x39,0x7a,0x77,0xd0,0xc2,0xa5,0xb4,0x39,0x7b,0x77,0xd0,0xbb,0xa5,
  0xb9,0x85,0xb6,0xe6,0xb9,0x4c,0x82,0xcc,
 },
 {
  0xa9,0x02,0x85,0xb6,0x0a,0xa8,0xa5,0xb3,0x39,0x88,0x77,0xd0,0x2d,0xa5,0xb4,0x39,
  0x89,0x77,0xd0,0x26,0xe6,0xb6,0xa5,0xb6,0xc9,0x06,0x90,0xe8,0xa9,0x0a,0x85,0xb6,
  0xa6,0xba,0x20,0x9d,0xcb,0xd0,0x3d,0xa0,0x14,0xa5,0xb3,0x39,0x88,0x77,0xd0,0x0a,
  0xa5,0xb4,0x39,0x89,0x77,0xd0,0x03,0x4c,0x2e,0xcd,0x4c,0x95,0xcc,0xa9,0x01,0x85,
  0xb6,0xa6,0xba,0x20,0x9d,0xcb,0xf0,0xf2,0x4c,0x2e,0xcd,0xa9,0x0b,0x85,0xb6,0xa6,
  0xba,0x20,0x9d,0xcb,0xf0,0xe4,0xa9,0x06,0x85,0xb6,0xa6,0xba,0x20,0x9d,0xcb,0xf0,
  0xd9,0x4c,0x2e,0xcd,0xa9,0x0a,0x85,0xb6,0xa6,0xba,0x20,0x9d,0xcb,0xd0,0x10,0xa0,
  0x14,0xa5,0xb3,0x39,0x88,0x77,0xd0,0xc2,0xa5,0xb4,0x39,0x89,0x77,0xd0,0xbb,0xa5,
  0xb9,0x85,0xb6,0xe6,0xb9,0x4c,0x95,0xcc,
 },
};
static bool instruction_matches(TheronV1SceneColdMappedBus *b,bool jp,
    uint16_t pc,uint8_t *op,uint8_t *lo,uint8_t *hi)
{
 unsigned off=(uint16_t)(pc-(jp?0xccb7u:0xcccau));
 if(off>=0x88u) return false;
 const uint8_t *src=reference_code[jp?0:1]+off;
 unsigned len;
 switch(src[0]) {
 case 0x0a: case 0xa8: len=1; break;
 case 0x39: case 0x4c: case 0x20: len=3; break;
 case 0xa9: case 0xa0: case 0xa5: case 0xa6: case 0x85:
 case 0xe6: case 0xc9: case 0x90: case 0xd0: case 0xf0: len=2; break;
 default: return false;
 }
 if(off+len>0x88u) return false;
 for(unsigned i=0;i<len;i++)
  if(!byte(b,(uint16_t)(pc+i),src[i])) return false;
 *op=src[0]; *lo=len>1?src[1]:0; *hi=len>2?src[2]:0;
 return true;
}

bool theron_v1_startup_reference_dispatch_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_reference_dispatch_pc(cpu->pc,jp) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[6]!=0x6a ||
    b->mpr[7]!=0 || !byte(b,0x4036,jp?0x4a:0x50) ||
    cpu->sp!=0xf6 || !word(b,cpu->sp,1,jp?0x4577:0x457d) ||
    !word(b,cpu->sp,3,jp?0x4621:0x4627) ||
    !byte(b,stack(cpu->sp,5),0x69) ||
    !word(b,cpu->sp,6,jp?0x4204:0x4207) ||
    !word(b,cpu->sp,8,0x403f))
  return false;
 TheronV1ColdCpu c=*cpu;
 uint8_t op,lo,hi,v; unsigned n;
 if(!instruction_matches(b,jp,c.pc,&op,&lo,&hi)) return false;
 switch(op) {
 case 0xa9: c.a=lo; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa0: c.y=lo; nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xa5:
  if(!rd(b,(uint16_t)(0x2000u|lo),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa6:
  if(!rd(b,(uint16_t)(0x2000u|lo),&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 0x85:
  if(!wr(b,(uint16_t)(0x2000u|lo),c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xe6:
  if(!rd(b,(uint16_t)(0x2000u|lo),&v)) return false;
  ++v;
  if(!wr(b,(uint16_t)(0x2000u|lo),v)) return false;
  nz(&c,v); c.pc+=2; n=6; break;
 case 0x39:
  if(!rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&v)) return false;
  c.a&=v; nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x0a:
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  nz(&c,c.a); ++c.pc; n=2; break;
 case 0xa8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
 case 0xc9:
  c.p=(uint8_t)((c.p&~1u)|(c.a>=lo));
  nz(&c,(uint8_t)(c.a-lo)); c.pc+=2; n=2; break;
 case 0x90: case 0xd0: case 0xf0: {
  bool take=op==0x90 ? !(c.p&1u) :
            op==0xd0 ? !(c.p&2u) : !!(c.p&2u);
  c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)lo:0)); n=take?4:2;
  break;
 }
 case 0x4c: c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=4; break;
 case 0x20: {
  uint16_t target=(uint16_t)(lo|((uint16_t)hi<<8));
  if(target!=(jp?0xcb8au:0xcb9du)) return false;
  uint16_t raw=(uint16_t)(c.pc+2u);
  if(!wr(b,stack(c.sp,0),(uint8_t)(raw>>8)) ||
     !wr(b,stack((uint8_t)(c.sp-1u),0),(uint8_t)raw)) return false;
  c.sp-=2; c.pc=target; n=7; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The selected slot is checked once more before the object projection.
 * A busy slot branches back to the source retry loop. The far gateway
 * at $D7D7 is a distinct call, not the $6A-bank code at the same address. */
static bool selected_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned off,bool jp)
{
 return word(b,sp,off+1u,jp?0x4577:0x457d) &&
        word(b,sp,off+3u,jp?0x4621:0x4627) &&
        byte(b,stack(sp,off+5u),0x69) &&
        word(b,sp,off+6u,jp?0x4204:0x4207) &&
        word(b,sp,off+8u,0x403f);
}
static bool fingerprint(TheronV1SceneColdMappedBus *b,uint16_t at,
    unsigned len,uint32_t expected)
{
 uint32_t hash=UINT32_C(2166136261);
 for(unsigned i=0;i<len;i++) {
  uint8_t v;
  if(!rd(b,(uint16_t)(at+i),&v)) return false;
  hash=(hash^v)*UINT32_C(16777619);
 }
 return hash==expected;
}
/* Selected-reference instructions from authenticated Track02 bank $6A.
 * Check the current instruction and operands before execution. The far
 * gateway retains its separate six-byte fingerprint check. */
static bool selected_instruction(TheronV1SceneColdMappedBus *b,uint16_t pc,bool jp)
{
 static const uint8_t code[2][19]={
  {0xa5,0xb6,0xa6,0xba,0x20,0x8a,0xcb,0xf0,0x03,0x4c,0x1b,0xcd,0xa5,0xb6,0xa6,0xba,0x20,0xd7,0xd7},
  {0xa5,0xb6,0xa6,0xba,0x20,0x9d,0xcb,0xf0,0x03,0x4c,0x2e,0xcd,0xa5,0xb6,0xa6,0xba,0x20,0xea,0xd7}
 };
 uint16_t base=jp?0xcc82u:0xcc95u;
 unsigned off=(uint16_t)(pc-base),len;
 switch(off) {
 case 0: case 2: case 7: case 12: case 14: len=2; break;
 case 4: case 9: case 16: len=3; break;
 default: return false;
 }
 for(unsigned i=0;i<len;i++)
  if(!byte(b,(uint16_t)(pc+i),code[jp?0:1][off+i])) return false;
 return true;
}
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t target)
{
 uint16_t raw=(uint16_t)(c->pc+2u);
 if(!wr(b,stack(c->sp,0),(uint8_t)(raw>>8)) ||
    !wr(b,stack((uint8_t)(c->sp-1u),0),(uint8_t)raw)) return false;
 c->sp-=2; c->pc=target; return true;
}
bool theron_v1_startup_reference_selected_pc(uint16_t pc,bool jp)
{
 uint16_t tail=jp?0xcbcbu:0xcbdeu;
 switch((uint16_t)(pc-tail)) {
 case 0: case 2: case 4: case 6: case 8: case 10:
 case 12: case 15: case 17: case 19: case 22: case 24: case 25: return true;
 default: break;
 }
 uint16_t base=jp?0xcc82u:0xcc95u;
 switch((uint16_t)(pc-base)) {
 case 0: case 2: case 4: case 7: case 9:
 case 12: case 14: case 16: return true;
 default: return pc==(jp?0xd7d7u:0xd7eau);
 }
}
bool theron_v1_startup_reference_selected_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_reference_selected_pc(cpu->pc,jp) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[6]!=0x6a ||
    b->mpr[7]!=0 || !byte(b,0x4036,jp?0x4a:0x50)) return false;
 uint16_t base=jp?0xcc82u:0xcc95u, trampoline=jp?0xd7d7u:0xd7eau;
 TheronV1ColdCpu c=*cpu;
 unsigned n; uint8_t v;
 uint16_t tail=jp?0xcbcbu:0xcbdeu;
 unsigned off=(uint16_t)(c.pc-tail);
 if(off<=25u) {
  /* This bank-$6A tail follows the projected slot, with the selected
   * gateway frame still at the top of the stack. */
  static const uint8_t code[]={0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,
      0xc9,0xff,0xf0,0x0c,0x20,0,0x51,0xc9,0x02,0xf0,0x06,
      0x20,0,0x51,0x80,0xe8,0x60,0xa9,0x82};
  unsigned len=off==12u || off==19u?3u:off==24u?1u:2u;
  if(c.sp!=0xf6u || !selected_frame(b,c.sp,0,jp)) return false;
  for(unsigned i=0;i<len;i++) {
   uint8_t expected=code[off+i];
   if(off+i==13u) expected=jp?0x0c:0x11;
   if(off+i==20u) expected=jp?0x79:0x7e;
   if(!byte(b,(uint16_t)(c.pc+i),expected)) return false;
  }
  switch(off) {
  case 0: case 6:
   if(!rd(b,off==0u?0x2036u:0x2037u,&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=4; break;
  case 2: case 8: case 15:
   { uint8_t rhs=off==2u?0xfeu:off==8u?0xffu:2u;
   c.p=(uint8_t)((c.p&~1u)|(c.a>=rhs)); nz(&c,(uint8_t)(c.a-rhs));
   c.pc+=2; n=2; break; }
  case 4: case 10: case 17: {
   bool take=off==4u?!(c.p&2u):!!(c.p&2u);
   c.pc=take?(uint16_t)(tail+(off==4u?10u:off==10u?24u:25u)):
       (uint16_t)(c.pc+2u); n=take?4:2; break;
  }
  case 12: case 19:
   if(!call(b,&c,off==12u?(jp?0x510cu:0x5111u):(jp?0x5179u:0x517eu)))
    return false;
   n=7; break;
  case 22: c.pc=tail; n=4; break;
  case 24:
   c.sp+=2; c.pc=jp?0x4578u:0x457eu; n=7; break;
  case 25: c.a=0x82; nz(&c,c.a); c.pc+=2; n=2; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 if(c.pc==trampoline) {
  /* Verify the caller and gateway entry before pushing the JSR frame.
   * The gateway consumes its inline bank byte in a separate owner. */
  if(c.sp!=0xf4u || !word(b,c.sp,1,(uint16_t)(base+18u)) ||
     !selected_frame(b,c.sp,2,jp) ||
     !fingerprint(b,trampoline,6,jp?UINT32_C(0x5fcc8ea3):UINT32_C(0x1e9b5079)) ||
     !selected_instruction(b,(uint16_t)(base+16u),jp) ||
     !call(b,&c,jp?0x453au:0x4540u)) return false;
  n=7;
 } else {
  if(c.sp!=0xf6u || !selected_frame(b,c.sp,0,jp) ||
     !selected_instruction(b,c.pc,jp))
   return false;
  switch((uint16_t)(c.pc-base)) {
  case 0: case 12:
   if(!rd(b,0x20b6u,&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=4; break;
  case 2: case 14:
   if(!rd(b,0x20bau,&c.x)) return false;
   nz(&c,c.x); c.pc+=2; n=4; break;
  case 4:
   if(!call(b,&c,jp?0xcb8au:0xcb9du)) return false;
   n=7; break;
  case 7:
   if(c.p&2u) { c.pc+=5; n=4; }
   else { c.pc+=2; n=2; }
   break;
  case 9: c.pc=jp?0xcd1bu:0xcd2eu; n=4; break;
  case 16:
   if(!call(b,&c,trampoline)) return false;
   n=7; break;
  default: return false;
  }
 }
 (void)v;
 *cpu=c; *cycles=n; return true;
}
