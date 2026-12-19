#include "theron_v1_startup_49b4.h"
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
static bool parent(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,bool jp)
{
 return sw(b,sp,off,jp?0xccd6:0xcce4) && sw(b,sp,off+2,jp?0x4577:0x457d) &&
  sw(b,sp,off+4,jp?0x4621:0x4627) && eq(b,st(sp,off+6),0x6a) &&
  sw(b,sp,off+7,jp?0xcc1c:0xcc2f) && sw(b,sp,off+9,jp?0x4577:0x457d) &&
  sw(b,sp,off+11,jp?0x4621:0x4627) && eq(b,st(sp,off+13),0x69) &&
  sw(b,sp,off+14,jp?0x4204:0x4207) && sw(b,sp,off+16,0x403f);
}
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned d,bool jp)
{
 return sw(b,sp,d+1,jp?0x4621:0x4627) && eq(b,st(sp,d+3),0x6b) &&
  sw(b,sp,d+4,jp?0x5dd7:0x5dd9) && parent(b,sp,d+6,jp);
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
bool theron_v1_startup_49b4_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
  b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
  b->mpr[6]!=(cpu->pc==(jp?0x49e1:0x49e7)?0x69:0x6b) || b->mpr[7]!=0) return false;
 uint16_t base=jp?0x49b4:0x49ba, mapper=jp?0x44e7:0x44ed;
 static const uint8_t code_jp[]={
  0xc9,0x5c,0xf0,0x51,0xc9,0xff,0xf0,0x4d,0xa8,0x43,0x08,0x48,
  0xda,0xa9,0x0d,0x20,0xe7,0x44,0xb9,0x0f,0x77,0x8d,0xe4,0x49,
  0xb9,0x7f,0x77,0x8d,0xe5,0x49,0xb9,0xef,0x77,0x8d,0xe6,0x49,
  0xa9,0x01,0x85,0x07,0xa9,0x01,0x20,0x05,0x45,0x20,0xdf,0xc1
 };
 static const uint8_t code_us[]={
  0xc9,0x5c,0xf0,0x51,0xc9,0xff,0xf0,0x4d,0xa8,0x43,0x08,0x48,
  0xda,0xa9,0x0d,0x20,0xed,0x44,0xb9,0x66,0x76,0x8d,0xea,0x49,
  0xb9,0xd6,0x76,0x8d,0xeb,0x49,0xb9,0x46,0x77,0x8d,0xec,0x49,
  0xa9,0x01,0x85,0x07,0xa9,0x01,0x20,0x0b,0x45,0x20,0xdf,0xc1
 };
 static const uint8_t mapcode[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
 const uint8_t *code=jp?code_jp:code_us;
 uint16_t wrap=jp?0x45dd:0x45e3, caller=jp?0x5dd3:0x5dd5;
 /* The trampoline has patched its JSR operand to the low-window address. */
 if(!eq(b,(uint16_t)(wrap+0x42),0x20) ||
  !eq(b,(uint16_t)(wrap+0x43),(uint8_t)base) ||
  !eq(b,(uint16_t)(wrap+0x44),(uint8_t)(base>>8)) ||
  !eq(b,caller,0x20) || !eq(b,(uint16_t)(caller+1),(uint8_t)wrap) ||
  !eq(b,(uint16_t)(caller+2),0x45) || !eq(b,(uint16_t)(caller+3),(uint8_t)base) ||
  !eq(b,(uint16_t)(caller+4),0x09)) return false;
 for(unsigned i=0;i<sizeof code_jp;i++) if(!eq(b,(uint16_t)(base+i),code[i])) return false;
 for(unsigned i=0;i<sizeof mapcode;i++) if(!eq(b,(uint16_t)(mapper+i),mapcode[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n,d; uint8_t v; uint16_t a;
 if(c.pc>=mapper && c.pc<=mapper+9u) {
  unsigned off=(unsigned)(c.pc-mapper);
  if(off==4 || off==6) return false;
  unsigned extra=off==0?0u:off==1?1u:off==8?1u:off==9?0u:2u;
  d=4u+extra;
  if(c.sp!=(uint8_t)(0xe8u-d) || !frame(b,c.sp,d,jp) ||
   !sw(b,c.sp,extra+1u,(uint16_t)(base+0x11u)) ||
   !eq(b,st(c.sp,d),0x6b) ||
   b->mpr[3]!=(off>=7u?0x75:0x6b)) return false;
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
  case 5: if(c.a!=0x75 || !theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9: if(!ret(b,&c)) return false;
   n=7; break;
  default: return false;
  }
 } else {
  unsigned off=(uint16_t)(c.pc-base);
  if(off==0x55u) {
   if(c.sp!=0xe8 || b->mpr[3]!=0x6b || !frame(b,c.sp,0,jp) || !eq(b,c.pc,0x60)) return false;
   if(!ret(b,&c)) return false;
   n=7;
  } else {
   d=off<=0x0bu?0u:off==0x0cu?1u:2u;
   if(off>0x2du || c.sp!=(uint8_t)(0xe8u-d) || !frame(b,c.sp,d,jp) ||
    b->mpr[3]!=(off>=0x12u?0x75:0x6b) ||
    (d && !eq(b,st(c.sp,d),0x6b))) return false;
   switch(off) {
   case 0: cmp(&c,0x5c); c.pc+=2; n=2; break;
   case 2: case 6:
    if(c.p&2u) { c.pc=base+0x55u; n=4; } else { c.pc+=2; n=2; } break;
   case 4: cmp(&c,0xff); c.pc+=2; n=2; break;
   case 8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
   case 9: c.a=b->mpr[3]; c.pc+=2; n=4; break;
   case 11: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
   case 12: if(!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
   case 13: c.a=0x0d; nz(&c,c.a); c.pc+=2; n=2; break;
   case 15: if(!call(b,&c,mapper)) return false; n=7; break;
   case 18: case 24: case 30: {
    uint16_t table=(uint16_t)(code[off+1u]|((uint16_t)code[off+2u]<<8));
    a=(uint16_t)(table+c.y); if(!rd(b,a,&c.a)) return false;
    nz(&c,c.a); c.pc+=3; n=5; break;
   }
   case 21: case 27: case 33: {
    uint16_t dest=(uint16_t)(code[off+1u]|((uint16_t)code[off+2u]<<8));
    if(!wr(b,dest,c.a)) return false;
    c.pc+=3; n=5; break;
   }
   case 36: case 40: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
   case 38: if(!wr(b,0x2007,c.a)) return false; c.pc+=2; n=4; break;
   case 42: if(!call(b,&c,jp?0x4505:0x450b)) return false; n=7; break;
   case 45: if(!call(b,&c,0xc1df)) return false; n=7; break;
   default: return false;
   }
  }
 }
 *cpu=c; *cycles=n; return true;
}

/* $6D:D909/$D944 copies one column of the live sprite workspace.
 * The far trampoline retains its saved MPR6 and adjusted caller return
 * above the two saved bytes from $49B4. Each returned step is one CPU
 * instruction, including the loop branch and final RTS. */
bool theron_v1_startup_sprite_child_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 static const uint16_t src_jp[]={0x2efc,0x2efd,0x2f0c,0x2f0d,0x2f1c,0x2f1d,0x2f2c,0x2f2d,0x2f3c,0x2f3d,0x2f4c,0x2f4d,0x2f5c,0x2f5d,0x2f6c,0x2f6d},src_us[]={0x2efd,0x2efe,0x2f0d,0x2f0e,0x2f1d,0x2f1e,0x2f2d,0x2f2e,0x2f3d,0x2f3e,0x2f4d,0x2f4e,0x2f5d,0x2f5e,0x2f6d,0x2f6e};
 static const uint16_t dst_jp[]={0x2f7d,0x2f9d,0x2fbd,0x2fdd,0x2f7c,0x2f9c,0x2fbc,0x2fdc,0x2f8d,0x2fad,0x2fcd,0x2fed,0x2f8c,0x2fac,0x2fcc,0x2fec},dst_us[]={0x2f7e,0x2f9e,0x2fbe,0x2fde,0x2f7d,0x2f9d,0x2fbd,0x2fdd,0x2f8e,0x2fae,0x2fce,0x2fee,0x2f8d,0x2fad,0x2fcd,0x2fed};
 uint16_t base=jp?0xd909u:0xd944u, caller=jp?0x49fbu:0x4a01u;
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
  b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
  b->mpr[6]!=0x6d || b->mpr[7]!=0 ||
  cpu->sp!=0xe1 || !frame(b,0xe8,0,jp) ||
  !eq(b,0x21e2,jp?0x21:0x27) || !eq(b,0x21e3,0x46) ||
  !eq(b,0x21e4,0x69) || !eq(b,0x21e5,(uint8_t)(caller+4u)) ||
  !eq(b,0x21e6,(uint8_t)((caller+4u)>>8))) return false;
 uint32_t hash=UINT32_C(2166136261);
 for(unsigned i=0;i<113u;i++) {
  uint8_t v;
  if(!rd(b,(uint16_t)(base+i),&v)) return false;
  hash=(hash^v)*UINT32_C(16777619);
 }
 if(hash!=(jp?UINT32_C(0x66ab7682):UINT32_C(0x24652f4f))) return false;
 TheronV1ColdCpu c=*cpu; unsigned off=(uint16_t)(c.pc-base),n=0;
 uint8_t lo,hi;
 if(off==0) { c.x=7; nz(&c,c.x); c.pc+=2; n=2; }
 else if(off==2) { c.y=14; nz(&c,c.y); c.pc+=2; n=2; }
 else if(off>=4 && off<100 && (off-4u)%6u==0u) {
  unsigned i=(off-4u)/6u;
  if(!rd(b,(uint16_t)((jp?src_jp[i]:src_us[i])+c.y),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5;
 } else if(off>=7 && off<100 && (off-7u)%6u==0u) {
  unsigned i=(off-7u)/6u;
  if(!wr(b,(uint16_t)((jp?dst_jp[i]:dst_us[i])+c.y),c.a)) return false;
  c.pc+=3; n=5;
 } else switch(off) {
 case 100: case 101: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
 case 102: if(!(c.p&0x80u)) { c.pc=(uint16_t)(base+4u); n=4; }
           else { c.pc+=2; n=2; } break;
 case 104: c.a=0x2f; nz(&c,c.a); c.pc+=2; n=2; break;
 case 106: if(!wr(b,0x208b,c.a)) return false; c.pc+=2; n=4; break;
 case 108: c.a=jp?0x7c:0x7d; nz(&c,c.a); c.pc+=2; n=2; break;
 case 110: if(!wr(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
 case 112:
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The second sprite far call patches the source operand of its own TIA
 * from $208A/$208B, then writes a 128-byte VDC column. The operand is
 * mutable CD RAM; all other instruction bytes remain source-qualified. */
bool theron_v1_startup_sprite_vdc_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 static const uint8_t code[]={
  0x73,0x8a,0x20,0x2f,0xd7,0x02,0x00,0x86,0x8c,0x62,0x46,0x8c,
  0x6a,0x46,0x8c,0x6a,0x18,0x69,0x00,0x78,0x03,0x00,0x8d,0x02,
  0x00,0xa5,0x8c,0x69,0x6f,0x8d,0x03,0x00,0x03,0x02,0xe3,0x8a,
  0x20,0x02,0x00,0x80,0x00,0x58,0x60};
 uint16_t caller=jp?0x4a01u:0x4a07u;
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
  b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
  b->mpr[6]!=0x6d || b->mpr[7]!=0 || cpu->sp!=0xe2 ||
  !sw(b,0xe2,1,jp?0x4621:0x4627) || !eq(b,0x21e5,0x69) ||
  !sw(b,0xe2,4,(uint16_t)(caller+4u)) || !frame(b,0xe8,0,jp))
  return false;
 unsigned off=(uint16_t)(cpu->pc-0xd70cu),n=0;
 uint8_t lo,hi,v,carry;
 for(unsigned i=0;i<sizeof code;i++) {
  if(i==35u || i==36u) continue;
  if(!eq(b,(uint16_t)(0xd70cu+i),code[i])) return false;
 }
 if(off!=0) {
  if(!rd(b,0x208a,&lo) || !rd(b,0x208b,&hi) ||
   !eq(b,0xd72f,lo) || !eq(b,0xd730,hi)) return false;
 }
 TheronV1ColdCpu c=*cpu;
 switch(off) {
 case 0:
  /* TII $208A,$D72F,$0002 includes the CPU's temporary register saves. */
  if(!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
  for(unsigned i=0;i<2;i++)
   if(!rd(b,(uint16_t)(0x208au+i),&v) ||
      !wr(b,(uint16_t)(0xd72fu+i),v)) return false;
  if(!pop(b,&c,&c.x) || !pop(b,&c,&c.a) || !pop(b,&c,&c.y)) return false;
  c.pc+=7; n=29; break;
 case 7: if(!wr(b,0x208c,c.x)) return false; c.pc+=2; n=4; break;
 case 9: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags */
 case 10: case 13:
  if(!rd(b,0x208c,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(v&1u)); v>>=1; nz(&c,v);
  if(!wr(b,0x208c,v)) return false;
  c.pc+=2; n=6; break;
 case 12: case 15:
  carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a&1u));
  c.a=(uint8_t)((c.a>>1)|(carry<<7)); nz(&c,c.a); ++c.pc; n=2; break;
 case 16: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 17: case 27: {
  uint8_t imm=code[off+1u],a=c.a;
  unsigned sum=(unsigned)a+imm+(c.p&1u);
  c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>>8)|
    ((~(a^imm)&(a^c.a)&0x80u)?0x40u:0u));
  nz(&c,c.a); c.pc+=2; n=2; break;
 }
 case 19: c.p|=4u; ++c.pc; n=2; break;
 case 20: case 32:
  if(!wr(b,0,code[off+1u])) return false;
  c.pc+=2; n=4; break;
 case 22: case 29:
  if(!wr(b,off==22?2:3,c.a)) return false;
  c.pc+=3; n=5; break;
 case 25:
  if(!rd(b,0x208c,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 34: {
  uint8_t src_lo,src_hi;
  if(!rd(b,0xd72f,&src_lo) || !rd(b,0xd730,&src_hi)) return false;
  uint16_t src=(uint16_t)(src_lo|((uint16_t)src_hi<<8));
  if(!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
  for(unsigned i=0;i<128;i++)
   if(!rd(b,(uint16_t)(src+i),&v) || !wr(b,(uint16_t)(2u+(i&1u)),v))
    return false;
  if(!pop(b,&c,&c.x) || !pop(b,&c,&c.a) || !pop(b,&c,&c.y)) return false;
  c.pc+=7; n=17+6*128; break;
 }
 case 41: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
 case 42:
  if(!ret(b,&c)) return false;
   n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The first PLX restores the column index. After the second far call,
 * PLA/TAM restores the caller's saved MPR3 before the outer RTS. */
bool theron_v1_startup_sprite_tail_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 static const uint8_t jp_code[]={0xfa,0x20,0xdd,0x45,0x0c,0xb7,0x68,0x53,0x08,0x60};
 static const uint8_t us_code[]={0xfa,0x20,0xe3,0x45,0x0c,0xb7,0x68,0x53,0x08,0x60};
 const uint8_t *code=jp?jp_code:us_code;
 uint16_t base=jp?0x4a00u:0x4a06u;
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
  b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
  b->mpr[6]!=0x69 || b->mpr[7]!=0 || !frame(b,0xe8,0,jp)) return false;
 for(unsigned i=0;i<sizeof jp_code;i++)
  if(!eq(b,(uint16_t)(base+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned off=(uint16_t)(c.pc-base),n=0;
 uint8_t v;
 switch(off) {
 case 0:
  if(c.sp!=0xe6 || !pop(b,&c,&c.x)) return false;
  nz(&c,c.x); ++c.pc; n=4; break;
 case 6:
  if(c.sp!=0xe7 || !pop(b,&c,&c.a)) return false;
  nz(&c,c.a); ++c.pc; n=4; break;
 case 7:
  if(c.sp!=0xe8 || !rd(b,0x21e8,&v) || c.a!=v) return false;
  b->mpr[3]=c.a; c.pc+=2; n=5; break;
 case 9:
  if(c.sp!=0xe8 || !rd(b,0x21e8,&v) || b->mpr[3]!=v || !ret(b,&c))
   return false;
  n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
