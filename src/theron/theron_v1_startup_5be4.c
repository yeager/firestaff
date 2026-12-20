#include "theron_v1_startup_5be4.h"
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
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned d,bool jp)
{
 if(b->mpr[6]==0x6a) {
  /* $D81E/$D831 in the selected scene calls this lookup directly.
   * The gateway's seven saved bytes remain below the scene return. */
  return sw(b,sp,d+1,jp?0x4577:0x457d) &&
   sw(b,sp,d+3,jp?0xcc94:0xcca7) && sw(b,sp,d+5,jp?0x4577:0x457d) &&
   sw(b,sp,d+7,jp?0x4621:0x4627) && eq(b,st(sp,d+9),0x69) &&
   sw(b,sp,d+10,jp?0x4204:0x4207) && sw(b,sp,d+12,0x403f) &&
   eq(b,0x4036,jp?0x4a:0x50);
 }
 return sw(b,sp,d+1,jp?0xccb5:0xccc3) &&
  sw(b,sp,d+3,jp?0x4577:0x457d) && sw(b,sp,d+5,jp?0x4621:0x4627) &&
  eq(b,st(sp,d+7),0x6a) && sw(b,sp,d+8,jp?0xcc1c:0xcc2f) &&
  sw(b,sp,d+10,jp?0x4577:0x457d) && sw(b,sp,d+12,jp?0x4621:0x4627) &&
  eq(b,st(sp,d+14),0x69) && sw(b,sp,d+15,jp?0x4204:0x4207) &&
  sw(b,sp,d+17,0x403f);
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

/* The selected scene's type lookup continues through the comparisons after
 * $5C1F/$5C21. Its original JSR frame and gateway stay live until the
 * $5C70/$5C72 tail returns. Nested calls are handed to their own owners. */
static bool selected_type_tail(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 static const uint8_t jp_code[]={
  0xc9,0x0e,0xd0,0x0a,0x20,0x87,0x52,0xf0,0x02,0xe6,0x8a,0x4c,0x70,0x5c,
  0xc9,0x08,0xd0,0x02,0x80,0x04,0xc9,0x0a,0xd0,0x02,0x80,0x04,
  0xc9,0xfa,0xd0,0x0a,0x20,0xfc,0x52,0xf0,0x02,0xe6,0x8a,0x4c,0x70,0x5c,
  0xc9,0xfa,0xd0,0x02,0x80,0x04,0xc9,0x0c,0xd0,0x02,0x80,0x04,
  0xc9,0xfa,0xd0,0x02,0x80,0x04,0xc9,0xfa,0xd0,0x02,0x80,0x04,
  0xc9,0xfa,0xd0,0x02,0x80,0x04,0xc9,0xfa,0xd0,0x07,0x20,0xa1,0x52,
  0xf0,0x02,0xe6,0x8a,0xa5,0x8a,0x60
 };
 static const uint8_t us_code[]={
  0xc9,0x0e,0xd0,0x0a,0x20,0x8c,0x52,0xf0,0x02,0xe6,0x8a,0x4c,0x72,0x5c,
  0xc9,0x08,0xd0,0x02,0x80,0x04,0xc9,0x0a,0xd0,0x02,0x80,0x04,
  0xc9,0xfa,0xd0,0x0a,0x20,0x01,0x53,0xf0,0x02,0xe6,0x8a,0x4c,0x72,0x5c,
  0xc9,0xfa,0xd0,0x02,0x80,0x04,0xc9,0x0c,0xd0,0x02,0x80,0x04,
  0xc9,0xfa,0xd0,0x02,0x80,0x04,0xc9,0xfa,0xd0,0x02,0x80,0x04,
  0xc9,0xfa,0xd0,0x02,0x80,0x04,0xc9,0xfa,0xd0,0x07,0x20,0xa6,0x52,
  0xf0,0x02,0xe6,0x8a,0xa5,0x8a,0x60
 };
 uint16_t base=jp?0x5c1f:0x5c21, callsite=jp?0xd81e:0xd831;
 unsigned off=(uint16_t)(cpu->pc-base),len=0;
 switch(off) {
 case 0: case 2: case 7: case 9: case 14: case 16: case 18:
 case 20: case 22: case 24: case 26: case 28: case 33: case 35:
 case 40: case 42: case 44: case 46: case 48: case 50:
 case 52: case 54: case 56: case 58: case 60: case 62:
 case 64: case 66: case 68: case 70: case 72: case 77: case 79:
 case 81: len=2; break;
 case 4: case 11: case 30: case 37: case 74: len=3; break;
 case 83: len=1; break;
 default: return false;
 }
 if(cpu->sp!=0xf0 || !sw(b,cpu->sp,1,(uint16_t)(callsite+2u)) ||
    !frame(b,cpu->sp,2,jp) || !eq(b,callsite,0x20) ||
    !eq(b,callsite+1,0xe4u+(jp?0u:2u)) || !eq(b,callsite+2,0x5b))
  return false;
 const uint8_t *code=jp?jp_code:us_code;
 for(unsigned i=0;i<len;i++)
  if(!eq(b,(uint16_t)(cpu->pc+i),code[off+i])) return false;
 TheronV1ColdCpu c=*cpu;
 unsigned n=0;
 uint8_t v;
 switch(off) {
 case 0: case 14: case 20: case 26: case 40: case 46:
 case 52: case 58: case 64: case 70:
  cmp(&c,code[off+1]); c.pc+=2; n=2; break;
 case 2: case 16: case 22: case 28: case 42: case 48:
 case 54: case 60: case 66: case 72:
  if(!(c.p&2u)) { c.pc=(uint16_t)(c.pc+2+(int8_t)code[off+1]); n=4; }
  else { c.pc+=2; n=2; } break;
 case 7: case 33: case 77:
  if(c.p&2u) { c.pc=(uint16_t)(c.pc+2+(int8_t)code[off+1]); n=4; }
  else { c.pc+=2; n=2; } break;
 case 18: case 24: case 44: case 50: case 56: case 62: case 68:
  c.pc=(uint16_t)(c.pc+2+(int8_t)code[off+1]); n=4; break;
 case 4: case 30: case 74:
  if(!call(b,&c,(uint16_t)(code[off+1]|((uint16_t)code[off+2]<<8)))) return false;
  n=7; break;
 case 11: case 37:
  c.pc=(uint16_t)(code[off+1]|((uint16_t)code[off+2]<<8)); n=4; break;
 case 9: case 35: case 79:
  if(!rd(b,0x208a,&v)) return false;
  ++v; if(!wr(b,0x208a,v)) return false;
  nz(&c,v); c.pc+=2; n=6; break;
 case 81: if(!rd(b,0x208a,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 83: if(!ret(b,&c)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The pose draw calls the same lookup with a different outer frame.
 * Its inline trampoline and far gateway remain below the wrapper. */
static bool pose_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned d,bool jp)
{
 uint16_t draw=jp?0xdbfa:0xdc0d, target=jp?0xd8ec:0xd8ff;
 return eq(b,draw+33u,0x20) && eq(b,draw+34u,jp?0xe4:0xe6) &&
  eq(b,draw+35u,0x5b) && sw(b,sp,d+1,draw+35u) &&
  sw(b,sp,d+3,jp?0x4577:0x457d) && sw(b,sp,d+5,target+49u) &&
  sw(b,sp,d+7,jp?0x4621:0x4627) && eq(b,st(sp,d+9),0x6e) &&
  sw(b,sp,d+10,0xc2d9);
}
bool theron_v1_startup_5be4_pose_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp)
{
 if (!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
  b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[6]!=0x6a || b->mpr[7]!=0) return false;
 uint16_t base=jp?0x5bc6:0x5bc8;
 unsigned off=(uint16_t)(c->pc-base);
 if (off>0x3cu) return false;
 if (off<30u)
  return sw(b,c->sp,1,jp?0x5be6:0x5be8) && pose_frame(b,c->sp,2,jp);
 return pose_frame(b,c->sp,0,jp);
}
bool theron_v1_startup_5be4_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
  b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
  b->mpr[7]!=0) return false;
 bool pose=theron_v1_startup_5be4_pose_owns(b,cpu,jp);
 bool selected=b->mpr[6]==0x6a && b->mpr[3]>=0x68 && b->mpr[3]<=0x87;
 if(!selected && (b->mpr[3]!=0x6b || b->mpr[6]!=0x6b)) return false;
 if(!pose && selected && cpu->pc>=(jp?0x5c1fu:0x5c21u) &&
    cpu->pc<=(jp?0x5c6fu:0x5c71u))
  return selected_type_tail(b,cpu,cycles,jp);
 uint16_t base=jp?0x5bc6:0x5bc8,
  callsite=pose?(jp?0xdc1b:0xdc2e):selected?(jp?0xd81e:0xd831):(jp?0x5b7c:0x5b7e);
 /* The selected wrapper jumps to the shared slot return, retaining
  * the scene's JSR frame. Do not admit the unrelated slot callers. */
 uint16_t tail=jp?0x5c70:0x5c72;
 if(selected && (cpu->pc==tail || cpu->pc==tail+2u)) {
  if(cpu->sp!=0xf0u || !sw(b,cpu->sp,1,(uint16_t)(callsite+2u)) ||
   !frame(b,cpu->sp,2,jp) ||
   !eq(b,callsite,0x20) || !eq(b,callsite+1,jp?0xe4:0xe6) || !eq(b,callsite+2,0x5b) ||
   !eq(b,tail,0xa5) || !eq(b,tail+1,0x8a) || !eq(b,tail+2,0x60)) return false;
  TheronV1ColdCpu c=*cpu;
  if(c.pc==tail) {
   if(!rd(b,0x208a,&c.a)) return false;
   nz(&c,c.a); c.pc+=2; *cycles=4;
  } else {
   if(!ret(b,&c)) return false;
   *cycles=7;
  }
  *cpu=c; return true;
 }
 static const uint8_t code_jp[]={
  0xa5,0x36,0xc9,0xff,0xd0,0x04,0xa5,0x37,0xc9,0xff,0xf0,0x0f,
  0x20,0xef,0x53,0xc9,0xff,0xf0,0x08,0x20,0x34,0x54,0xa0,0x00,
  0xb1,0x14,0x60,0xa9,0xff,0x60,0x20,0xc6,0x5b,0xc9,0xff,0xd0,
  0x01,0x60,0x85,0x8a,0xa5,0x8a,0xc9,0x00,0xd0,0x08,0x18,0x65,
  0x3f,0x85,0x8a,0x4c,0x70,0x5c,0xc9,0x04,0xd0,0x1f,0x20,0xbb,
  0x52
 };
 static const uint8_t code_us[]={
  0xa5,0x36,0xc9,0xff,0xd0,0x04,0xa5,0x37,0xc9,0xff,0xf0,0x0f,
  0x20,0xf1,0x53,0xc9,0xff,0xf0,0x08,0x20,0x36,0x54,0xa0,0x00,
  0xb1,0x14,0x60,0xa9,0xff,0x60,0x20,0xc8,0x5b,0xc9,0xff,0xd0,
  0x01,0x60,0x85,0x8a,0xa5,0x8a,0xc9,0x00,0xd0,0x08,0x18,0x65,
  0x3f,0x85,0x8a,0x4c,0x72,0x5c,0xc9,0x04,0xd0,0x1f,0x20,0xc0,
  0x52
 };
 const uint8_t *code=jp?code_jp:code_us;
 if(!eq(b,callsite,0x20) || !eq(b,(uint16_t)(callsite+1),jp?0xe4:0xe6) ||
    !eq(b,(uint16_t)(callsite+2),0x5b)) return false;
 for(unsigned i=0;i<sizeof code_jp;i++) if(!eq(b,(uint16_t)(base+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned off=(uint16_t)(c.pc-base),n=0;
 uint8_t lo,hi,v;
 if(off>0x3cu) return false;
 uint8_t nested_sp=selected?0xee:0xe8, wrapper_sp=selected?0xf0:0xea;
 if(off<0x1eu) {
  /* $5BC6/$5BC8 is called by $5BE4/$5BE6. */
  if((!pose && c.sp!=nested_sp) || !sw(b,c.sp,1,jp?0x5be6:0x5be8) ||
   !sw(b,c.sp,3,(uint16_t)(callsite+2u)) ||
   (!pose && !frame(b,c.sp,selected?4u:5u,jp))) return false;
  switch(off) {
  case 0: case 6:
   if(!rd(b,off==0?0x2036:0x2037,&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=4; break;
  case 2: case 8: cmp(&c,0xff); c.pc+=2; n=2; break;
  case 4: if(!(c.p&2u)) { c.pc=base+10; n=4; } else { c.pc+=2; n=2; } break;
  case 10: case 17:
   if(c.p&2u) { c.pc=base+27; n=4; } else { c.pc+=2; n=2; } break;
  case 12: if(!call(b,&c,jp?0x53ef:0x53f1)) return false; n=7; break;
  case 15: cmp(&c,0xff); c.pc+=2; n=2; break;
  case 19: if(!call(b,&c,jp?0x5434:0x5436)) return false; n=7; break;
  case 22: c.y=0; nz(&c,c.y); c.pc+=2; n=2; break;
  case 24:
   if(!rd(b,0x2014,&lo) || !rd(b,0x2015,&hi) ||
    !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=7; break;
  case 26: case 29: if(!ret(b,&c)) return false; n=7; break;
  case 27: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
  default: return false;
  }
 } else {
  /* $5BE4 wrapper after its nested lookup has returned. */
  if((!pose && c.sp!=wrapper_sp) || !sw(b,c.sp,1,(uint16_t)(callsite+2u)) ||
   (!pose && !frame(b,c.sp,selected?2u:3u,jp))) return false;
  switch(off) {
  case 30: if(!call(b,&c,base)) return false; n=7; break;
  case 33: case 42: cmp(&c,off==33?0xff:0); c.pc+=2; n=2; break;
  case 35: if(!(c.p&2u)) { c.pc=base+38; n=4; } else { c.pc+=2; n=2; } break;
  case 37: if(!ret(b,&c)) return false; n=7; break;
  case 38: if(!wr(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
  case 40: if(!rd(b,0x208a,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
  case 44: if(!(c.p&2u)) { c.pc=base+54; n=4; } else { c.pc+=2; n=2; } break;
  case 46: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 47: {
   if(!rd(b,0x203f,&v)) return false;
   unsigned sum=c.a+v+(c.p&1u); uint8_t old=c.a; c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u)); nz(&c,c.a);
   c.pc+=2; n=4; break;
  }
  case 49: if(!wr(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
  case 51: c.pc=jp?0x5c70:0x5c72; n=4; break;
  case 54: cmp(&c,4); c.pc+=2; n=2; break;
  case 56: if(!(c.p&2u)) { c.pc=jp?0x5c1f:0x5c21; n=4; } else { c.pc+=2; n=2; } break;
  case 58: if(!call(b,&c,jp?0x52bb:0x52c0)) return false; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

/* The selected scene's $5BE4 lookup calls the same decode/project
 * routines as the older slot path, with a different outer far frame. */
bool theron_v1_startup_5be4_child_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || c->sp!=0xec ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
    !eq(b,0x4036,jp?0x4a:0x50)) return false;
 bool decode=c->pc==(jp?0x53ef:0x53f1);
 bool project=c->pc==(jp?0x5434:0x5436);
 if(!decode && !project) return false;
 uint16_t sub=jp?0x5bc6:0x5bc8, wrapper=jp?0x5be4:0x5be6;
 uint16_t scene=jp?0xd81e:0xd831;
 uint16_t callsite=(uint16_t)(sub+(decode?12u:19u));
 uint16_t target=decode?(jp?0x53ef:0x53f1):(jp?0x5434:0x5436);
 return eq(b,callsite,0x20) && eq(b,callsite+1,(uint8_t)target) &&
  eq(b,callsite+2,(uint8_t)(target>>8)) &&
  eq(b,wrapper,0x20) && eq(b,wrapper+1,(uint8_t)sub) && eq(b,wrapper+2,0x5b) &&
  eq(b,scene,0x20) && eq(b,scene+1,(uint8_t)wrapper) && eq(b,scene+2,0x5b) &&
  sw(b,c->sp,1,(uint16_t)(callsite+2u)) &&
  sw(b,c->sp,3,(uint16_t)(wrapper+2u)) &&
  sw(b,c->sp,5,(uint16_t)(scene+2u)) &&
  sw(b,c->sp,7,jp?0x4577:0x457d) &&
  sw(b,c->sp,9,jp?0xcc94:0xcca7) &&
  sw(b,c->sp,11,jp?0x4577:0x457d) &&
  sw(b,c->sp,13,jp?0x4621:0x4627) && eq(b,st(c->sp,15),0x69) &&
  sw(b,c->sp,16,jp?0x4204:0x4207) && sw(b,c->sp,18,0x403f);
}
