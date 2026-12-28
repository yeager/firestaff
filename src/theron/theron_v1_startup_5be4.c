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
 if(!jp && b->mpr[6]==0x6a && sw(b,sp,d+1,0xc67f)) {
  static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
   0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
  if(!sw(b,sp,d+3,0xdbbf)) return false;
  for(unsigned i=0;i<sizeof outer;i++)
   if(!eq(b,st(sp,d+5+i),outer[i])) return false;
  return eq(b,0xc67d,0x20) && eq(b,0xc67e,0x62) && eq(b,0xc67f,0x5b);
 }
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
/* Low bitmap lookup retains the local $5B60 return and saved X. */
static bool low_bitmap_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned d)
{
 static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 if(!sw(b,sp,d+1u,0x5b7e) || !sw(b,sp,d+4u,0xc66c) ||
    !sw(b,sp,d+6u,0xdbac)) return false;
 for(unsigned i=0;i<sizeof outer;i++)
  if(!eq(b,st(sp,d+8u+i),outer[i])) return false;
 return eq(b,0x5b7c,0x20) && eq(b,0x5b7d,0xe4) && eq(b,0x5b7e,0x5b) &&
  eq(b,0xc66a,0x20) && eq(b,0xc66b,0x60) && eq(b,0xc66c,0x5b);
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
 bool low=cpu->sp==0xe7u && b->mpr[5]==0x70u;
 uint16_t base=jp?0x5c1f:0x5c21,
  callsite=low?(jp?0x5b7c:0x5b7e):jp?0xd81e:0xd831;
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
 if((!low && cpu->sp!=0xf0) || !sw(b,cpu->sp,1,(uint16_t)(callsite+2u)) ||
    !(low && jp?low_bitmap_frame(b,cpu->sp,0):frame(b,cpu->sp,low?3:2,jp)) || !eq(b,callsite,0x20) ||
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
static bool us_scan_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned d)
{
 if(!sw(b,sp,d+1,0x5b80) ||
    !(sw(b,sp,d+4,0xdc4d) || sw(b,sp,d+4,0xdc64) || sw(b,sp,d+4,0xdc7f))) return false;
 bool third=sw(b,sp,d+4,0xdc7f), first=sw(b,sp,d+4,0xdc4d);
 uint16_t site=third?0xdc7du:first?0xdc4bu:0xdc62u;
 static const uint8_t outer[]={0x7d,0x45,0x30,0xd9,0x27,0x46,0x6e,0xd9,
  0xc2,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x69,0x8b,0x5d,0x0c,0x42,0x3f,0x40};
 for(unsigned i=0;i<sizeof outer;i++)
  if(!eq(b,st(sp,d+6u+i),outer[i])) return false;
 return eq(b,site,0x20) && eq(b,site+1,first?0x62:0x64) && eq(b,site+2,0x5b) &&
  eq(b,0x5b7e,0x20) && eq(b,0x5b7f,0xe6) && eq(b,0x5b80,0x5b);
}
/* The US scan calls $DBF6 before the direct scan lookup. Its saved X
 * separates the wrapper return from the enclosing $DC52 call. */
static bool us_scan_draw_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned d)
{
 static const uint8_t outer[]={0x7d,0x45,0x30,0xd9,0x27,0x46,0x6e,0xd9,
  0xc2,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x69,0x8b,0x5d,0x0c,0x42,0x3f,0x40};
 if(!sw(b,sp,d+1,0xdbf9)) return false;
 bool third=sw(b,sp,d+4,0xdc88),second=sw(b,sp,d+4,0xdc6a);
 if(!third && !second && !sw(b,sp,d+4,0xdc54)) return false;
 uint16_t site=third?0xdc86u:second?0xdc68u:0xdc52u;
 for(unsigned i=0;i<sizeof outer;i++)
  if(!eq(b,st(sp,d+6u+i),outer[i])) return false;
 return eq(b,site,0x20) && eq(b,site+1u,0xf6) && eq(b,site+2u,0xdb) &&
  eq(b,0xdbf6,0xda) && eq(b,0xdbf7,0x20) && eq(b,0xdbf8,0xe6) && eq(b,0xdbf9,0x5b);
}
static bool pose_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned d,bool jp)
{
 if(!jp && (us_scan_frame(b,sp,d) || us_scan_draw_frame(b,sp,d))) return true;
 /* The draw's $DBE3 wrapper saves X before calling $5BE4.
  * Both scan-loop callers retain their own return below the saved X. */
 if(jp && sw(b,sp,d+1,0xdbe6) &&
    (sw(b,sp,d+4,0xdc41) || sw(b,sp,d+4,0xdc57) ||
     sw(b,sp,d+4,0xdc75) || sw(b,sp,d+4,0xdcae))) {
  static const uint8_t outer[]={0x77,0x45,0x1d,0xd9,0x21,0x46,0x6e,0xd9,0xc2,
    0x4d,0xc1,0x77,0x45,0x21,0x46,0x69,0x89,0x5d,0x09,0x42,0x3f,0x40};
  for(unsigned i=0;i<sizeof outer;i++)
   if(!eq(b,st(sp,d+6u+i),outer[i])) return false;
  uint16_t site=sw(b,sp,d+4,0xdc41)?0xdc3f:sw(b,sp,d+4,0xdc57)?0xdc55:
    sw(b,sp,d+4,0xdc75)?0xdc73:0xdcac;
  return eq(b,0xdbe3,0xda) && eq(b,0xdbe4,0x20) &&
   eq(b,0xdbe5,0xe4) && eq(b,0xdbe6,0x5b) &&
   eq(b,site,0x20) && eq(b,site+1u,0xe3) && eq(b,site+2u,0xdb);
 }
 /* The JP scan loop calls $5B60, whose $5B7C calls $5BE4.
  * The saved X separates the wrapper return from the draw scan frame. */
 if(jp && sw(b,sp,d+1,0x5b7e) && (sw(b,sp,d+4,0xdc3a) || sw(b,sp,d+4,0xdc51) || sw(b,sp,d+4,0xdc6c))) {
  static const uint8_t outer[]={0x77,0x45,0x1d,0xd9,0x21,0x46,0x6e,0xd9,0xc2,
    0x4d,0xc1,0x77,0x45,0x21,0x46,0x69,0x89,0x5d,0x09,0x42,0x3f,0x40};
  for(unsigned i=0;i<sizeof outer;i++)
   if(!eq(b,st(sp,d+6u+i),outer[i])) return false;
  bool second=sw(b,sp,d+4,0xdc51);
  return (sw(b,sp,d+4,0xdc6c) ? (eq(b,0xdc6a,0x20) && eq(b,0xdc6b,0x62) && eq(b,0xdc6c,0x5b)) :
    second ? (eq(b,0xdc4f,0x20) && eq(b,0xdc50,0x62) && eq(b,0xdc51,0x5b)) :
    (eq(b,0xdc38,0x20) && eq(b,0xdc39,0x60) && eq(b,0xdc3a,0x5b))) &&
   eq(b,0x5b7c,0x20) && eq(b,0x5b7d,0xe4) && eq(b,0x5b7e,0x5b);
 }
 uint16_t draw=jp?0xdbfa:0xdc0d, target=jp?0xd8ec:0xd8ff;
 uint16_t sub=jp?0x5c73:0x5c75, wrap=jp?0x5be4:0x5be6;
 bool direct=sw(b,sp,d+1,draw+35u);
 bool nested=sw(b,sp,d+1,sub+5u) && sw(b,sp,d+3,draw+48u) &&
  eq(b,sub+3u,0x20) && eq(b,sub+4u,(uint8_t)wrap) && eq(b,sub+5u,0x5b) &&
  eq(b,draw+46u,0x20) && eq(b,draw+47u,(uint8_t)sub) && eq(b,draw+48u,0x5c);
 unsigned shift=nested?2u:0u;
 return (direct || nested) &&
  eq(b,draw+33u,0x20) && eq(b,draw+34u,(uint8_t)wrap) && eq(b,draw+35u,0x5b) &&
  sw(b,sp,d+3+shift,jp?0x4577:0x457d) && sw(b,sp,d+5+shift,target+49u) &&
  sw(b,sp,d+7+shift,jp?0x4621:0x4627) && eq(b,st(sp,d+9+shift),0x6e) &&
  sw(b,sp,d+10+shift,0xc2d9);
}
bool theron_v1_startup_5be4_pose_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp)
{
 if (!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
  b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[6]!=0x6a || b->mpr[7]!=0) return false;
 uint16_t base=jp?0x5bc6:0x5bc8;
 unsigned off=(uint16_t)(c->pc-base);
 uint16_t tail=jp?0x5c70u:0x5c72u;
 if(c->pc==tail || c->pc==tail+2u)
  return pose_frame(b,c->sp,0,jp) && eq(b,tail,0xa5) &&
   eq(b,tail+1u,0x8a) && eq(b,tail+2u,0x60);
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
 bool us_wait=!jp && selected && b->mpr[5]==0x70 &&
  ((cpu->sp==0xe7 && sw(b,cpu->sp,1,0x5b80)) ||
   (cpu->sp==0xe5 && sw(b,cpu->sp,1,0x5be8) && sw(b,cpu->sp,3,0x5b80)));
 if(!selected && (b->mpr[3]!=0x6b || b->mpr[6]!=0x6b)) return false;
 if(!pose && selected && cpu->pc>=(jp?0x5c1fu:0x5c21u) &&
    cpu->pc<=(jp?0x5c6fu:0x5c71u))
  return selected_type_tail(b,cpu,cycles,jp);
 bool scan_us=!jp && pose && (us_scan_frame(b,cpu->sp,0) || us_scan_frame(b,cpu->sp,2));
 bool scan=jp && pose && (sw(b,cpu->sp,1,0x5b7e) || sw(b,cpu->sp,3,0x5b7e));
 uint16_t base=jp?0x5bc6:0x5bc8,
  callsite=jp && pose && (sw(b,cpu->sp,1,0xdbe6) || sw(b,cpu->sp,3,0xdbe6))?
   0xdbe4:(!jp && pose && (us_scan_draw_frame(b,cpu->sp,0) ||
    us_scan_draw_frame(b,cpu->sp,2)))?0xdbf7:scan_us?0x5b7e:scan?0x5b7c:us_wait?0x5b7e:pose?(jp?0xdc1b:0xdc2e):selected?(jp?0xd81e:0xd831):(jp?0x5b7c:0x5b7e);
 if(pose && sw(b,cpu->sp,((uint16_t)(cpu->pc-base)<30u)?3u:1u,
               jp?0x5c78u:0x5c7au))
  callsite=jp?0x5c76u:0x5c78u;
 /* The selected wrapper jumps to the shared slot return, retaining
  * the scene's JSR frame. Do not admit the unrelated slot callers. */
 uint16_t tail=jp?0x5c70:0x5c72;
 if(pose && (cpu->pc==tail || cpu->pc==tail+2u)) {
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
 if(selected && (cpu->pc==tail || cpu->pc==tail+2u)) {
  bool low=jp && cpu->sp==0xe7u && b->mpr[5]==0x70u;
  if(low) callsite=0x5b7cu;
  if((!low && !us_wait && cpu->sp!=0xf0u) || !sw(b,cpu->sp,1,(uint16_t)(callsite+2u)) ||
   !(low && jp?low_bitmap_frame(b,cpu->sp,0):frame(b,cpu->sp,low?3:2,jp)) ||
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
 uint8_t nested_sp=us_wait?0xe5:selected?0xee:0xe8, wrapper_sp=us_wait?0xe7:selected?0xf0:0xea;
 if(off<0x1eu) {
  /* $5BC6/$5BC8 is called by $5BE4/$5BE6. */
  if((!pose && c.sp!=nested_sp) || !sw(b,c.sp,1,jp?0x5be6:0x5be8) ||
   !sw(b,c.sp,3,(uint16_t)(callsite+2u)) ||
   (!pose && !frame(b,c.sp,us_wait?5u:selected?4u:5u,jp))) return false;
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
   (!pose && !frame(b,c.sp,us_wait?3u:selected?2u:3u,jp))) return false;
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

/* The pose lookup's decode call enters the shared type leaf. Keep the
 * source caller and complete pose gateway live through the nested RTS. */
bool theron_v1_startup_5be4_pose_child_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
  b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[3]<0x68 ||
  b->mpr[3]>0x87 || b->mpr[6]!=0x6a || b->mpr[7]!=0) return false;
 uint16_t dec=jp?0x53ef:0x53f1, leaf=jp?0x510c:0x5111;
 unsigned off=(uint16_t)(c->pc-dec), l=(uint16_t)(c->pc-leaf);
 bool inleaf=l==0 || l==2 || l==4 || l==5 || l==6;
 bool compare=off==11 || off==13 || off==22 || off==24 ||
  off==33 || off==35 || off==44 || off==46 || off==55 || off==57 ||
  off==66 || off==68;
 unsigned po=(uint16_t)(c->pc-(jp?0x5434u:0x5436u));
 bool project=po==0 || po==1 || po==3 || po==6 || po==9 || po==11 ||
  po==13 || po==14 || po==16 || po==17 || po==19 || po==20 || po==22 ||
  po==24 || po==25 || po==27 || po==29 || po==31 || po==32 || po==34 ||
  po==36 || po==38 || po==40 || po==42;
 if(project && po>=6u && b->mpr[3]<0x68u) return false;
 bool decode=off==0 || off==3 || off==4 || off==6 || off==8 || off==10 || compare;

 unsigned mo=(uint16_t)(c->pc-(jp?0x44e7u:0x44edu));
 bool inmap=mo==0 || mo==1 || mo==2 || mo==3 || mo==5 || mo==7 || mo==8 || mo==9;
 if(!inleaf && !decode && !project && !inmap) return false;
 unsigned depth=inmap?(mo==0 || mo==9?0u:mo==1 || mo==8?1u:2u):0u;
 if(inmap && !sw(b,c->sp,depth+1u,(jp?0x5434u:0x5436u)+5u)) return false;
 if(inmap) {
  static const uint8_t bytes[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
  for(unsigned i=0;i<sizeof bytes;i++)
   if(!eq(b,(uint16_t)((jp?0x44e7u:0x44edu)+i),bytes[i])) return false;
 }
 if(inmap) project=true;
 uint8_t sp=(uint8_t)(c->sp+(inleaf?2u:inmap?depth+2u:0u));
 uint16_t sub=jp?0x5bc6:0x5bc8, wrap=jp?0x5be4:0x5be6;
 if(inleaf && !sw(b,c->sp,1,dec+2u)) return false;
 uint16_t dest=project?(jp?0x5434:0x5436):dec;
 unsigned site=project?19u:12u;
 bool low_us=!jp && b->mpr[5]==0x70 && sw(b,sp,5,0x5b80) &&
  frame(b,sp,7,false) && eq(b,0x5b7e,0x20) &&
  eq(b,0x5b7f,0xe6) && eq(b,0x5b80,0x5b);
 uint16_t direct_site=project?0x5b85:0x5b82;
 bool direct_us=!jp && b->mpr[5]==0x70 && sw(b,sp,1,direct_site+2u) &&
  frame(b,sp,4,false) && eq(b,direct_site,0x20) &&
  eq(b,direct_site+1u,(uint8_t)dest) && eq(b,direct_site+2u,(uint8_t)(dest>>8));
 static const uint8_t scan_outer[]={0x3a,0xdc,0x77,0x45,0x1d,0xd9,0x21,0x46,
  0x6e,0xd9,0xc2,0x4d,0xc1,0x77,0x45,0x21,0x46,0x69,0x89,0x5d,0x09,0x42,0x3f,0x40};
 uint16_t scan_site=project?0x5b83u:0x5b80u;
 bool scan=jp && sw(b,sp,1,scan_site+2u) && eq(b,scan_site,0x20) &&
  eq(b,scan_site+1u,(uint8_t)dest) && eq(b,scan_site+2u,(uint8_t)(dest>>8));
 if(scan) {
  bool third=sw(b,sp,5u,0xdc6cu);
  bool second=sw(b,sp,5u,0xdc51u);
  if(third && !(eq(b,0xdc6au,0x20u) && eq(b,0xdc6bu,0x62u) &&
                 eq(b,0xdc6cu,0x5bu))) return false;
  if(second && !(eq(b,0xdc4fu,0x20u) && eq(b,0xdc50u,0x62u) &&
                  eq(b,0xdc51u,0x5bu))) return false;
  for(unsigned i=(second || third)?2u:0u;i<sizeof scan_outer;i++)
   if(!eq(b,st(sp,5u+i),scan_outer[i])) return false;
 }
 bool direct_scan_us=false;
 if(!jp && sw(b,sp,1,(uint16_t)((project?0x5b85u:0x5b82u)+2u))) {
  static const uint8_t outer[]={0x7d,0x45,0x30,0xd9,0x27,0x46,0x6e,0xd9,
   0xc2,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x69,0x8b,0x5d,0x0c,0x42,0x3f,0x40};
  bool first=sw(b,sp,5,0xdc4d),second=sw(b,sp,5,0xdc64),third=sw(b,sp,5,0xdc7f);
  uint16_t site=third?0xdc7du:first?0xdc4bu:0xdc62u;
  direct_scan_us=(first || second || third) && eq(b,site,0x20) &&
   eq(b,site+1,first?0x62:0x64) && eq(b,site+2,0x5b);
  for(unsigned i=0;direct_scan_us && i<sizeof outer;i++)
   if(!eq(b,st(sp,7u+i),outer[i])) direct_scan_us=false;
  uint16_t scan_site=project?0x5b85u:0x5b82u;
  direct_scan_us=direct_scan_us && eq(b,scan_site,0x20) &&
   eq(b,scan_site+1,(uint8_t)dest) && eq(b,scan_site+2,(uint8_t)(dest>>8));
 }
 bool scan_us=!jp && sw(b,sp,1,sub+site+2u) && sw(b,sp,3,wrap+2u) &&
  us_scan_frame(b,sp,4);
 bool wrapped=sw(b,sp,1,sub+site+2u) && sw(b,sp,3,wrap+2u) &&
  (low_us || pose_frame(b,sp,4,jp)) && eq(b,sub+site,0x20) &&
  eq(b,sub+site+1u,(uint8_t)dest) && eq(b,sub+site+2u,(uint8_t)(dest>>8));
 return (direct_us || wrapped || scan || scan_us || direct_scan_us) &&
  eq(b,dec,0x20) && eq(b,dec+1u,(uint8_t)leaf) && eq(b,dec+2u,0x51) &&
  eq(b,dec+3u,0xaa) && eq(b,dec+4u,0xe0) && eq(b,dec+5u,7) &&
  eq(b,dec+6u,0xd0) && eq(b,dec+7u,3) && eq(b,dec+8u,0xa9) &&
  eq(b,dec+9u,0) && eq(b,dec+10u,0x60) &&
  eq(b,leaf,0xa5) && eq(b,leaf+1u,0x37) && eq(b,leaf+2u,0x29) &&
  eq(b,leaf+3u,0x3c) && eq(b,leaf+4u,0x4a) &&
  eq(b,leaf+5u,0x4a) && eq(b,leaf+6u,0x60) &&
  eq(b,dec+11u,0xe0) && eq(b,dec+12u,9) && eq(b,dec+13u,0xd0) &&
  eq(b,dec+14u,7) && eq(b,dec+22u,0xe0) && eq(b,dec+23u,10) &&
  eq(b,dec+24u,0xd0) && eq(b,dec+25u,7) &&
  eq(b,dec+33u,0xe0) && eq(b,dec+34u,5) && eq(b,dec+35u,0xd0) &&
  eq(b,dec+36u,7) && eq(b,dec+44u,0xe0) && eq(b,dec+45u,6) &&
  eq(b,dec+46u,0xd0) && eq(b,dec+47u,7) &&
  eq(b,dec+55u,0xe0) && eq(b,dec+56u,8) && eq(b,dec+57u,0xd0) &&
  eq(b,dec+58u,7) && eq(b,dec+66u,0xa9) && eq(b,dec+67u,0xff) &&
  eq(b,dec+68u,0x60) &&
  (!inmap || (eq(b,jp?0x44e7:0x44ed,0x08) &&
    eq(b,jp?0x44ecu:0x44f2u,0x53) && eq(b,jp?0x44f0u:0x44f6u,0x60))) &&
  (!project || (eq(b,dest,0xaa) && eq(b,dest+1u,0xa9) && eq(b,dest+2u,13) &&
    eq(b,dest+3u,0x20) && eq(b,dest+4u,jp?0xe7:0xed) && eq(b,dest+5u,0x44)));
}
bool theron_v1_startup_5be4_pose_child_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!cycles || !theron_v1_startup_5be4_pose_child_owns(b,cpu,jp)) return false;
 TheronV1ColdCpu c=*cpu;
 uint16_t dec=jp?0x53ef:0x53f1, leaf=jp?0x510c:0x5111;
 unsigned n=0, off=(uint16_t)(c.pc-leaf);
 uint16_t project=jp?0x5434:0x5436;
 unsigned po=(uint16_t)(c.pc-project);
 uint16_t mapper=jp?0x44e7:0x44ed;
 unsigned mo=(uint16_t)(c.pc-mapper);
 if(mo<=9u) {
  uint8_t v,lo,hi;
  switch(mo) {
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
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9: if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else
 if(po>=6u && po<=42u) {
  uint8_t v,old; unsigned sum;
  const uint8_t code[]={0xbd,jp?0xbc:0x13,0x7a,0x85,0x14,0x64,0x15,0x0a,
   0x26,0x15,0x0a,0x26,0x15,0x18,0x65,0x14,0x85,0x14,0x62,0x65,0x15,
   0x85,0x15,0xa9,jp?0x70:0xc7,0x18,0x65,0x14,0x85,0x14,0xa9,
   jp?0x7b:0x7a,0x65,0x15,0x85,0x15,0x60};
  for(unsigned i=0;i<sizeof code;i++) if(!eq(b,project+6u+i,code[i])) return false;
  switch(po) {
  case 6: if(!rd(b,(uint16_t)((jp?0x7abcu:0x7a13u)+c.x),&c.a)) return false;
   nz(&c,c.a); c.pc+=3; n=5; break;
  case 9: case 27: case 40: if(!wr(b,po==9?0x2014:0x2015,c.a)) return false;
   c.pc+=2; n=4; break;
  case 11: if(!wr(b,0x2015,0)) return false; c.pc+=2; n=4; break;
  case 13: case 16:
   old=c.a; c.a<<=1; c.p=(uint8_t)((c.p&~1u)|(old>>7)); nz(&c,c.a);
   ++c.pc; n=2; break;
  case 14: case 17:
   if(!rd(b,0x2015,&v)) return false;
   old=v; v=(uint8_t)((v<<1)|(c.p&1u));
   if(!wr(b,0x2015,v)) return false;
   c.p=(uint8_t)((c.p&~1u)|(old>>7)); nz(&c,v); c.pc+=2; n=6; break;
  case 19: case 31: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 20: case 25: case 32: case 38:
   if(!rd(b,(po==20 || po==32)?0x2014:0x2015,&v)) return false;
   old=c.a; sum=old+v+(c.p&1u); c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u)); nz(&c,c.a); c.pc+=2; n=4; break;
  case 22: case 34: if(!wr(b,0x2014,c.a)) return false; c.pc+=2; n=4; break;
  case 24: c.a=0; ++c.pc; n=2; break;
  case 29: case 36: c.a=po==29?(jp?0x70:0xc7):(jp?0x7b:0x7a);
   nz(&c,c.a); c.pc+=2; n=2; break;
  case 42: if(!ret(b,&c)) return false; n=7; break;
  default: return false;
  }
 } else if(po==0 || po==1 || po==3) {
  if(po==0) { c.x=c.a; nz(&c,c.x); ++c.pc; }
  else if(po==1) { c.a=13; nz(&c,c.a); c.pc+=2; }
  else { if(!call(b,&c,mapper)) return false; }
  n=po==3?7:2;
 } else if(c.pc>=leaf && off<=6u) {
  switch(off) {
  case 0: if(!rd(b,0x2037,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
  case 2: c.a&=0x3c; nz(&c,c.a); c.pc+=2; n=2; break;
  case 4: case 5: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
  case 6: if(!ret(b,&c)) return false; n=7; break;
  default: return false;
  }
 } else {
  off=(uint16_t)(c.pc-dec);
  switch(off) {
  case 0: if(!call(b,&c,leaf)) return false; n=7; break;
  case 3: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
  case 4: { uint8_t a=c.a; c.a=c.x; cmp(&c,7); c.a=a; c.pc+=2; n=2; break; }
  case 6: if(!(c.p&2u)) { c.pc+=5; n=4; } else { c.pc+=2; n=2; } break;
  case 8: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
  case 10: case 68: if(!ret(b,&c)) return false; n=7; break;
  case 11: case 22: case 33: case 44: case 55: {
   uint8_t a=c.a; c.a=c.x; cmp(&c,off==11?9:off==22?10:off==33?5:off==44?6:8);
   c.a=a; c.pc+=2; n=2; break;
  }
  case 13: case 24: case 35: case 46: case 57:
   if(!(c.p&2u)) { c.pc+=9; n=4; } else { c.pc+=2; n=2; } break;
  case 66: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
