#include "theron_v1_startup_slot.h"
#include "theron_v1_native_startup_bounds.h"
#include "theron_v1_selected_bitmap_prefix.h"
#include "theron_v1_startup_ground_frame.h"
#include "theron_v1_startup_cf3a.h"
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

/* The selected scene calls the same bit setter with bank $6A still
 * mapped. Its JSR frame sits above the selected scene's gateway frame. */
static bool selected_scene_bit(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[6]!=0x6a ||
    b->mpr[7]!=0 || cpu->sp!=0xf0 || !eq(b,0x4036,jp?0x4a:0x50))
  return false;
 uint16_t bit=jp?0x5ba3u:0x5ba5u;
 uint16_t site=jp?0xd84eu:0xd861u;
 /* A second source JSR uses the same setter after the draw returns. */
 uint8_t rawlo;
 if(!rd(b,st(cpu->sp,1),&rawlo)) return false;
 if(rawlo==(uint8_t)(jp?0xd8dcu:0xd8efu)) site=jp?0xd8dau:0xd8edu;
 /* The selected empty-slot path calls the same setter directly
  * from $CE57/$CE6A while retaining the selected far frame. */
 if(rawlo==(uint8_t)(jp?0xce59u:0xce6cu)) site=jp?0xce57u:0xce6au;
 uint16_t raw=(uint16_t)(site+2u);
 /* The US occupied-slot route can enter through the $CD52 JSR at
  * $CCBA, retaining its raw return $CCBC beneath the far gateway.
  * The earlier $CCA5 scene call instead retains $CCA7. */
 uint8_t outerlo=jp?0x94:0xa7;
 /* The selected-slot empty path retains the $CD3F/$CD52 caller
  * rather than the reference scene's $D84E/$D861 caller. */
 if (jp && site==0xce57u && eq(b,st(cpu->sp,5),0xa9)) {
  if (!eq(b,0xcca7u,0x20) || !eq(b,0xcca8u,0x3f) ||
      !eq(b,0xcca9u,0xcd)) return false;
  outerlo=0xa9;
 }
 if (!jp && site==0xce6au && eq(b,st(cpu->sp,5),0xbc)) {
  if (!eq(b,0xccbau,0x20) || !eq(b,0xccbbu,0x52) ||
      !eq(b,0xccbcu,0xcd)) return false;
  outerlo=0xbc;
 }
 const uint8_t frame[]={
  (uint8_t)raw,(uint8_t)(raw>>8),
  jp?0x77:0x7d,0x45,outerlo,0xcc,
  jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
  jp?0x04:0x07,0x42,0x3f,0x40};
 const uint8_t code[]={0x1d,jp?0x6f:0x70,0x29,0x9d,jp?0x6f:0x70,0x29,0x60};
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,st(cpu->sp,i+1u),frame[i])) return false;
 if(!eq(b,site,0x20) || !eq(b,site+1u,(uint8_t)bit) ||
    !eq(b,site+2u,0x5b)) return false;
 unsigned off=(uint16_t)(cpu->pc-bit), len=off==6u?1u:3u;
 if(off!=0u && off!=3u && off!=6u) return false;
 for(unsigned i=0;i<len;i++)
  if(!eq(b,(uint16_t)(cpu->pc+i),code[off+i])) return false;
 TheronV1ColdCpu c=*cpu; uint8_t v,lo,hi; unsigned n;
 uint16_t addr=(uint16_t)((jp?0x296fu:0x2970u)+c.x);
 if(off==0) {
  if(!rd(b,addr,&v)) return false;
  c.a|=v; nz(&c,c.a); c.pc+=3; n=5;
 } else if(off==3) {
  if(!wr(b,addr,c.a)) return false;
  c.pc+=3; n=5;
 } else {
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
 }
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_startup_cf3a_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(b && b->bound && b->mpr[6]==0x6a && cpu)
  return selected_scene_bit(b,cpu,cycles,jp);
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6d || b->mpr[7]!=0 ||
    !eq(b,0x4036,jp?0x4a:0x50)) return false;
 const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0d:0x20,0xcc,
  jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
  jp?0x04:0x07,0x42,0x3f,0x40};
 bool child=cpu->pc>=(jp?0x5ba3u:0x5ba5u) &&
  cpu->pc<=(jp?0x5ba9u:0x5babu);
 uint8_t frame_sp=child?0xefu:cpu->sp;
 if((child && (cpu->sp!=0xedu || !eq(b,st(cpu->sp,1),0x69) ||
    !eq(b,st(cpu->sp,2),0xcf))) || (!child && cpu->sp!=0xefu)) return false;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,st(frame_sp,i+1u),frame[i])) return false;
 const uint8_t child_code[]={0x1d,jp?0x6f:0x70,0x29,0x9d,jp?0x6f:0x70,0x29,0x60};
 for(unsigned i=0;i<sizeof child_code;i++)
  if(!eq(b,(uint16_t)((jp?0x5ba3u:0x5ba5u)+i),child_code[i])) return false;
 uint8_t slot=jp?0xf3:0xf4;
 const uint8_t code[]={0xa5,0xbb,0xc9,0xff,0xd0,0x06,0xa9,0xff,0x8d,slot,0x2d,0x60,
  0xa6,0xbb,0x8e,slot,0x2d,0xa5,0x3f,0x9d,jp?0x43:0x44,0x29,
  0x73,(uint8_t)(slot+1u),0x2d,0x36,0x20,0x02,0x00,0x20,jp?0xdd:0xe3,0x45,
  jp?0x63:0x76,0x56,
  0xe6,0xbb,0xa5,0xbb,0xcd,(uint8_t)(slot+6u),0x2d,0xf0,0x08,
  0xa9,0x05,0x20,jp?0xa3:0xa5,0x5b,0x20,jp?0x50:0x52,0x5d,0x60};
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xcf3au+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 if(child) {
  uint16_t addr=(uint16_t)((jp?0x296fu:0x2970u)+c.x);
  switch ((unsigned)(c.pc-(jp?0x5ba3u:0x5ba5u))) {
  case 0:
   if(!rd(b,addr,&v)) return false;
   c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
  case 3: if(!wr(b,addr,c.a)) return false; c.pc+=3; n=5; break;
  case 6:
   if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 switch(c.pc) {
 case 0xcf3a: if(!rd(b,0x20bb,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xcf3c:
  c.p=(uint8_t)((c.p&~1u)|(c.a>=0xffu)); nz(&c,(uint8_t)(c.a-0xffu));
  c.pc+=2; n=2; break;
 case 0xcf3e: c.pc=(c.p&2u)?0xcf40:0xcf46; n=(c.p&2u)?2:4; break;
 case 0xcf40: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xcf42: if(!wr(b,(uint16_t)(0x2d00u|slot),c.a)) return false; c.pc+=3; n=5; break;
 case 0xcf45:
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
 case 0xcf46: if(!rd(b,0x20bb,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xcf48: if(!wr(b,(uint16_t)(0x2d00u|slot),c.x)) return false; c.pc+=3; n=5; break;
 case 0xcf4b: if(!rd(b,0x203f,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xcf4d: if(!wr(b,(uint16_t)((jp?0x2943u:0x2944u)+c.x),c.a)) return false;
  c.pc+=3; n=5; break;
 case 0xcf50:
  /* TII saves Y/A/X before copying. Source and destination are live. */
  if(!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
  for(unsigned i=0;i<2;i++)
   if(!rd(b,(uint16_t)(0x2d00u+slot+1u+i),&v) ||
      !wr(b,(uint16_t)(0x2036u+i),v)) return false;
  if(!pop(b,&c,&c.x) || !pop(b,&c,&c.a) || !pop(b,&c,&c.y)) return false;
  c.pc+=7; n=29; break;
 case 0xcf5c:
  if(!rd(b,0x20bb,&v)) return false;
  ++v; if(!wr(b,0x20bb,v)) return false;
  nz(&c,v); c.pc+=2; n=6; break;
 case 0xcf5e:
  if(!rd(b,0x20bb,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xcf60:
  if(!rd(b,(uint16_t)(0x2d00u+slot+6u),&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
  c.pc+=3; n=5; break;
 case 0xcf63: {
  bool take=(c.p&2u)!=0; c.pc=take?0xcf6du:0xcf65u; n=take?4:2; break;
 }
 case 0xcf65: c.a=5; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xcf67: case 0xcf6a: {
  uint16_t raw=(uint16_t)(c.pc+2u);
  if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
  c.pc=raw==0xcf69u?(jp?0x5ba3u:0x5ba5u):(jp?0x5d50u:0x5d52u);
  n=7; break;
 }
 case 0xcf6d:
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The $5D50/$5D52 far target is entered with the $CF6C JSR
 * below the adjusted far return and above the retained inline frame. */
static bool word(TheronV1SceneColdMappedBus *b,uint16_t a,uint16_t v)
{ return eq(b,a,(uint8_t)v) && eq(b,(uint16_t)(a+1u),(uint8_t)(v>>8)); }
bool theron_v1_startup_5d50_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned off,bool jp)
{
 return b && b->bound &&
  word(b,st(sp,off+1u),jp?0x4621u:0x4627u) &&
  eq(b,st(sp,off+3u),0x6d) &&
  word(b,st(sp,off+4u),jp?0x5d54u:0x5d56u) &&
  word(b,st(sp,off+6u),0xcf6c) &&
  word(b,st(sp,off+8u),jp?0x4577u:0x457du) &&
  word(b,st(sp,off+10u),jp?0x4621u:0x4627u) &&
  eq(b,st(sp,off+12u),0x6a) &&
  word(b,st(sp,off+13u),jp?0xcc0du:0xcc20u) &&
  word(b,st(sp,off+15u),jp?0x4577u:0x457du) &&
  word(b,st(sp,off+17u),jp?0x4621u:0x4627u) &&
  eq(b,st(sp,off+19u),0x69) &&
  word(b,st(sp,off+20u),jp?0x4204u:0x4207u) &&
  word(b,st(sp,off+22u),0x403f);
}
bool theron_v1_startup_5d50_direct_frame(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned off,bool jp)
{
 if(jp || !b || !b->bound || b->mpr[6]!=0x6a || b->mpr[5]!=0x70 ||
    !eq(b,0x4036,0x50) || !eq(b,0xce6d,0x20) ||
    !eq(b,0xce6e,0x0e) || !eq(b,0xce6f,0xda) ||
    !eq(b,0xccba,0x20) || !eq(b,0xccbb,0x52) || !eq(b,0xccbc,0xcd))
  return false;
 const uint8_t frame[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 if(sp!=(uint8_t)(0xeeu-off)) return false;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,st(sp,off+i+1u),frame[i])) return false;
 return true;
}
/* The selected empty-slot caller resumes after the inline helper.
 * Its fixed trampoline return precedes the selected scene frame. */
static bool selected_empty_caller_frame(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned off,bool jp)
{
 if(sp!=(uint8_t)(0xeeu-off) || !word(b,st(sp,off+1u),jp?0x4577u:0x457du) ||
    !word(b,st(sp,off+3u),jp?0xce5cu:0xce6fu)) return false;
 const uint8_t outer[]={jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,
  jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
  jp?0x04:0x07,0x42,0x3f,0x40};
 for(unsigned i=0;i<sizeof outer;i++)
  if(!eq(b,st(sp,off+5u+i),outer[i])) return false;
 return true;
}
bool theron_v1_startup_5d50_target_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
     b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
     b->mpr[6]!=0x6a || b->mpr[7]!=0 || !eq(b,0x4036,jp?0x4a:0x50))
  return false;
 uint16_t base=jp?0xd9fbu:0xda0eu, helper=jp?0x453au:0x4540u;
 const uint8_t code[]={0x20,(uint8_t)helper,(uint8_t)(helper>>8),0x03,
  0x86,0xbb,0xbd,jp?0x6f:0x70,0x29,0x85,0xb9,0xa5,0xb9,0xd0,0x01,0x60,
  0x20,jp?0x97:0x99,0x5b,0x85,0xba,0xa5,0xb9,0x29,0x10,
  0xf0,0x45,0xa6,0xbb,0xbd,jp?0x77:0x78,0x29,
  0x1d,jp?0x7b:0x7c,0x29,0xf0,0x24,0xa9,0x01};
 const uint8_t child_code[]={0x8a,0x1a,0xa8,0xc5,0xdb,0xd0,0x03,0xa9,0x01,0x60,0x62,0x60};
 uint16_t child_pc=jp?0x5b97u:0x5b99u;
 for(unsigned i=0;i<sizeof child_code;i++)
  if(!eq(b,(uint16_t)(child_pc+i),child_code[i])) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(base+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 bool child=c.pc>=child_pc && c.pc<=child_pc+11u;
 if(child) {
  bool direct=theron_v1_startup_5d50_direct_frame(b,c.sp,2,jp);
  if((!direct && !selected_empty_caller_frame(b,c.sp,2u,jp) &&
      (c.sp!=0xe4u || !word(b,st(c.sp,3),jp?0x4577u:0x457du) ||
       !theron_v1_startup_5d50_frame(b,c.sp,4,jp))) ||
      !word(b,st(c.sp,1),(uint16_t)(base+18u))) return false;
  unsigned off=(uint16_t)(c.pc-child_pc);
  switch(off) {
  case 0: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
  case 1: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
  case 2: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
  case 3:
   if(!rd(b,0x20db,&v)) return false;
   c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
   c.pc+=2; n=4; break;
  case 5: {
   bool take=!(c.p&2u); c.pc=(uint16_t)(c.pc+2u+(take?3u:0u)); n=take?4:2; break;
  }
  case 7: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
  case 10: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags. */
  case 9: case 11:
   if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 unsigned off=(uint16_t)(c.pc-base);
 if(off==0) {
  if(c.sp!=0xe8u || !theron_v1_startup_5d50_frame(b,c.sp,0,jp)) return false;
 } else {
  if(!selected_empty_caller_frame(b,c.sp,0u,jp) &&
     !theron_v1_startup_5d50_direct_frame(b,c.sp,0,jp) &&
     (c.sp!=0xe6u || !word(b,st(c.sp,1),jp?0x4577u:0x457du) ||
      !theron_v1_startup_5d50_frame(b,c.sp,2,jp))) return false;
 }
 switch(off) {
 case 0: {
  uint16_t raw=(uint16_t)(c.pc+2u);
  if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
  c.pc=helper; n=7; break;
 }
 case 4: if(!wr(b,0x20bb,c.x)) return false; c.pc+=2; n=4; break;
 case 6:
  if(!rd(b,(uint16_t)((jp?0x296fu:0x2970u)+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 9: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 case 11: if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 13: {
  bool take=!(c.p&2u); c.pc=(uint16_t)(c.pc+2u+(take?1u:0u)); n=take?4:2; break;
 }
 case 15:
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
 case 16: {
  uint16_t raw=(uint16_t)(c.pc+2u);
  if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
  c.pc=child_pc; n=7; break;
 }
 case 19: if(!wr(b,0x20ba,c.a)) return false; c.pc+=2; n=4; break;
 case 21: if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 23: c.a&=0x10u; nz(&c,c.a); c.pc+=2; n=2; break;
 case 25:
  c.pc=(c.p&2u)?(uint16_t)(c.pc+2u+0x45u):(uint16_t)(c.pc+2u);
  n=(c.p&2u)?4:2; break;
 case 27: if(!rd(b,0x20bb,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
 case 29:
  if(!rd(b,(uint16_t)((jp?0x2977u:0x2978u)+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 32:
  if(!rd(b,(uint16_t)((jp?0x297bu:0x297cu)+c.x),&v)) return false;
  c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
 case 35:
  c.pc=(c.p&2u)?(uint16_t)(c.pc+2u+0x24u):(uint16_t)(c.pc+2u);
  n=(c.p&2u)?4:2; break;
 case 37: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
 case 39: {
  /* The selected US direct caller issues the next inline far JSR.
   * Leave the gateway to its own owner after pushing the real return. */
  if(!theron_v1_startup_5d50_direct_frame(b,c.sp,0,jp) ||
     !eq(b,0xda35,0x20) || !eq(b,0xda36,0xe3) || !eq(b,0xda37,0x45) ||
     !eq(b,0xda38,0x31) || !eq(b,0xda39,0x0e)) return false;
  uint16_t raw=(uint16_t)(c.pc+2u);
  if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
  c.pc=0x45e3; n=7; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_startup_5d50_resume(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
     b->mpr[2]!=0x68 || b->mpr[6]!=0x6d || cpu->sp!=0xed ||
     cpu->pc!=(jp?0x5d55u:0x5d57u)) return false;
 const uint8_t call[]={0x20,jp?0xdd:0xe3,0x45,jp?0xfb:0x0e,jp?0x59:0x5a,0x60};
 const uint8_t frame[]={0x6c,0xcf,jp?0x77:0x7d,0x45,
  jp?0x21:0x27,0x46,0x6a,jp?0x0d:0x20,0xcc,jp?0x77:0x7d,0x45,
  jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
 uint16_t base=jp?0x5d50u:0x5d52u;
 for(unsigned i=0;i<sizeof call;i++) if(!eq(b,(uint16_t)(base+i),call[i])) return false;
 for(unsigned i=0;i<sizeof frame;i++) if(!eq(b,st(cpu->sp,i+1u),frame[i])) return false;
 TheronV1ColdCpu c=*cpu; uint8_t lo,hi;
 if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
 c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
 *cpu=c; *cycles=7; return true;
}

/* $DA35's low-bank descriptor leaves MPR6 unchanged. The mapper changes
 * it to $69, while the executing code remains in MPR2=$68. */
/* JP selected $DA22 uses the same low-bank entry with shifted
 * mapper addresses. Keep the extra fixed inline return in its frame. */
bool theron_v1_startup_4e2c_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x85,0x8a,0x86,0x8b,0x8a,0x18,0x69,0x03,
  0x85,0x07,0xa9,0x01,0x20,0x05,0x45,0xa4,0x8a};
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0x00,0x53,0x40,0x68,0x28,0x60};
 static const uint8_t frame[]={0x21,0x46,0x6a,0x26,0xda,0x77,0x45,0x5c,0xce,
  0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[5]!=0x70 || b->mpr[7]!=0 || !eq(b,0x4036,0x4a)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0x4e2cu+i),code[i])) return false;
 for(unsigned i=0;i<sizeof map;i++) if(!eq(b,(uint16_t)(0x4505u+i),map[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 bool in_map=c.pc>=0x4505u && c.pc<=0x450eu;
 unsigned off=in_map?c.pc-0x4505u:0;
 unsigned extra=in_map?(off==0 || off==9?0u:off==1 || off==8?1u:2u):0u;
 unsigned depth=in_map?2u+extra:0u;
 static const uint8_t next_frame[]={0x21,0x46,0x6a,0xc0,0xd9,0x77,0x45,
  0xe8,0xda,0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,
  0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 bool next=c.sp==(uint8_t)(0xe5u-depth);
 if(!next && c.sp!=(uint8_t)(0xe9u-depth)) return false;
 const uint8_t *f=next?next_frame:frame;
 unsigned size=next?sizeof next_frame:sizeof frame;
 for(unsigned i=0;i<size;i++) if(!eq(b,st(c.sp,depth+i+1u),f[i]) &&
    !(!next && i==3u && eq(b,st(c.sp,depth+i+1u),0x33))) return false;
 if(in_map) {
  if(!word(b,st(c.sp,extra+1u),0x4e3au) ||
     (b->mpr[6]!=0x6a && b->mpr[6]!=0x69)) return false;
  switch(off) {
  case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!rd(b,0x2000,&v)) return false;
   unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(c.a^v)&(c.a^a)&0x80u)?0x40u:0u));
   c.a=a; nz(&c,a); c.pc+=2; n=4; break;
  }
  case 5: if(c.a!=0x69 || !theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
  case 9: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
    (uint16_t)(lo|((unsigned)hi<<8))!=0x4e3a) return false;
   c.pc=0x4e3b; n=7; break;
  default: return false;
  }
 } else {
  if(b->mpr[6]!=0x6a && b->mpr[6]!=0x69) return false;
  switch(c.pc) {
  case 0x4e2c: if(!wr(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
  case 0x4e2e: if(!wr(b,0x208b,c.x)) return false; c.pc+=2; n=4; break;
  case 0x4e30: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
  case 0x4e31: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x4e32: {
   unsigned sum=(unsigned)c.a+3u+(c.p&1u); uint8_t a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(c.a^3u)&(c.a^a)&0x80u)?0x40u:0u));
   c.a=a; nz(&c,a); c.pc+=2; n=2; break;
  }
  case 0x4e34: if(!wr(b,0x2007,c.a)) return false; c.pc+=2; n=4; break;
  case 0x4e36: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x4e38: if(!push(b,&c,0x4e) || !push(b,&c,0x3a)) return false;
   c.pc=0x4505; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

/* The loaded scene reaches the same prologue through a different pair of
 * gateways. Keep the complete live frame distinct from the outline caller. */
/* The loaded bitmap setup tail enters the same transfer with its own
 * saved JSR and two gateway frames. */
static bool loaded_b920_frame(TheronV1SceneColdMappedBus *b,bool jp,bool alternate,uint16_t raw)
{
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[5]!=0x70 || b->mpr[6]!=0x69 ||
    b->mpr[7]!=0 || !eq(b,0x4036,jp?0x4a:0x50)) return false;
 uint16_t entry=jp?0xb920u:0xb9a3u;
 uint16_t base=jp?(alternate?0x4e2fu:0x4e2cu):0x4e31u;
 uint16_t setup=jp?(alternate?0x48abu:0x48a8u):0x48aeu;
 uint16_t lowmap=jp?(alternate?0x44feu:0x44fbu):0x4501u;
 const uint8_t frame[]={jp?(alternate?0x24:0x21):0x27,0x46,0x6a,
  jp?0x26:0x39,0xda,jp?(alternate?0x7a:0x77):0x7d,0x45,
  jp?(alternate?0x24:0x21):0x27,0x46,0x6b,
  jp?(alternate?0x57:0x54):0x56,0x5d,jp?0xfc:0x0a,jp?0xcd:0xce,
  jp?(alternate?0x24:0x21):0x27,0x46,0x6a,jp?0x14:0x27,0xcc,
  jp?0x77:0x7d,0x45,jp?(alternate?0x24:0x21):0x27,
  0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
 for(unsigned k=0;k<sizeof frame;k++) if(!eq(b,(uint16_t)(0x21e4u+k),frame[k])) return false;
 bool first=raw==(uint16_t)(base+21u);
 if(!first && raw!=(uint16_t)(base+35u)) return false;
 uint16_t call=(uint16_t)(base+(first?19u:33u));
 if(!eq(b,call,0x20) || !word(b,(uint16_t)(call+1u),setup)) return false;
 const uint8_t setupcode[]={0xa9,8,0x20,(uint8_t)lowmap,(uint8_t)(lowmap>>8),
  0x4c,(uint8_t)entry,(uint8_t)(entry>>8)};
 const uint8_t code[]={0x73,0xa7,0x20,jp?0x2c:0x09,0x2f,0x15,0,0x20,
  jp?(alternate?0x84:0x81):0x83,0x59};
 for(unsigned k=0;k<sizeof setupcode;k++) if(!eq(b,(uint16_t)(setup+k),setupcode[k])) return false;
 for(unsigned k=0;k<sizeof code;k++) if(!eq(b,(uint16_t)(entry+k),code[k])) return false;
 return true;
}
bool theron_v1_startup_loaded_b920_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp,bool alternate)
{
 uint8_t lo,hi;
 uint16_t entry=jp?0xb920u:0xb9a3u;
 return c && !(c->p&0x28u) && c->sp==0xe1u && (c->pc==entry || c->pc==entry+7u) &&
  rd(b,0x21e2,&lo) && rd(b,0x21e3,&hi) &&
  loaded_b920_frame(b,jp,alternate,(uint16_t)(lo|((unsigned)hi<<8)));
}
/* $5981/$5984/$5983 consumes the JSR return and its caller's
 * inline descriptor. After the saved registers overwrite that caller's
 * stack slot, the original return must be present in $2001/$2002. */
bool theron_v1_startup_loaded_5981_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,bool alternate)
{
 if(!b || !cpu || !cycles || (cpu->p&0x28u)) return false;
 uint16_t start=jp?(alternate?0x5984u:0x5981u):0x5983u;
 uint16_t entry=jp?0xb920u:0xb9a3u;
 if(cpu->pc<start || cpu->pc>start+31u) return false;
 unsigned off=cpu->pc-start;
 /* SP is relative to $E1 before the helper JSR. */
 uint8_t expected=off==0u?0xdfu:off==1u?0xe0u:off<=14u?0xe1u:
   off<=17u?0xe2u:off<=20u?0xe3u:off==21u?0xe2u:0xe1u;
 if(cpu->sp!=expected) return false;
 uint8_t lo,hi;
 if(off<=20u) {
  if(!rd(b,0x21e2,&lo) || !rd(b,0x21e3,&hi)) return false;
 } else {
  if(!rd(b,0x2001,&lo) || !rd(b,0x2002,&hi)) return false;
 }
 uint16_t raw=(uint16_t)(lo|((unsigned)hi<<8));
 if(!loaded_b920_frame(b,jp,alternate,raw)) return false;
 if(off<=14u && !word(b,0x21e0,(uint16_t)(entry+9u))) return false;
 if(off>=10u && !word(b,0x2003,(uint16_t)(entry+10u))) return false;
 if(off>=20u && !word(b,0x2001,raw)) return false;
 static const uint8_t code[]={0xfa,0x7a,0xe8,0xd0,1,0xc8,0x86,3,
  0x84,4,0xa6,1,0xa4,2,0x68,0x85,1,0x68,0x85,2,0x5a,0xda,
  0xa0,1,0xb1,1,0xaa,0xc8,0xb1,1,0xa8,0x6c,3,0x20};
 for(unsigned k=0;k<sizeof code;k++) if(!eq(b,(uint16_t)(start+k),code[k])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0;
 switch(off) {
 case 0: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
 case 1: if(!pop(b,&c,&c.y)) return false; nz(&c,c.y); ++c.pc; n=4; break;
 case 2: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
 case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2u:4u; break;
 case 5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
 case 6: if(!wr(b,0x2003,c.x)) return false; c.pc+=2; n=4; break;
 case 8: if(!wr(b,0x2004,c.y)) return false; c.pc+=2; n=4; break;
 case 10: case 12:
  if(!rd(b,off==10u?0x2001:0x2002,off==10u?&c.x:&c.y)) return false;
  nz(&c,off==10u?c.x:c.y); c.pc+=2; n=4; break;
 case 14: case 17:
  if(!pop(b,&c,&c.a)) return false;
  nz(&c,c.a); ++c.pc; n=4; break;
 case 15: case 18:
  if(!wr(b,off==15u?0x2001:0x2002,c.a)) return false;
  c.pc+=2; n=4; break;
 case 20: case 21:
  if(!push(b,&c,off==20u?c.y:c.x)) return false;
  ++c.pc; n=3; break;
 case 22: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
 case 24: case 28:
  if(!rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
     !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=7; break;
 case 26: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
 case 27: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
 case 30: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
 case 31: c.pc=(uint16_t)(entry+10u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* Bitmap body and its zero-descriptor restore use the loaded gateway
 * frame, with the original caller's inline address in $2001/$2002.
 * The zero branch is source-derived. No reachable original-media gameplay
 * path to that branch has been verified for these loaded callers. */
/* The loaded bitmap's nonzero path calls the rectangle decoder with
 * the bitmap return above its saved registers and loaded gateway frame. */
bool theron_v1_startup_loaded_rect_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,bool alternate)
{
 uint8_t lo,hi;
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xdfu ||
    !rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
    !loaded_b920_frame(b,jp,alternate,(uint16_t)(lo|((unsigned)hi<<8)))) return false;
 uint16_t start=jp?0xb8c3u:0xb946u, body=jp?0xb92au:0xb9adu;
 uint16_t table=jp?(alternate?0x4845u:0x4842u):0x4848u;
 if(cpu->pc<start || cpu->pc>start+27u ||
    !word(b,0x21e0,(uint16_t)(body+27u)) || !word(b,0x2003,body) ||
    !eq(b,(uint16_t)(body+25u),0x20) || !word(b,(uint16_t)(body+26u),start)) return false;
 const uint8_t code[]={0xa5,7,0x0a,0x0a,0x0a,0x85,0xb6,0xaa,0xbd,
  (uint8_t)table,(uint8_t)(table>>8),0x64,0xb3,0x0a,0x26,0xb3,
  0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x85,0xb2,0x60};
 for(unsigned k=0;k<sizeof code;k++) if(!eq(b,(uint16_t)(start+k),code[k])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
 switch(c.pc-start) {
 case 0: if(!rd(b,0x2007,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 2: case 3: case 4: case 13: case 16: case 19: case 22:
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  nz(&c,c.a); ++c.pc; n=2; break;
 case 5: if(!wr(b,0x20b6,c.a)) return false; c.pc+=2; n=4; break;
 case 7: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
 case 8: if(!rd(b,(uint16_t)(table+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 11: if(!wr(b,0x20b3,0)) return false; c.pc+=2; n=4; break;
 case 14: case 17: case 20: case 23:
  if(!rd(b,0x20b3,&v)) return false;
  { uint8_t result=(uint8_t)((v<<1)|(c.p&1u));
    c.p=(uint8_t)((c.p&~1u)|(v>>7)); nz(&c,result);
    if(!wr(b,0x20b3,result)) return false; }
  c.pc+=2; n=6; break;
 case 25: if(!wr(b,0x20b2,c.a)) return false; c.pc+=2; n=4; break;
 case 27: {
  uint8_t l,h;
  if(!pop(b,&c,&l) || !pop(b,&c,&h) ||
     (uint16_t)(l|((unsigned)h<<8))!=(uint16_t)(body+27u)) return false;
  c.pc=(uint16_t)(body+28u); n=7; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* $946/$9C9 calls the row decoder above the saved bitmap registers.
 * The decoder's first nested BSR is a separate ownership boundary. */
/* The row decoder copies its two-byte destination address from
 * $20AA to $20B4 under the loaded bitmap's saved BSR frame. */
/* After the first row TII, decode the vertical span. The second
 * transfer and stride helper retain their own ownership boundaries. */
/* The zero vertical-span branch masks both coordinates and returns
 * to the loaded bitmap's row caller. */
bool theron_v1_startup_loaded_row_return(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,bool alternate)
{
 uint8_t lo,hi;
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xdfu ||
    !rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
    !loaded_b920_frame(b,jp,alternate,(uint16_t)(lo|((unsigned)hi<<8)))) return false;
 uint16_t body=jp?0xb92au:0xb9adu, row=jp?0xb8dfu:0xb962u;
 static const uint8_t code[]={0xa5,0xba,0x29,7,0x85,0xba,0xa5,0xbb,0x29,7,0x85,0xbb,0x60};
 if(cpu->pc<row+52u || cpu->pc>row+64u || !word(b,0x2003,body) ||
    !word(b,0x21e0,(uint16_t)(body+29u)) ||
    !eq(b,(uint16_t)(body+28u),0x44) || !eq(b,(uint16_t)(body+29u),0x97)) return false;
 for(unsigned k=0;k<sizeof code;k++) if(!eq(b,(uint16_t)(row+52u+k),code[k])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0;
 switch(c.pc-row-52u) {
 case 0: case 6:
  if(!rd(b,c.pc==row+52u?0x20ba:0x20bb,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 2: case 8: c.a&=7u; nz(&c,c.a); c.pc+=2; n=2; break;
 case 4: case 10:
  if(!wr(b,c.pc==row+56u?0x20ba:0x20bb,c.a)) return false;
  c.pc+=2; n=4; break;
 case 12:
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
    (uint16_t)(lo|((unsigned)hi<<8))!=(uint16_t)(body+29u)) return false;
  c.pc=body+30u; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_startup_loaded_row_suffix(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,bool alternate)
{
 uint8_t lo,hi;
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xdfu ||
    !rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
    !loaded_b920_frame(b,jp,alternate,(uint16_t)(lo|((unsigned)hi<<8)))) return false;
 uint16_t body=jp?0xb92au:0xb9adu, row=jp?0xb8dfu:0xb962u;
 static const uint8_t code[]={0xa5,0xbb,0x4a,0x4a,0x4a,0xa8,0xf0,0x0c,0x44,0xae};
 if(cpu->pc<row+32u || cpu->pc>row+40u || !word(b,0x2003,body) ||
    !word(b,0x21e0,(uint16_t)(body+29u)) ||
    !eq(b,(uint16_t)(body+28u),0x44) || !eq(b,(uint16_t)(body+29u),0x97)) return false;
 for(unsigned k=0;k<sizeof code;k++) if(!eq(b,(uint16_t)(row+32u+k),code[k])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0;
 switch(c.pc-row) {
 case 32: if(!rd(b,0x20bb,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 34: case 35: case 36:
  c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
 case 37: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
 case 38: if(c.p&2u) { c.pc=row+52u; n=4; } else { c.pc+=2; n=2; } break;
 case 40: {
  uint16_t raw=(uint16_t)(row+41u);
  if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
  c.pc=jp?0xb8b7u:0xb93au; n=8; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_startup_loaded_row_tii_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp,bool alternate)
{
 uint8_t lo,hi;
 if(!c || (c->p&0x28u) || c->sp!=0xdfu || !rd(b,0x2001,&lo) ||
    !rd(b,0x2002,&hi) ||
    !loaded_b920_frame(b,jp,alternate,(uint16_t)(lo|((unsigned)hi<<8)))) return false;
 uint16_t body=jp?0xb92au:0xb9adu, row=jp?0xb8dfu:0xb962u;
 static const uint8_t code[]={0x73,0xaa,0x20,0xb4,0x20,2,0};
 if(c->pc!=row+25u || !word(b,0x2003,body) ||
    !word(b,0x21e0,(uint16_t)(body+29u)) ||
    !eq(b,(uint16_t)(body+28u),0x44) || !eq(b,(uint16_t)(body+29u),0x97)) return false;
 for(unsigned k=0;k<sizeof code;k++) if(!eq(b,(uint16_t)(c->pc+k),code[k])) return false;
 return true;
}
bool theron_v1_startup_loaded_row_tii_begin(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio,
    bool jp,bool alternate)
{
 if(!t || t->active || (ratio!=3u && ratio!=12u) ||
    !theron_v1_startup_loaded_row_tii_owns(b,c,jp,alternate)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20aa,.dst=0x20b4,.mode=3,
    .len=2,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned k=0;k<8;k++) t->mpr[k]=b->mpr[k];
 return true;
}

bool theron_v1_startup_loaded_row_prefix(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,bool alternate)
{
 uint8_t lo,hi;
 if(!cpu || !cycles || (cpu->p&0x28u) || !rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
    !loaded_b920_frame(b,jp,alternate,(uint16_t)(lo|((unsigned)hi<<8)))) return false;
 uint16_t body=jp?0xb92au:0xb9adu, row=jp?0xb8dfu:0xb962u;
 uint16_t table=jp?(alternate?0x4847u:0x4844u):0x484au;
 if(!word(b,0x2003,body) || !eq(b,(uint16_t)(body+28u),0x44) ||
    !eq(b,(uint16_t)(body+29u),0x97)) return false;
 bool caller=cpu->pc==body+28u;
 if(caller ? cpu->sp!=0xe1u :
    (cpu->pc<row || cpu->pc>row+20u || cpu->sp!=0xdfu ||
     !word(b,0x21e0,(uint16_t)(body+29u)))) return false;
 const uint8_t code[]={0xa6,0xb6,0xbd,(uint8_t)table,(uint8_t)(table>>8),
  0x85,0xaa,0xbd,(uint8_t)(table+1u),(uint8_t)((table+1u)>>8),0x85,0xab,
  0xa5,0xba,0x4a,0x4a,0x4a,0xa8,0xf0,5,0x44,0xb4,0x88,0xd0,0xfb};
 for(unsigned k=0;k<sizeof code;k++) if(!eq(b,(uint16_t)(row+k),code[k])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0;
 if(caller) {
  uint16_t raw=(uint16_t)(body+29u);
  if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
  c.pc=row; n=8;
 } else switch(c.pc-row) {
 case 0: if(!rd(b,0x20b6,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
 case 2: case 7:
  if(!rd(b,(uint16_t)(table+(c.pc==row+2u?0u:1u)+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 5: case 10:
  if(!wr(b,c.pc==row+5u?0x20aa:0x20ab,c.a)) return false;
  c.pc+=2; n=4; break;
 case 12: if(!rd(b,0x20ba,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 14: case 15: case 16:
  c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
 case 17: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
 case 18: if(c.p&2u) { c.pc=row+25u; n=4; } else { c.pc+=2; n=2; } break;
 case 20: {
  uint16_t raw=(uint16_t)(row+21u);
  if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
  c.pc=jp?0xb8a9u:0xb92cu; n=8; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_startup_loaded_bitmap_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp,bool alternate)
{
 uint8_t lo,hi;
 if(!c || (c->p&0x28u) || c->sp!=0xe1u ||
    !rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
    !loaded_b920_frame(b,jp,alternate,(uint16_t)(lo|((unsigned)hi<<8)))) return false;
 uint16_t body=jp?0xb92au:0xb9adu, tail=jp?0xb985u:0xba08u;
 return word(b,0x2003,body) &&
  ((c->pc>=body && c->pc<=body+25u) ||
   c->pc==tail || c->pc==tail+7u || c->pc==tail+9u);
}
bool theron_v1_startup_loaded_bitmap_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,bool alternate)
{
 if(!cycles || !theron_v1_startup_loaded_bitmap_owns(b,cpu,jp,alternate)) return false;
 uint16_t body=jp?0xb92au:0xb9adu, tail=jp?0xb985u:0xba08u;
 uint16_t child=jp?0xb8c3u:0xb946u, next=jp?(alternate?0x59a6u:0x59a3u):0x59a5u;
 const uint8_t code[]={0x86,0xb7,0x84,0xbb,0xa0,3,0xb1,1,0x85,0xba,
  0xc8,0xb1,1,0xf0,0x4c,0x85,0xb9,0xc8,0xb1,1,0xf0,0x45,
  0x85,0xb8,0xc8,0x20,(uint8_t)child,(uint8_t)(child>>8)};
 const uint8_t restore[]={0x73,jp?0x2c:0x09,0x2f,0xa7,0x20,0x15,0,
  0xa9,6,0x4c,(uint8_t)next,(uint8_t)(next>>8)};
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(body+i),code[i])) return false;
 for(unsigned i=0;i<sizeof restore;i++) if(!eq(b,(uint16_t)(tail+i),restore[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi;
 if(c.pc==tail+7u) { c.a=6; nz(&c,c.a); c.pc+=2; n=2; }
 else if(c.pc==tail+9u) { c.pc=next; n=4; }
 else switch(c.pc-body) {
 case 0: if(!wr(b,0x20b7,c.x)) return false; c.pc+=2; n=4; break;
 case 2: if(!wr(b,0x20bb,c.y)) return false; c.pc+=2; n=4; break;
 case 4: c.y=3; nz(&c,c.y); c.pc+=2; n=2; break;
 case 6: case 11: case 18:
  if(!rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
    !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=7; break;
 case 8: case 15: case 22:
  if(!wr(b,c.pc-body==8u?0x20ba:c.pc-body==15u?0x20b9:0x20b8,c.a)) return false;
  c.pc+=2; n=4; break;
 case 10: case 17: case 24: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
 case 13: case 20:
  if(c.p&2u) { c.pc=tail; n=4; } else { c.pc+=2; n=2; } break;
 case 25:
  if(!push(b,&c,(uint8_t)((body+27u)>>8)) ||
     !push(b,&c,(uint8_t)(body+27u))) return false;
  c.pc=child; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
bool theron_v1_startup_loaded_restore_begin(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio,
    bool jp,bool alternate)
{
 if(!t || t->active || !c || (ratio!=3u && ratio!=12u) ||
    c->pc!=(jp?0xb985u:0xba08u) || !theron_v1_startup_loaded_bitmap_owns(b,c,jp,alternate))
  return false;
 uint16_t src=jp?0x2f2cu:0x2f09u;
 const uint8_t code[]={0x73,(uint8_t)src,0x2f,0xa7,0x20,0x15,0};
 for(unsigned k=0;k<sizeof code;k++) if(!eq(b,(uint16_t)(c->pc+k),code[k])) return false;
 *t=(TheronV1NativeLoadedTia){.src=src,.dst=0x20a7,.mode=3,.len=21,
   .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned k=0;k<8;k++) t->mpr[k]=b->mpr[k];
 return true;
}

bool theron_v1_startup_loaded_b920_begin(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio,
    bool jp,bool alternate)
{
 if(!t || t->active || (ratio!=3u && ratio!=12u) || !c ||
    c->pc!=(jp?0xb920u:0xb9a3u) || !theron_v1_startup_loaded_b920_owns(b,c,jp,alternate))
  return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20a7,.dst=jp?0x2f2c:0x2f09,.mode=3,
    .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned k=0;k<8;k++) t->mpr[k]=b->mpr[k];
 return true;
}
bool theron_v1_startup_loaded_b920_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,bool alternate)
{
 if(!cycles || !theron_v1_startup_loaded_b920_owns(b,cpu,jp,alternate) ||
    cpu->pc!=(jp?0xb927u:0xb9aau)) return false;
 TheronV1ColdCpu c=*cpu;
 uint16_t raw=(uint16_t)(c.pc+2u);
 if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
 c.pc=jp?(alternate?0x5984u:0x5981u):0x5983u; *cpu=c; *cycles=7; return true;
}

bool theron_v1_startup_loaded_4e2c_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,bool alternate)
{
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[5]!=0x70 || b->mpr[7]!=0 || !eq(b,0x4036,jp?0x4a:0x50))
  return false;
 uint16_t base=jp?(alternate?0x4e2fu:0x4e2cu):0x4e31u;
 uint16_t mapper=jp?(alternate?0x4508u:0x4505u):0x450bu;
 const uint8_t code[]={0x85,0x8a,0x86,0x8b,0x8a,0x18,0x69,0x03,
  0x85,0x07,0xa9,0x01,0x20,(uint8_t)mapper,0x45,0xa4,0x8a};
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0x00,0x53,0x40,0x68,0x28,0x60};
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(base+i),code[i])) return false;
 for(unsigned i=0;i<sizeof map;i++) if(!eq(b,(uint16_t)(mapper+i),map[i])) return false;
 uint16_t setup=jp?(alternate?0x48abu:0x48a8u):0x48aeu;
 uint16_t lowmap=jp?(alternate?0x44feu:0x44fbu):0x4501u;
 uint16_t end=jp?(alternate?0x4f11u:0x4f0eu):0x4f13u;
 const uint8_t dispatch[]={0xa4,0x8a,0xd0,0x0a,0x20,(uint8_t)setup,0x48,
  0,0,0,0x48,0x1d,0x80,0x35,0xc0,1,0xd0,0x28,0x20,(uint8_t)setup,
  0x48,1,0,0,0x46,0x1d};
 const uint8_t later[]={0xc0,2,0xd0,8,0xa6,0x8b,0x20,0,0xc1,
  0x4c,(uint8_t)end,0x4f,0xc0,3,0xd0,0x19};
 const uint8_t setupcode[]={0xa9,8,0x20,(uint8_t)lowmap,0x44+(lowmap>=0x4500u),
  0x4c,jp?0x20:0xa3,0xb9};
 const uint8_t lowcode[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
 for(unsigned k=0;k<sizeof dispatch;k++) if(!eq(b,(uint16_t)(base+15u+k),dispatch[k])) return false;
 for(unsigned k=0;k<sizeof later;k++) if(!eq(b,(uint16_t)(base+73u+k),later[k])) return false;
 for(unsigned k=0;k<sizeof setupcode;k++) if(!eq(b,(uint16_t)(setup+k),setupcode[k])) return false;
 for(unsigned k=0;k<sizeof lowcode;k++) if(!eq(b,(uint16_t)(lowmap+k),lowcode[k])) return false;
 const uint8_t frame[]={jp?(alternate?0x24:0x21):0x27,0x46,0x6a,
  jp?0x26:0x39,0xda,jp?(alternate?0x7a:0x77):0x7d,0x45,
  jp?(alternate?0x24:0x21):0x27,0x46,0x6b,
  jp?(alternate?0x57:0x54):0x56,0x5d,jp?0xfc:0x0a,jp?0xcd:0xce,
  jp?(alternate?0x24:0x21):0x27,0x46,0x6a,jp?0x14:0x27,0xcc,
  jp?0x77:0x7d,0x45,jp?(alternate?0x24:0x21):0x27,
  0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
 TheronV1ColdCpu c=*cpu;
 bool in_map=c.pc>=mapper && c.pc<=mapper+9u;
 unsigned off=in_map?c.pc-mapper:0u;
 unsigned extra=in_map?(off==0u || off==9u?0u:off==1u || off==8u?1u:2u):0u;
 bool in_setup=c.pc>=setup && c.pc<=setup+5u;
 bool in_low=c.sp<=0xdfu && c.pc>=lowmap && c.pc<=lowmap+9u;
 unsigned lowoff=in_low?c.pc-lowmap:0u;
 unsigned lowextra=in_low?(lowoff==0u || lowoff==9u?0u:lowoff==1u || lowoff==8u?1u:2u):0u;
 unsigned depth=in_map?2u+extra:in_low?4u+lowextra:in_setup?2u:0u;
 bool post=c.pc>=base+15u && c.pc<=base+114u;
 if(c.sp!=(uint8_t)(0xe3u-depth) ||
    b->mpr[6]!=(in_map?(off>=7u?0x69:0x6a):post || in_setup || in_low?0x69:0x6a)) return false;
 if(in_low || in_setup) {
  if(in_low && !word(b,st(c.sp,lowextra+1u),(uint16_t)(setup+4u))) return false;
  unsigned d=in_low?lowextra+3u:1u;
  if(!word(b,st(c.sp,d),(uint16_t)(base+21u)) &&
     !word(b,st(c.sp,d),(uint16_t)(base+35u))) return false;
 }
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,st(c.sp,depth+i+1u),frame[i])) return false;
 unsigned n=0; uint8_t v,lo,hi;
 if(in_map) {
  if(!word(b,st(c.sp,extra+1u),(uint16_t)(base+14u))) return false;
  switch(off) {
  case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!rd(b,0x2000,&v)) return false;
   unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(c.a^v)&(c.a^a)&0x80u)?0x40u:0u));
   c.a=a; nz(&c,a); c.pc+=2; n=4; break;
  }
  case 5: if(c.a!=0x69 || !theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
  case 9: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
    (uint16_t)(lo|((unsigned)hi<<8))!=(uint16_t)(base+14u)) return false;
   c.pc=base+15u; n=7; break;
  default: return false;
  }
 } else if(in_low) {
  uint8_t v;
  switch(lowoff) {
  case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!rd(b,0x2000,&v)) return false;
   unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(c.a^v)&(c.a^a)&0x80u)?0x40u:0u));
   c.a=a; nz(&c,a); c.pc+=2; n=4; break;
  }
  case 5: if(c.a!=0x70 || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
  case 9:
   if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
      (uint16_t)(lo|((unsigned)hi<<8))!=(uint16_t)(setup+4u)) return false;
   c.pc=setup+5u; n=7; break;
  default: return false;
  }
 } else if(in_setup) {
  switch((uint16_t)(c.pc-setup)) {
  case 0: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
  case 2:
   if(!push(b,&c,(uint8_t)((setup+4u)>>8)) ||
      !push(b,&c,(uint8_t)(setup+4u))) return false;
   c.pc=lowmap; n=7; break;
  case 5: if(b->mpr[5]!=0x70) return false; c.pc=jp?0xb920u:0xb9a3u; n=4; break;
  default: return false;
  }
 } else {
  switch((uint16_t)(c.pc-base)) {
  case 0: if(!wr(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
  case 2: if(!wr(b,0x208b,c.x)) return false; c.pc+=2; n=4; break;
  case 4: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
  case 5: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 6: {
   unsigned sum=(unsigned)c.a+3u+(c.p&1u); uint8_t a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(c.a^3u)&(c.a^a)&0x80u)?0x40u:0u));
   c.a=a; nz(&c,a); c.pc+=2; n=2; break;
  }
  case 8: if(!wr(b,0x2007,c.a)) return false; c.pc+=2; n=4; break;
  case 10: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
  case 12: if(!push(b,&c,(uint8_t)((base+14u)>>8)) ||
    !push(b,&c,(uint8_t)(base+14u))) return false;
   c.pc=mapper; n=7; break;
  case 15: if(!rd(b,0x208a,&c.y)) return false; nz(&c,c.y); c.pc+=2; n=4; break;
  case 17: case 31: case 75: case 87: {
   unsigned off2=(uint16_t)(c.pc-base);
   unsigned dest=off2==17u?29u:off2==31u?73u:off2==75u?85u:114u;
   if(c.p&2u) { c.pc+=2; n=2; } else { c.pc=(uint16_t)(base+dest); n=4; }
   break;
  }
  case 29: case 73: case 85: {
   uint8_t v=c.pc==base+29u?1u:c.pc==base+73u?2u:3u;
   c.p=(uint8_t)((c.p&~1u)|(c.y>=v?1u:0u)); nz(&c,(uint8_t)(c.y-v));
   c.pc+=2; n=2; break;
  }
  case 19: case 33: {
   uint16_t raw=(uint16_t)(c.pc+2u);
   if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
   c.pc=setup; n=7; break;
  }
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

static bool low_4e2c_next_frame(TheronV1SceneColdMappedBus *b);
/* JP selected low-bank bitmap dispatch through the MPR5 mapper. */
bool theron_v1_startup_4e3b_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa4,0x8a,0xd0,0x0a,0x20,0xa8,0x48,
  0x00,0x00,0x00,0x48,0x1d,0x80,0x35,0xc0,0x01,0xd0,0x28,
  0x20,0xa8,0x48,0x01,0x00,0x00,0x46,0x1d};
 static const uint8_t setup[]={0xa9,0x08,0x20,0xfb,0x44,0x4c,0x20,0xb9};
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
 static const uint8_t frame[]={0x21,0x46,0x6a,0x26,0xda,0x77,0x45,0x5c,0xce,
  0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[5]!=0x70 || b->mpr[7]!=0 || !eq(b,0x4036,0x4a)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0x4e3bu+i),code[i])) return false;
 for(unsigned i=0;i<sizeof setup;i++) if(!eq(b,(uint16_t)(0x48a8u+i),setup[i])) return false;
 for(unsigned i=0;i<sizeof map;i++) if(!eq(b,(uint16_t)(0x44fbu+i),map[i])) return false;
 static const uint8_t second[]={0xa9,2,0x20,0x4a,0xba,2,0x14,9,0x1a,0xff};
 static const uint8_t next[]={0x4c,0x0e,0x4f};
 for(unsigned i=0;i<sizeof second;i++) if(!eq(b,(uint16_t)(0x4e55u+i),second[i])) return false;
 for(unsigned i=0;i<sizeof next;i++) if(!eq(b,(uint16_t)(0x4e7eu+i),next[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 bool in_map=c.pc>=0x44fb && c.pc<=0x4504;
 bool in_setup=c.pc>=0x48a8 && c.pc<=0x48ad;
 unsigned off=in_map?c.pc-0x44fbu:0;
 unsigned extra=in_map?(off==0 || off==9?0u:off==1 || off==8?1u:2u):0u;
 unsigned depth=in_map?4u+extra:in_setup?2u:0u;
 bool next_frame=low_4e2c_next_frame(b);
 if(c.sp!=(uint8_t)((next_frame?0xe5u:0xe9u)-depth)) return false;
 if(!next_frame) for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,st(c.sp,depth+i+1u),frame[i]) &&
    !(i==3u && eq(b,st(c.sp,depth+i+1u),0x33))) return false;
 if(in_map || in_setup) {
  if(in_map && !word(b,st(c.sp,extra+1u),0x48ac)) return false;
  unsigned descriptor=in_map?extra+3u:1u;
  if(!word(b,st(c.sp,descriptor),0x4e41) &&
     !word(b,st(c.sp,descriptor),0x4e4f)) return false;
 } else if((c.pc<0x4e3b || c.pc>0x4e4d) &&
           c.pc!=0x4e55 && c.pc!=0x4e57 && c.pc!=0x4e7e) return false;
 if(in_map) {
  if(b->mpr[6]!=0x6a && b->mpr[6]!=0x69) return false;
  switch(off) {
  case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!rd(b,0x2000,&v)) return false;
   unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(c.a^v)&(c.a^a)&0x80u)?0x40u:0u));
   c.a=a; nz(&c,a); c.pc+=2; n=4; break;
  }
  case 5: if(c.a!=0x70 || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
  case 9:
   if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
      (uint16_t)(lo|((unsigned)hi<<8))!=0x48ac) return false;
   c.pc=0x48ad; n=7; break;
  default: return false;
  }
 } else if(in_setup) {
  if(b->mpr[6]!=0x69) return false;
  switch(c.pc) {
  case 0x48a8: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x48aa: if(!push(b,&c,0x48) || !push(b,&c,0xac)) return false;
   c.pc=0x44fb; n=7; break;
  case 0x48ad: if(b->mpr[5]!=0x70) return false; c.pc=0xb920; n=4; break;
  default: return false;
  }
 } else {
  if(b->mpr[6]!=0x69) return false;
  switch(c.pc) {
  case 0x4e3b: if(!rd(b,0x208a,&c.y)) return false; nz(&c,c.y); c.pc+=2; n=4; break;
  case 0x4e3d: c.pc=(c.p&2u)?0x4e3f:0x4e49; n=(c.p&2u)?2:4; break;
  case 0x4e3f: case 0x4e4d: {
   uint16_t raw=(uint16_t)(c.pc+2u);
   if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
   c.pc=0x48a8; n=7; break;
  }
  case 0x4e47: c.pc=0x4e7e; n=4; break;
  case 0x4e55: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x4e57: if(!push(b,&c,0x4e) || !push(b,&c,0x59)) return false;
   c.pc=0xba4a; n=7; break;
  case 0x4e7e: c.pc=0x4f0e; n=4; break;
  case 0x4e49:
   c.p=(uint8_t)((c.p&~1u)|(c.y>=1u?1u:0u));
   nz(&c,(uint8_t)(c.y-1u)); c.pc+=2; n=2; break;
  case 0x4e4b: c.pc=(c.p&2u)?0x4e4d:0x4e75; n=(c.p&2u)?2:4; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

/* The second selected outline calls the same bitmap directly through
 * $4A93. Its outer gateway remains in bank $6A. */
static bool jp_ba_direct_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t frame[]={0x21,0x46,0x6a,0x06,0xdb,0x77,0x45,
  0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,
  0x04,0x42,0x3f,0x40};
 static const uint8_t call[]={0x20,0xdd,0x45,0x93,0x0a};
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
    !eq(b,0x4036,0x4a) || !eq(b,0x4aa3,0x20) ||
    !word(b,0x4aa4,0xba4a)) return false;
 bool second=word(b,0x21edu,0xdb29u);
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,(uint16_t)(0x21ea+i),second && i==3u?0x29u:frame[i])) return false;
 for(unsigned i=0;i<sizeof call;i++)
  if(!eq(b,(uint16_t)((second?0xdb25u:0xdb02u)+i),call[i])) return false;
 return true;
}
/* The two JP startup JSRs carry distinct inline descriptor addresses. */
static bool jp_ba_return(TheronV1SceneColdMappedBus *b,uint16_t addr)
{
 return word(b,addr,0x4e59) || word(b,addr,0x4e6d) || word(b,addr,0x4ea6) ||
    (jp_ba_direct_frame(b) && word(b,addr,0x4aa5));
}

/* The second outline call retains an additional $DAE8 return and
 * the first gateway's fixed trampoline beneath the current gateway. */
static bool low_4e2c_next_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t frame[]={0x21,0x46,0x6a,0xc0,0xd9,0x77,0x45,
  0xe8,0xda,0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,
  0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !eq(b,0x4036,0x4a)) return false;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,(uint16_t)(0x21e6u+i),frame[i])) return false;
 return true;
}
static bool low_4e2c_frame(TheronV1SceneColdMappedBus *b)
{
 if(jp_ba_direct_frame(b)) return true;
 static const uint8_t frame[]={0x21,0x46,0x6a,0x26,0xda,0x77,0x45,0x5c,0xce,
  0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !eq(b,0x4036,0x4a)) return false;
 for(unsigned i=0;i<sizeof frame;i++) if(!eq(b,(uint16_t)(0x21eau+i),frame[i]) &&
  !(i==3u && eq(b,(uint16_t)(0x21eau+i),0x33))) return false;
 return true;
}
/* The sprite caller retains the mapped bank and outline return below the
 * bitmap JSR. The two inline descriptors belong to the same $C100 frame. */
static bool jp_c100_bitmap_frame(TheronV1SceneColdMappedBus *b)
{
 return low_4e2c_frame(b) && b->mpr[5]==0x70 &&
  eq(b,0x21e7,0x70) && word(b,0x21e8,0x4e7d);
}
static bool jp_c100_bitmap_ptr(TheronV1SceneColdMappedBus *b,uint16_t addr)
{
 return jp_c100_bitmap_frame(b) &&
  ((addr==0xc12f && eq(b,0xc12d,0x20) && word(b,0xc12e,0xb920)) ||
   (addr==0xc137 && eq(b,0xc135,0x20) && word(b,0xc136,0xb920)));
}
static bool jp_c100_bitmap_stack(TheronV1SceneColdMappedBus *b)
{
 return (word(b,0x21e5,0xc12f) && jp_c100_bitmap_ptr(b,0xc12f)) ||
        (word(b,0x21e5,0xc137) && jp_c100_bitmap_ptr(b,0xc137));
}
bool theron_v1_startup_jp_c100_bitmap_frame(TheronV1SceneColdMappedBus *b)
{ return jp_c100_bitmap_frame(b); }
uint16_t theron_v1_startup_jp_c100_bitmap_caller(TheronV1SceneColdMappedBus *b)
{
 if(word(b,0x2001,0xc12f) && jp_c100_bitmap_ptr(b,0xc12f)) return 0xc12f;
 if(word(b,0x2001,0xc137) && jp_c100_bitmap_ptr(b,0xc137)) return 0xc137;
 return 0;
}
/* The selected rectangle retains $4EC2 below the bitmap JSR.
 * Its two inline records begin at $4F2D and $4F35. */
static bool jp_shape_direct_frame(TheronV1SceneColdMappedBus *b)
{
 /* Inline PHA/PHY may overwrite the former JSR slot. Once the gateway
  * has decoded it, the saved descriptor and jump target identify it. */
 return word(b,0x21e4,0x4f08) ||
   ((((word(b,0x2003,0xb92a) || word(b,0x2003,0xb90e)) &&
       word(b,0x2001,0x4f08)) || word(b,0x2003,0x4f0e)) &&
    !word(b,0x21e4,0x4ec2) && !word(b,0x21e4,0x4ec9) &&
    !word(b,0x21e4,0x4ed0) && !word(b,0x21e4,0x4edc) &&
    !word(b,0x21e4,0x4ee8) && !word(b,0x21e4,0x4e41) &&
    !word(b,0x21e4,0x4e4f));
}
static bool jp_shape_bitmap_frame(TheronV1SceneColdMappedBus *b)
{
 return low_4e2c_next_frame(b) &&
  (word(b,0x21e4,0x4ec2) || word(b,0x21e4,0x4ec9) ||
   word(b,0x21e4,0x4ed0) || word(b,0x21e4,0x4edc) ||
   word(b,0x21e4,0x4ee8) || jp_shape_direct_frame(b));
}
bool theron_v1_startup_jp_shape_frame(TheronV1SceneColdMappedBus *b)
{ return jp_shape_bitmap_frame(b); }
bool theron_v1_startup_jp_shape_direct_frame(TheronV1SceneColdMappedBus *b)
{ return jp_shape_bitmap_frame(b) && jp_shape_direct_frame(b); }

static uint16_t jp_shape_bitmap_ptr(TheronV1SceneColdMappedBus *b)
{
 if(!jp_shape_bitmap_frame(b)) return 0;
 if(word(b,0x2001,0x4f2d)) return 0x4f2d;
 if(word(b,0x2001,0x4f35)) return 0x4f35;
 if(word(b,0x2001,0x4f08)) return 0x4f08;
 return 0;
}
static bool jp_shape_bitmap_call(TheronV1SceneColdMappedBus *b)
{
 return jp_shape_bitmap_frame(b) &&
  (word(b,0x21e2,0x4f2d) || word(b,0x21e2,0x4f35) ||
   word(b,0x21e2,0x4f08) || theron_v1_startup_jp_shape_direct_frame(b));
}
/* $48FC calls $48A8 directly from the low-JP command. The bitmap
 * descriptor and saved X sit above the enclosing $4621 mapper frame. */
bool theron_v1_startup_low_jp_48_bitmap_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 static const uint8_t setup[]={0xa9,8,0x20,0xfb,0x44,0x4c,0x20,0xb9};
 if(!b || !b->bound) return false;
 for(unsigned i=0;i<sizeof outer;i++)
  if(!eq(b,(uint16_t)(0x21efu+i),outer[i])) return false;
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  word(b,0x21ea,0x4621) && eq(b,0x21ec,0x6a) &&
  word(b,0x21ed,0xdb84) &&
  eq(b,0x48fc,0x20) && word(b,0x48fd,0x48a8) &&
  eq(b,0x48a8,setup[0]) && eq(b,0x48a9,setup[1]) &&
  /* The helper may reuse the JSR slot, but never the outer frame. */
  eq(b,0x48aa,setup[2]) && eq(b,0x48ab,setup[3]) &&
  eq(b,0x48ac,setup[4]) && eq(b,0x48ad,setup[5]) &&
  eq(b,0x48ae,setup[6]) && eq(b,0x48af,setup[7]);
}
static bool live_jp_b920_frame(TheronV1SceneColdMappedBus *b)
{
 uint8_t anchor=0;
 return theron_v1_selected_bitmap_glyph_frame(b,true,&anchor) && anchor==0xcau;
}
bool theron_v1_startup_b920_owns(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && !(c->p&0x28u) && b && b->mpr[5]==0x70 &&
  (c->pc==0xb920 || c->pc==0xb927) &&
  ((theron_v1_startup_low_jp_48_bitmap_frame(b) && c->sp==0xe6u && word(b,0x21e7,0x48fe)) ||
   (live_jp_b920_frame(b) && c->sp==0xcau &&
     (word(b,0x21cb,0xda3a) || word(b,0x21cb,0xda42))) ||
   (jp_shape_bitmap_call(b) && (c->sp==0xe1 ||
     (c->sp==0xe3 && theron_v1_startup_jp_shape_direct_frame(b)))) ||
   (low_4e2c_next_frame(b) && c->sp==0xe3 &&
    (word(b,0x21e4,0x4e41) || word(b,0x21e4,0x4e4f))) ||
   (low_4e2c_frame(b) && (c->sp==0xe7)) || (low_4e2c_frame(b) && c->sp==0xe4 && jp_c100_bitmap_stack(b)));
}
bool theron_v1_startup_b920_begin(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 static const uint8_t code[]={0x73,0xa7,0x20,0x2c,0x2f,0x15,0,0x20,0x81,0x59};
 if(!t || t->active || (ratio!=3 && ratio!=12) ||
    !theron_v1_startup_b920_owns(b,c) || c->pc!=0xb920) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xb920u+i),code[i])) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20a7,.dst=0x2f2c,.mode=3,
    .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
bool theron_v1_startup_b920_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !theron_v1_startup_b920_owns(b,cpu) || cpu->pc!=0xb927 ||
    !eq(b,0xb927,0x20) || !eq(b,0xb928,0x81) || !eq(b,0xb929,0x59)) return false;
 TheronV1ColdCpu c=*cpu;
 if(!push(b,&c,0xb9) || !push(b,&c,0x29)) return false;
 c.pc=0x5981; *cpu=c; *cycles=7; return true;
}
bool theron_v1_startup_b920_inline_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(b && b->bound && c && !(c->p&0x28u) &&
    c->pc>=0x5981 && c->pc<=0x59a0 && theron_v1_startup_low_jp_48_bitmap_frame(b)) {
  unsigned off=c->pc-0x5981u;
  uint8_t expected=off==0?0xe4u:off==1?0xe5u:off<=14u?0xe6u:
      off<=17u?0xe7u:off<=20u?0xe8u:off==21u?0xe7u:0xe6u;
  return c->sp==expected && (off!=0 || word(b,0x21e5,0xb929)) &&
   (off!=1 || eq(b,0x21e6,0xb9)) &&
   (off>=12u ? word(b,0x2003,0xb92a) : true) &&
   (off>=20u ? word(b,0x2001,0x48fe) : true);
 }
 if(b && b->bound && c && !(c->p&0x28u) && b->mpr[5]==0x70 &&
    c->pc>=0x5981 && c->pc<=0x59a0 && live_jp_b920_frame(b)) {
  unsigned off=c->pc-0x5981u;
  uint8_t expected=off==0?0xc8u:off==1?0xc9u:off<=14u?0xcau:
      off<=17u?0xcbu:off<=20u?0xccu:off==21u?0xcbu:0xcau;
  return c->sp==expected &&
      (off!=0 || word(b,0x21c9,0xb929)) &&
      (off!=1 || eq(b,0x21ca,0xb9)) &&
      (off<12u || word(b,0x2003,0xb92a)) &&
      (off<20u || word(b,0x2001,0xda3a) || word(b,0x2001,0xda42));
 }
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 || !eq(b,0x4036,0x4a) ||
    (!low_4e2c_frame(b) && !low_4e2c_next_frame(b)) ||
    c->pc<0x5981 || c->pc>0x59a0) return false;
 unsigned off=c->pc-0x5981u;
 uint8_t expected=off==0?0xe5u:off==1?0xe6u:off<=14u?0xe7u:
    off<=17u?0xe8u:off<=20u?0xe9u:off==21u?0xe8u:0xe7u;
 bool sprite=jp_c100_bitmap_frame(b);
 bool shape=jp_shape_bitmap_frame(b);
 bool next=low_4e2c_next_frame(b);
 unsigned shift=shape?(theron_v1_startup_jp_shape_direct_frame(b)?4u:6u):next?4u:sprite?3u:0u;
 if(c->sp!=(uint8_t)(expected-shift)) return false;
 if(off==0 && !word(b,(uint16_t)(0x21e6u-shift),0xb929)) return false;
 if(off==1 && !eq(b,(uint16_t)(0x21e7u-shift),0xb9)) return false;
 if(off<=12u && shape && !jp_shape_bitmap_call(b)) return false;
 if(off<=20u && (shape ? false : sprite ? !jp_c100_bitmap_stack(b) :
    (!word(b,(uint16_t)(0x21e8u-shift),0x4e41) &&
     !word(b,(uint16_t)(0x21e8u-shift),0x4e4f)))) return false;
 if(off>=20u && (shape ? !jp_shape_bitmap_ptr(b) : sprite ? !(word(b,0x2001,0xc12f) || word(b,0x2001,0xc137)) :
    (!word(b,0x2001,0x4e41) && !word(b,0x2001,0x4e4f)))) return false;
 if(off>=12u && !word(b,0x2003,0xb92a)) return false;
 return true;
}
bool theron_v1_startup_b920_inline_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 if(!cycles || !theron_v1_startup_b920_inline_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0x5981u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi;
 switch(c.pc-0x5981u) {
 case 0: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
 case 1: if(!pop(b,&c,&c.y)) return false; nz(&c,c.y); ++c.pc; n=4; break;
 case 2: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
 case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2:4; break;
 case 5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
 case 6: if(!wr(b,0x2003,c.x)) return false; c.pc+=2; n=4; break;
 case 8: if(!wr(b,0x2004,c.y)) return false; c.pc+=2; n=4; break;
 case 10: case 12:
  if(!rd(b,(uint16_t)(c.pc==0x598b?0x2001u:0x2002u),
      c.pc==0x598b?&c.x:&c.y)) return false;
  nz(&c,c.pc==0x598b?c.x:c.y); c.pc+=2; n=4; break;
 case 14: case 17:
  if(!pop(b,&c,&c.a)) return false;
  nz(&c,c.a); ++c.pc; n=4; break;
 case 15: case 18:
  if(!wr(b,c.pc==0x5990?0x2001:0x2002,c.a)) return false;
  c.pc+=2; n=4; break;
 case 20: case 21:
  if(!push(b,&c,c.pc==0x5995?c.y:c.x)) return false;
  ++c.pc; n=3; break;
 case 22: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
 case 24: case 28:
  if(!rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
     !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=7; break;
 case 26: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
 case 27: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
 case 30: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
 case 31:
  if(!rd(b,0x2003,&lo) || !rd(b,0x2004,&hi) ||
     (lo|((unsigned)hi<<8))!=0xb92a) return false;
  c.pc=0xb92a; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_startup_b92a_owns(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && !(c->p&0x28u) && (low_4e2c_frame(b) || jp_shape_bitmap_frame(b) || theron_v1_startup_low_jp_48_bitmap_frame(b)) && b->mpr[5]==0x70 &&
  c->pc>=0xb92a && c->pc<=0xb943 && word(b,0x2003,0xb92a) &&
  ((theron_v1_startup_low_jp_48_bitmap_frame(b) && c->sp==0xe6u && word(b,0x2001,0x48fe)) ||
   ((c->sp==0xe1 || (c->sp==0xe3 && theron_v1_startup_jp_shape_direct_frame(b))) &&
    jp_shape_bitmap_frame(b) && jp_shape_bitmap_ptr(b)) ||
   (c->sp==0xe7 && (word(b,0x2001,0x4e41) || word(b,0x2001,0x4e4f))) ||
   (c->sp==0xe4 && ((word(b,0x2001,0xc12f) && jp_c100_bitmap_ptr(b,0xc12f)) ||
    (word(b,0x2001,0xc137) && jp_c100_bitmap_ptr(b,0xc137)))));
}
bool theron_v1_startup_b92a_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x86,0xb7,0x84,0xbb,0xa0,3,0xb1,1,0x85,0xba,
  0xc8,0xb1,1,0xf0,0x4c,0x85,0xb9,0xc8,0xb1,1,0xf0,0x45,
  0x85,0xb8,0xc8,0x20,0xc3,0xb8};
 if(!cycles || !theron_v1_startup_b92a_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xb92au+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi;
 switch(c.pc-0xb92au) {
 case 0: if(!wr(b,0x20b7,c.x)) return false; c.pc+=2; n=4; break;
 case 2: if(!wr(b,0x20bb,c.y)) return false; c.pc+=2; n=4; break;
 case 4: c.y=3; nz(&c,c.y); c.pc+=2; n=2; break;
 case 6: case 11: case 18:
  if(!rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
     !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=7; break;
 case 8: case 15: case 22:
  if(!wr(b,(uint16_t)(0x2000u|code[c.pc-0xb92au+1u]),c.a)) return false;
  c.pc+=2; n=4; break;
 case 10: case 17: case 24: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
 case 13: case 20:
  if(c.p&2u) { c.pc=0xb985; n=4; } else { c.pc+=2; n=2; } break;
 case 25:
  if(!push(b,&c,0xb9) || !push(b,&c,0x45)) return false;
  c.pc=0xb8c3; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The second outline's inline dispatch consumes the $4EAB word.
 * The live $DAB5 caller remains immediately above the far frame
 * at $21E6. */
/* A second BSR to the same outline retains its own return word. */
static bool us_outline_descriptor_frame(TheronV1SceneColdMappedBus *b)
{
 return word(b,0x21e4,0x4ec7) || word(b,0x21e4,0x4ece) ||
        word(b,0x21e4,0x4ed5);
}
static bool us_outline_far_frame(TheronV1SceneColdMappedBus *b,uint16_t addr)
{
 static const uint8_t bat[]={0x27,0x46,0x6a,0xd3,0xd9,0x7d,0x45,0xfb,0xda,
  0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 for(unsigned i=0;i<sizeof bat;i++)
  if(!eq(b,(uint16_t)(addr+i),bat[i])) return false;
 return true;
}
/* The combined outline calls the same bitmap twice with a BSR
 * frame, then falls through without that frame. Stack bytes remain
 * available after the inline helper pops the return word. */
static bool us_outline_bitmap_frame(TheronV1SceneColdMappedBus *b)
{
 return us_outline_far_frame(b,0x21e6) &&
   (us_outline_descriptor_frame(b) || word(b,0x21e4,0x4ee1) ||
    word(b,0x21e4,0x4eed) || word(b,0x21e4,0x4f0d) || word(b,0x2001,0x4f0d) || word(b,0x2003,0x4f13));
}
unsigned theron_v1_startup_4e44_outline_shift(TheronV1SceneColdMappedBus *b)
{
 return (word(b,0x21e4,0x4f0d) || word(b,0x2001,0x4f0d) || word(b,0x2003,0x4f13)) &&
        !word(b,0x21e4,0x4ee1) && !word(b,0x21e4,0x4eed) ? 4u : 2u;
}
static bool us_outline_inline_ptr(TheronV1SceneColdMappedBus *b,uint16_t addr)
{
 return word(b,addr,0x4f32) || word(b,addr,0x4f3a) || word(b,addr,0x4f0d);
}
static bool low_4e31_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
 const uint8_t frame[]={0x27,0x46,0x6a,0x39,0xda,0x7d,0x45,0x6f,0xce,
  0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 if(sp==(uint8_t)(0xe5u-off)) {
  return us_outline_far_frame(b,st(sp,off+1u));
 }
 if(sp!=(uint8_t)(0xe9u-off)) return false;
 for(unsigned i=0;i<sizeof frame;i++) {
  if(i==3u && eq(b,st(sp,off+i+1u),0x46u) && eq(b,0x4036,0x50)) continue;
  if(!eq(b,st(sp,off+i+1u),frame[i])) return false;
 }
 return true;
}
static bool extent_4e31_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned extra)
{
 static const uint8_t frame[]={0x27,0x46,0x6a,0xd3,0xd9,0x7d,0x45,0xfb,
  0xda,0x7d,0x45,0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
 if(sp!=(uint8_t)(0xe7u-extra)) return false;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,(uint16_t)(0x21e8u+i),frame[i])) return false;
 return true;
}
/* Both extent bitmap calls share the same mapper and inline helper.
 * The second BSR at $4EEC leaves $4EED above the enclosing frame. */
static bool extent_bitmap_bsr_frame(TheronV1SceneColdMappedBus *b)
{
 return word(b,0x21e6,0x4ee1) ||
    (word(b,0x21e6,0x4eed) && eq(b,0x4eec,0x44) && eq(b,0x4eed,0x11));
}

/* After the $4EEC BSR returns to $4EEE, the second extent
 * falls through $4EFF. Only the $4F0B JSR remains on the stack. */
static bool extent_bitmap_direct_frame(TheronV1SceneColdMappedBus *b)
{
 return extent_4e31_frame(b,0xe7,0) && word(b,0x21e6,0x4f0d) &&
  eq(b,0x4eec,0x44) && eq(b,0x4eed,0x11) &&
  eq(b,0x4eee,0xad) && word(b,0x4eef,0x2d89) &&
  eq(b,0x4f0b,0x20) && word(b,0x4f0c,0x48ae);
}

static bool startup_4e31_impl(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool extent)
{
 static const uint8_t code[]={0x85,0x8a,0x86,0x8b,0x8a,0x18,0x69,0x03,
  0x85,0x07,0xa9,0x01,0x20,0x0b,0x45,0xa4,0x8a,0xd0,0x0a,0x20,0xae,0x48};
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0x00,0x53,0x40,0x68,0x28,0x60};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[5]!=0x70 || b->mpr[7]!=0 || !eq(b,0x4036,0x50)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0x4e31u+i),code[i])) return false;
 for(unsigned i=0;i<sizeof map;i++) if(!eq(b,(uint16_t)(0x450bu+i),map[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 bool in_map=c.pc>=0x450bu && c.pc<=0x4514u;
 unsigned extra=in_map ? (c.pc==0x450cu || c.pc==0x4513u ? 1u :
     c.pc>=0x450du && c.pc<=0x4512u ? 2u : 0u) : 0u;
 if(extent) {
  if(!extent_4e31_frame(b,c.sp,in_map?2u+extra:0u)) return false;
  if(in_map && !word(b,st(c.sp,extra+1u),0x4e3f)) return false;
  if(c.pc>=0x4e4eu && c.pc<=0x4e88u) {
   static const uint8_t one[]={0xc0,1,0xd0,0x28};
   static const uint8_t next[]={0xc0,2,0xd0,8,0xa6,0x8b,0x20,0,0xc1,
    0x4c,0x13,0x4f,0xc0,3,0xd0,0x19};
   for(unsigned i=0;i<sizeof one;i++) if(!eq(b,(uint16_t)(0x4e4eu+i),one[i])) return false;
   for(unsigned i=0;i<sizeof next;i++) if(!eq(b,(uint16_t)(0x4e7au+i),next[i])) return false;
  }
 } else if(!low_4e31_frame(b,c.sp,in_map?2u+extra:0u)) return false;
 if(in_map) {
  if(!word(b,st(c.sp,extra+1u),0x4e3fu) ||
     (b->mpr[6]!=0x6a && b->mpr[6]!=0x69)) return false;
  unsigned off=c.pc-0x450bu;
  switch(off) {
  case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!rd(b,0x2000,&v)) return false;
   unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(c.a^v)&(c.a^a)&0x80u)?0x40u:0u));
   c.a=a; nz(&c,a); c.pc+=2; n=4; break;
  }
  case 5: if(c.a!=0x69 || !theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
  case 9: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
    (uint16_t)(lo|((unsigned)hi<<8))!=0x4e3f) return false;
   c.pc=0x4e40; n=7; break;
  default: return false;
  }
 } else {
  if(b->mpr[6]!=0x6a && b->mpr[6]!=0x69) return false;
  switch(c.pc) {
  case 0x4e31: if(!wr(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
  case 0x4e33: if(!wr(b,0x208b,c.x)) return false; c.pc+=2; n=4; break;
  case 0x4e35: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
  case 0x4e36: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x4e37: {
   unsigned sum=(unsigned)c.a+3u+(c.p&1u); uint8_t a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(c.a^3u)&(c.a^a)&0x80u)?0x40u:0u));
   c.a=a; nz(&c,a); c.pc+=2; n=2; break;
  }
  case 0x4e39: if(!wr(b,0x2007,c.a)) return false; c.pc+=2; n=4; break;
  case 0x4e3b: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x4e3d: if(!push(b,&c,0x4e) || !push(b,&c,0x3f)) return false;
   c.pc=0x450b; n=7; break;
  case 0x4e40: if(!rd(b,0x208a,&c.y)) return false; nz(&c,c.y); c.pc+=2; n=4; break;
  case 0x4e42: c.pc=(c.p&2u)?0x4e44:0x4e4e; n=(c.p&2u)?2:4; break;
  case 0x4e4e: case 0x4e7a: case 0x4e86: {
   if(!extent) return false;
   uint8_t limit=c.pc==0x4e4e?1u:c.pc==0x4e7a?2u:3u;
   c.p=(uint8_t)((c.p&~1u)|(c.y>=limit?1u:0u));
   nz(&c,(uint8_t)(c.y-limit)); c.pc+=2; n=2; break;
  }
  case 0x4e50: case 0x4e7c: case 0x4e88: {
   if(!extent) return false;
   uint16_t dest=c.pc==0x4e50?0x4e7au:c.pc==0x4e7c?0x4e86u:0x4ea3u;
   if(c.p&2u) { c.pc+=2; n=2; } else { c.pc=dest; n=4; } break;
  }
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_startup_4e31_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{ return startup_4e31_impl(b,cpu,cycles,false); }
bool theron_v1_extent_4e31_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{ return startup_4e31_impl(b,cpu,cycles,true); }

/* The two selected $4E31 branches call $48AE with a live $4E return.
 * $4501 maps MPR5, then $48B3 jumps into the bitmap source. */
bool theron_v1_startup_4e44_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t call[]={0x20,0xae,0x48}, branch[]={0xc0,1,0xd0,0x28};
 static const uint8_t setup[]={0xa9,8,0x20,0x01,0x45,0x4c,0xa3,0xb9};
 static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !eq(b,0x4036,0x50)) return false;
 for(unsigned i=0;i<sizeof call;i++)
  if(!eq(b,(uint16_t)(0x4e44u+i),call[i]) ||
     !eq(b,(uint16_t)(0x4e52u+i),call[i])) return false;
 for(unsigned i=0;i<sizeof branch;i++)
  if(!eq(b,(uint16_t)(0x4e4eu+i),branch[i])) return false;
 for(unsigned i=0;i<sizeof setup;i++)
  if(!eq(b,(uint16_t)(0x48aeu+i),setup[i])) return false;
 for(unsigned i=0;i<sizeof mapper;i++)
  if(!eq(b,(uint16_t)(0x4501u+i),mapper[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi,v;
 bool map=c.pc>=0x4501u && c.pc<=0x450au;
 unsigned extra=0;
 if(map) {
  unsigned off=c.pc-0x4501u;
  extra=off==0?0u:off==1?1u:off==8?1u:off==9?0u:2u;
 }
 if(c.pc==0x4e44 || c.pc==0x4e4e || c.pc==0x4e50 || c.pc==0x4e52) {
  if(!low_4e31_frame(b,c.sp,0)) return false;
 } else {
  unsigned off=map?extra:0u;
  if(!low_4e31_frame(b,c.sp,off+(map?4u:2u))) return false;
  uint16_t raw;
  if(word(b,st(c.sp,off+(map?3u:1u)),0x4e46)) raw=0x4e46;
  else if(word(b,st(c.sp,off+(map?3u:1u)),0x4e54)) raw=0x4e54;
  else return false;
  (void)raw;
  if(map && !word(b,st(c.sp,extra+1u),0x48b2)) return false;
 }
 switch(c.pc) {
 case 0x4e44: case 0x4e52: {
  uint16_t raw=(uint16_t)(c.pc+2u);
  if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
  c.pc=0x48ae; n=7; break;
 }
 case 0x4e4e:
  c.p=(uint8_t)((c.p&~1u)|(c.y>=1u?1u:0u));
  nz(&c,(uint8_t)(c.y-1u)); c.pc+=2; n=2; break;
 case 0x4e50: c.pc=(c.p&2u)?0x4e52:0x4e7a; n=(c.p&2u)?2:4; break;
 case 0x48ae: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x48b0:
  if(!push(b,&c,0x48) || !push(b,&c,0xb2)) return false;
  c.pc=0x4501; n=7; break;
 case 0x48b3:
  if(!rd(b,0x2000,&v) || b->mpr[5]!=(uint8_t)(v+8u)) return false;
  c.pc=0xb9a3; n=4; break;
 case 0x4501:
  if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false;
  ++c.pc; n=3; break;
 case 0x4502: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 0x4503: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x4504: {
  if(!rd(b,0x2000,&v)) return false;
  unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(c.a^v)&(c.a^a)&0x80u)?0x40u:0u));
  c.a=a; nz(&c,a); c.pc+=2; n=4; break;
 }
 case 0x4506:
  if(!rd(b,0x2000,&v) || c.a!=(uint8_t)(v+8u) ||
     !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
  c.pc+=2; n=5; break;
 case 0x4508: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
 case 0x4509: if(!pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
 case 0x450a:
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
     (uint16_t)(lo|((unsigned)hi<<8))!=0x48b2) return false;
  c.pc=0x48b3; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* $C100 calls the bitmap directly, leaving its inline descriptor above
 * the saved MPR5 and the US $4E82 return. */
static bool us_c100_frame(TheronV1SceneColdMappedBus *b)
{
 return low_4e31_frame(b,0xe9,0) && b->mpr[5]==0x70 &&
  eq(b,0x21e7,0x70) && word(b,0x21e8,0x4e82);
}
bool theron_v1_startup_us_c100_outer(TheronV1SceneColdMappedBus *b)
{
 return us_c100_frame(b);
}
static bool us_c100_ptr(TheronV1SceneColdMappedBus *b,uint16_t p)
{
 return us_c100_frame(b) &&
  ((p==0xc12f && eq(b,0xc12d,0x20) && word(b,0xc12e,0xb9a3)) ||
   (p==0xc137 && eq(b,0xc135,0x20) && word(b,0xc136,0xb9a3)));
}
static bool us_c100_stack(TheronV1SceneColdMappedBus *b)
{
 return (word(b,0x21e5,0xc12f) && us_c100_ptr(b,0xc12f)) ||
        (word(b,0x21e5,0xc137) && us_c100_ptr(b,0xc137));
}

/* $48AE's bitmap tail is entered from an inline descriptor at $4E44
 * or $4E52. The MPR6 mapping and outer gateway differ from the usual
 * selected bitmap caller. */
bool theron_v1_startup_4e44_bitmap_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 || !eq(b,0x4036,0x50)) return false;
 if((c->pc==0xb9a3 || c->pc==0xb9aa) && b->mpr[3]==0x74 &&
    b->mpr[4]==0x79 && c->sp==0xe3 && extent_4e31_frame(b,0xe7,0) &&
    (word(b,0x21e4,0x4f32) || word(b,0x21e4,0x4f3a)) &&
    (word(b,0x21e6,0x4ec7) || word(b,0x21e6,0x4ece) ||
     word(b,0x21e6,0x4ed5))) return true;
 /* The fallthrough pass has only the $4F0D return above the extent. */
 if((c->pc==0xb9a3 || c->pc==0xb9aa) && b->mpr[3]==0x74 &&
    b->mpr[4]==0x79 && c->sp==0xe5 && extent_bitmap_direct_frame(b)) return true;
 /* The extent command's mapper returns through $4F0D with
  * the $4EE1 BSR frame still below it. The bitmap is the same TIA. */
 if((c->pc==0xb9a3 || c->pc==0xb9aa) && b->mpr[3]==0x74 &&
    b->mpr[4]==0x79 && c->sp==0xe3 && extent_4e31_frame(b,0xe7,0) &&
    word(b,0x21e4,0x4f0d) && extent_bitmap_bsr_frame(b) &&
    eq(b,0x4f0b,0x20) && word(b,0x4f0c,0x48ae)) return true;
 if((c->pc==0xb9a3 || c->pc==0xb9aa) && us_outline_bitmap_frame(b)) {
  unsigned extra=theron_v1_startup_4e44_outline_shift(b)-2u;
  return c->sp==0xe1u+extra && us_outline_inline_ptr(b,(uint16_t)(0x21e2u+extra));
 }
 if(!low_4e31_frame(b,0xe9,0)) return false;
 bool first=word(b,0x21e8,0x4e46), second=word(b,0x21e8,0x4e54);
 bool sprite=us_c100_stack(b);
 if(!first && !second && !sprite) return false;
 if(c->pc==0xb9a3 || c->pc==0xb9aa) return c->sp==(sprite?0xe4:0xe7);
 return false;
}
bool theron_v1_startup_4e44_bitmap_begin(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 static const uint8_t code[]={0x73,0xa7,0x20,0x09,0x2f,0x15,0,0x20,0x83,0x59};
 if(!t || t->active || (ratio!=3 && ratio!=12) ||
    !theron_v1_startup_4e44_bitmap_owns(b,c) || c->pc!=0xb9a3) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0xb9a3u+i),code[i])) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20a7,.dst=0x2f09,.mode=3,
    .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
bool theron_v1_startup_4e44_bitmap_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *c,unsigned *cycles)
{
 if(!cycles || !theron_v1_startup_4e44_bitmap_owns(b,c) || c->pc!=0xb9aa ||
    !eq(b,0xb9aa,0x20) || !eq(b,0xb9ab,0x83) || !eq(b,0xb9ac,0x59)) return false;
 TheronV1ColdCpu next=*c;
 if(!push(b,&next,0xb9) || !push(b,&next,0xac)) return false;
 next.pc=0x5983; *c=next; *cycles=7; return true;
}

/* The second US polygon is described at $4E72. Only the authenticated
 * five-byte descriptor is accepted as an additional selected caller. */
static bool us_selected_descriptor(TheronV1SceneColdMappedBus *b)
{
 if(word(b,0x2001,0x4e5e)) return true;
 static const uint8_t bytes[]={0x16,0x28,0x09,0x1a,0xff};
 if(!word(b,0x2001,0x4e72)) return false;
 for(unsigned i=0;i<sizeof bytes;i++)
  if(!eq(b,(uint16_t)(0x4e73u+i),bytes[i])) return false;
 return true;
}

/* The bitmap's inline helper consumes the JSR at $B9AA and the
 * $4E44/$4E52 descriptor return. The selected gateway remains below it. */
bool theron_v1_startup_4e44_inline_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 || !eq(b,0x4036,0x50)) return false;
 unsigned off=(unsigned)(c->pc-0x5983u);
 uint8_t expected;
 switch(off) {
 case 0: expected=0xe5; break;
 case 1: expected=0xe6; break;
 case 2: case 3: case 5: case 6: case 8: case 10: case 12: case 14:
  expected=0xe7; break;
 case 15: case 17: case 21: expected=0xe8; break;
 case 18: case 20: expected=0xe9; break;
 case 22: case 24: case 26: case 27: case 28: case 30: case 31:
  expected=0xe7; break;
 default: return false;
 }
 if(b->mpr[3]==0x74 && b->mpr[4]==0x79 &&
    extent_4e31_frame(b,0xe7,0) && eq(b,0x4eec,0x44) &&
    eq(b,0x4eed,0x11) && eq(b,0x4f0b,0x20) &&
    word(b,0x4f0c,0x48ae) &&
    c->sp==(uint8_t)(expected-2u) &&
    (off<21u ? word(b,0x21e6,0x4f0d) : word(b,0x2001,0x4f0d))) {
  if(c->sp!=(uint8_t)(expected-2u)) return false;
  if(off==0 && !word(b,0x21e4,0xb9ac)) return false;
  if(off==1 && !eq(b,0x21e5,0xb9)) return false;
  if(off>=2u && off<=14u && !word(b,0x21e6,0x4f0d)) return false;
  if(off>=14u && off<=18u && !word(b,0x2003,0xb9ad)) return false;
  if(off>=20u && (!word(b,0x2003,0xb9ad) || !word(b,0x2001,0x4f0d))) return false;
  return true;
 }
 /* The extent command's bitmap uses $4F0D as its inline descriptor.
  * The $4EE1 BSR frame remains below the mapper return. */
 if(b->mpr[3]==0x74 && b->mpr[4]==0x79 && extent_4e31_frame(b,0xe7,0) &&
    extent_bitmap_bsr_frame(b) && eq(b,0x4f0b,0x20) && word(b,0x4f0c,0x48ae)) {
  if(c->sp!=(uint8_t)(expected-4u)) return false;
  if(off==0 && !word(b,0x21e2,0xb9ac)) return false;
  if(off==1 && !eq(b,0x21e3,0xb9)) return false;
  if(off>=2u && off<=14u && !word(b,0x21e4,0x4f0d)) return false;
  if(off>=14u && off<=18u && !word(b,0x2003,0xb9ad)) return false;
  if(off>=20u && (!word(b,0x2003,0xb9ad) || !word(b,0x2001,0x4f0d))) return false;
  return true;
 }
 /* The setup's inline bitmap uses the $4F32/$4F3A return as
  * its descriptor pointer, above the unchanged extent frame. */
 if(b->mpr[3]==0x74 && b->mpr[4]==0x79 && extent_4e31_frame(b,0xe7,0) &&
    (word(b,0x21e6,0x4ec7) || word(b,0x21e6,0x4ece) ||
     word(b,0x21e6,0x4ed5))) {
  if(c->sp!=(uint8_t)(expected-4u)) return false;
  if(off==0 && !word(b,0x21e2,0xb9ac)) return false;
  if(off==1 && !eq(b,0x21e3,0xb9)) return false;
  if(off>=2u && off<=14u &&
     !(word(b,0x21e4,0x4f32) || word(b,0x21e4,0x4f3a))) return false;
  if(off>=14u && off<=18u && !word(b,0x2003,0xb9ad)) return false;
  if(off>=20u && (!word(b,0x2003,0xb9ad) ||
     !(word(b,0x2001,0x4f32) || word(b,0x2001,0x4f3a)))) return false;
  return true;
 }
 /* The $4E31 extent calls $5983 with the $4EAB frame below
  * the inline return. The outer $4627 frame is unchanged. */
 if(extent_4e31_frame(b,0xe7,0)) {
  if(c->sp!=(uint8_t)(expected-2u)) return false;
  if(off==0 && !word(b,0x21e4,0xbad8)) return false;
  if(off==1 && !eq(b,0x21e5,0xba)) return false;
  if(off<=14u && !word(b,0x21e6,0x4eab)) return false;
  if(off>=10u && off<=18u && !word(b,0x2003,0xbad9)) return false;
  if(off>=20u && (!word(b,0x2001,0x4eab) || !word(b,0x2003,0xbad9))) return false;
  return true;
 }
 /* The second descriptor of the $4F38 outline has its own inline
  * return above the saved $4EC7 frame. */
 if(us_outline_bitmap_frame(b)) {
  unsigned extra=theron_v1_startup_4e44_outline_shift(b)-2u;
  if(c->sp!=(uint8_t)(expected-6u+extra)) return false;
  if(off==0 && !word(b,(uint16_t)(0x21e0u+extra),0xb9ac)) return false;
  if(off==1 && !eq(b,(uint16_t)(0x21e1u+extra),0xb9)) return false;
  if(off<=14u && !us_outline_inline_ptr(b,(uint16_t)(0x21e2u+extra))) return false;
  if(off==17u && !eq(b,(uint16_t)(0x21e3u+extra),0x4f)) return false;
  if(off>=10u && off<=18u &&
     !(word(b,0x2003,0xb9ad) || word(b,0x2003,0xb9ac))) return false;
  if(off>=20u && (!us_outline_inline_ptr(b,0x2001) ||
      !word(b,0x2003,0xb9ad))) return false;
  return true;
 }
 if(!low_4e31_frame(b,0xe9,0) && !low_4e31_frame(b,0xe5,0)) return false;
 /* The live second outline call retains $4EAB above the far frame.
  * Its inline descriptor starts at $4EAC, four stack bytes deeper. */
 if(low_4e31_frame(b,0xe5,0)) {
  if(c->sp!=(uint8_t)(expected-4u) ||
     !word(b,0x4eaau,0xbacdu) /* JSR $BACD operand and first descriptor byte */
     ) return false;
  if(off==0 && !word(b,0x21e2,0xbad8)) return false;
  if(off==1 && !eq(b,0x21e3,0xba)) return false;
  if(off<=12u && !word(b,0x21e4,0x4eab)) return false;
  if(off==14u && !word(b,0x21e4,0x4eab)) return false;
  if(off==17u && !eq(b,0x21e5,0x4e)) return false;
  if(off>=10u && off<=18u &&
     !(word(b,0x2003,0xb9ad) || word(b,0x2003,0xbad9))) return false;
  if(off>=20u && (!word(b,0x2001,0x4eab) || !word(b,0x2003,0xbad9) ||
                   !eq(b,0x4eacu,0x2b) || !eq(b,0x4eadu,0x31))) return false;
  return true;
 }
 bool sprite=us_c100_frame(b);
 if(c->sp!=(uint8_t)(expected-(sprite?3u:0u))) return false;
 if(sprite) {
  if(off==0 && !word(b,0x21e3,0xb9ac)) return false;
  if(off==1 && !eq(b,0x21e4,0xb9)) return false;
  if(off>=2u && off<=12u && !us_c100_stack(b)) return false;
  if(off>=12u && off<=18u &&
     !(word(b,0x2003,0xb9ad) || word(b,0x2003,0xbad9))) return false;
  if(off>=20u &&
     !((word(b,0x2001,0xc12f) || word(b,0x2001,0xc137)) &&
       word(b,0x2003,0xb9ad))) return false;
  return true;
 }
 bool first=word(b,0x21e8,0x4e46) || word(b,0x21e8,0x4e54);
 bool second=word(b,0x21e8,0x4e5e) || word(b,0x21e8,0x4e72);
 if(off<=12u && !first && !second) return false;
 if(off==0 && !word(b,0x21e6,first?0xb9ac:0xbad8)) return false;
 if(off==1 && !eq(b,0x21e7,first?0xb9:0xba)) return false;
 if(off>=10u && off<=18u &&
    !(word(b,0x2003,0xb9ad) || word(b,0x2003,0xbad9))) return false;
 if(off>=20u) {
  bool old=(word(b,0x2001,0x4e46) || word(b,0x2001,0x4e54)) &&
      word(b,0x2003,0xb9ad);
  bool next=us_selected_descriptor(b) && word(b,0x2003,0xbad9);
  if(!old && !next) return false;
 }
 return true;
}
bool theron_v1_startup_4e44_inline_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 if(!cycles || !theron_v1_startup_4e44_inline_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0x5983u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi;
 switch(c.pc-0x5983u) {
 case 0: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
 case 1: if(!pop(b,&c,&c.y)) return false; nz(&c,c.y); ++c.pc; n=4; break;
 case 2: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
 case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2:4; break;
 case 5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
 case 6: if(!wr(b,0x2003,c.x)) return false; c.pc+=2; n=4; break;
 case 8: if(!wr(b,0x2004,c.y)) return false; c.pc+=2; n=4; break;
 case 10: case 12:
  if(!rd(b,(uint16_t)(c.pc==0x598d?0x2001u:0x2002u),
      c.pc==0x598d?&c.x:&c.y)) return false;
  nz(&c,c.pc==0x598d?c.x:c.y); c.pc+=2; n=4; break;
 case 14: case 17:
  if(!pop(b,&c,&c.a)) return false;
  nz(&c,c.a); ++c.pc; n=4; break;
 case 15: case 18:
  if(!wr(b,c.pc==0x5992?0x2001:0x2002,c.a)) return false;
  c.pc+=2; n=4; break;
 case 20: case 21:
  if(!push(b,&c,c.pc==0x5997?c.y:c.x)) return false;
  ++c.pc; n=3; break;
 case 22: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
 case 24: case 28:
  if(!rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
     !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=7; break;
 case 26: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
 case 27: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
 case 30: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
 case 31:
  if(!rd(b,0x2003,&lo) || !rd(b,0x2004,&hi)) return false;
  c.pc=(uint16_t)(lo|((unsigned)hi<<8));
  if(c.pc!=0xb9ad && c.pc!=0xbad9) return false;
  n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The live US draw caller uses a different far frame from the
 * $4E31 outline. The inline trampoline preserves the previous $01/$02
 * above this exact outer frame. */
static bool us_wait_bacd_stack(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t frame[]={0x27,0x46,0x6a,0x19,0xdb,0x7d,0x45,
  0x6f,0xce,0x7d,0x45,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 bool exact=true;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,(uint16_t)(0x21eau+i),frame[i])) { exact=false; break; }
 if(exact) return true;
 if(!word(b,0x21f5,0xccbc)) return false;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,(uint16_t)(0x21eau+i+(i>=11?2:0)),
         i==3 && eq(b,0x21ed,0x3c) ? 0x3c : frame[i])) return false;
 return true;
}
static bool us_wait_bacd_outer(TheronV1SceneColdMappedBus *b)
{
 return b->mpr[4]==0x70 && eq(b,0x4aa9,0x20) && word(b,0x4aaa,0xbacd) &&
  word(b,0x2001,0x4aab) && word(b,0x2003,0xbad9) && us_wait_bacd_stack(b);
}

/* Selected $BAD9 descriptor. The first byte can terminate the list;
 * otherwise four fields are passed to the rectangle conversion. */
bool theron_v1_startup_bad9_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
    (b->mpr[6]!=0x69 && b->mpr[6]!=0x6a) || b->mpr[7]!=0 || !eq(b,0x4036,0x50) ||
    !word(b,0x2003,0xbad9)) return false;
 /* The extent's inline descriptor leaves $01/$02 at $4EAB
  * above the original $4627 frame. PHY precedes the rectangle call. */
 if(b->mpr[6]==0x69 && extent_4e31_frame(b,0xe7,0) &&
    word(b,0x2001,0x4eab) && eq(b,0x4eac,0x2b) && eq(b,0x4ead,0x31)) {
  switch((unsigned)(c->pc-0xbad9u)) {
  case 0: case 2: case 4: case 5: case 7: case 9: case 11:
  case 13: case 14: case 16: case 18: case 19: case 21:
  case 23: case 24: case 26: return c->sp==0xe5;
  case 27: return c->sp==0xe4 && eq(b,0x21e5,c->y);
  default: return false;
  }
 }
 bool live=b->mpr[6]==0x6a && us_wait_bacd_outer(b);
 bool deep=b->mpr[6]==0x69 && low_4e31_frame(b,0xe5,0) && word(b,0x2001,0x4eab) &&
  eq(b,0x4eac,0x2b) && eq(b,0x4ead,0x31);
 if(!live && !deep && (b->mpr[6]!=0x69 || !low_4e31_frame(b,0xe9,0) ||
     !us_selected_descriptor(b))) return false;
 unsigned off=(unsigned)(c->pc-0xbad9u);
 switch(off) {
 case 0: case 2: case 4: case 5: case 7: case 9: case 11:
 case 13: case 14: case 16: case 18: case 19: case 21:
 case 23: case 24: case 26: return c->sp==(deep?0xe3:0xe7);
 case 27: return c->sp==(deep?0xe2:0xe6) && eq(b,deep?0x21e3:0x21e7,c->y);
 default: return false;
 }
}
bool theron_v1_startup_bad9_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa0,1,0xb1,1,0xc8,0xc9,0xff,0xf0,0x55,
  0x85,0xb1,0xb1,1,0xc8,0x85,0xaf,0xb1,1,0xc8,0x85,0xb0,
  0xb1,1,0xc8,0x85,0xae,0x5a,0x20,0x46,0xb9};
 if(!cycles || !theron_v1_startup_bad9_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0xbad9u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi;
 switch(c.pc-0xbad9u) {
 case 0: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
 case 2: case 11: case 16: case 21:
  if(!rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
     !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=7; break;
 case 4: case 13: case 18: case 23: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
 case 5: {
  uint8_t v=(uint8_t)(c.a-0xffu);
  c.p=(uint8_t)((c.p&~1u)|(c.a>=0xffu?1u:0u)); nz(&c,v); c.pc+=2; n=2; break;
 }
 case 7: if(c.p&2u) { c.pc=0xbb37; n=4; } else { c.pc+=2; n=2; } break;
 case 9: case 14: case 19: case 24:
  if(!wr(b,(uint16_t)(0x2000u|code[c.pc-0xbad9u+1u]),c.a)) return false;
  c.pc+=2; n=4; break;
 case 26: if(!push(b,&c,c.y)) return false; ++c.pc; n=3; break;
 case 27: if(!push(b,&c,0xba) || !push(b,&c,0xf6)) return false;
  c.pc=0xb946; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The low-bank inline descriptor is now in $01/$02. The bitmap
 * body consumes its three fields and calls the rectangle helper. */
bool theron_v1_startup_4e44_body_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 || !eq(b,0x4036,0x50) ||
    c->pc<0xb9ad || c->pc>0xb9c6) return false;
 if(us_outline_bitmap_frame(b) && c->sp==0xdfu+theron_v1_startup_4e44_outline_shift(b) &&
    us_outline_inline_ptr(b,0x2001) && word(b,0x2003,0xb9ad) &&
    eq(b,0x4f30,0x20) && word(b,0x4f31,0x48ae)) return true;
 if(!low_4e31_frame(b,0xe9,0)) return false;
 return word(b,0x2003,0xb9ad) &&
   ((c->sp==0xe7 && (word(b,0x2001,0x4e46) || word(b,0x2001,0x4e54))) ||
    (c->sp==0xe4 && us_c100_frame(b) &&
     (us_c100_ptr(b,0xc12f) || us_c100_ptr(b,0xc137))));
}
bool theron_v1_startup_4e44_body_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x86,0xb7,0x84,0xbb,0xa0,3,0xb1,1,0x85,0xba,
  0xc8,0xb1,1,0xf0,0x4c,0x85,0xb9,0xc8,0xb1,1,0xf0,0x45,
  0x85,0xb8,0xc8,0x20,0x46,0xb9};
 if(!cycles || !theron_v1_startup_4e44_body_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0xb9adu+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi;
 switch(c.pc-0xb9adu) {
 case 0: if(!wr(b,0x20b7,c.x)) return false; c.pc+=2; n=4; break;
 case 2: if(!wr(b,0x20bb,c.y)) return false; c.pc+=2; n=4; break;
 case 4: c.y=3; nz(&c,c.y); c.pc+=2; n=2; break;
 case 6: case 11: case 18:
  if(!rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
     !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=7; break;
 case 8: case 15: case 22:
  if(!wr(b,(uint16_t)(0x2000u|code[c.pc-0xb9adu+1u]),c.a)) return false;
  c.pc+=2; n=4; break;
 case 10: case 17: case 24: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
 case 13: case 20:
  if(c.p&2u) { c.pc=0xba08; n=4; } else { c.pc+=2; n=2; } break;
 case 25:
  if(!push(b,&c,0xb9) || !push(b,&c,0xc8)) return false;
  c.pc=0xb946; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The selected rectangle returns to this coordinate comparison. */
bool theron_v1_startup_baf7_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
  b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
  (b->mpr[6]!=0x69 && b->mpr[6]!=0x6a) || b->mpr[7]!=0 || !eq(b,0x4036,0x50) ||
  !word(b,0x2003,0xbad9)) return false;
 if(b->mpr[6]==0x69 && c->sp==0xe4 && extent_4e31_frame(b,0xe7,0) &&
    word(b,0x2001,0x4eab) && eq(b,0x4eac,0x2b) && eq(b,0x4ead,0x31)) {
  switch((unsigned)(c->pc-0xbaf7u)) {
  case 0: case 2: case 4: case 6: case 7: case 9:
  case 10: case 12: case 14: case 16: return true;
  default: return false;
  }
 }
 bool original=c->sp==0xe6 && low_4e31_frame(b,0xe9,0) && us_selected_descriptor(b);
 bool outline=c->sp==0xe2 && word(b,0x2001,0x4eab) &&
    us_outline_far_frame(b,0x21e6) &&
    eq(b,0x4eac,0x2b) && eq(b,0x4ead,0x31);
 bool live=b->mpr[6]==0x6a && c->sp==0xe6 && us_wait_bacd_outer(b);
 if(b->mpr[6]!=0x69 && !live) return false;
 if(!original && !outline && !live) return false;
 switch((unsigned)(c->pc-0xbaf7u)) {
 case 0: case 2: case 4: case 6: case 7: case 9:
 case 10: case 12: case 14: case 16: return true;
 default: return false;
 }
}
bool theron_v1_startup_baf7_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa5,0xaf,0xc5,0xb1,0xf0,0x1a,0x38,
  0xe5,0xb1,0x1a,0x85,0xad,0xa6,0xb1,0xa4,0xb0,0x44,0x39};
 if(!cycles || !theron_v1_startup_baf7_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0xbaf7u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
 switch(c.pc-0xbaf7u) {
 case 0: if(!rd(b,0x20af,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 2: if(!rd(b,0x20b1,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u)); nz(&c,(uint8_t)(c.a-v));
  c.pc+=2; n=4; break;
 case 4: if(c.p&2u) {c.pc=0xbb17; n=4;} else {c.pc+=2; n=2;} break;
 case 6: c.p|=1u; ++c.pc; n=2; break;
 case 7: {
  if(!rd(b,0x20b1,&v)) return false;
  unsigned sum=c.a+(uint8_t)~v+(c.p&1u); uint8_t r=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    (((c.a^v)&(c.a^r)&0x80u)?0x40u:0u));
  c.a=r; nz(&c,r); c.pc+=2; n=4; break;
 }
 case 9: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
 case 10: if(!wr(b,0x20ad,c.a)) return false; c.pc+=2; n=4; break;
 case 12: if(!rd(b,0x20b1,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
 case 14: if(!rd(b,0x20b0,&c.y)) return false; nz(&c,c.y); c.pc+=2; n=4; break;
 case 16: if(!push(b,&c,0xbb) || !push(b,&c,0x08)) return false;
  c.pc=0xbb42; n=8; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* Selected coordinate delta, entered by the $BAF7 BSR. */
bool theron_v1_startup_bb42_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
  b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
  (b->mpr[6]!=0x69 && b->mpr[6]!=0x6a) || b->mpr[7]!=0 || !eq(b,0x4036,0x50) ||
  !word(b,0x2003,0xbad9)) return false;
 /* The second outline's inline call has consumed its descriptor
  * return. The saved $01/$02 and far frame remain below saved Y. */
 bool outline=c->sp==0xe0 && (word(b,0x21e1,0xbb08) || word(b,0x21e1,0xbb16)) &&
  us_outline_far_frame(b,0x21e6) &&
  word(b,0x2001,0x4eab) && eq(b,0x4eac,0x2b) && eq(b,0x4ead,0x31);
 bool original=c->sp==0xe4 && low_4e31_frame(b,0xe9,0) &&
  (word(b,0x21e5,0xbb08) || word(b,0x21e5,0xbb16)) && us_selected_descriptor(b);
 bool live=b->mpr[6]==0x6a && c->sp==0xe4 &&
  (word(b,0x21e5,0xbb08) || word(b,0x21e5,0xbb16)) && us_wait_bacd_outer(b);
 bool extent=b->mpr[6]==0x69 && c->sp==0xe2 && extent_4e31_frame(b,0xe7,0) &&
  (word(b,0x21e3,0xbb08) || word(b,0x21e3,0xbb16)) &&
  word(b,0x2001,0x4eab) && word(b,0x2003,0xbad9);
 if(b->mpr[6]!=0x69 && !live) return false;
 if(!outline && !original && !live && !extent) return false;
 switch(c->pc) {
 case 0xbb42: case 0xbb44: case 0xbb46: case 0xbb48: return true;
 default: return false;
 }
}
bool theron_v1_startup_bb42_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x86,0xbb,0x84,0xba,0x85,0xb9,0x20,0x62,0xb9};
 if(!cycles || !theron_v1_startup_bb42_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xbb42u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0;
 switch(c.pc) {
 case 0xbb42: if(!wr(b,0x20bb,c.x)) return false; c.pc+=2; n=4; break;
 case 0xbb44: if(!wr(b,0x20ba,c.y)) return false; c.pc+=2; n=4; break;
 case 0xbb46: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 case 0xbb48:
  if(!push(b,&c,0xbb) || !push(b,&c,0x4a)) return false;
  c.pc=0xb962; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* Rectangle conversion called from $B9C6 under the low-bank descriptor. */
/* Selected bitmap called from the extent's inline setup. */
bool theron_v1_startup_extent_bitmap_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[3]!=0x74 ||
    b->mpr[4]!=0x79 || b->mpr[5]!=0x70 || b->mpr[6]!=0x69 ||
    b->mpr[7]!=0 || !eq(b,0x4036,0x50) || !extent_4e31_frame(b,0xe7,0) ||
    !word(b,0x2003,0xb9ad)) return false;
 /* The fallthrough bitmap has consumed its only $4F0D return.
  * The original $4627 frame is now at the top of the stack. */
 if(c->sp==0xe5 && extent_4e31_frame(b,0xe7,0) &&
    word(b,0x2001,0x4f0d) && eq(b,0x4f0b,0x20) &&
    word(b,0x4f0c,0x48ae) && eq(b,0x4eec,0x44) &&
    eq(b,0x4eed,0x11)) {
  switch(c->pc) {
  case 0xb9ad: case 0xb9af: case 0xb9b1: case 0xb9b3:
  case 0xb9b5: case 0xb9b7: case 0xb9b8: case 0xb9ba:
  case 0xb9bc: case 0xb9be: case 0xb9bf: case 0xb9c1:
  case 0xb9c3: case 0xb9c5: case 0xb9c6: case 0xb9dc: return true;
  default: break;
  }
 }
 if(c->sp==0xe3 && word(b,0x21e4,0xb9c8) &&
    extent_4e31_frame(b,0xe7,0) && word(b,0x2001,0x4f0d) &&
    word(b,0x2003,0xb9ad) && c->pc>=0xb946 && c->pc<=0xb961)
  return true;
 /* The extent command's inline descriptor retains $4F0D and
  * $4EE1. The rectangle call adds the $B9C8 return above them. */
 if(extent_bitmap_bsr_frame(b) && word(b,0x2001,0x4f0d) &&
    eq(b,0x4f0b,0x20) && word(b,0x4f0c,0x48ae)) {
  if(c->sp==0xe3) switch(c->pc) {
   case 0xb9ad: case 0xb9af: case 0xb9b1: case 0xb9b3:
   case 0xb9b5: case 0xb9b7: case 0xb9b8: case 0xb9ba:
   case 0xb9bc: case 0xb9be: case 0xb9bf: case 0xb9c1:
   case 0xb9c3: case 0xb9c5: case 0xb9c6:
   case 0xb9dc: return true;
   default: break;
  }
  if(c->sp==0xe1 && word(b,0x21e2,0xb9c8) &&
     c->pc>=0xb946 && c->pc<=0xb961) return true;
 }
 if(c->pc>=0xb9ad && c->pc<=0xb9dd) {
  if(c->pc>=0xb9c9 && c->pc!=0xb9c9 && c->pc!=0xb9cb && c->pc!=0xb9cd &&
     c->pc!=0xb9cf && c->pc!=0xb9d1 && c->pc!=0xb9d3 && c->pc!=0xb9d5 &&
     c->pc!=0xb9dc) return false;
  return c->sp==0xe3 && (word(b,0x21e6,0x4ec7) || word(b,0x21e6,0x4ece) || word(b,0x21e6,0x4ed5)) &&
   (word(b,0x2001,0x4f32) || word(b,0x2001,0x4f3a));
 }
 if(c->pc>=0xb946 && c->pc<=0xb961)
  return c->sp==0xe1 && word(b,0x21e2,0xb9c8) && (word(b,0x21e6,0x4ec7) || word(b,0x21e6,0x4ece) || word(b,0x21e6,0x4ed5)) &&
   (word(b,0x2001,0x4f32) || word(b,0x2001,0x4f3a));
 return false;
}
bool theron_v1_startup_4e44_rect_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
  b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
  (b->mpr[6]!=0x69 && b->mpr[6]!=0x6a) || b->mpr[7]!=0 || !eq(b,0x4036,0x50) ||
  c->pc<0xb946 || c->pc>0xb961) return false;
 /* The extent's selected rectangle retains $4EAB above the
  * $4627 frame, with the descriptor's saved Y above $BAF6. */
 if(b->mpr[6]==0x69 && extent_4e31_frame(b,0xe7,0) &&
    word(b,0x21e3,0xbaf6) && eq(b,0x21e5,c->y) &&
    word(b,0x2001,0x4eab) && word(b,0x2003,0xbad9))
  return c->sp==0xe2;
 /* $4AA9's live descriptor has the same $BAF6 return, with
  * the distinct $6A far frame retained below the saved Y. */
 if(b->mpr[6]==0x6a)
  return c->sp==0xe4 && word(b,0x21e5,0xbaf6) && us_wait_bacd_outer(b);
 /* $BAF4 calls $B946 after $5983 has consumed the inline pointer.
  * PHY retains Y at $21E3 and the old $01/$02 at $21E4/$21E5.
  * The saved pointer is data and may have any value. */
 if(c->sp==0xe0 && word(b,0x21e1,0xbaf6) && eq(b,0x21e3,c->y) &&
    us_outline_far_frame(b,0x21e6) && word(b,0x2001,0x4eab) &&
    word(b,0x2003,0xbad9) && eq(b,0x4eac,0x2b) && eq(b,0x4ead,0x31)) return true;
 if(us_outline_bitmap_frame(b) &&
    c->sp==0xddu+theron_v1_startup_4e44_outline_shift(b) &&
    word(b,(uint16_t)(0x21deu+theron_v1_startup_4e44_outline_shift(b)),0xb9c8) &&
    us_outline_inline_ptr(b,0x2001) && word(b,0x2003,0xb9ad) &&
    eq(b,0x4f30,0x20) && word(b,0x4f31,0x48ae)) return true;
 if(!low_4e31_frame(b,0xe9,0) ||
    (c->sp!=0xe2 && c->sp!=0xe4 && c->sp!=0xe5)) return false;
 bool original=c->sp==0xe5 && word(b,0x21e6,0xb9c8) && word(b,0x2003,0xb9ad) &&
   (word(b,0x2001,0x4e46) || word(b,0x2001,0x4e54));
 bool selected=c->sp==0xe4 && word(b,0x21e5,0xbaf6) && word(b,0x2003,0xbad9) &&
   us_selected_descriptor(b) && eq(b,0x21e7,c->y);
 /* The original call pushes two bytes onto SP $E7. The selected
  * call also saves Y first, giving SP $E4 instead of $E5. */
 bool sprite=c->sp==0xe2 && word(b,0x21e3,0xb9c8) &&
   word(b,0x2003,0xb9ad) && us_c100_frame(b) &&
   ((word(b,0x2001,0xc12f) && us_c100_ptr(b,0xc12f)) ||
    (word(b,0x2001,0xc137) && us_c100_ptr(b,0xc137)));
 return original || selected || sprite;
}
bool theron_v1_startup_4e44_rect_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa5,7,0x0a,0x0a,0x0a,0x85,0xb6,0xaa,0xbd,
  0x48,0x48,0x64,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,
  0x0a,0x26,0xb3,0x85,0xb2,0x60};
 if(!cycles || !theron_v1_startup_4e44_rect_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0xb946u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 switch(c.pc-0xb946u) {
 case 0: if(!rd(b,0x2007,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 2: case 3: case 4: case 13: case 16: case 19: case 22:
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  nz(&c,c.a); ++c.pc; n=2; break;
 case 5: if(!wr(b,0x20b6,c.a)) return false; c.pc+=2; n=4; break;
 case 7: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
 case 8:
  if(!rd(b,(uint16_t)(0x4848u+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 11: if(!wr(b,0x20b3,0)) return false; c.pc+=2; n=4; break;
 case 14: case 17: case 20: case 23:
  if(!rd(b,0x20b3,&v)) return false;
  { uint8_t result=(uint8_t)((v<<1)|(c.p&1u));
    c.p=(uint8_t)((c.p&~1u)|(v>>7)); nz(&c,result);
    if(!wr(b,0x20b3,result)) return false; }
  c.pc+=2; n=6; break;
 case 25: if(!wr(b,0x20b2,c.a)) return false; c.pc+=2; n=4; break;
 case 27: {
  bool selected=c.sp==0xe4 || c.sp==0xe0 ||
      (c.sp==0xe2 && word(b,0x21e3,0xbaf6));
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=(selected?0xbaf6u:0xb9c8u)) return false;
  c.pc=selected?0xbaf7u:0xb9c9u; n=7; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* $B9C9's selected bitmap row setup. The two block copies and
 * the pointer increments are owned here until the pixel call. */
bool theron_v1_startup_4e44_row_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
    (b->mpr[6]!=0x69 && b->mpr[6]!=0x6a) || b->mpr[7]!=0 || !eq(b,0x4036,0x50)) return false;
 /* The second extent falls through the bitmap call. Its row
  * helpers run above the unchanged enclosing $4627 frame. */
 if(b->mpr[6]==0x69 && b->mpr[3]==0x74 && b->mpr[4]==0x79 &&
    !extent_bitmap_bsr_frame(b) &&
    extent_4e31_frame(b,0xe7,0) && word(b,0x2001,0x4f0d) &&
    word(b,0x2003,0xb9ad) && eq(b,0x4f0b,0x20) &&
    word(b,0x4f0c,0x48ae) && eq(b,0x4eec,0x44) && eq(b,0x4eed,0x11)) {
  if(c->pc==0xb9c9 || c->pc==0xb9cb || c->pc==0xb9cd ||
     c->pc==0xb9cf || c->pc==0xb9d1 || c->pc==0xb9d3 || c->pc==0xb9d5)
   return c->sp==0xe5;
  if(c->pc>=0xb962 && c->pc<=0xb9a2)
   return c->sp==0xe3 && word(b,0x21e4,0xb9ca);
  if(c->pc>=0xb92c && c->pc<=0xb939)
   return (c->sp==0xe1 && word(b,0x21e2,0xb977) && word(b,0x21e4,0xb9ca)) ||
          (c->sp==0xe3 && word(b,0x21e4,0xba05));
  if(c->pc>=0xb93a && c->pc<=0xb945)
   return (c->sp==0xe1 && word(b,0x21e2,0xb98b) && word(b,0x21e4,0xb9ca)) ||
          (c->sp==0xe3 && word(b,0x21e4,0xb9f0));
 }
 /* Post-row coordinate calls retain the extent frame below
  * the $B9F0/$BA05 return word. */
 if(b->mpr[6]==0x69 && b->mpr[3]==0x74 && b->mpr[4]==0x79 &&
    extent_4e31_frame(b,0xe7,0) && word(b,0x2003,0xb9ad) &&
    (word(b,0x2001,0x4f32) || word(b,0x2001,0x4f3a) ||
     (word(b,0x2001,0x4f0d) && extent_bitmap_bsr_frame(b))) && c->sp==0xe1) {
  if(c->pc>=0xb92c && c->pc<=0xb939) return word(b,0x21e2,0xba05);
  if(c->pc>=0xb93a && c->pc<=0xb945) return word(b,0x21e2,0xb9f0);
 }
 /* The extent's selected bitmap calls $B962 above $B9CA. */
 if(b->mpr[6]==0x69 && b->mpr[3]==0x74 && b->mpr[4]==0x79 &&
    extent_4e31_frame(b,0xe7,0) && word(b,0x2003,0xb9ad) &&
    (word(b,0x2001,0x4f32) || word(b,0x2001,0x4f3a) ||
     (word(b,0x2001,0x4f0d) && extent_bitmap_bsr_frame(b))) &&
    (word(b,0x21e6,0x4ec7) || word(b,0x21e6,0x4ece) || word(b,0x21e6,0x4ed5) ||
     (extent_bitmap_bsr_frame(b) && word(b,0x2001,0x4f0d)))) {
  if(c->pc==0xb9c9 || c->pc==0xb9cb || c->pc==0xb9cd ||
     c->pc==0xb9cf || c->pc==0xb9d1 || c->pc==0xb9d3 || c->pc==0xb9d5)
   return c->sp==0xe3;
  if(c->pc>=0xb962 && c->pc<=0xb9a2)
   return c->sp==0xe1 && word(b,0x21e2,0xb9ca);
  if(c->pc>=0xb92c && c->pc<=0xb939)
   return c->sp==0xdf && word(b,0x21e0,0xb977) && word(b,0x21e2,0xb9ca);
  if(c->pc>=0xb93a && c->pc<=0xb945)
   return c->sp==0xdf && word(b,0x21e0,0xb98b) && word(b,0x21e2,0xb9ca);
  return false;
 }
 /* Vertical segments call $B962 with both $BBE8 and the
  * polygon's $BB24/$BB33 return above the saved Y. */
 if(b->mpr[6]==0x69 && extent_4e31_frame(b,0xe7,0) &&
    word(b,0x2001,0x4eab) && word(b,0x2003,0xbad9) &&
    (word(b,0x21e3,0xbb24) || word(b,0x21e3,0xbb33))) {
  if(c->pc>=0xb962 && c->pc<=0xb9a2)
   return c->sp==0xe0 && word(b,0x21e1,0xbbe8);
  if(c->pc>=0xb92c && c->pc<=0xb939)
   return (c->sp==0xde && word(b,0x21df,0xb977) && word(b,0x21e1,0xbbe8)) ||
          (c->sp==0xe0 && word(b,0x21e1,0xbbfd));
  if(c->pc>=0xb93a && c->pc<=0xb945)
   return c->sp==0xde && word(b,0x21df,0xb98b) && word(b,0x21e1,0xbbe8);
  return false;
 }
 /* The extent descriptor's $BB4A return sits six bytes above
  * the unchanged $4627 frame, with saved Y at $21E5. */
 if(b->mpr[6]==0x69 && extent_4e31_frame(b,0xe7,0) &&
    word(b,0x2001,0x4eab) && word(b,0x2003,0xbad9) &&
    (word(b,0x21e3,0xbb08) || word(b,0x21e3,0xbb16))) {
  if(c->pc>=0xb962 && c->pc<=0xb9a2)
   return c->sp==0xe0 && word(b,0x21e1,0xbb4a);
  if(c->pc>=0xb92c && c->pc<=0xb939)
   return (c->sp==0xde && word(b,0x21df,0xb977) && word(b,0x21e1,0xbb4a)) ||
          (c->sp==0xe0 && word(b,0x21e1,0xbbfd));
  if(c->pc>=0xb93a && c->pc<=0xb945)
   return (c->sp==0xde && word(b,0x21df,0xb98b) && word(b,0x21e1,0xbb4a)) ||
          (c->sp==0xe0 && word(b,0x21e1,0xbb64));
  return false;
 }
 if(b->mpr[6]==0x69 && c->sp==0xe2 && extent_4e31_frame(b,0xe7,0) &&
    (word(b,0x21e3,0xbb08) || word(b,0x21e3,0xbb16)) &&
    word(b,0x2001,0x4eab) && word(b,0x2003,0xbad9)) {
  switch(c->pc) {
  case 0xbb42: case 0xbb44: case 0xbb46: case 0xbb48: return true;
  default: return false;
  }
 }
 /* $BB48 calls $B962 after the live $4AA9 descriptor. The
  * arithmetic children retain the additional $BB4A return. */
 if(b->mpr[6]==0x6a) {
  if(!us_wait_bacd_outer(b)) return false;
  if(c->pc>=0xb93a && c->pc<=0xb945 && c->sp==0xe2)
   return word(b,0x21e3,0xbb64) &&
      (word(b,0x21e5,0xbb08) || word(b,0x21e5,0xbb16));
  if(c->pc>=0xb962 && c->pc<=0xb9a2)
   return c->sp==0xe2 && (word(b,0x21e3,0xbb4a) || word(b,0x21e3,0xbbe8));
  /* The vertical writer calls the same increment at $BBFB. */
  if(c->pc>=0xb92c && c->pc<=0xb939 && c->sp==0xe2)
   return word(b,0x21e3,0xbbfd) &&
    (word(b,0x21e5,0xbb24) || word(b,0x21e5,0xbb33));
  if(c->pc>=0xb92c && c->pc<=0xb939)
   return c->sp==0xe0 && word(b,0x21e1,0xb977) &&
    (word(b,0x21e3,0xbb4a) || word(b,0x21e3,0xbbe8));
  if(c->pc>=0xb93a && c->pc<=0xb945)
   return c->sp==0xe0 && word(b,0x21e1,0xb98b) &&
    (word(b,0x21e3,0xbb4a) || word(b,0x21e3,0xbbe8));
  return false;
 }
 /* The first descriptor of the second outline keeps $4EC7
  * above the saved $01/$02 while the row helpers execute. */
 if(us_outline_bitmap_frame(b) && us_outline_inline_ptr(b,0x2001) &&
    word(b,0x2003,0xb9ad)) {
  unsigned extra=theron_v1_startup_4e44_outline_shift(b)-2u;
  if(c->pc==0xb9c9 || c->pc==0xb9cb || c->pc==0xb9cd ||
     c->pc==0xb9cf || c->pc==0xb9d1 || c->pc==0xb9d3 || c->pc==0xb9d5)
   return c->sp==0xe1u+extra;
  if(c->pc>=0xb962 && c->pc<=0xb9a2)
   return c->sp==0xdfu+extra && word(b,(uint16_t)(0x21e0u+extra),0xb9ca);
  if(c->pc>=0xb92c && c->pc<=0xb939)
   return c->sp==0xddu+extra && word(b,(uint16_t)(0x21deu+extra),0xb977) && word(b,(uint16_t)(0x21e0u+extra),0xb9ca);
  if(c->pc>=0xb93a && c->pc<=0xb945)
   return c->sp==0xddu+extra && word(b,(uint16_t)(0x21deu+extra),0xb98b) && word(b,(uint16_t)(0x21e0u+extra),0xb9ca);
  return false;
 }
 /* The inline second outline has an extra $DAB5 return and saved Y.
  * Row and pointer helpers retain the $BB4A return above that frame. */
 bool outline=(word(b,0x21e1,0xbb08) || word(b,0x21e1,0xbb16) ||
  word(b,0x21e1,0xbb24) || word(b,0x21e1,0xbb33)) &&
  us_outline_far_frame(b,0x21e6) && word(b,0x2001,0x4eab) &&
  word(b,0x2003,0xbad9) && eq(b,0x4eac,0x2b) && eq(b,0x4ead,0x31);
 if(outline) {
  if(c->pc>=0xb962 && c->pc<=0xb9a2)
   return c->sp==0xde && (word(b,0x21df,0xbb4a) || word(b,0x21df,0xbbe8));
  if(c->pc>=0xb92c && c->pc<=0xb939)
   return (c->sp==0xdc && word(b,0x21dd,0xb977) &&
           (word(b,0x21df,0xbb4a) || word(b,0x21df,0xbbe8))) ||
          (c->sp==0xde && word(b,0x21df,0xbbfd));
  if(c->pc>=0xb93a && c->pc<=0xb945)
   return (c->sp==0xdc && word(b,0x21dd,0xb98b) &&
           (word(b,0x21df,0xbb4a) || word(b,0x21df,0xbbe8))) ||
          (c->sp==0xde && word(b,0x21df,0xbb64));
  return false;
 }
 if(!low_4e31_frame(b,0xe9,0)) return false;
 /* The direct $C100 sprite call leaves the saved pointer three
  * bytes below the ordinary low-bank caller frame. */
 bool sprite=us_c100_frame(b) &&
  ((word(b,0x2001,0xc12f) && us_c100_ptr(b,0xc12f)) ||
   (word(b,0x2001,0xc137) && us_c100_ptr(b,0xc137))) &&
  word(b,0x2003,0xb9ad);
 if(sprite) {
  if(c->pc==0xb9c9 || c->pc==0xb9cb || c->pc==0xb9cd ||
     c->pc==0xb9cf || c->pc==0xb9d1 || c->pc==0xb9d3 || c->pc==0xb9d5)
   return c->sp==0xe4;
  if(c->pc>=0xb962 && c->pc<=0xb9a2)
   return c->sp==0xe2 && word(b,0x21e3,0xb9ca);
  if(c->pc>=0xb92c && c->pc<=0xb939)
   return c->sp==0xe0 && word(b,0x21e1,0xb977) && word(b,0x21e3,0xb9ca);
  if(c->pc>=0xb93a && c->pc<=0xb945)
   return c->sp==0xe0 && word(b,0x21e1,0xb98b) && word(b,0x21e3,0xb9ca);
  return false;
 }
 bool original=word(b,0x2003,0xb9ad) &&
   (word(b,0x2001,0x4e46) || word(b,0x2001,0x4e54));
 bool selected=word(b,0x2003,0xbad9) && us_selected_descriptor(b) &&
   (word(b,0x21e5,0xbb08) || word(b,0x21e5,0xbb16) ||
    word(b,0x21e5,0xbb24) || word(b,0x21e5,0xbb33));
 if(original && (c->pc==0xb9c9 || c->pc==0xb9cb || c->pc==0xb9cd ||
    c->pc==0xb9cf || c->pc==0xb9d1 || c->pc==0xb9d3 || c->pc==0xb9d5))
  return c->sp==0xe7;
 if(c->pc>=0xb962 && c->pc<=0xb9a2)
  return (original && c->sp==0xe5 && word(b,0x21e6,0xb9ca)) ||
         (selected && c->sp==0xe2 &&
          (word(b,0x21e3,0xbb4a) || word(b,0x21e3,0xbbe8)));
 if(c->pc>=0xb92c && c->pc<=0xb939)
  return (original && c->sp==0xe3 && word(b,0x21e4,0xb977) && word(b,0x21e6,0xb9ca)) ||
         (selected && c->sp==0xe0 && word(b,0x21e1,0xb977) &&
          (word(b,0x21e3,0xbb4a) || word(b,0x21e3,0xbbe8))) ||
         (selected && c->sp==0xe2 && word(b,0x21e3,0xbbfd) &&
          (word(b,0x21e5,0xbb24) || word(b,0x21e5,0xbb33)));
 if(c->pc>=0xb93a && c->pc<=0xb945)
  return (original && c->sp==0xe3 && word(b,0x21e4,0xb98b) && word(b,0x21e6,0xb9ca)) ||
         (selected && c->sp==0xe0 && word(b,0x21e1,0xb98b) &&
          (word(b,0x21e3,0xbb4a) || word(b,0x21e3,0xbbe8))) ||
         (selected && c->sp==0xe2 && word(b,0x21e3,0xbb64) &&
          (word(b,0x21e5,0xbb08) || word(b,0x21e5,0xbb16)));
 return false;
}
static void row_adc(TheronV1ColdCpu *c,uint8_t v)
{
 uint8_t a=c->a; unsigned sum=(unsigned)a+v+(c->p&1u); c->a=(uint8_t)sum;
 c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
  ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u)); nz(c,c->a);
}
static bool row_call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t target)
{
 uint16_t ret=(uint16_t)(c->pc+1u);
 if(!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
 c->pc=target; return true;
}
bool theron_v1_startup_4e44_row_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t caller[]={0x44,0x97,0x64,0xa7,0xa5,0xbb,0x85,0xb1,
  0xa5,0xb9,0x85,0xad,0x73,0xaa,0x20,0xb4,0x20,2,0,0x44,0x46};
 static const uint8_t row[]={0xa6,0xb6,0xbd,0x4a,0x48,0x85,0xaa,0xbd,0x4b,0x48,
  0x85,0xab,0xa5,0xba,0x4a,0x4a,0x4a,0xa8,0xf0,5,0x44,0xb4,0x88,0xd0,0xfb,
  0x73,0xaa,0x20,0xb4,0x20,2,0,0xa5,0xbb,0x4a,0x4a,0x4a,0xa8,0xf0,0x0c,
  0x44,0xae,0x88,0xd0,0xfb,0x73,0xb4,0x20,0xaa,0x20,2,0,0xa5,0xba,0x29,7,
  0x85,0xba,0xa5,0xbb,0x29,7,0x85,0xbb,0x60};
 static const uint8_t inc[]={0xa5,0xaa,0x18,0x65,0xb2,0x85,0xaa,0xa5,0xab,
  0x65,0xb3,0x85,0xab,0x60};
 static const uint8_t stride[]={0xa5,0xb4,0x18,0x69,0x10,0x85,0xb4,0x90,2,0xe6,0xb5,0x60};
 if(!cycles || !theron_v1_startup_4e44_row_owns(b,cpu)) return false;
 const uint8_t *code; uint16_t base; unsigned size;
 if(cpu->pc>=0xb9c9 && cpu->pc<=0xb9dd) { code=caller;base=0xb9c9;size=sizeof caller; }
 else if(cpu->pc>=0xb962 && cpu->pc<=0xb9a2) { code=row;base=0xb962;size=sizeof row; }
 else if(cpu->pc>=0xb92c && cpu->pc<=0xb939) { code=inc;base=0xb92c;size=sizeof inc; }
 else { code=stride;base=0xb93a;size=sizeof stride; }
 for(unsigned i=0;i<size;i++) if(!eq(b,(uint16_t)(base+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0xb9c9: if(!row_call(b,&c,0xb962)) return false; n=8; break;
 case 0xb9cb: if(!wr(b,0x20a7,0)) return false; c.pc+=2; n=4; break;
 case 0xb9cd: case 0xb9d1:
  if(!rd(b,c.pc==0xb9cd?0x20bb:0x20b9,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb9cf: case 0xb9d3:
  if(!wr(b,c.pc==0xb9cf?0x20b1:0x20ad,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb9d5: case 0xb97b: case 0xb98f: return false; /* clocked TII */
 case 0xb962:
  if(!rd(b,0x20b6,&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xb964: case 0xb969:
  if(!rd(b,(uint16_t)((c.pc==0xb964?0x484au:0x484bu)+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xb967: case 0xb96c: case 0xb931: case 0xb937: case 0xb93f:
  if(!wr(b,(uint16_t)(0x2000u|code[c.pc-base+1u]),c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb96e: case 0xb982: case 0xb92c: case 0xb933: case 0xb93a:
  if(!rd(b,(uint16_t)(0x2000u|code[c.pc-base+1u]),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb970: case 0xb971: case 0xb972: case 0xb984: case 0xb985: case 0xb986:
  c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
 case 0xb973: case 0xb987: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
 case 0xb974: case 0xb988:
  c.pc+=2; if(c.p&2u) { c.pc=(uint16_t)(c.pc+(c.pc==0xb976?5u:12u)); n=4; } else n=2; break;
 case 0xb976: case 0xb98a:
  if(!row_call(b,&c,c.pc==0xb976?0xb92c:0xb93a)) return false;
  n=8; break;
 case 0xb978: case 0xb98c: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
 case 0xb979: case 0xb98d:
  c.pc+=2; if(!(c.p&2u)) { c.pc-=5; n=4; } else n=2; break;
 case 0xb92e: case 0xb93c: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xb92f: case 0xb935:
  if(!rd(b,(uint16_t)(0x2000u|code[c.pc-base+1u]),&v)) return false;
  row_adc(&c,v); c.pc+=2; n=4; break;
 case 0xb93d: row_adc(&c,0x10); c.pc+=2; n=2; break;
 case 0xb941:
  c.pc+=2; if(!(c.p&1u)) { c.pc+=2; n=4; } else n=2; break;
 case 0xb943:
  if(!rd(b,0x20b5,&v)) return false;
  ++v;
  if(!wr(b,0x20b5,v)) return false;
  nz(&c,v); c.pc+=2; n=6; break;
 case 0xb939: case 0xb945: {
  uint16_t want=c.pc==0xb939?0xb977u:0xb98bu;
  if((!word(b,st(c.sp,1),want) &&
      !(c.pc==0xb945 && word(b,st(c.sp,1),0xb9f0)) &&
      !(c.pc==0xb939 && word(b,st(c.sp,1),0xba05)) &&
      !(c.pc==0xb945 && word(b,st(c.sp,1),0xbb64)) &&
      !(c.pc==0xb939 && word(b,st(c.sp,1),0xbbfd))) ||
     !pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 }
 case 0xb996: case 0xb99c:
  if(!rd(b,c.pc==0xb996?0x20ba:0x20bb,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb998: case 0xb99e: c.a&=7; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xb99a: case 0xb9a0:
  if(!wr(b,c.pc==0xb99a?0x20ba:0x20bb,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb9a2:
  if((!word(b,st(c.sp,1),0xb9ca) && !word(b,st(c.sp,1),0xbb4a) &&
      !word(b,st(c.sp,1),0xbbe8)) ||
     !pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
bool theron_v1_startup_4e44_row_tii(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3 && ratio!=12) ||
    !theron_v1_startup_4e44_row_owns(b,c)) return false;
 uint16_t src,dst;
 if(c->pc==0xb97b || c->pc==0xb9d5) { src=0x20aa; dst=0x20b4; }
 else if(c->pc==0xb98f) { src=0x20b4; dst=0x20aa; }
 else return false;
 const uint8_t code[]={0x73,(uint8_t)src,(uint8_t)(src>>8),(uint8_t)dst,
   (uint8_t)(dst>>8),2,0};
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(c->pc+i),code[i])) return false;
 *t=(TheronV1NativeLoadedTia){.src=src,.dst=dst,.mode=3,.len=2,.ratio=ratio,
  .left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}

static bool jp_ba_low_draw_frame(TheronV1SceneColdMappedBus *b);

bool theron_v1_startup_b8c3_rect_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || c->pc<0xb8c3 || c->pc>0xb8de ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[5]!=0x70 || (b->mpr[6]!=0x69 && !jp_ba_direct_frame(b)) ||
    b->mpr[7]!=0 || !eq(b,0x4036,0x4a)) return false;
 /* The direct scene bitmap retains $4B58 below the rectangle return. */
 if(c->sp==0xe0u && word(b,0x21e1u,0xb945u) &&
    word(b,0x21e3u,0x4b58u) && word(b,0x21e6u,0x4621u) &&
    eq(b,0x21e8u,0x6au) && word(b,0x2001u,0x4b58u) &&
    word(b,0x2003u,0xb92au)) return true;
 if(jp_ba_low_draw_frame(b))
  return c->sp==0xddu && word(b,0x21de,0xba73) && word(b,0x2003,0xba56);
 if(jp_shape_bitmap_frame(b))
  return c->sp==(theron_v1_startup_jp_shape_direct_frame(b)?0xe1u:0xdfu) &&
    word(b,theron_v1_startup_jp_shape_direct_frame(b)?0x21e2:0x21e0,0xb945) &&
    word(b,0x2003,0xb92a) && jp_shape_bitmap_ptr(b);
 if(low_4e2c_next_frame(b))
  return c->sp==0xe0 && word(b,0x21e1,0xba73) &&
    word(b,0x2003,0xba56) && jp_ba_return(b,0x2001);
 if(theron_v1_startup_low_jp_48_bitmap_frame(b))
  return c->sp==0xe4u && word(b,0x21e5,0xb945) &&
   word(b,0x2001,0x48fe) && word(b,0x2003,0xb92a);
 if(!low_4e2c_frame(b)) return false;
 return (c->sp==0xe5 && word(b,0x21e6,0xb945) && word(b,0x2003,0xb92a) &&
    (word(b,0x2001,0x4e41) || word(b,0x2001,0x4e4f))) ||
   (c->sp==0xe2 && word(b,0x21e3,0xb945) && word(b,0x2003,0xb92a) &&
    ((word(b,0x2001,0xc12f) && jp_c100_bitmap_ptr(b,0xc12f)) ||
     (word(b,0x2001,0xc137) && jp_c100_bitmap_ptr(b,0xc137)))) ||
   (c->sp==0xe4 && word(b,0x21e5,0xba73) && word(b,0x2003,0xba56) &&
    jp_ba_return(b,0x2001));
}
bool theron_v1_startup_b8c3_rect_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa5,7,0x0a,0x0a,0x0a,0x85,0xb6,0xaa,0xbd,
  0x42,0x48,0x64,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,
  0x0a,0x26,0xb3,0x85,0xb2,0x60};
 if(!cycles || !theron_v1_startup_b8c3_rect_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0xb8c3u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 switch(c.pc-0xb8c3u) {
 case 0: if(!rd(b,0x2007,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 2: case 3: case 4: case 13: case 16: case 19: case 22:
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  nz(&c,c.a); ++c.pc; n=2; break;
 case 5: if(!wr(b,0x20b6,c.a)) return false; c.pc+=2; n=4; break;
 case 7: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
 case 8:
  if(!rd(b,(uint16_t)(0x4842u+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 11: if(!wr(b,0x20b3,0)) return false; c.pc+=2; n=4; break;
 case 14: case 17: case 20: case 23:
  if(!rd(b,0x20b3,&v)) return false;
  { uint8_t result=(uint8_t)((v<<1)|(c.p&1u));
    c.p=(uint8_t)((c.p&~1u)|(v>>7)); nz(&c,result);
    if(!wr(b,0x20b3,result)) return false; }
  c.pc+=2; n=6; break;
 case 25: if(!wr(b,0x20b2,c.a)) return false; c.pc+=2; n=4; break;
 case 27:
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  { unsigned raw=lo|((unsigned)hi<<8);
    if(raw!=0xb945 && raw!=0xba73) return false;
    c.pc=(uint16_t)(raw+1u); }
  n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* JP selected low-bank row and stride routines share the same arithmetic
 * with the US row owner, but use JP table and return addresses. */
bool theron_v1_startup_4e2c_pixel_frame(TheronV1SceneColdMappedBus *b)
{
 return low_4e2c_frame(b) && b->mpr[5]==0x70;
}
bool theron_v1_startup_4e2c_next_pixel_frame(TheronV1SceneColdMappedBus *b)
{
 return low_4e2c_next_frame(b) && b->mpr[5]==0x70;
}
bool theron_v1_startup_b959_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !cpu || cpu->pc!=0xb959 || (cpu->p&0x28u) ||
    !(theron_v1_startup_4e2c_pixel_frame(b) || jp_shape_bitmap_frame(b) ||
      theron_v1_startup_low_jp_48_bitmap_frame(b)) ||
    !word(b,0x2003,0xb92a) ||
    !((theron_v1_startup_low_jp_48_bitmap_frame(b) && cpu->sp==0xe6u &&
       word(b,0x2001,0x48fe)) || ((cpu->sp==0xe1 || (cpu->sp==0xe3 && theron_v1_startup_jp_shape_direct_frame(b))) &&
       jp_shape_bitmap_frame(b) && jp_shape_bitmap_ptr(b)) ||
      (cpu->sp==0xe7 && (word(b,0x2001,0x4e41) || word(b,0x2001,0x4e4f))) ||
      (cpu->sp==0xe4 &&
       ((word(b,0x2001,0xc12f) && jp_c100_bitmap_ptr(b,0xc12f)) ||
        (word(b,0x2001,0xc137) && jp_c100_bitmap_ptr(b,0xc137))))) ||
    !eq(b,0xb959,0x44) || !eq(b,0xb95a,0x46)) return false;
 TheronV1ColdCpu c=*cpu;
 if(!push(b,&c,0xb9) || !push(b,&c,0x5a)) return false;
 c.pc=0xb9a1; *cpu=c; *cycles=8; return true;
}
bool theron_v1_startup_b920_row_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(c && !(c->p&0x28u) && jp_ba_low_draw_frame(b) && word(b,0x2003,0xba56)) {
  if(c->pc>=0xb8df && c->pc<=0xb91f)
   return c->sp==0xdb && word(b,0x21dc,0xbac7) && word(b,0x21de,0xba85);
  if(c->pc>=0xb8a9 && c->pc<=0xb8c2) {
   uint16_t ret=c->pc<=0xb8b6?0xb8f4:0xb908;
   return c->sp==0xd9 && word(b,0x21da,ret) &&
    word(b,0x21dc,0xbac7) && word(b,0x21de,0xba85);
  }
  return false;
 }
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
    (b->mpr[6]!=0x69 && !jp_ba_direct_frame(b)) || b->mpr[7]!=0 || !eq(b,0x4036,0x4a) ||
    (!low_4e2c_frame(b) && !low_4e2c_next_frame(b) &&
     !theron_v1_startup_low_jp_48_bitmap_frame(b))) return false;
 /* $BA74 calls $BABF, which calls $B8DF. The extra saved Y and
  * BSR frame move the row's return slots three bytes below $B947. */
 if(word(b,0x2003,0xba56) && jp_ba_return(b,0x2001)) {
  unsigned shift=low_4e2c_next_frame(b)?4u:0u;
  if(c->pc>=0xb8df && c->pc<=0xb91f)
   return c->sp==(uint8_t)(0xe2-shift) && word(b,(uint16_t)(0x21e3-shift),0xbac7) && word(b,(uint16_t)(0x21e5-shift),0xba85);
  if(c->pc>=0xb8a9 && c->pc<=0xb8c2) {
   uint16_t ret=c->pc<=0xb8b6?0xb8f4:0xb908;
   return c->sp==(uint8_t)(0xe0-shift) && word(b,(uint16_t)(0x21e1-shift),ret) &&
      word(b,(uint16_t)(0x21e3-shift),0xbac7) && word(b,(uint16_t)(0x21e5-shift),0xba85);
  }
  return false;
 }
 if(jp_shape_bitmap_frame(b)) {
  if(!jp_shape_bitmap_ptr(b) || !word(b,0x2003,0xb92a)) return false;
  unsigned direct=theron_v1_startup_jp_shape_direct_frame(b)?2u:0u;
  if(c->pc==0xb946 || c->pc==0xb948 || c->pc==0xb94a || c->pc==0xb94c ||
     c->pc==0xb94e || c->pc==0xb950 || c->pc==0xb952) return c->sp==0xe1u+direct;
  if(c->pc>=0xb8a9 && c->pc<=0xb8c2) {
   uint16_t ret=c->pc<=0xb8b6?0xb8f4:0xb908;
   return c->sp==0xddu+direct && word(b,0x21deu+direct,ret) &&
      word(b,0x21e0u+direct,0xb947);
  }
  if(c->pc>=0xb8df && c->pc<=0xb91f)
   return c->sp==0xdfu+direct && word(b,0x21e0u+direct,0xb947);
  return false;
 }
 if(low_4e2c_next_frame(b)) return false;
 bool sprite=word(b,0x2001,0xc12f) && jp_c100_bitmap_ptr(b,0xc12f);
 sprite=sprite || (word(b,0x2001,0xc137) && jp_c100_bitmap_ptr(b,0xc137));
 if(!word(b,0x2003,0xb92a) ||
    !(sprite || (theron_v1_startup_low_jp_48_bitmap_frame(b) && word(b,0x2001,0x48fe)) ||
      word(b,0x2001,0x4e41) || word(b,0x2001,0x4e4f))) return false;
 unsigned shift=sprite?3u:theron_v1_startup_low_jp_48_bitmap_frame(b)?1u:0u;
 if(c->pc==0xb946 || c->pc==0xb948 || c->pc==0xb94a || c->pc==0xb94c ||
    c->pc==0xb94e || c->pc==0xb950 || c->pc==0xb952 )
  return c->sp==(uint8_t)(0xe7u-shift);
 if(c->pc>=0xb8df && c->pc<=0xb91f)
  return c->sp==(uint8_t)(0xe5u-shift) && word(b,(uint16_t)(0x21e6u-shift),0xb947);
 if(c->pc>=0xb8a9 && c->pc<=0xb8b6)
  return c->sp==(uint8_t)(0xe3u-shift) && word(b,(uint16_t)(0x21e4u-shift),0xb8f4) &&
   word(b,(uint16_t)(0x21e6u-shift),0xb947);
 if(c->pc>=0xb8b7 && c->pc<=0xb8c2)
  return c->sp==(uint8_t)(0xe3u-shift) && word(b,(uint16_t)(0x21e4u-shift),0xb908) &&
   word(b,(uint16_t)(0x21e6u-shift),0xb947);
 return false;
}
bool theron_v1_startup_b920_row_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t caller[]={0x44,0x97,0x64,0xa7,0xa5,0xbb,0x85,0xb1,
  0xa5,0xb9,0x85,0xad,0x73,0xaa,0x20,0xb4,0x20,2,0,0x44,0x46};
 static const uint8_t row[]={0xa6,0xb6,0xbd,0x44,0x48,0x85,0xaa,0xbd,0x45,0x48,
  0x85,0xab,0xa5,0xba,0x4a,0x4a,0x4a,0xa8,0xf0,5,0x44,0xb4,0x88,0xd0,0xfb,
  0x73,0xaa,0x20,0xb4,0x20,2,0,0xa5,0xbb,0x4a,0x4a,0x4a,0xa8,0xf0,0x0c,
  0x44,0xae,0x88,0xd0,0xfb,0x73,0xb4,0x20,0xaa,0x20,2,0,0xa5,0xba,0x29,7,
  0x85,0xba,0xa5,0xbb,0x29,7,0x85,0xbb,0x60};
 static const uint8_t inc[]={0xa5,0xaa,0x18,0x65,0xb2,0x85,0xaa,0xa5,0xab,
  0x65,0xb3,0x85,0xab,0x60};
 static const uint8_t stride[]={0xa5,0xb4,0x18,0x69,0x10,0x85,0xb4,0x90,2,0xe6,0xb5,0x60};
 if(!cycles || !theron_v1_startup_b920_row_owns(b,cpu)) return false;
 const uint8_t *code; uint16_t base; unsigned size;
 if(cpu->pc>=0xb946 && cpu->pc<=0xb95a) { code=caller;base=0xb946;size=sizeof caller; }
 else if(cpu->pc>=0xb8df && cpu->pc<=0xb91f) { code=row;base=0xb8df;size=sizeof row; }
 else if(cpu->pc>=0xb8a9 && cpu->pc<=0xb8b6) { code=inc;base=0xb8a9;size=sizeof inc; }
 else { code=stride;base=0xb8b7;size=sizeof stride; }
 for(unsigned i=0;i<size;i++) if(!eq(b,(uint16_t)(base+i),code[i])) return false;
 bool sprite=word(b,0x2001,0xc12f) || word(b,0x2001,0xc137);
 unsigned shift=jp_ba_low_draw_frame(b)?7u:jp_shape_bitmap_frame(b)?(theron_v1_startup_jp_shape_direct_frame(b)?4u:6u):word(b,0x2003,0xba56)?(low_4e2c_next_frame(b)?4u:0u):sprite?3u:theron_v1_startup_low_jp_48_bitmap_frame(b)?1u:0u;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0xb946: if(!row_call(b,&c,0xb8df)) return false; n=8; break;
 case 0xb948: if(!wr(b,0x20a7,0)) return false; c.pc+=2; n=4; break;
 case 0xb94a: case 0xb94e:
  if(!rd(b,c.pc==0xb94a?0x20bb:0x20b9,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb94c: case 0xb950:
  if(!wr(b,c.pc==0xb94c?0x20b1:0x20ad,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb952: case 0xb8f8: case 0xb90c: return false; /* clocked TII */
 case 0xb8df:
  if(!rd(b,0x20b6,&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xb8e1: case 0xb8e6:
  if(!rd(b,(uint16_t)((c.pc==0xb8e1?0x4844u:0x4845u)+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xb8e4: case 0xb8e9: case 0xb8ae: case 0xb8b4: case 0xb8bc:
  if(!wr(b,(uint16_t)(0x2000u|code[c.pc-base+1u]),c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb8eb: case 0xb8ff: case 0xb8a9: case 0xb8b0: case 0xb8b7:
  if(!rd(b,(uint16_t)(0x2000u|code[c.pc-base+1u]),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb8ed: case 0xb8ee: case 0xb8ef: case 0xb901: case 0xb902: case 0xb903:
  c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
 case 0xb8f0: case 0xb904: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
 case 0xb8f1: case 0xb905:
  c.pc+=2; if(c.p&2u) { c.pc=(uint16_t)(c.pc+(c.pc==0xb8f3?5u:12u)); n=4; } else n=2; break;
 case 0xb8f3: case 0xb907:
  if(!row_call(b,&c,c.pc==0xb8f3?0xb8a9:0xb8b7)) return false;
  n=8; break;
 case 0xb8f5: case 0xb909: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
 case 0xb8f6: case 0xb90a:
  c.pc+=2; if(!(c.p&2u)) { c.pc-=5; n=4; } else n=2; break;
 case 0xb8ab: case 0xb8b9: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xb8ac: case 0xb8b2:
  if(!rd(b,(uint16_t)(0x2000u|code[c.pc-base+1u]),&v)) return false;
  row_adc(&c,v); c.pc+=2; n=4; break;
 case 0xb8ba: row_adc(&c,0x10); c.pc+=2; n=2; break;
 case 0xb8be:
  c.pc+=2; if(!(c.p&1u)) { c.pc+=2; n=4; } else n=2; break;
 case 0xb8c0:
  if(!rd(b,0x20b5,&v)) return false;
  ++v;
  if(!wr(b,0x20b5,v)) return false;
  nz(&c,v); c.pc+=2; n=6; break;
 case 0xb8b6: case 0xb8c2: {
  uint16_t want=c.pc==0xb8b6?0xb8f4u:0xb908u;
  if(!word(b,word(b,0x2003,0xba56)?(uint16_t)(0x21e1u-shift):(uint16_t)(0x21e4u-shift),want) ||
     !pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 }
 case 0xb913: case 0xb919:
  if(!rd(b,c.pc==0xb913?0x20ba:0x20bb,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb915: case 0xb91b: c.a&=7; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xb917: case 0xb91d:
  if(!wr(b,c.pc==0xb917?0x20ba:0x20bb,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb91f:
  if(!word(b,word(b,0x2003,0xba56)?(uint16_t)(0x21e3u-shift):(uint16_t)(0x21e6u-shift),
           word(b,0x2003,0xba56)?0xbac7u:0xb947u) ||
     !pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
bool theron_v1_startup_b920_row_tii(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3 && ratio!=12) ||
    !theron_v1_startup_b920_row_owns(b,c)) return false;
 uint16_t src,dst;
 if(c->pc==0xb8f8 || c->pc==0xb952) { src=0x20aa; dst=0x20b4; }
 else if(c->pc==0xb90c) { src=0x20b4; dst=0x20aa; }
 else return false;
 const uint8_t code[]={0x73,(uint8_t)src,(uint8_t)(src>>8),(uint8_t)dst,
   (uint8_t)(dst>>8),2,0};
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(c->pc+i),code[i])) return false;
 *t=(TheronV1NativeLoadedTia){.src=src,.dst=dst,.mode=3,.len=2,.ratio=ratio,
  .left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}

bool theron_v1_startup_b985_owns(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && !(c->p&0x28u) && (low_4e2c_frame(b) || jp_shape_bitmap_frame(b) || theron_v1_startup_low_jp_48_bitmap_frame(b)) && b->mpr[5]==0x70 &&
  (c->pc==0xb985 || c->pc==0xb98c || c->pc==0xb98e) &&
  word(b,0x2003,0xb92a) &&
  ((theron_v1_startup_low_jp_48_bitmap_frame(b) && c->sp==0xe6u && word(b,0x2001,0x48fe)) ||
   ((c->sp==0xe1 || (c->sp==0xe3 && theron_v1_startup_jp_shape_direct_frame(b))) &&
    jp_shape_bitmap_frame(b) && jp_shape_bitmap_ptr(b)) ||
   (c->sp==0xe7 && (word(b,0x2001,0x4e41) || word(b,0x2001,0x4e4f))) ||
   (c->sp==0xe4 && theron_v1_startup_jp_c100_bitmap_caller(b)));
}
bool theron_v1_startup_b985_tii(TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,unsigned ratio)
{
 static const uint8_t code[]={0x73,0x2c,0x2f,0xa7,0x20,0x15,0,0xa9,6,0x4c,0xa3,0x59};
 if(!t || t->active || (ratio!=3 && ratio!=12) || !theron_v1_startup_b985_owns(b,c) ||
    c->pc!=0xb985) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xb985u+i),code[i])) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2f2c,.dst=0x20a7,.mode=3,.len=21,.ratio=ratio,
  .left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
bool theron_v1_startup_b985_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x73,0x2c,0x2f,0xa7,0x20,0x15,0,0xa9,6,0x4c,0xa3,0x59};
 if(!cycles || !theron_v1_startup_b985_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xb985u+i),code[i])) return false;
 if(cpu->pc==0xb98c) { cpu->a=6; nz(cpu,cpu->a); cpu->pc=0xb98e; *cycles=2; return true; }
 if(cpu->pc==0xb98e) { cpu->pc=0x59a3; *cycles=4; return true; }
 return false;
}

/* The selected low-bank bitmap calls the shared pixel writer with
 * $B9DD on the stack, then resumes at $B9DE. */
uint16_t theron_v1_startup_us_c100_bitmap_caller(TheronV1SceneColdMappedBus *b)
{
 if(word(b,0x2001,0xc12f) && us_c100_ptr(b,0xc12f)) return 0xc12f;
 if(word(b,0x2001,0xc137) && us_c100_ptr(b,0xc137)) return 0xc137;
 return 0;
}
/* The second US outline reaches the pixel writer with its own
 * enclosing far frame and inline descriptor. */
bool theron_v1_startup_4e44_outline_pixel_frame(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]==0x6f && b->mpr[5]==0x70 &&
  b->mpr[6]==0x69 && b->mpr[7]==0 && eq(b,0x4036,0x50) &&
  us_outline_bitmap_frame(b) &&
  ((us_outline_inline_ptr(b,0x2001) && (word(b,0x2003,0xb9ad) ||
   eq(b,0x2003,0x38) || eq(b,0x2003,0x40))) || word(b,0x2003,0x4f38) || word(b,0x2003,0x4f40) || word(b,0x2003,0x4f13));
}
bool theron_v1_startup_4e44_pixel_frame(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  eq(b,0x4036,0x50) && (theron_v1_startup_4e44_outline_pixel_frame(b) ||
  (low_4e31_frame(b,0xe9,0) &&
  word(b,0x2003,0xb9ad) &&
  (word(b,0x2001,0x4e46) || word(b,0x2001,0x4e54) ||
   theron_v1_startup_us_c100_bitmap_caller(b))));
}
bool theron_v1_startup_4e44_pixel_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !cpu || cpu->pc!=0xb9dc ||
    cpu->sp!=(theron_v1_startup_4e44_outline_pixel_frame(b)?(0xdfu+theron_v1_startup_4e44_outline_shift(b)):
               theron_v1_startup_us_c100_bitmap_caller(b)?0xe4:0xe7) || (cpu->p&0x28u) ||
    !theron_v1_startup_4e44_pixel_frame(b) ||
    !eq(b,0xb9dc,0x44) || !eq(b,0xb9dd,0x46)) return false;
 TheronV1ColdCpu c=*cpu;
 if(!push(b,&c,0xb9) || !push(b,&c,0xdd)) return false;
 c.pc=0xba24; *cpu=c; *cycles=8; return true;
}

/* The live $4AA9 descriptor uses the same $59A5 routine while MPR6
 * still names $6A. The inline caller's saved pointer remains at $21E8.
 * This owner ends at the computed jump, without claiming its target. */
static bool us_wait_59a5_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[3]<0x68 ||
    b->mpr[3]>0x87 || b->mpr[4]!=0x70 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !eq(b,0x4036,0x50) ||
    !eq(b,0x4aa9,0x20) || !word(b,0x4aaa,0xbacd) ||
    !us_wait_bacd_stack(b)) return false;
 if(c->y<2u || c->y>0x54u || !eq(b,(uint16_t)(0x4aaau+c->y),0xff))
  return false;
 uint16_t target=(uint16_t)(0x4aabu+c->y);
 uint8_t lo,hi;
 if(!rd(b,0x21e8,&lo) || !rd(b,0x21e9,&hi)) return false;
 if(c->pc<=0x59b3 && !word(b,0x2001,0x4aab)) return false;
 if(c->pc==0x59b5 || c->pc==0x59b6) {
  if(!eq(b,0x2001,lo) || !eq(b,0x2002,0x4a)) return false;
 }
 if(c->pc==0x59b8 && !word(b,0x2001,(uint16_t)(lo|((unsigned)hi<<8))))
  return false;
 switch(c->pc) {
 case 0x59a5: return c->sp==0xe7 && c->a==c->y && word(b,0x2003,0xbad9);
 case 0x59a6: return c->sp==0xe7 && c->a==c->y && !(c->p&1u) &&
  word(b,0x2003,0xbad9);
 case 0x59a8: return c->sp==0xe7 && c->a==(uint8_t)target && word(b,0x2003,0xbad9);
 case 0x59aa: case 0x59ae: case 0x59b0:
  return c->sp==0xe7 && eq(b,0x2003,(uint8_t)target);
 case 0x59b2: return c->sp==0xe7 && word(b,0x2003,target);
 case 0x59b3: return c->sp==0xe8 && c->a==lo && word(b,0x2003,target);
 case 0x59b5: return c->sp==0xe8 && word(b,0x2003,target);
 case 0x59b6: return c->sp==0xe9 && c->a==hi && word(b,0x2003,target);
 case 0x59b8: return c->sp==0xe9 && word(b,0x2003,target);
 default: return false;
 }
}

/* $59A5 saves the computed destination in $03/$04, then recovers the
 * caller's $01/$02 from the stack before its indirect jump. */
bool theron_v1_startup_4e44_jump_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(us_wait_59a5_owns(b,c)) return true;
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 || !eq(b,0x4036,0x50)) return false;
 /* The second outline's inline terminator at $4EB8 produces $4EB9.
  * $21E4/$21E5 contain the arbitrary saved $01/$02, not a return. */
 if(us_outline_far_frame(b,0x21e6) && eq(b,0x4eb8,0xff) &&
    eq(b,0x4eb9,0xa6) && eq(b,0x4eba,0x8b) &&
    ((c->pc==0x59a5 || c->pc==0x59a6 || c->pc==0x59a8 ||
      c->pc==0x59aa || c->pc==0x59ae || c->pc==0x59b0 || c->pc==0x59b2)
      ? word(b,0x2001,0x4eab) : word(b,0x2003,0x4eb9))) {
  uint8_t lo,hi;
  if(!rd(b,0x21e4,&lo) || !rd(b,0x21e5,&hi)) return false;
  switch(c->pc) {
  case 0x59a5: return c->sp==0xe3 && c->a==0x0e &&
   word(b,0x2001,0x4eab) && word(b,0x2003,0xbad9);
  case 0x59a6: return c->sp==0xe3 && c->a==0x0e && word(b,0x2001,0x4eab);
  case 0x59a8: return c->sp==0xe3 && c->a==0xb9 && word(b,0x2001,0x4eab);
  case 0x59aa: case 0x59ae: case 0x59b0: case 0x59b2:
   return c->sp==0xe3 && word(b,0x2001,0x4eab) && eq(b,0x2003,0xb9) &&
    (c->pc!=0x59b2 || eq(b,0x2004,0x4e));
  case 0x59b3: return c->sp==0xe4 && c->a==lo && word(b,0x2003,0x4eb9);
  case 0x59b5: return c->sp==0xe4 && eq(b,0x2001,lo) && word(b,0x2003,0x4eb9);
  case 0x59b6: return c->sp==0xe5 && c->a==hi && eq(b,0x2001,lo) &&
   word(b,0x2003,0x4eb9);
  case 0x59b8: return c->sp==0xe5 && word(b,0x2001,(uint16_t)(lo|((unsigned)hi<<8))) &&
   word(b,0x2003,0x4eb9);
  default: return false;
  }
 }
 if(us_outline_bitmap_frame(b) && (word(b,0x2001,0x4f0d) ||
    ((c->pc==0x59b5 || c->pc==0x59b6 || c->pc==0x59b8) && word(b,0x2003,0x4f13)))) {
  unsigned shift=theron_v1_startup_4e44_outline_shift(b);
  uint8_t sp=(uint8_t)(0xdfu+shift),lo,hi;
  if(!rd(b,(uint16_t)(0x21e0u+shift),&lo) ||
     !rd(b,(uint16_t)(0x21e1u+shift),&hi)) return false;
  switch(c->pc) {
  case 0x59a5: return c->sp==sp && word(b,0x2003,0xb9ad);
  case 0x59a6: return c->sp==sp;
  case 0x59a8: return c->sp==sp;
  case 0x59aa: case 0x59ae: case 0x59b0: case 0x59b2:
   return c->sp==sp && eq(b,0x2003,0x13) &&
    (c->pc!=0x59b2 || eq(b,0x2004,0x4f));
  case 0x59b3: case 0x59b5:
   return c->sp==(uint8_t)(sp+1u) && word(b,0x2003,0x4f13);
  case 0x59b6: return c->sp==(uint8_t)(sp+2u) && eq(b,0x2001,lo) &&
   word(b,0x2003,0x4f13);
  case 0x59b8: return c->sp==(uint8_t)(sp+2u) &&
   word(b,0x2001,(uint16_t)(lo|((unsigned)hi<<8))) && word(b,0x2003,0x4f13);
  default: return false;
  }
 }
 if(!low_4e31_frame(b,0xe9,0)) return false;
 unsigned off;
 switch(c->pc) {
 case 0x59a5: case 0x59a6: case 0x59a8: case 0x59aa:
 case 0x59ac: case 0x59ae: case 0x59b0: case 0x59b2:
  off=0; break;
 case 0x59b3: case 0x59b5: off=1; break;
 case 0x59b6: case 0x59b8: off=2; break;
 default: return false;
 }
 bool sprite=us_c100_frame(b);
 if(c->sp!=(uint8_t)(0xe7u+off-(sprite?3u:0u))) return false;
 if(sprite) {
  uint16_t caller=0;
  if(c->pc<=0x59b3) {
   if(word(b,0x2001,0xc12f) && us_c100_ptr(b,0xc12f)) caller=0xc12f;
   else if(word(b,0x2001,0xc137) && us_c100_ptr(b,0xc137)) caller=0xc137;
   else return false;
   if(c->pc<=0x59a8 && !word(b,0x2003,0xb9ad)) return false;
   if(c->pc>=0x59aa && !eq(b,0x2003,(uint8_t)(caller+6u))) return false;
   if(c->pc>=0x59b2 && !word(b,0x2003,(uint16_t)(caller+6u))) return false;
  } else {
   if(!word(b,0x2003,0xc135) && !word(b,0x2003,0xc13d)) return false;
   if(c->pc!=0x59b8 && !eq(b,0x2002,0xc1)) return false;
  }
  return c->pc!=0x59a5 || c->a==6;
 }
 /* $5983 saves the previous $01/$02, then replaces it with the
  * inline descriptor pointer. The saved pointer can be any value.
  * After the first PLA/STA, $01 no longer names the descriptor. */
 uint8_t low=0;
 if(c->pc<=0x59b3) {
  if(!eq(b,0x2002,0x4e) || !rd(b,0x2001,&low) ||
     (low!=0x46 && low!=0x54 && low!=0x5e && low!=0x72)) return false;
  if(low==0x72 && !eq(b,0x4e73,0x16)) return false;
  uint16_t caller=(uint16_t)(0x4e00u|low);
  if(c->pc<=0x59a8 && !word(b,0x2003,(low==0x5e || low==0x72)?0xbad9:0xb9ad)) return false;
  if(c->pc>=0x59aa && !eq(b,0x2003,(uint8_t)(caller+6u))) return false;
  if(c->pc>=0x59b2 && !word(b,0x2003,(uint16_t)(caller+6u))) return false;
 } else {
  if(!word(b,0x2003,0x4e4c) && !word(b,0x2003,0x4e5a) &&
     !word(b,0x2003,0x4e64) && !word(b,0x2003,0x4e78)) return false;
  if(c->pc!=0x59b8 && !eq(b,0x2002,0x4e)) return false;
 }
 if(c->pc==0x59a5 && c->a!=6) return false;
 return true;
}
bool theron_v1_startup_4e44_jump_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x18,0x65,0x01,0x85,0x03,0x90,0x02,
  0xe6,0x02,0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20};
 if(!cycles || !theron_v1_startup_4e44_jump_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0x59a5u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0x59a5: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x59a6: {
  if(!rd(b,0x2001,&v)) return false;
  uint8_t a=c.a; unsigned sum=(unsigned)a+v+(c.p&1u); c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(a^v)&(a^c.a)&0x80u)?0x40u:0u)); nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 0x59a8: if(!wr(b,0x2003,c.a)) return false; c.pc+=2; n=4; break;
 case 0x59aa:
  c.pc+=2; if(!(c.p&1u)) { c.pc+=2; n=4; } else n=2; break;
 case 0x59ac:
  if(!rd(b,0x2002,&v)) return false;
  ++v; if(!wr(b,0x2002,v)) return false; nz(&c,v); c.pc+=2; n=6; break;
 case 0x59ae: if(!rd(b,0x2002,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0x59b0: if(!wr(b,0x2004,c.a)) return false; c.pc+=2; n=4; break;
 case 0x59b2: case 0x59b5:
  if(!pop(b,&c,&c.a)) return false;
  nz(&c,c.a); ++c.pc; n=4; break;
 case 0x59b3: case 0x59b6:
  if(!wr(b,c.pc==0x59b3?0x2001:0x2002,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x59b8:
  if(!rd(b,0x2003,&lo) || !rd(b,0x2004,&hi) ||
     !( (b->mpr[6]==0x6a && cpu->y && cpu->y<=0x54u &&
         (lo|((unsigned)hi<<8))==0x4aabu+cpu->y && us_wait_bacd_stack(b)) ||
       (hi==0x4e && (lo==0x4c || lo==0x5a || lo==0x64 || lo==0x78)) ||
       (hi==0xc1 && (lo==0x35 || lo==0x3d) && us_c100_frame(b)) ||
       (hi==0x4e && lo==0xb9 && us_outline_far_frame(b,0x21e6)) ||
       (hi==0x4f && lo==0x13 && us_outline_far_frame(b,0x21e6)))) return false;
  c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The second outline dispatches to this bank-$6F table setup.
 * The first BSR is a separate source boundary. */
bool theron_v1_startup_4eb9_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 || !eq(b,0x4036,0x50)) return false;
 bool outline=b->mpr[3]==0x6f && b->mpr[4]==0x70 &&
  us_outline_far_frame(b,0x21e6) && c->sp==0xe5;
 bool extent=b->mpr[3]==0x74 && b->mpr[4]==0x79 && c->sp==0xe7 &&
  extent_4e31_frame(b,0xe7,0) && eq(b,0x4eb8,0xff) && word(b,0x2003,0x4eb9);
 if(!outline && !extent) return false;
 switch(c->pc) {
 case 0x4eb9: case 0x4ebb: case 0x4ebe: case 0x4ec1:
 case 0x4ec3: case 0x4ec6: break;
 default: return false;
 }
 uint32_t hash=2166136261u;
 for(unsigned i=0;i<15;i++) {
  uint8_t v;
  if(!rd(b,(uint16_t)(0x4eb9u+i),&v)) return false;
  hash=(hash^v)*16777619u;
 }
 return hash==0x3b97729du;
}
bool theron_v1_startup_4eb9_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !theron_v1_startup_4eb9_owns(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
 switch(c.pc) {
 case 0x4eb9: if(!rd(b,0x208b,&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 0x4ebb: if(!rd(b,(uint16_t)(0x4f41u+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4ebe: if(!wr(b,0x4f3b,c.a)) return false;
  c.pc+=3; n=5; break;
 case 0x4ec1: c.x=0x34; nz(&c,c.x); c.pc+=2; n=2; break;
 case 0x4ec3: if(!rd(b,0x28b4,&v)) return false;
  c.a=v; nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4ec6: if(!push(b,&c,0x4e) || !push(b,&c,0xc7)) return false;
  c.pc=0x4f16; n=8; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* First table-setup BSR from the second outline. The routine patches
 * its inline transfer descriptors before calling the transfer gateway. */
bool theron_v1_startup_4f16_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 || !eq(b,0x4036,0x50)) return false;
 bool outline=b->mpr[3]==0x6f && b->mpr[4]==0x70 && c->sp==0xe3 &&
  us_outline_descriptor_frame(b) && us_outline_far_frame(b,0x21e6);
 bool extent=b->mpr[3]==0x74 && b->mpr[4]==0x79 && c->sp==0xe5 &&
  extent_4e31_frame(b,0xe7,0) &&
  (word(b,0x21e6,0x4ec7) || word(b,0x21e6,0x4ece) || word(b,0x21e6,0x4ed5));
 if(!outline && !extent) return false;
 switch(c->pc) {
 case 0x4f16: case 0x4f19: case 0x4f1c: case 0x4f1f: case 0x4f21:
 case 0x4f22: case 0x4f24: case 0x4f27: case 0x4f29: case 0x4f2a:
 case 0x4f2d: break;
 default: return false;
 }
 uint32_t hash=2166136261u;
 for(unsigned i=0;i<29;i++) {
  uint8_t v;
  if(!rd(b,(uint16_t)(0x4f16u+i),&v)) return false;
  hash=(hash^v)*16777619u;
 }
 return hash==0x46db8a8eu;
}
bool theron_v1_startup_4f16_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !theron_v1_startup_4f16_owns(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
 switch(c.pc) {
 case 0x4f16: case 0x4f19:
  if(!wr(b,c.pc==0x4f16?0x4f3c:0x4f34,c.x)) return false;
  c.pc+=3; n=5; break;
 case 0x4f1c: if(!wr(b,0x4f3f,c.a)) return false; c.pc+=3; n=5; break;
 case 0x4f1f: c.a^=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4f21: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x4f22: {
  uint8_t a=c.a; unsigned sum=(unsigned)a+0x1cu+(c.p&1u);
  c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(a^0x1cu)&(a^c.a)&0x80u)?0x40u:0u));
  nz(&c,c.a); c.pc+=2; n=2; break;
 }
 case 0x4f24: case 0x4f2d:
  if(!wr(b,c.pc==0x4f24?0x4f3d:0x4f37,c.a)) return false;
  c.pc+=3; n=5; break;
 case 0x4f27: c.a=0x19; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4f29: c.p|=1u; ++c.pc; n=2; break;
 case 0x4f2a: {
  if(!rd(b,0x4f3f,&v)) return false;
  uint8_t a=c.a; int diff=(int)a-(int)v-(int)((c.p&1u)?0:1);
  c.a=(uint8_t)diff;
  c.p=(uint8_t)((c.p&~0x41u)|(diff>=0?1u:0u)|
    (((a^v)&(a^c.a)&0x80u)?0x40u:0u));
  nz(&c,c.a); c.pc+=3; n=5; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* US combined-coordinate outline follows the third rectangle. The
 * inline descriptor and the outer BSR have distinct return addresses. */
static bool us_outline_combined_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[3]!=0x6f ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !eq(b,0x4036,0x50) || !us_outline_far_frame(b,0x21e6)) return false;
 switch(c->pc) {
 case 0x4ed6: case 0x4ed9: case 0x4edc: case 0x4ede: case 0x4ee0:
  if(c->sp!=0xe5 || !word(b,0x2003,0x4f40)) return false;
  break;
 case 0x4ee2: case 0x4ee5: case 0x4ee8: case 0x4eea: case 0x4eec:
 case 0x4eee: case 0x4ef1: case 0x4ef4: case 0x4ef6: case 0x4ef8: case 0x4efb: case 0x4efd:
  if(c->sp!=0xe5 || !word(b,0x2003,0x4f13)) return false;
  break;
 case 0x4eff: case 0x4f01: case 0x4f03: case 0x4f05: case 0x4f08: case 0x4f0b:
  if(!((c->sp==0xe3 && (word(b,0x21e4,0x4ee1) ||
                           word(b,0x21e4,0x4eed))) || c->sp==0xe5)) return false;
  break;
 case 0x4f13: case 0x4f15:
  if(!word(b,0x2003,0x4f13) ||
     !((c->sp==0xe3 && (word(b,0x21e4,0x4ee1) ||
                        word(b,0x21e4,0x4eed))) || c->sp==0xe5)) return false;
  break;
 default: return false;
 }
 /* Immutable instructions only. The five bytes after JSR are modified
  * by the combined-coordinate setup before the bitmap call. */
 static const uint8_t before[]={0xad,0x8c,0x2d,0x0d,0x8b,0x2d,
  0xa2,0x09,0xa0,0x08,0x44,0x1d,0xad,0x8e,0x2d,0x0d,0x8d,0x2d,
  0xa2,0x08,0xa0,0x0f,0x44,0x11,0xad,0x89,0x2d,0x0d,0x8a,0x2d,
  0xd0,0x05,0xa6,0x8b,0xbd,0xc8,0x29,0xa2,0x0d,0xa0,0x16,
  0xc9,0x00,0xd0,0x02,0xa2,0x01,0x8e,0x0e,0x4f,0x8c,0x10,
  0x4f,0x20,0xae,0x48};
 for(unsigned i=0;i<sizeof before;i++)
  if(!eq(b,(uint16_t)(0x4ed6u+i),before[i])) return false;
 return eq(b,0x4f13,0xa6) && eq(b,0x4f14,0x8b) && eq(b,0x4f15,0x60);
}
static bool us_outline_combined_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !us_outline_combined_owns(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0x4ed6: case 0x4ee2: case 0x4eee:
  if(!rd(b,c.pc==0x4ed6?0x2d8c:c.pc==0x4ee2?0x2d8e:0x2d89,&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4ed9: case 0x4ee5: case 0x4ef1:
  if(!rd(b,c.pc==0x4ed9?0x2d8b:c.pc==0x4ee5?0x2d8d:0x2d8a,&v)) return false;
  c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4edc: case 0x4ee8: case 0x4efb:
  c.x=c.pc==0x4edc?9:c.pc==0x4ee8?8:13; nz(&c,c.x); c.pc+=2; n=2; break;
 case 0x4ede: case 0x4eea: case 0x4efd:
  c.y=c.pc==0x4ede?8:c.pc==0x4eea?15:22; nz(&c,c.y); c.pc+=2; n=2; break;
 case 0x4ee0: case 0x4eec: {
  uint16_t ret=(uint16_t)(c.pc+1u);
  if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
  c.pc=0x4eff; n=8; break;
 }
 case 0x4ef4:
  c.pc+=(c.p&2u)?2u:7u; n=(c.p&2u)?2u:4u; break;
 case 0x4ef6: if(!rd(b,0x208b,&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 0x4ef8: if(!rd(b,(uint16_t)(0x29c8u+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4eff: nz(&c,c.a); c.p|=1u; c.pc+=2; n=2; break;
 case 0x4f01: c.pc+=(c.p&2u)?2u:4u; n=(c.p&2u)?2u:4u; break;
 case 0x4f03: c.x=1; nz(&c,c.x); c.pc+=2; n=2; break;
 case 0x4f05: case 0x4f08:
  if(!wr(b,c.pc==0x4f05?0x4f0e:0x4f10,c.pc==0x4f05?c.x:c.y)) return false;
  c.pc+=3; n=5; break;
 case 0x4f0b:
  if(!push(b,&c,0x4f) || !push(b,&c,0x0d)) return false;
  c.pc=0x48ae; n=7; break;
 case 0x4f13: if(!rd(b,0x208b,&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 0x4f15: {
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  uint16_t raw=(uint16_t)(lo|((unsigned)hi<<8));
  if(raw!=0x4ee1 && raw!=0x4eed && raw!=0x4627) return false;
  c.pc=(uint16_t)(raw+1u); n=7; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* First patched descriptor calls the bitmap gateway. Retain the inline
 * return $4F32 and enclosing $4EC7/$4627 frame. */
bool theron_v1_startup_4f30_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(us_outline_combined_owns(b,c)) return true;
 if(b && b->bound && c && !(c->p&0x28u) && b->mpr[0]==0xff &&
    b->mpr[1]==0xf8 && b->mpr[2]==0x68 && b->mpr[3]==0x74 &&
    b->mpr[4]==0x79 && b->mpr[5]==0x70 && b->mpr[6]==0x69 &&
    b->mpr[7]==0 && eq(b,0x4036,0x50) && extent_4e31_frame(b,0xe7,0)) {
  static const uint8_t head[]={0xad,0x8e,0x2d,0x0d,0x8d,0x2d,0xa2,0x08,
   0xa0,0x0f,0x44,0x11,0xad,0x89,0x2d,0x0d,0x8a,0x2d,0xd0,0x05,
   0xa6,0x8b,0xbd,0xc8,0x29,0xa2,0x0d,0xa0,0x16};
  bool code=true;
  for(unsigned i=0;i<sizeof head;i++) code=code && eq(b,(uint16_t)(0x4ee2u+i),head[i]);
  if(code && c->sp==0xe7 && extent_bitmap_bsr_frame(b)) switch(c->pc) {
   case 0x4ee2: case 0x4ee5: case 0x4ee8: case 0x4eea: case 0x4eec:
   case 0x4eee: case 0x4ef1: case 0x4ef4: case 0x4ef6: case 0x4ef8:
   case 0x4efb: case 0x4efd: return true;
   default: break;
  }
 }

 /* The first extent command follows the rectangle setup. The BSR
  * adds a return above the unchanged enclosing extent frame. */
 if(b && b->bound && c && !(c->p&0x28u) && b->mpr[0]==0xff &&
    b->mpr[1]==0xf8 && b->mpr[2]==0x68 && b->mpr[3]==0x74 &&
    b->mpr[4]==0x79 && b->mpr[5]==0x70 && b->mpr[6]==0x69 &&
    b->mpr[7]==0 && eq(b,0x4036,0x50) && extent_4e31_frame(b,0xe7,0) &&
    (word(b,0x21e6,0x4ec7) || word(b,0x21e6,0x4ece) ||
     word(b,0x21e6,0x4ed5) || (c->sp==0xe5 && extent_bitmap_bsr_frame(b)) ||
     (c->sp==0xe7 && word(b,0x21e6,0x4eed) && extent_bitmap_bsr_frame(b)))) {
  static const uint8_t head[]={0xad,0x8c,0x2d,0x0d,0x8b,0x2d,
                               0xa2,0x09,0xa0,0x08,0x44,0x1d};
  static const uint8_t sub[]={0xc9,0x00,0xd0,0x02,0xa2,0x01,0x8e,0x0e,
                              0x4f,0x8c,0x10,0x4f,0x20,0xae,0x48};
  bool code=true;
  for(unsigned i=0;i<sizeof head;i++) code=code && eq(b,(uint16_t)(0x4ed6u+i),head[i]);
  for(unsigned i=0;i<sizeof sub;i++) code=code && eq(b,(uint16_t)(0x4effu+i),sub[i]);
  if(code) {
   switch(c->pc) {
   case 0x4ed6: case 0x4ed9: case 0x4edc: case 0x4ede: case 0x4ee0:
    if(c->sp==0xe7) return true; break;
   case 0x4eff: case 0x4f01: case 0x4f03: case 0x4f05: case 0x4f08: case 0x4f0b:
    if(c->sp==0xe5 && extent_bitmap_bsr_frame(b)) return true;
    if(c->sp==0xe7) return true;
    break;
   default: break;
   }
  }
 }
 /* The second extent falls through the bitmap call without a BSR
  * return. The mapper's saved registers and JSR return are two bytes
  * higher than on the nested first pass. */
 if(b && b->bound && c && !(c->p&0x28u) && b->mpr[0]==0xff &&
    b->mpr[1]==0xf8 && b->mpr[2]==0x68 && b->mpr[3]==0x74 &&
    b->mpr[4]==0x79 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
    eq(b,0x4036,0x50) && extent_bitmap_direct_frame(b) &&
    eq(b,0x48ae,0xa9) && eq(b,0x48af,8) && eq(b,0x48b0,0x20) &&
    word(b,0x48b1,0x4501) && eq(b,0x48b3,0x4c) &&
    word(b,0x48b4,0xb9a3)) {
  static const uint8_t map[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
  bool code=true;
  for(unsigned k=0;k<sizeof map;k++) code=code && eq(b,(uint16_t)(0x4501u+k),map[k]);
  uint8_t v=0;
  bool mapped=rd(b,0x2000,&v) && b->mpr[5]==(uint8_t)(v+8u);
  bool bank=b->mpr[5]==0x70;
  if(code) switch(c->pc) {
  case 0x48ae: case 0x48b0: case 0x48b3:
   if(bank && c->sp==0xe5) return true; break;
  case 0x4501:
   if(bank && c->sp==0xe3 && word(b,0x21e4,0x48b2)) return true; break;
  case 0x4502:
   if(bank && c->sp==0xe2 && word(b,0x21e4,0x48b2)) return true; break;
  case 0x4503: case 0x4504: case 0x4506:
   if(bank && c->sp==0xe1 && word(b,0x21e4,0x48b2)) return true; break;
  case 0x4508:
   if(mapped && c->sp==0xe1 && word(b,0x21e4,0x48b2)) return true; break;
  case 0x4509:
   if(mapped && c->sp==0xe2 && word(b,0x21e4,0x48b2)) return true; break;
  case 0x450a:
   if(mapped && c->sp==0xe3 && word(b,0x21e4,0x48b2)) return true; break;
  default: break;
  }
 }
 /* The extent's setup calls the same bank mapper. Its outer
  * return stays at $21E6 while the mapper saves P and A below it. */
 if(b && b->bound && c && !(c->p&0x28u) && b->mpr[0]==0xff &&
    b->mpr[1]==0xf8 && b->mpr[2]==0x68 && b->mpr[3]==0x74 &&
    b->mpr[4]==0x79 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
    eq(b,0x4036,0x50) && extent_4e31_frame(b,0xe7,0) &&
    (word(b,0x21e6,0x4ec7) || word(b,0x21e6,0x4ece) ||
     word(b,0x21e6,0x4ed5) || extent_bitmap_bsr_frame(b)) &&
    eq(b,0x4f30,0x20) && word(b,0x4f31,0x48ae) &&
    eq(b,0x4f38,0x20) && word(b,0x4f39,0x48ae) &&
    eq(b,0x48ae,0xa9) && eq(b,0x48af,8) && eq(b,0x48b0,0x20) &&
    word(b,0x48b1,0x4501) && eq(b,0x48b3,0x4c) &&
    word(b,0x48b4,0xb9a3)) {
  static const uint8_t map[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
  bool code=true;
  for(unsigned k=0;k<sizeof map;k++) code=code && eq(b,(uint16_t)(0x4501u+k),map[k]);
  if(code) {
   uint8_t v=0;
   bool mapped=rd(b,0x2000,&v) && b->mpr[5]==(uint8_t)(v+8u);
   bool bank=b->mpr[5]==0x70;
   bool ret=word(b,0x21e4,0x4f32) || word(b,0x21e4,0x4f3a) ||
           (word(b,0x21e4,0x4f0d) && extent_bitmap_bsr_frame(b));
   switch(c->pc) {
   case 0x4ec8: case 0x4eca: case 0x4ecd:
   case 0x4ecf: case 0x4ed1: case 0x4ed4: {
    static const uint8_t loop[]={0xa2,0x3a,0xad,0xb5,0x28,0x44,0x47,
                                 0xa2,0x40,0xad,0xb6,0x28,0x44,0x40};
    bool code=true;
    for(unsigned i=0;i<sizeof loop;i++) code=code && eq(b,(uint16_t)(0x4ec8u+i),loop[i]);
    if(bank && c->sp==0xe7 && code) return true;
    break;
   }
   case 0x4f40:
    if(bank && c->sp==0xe5 && eq(b,0x4f40,0x60) &&
       (word(b,0x21e6,0x4ec7) || word(b,0x21e6,0x4ece) ||
        word(b,0x21e6,0x4ed5))) return true;
    break;
   case 0x4f30: case 0x4f38: if(bank && c->sp==0xe5) return true; break;
   case 0x48ae: case 0x48b0:
    if(bank && c->sp==0xe3 && ret) return true; break;
   case 0x4501:
    if(bank && c->sp==0xe1 && word(b,0x21e2,0x48b2) && ret) return true; break;
   case 0x4502:
    if(bank && c->sp==0xe0 && word(b,0x21e2,0x48b2) && ret) return true; break;
   case 0x4503: case 0x4504: case 0x4506:
    if(bank && c->sp==0xdf && word(b,0x21e2,0x48b2) && ret) return true; break;
   case 0x4508:
    if(mapped && c->sp==0xdf && word(b,0x21e2,0x48b2) && ret) return true; break;
   case 0x4509:
    if(mapped && c->sp==0xe0 && word(b,0x21e2,0x48b2) && ret) return true; break;
   case 0x450a:
    if(mapped && c->sp==0xe1 && word(b,0x21e2,0x48b2) && ret) return true; break;
   case 0x48b3: if(mapped && c->sp==0xe3 && ret) return true; break;
   default: break;
   }
  }
 }
 /* The combined outline's JSR has an additional BSR frame on the
  * first two iterations and falls through on the third. */
 if(b && b->bound && c && !(c->p&0x28u) && b->mpr[0]==0xff &&
    b->mpr[1]==0xf8 && b->mpr[2]==0x68 && b->mpr[3]==0x6f &&
    b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
    eq(b,0x4036,0x50) && us_outline_bitmap_frame(b) &&
    eq(b,0x4f0b,0x20) && word(b,0x4f0c,0x48ae)) {
  unsigned extra=theron_v1_startup_4e44_outline_shift(b)-2u;
  if(us_outline_inline_ptr(b,(uint16_t)(0x21e2u+extra)) &&
     word(b,(uint16_t)(0x21e2u+extra),0x4f0d)) {
   static const uint8_t setup[]={0xa9,8,0x20,0x01,0x45,0x4c,0xa3,0xb9};
   static const uint8_t map[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
   bool code=true;
   for(unsigned k=0;k<sizeof setup;k++) code=code && eq(b,(uint16_t)(0x48aeu+k),setup[k]);
   for(unsigned k=0;k<sizeof map;k++) code=code && eq(b,(uint16_t)(0x4501u+k),map[k]);
   if(code) switch(c->pc) {
   case 0x48ae: case 0x48b0: case 0x48b3:
    if(c->sp==0xe1u+extra) return true;
    break;
   case 0x4501: case 0x450a:
    if(c->sp==0xdfu+extra && word(b,(uint16_t)(0x21e0u+extra),0x48b2)) return true;
    break;
   case 0x4502: case 0x4509:
    if(c->sp==0xdeu+extra && word(b,(uint16_t)(0x21e0u+extra),0x48b2)) return true;
    break;
   case 0x4503: case 0x4504: case 0x4506: case 0x4508:
    if(c->sp==0xddu+extra && word(b,(uint16_t)(0x21e0u+extra),0x48b2)) return true;
    break;
   default: break;
   }
  }
 }
 if(b && b->bound && c && !(c->p&0x28u) &&
    b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x68 &&
    b->mpr[3]==0x6f && b->mpr[5]==0x70 && b->mpr[6]==0x69 &&
    b->mpr[7]==0 && eq(b,0x4036,0x50) && us_outline_far_frame(b,0x21e6) &&
    eq(b,0x4f40,0x60) && eq(b,0x4ec8,0xa2) && eq(b,0x4ec9,0x3a) &&
    eq(b,0x4eca,0xad) && word(b,0x4ecb,0x28b5) &&
    eq(b,0x4ecd,0x44) && eq(b,0x4ece,0x47)) {
  if(c->pc==0x4f40 && c->sp==0xe3 && us_outline_descriptor_frame(b)) return true;
  if((c->pc==0x4ec8 || c->pc==0x4eca || c->pc==0x4ecd ||
      c->pc==0x4ecf || c->pc==0x4ed1 || c->pc==0x4ed4) && c->sp==0xe5)
   return true;
 }
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[3]!=0x6f ||
    b->mpr[4]!=0x70 || b->mpr[5]!=0x70 || b->mpr[6]!=0x69 ||
    b->mpr[7]!=0 || !eq(b,0x4036,0x50) ||
    !us_outline_descriptor_frame(b) || !us_outline_far_frame(b,0x21e6) ||
    !eq(b,0x4f30,0x20) || !word(b,0x4f31,0x48ae) ||
    !eq(b,0x4f38,0x20) || !word(b,0x4f39,0x48ae) ||
    !eq(b,0x48ae,0xa9) || !eq(b,0x48af,8) ||
    !eq(b,0x48b0,0x20) || !word(b,0x48b1,0x4501) ||
    !eq(b,0x48b3,0x4c) || !word(b,0x48b4,0xb9a3)) return false;
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
 for(unsigned k=0;k<sizeof map;k++) if(!eq(b,(uint16_t)(0x4501u+k),map[k])) return false;
 switch(c->pc) {
 case 0x4f30: case 0x4f38: return c->sp==0xe3;
 case 0x48ae: case 0x48b0: return c->sp==0xe1 && (word(b,0x21e2,0x4f32) || word(b,0x21e2,0x4f3a));
 case 0x4501: case 0x450a:
  return c->sp==0xdf && word(b,0x21e0,0x48b2) && (word(b,0x21e2,0x4f32) || word(b,0x21e2,0x4f3a));
 case 0x4502: case 0x4509:
  return c->sp==0xde && word(b,0x21e0,0x48b2) && (word(b,0x21e2,0x4f32) || word(b,0x21e2,0x4f3a));
 case 0x4503: case 0x4504: case 0x4506: case 0x4508:
  return c->sp==0xdd && word(b,0x21e0,0x48b2) && (word(b,0x21e2,0x4f32) || word(b,0x21e2,0x4f3a));
 case 0x48b3: return c->sp==0xe1 && (word(b,0x21e2,0x4f32) || word(b,0x21e2,0x4f3a));
 default: return false;
 }
}
bool theron_v1_startup_4f30_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(us_outline_combined_owns(b,cpu)) return us_outline_combined_step(b,cpu,cycles);
 if(!cycles || !theron_v1_startup_4f30_owns(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi,v;
 switch(c.pc) {
 case 0x4ee2: case 0x4ee5:
  if(!rd(b,c.pc==0x4ee2?0x2d8e:0x2d8d,&v)) return false;
  c.a=c.pc==0x4ee2?v:(uint8_t)(c.a|v); nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4ee8: c.x=8; nz(&c,c.x); c.pc+=2; n=2; break;
 case 0x4eea: c.y=15; nz(&c,c.y); c.pc+=2; n=2; break;
 case 0x4eec:
  if(!push(b,&c,0x4e) || !push(b,&c,0xed)) return false;
  c.pc=0x4eff; n=8; break;
 case 0x4eee: case 0x4ef1:
  if(!rd(b,c.pc==0x4eee?0x2d89:0x2d8a,&v)) return false;
  c.a=c.pc==0x4eee?v:(uint8_t)(c.a|v); nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4ef4: c.pc=(c.p&2u)?0x4ef6:0x4efb; n=(c.p&2u)?2:4; break;
 case 0x4ef6:
  if(!rd(b,0x208b,&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 0x4ef8:
  if(!rd(b,(uint16_t)(0x29c8u+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4efb: c.x=13; nz(&c,c.x); c.pc+=2; n=2; break;
 case 0x4efd: c.y=22; nz(&c,c.y); c.pc+=2; n=2; break;
 case 0x4ed6: case 0x4ed9:
  if(!rd(b,c.pc==0x4ed6?0x2d8c:0x2d8b,&v)) return false;
  c.a=c.pc==0x4ed6?v:(uint8_t)(c.a|v); nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4edc: c.x=9; nz(&c,c.x); c.pc+=2; n=2; break;
 case 0x4ede: c.y=8; nz(&c,c.y); c.pc+=2; n=2; break;
 case 0x4ee0:
  if(!push(b,&c,0x4e) || !push(b,&c,0xe1)) return false;
  c.pc=0x4eff; n=8; break;
 case 0x4eff:
  c.p=(uint8_t)((c.p&~1u)|1u); nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4f01: c.pc=(c.p&2u)?0x4f03:0x4f05; n=(c.p&2u)?2:4; break;
 case 0x4f03: c.x=1; nz(&c,c.x); c.pc+=2; n=2; break;
 case 0x4f05: case 0x4f08:
  if(!wr(b,c.pc==0x4f05?0x4f0e:0x4f10,c.pc==0x4f05?c.x:c.y)) return false;
  c.pc+=3; n=5; break;
 case 0x4f0b:
  if(!push(b,&c,0x4f) || !push(b,&c,0x0d)) return false;
  c.pc=0x48ae; n=7; break;
 case 0x4f40:
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
     ((lo|((unsigned)hi<<8))!=0x4ec7 && (lo|((unsigned)hi<<8))!=0x4ece &&
      (lo|((unsigned)hi<<8))!=0x4ed5)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 case 0x4ec8: c.x=0x3a; nz(&c,c.x); c.pc+=2; n=2; break;
 case 0x4eca:
  if(!rd(b,0x28b5,&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4ecd:
  if(!push(b,&c,0x4e) || !push(b,&c,0xce)) return false;
  c.pc=0x4f16; n=8; break;
 case 0x4ecf:
  c.x=0x40; nz(&c,c.x); c.pc+=2; n=2; break;
 case 0x4ed1:
  if(!rd(b,0x28b6,&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4ed4:
  if(!push(b,&c,0x4e) || !push(b,&c,0xd5)) return false;
  c.pc=0x4f16; n=8; break;
 case 0x4f30: case 0x4f38:
  if(!push(b,&c,0x4f) || !push(b,&c,c.pc==0x4f30?0x32:0x3a)) return false;
  c.pc=0x48ae; n=7; break;
 case 0x48ae: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x48b0:
  if(!push(b,&c,0x48) || !push(b,&c,0xb2)) return false;
  c.pc=0x4501; n=7; break;
 case 0x4501: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false;
  ++c.pc; n=3; break;
 case 0x4502: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 0x4503: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x4504: {
  if(!rd(b,0x2000,&v)) return false;
  unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(c.a^v)&(c.a^a)&0x80u)?0x40u:0u));
  c.a=a; nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 0x4506:
  if(!rd(b,0x2000,&v) || c.a!=(uint8_t)(v+8u) ||
     !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
  c.pc+=2; n=5; break;
 case 0x4508: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
 case 0x4509: if(!pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
 case 0x450a:
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
     (uint16_t)(lo|((unsigned)hi<<8))!=0x48b2) return false;
  c.pc=0x48b3; n=7; break;
 case 0x48b3:
  if(!rd(b,0x2000,&v) || b->mpr[5]!=(uint8_t)(v+8u)) return false;
  c.pc=0xb9a3; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The indirect jump lands on one of two US instructions in bank $68.
 * The saved outer frame survives the call into bank $70. */
bool theron_v1_startup_4e44_post_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(b && b->bound && c && !(c->p&0x28u) && b->mpr[0]==0xff &&
    b->mpr[1]==0xf8 && b->mpr[2]==0x68 && b->mpr[5]==0x70 &&
    b->mpr[6]==0x69 && b->mpr[7]==0 && eq(b,0x4036,0x50)) {
  /* The selected extent returns here with the $4EE1 BSR frame
   * above the unchanged enclosing extent frame. */
  if((c->pc==0x4f13 || c->pc==0x4f15) && c->sp==0xe5 &&
     extent_4e31_frame(b,0xe7,0) && extent_bitmap_bsr_frame(b) &&
     eq(b,0x4f13,0xa6) && eq(b,0x4f14,0x8b) && eq(b,0x4f15,0x60))
   return true;
  bool direct=extent_4e31_frame(b,c->sp,0);
  bool child=extent_4e31_frame(b,c->sp,2) && word(b,0x21e6,0x4eab);
  if(direct) switch(c->pc) {
   case 0x4ea3: case 0x4ea5: case 0x4ea7: case 0x4ea9:
   case 0x4f13: case 0x4f15: return true;
   default: break;
  }
  if(child && (c->pc==0xbacd || c->pc==0xbad4 || c->pc==0xbad6)) return true;
 }
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 || !eq(b,0x4036,0x50) ||
    (!low_4e31_frame(b,0xe9,0) && !low_4e31_frame(b,0xe5,0))) return false;
 /* The second outline far call has a four-byte deeper live frame.
  * Its CPY #2/#3/#4 chain is independent of the restored $03/$04. */
 bool deep=low_4e31_frame(b,0xe5,0);
 if(deep) {
  switch(c->pc) {
  case 0x4e7a: case 0x4e7c: case 0x4e86: case 0x4e88:
  case 0x4ea3: case 0x4ea5: case 0x4ea7: case 0x4ea9:
  case 0x4f13: case 0x4f15: return c->sp==0xe5;
  case 0xbacd: case 0xbad4: case 0xbad6:
   return c->sp==0xe3 && word(b,0x21e4,0x4eab);
  default: return false;
  }
 }
 bool bra=c->pc==0x4e4c || c->pc==0x4e78 || c->pc==0x4e83 ||
  c->pc==0x4e7a || c->pc==0x4e7c || c->pc==0x4e7e ||
  c->pc==0x4e80 || c->pc==0x4e86 || c->pc==0x4e88 ||
  c->pc==0x4f13 || c->pc==0x4f15;
 bool selected=c->pc==0x4e64 || c->pc==0x4e66 || c->pc==0x4e68 ||
  c->pc==0x4e69 || c->pc==0x4e6c || c->pc==0x4e6e || c->pc==0x4e70;
 bool call=c->pc==0x4e5a || c->pc==0x4e5c || selected;
 bool body=c->pc==0xbacd || c->pc==0xbad4 || c->pc==0xbad6;
 if(!bra && !call && !body) return false;
 /* $59B3/$59B6 restored the previous pointer, which can be
  * arbitrary. The selected destination survives in $03/$04. */
 if(bra) return c->sp==0xe9 && (word(b,0x2003,0x4e4c) ||
    word(b,0x2003,0x4e78) ||
    ((c->pc==0x4e83 || c->pc==0x4f13 || c->pc==0x4f15) &&
     word(b,0x2003,0xc146)));
 bool next=word(b,0x2003,0x4e64);
 if(selected && !next) return false;
 if(!next && !word(b,0x2003,0x4e5a)) return false;
 return call ? c->sp==0xe9 : c->sp==0xe7 &&
    word(b,0x21e8,next?0x4e72:0x4e5e);
}
bool theron_v1_startup_4e44_post_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !theron_v1_startup_4e44_post_owns(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi;
 switch(c.pc) {
 case 0x4e7a: case 0x4e86: case 0x4ea3: {
  uint8_t want=c.pc==0x4e7a?2u:c.pc==0x4e86?3u:4u;
  if(!eq(b,c.pc,0xc0) || !eq(b,(uint16_t)(c.pc+1u),want)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.y>=want?1u:0u));
  nz(&c,(uint8_t)(c.y-want)); c.pc+=2; n=2; break;
 }
 case 0x4e7c: case 0x4e88: case 0x4ea5: {
  uint8_t disp=c.pc==0x4e7c?8u:c.pc==0x4e88?0x19u:0x6cu;
  if(!eq(b,c.pc,0xd0) || !eq(b,(uint16_t)(c.pc+1u),disp)) return false;
  bool take=!(c.p&2u);
  c.pc=(uint16_t)(c.pc+2u+(take?disp:0u)); n=take?4:2; break;
 }
 case 0x4e7e:
  if(!eq(b,0x4e7e,0xa6) || !eq(b,0x4e7f,0x8b) ||
     !rd(b,0x208b,&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 0x4e80:
  if(!eq(b,0x4e80,0x20) || !word(b,0x4e81,0xc100) ||
     !eq(b,0xc100,0x43) || !eq(b,0xc101,0x20) ||
     !push(b,&c,0x4e) || !push(b,&c,0x82)) return false;
  c.pc=0xc100; n=7; break;
 case 0x4e4c: case 0x4e78:
  if(!eq(b,c.pc,0x80) || !eq(b,(uint16_t)(c.pc+1u),c.pc==0x4e4c?0x35:0x09)) return false;
  c.pc=0x4e83; n=4; break;
 case 0x4e83:
  if(!eq(b,0x4e83,0x4c) || !word(b,0x4e84,0x4f13)) return false;
  c.pc=0x4f13; n=4; break;
 case 0x4f13:
  if(!eq(b,0x4f13,0xa6) || !eq(b,0x4f14,0x8b) || !rd(b,0x208b,&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 0x4f15:
  if(!eq(b,0x4f15,0x60) ||
     !(word(b,c.sp==0xe5?0x21e6:c.sp==0xe7?0x21e8:0x21ea,0x4627) ||
       (c.sp==0xe5 && extent_bitmap_bsr_frame(b))) ||
     !pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 case 0x4ea7:
  if(!eq(b,0x4ea7,0xa9) || !eq(b,0x4ea8,2)) return false;
  c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4e5a:
  if(!eq(b,0x4e5a,0xa9) || !eq(b,0x4e5b,2)) return false;
  c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4e64: case 0x4e6e:
  if(!eq(b,c.pc,0xa9) || !eq(b,(uint16_t)(c.pc+1u),c.pc==0x4e64?2:8)) return false;
  c.a=c.pc==0x4e64?2:8; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4e66:
  if(!eq(b,0x4e66,0xa6) || !eq(b,0x4e67,0x8b) || !rd(b,0x208b,&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 0x4e68:
  if(!eq(b,0x4e68,0xe8)) return false;
  ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
 case 0x4e69: {
  uint8_t v;
  if(!eq(b,0x4e69,0xec) || !word(b,0x4e6a,0x2e1d) || !rd(b,0x2e1d,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.x>=v?1u:0u)); nz(&c,(uint8_t)(c.x-v));
  c.pc+=3; n=5; break;
 }
 case 0x4e6c:
  if(!eq(b,0x4e6c,0xd0) || !eq(b,0x4e6d,2)) return false;
  c.pc=(c.p&2u)?0x4e6e:0x4e70; n=(c.p&2u)?2:4; break;
 case 0x4e5c: case 0x4e70: case 0x4ea9: case 0xbad6: {
  uint16_t target=c.pc==0xbad6?0x5983:0xbacd;
  if(!eq(b,c.pc,0x20) || !word(b,(uint16_t)(c.pc+1u),target) ||
     (c.pc!=0xbad6 && (!eq(b,0xbacd,0x73) || !eq(b,0xbad4,0x85)))) return false;
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
  c.pc=target; n=7; break;
 }
 case 0xbad4:
  if(!eq(b,0xbad4,0x85) || !eq(b,0xbad5,0xb7) || !wr(b,0x20b7,c.a)) return false;
  c.pc+=2; n=4; break;
 default: return false; /* $BACD uses the clocked TII owner. */
 }
 *cpu=c; *cycles=n; return true;
}
bool theron_v1_startup_4e44_post_tii(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 static const uint8_t code[]={0x73,0xa7,0x20,0x09,0x2f,0x15,0x00};
 if(!t || t->active || (ratio!=3 && ratio!=12) || !c || c->pc!=0xbacd ||
    !theron_v1_startup_4e44_post_owns(b,c)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(c->pc+i),code[i])) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20a7,.dst=0x2f09,.mode=3,
    .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
}

/* JP low-bank bitmap caller: the inline helper returns through the
 * $4621 far frame, or enters the next bitmap's inline descriptor. */
bool theron_v1_startup_4f0e_owns(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu)
{
 if(!cpu || (cpu->pc!=0x4f0e && cpu->pc!=0x4f10) || (cpu->p&0x28u) ||
    !((cpu->sp==0xe9 && low_4e2c_frame(b)) ||
      (cpu->sp==0xe5 && low_4e2c_next_frame(b))) || b->mpr[6]!=0x69 ||
    !word(b,(uint16_t)(0x2100u | (uint8_t)(cpu->sp+1u)),0x4621)) return false;
 static const uint8_t code[]={0xa6,0x8b,0x60};
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0x4f0eu + i),code[i])) return false;
 return true;
}
bool theron_v1_startup_4f0e_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !theron_v1_startup_4f0e_owns(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu;
 if(c.pc==0x4f0e) {
  if(!rd(b,0x208b,&c.x)) return false;
  nz(&c,c.x); c.pc+=2; *cycles=4;
 } else if(c.pc==0x4f10) {
  uint8_t lo,hi;
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi) || (lo|((unsigned)hi<<8))!=0x4621) return false;
  c.pc=0x4622; *cycles=7;
 } else return false;
 *cpu=c; return true;
}
static bool jp_ba_second(TheronV1SceneColdMappedBus *b)
{
 return low_4e2c_next_frame(b);
}
/* $4B92 invokes the bitmap with the $4B2C BSR frame still live.
 * The bitmap restores MPR6 to $69 while the enclosing gateway saved $6A. */
static bool jp_ba_low_draw_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[5]!=0x70 || b->mpr[6]!=0x69 ||
    b->mpr[7]!=0 || !word(b,0x21e3,0x4b2c) || !word(b,0x21e6,0x4621) ||
    !eq(b,0x21e8,0x6a) || !word(b,0x21e9,0xc647) ||
    !word(b,0x21eb,0xc6ad) || !word(b,0x21ed,0xdbac) ||
    !eq(b,0x4b92,0x20) || !word(b,0x4b93,0xba4a)) return false;
 for(unsigned i=0;i<sizeof outer;i++) if(!eq(b,(uint16_t)(0x21ef+i),outer[i])) return false;
 return true;
}
bool theron_v1_startup_ba4a_owns(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 bool next=jp_ba_second(b);
 if(c && !(c->p&0x28u) && jp_ba_low_draw_frame(b)) {
  if(c->pc==0xba4a || c->pc==0xba51 || c->pc==0xba53)
   return c->sp==0xe0 && word(b,0x21e1,0x4b94);
  if(c->pc>=0x5981 && c->pc<=0x59a0) {
   unsigned off=c->pc-0x5981;
   uint8_t sp=off==0?0xde:off==1?0xdf:off<=14?0xe0:
       off<=17?0xe1:off<=20?0xe2:off==21?0xe1:0xe0;
   return c->sp==sp && (off>14 || word(b,0x21e1,0x4b94)) &&
      (off!=0 || word(b,0x21df,0xba55)) &&
      (off<17 || eq(b,0x2001,0x94)) &&
      (off<20 || eq(b,0x2002,0x4b)) &&
      (off<10 || word(b,0x2003,0xba56));
  }
  return false;
 }
 if(!c || (c->p&0x28u) || (!low_4e2c_frame(b) && !next) || b->mpr[5]!=0x70 ||
    (b->mpr[6]!=0x69 && !jp_ba_direct_frame(b))) return false;
 if(c->pc==0xba4a || c->pc==0xba51 || c->pc==0xba53)
  return c->sp==(next?0xe3:0xe7) && (next?word(b,0x21e4,0x4ea6):jp_ba_return(b,0x21e8));
 if(c->pc>=0x5981 && c->pc<=0x59a0) {
  unsigned off=c->pc-0x5981;
  uint8_t sp=off==0?0xe5:off==1?0xe6:off<=14?0xe7:
      off<=17?0xe8:off<=20?0xe9:off==21?0xe8:0xe7;
  unsigned shift=next?4u:0u;
  if(c->sp!=(uint8_t)(sp-shift)) return false;
  if(off==0 && !word(b,0x21e6-shift,0xba55)) return false;
  if(off==1 && !eq(b,0x21e7-shift,0xba)) return false;
  if(off<=14 && !jp_ba_return(b,0x21e8-shift)) return false;
  /* After STX/STY, the shared inline helper's destination identifies
   * the caller even after its original JSR frame has been consumed. */
  if(off>=10 && !word(b,0x2003,0xba56)) return false;
  return true;
 }
 return false;
}
bool theron_v1_startup_ba4a_tii(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 static const uint8_t code[]={0x73,0xa7,0x20,0x2c,0x2f,0x15,0};
 if(!t || t->active || (ratio!=3 && ratio!=12) ||
    !theron_v1_startup_ba4a_owns(b,c) || c->pc!=0xba4a) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xba4a+i),code[i])) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20a7,.dst=0x2f2c,.mode=3,.len=21,
  .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
bool theron_v1_startup_ba4a_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t prefix[]={0x73,0xa7,0x20,0x2c,0x2f,0x15,0,
  0x85,0xb7,0x20,0x81,0x59};
 static const uint8_t code[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,0x84,0x04,
  0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,0x5a,0xda,
  0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 if(!cycles || !theron_v1_startup_ba4a_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof prefix;i++) if(!eq(b,(uint16_t)(0xba4a+i),prefix[i])) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0x5981+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi;
 if(c.pc==0xba51) {
  if(!wr(b,0x20b7,c.a)) return false;
  c.pc+=2; n=4;
 } else if(c.pc==0xba53) {
  if(!push(b,&c,0xba) || !push(b,&c,0x55)) return false;
  c.pc=0x5981; n=7;
 } else {
  switch(c.pc-0x5981u) {
  case 0: if(!pop(b,&c,&c.x) || c.x!=0x55) return false;
   nz(&c,c.x); ++c.pc; n=4; break;
  case 1: if(!pop(b,&c,&c.y) || c.y!=0xba) return false;
   nz(&c,c.y); ++c.pc; n=4; break;
  case 2: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
  case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2:4; break;
  case 5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
  case 6: if(!wr(b,0x2003,c.x)) return false; c.pc+=2; n=4; break;
  case 8: if(!wr(b,0x2004,c.y)) return false; c.pc+=2; n=4; break;
  case 10: case 12:
   if(!rd(b,0x2000u|code[c.pc-0x5981u+1u],c.pc==0x598b?&c.x:&c.y)) return false;
   nz(&c,c.pc==0x598b?c.x:c.y); c.pc+=2; n=4; break;
  case 14: case 17:
   if(!pop(b,&c,&c.a)) return false;
   nz(&c,c.a); ++c.pc; n=4; break;
  case 15: case 18:
   if(!wr(b,c.pc==0x5990?0x2001:0x2002,c.a)) return false;
   c.pc+=2; n=4; break;
  case 20: case 21:
   if(!push(b,&c,c.pc==0x5995?c.y:c.x)) return false;
   ++c.pc; n=3; break;
  case 22: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
  case 24: case 28:
   if(!rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
      !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=7; break;
  case 26: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
  case 27: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
  case 30: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
  case 31:
   if(!rd(b,0x2003,&lo) || !rd(b,0x2004,&hi) ||
      (lo|((unsigned)hi<<8))!=0xba56) return false;
   c.pc=0xba56; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

/* The second selected bitmap returns to $DA34. */
bool theron_v1_startup_da34_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t frame[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 static const uint8_t code[]={0xa5,0xb9,0x09,0x02,0x85,0xb9,0x80,0x06,
  0xa5,0xb9,0x09,0xa3,0x85,0xb9,0x80,0x17,0x8a};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    cpu->sp!=0xee || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
    !eq(b,0x4036,0x4a)) return false;
 for(unsigned i=0;i<sizeof frame;i++) if(!eq(b,(uint16_t)(0x21efu+i),frame[i])) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xda34u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xda34: if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xda36: c.a|=2; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xda38: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 case 0xda3a: c.pc=0xda42; n=4; break;
 case 0xda42: c.pc=0xda5b; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* JP selected bitmap result dispatch. The next far call or branch target
 * remains an explicit handoff. */
bool theron_v1_startup_da5b_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t frame[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 static const uint8_t code[]={0xbd,0x77,0x29,0x1d,0x7b,0x29,0xd0,0x03,
  0x4c,0xcf,0xdb,0xa5,0xb9,0x29,0x01,0xf0,0x72,0xa5,0xbb,
  0xcd,0xf3,0x2d,0xd0,0x04,0xa0,0xb0,0x80,0x02,0xa0,0x40,0x84,0x09,
  0x20,0x97,0x5d};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    cpu->sp!=0xee || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
    !eq(b,0x4036,0x4a)) return false;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,(uint16_t)(0x21efu+i),frame[i])) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0xda5bu+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xda5b: if(!rd(b,(uint16_t)(0x2977u+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xda5e: if(!rd(b,(uint16_t)(0x297bu+c.x),&v)) return false;
  c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xda61: c.pc+=(c.p&2u)?2u:5u; n=(c.p&2u)?2:4; break;
 case 0xda63: c.pc=0xdbcf; n=4; break;
 case 0xda66: if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xda68: c.a&=1u; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xda6a: c.pc+=(c.p&2u)?0x74u:2u; n=(c.p&2u)?4:2; break;
 case 0xda6c: if(!rd(b,0x20bb,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xda6e: if(!rd(b,0x2df3,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u)); nz(&c,(uint8_t)(c.a-v));
  c.pc+=3; n=5; break;
 case 0xda71: c.pc+=(c.p&2u)?2u:6u; n=(c.p&2u)?2:4; break;
 case 0xda73: c.y=0xb0; nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xda75: c.pc=0xda79; n=4; break;
 case 0xda77: c.y=0x40; nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xda79: if(!wr(b,0x2009,c.y)) return false; c.pc+=2; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* Resume the selected JP bitmap after its mapper restores bank $6A.
 * The next far call is left to the gateway owner. */
bool theron_v1_startup_da27_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t frame[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 static const uint8_t code[]={0xa5,0xba,0xf0,0x11,0xa6,0xbb,0xa9,0x02,
  0x20,0xdd,0x45,0x2c,0x0e,0xa5,0xb9,0x09,0x02,0x85,0xb9,0x80,
  0x06,0xa5,0xb9,0x09,0xa3,0x85,0xb9,0x80,0x17};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    cpu->sp!=0xee || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
    !eq(b,0x4036,0x4a)) return false;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,(uint16_t)(0x21efu+i),frame[i])) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0xda27u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xda27: if(!rd(b,0x20ba,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xda29: c.pc+=(c.p&2u)?0x13u:2u; n=(c.p&2u)?4:2; break;
 case 0xda2b: if(!rd(b,0x20bb,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xda2d: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xda3c: if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xda3e: c.a|=0xa3; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xda40: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 case 0xda42: c.pc+=0x19; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* JP selected bitmap dispatch. Each external call and reverse trampoline
 * is returned to the bridge with the real stack frame in place. */
bool theron_v1_startup_da7b_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t frame[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 static const uint8_t call[]={0x20,0x97,0x5d};
 static const uint8_t masked[]={0xa6,0xbb,0x9e,0x6f,0x29,0x60};
 static const uint8_t enabled[]={0xa5,0xb9,0x29,0x02,0xf0,0x4d,
  0xa6,0xbb,0x20,0x61,0xd9};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    cpu->sp!=0xee || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
    !eq(b,0x4036,0x4a)) return false;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,(uint16_t)(0x21efu+i),frame[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 if(c.pc==0xda7b) {
  for(unsigned i=0;i<sizeof call;i++) if(!eq(b,(uint16_t)(0xda7bu+i),call[i])) return false;
  if(!eq(b,0x5d97,0x20) || !eq(b,0x5d98,0xdd) ||
     !eq(b,0x5d99,0x45) || !eq(b,0x5d9a,0xb3) ||
     !eq(b,0x5d9b,0xdd) || !eq(b,0x5d9c,0x60) ||
     !push(b,&c,0xda) || !push(b,&c,0x7d)) return false;
  c.pc=0x5d97; n=7;
 } else if(c.pc>=0xdbcf && c.pc<=0xdbd4) {
  for(unsigned i=0;i<sizeof masked;i++) if(!eq(b,(uint16_t)(0xdbcfu+i),masked[i])) return false;
  switch(c.pc) {
  case 0xdbcf: if(!rd(b,0x20bb,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
  case 0xdbd1: if(!wr(b,(uint16_t)(0x296fu+c.x),0)) return false; c.pc+=3; n=5; break;
  case 0xdbd4:
   if(!pop(b,&c,&lo) || !pop(b,&c,&hi) || (lo|((unsigned)hi<<8))!=0x4577) return false;
   c.pc=0x4578; n=7; break;
  default: return false;
  }
 } else {
  for(unsigned i=0;i<sizeof enabled;i++) if(!eq(b,(uint16_t)(0xdadeu+i),enabled[i])) return false;
  switch(c.pc) {
  case 0xdade: if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xdae0: c.a&=2u; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xdae2: c.pc+=(c.p&2u)?0x4fu:2u; n=(c.p&2u)?4:2; break;
  case 0xdae4: if(!rd(b,0x20bb,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
  case 0xdae6: if(!push(b,&c,0xda) || !push(b,&c,0xe8)) return false;
   c.pc=0xd961; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_startup_da7b_return(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 uint8_t lo,hi;
 if(!cpu || !cycles || cpu->pc!=0x5d9c || cpu->sp!=0xec ||
    !b || b->mpr[6]!=0x6a || !theron_v1_startup_low_jp_frame(b,cpu->sp,0u) ||
    !eq(b,0x5d97,0x20) || !eq(b,0x5d98,0xdd) || !eq(b,0x5d99,0x45) ||
    !eq(b,0x5d9a,0xb3) || !eq(b,0x5d9b,0xdd) || !eq(b,0x5d9c,0x60)) return false;
 TheronV1ColdCpu c=*cpu;
 if(!pop(b,&c,&lo) || !pop(b,&c,&hi) || (lo|((unsigned)hi<<8))!=0xda7d) return false;
 c.pc=0xda7e; *cpu=c; *cycles=7; return true;
}

/* $BA56 consumes the inline descriptor selected by the $BA4A caller.
 * Keep its live $01 pointer and the enclosing $4E2C frame intact. */
bool theron_v1_startup_ba56_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 bool next=jp_ba_second(b);
 if(c && !(c->p&0x28u) && jp_ba_low_draw_frame(b)) {
  if(!word(b,0x2003,0xba56)) return false;
  if(c->pc==0xba71) return c->sp==0xdf;
  return c->sp==0xe0 && (c->pc==0xba56 || c->pc==0xba58 ||
   c->pc==0xba5a || c->pc==0xba5b || c->pc==0xba5d ||
   c->pc==0xba5f || c->pc==0xba61 || c->pc==0xba63 ||
   c->pc==0xba64 || c->pc==0xba66 || c->pc==0xba68 ||
   c->pc==0xba69 || c->pc==0xba6b || c->pc==0xba6d ||
   c->pc==0xba6e || c->pc==0xba70);
 }
 if(!c || (c->p&0x28u) || (!low_4e2c_frame(b) && !next) || b->mpr[5]!=0x70 ||
    !jp_ba_return(b,0x2001) || !word(b,0x2003,0xba56)) return false;
 if(c->pc==0xba71) return c->sp==(next?0xe2:0xe6);
 return c->sp==(next?0xe3:0xe7) && (c->pc==0xba56 || c->pc==0xba58 ||
  c->pc==0xba5a || c->pc==0xba5b || c->pc==0xba5d ||
  c->pc==0xba5f || c->pc==0xba61 || c->pc==0xba63 ||
  c->pc==0xba64 || c->pc==0xba66 || c->pc==0xba68 ||
  c->pc==0xba69 || c->pc==0xba6b || c->pc==0xba6d ||
  c->pc==0xba6e || c->pc==0xba70);
}
bool theron_v1_startup_ba56_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa0,1,0xb1,1,0xc8,0xc9,0xff,0xf0,0x55,
  0x85,0xb1,0xb1,1,0xc8,0x85,0xaf,0xb1,1,0xc8,0x85,0xb0,
  0xb1,1,0xc8,0x85,0xae,0x5a,0x20,0xc3,0xb8};
 if(!cycles || !theron_v1_startup_ba56_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xba56u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 switch(c.pc) {
 case 0xba56: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xba58: case 0xba61: case 0xba66: case 0xba6b:
  if(!rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
     !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=7; break;
 case 0xba5a: case 0xba63: case 0xba68: case 0xba6d:
  ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
 case 0xba5b:
  v=(uint8_t)(c.a-0xffu); c.p=(uint8_t)((c.p&~1u)|(c.a==0xff?1u:0u));
  nz(&c,v); c.pc+=2; n=2; break;
 case 0xba5d: c.pc+=(c.p&2u)?0x57u:2u; n=(c.p&2u)?4:2; break;
 case 0xba5f: case 0xba64: case 0xba69: case 0xba6e:
  if(!wr(b,(uint16_t)(0x2000u|code[c.pc-0xba56u+1u]),c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xba70: if(!push(b,&c,c.y)) return false; ++c.pc; n=3; break;
 case 0xba71: if(!push(b,&c,0xba) || !push(b,&c,0x73)) return false;
  c.pc=0xb8c3; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The first outline dispatch resumes this JP caller at $4E5F. Its JSR
 * carries a second inline descriptor, whose raw return is $4E6D. */
bool theron_v1_startup_jp_outline_next_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa9,2,0xa6,0x8b,0xe8,0xec,0x1c,0x2e,
  0xd0,2,0xa9,8,0x20,0x4a,0xba,0x16,0x28,9,0x1a,0xff,0x80,9};
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !((cpu->sp==0xe9 && low_4e2c_frame(b)) ||
      (cpu->sp==0xe5 && low_4e2c_next_frame(b))) ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x69) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0x4e5fu+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0x4e5f: case 0x4e69: c.a=c.pc==0x4e5f?2:8;
  nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4e61: if(!rd(b,0x208b,&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 0x4e63: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
 case 0x4e64:
  if(!rd(b,0x2e1c,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.x>=v?1u:0u)); nz(&c,(uint8_t)(c.x-v));
  c.pc+=3; n=5; break;
 case 0x4e67: c.pc+=(c.p&2u)?2u:4u; n=(c.p&2u)?2:4; break;
 case 0x4e6b:
  if(!push(b,&c,0x4e) || !push(b,&c,0x6d)) return false;
  c.pc=0xba4a; n=7; break;
 case 0x4e73: c.pc=0x4e7e; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* $BA74 is the rectangle caller for the $BA4A inline descriptor.
 * The saved Y at $21E7 remains below the BSR and JSR frames. */
bool theron_v1_startup_ba74_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(c && !(c->p&0x28u) && jp_ba_low_draw_frame(b)) {
  if(!word(b,0x2003,0xba56)) return false;
  if(c->pc==0xbac8 || c->pc==0xbaca || c->pc==0xbacb || c->pc==0xbacd ||
     c->pc==0xbabf || c->pc==0xbac1 || c->pc==0xbac3 || c->pc==0xbac5)
   return c->sp==0xdd && word(b,0x21de,0xba85);
  return c->sp==0xdf && (c->pc==0xba74 || c->pc==0xba76 ||
   c->pc==0xba78 || c->pc==0xba7a || c->pc==0xba7b ||
   c->pc==0xba7d || c->pc==0xba7e || c->pc==0xba80 ||
   c->pc==0xba82 || c->pc==0xba84);
 }
 bool next=low_4e2c_next_frame(b);
 unsigned shift=next?4u:0u;
 if(!c || (c->p&0x28u) || (!low_4e2c_frame(b) && !next) || b->mpr[5]!=0x70 ||
    !jp_ba_return(b,0x2001) || !word(b,0x2003,0xba56)) return false;
 if(c->pc==0xbac8 || c->pc==0xbaca || c->pc==0xbacb || c->pc==0xbacd)
  return c->sp==(uint8_t)(0xe4-shift) && word(b,(uint16_t)(0x21e5-shift),0xba85);
 if(c->pc==0xbabf || c->pc==0xbac1 || c->pc==0xbac3 || c->pc==0xbac5)
  return c->sp==(uint8_t)(0xe4-shift) && word(b,(uint16_t)(0x21e5-shift),0xba85);
 return c->sp==(uint8_t)(0xe6-shift) && (c->pc==0xba74 || c->pc==0xba76 ||
  c->pc==0xba78 || c->pc==0xba7a || c->pc==0xba7b ||
  c->pc==0xba7d || c->pc==0xba7e || c->pc==0xba80 ||
  c->pc==0xba82 || c->pc==0xba84);
}
bool theron_v1_startup_ba74_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa5,0xaf,0xc5,0xb1,0xf0,0x1a,0x38,0xe5,
  0xb1,0x1a,0x85,0xad,0xa6,0xb1,0xa4,0xb0,0x44,0x39};
 static const uint8_t call[]={0x86,0xbb,0x84,0xba,0x85,0xb9,0x20,0xdf,0xb8};
 static const uint8_t resume[]={0xa5,0xba,0x0a,0x85,0xba,0x44,0x16};
 if(!cycles || !theron_v1_startup_ba74_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xba74u+i),code[i])) return false;
 for(unsigned i=0;i<sizeof call;i++) if(!eq(b,(uint16_t)(0xbabfu+i),call[i])) return false;
 if(cpu->pc>=0xbac8u && cpu->pc<=0xbacdu)
  for(unsigned i=0;i<sizeof resume;i++)
   if(!eq(b,(uint16_t)(0xbac8u+i),resume[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xba74: case 0xba76: case 0xba7b: case 0xba80: case 0xba82:
  if(!rd(b,(uint16_t)(0x2000u|code[c.pc-0xba74u+1u]),&v)) return false;
  if(c.pc==0xba76) { c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u)); nz(&c,(uint8_t)(c.a-v)); }
  else if(c.pc==0xba7b) {
   unsigned diff=(unsigned)c.a+(uint8_t)~v+(c.p&1u); uint8_t a=(uint8_t)diff;
   c.p=(uint8_t)((c.p&~0x41u)|(diff>255u?1u:0u)|(((c.a^v)&(c.a^a)&0x80u)?0x40u:0u));
   c.a=a; nz(&c,c.a);
  } else { if(c.pc==0xba80) c.x=v; else if(c.pc==0xba82) c.y=v; else c.a=v; nz(&c,v); }
  c.pc+=2; n=4; break;
 case 0xba78: c.pc+=(c.p&2u)?0x1cu:2u; n=(c.p&2u)?4:2; break;
 case 0xba7a: c.p|=1u; ++c.pc; n=2; break;
 case 0xba7d: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
 case 0xba7e: if(!wr(b,0x20ad,c.a)) return false; c.pc+=2; n=4; break;
 case 0xba84:
  if(!push(b,&c,0xba) || !push(b,&c,0x85)) return false;
  c.pc=0xbabf; n=8; break;
 case 0xbabf: if(!wr(b,0x20bb,c.x)) return false; c.pc+=2; n=4; break;
 case 0xbac1: if(!wr(b,0x20ba,c.y)) return false; c.pc+=2; n=4; break;
 case 0xbac3: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 case 0xbac5:
  if(!push(b,&c,0xba) || !push(b,&c,0xc7)) return false;
  c.pc=0xb8df; n=7; break;
 case 0xbac8:
  if(!rd(b,0x20ba,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xbaca:
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  nz(&c,c.a); ++c.pc; n=2; break;
 case 0xbacb: if(!wr(b,0x20ba,c.a)) return false; c.pc+=2; n=4; break;
 case 0xbacd:
  if(!push(b,&c,0xba) || !push(b,&c,0xce)) return false;
  c.pc=0xbae5; n=8; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* US selected bitmap: double the horizontal coordinate, then call the
 * source horizontal writer. The writer owns the pushed BSR frame. */
bool theron_v1_startup_bb4b_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 return b && b->bound && c && !(c->p&0x28u) && b->mpr[0]==0xff &&
  b->mpr[1]==0xf8 && b->mpr[2]==0x68 && b->mpr[5]==0x70 &&
  (b->mpr[6]==0x69 || b->mpr[6]==0x6a) && b->mpr[7]==0 && eq(b,0x4036,0x50) &&
  word(b,0x2003,0xbad9) &&
  (c->pc==0xbb4b || c->pc==0xbb4d || c->pc==0xbb4e || c->pc==0xbb50) &&
  ((b->mpr[6]==0x6a && c->sp==0xe4 && us_wait_bacd_outer(b) &&
    (word(b,0x21e5,0xbb08) || word(b,0x21e5,0xbb16))) ||
   (b->mpr[6]==0x69 && c->sp==0xe4 && low_4e31_frame(b,0xe9,0) &&
    (word(b,0x21e5,0xbb08) || word(b,0x21e5,0xbb16)) && us_selected_descriptor(b)) ||
   (b->mpr[6]==0x69 && c->sp==0xe2 && extent_4e31_frame(b,0xe7,0) &&
    (word(b,0x21e3,0xbb08) || word(b,0x21e3,0xbb16)) &&
    word(b,0x2001,0x4eab) && eq(b,0x4eac,0x2b) && eq(b,0x4ead,0x31)) ||
   (b->mpr[6]==0x69 && c->sp==0xe0 && (word(b,0x21e1,0xbb08) || word(b,0x21e1,0xbb16)) &&
  us_outline_far_frame(b,0x21e6) && word(b,0x2001,0x4eab) &&
    eq(b,0x4eac,0x2b) && eq(b,0x4ead,0x31)));
}
bool theron_v1_startup_bb4b_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa5,0xba,0x0a,0x85,0xba,0x44,0x16};
 if(!cycles || !theron_v1_startup_bb4b_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0xbb4bu+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xbb4b:
  if(!rd(b,0x20ba,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xbb4d:
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  nz(&c,c.a); ++c.pc; n=2; break;
 case 0xbb4e:
  if(!wr(b,0x20ba,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xbb50:
  if(!push(b,&c,0xbb) || !push(b,&c,0x51)) return false;
  c.pc=0xbb68; n=8; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* $BB68 returns here after the horizontal writer. A nonempty next
 * segment advances the row pointer with the existing $B93A helper. */
bool theron_v1_startup_bb52_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
    (b->mpr[6]!=0x69 && b->mpr[6]!=0x6a) || b->mpr[7]!=0 || !eq(b,0x4036,0x50) ||
    !word(b,0x2003,0xbad9)) return false;
 bool live=b->mpr[6]==0x6a && c->sp==0xe4 && us_wait_bacd_outer(b) &&
  (word(b,0x21e5,0xbb08) || word(b,0x21e5,0xbb16));
 bool original=b->mpr[6]==0x69 && c->sp==0xe4 && low_4e31_frame(b,0xe9,0) &&
  (word(b,0x21e5,0xbb08) || word(b,0x21e5,0xbb16)) && us_selected_descriptor(b);
 bool extent=b->mpr[6]==0x69 && c->sp==0xe2 && extent_4e31_frame(b,0xe7,0) &&
  (word(b,0x21e3,0xbb08) || word(b,0x21e3,0xbb16)) && word(b,0x2001,0x4eab);
 bool outline=b->mpr[6]==0x69 && c->sp==0xe0 && (word(b,0x21e1,0xbb08) || word(b,0x21e1,0xbb16)) &&
  us_outline_far_frame(b,0x21e6) && word(b,0x2001,0x4eab) &&
  eq(b,0x4eac,0x2b) && eq(b,0x4ead,0x31);
 if(!original && !outline && !live && !extent) return false;
 switch(c->pc) {
 case 0xbb52: case 0xbb54: case 0xbb55: case 0xbb57:
 case 0xbb58: case 0xbb5a: case 0xbb5c: case 0xbb5e:
 case 0xbb60: case 0xbb62: case 0xbb65: case 0xbb67: return true;
 default: return false;
 }
}
bool theron_v1_startup_bb52_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa5,0xb9,0x18,0x65,0xbb,0x38,0xe9,8,
  0x90,0x0b,0xf0,9,0x85,0xb9,0x64,0xbb,0x20,0x3a,0xb9,0x80,0xe9,0x60};
 if(!cycles || !theron_v1_startup_bb52_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0xbb52u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0xbb52: if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xbb54: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xbb55: if(!rd(b,0x20bb,&v)) return false; row_adc(&c,v); c.pc+=2; n=4; break;
 case 0xbb57: c.p|=1u; ++c.pc; n=2; break;
 case 0xbb58: {
  uint8_t old=c.a; unsigned sum=(unsigned)old+0xf7u+(c.p&1u);
  c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    (((old^8u)&(old^c.a)&0x80u)?0x40u:0u)); nz(&c,c.a);
  c.pc+=2; n=2; break;
 }
 case 0xbb5a: case 0xbb5c: {
  bool take=c.pc==0xbb5a ? !(c.p&1u) : !!(c.p&2u);
  c.pc=take?0xbb67u:(uint16_t)(c.pc+2u); n=take?4:2; break;
 }
 case 0xbb5e: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 case 0xbb60: if(!wr(b,0x20bb,0)) return false; c.pc+=2; n=4; break;
 case 0xbb62:
  if(!push(b,&c,0xbb) || !push(b,&c,0x64)) return false;
  c.pc=0xb93a; n=7; break;
 case 0xbb65: c.pc=0xbb50; n=4; break;
 case 0xbb67:
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  { unsigned ret=lo|((unsigned)hi<<8);
    if(ret!=0xbb08u && ret!=0xbb16u) return false;
    c.pc=(uint16_t)(ret+1u); }
  n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The horizontal writer has the same bank-$70 code as the main loop,
 * but the selected bitmap's BSR and inline caller frames identify this use. */
bool theron_v1_startup_bb68_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *cpu)
{
 if(!cpu || (cpu->sp!=0xe2 && cpu->sp!=0xde && cpu->sp!=0xe0) || cpu->pc<0xbb68 || cpu->pc>=0xbbe0)
  return false;
 TheronV1ColdCpu caller=*cpu;
 caller.sp=(uint8_t)(cpu->sp+2u); caller.pc=0xbb52;
 return theron_v1_startup_bb52_owns(b,&caller) &&
  word(b,st(cpu->sp,1),0xbb51);
}

/* US polygon caller resumes after the first or second horizontal segment.
 * Vertical drawing is a separate handoff with its own JSR frame. */
bool theron_v1_startup_bb09_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
    (b->mpr[6]!=0x69 && b->mpr[6]!=0x6a) || b->mpr[7]!=0 || !eq(b,0x4036,0x50) ||
    !word(b,0x2003,0xbad9)) return false;
 /* The extent's horizontal writer restores the segment return
  * before the polygon resumes with saved Y at $21E5. */
 if(b->mpr[6]==0x69 && extent_4e31_frame(b,0xe7,0) &&
    word(b,0x2001,0x4eab)) {
  if(c->pc==0xbb35) return c->sp==0xe5;
  if(c->sp!=0xe4) return false;
  switch(c->pc) {
  case 0xbb09: case 0xbb0b: case 0xbb0d: case 0xbb0f:
  case 0xbb11: case 0xbb13: case 0xbb15: case 0xbb17:
  case 0xbb19: case 0xbb1a: case 0xbb1c: case 0xbb1e:
  case 0xbb20: case 0xbb22: case 0xbb25: case 0xbb27:
  case 0xbb29: case 0xbb2b: case 0xbb2d: case 0xbb2f:
  case 0xbb31: case 0xbb34: return true;
  default: return false;
  }
 }
 bool live=b->mpr[6]==0x6a && us_wait_bacd_outer(b);
 bool original=b->mpr[6]==0x69 && low_4e31_frame(b,0xe9,0) && us_selected_descriptor(b);
 bool outline=b->mpr[6]==0x69 && us_outline_far_frame(b,0x21e6) &&
  word(b,0x2001,0x4eab) && eq(b,0x4eac,0x2b) && eq(b,0x4ead,0x31);
 if(c->pc==0xbb35) return (live && c->sp==0xe7) ||
  (original && c->sp==0xe7) || (outline && c->sp==0xe3);
 if(!((live && c->sp==0xe6) || (original && c->sp==0xe6) || (outline && c->sp==0xe2))) return false;
 switch(c->pc) {
 case 0xbb09: case 0xbb0b: case 0xbb0d: case 0xbb0f:
 case 0xbb11: case 0xbb13: case 0xbb15: case 0xbb17:
 case 0xbb19: case 0xbb1a: case 0xbb1c: case 0xbb1e:
 case 0xbb20: case 0xbb22: case 0xbb25: case 0xbb27:
 case 0xbb29: case 0xbb2b: case 0xbb2d: case 0xbb2f:
 case 0xbb31: case 0xbb34: return true;
 default: return false;
 }
}
bool theron_v1_startup_bb09_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa5,0xae,0xc5,0xb0,0xf0,0x25,0xa5,0xad,
  0xa6,0xb1,0xa4,0xae,0x44,0x2b,0xa5,0xae,0x38,0xe5,0xb0,0x85,0xac,
  0xa6,0xb1,0xa4,0xb0,0x20,0xe0,0xbb,0xa5,0xaf,0xc5,0xb1,0xf0,9,
  0xa5,0xac,0xa6,0xaf,0xa4,0xb0,0x20,0xe0,0xbb,0x7a,0x80,0xa4};
 if(!cycles || !theron_v1_startup_bb09_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xbb09u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo;
 switch(c.pc) {
 case 0xbb09: case 0xbb0f: case 0xbb17: case 0xbb25: case 0xbb2b:
  if(!rd(b,(uint16_t)(0x2000u|code[c.pc-0xbb09u+1u]),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xbb0b: case 0xbb27:
  if(!rd(b,(uint16_t)(0x2000u|code[c.pc-0xbb09u+1u]),&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u)); nz(&c,(uint8_t)(c.a-v));
  c.pc+=2; n=4; break;
 case 0xbb0d: case 0xbb29:
  if(c.p&2u) { c.pc=0xbb34; n=4; } else { c.pc+=2; n=2; } break;
 case 0xbb11: case 0xbb1e: case 0xbb2d:
  if(!rd(b,(uint16_t)(0x2000u|code[c.pc-0xbb09u+1u]),&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xbb13: case 0xbb20: case 0xbb2f:
  if(!rd(b,(uint16_t)(0x2000u|code[c.pc-0xbb09u+1u]),&c.y)) return false;
  nz(&c,c.y); c.pc+=2; n=4; break;
 case 0xbb15:
  if(!push(b,&c,0xbb) || !push(b,&c,0x16)) return false;
  c.pc=0xbb42; n=8; break;
 case 0xbb19: c.p|=1u; ++c.pc; n=2; break;
 case 0xbb1a: {
  if(!rd(b,0x20b0,&v)) return false;
  uint8_t old=c.a; unsigned sum=(unsigned)old+(uint8_t)~v+(c.p&1u);
  c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    (((old^v)&(old^c.a)&0x80u)?0x40u:0u));
  nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 0xbb1c: if(!wr(b,0x20ac,c.a)) return false; c.pc+=2; n=4; break;
 case 0xbb22: case 0xbb31: {
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
  c.pc=0xbbe0; n=7; break;
 }
 case 0xbb34: if(!pop(b,&c,&lo)) return false;
  c.y=lo; nz(&c,c.y); ++c.pc; n=4; break;
 case 0xbb35: c.pc=0xbadb; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* Vertical segments use the same row preparation and pointer increments
 * as horizontal segments, with a different accumulator and call frame. */
bool theron_v1_startup_bbe0_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!c || (c->sp!=0xe4 && c->sp!=0xe0 && c->sp!=0xe2)) return false;
 TheronV1ColdCpu caller=*c; caller.sp=(uint8_t)(c->sp+2u); caller.pc=0xbb09;
 if(!theron_v1_startup_bb09_owns(b,&caller) ||
    (!word(b,st(c->sp,1),0xbb24) && !word(b,st(c->sp,1),0xbb33))) return false;
 switch(c->pc) {
 case 0xbbe0: case 0xbbe2: case 0xbbe4: case 0xbbe6: case 0xbbe9:
 case 0xbbeb: case 0xbbed: case 0xbbee: case 0xbbf0: case 0xbbf1:
 case 0xbbf3: case 0xbbf5: case 0xbbf7: case 0xbbf9: case 0xbbfb:
 case 0xbbfe: case 0xbc00: return true;
 default: return false;
 }
}
bool theron_v1_startup_bbe0_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x86,0xbb,0x84,0xba,0x85,0xb8,0x20,0x62,0xb9,
  0x44,0x1e,0xa5,0xb8,0x18,0x65,0xba,0x38,0xe9,8,0x90,0x0b,0xf0,9,
  0x85,0xb8,0x64,0xba,0x20,0x2c,0xb9,0x80,0xe9,0x60};
 if(!cycles || !theron_v1_startup_bbe0_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xbbe0u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0xbbe0: case 0xbbe2: case 0xbbe4:
  if(!wr(b,(uint16_t)(0x2000u|code[c.pc-0xbbe0u+1u]),
         c.pc==0xbbe0?c.x:c.pc==0xbbe2?c.y:c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xbbe6:
  if(!push(b,&c,0xbb) || !push(b,&c,0xe8)) return false;
  c.pc=0xb962; n=7; break;
 case 0xbbe9:
  if(!push(b,&c,0xbb) || !push(b,&c,0xea)) return false;
  c.pc=0xbc09; n=8; break;
 case 0xbbeb: if(!rd(b,0x20b8,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xbbed: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xbbee: if(!rd(b,0x20ba,&v)) return false; row_adc(&c,v); c.pc+=2; n=4; break;
 case 0xbbf0: c.p|=1u; ++c.pc; n=2; break;
 case 0xbbf1: {
  uint8_t old=c.a; unsigned sum=(unsigned)old+0xf7u+(c.p&1u); c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    (((old^8u)&(old^c.a)&0x80u)?0x40u:0u)); nz(&c,c.a);
  c.pc+=2; n=2; break;
 }
 case 0xbbf3: case 0xbbf5: {
  bool take=c.pc==0xbbf3 ? !(c.p&1u) : !!(c.p&2u);
  c.pc=take?0xbc00u:(uint16_t)(c.pc+2u); n=take?4:2; break;
 }
 case 0xbbf7: if(!wr(b,0x20b8,c.a)) return false; c.pc+=2; n=4; break;
 case 0xbbf9: if(!wr(b,0x20ba,0)) return false; c.pc+=2; n=4; break;
 case 0xbbfb:
  if(!push(b,&c,0xbb) || !push(b,&c,0xfd)) return false;
  c.pc=0xb92c; n=7; break;
 case 0xbbfe: c.pc=0xbbe9; n=4; break;
 case 0xbc00:
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  { unsigned ret=lo|((unsigned)hi<<8);
    if(ret!=0xbb24u && ret!=0xbb33u) return false;
    c.pc=(uint16_t)(ret+1u); }
  n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
bool theron_v1_startup_bc09_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!c || (c->sp!=0xe2 && c->sp!=0xe0 && c->sp!=0xde && c->sp!=0xdc))
  return false;
 bool helper=c->pc>=0xba88 && c->pc<0xbacd;
 bool vertical=c->pc>=0xbc09 && c->pc<0xbc40;
 if(!helper && !vertical) return false;
 unsigned depth=helper?2u:0u;
 TheronV1ColdCpu caller=*c; caller.sp=(uint8_t)(c->sp+depth+2u); caller.pc=0xbbe0;
 if(!theron_v1_startup_bbe0_owns(b,&caller) ||
    !word(b,st(c->sp,depth+1u),0xbbea)) return false;
 if(vertical) return c->sp==0xe2 || c->sp==0xde || c->sp==0xe0;
 if(helper) return (c->sp==0xe0 || c->sp==0xde || c->sp==0xdc) && word(b,st(c->sp,1),0xbc2a);
 return false;
}

/* The $FF descriptor ends the selected polygon list. Copy the completed
 * parameters back to the VDC buffer before resuming the bank-$68 caller. */
bool theron_v1_startup_bb37_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!c || (c->pc!=0xbb37 && c->pc!=0xbb3e && c->pc!=0xbb3f)) return false;
 bool live=c->sp==0xe7 && b && b->mpr[6]==0x6a && us_wait_bacd_outer(b);
 bool original=c->sp==0xe7 && c->y==6;
 /* The second outline's inline descriptor ends at $4EB8. The
  * saved caller Y has already been restored before this copy. */
 bool outline=c->sp==0xe3 && c->y==0x0e && us_outline_far_frame(b,0x21e6) && word(b,0x2001,0x4eab) && eq(b,0x4eb8,0xff);
 bool extent=c->sp==0xe5 && b && b->mpr[6]==0x69 &&
  extent_4e31_frame(b,0xe7,0) && word(b,0x2001,0x4eab);
 if(!original && !outline && !live && !extent) return false;
 TheronV1ColdCpu caller=*c; caller.pc=0xbadb;
 return theron_v1_startup_bad9_owns(b,&caller);
}
bool theron_v1_startup_bb37_tii(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 static const uint8_t code[]={0x73,0x09,0x2f,0xa7,0x20,0x15,0x00,0x98,0x4c,0xa5,0x59};
 if(!t || t->active || (ratio!=3 && ratio!=12) || !c || c->pc!=0xbb37 ||
    !theron_v1_startup_bb37_owns(b,c)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xbb37u+i),code[i])) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2f09,.dst=0x20a7,.mode=3,.len=21,
  .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
}
bool theron_v1_startup_bb37_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !theron_v1_startup_bb37_owns(b,cpu)) return false;
 if(cpu->pc==0xbb3e && eq(b,0xbb3e,0x98)) {
  cpu->a=cpu->y; nz(cpu,cpu->a); ++cpu->pc; *cycles=2; return true;
 }
 if(cpu->pc==0xbb3f && eq(b,0xbb3f,0x4c) && word(b,0xbb40,0x59a5)) {
  cpu->pc=0x59a5; *cycles=4; return true;
 }
 return false;
}

/* Empty selected bitmap restores the VDC buffer, then resumes the
 * inline caller's coordinate dispatcher. */
bool theron_v1_startup_extent_empty_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0x73,0x09,0x2f,0xa7,0x20,0x15,0,0xa9,6,0x4c,0xa5,0x59};
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[3]!=0x74 ||
    b->mpr[4]!=0x79 || b->mpr[5]!=0x70 || b->mpr[6]!=0x69 ||
    b->mpr[7]!=0 || !eq(b,0x4036,0x50) || !extent_4e31_frame(b,0xe7,0) ||
    !word(b,0x2003,0xb9ad) ||
    (c->pc!=0xba08 && c->pc!=0xba0f && c->pc!=0xba11)) return false;
 /* The second extent reaches the empty bitmap by fallthrough,
  * with the enclosing $4627 frame directly at the stack top. */
 bool direct=c->sp==0xe5 && word(b,0x2001,0x4f0d) &&
    eq(b,0x4eec,0x44) && eq(b,0x4eed,0x11) &&
    eq(b,0x4f0b,0x20) && word(b,0x4f0c,0x48ae);
 bool nested=c->sp==0xe3 &&
    ((word(b,0x21e6,0x4ec7) || word(b,0x21e6,0x4ece) || word(b,0x21e6,0x4ed5)) &&
      (word(b,0x2001,0x4f32) || word(b,0x2001,0x4f3a)) ||
     (extent_bitmap_bsr_frame(b) && word(b,0x2001,0x4f0d)));
 if(!direct && !nested) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xba08u+i),code[i])) return false;
 return true;
}
bool theron_v1_startup_extent_empty_tii(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3 && ratio!=12) || !c || c->pc!=0xba08 ||
    !theron_v1_startup_extent_empty_owns(b,c)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2f09,.dst=0x20a7,.mode=3,
    .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
}
/* $59A5 consumes the polygon's saved coordinates before jumping through
 * $2003. The enclosing extent far frame remains live across both pulls. */
bool theron_v1_startup_bb37_dispatch_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 || !eq(b,0x4036,0x50) ||
    !extent_4e31_frame(b,0xe7,0)) return false;
 bool nested=(word(b,0x21e6,0x4ec7) || word(b,0x21e6,0x4ece) ||
              word(b,0x21e6,0x4ed5) ||
              (extent_bitmap_bsr_frame(b) && eq(b,0x4f0b,0x20) &&
               word(b,0x4f0c,0x48ae)));
 if(nested) {
  switch(c->pc) {
  case 0x59a5: case 0x59a6: case 0x59a8: case 0x59aa: case 0x59ac:
  case 0x59ae: case 0x59b0: case 0x59b2: return c->sp==0xe3;
  case 0x59b3: case 0x59b5: return c->sp==0xe4;
  case 0x59b6: case 0x59b8: return c->sp==0xe5;
  default: return false;
  }
 }
 switch(c->pc) {
 case 0x59a5: case 0x59a6: case 0x59a8: case 0x59aa: case 0x59ac:
 case 0x59ae: case 0x59b0: case 0x59b2: return c->sp==0xe5;
 case 0x59b3: case 0x59b5: return c->sp==0xe6;
 case 0x59b6: case 0x59b8: return c->sp==0xe7;
 default: return false;
 }
}

/* Resume the US selected bitmap after its real far wrapper restored $6A.
 * A subsequent far JSR and the shared dispatch remain caller-owned. */
bool theron_v1_startup_da3a_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t frame[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 static const uint8_t code[]={0xa5,0xba,0xf0,0x11,0xa6,0xbb,0xa9,0x02,
  0x20,0xe3,0x45,0x31,0x0e,0xa5,0xb9,0x09,0x02,0x85,0xb9,0x80,
  0x06,0xa5,0xb9,0x09,0xa3,0x85,0xb9,0x80,0x17};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    cpu->sp!=0xee || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
    !eq(b,0x4036,0x50)) return false;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,(uint16_t)(0x21efu+i),frame[i])) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0xda3au+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xda3a: if(!rd(b,0x20ba,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xda3c: c.pc+=(c.p&2u)?0x13u:2u; n=(c.p&2u)?4u:2u; break;
 case 0xda3e: if(!rd(b,0x20bb,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xda40: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xda47: if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xda49: c.a|=2; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xda4b: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 case 0xda4d: c.pc=0xda55; n=4; break;
 case 0xda4f: if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xda51: c.a|=0xa3; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xda53: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 case 0xda55: c.pc=0xda6e; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The selected US bitmap's common dispatch. Leave the next source owner
 * at the actual branch destination or $5D99 call. */
bool theron_v1_startup_da6e_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t frame[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 static const uint8_t code[]={0xbd,0x78,0x29,0x1d,0x7c,0x29,0xd0,0x03,
  0x4c,0xe2,0xdb,0xa5,0xb9,0x29,0x01,0xf0,0x72,0xa5,0xbb,
  0xcd,0xf4,0x2d,0xd0,0x04,0xa0,0xb0,0x80,0x02,0xa0,0x40,
  0x84,0x09,0x20,0x99,0x5d,0xa5,0xba,0xf0,0x2e};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    cpu->sp!=0xee || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
    !eq(b,0x4036,0x50)) return false;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,(uint16_t)(0x21efu+i),frame[i])) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0xda6eu+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xda6e: if(!rd(b,(uint16_t)(0x2978u+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xda71: if(!rd(b,(uint16_t)(0x297cu+c.x),&v)) return false;
  c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xda74: c.pc+=(c.p&2u)?2u:5u; n=(c.p&2u)?2:4; break;
 case 0xda76: c.pc=0xdbe2; n=4; break;
 case 0xda79: if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xda7b: c.a&=1u; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xda7d: c.pc=(c.p&2u)?0xdaf1:0xda7f; n=(c.p&2u)?4:2; break;
 case 0xda7f: if(!rd(b,0x20bb,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xda81: if(!rd(b,0x2df4,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u)); nz(&c,(uint8_t)(c.a-v));
  c.pc+=3; n=5; break;
 case 0xda84: c.pc=(c.p&2u)?0xda86:0xda8a; n=(c.p&2u)?2:4; break;
 case 0xda86: c.y=0xb0; nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xda88: c.pc=0xda8c; n=4; break;
 case 0xda8a: c.y=0x40; nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xda8c: if(!wr(b,0x2009,c.y)) return false; c.pc+=2; n=4; break;
 case 0xda8e: if(!push(b,&c,0xda) || !push(b,&c,0x90)) return false;
  c.pc=0x5d99; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The low US bitmap's $5D99 returns through the far trampoline.
 * Resume the caller before its conditional next service. */
bool theron_v1_startup_da90_return(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 uint8_t lo,hi;
 if(!cpu || !cycles || cpu->pc!=0x5d9e || cpu->sp!=0xec ||
    !b || b->mpr[6]!=0x6a || !theron_v1_startup_low_us_frame(b,cpu->sp,0u) ||
    !eq(b,0x5d99,0x20) || !eq(b,0x5d9a,0xe3) || !eq(b,0x5d9b,0x45) ||
    !eq(b,0x5d9c,0xb3) || !eq(b,0x5d9d,0xdd) || !eq(b,0x5d9e,0x60) ||
    !eq(b,0xda8e,0x20) || !eq(b,0xda8f,0x99) || !eq(b,0xda90,0x5d) ||
    !pop(b,cpu,&lo) || !pop(b,cpu,&hi)) return false;
 cpu->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); *cycles=7; return true;
}
bool theron_v1_startup_da91_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa5,0xba,0xf0,0x2e};
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xee ||
    !b || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !eq(b,0x4036,0x50))
  return false;
 for(unsigned i=0;i<sizeof outer;i++) if(!eq(b,(uint16_t)(0x21efu+i),outer[i])) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xda91u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 if(c.pc==0xda91) {
  if(!rd(b,0x20ba,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4;
 } else if(c.pc==0xda93) {
  c.pc=(c.p&2u)?0xdac3u:0xda95u; n=(c.p&2u)?4:2;
 } else return false;
 *cpu=c; *cycles=n; return true;
}

/* The low US caller's mapper has a distinct live $DA97 return.
 * Stop before the clocked block transfers or the next mapper call. */
bool theron_v1_startup_da95_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 static const uint8_t call[]={0x20,0xc2,0x43,0xa9,0x01,0x05,0x09,0x85,0x09,
  0x73,0x8a,0x20,0xb8,0xda,0x02,0x00};
 static const uint8_t mapper[]={0xad,0xa1,0x27,0x85,0x07,0x60};
 static const uint8_t zero[]={0xa9,0x02,0x05,0x09,0x85,0x09,0xa9,0x03};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !eq(b,0x4036,0x50))
  return false;
 bool sub=cpu->pc==0x43c2 || cpu->pc==0x43c5 || cpu->pc==0x43c7;
 if(cpu->sp!=(sub?0xec:0xee)) return false;
 if(sub && (!eq(b,0x21ed,0x97) || !eq(b,0x21ee,0xda))) return false;
 for(unsigned i=0;i<sizeof outer;i++) if(!eq(b,(uint16_t)(0x21efu+i),outer[i])) return false;
 for(unsigned i=0;i<sizeof call;i++) if(!eq(b,(uint16_t)(0xda95u+i),call[i])) return false;
 for(unsigned i=0;i<sizeof mapper;i++) if(!eq(b,(uint16_t)(0x43c2u+i),mapper[i])) return false;
 for(unsigned i=0;i<sizeof zero;i++) if(!eq(b,(uint16_t)(0xdac3u+i),zero[i])) return false;
 static const uint8_t continuation[]={0xa5,0xb9,0x29,0x02,0xf0,0x4d,
  0xa6,0xbb,0x20,0x74,0xd9};
 if(cpu->pc>=0xdaf1u && cpu->pc<=0xdaf9u)
  for(unsigned i=0;i<sizeof continuation;i++)
   if(!eq(b,(uint16_t)(0xdaf1u+i),continuation[i])) return false;
 /* The second inline glyph may end at the source BRA before $DAF1. */
 if(cpu->pc==0xdac1u && (!eq(b,0xdac1u,0x80) || !eq(b,0xdac2u,0x2e)))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 switch(c.pc) {
 case 0xda95: if(!push(b,&c,0xda) || !push(b,&c,0x97)) return false;
  c.pc=0x43c2; n=7; break;
 case 0x43c2: if(!rd(b,0x27a1,&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x43c5: if(!wr(b,0x2007,c.a)) return false; c.pc+=2; n=4; break;
 case 0x43c7: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
   (lo|((unsigned)hi<<8))!=0xda97) return false;
  c.pc=0xda98; n=7; break;
 case 0xdac1: c.pc=0xdaf1u; n=4; break;
 case 0xdaf1: if(!rd(b,0x20b9,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xdaf3: c.a&=2u; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdaf5: c.pc=(c.p&2u)?0xdb44u:0xdaf7u; n=(c.p&2u)?4u:2u; break;
 case 0xdaf7: if(!rd(b,0x20bb,&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xdaf9: if(!push(b,&c,0xda) || !push(b,&c,0xfb)) return false;
  c.pc=0xd974u; n=7; break;
 case 0xda98: case 0xdac3: c.a=c.pc==0xda98?1u:2u; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xda9a: case 0xdac5: if(!rd(b,0x2009,&v)) return false;
  c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xda9c: case 0xdac7: if(!wr(b,0x2009,c.a)) return false;
  c.pc+=2; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The two TII instructions patch the lengths of the following glyph
 * transfers. Their bus phases are clocked even when the destination is
 * executable CD RAM. */
bool theron_v1_startup_da9e_tii(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 static const uint8_t code[]={0x73,0x8a,0x20,0xb8,0xda,0x02,0x00,
                              0x73,0x8c,0x20,0xbf,0xda,0x02,0x00};
 if(!t || t->active || !b || !b->bound || !c || (c->p&0x28u) ||
    c->sp!=0xee || (c->pc!=0xda9e && c->pc!=0xdaa5) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !eq(b,0x4036,0x50) ||
    (ratio!=3 && ratio!=12)) return false;
 for(unsigned i=0;i<sizeof outer;i++) if(!eq(b,(uint16_t)(0x21efu+i),outer[i])) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xda9eu+i),code[i])) return false;
 *t=(TheronV1NativeLoadedTia){.src=c->pc==0xda9e?0x208a:0x208c,
  .dst=c->pc==0xda9e?0xdab8:0xdabf,.mode=2,.len=2,.ratio=ratio,
  .left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
bool theron_v1_startup_daac_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 /* $DABD is writable, so the two bytes of the earlier TII's
  * destination are deliberately outside this code guard. */
 static const uint8_t code[]={0xa5,0xa1,0x69,0x09,0x8d,0xbd,0xda,0x20,0x60,0x5e};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xee || !b || !b->bound ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !eq(b,0x4036,0x50)) return false;
 for(unsigned i=0;i<sizeof outer;i++) if(!eq(b,(uint16_t)(0x21efu+i),outer[i])) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xdaacu+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xdaac: if(!rd(b,0x20a1,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xdaae: {
  uint8_t a=c.a; unsigned sum=a+9u+(c.p&1u); c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(a^9u)&(a^c.a)&0x80u)?0x40u:0u)); nz(&c,c.a);
  c.pc+=2; n=2; break;
 }
 case 0xdab0: if(!wr(b,0xdabd,c.a)) return false; c.pc+=3; n=5; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* JP post-outline caller. The $C100 sprite call uses the enclosing
 * bank-$69 frame; its return resumes the existing $4E7E jump. */
bool theron_v1_startup_jp_post_outline_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 /* The final outline follows the previous BSR. The zero-coordinate
  * branch obtains a tile value through the live $29C7 table. */
 if(cpu && cycles && (cpu->pc==0x4edd || cpu->pc==0x4ee0 ||
    cpu->pc==0x4ee3 || cpu->pc==0x4ee5 || cpu->pc==0x4ee7 ||
    cpu->pc==0x4ee9 || cpu->pc==0x4eec || cpu->pc==0x4eef ||
    cpu->pc==0x4ef1 || cpu->pc==0x4ef3 || cpu->pc==0x4ef6 ||
    cpu->pc==0x4ef8)) {
  static const uint8_t code[]={0xad,0x8d,0x2d,0x0d,0x8c,0x2d,
   0xa2,0x08,0xa0,0x0f,0x44,0x11,0xad,0x88,0x2d,0x0d,0x89,0x2d,
   0xd0,0x05,0xa6,0x8b,0xbd,0xc7,0x29,0xa2,0x0d,0xa0,0x16};
  if((cpu->p&0x28u) || cpu->sp!=0xe5 || !jp_shape_bitmap_frame(b) ||
     b->mpr[5]!=0x70 || !word(b,0x2003,0x4f0e)) return false;
  for(unsigned i=0;i<sizeof code;i++)
   if(!eq(b,(uint16_t)(0x4eddu+i),code[i])) return false;
  TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
  switch(c.pc) {
  case 0x4edd: case 0x4ee9:
   if(!rd(b,c.pc==0x4edd?0x2d8d:0x2d88,&c.a)) return false;
   nz(&c,c.a); c.pc+=3; n=5; break;
  case 0x4ee0: case 0x4eec:
   if(!rd(b,c.pc==0x4ee0?0x2d8c:0x2d89,&v)) return false;
   c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
  case 0x4ee3: case 0x4ef6:
   c.x=c.pc==0x4ee3?8:0x0d; nz(&c,c.x); c.pc+=2; n=2; break;
  case 0x4ee5: case 0x4ef8:
   c.y=c.pc==0x4ee5?0x0f:0x16; nz(&c,c.y); c.pc+=2; n=2; break;
  case 0x4ee7:
   if(!push(b,&c,0x4e) || !push(b,&c,0xe8)) return false;
   c.pc=0x4efa; n=8; break;
  case 0x4eef: c.pc+=(c.p&2u)?2u:7u; n=(c.p&2u)?2:4; break;
  case 0x4ef1: if(!rd(b,0x208b,&c.x)) return false;
   nz(&c,c.x); c.pc+=2; n=4; break;
  case 0x4ef3: if(!rd(b,(uint16_t)(0x29c7u+c.x),&c.a)) return false;
   nz(&c,c.a); c.pc+=3; n=5; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 /* Combined-coordinate outline selects the width before the shared
  * bitmap gateway. Its inline descriptor returns to $4F0E. */
 if(cpu && cycles && (cpu->pc==0x4efa || cpu->pc==0x4efc ||
    cpu->pc==0x4efe || cpu->pc==0x4f00 || cpu->pc==0x4f03 ||
    cpu->pc==0x4f06 || cpu->pc==0x4f0e || cpu->pc==0x4f10)) {
  static const uint8_t code[]={0xc9,0x00,0xd0,0x02,0xa2,0x01,
   0x8e,0x09,0x4f,0x8c,0x0b,0x4f,0x20,0xa8,0x48};
  bool direct=cpu->sp==0xe5 &&
    ((cpu->pc<=0x4f06 && word(b,0x21e4,0x4ee8)) ||
     (cpu->pc>=0x4f0e && theron_v1_startup_jp_shape_direct_frame(b)));
  if((cpu->p&0x28u) || !jp_shape_bitmap_frame(b) ||
     !(direct || (cpu->sp==0xe3 &&
       (word(b,0x21e4,0x4edc) || word(b,0x21e4,0x4ee8)))) ||
     b->mpr[5]!=0x70) return false;
  for(unsigned i=0;i<sizeof code;i++)
   if(!eq(b,(uint16_t)(0x4efau+i),code[i])) return false;
  if(!eq(b,0x4f0e,0xa6) || !eq(b,0x4f0f,0x8b) ||
     !eq(b,0x4f10,0x60)) return false;
  if(cpu->pc>=0x4f0e && !word(b,0x2003,0x4f0e)) return false;
  TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi;
  switch(c.pc) {
  case 0x4efa: {
   uint8_t v=(uint8_t)(c.a-0u);
   c.p=(uint8_t)((c.p&~1u)|1u); nz(&c,v); c.pc+=2; n=2; break;
  }
  case 0x4efc: c.pc+=(c.p&2u)?2u:4u; n=(c.p&2u)?2:4; break;
  case 0x4efe: c.x=1; nz(&c,c.x); c.pc+=2; n=2; break;
  case 0x4f00: case 0x4f03:
   if(!wr(b,c.pc==0x4f00?0x4f09:0x4f0b,c.pc==0x4f00?c.x:c.y)) return false;
   c.pc+=3; n=5; break;
  case 0x4f06: if(!push(b,&c,0x4f) || !push(b,&c,0x08)) return false;
   c.pc=0x48a8; n=7; break;
  case 0x4f0e: if(!rd(b,0x208b,&c.x)) return false;
   nz(&c,c.x); c.pc+=2; n=4; break;
  case 0x4f10: {
   if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
   uint16_t raw=(uint16_t)(lo|((unsigned)hi<<8));
   if(raw!=0x4edc && raw!=0x4ee8 && !(direct && raw==0x4621)) return false;
   c.pc=(uint16_t)(raw+1u); n=7; break;
  }
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 /* The third rectangle returns to the combined-coordinate outline.
  * Its BSR enters the next outline at $4EFA. */
 if(cpu && cycles && (cpu->pc==0x4ed1 || cpu->pc==0x4ed4 ||
    cpu->pc==0x4ed7 || cpu->pc==0x4ed9 || cpu->pc==0x4edb)) {
  static const uint8_t code[]={0xad,0x8b,0x2d,0x0d,0x8a,0x2d,
                               0xa2,0x09,0xa0,0x08,0x44,0x1d};
  if((cpu->p&0x28u) || cpu->sp!=0xe5 || !jp_shape_bitmap_frame(b) ||
     !word(b,0x21e4,0x4ed0) || b->mpr[5]!=0x70 ||
     !word(b,0x2003,0x4f3b)) return false;
  for(unsigned i=0;i<sizeof code;i++)
   if(!eq(b,(uint16_t)(0x4ed1u+i),code[i])) return false;
  TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
  switch(c.pc) {
  case 0x4ed1: if(!rd(b,0x2d8b,&c.a)) return false;
   nz(&c,c.a); c.pc+=3; n=5; break;
  case 0x4ed4: if(!rd(b,0x2d8a,&v)) return false;
   c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
  case 0x4ed7: c.x=9; nz(&c,c.x); c.pc+=2; n=2; break;
  case 0x4ed9: c.y=8; nz(&c,c.y); c.pc+=2; n=2; break;
  case 0x4edb: if(!push(b,&c,0x4e) || !push(b,&c,0xdc)) return false;
   c.pc=0x4efa; n=8; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 /* The remaining two rectangles reuse the same helper with distinct
  * caller indices and retain their own BSR return addresses. */
 if(cpu && cycles && (cpu->pc==0x4ec3 || cpu->pc==0x4ec5 ||
    cpu->pc==0x4ec8 || cpu->pc==0x4eca || cpu->pc==0x4ecc ||
    cpu->pc==0x4ecf)) {
  static const uint8_t code[]={0xa2,0x3a,0xad,0xb5,0x28,0x44,0x47,
                               0xa2,0x40,0xad,0xb6,0x28,0x44,0x40};
  if((cpu->p&0x28u) || cpu->sp!=0xe5 || !low_4e2c_next_frame(b) ||
     b->mpr[5]!=0x70 || !word(b,0x2003,0x4f3b)) return false;
  for(unsigned i=0;i<sizeof code;i++)
   if(!eq(b,(uint16_t)(0x4ec3u+i),code[i])) return false;
  TheronV1ColdCpu c=*cpu; unsigned n=0;
  switch(c.pc) {
  case 0x4ec3: c.x=0x3a; nz(&c,c.x); c.pc+=2; n=2; break;
  case 0x4eca: c.x=0x40; nz(&c,c.x); c.pc+=2; n=2; break;
  case 0x4ec5: case 0x4ecc:
   if(!rd(b,c.pc==0x4ec5?0x28b5:0x28b6,&c.a)) return false;
   nz(&c,c.a); c.pc+=3; n=5; break;
  case 0x4ec8: case 0x4ecf: {
   uint16_t ret=(uint16_t)(c.pc+1u);
   if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
   c.pc=0x4f11; n=8; break;
  }
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }

 /* $4F11 is the selected rectangle's self-modifying helper. Its
  * instruction bytes remain in bank $68; the five stores change inline
  * operands consumed by the two later $48A8 calls. */
 if(cpu && cycles && cpu->pc>=0x59a3 && cpu->pc<=0x59b6 &&
    jp_shape_bitmap_frame(b)) {
  static const uint8_t code[]={0x18,0x65,1,0x85,3,0x90,2,0xe6,2,0xa5,2,
   0x85,4,0x68,0x85,1,0x68,0x85,2,0x6c,3,0x20};
  if((cpu->p&0x28u) || b->mpr[5]!=0x70) return false;
  for(unsigned i=0;i<sizeof code;i++)
   if(!eq(b,(uint16_t)(0x59a3u+i),code[i])) return false;
  unsigned direct=theron_v1_startup_jp_shape_direct_frame(b)?2u:0u;
  uint16_t ptr=jp_shape_bitmap_ptr(b);
  uint8_t lo,hi;
  if(!rd(b,0x21e1,&lo) || !rd(b,0x21e2,&hi)) return false;
  switch(cpu->pc) {
  case 0x59a3: case 0x59a4:
   if(cpu->sp!=0xe1u+direct || !ptr || !word(b,0x2003,0xb92a)) return false;
   break;
  case 0x59a6: case 0x59a8: case 0x59aa: case 0x59ac: case 0x59ae: case 0x59b0:
   if(cpu->sp!=0xe1u+direct || !ptr ||
      (!word(b,0x2003,0x4f33) && !word(b,0x2003,0x4f3b) &&
       !word(b,0x2003,0x4f0e))) return false;
   break;
  case 0x59b1: case 0x59b3:
   if(cpu->sp!=0xe2u+direct || cpu->a!=lo) return false;
   break;
  case 0x59b4: case 0x59b6:
   if(cpu->sp!=0xe3u+direct || (cpu->pc==0x59b4 && cpu->a!=hi) ||
      (cpu->pc==0x59b6 && !word(b,0x2001,(uint16_t)(lo|((unsigned)hi<<8))))) return false;
   break;
  default: return false;
  }
  TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,l,h;
  switch(c.pc) {
  case 0x59a3: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x59a4: {
   if(!rd(b,0x2001,&v)) return false;
   uint8_t a=c.a; unsigned sum=(unsigned)a+v+(c.p&1u); c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(a^v)&(a^c.a)&0x80u)?0x40u:0u)); nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 0x59a6: if(!wr(b,0x2003,c.a)) return false; c.pc+=2; n=4; break;
  case 0x59a8: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2u:4u; break;
  case 0x59aa: if(!rd(b,0x2002,&v)) return false; ++v;
   if(!wr(b,0x2002,v)) return false;
   nz(&c,v); c.pc+=2; n=6; break;
  case 0x59ac: if(!rd(b,0x2002,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
  case 0x59ae: if(!wr(b,0x2004,c.a)) return false; c.pc+=2; n=4; break;
  case 0x59b0: case 0x59b3: if(!pop(b,&c,&c.a)) return false;
   nz(&c,c.a); ++c.pc; n=4; break;
  case 0x59b1: case 0x59b4: if(!wr(b,c.pc==0x59b1?0x2001:0x2002,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0x59b6: if(!rd(b,0x2003,&l) || !rd(b,0x2004,&h) ||
   ((l|((unsigned)h<<8))!=0x4f33 && (l|((unsigned)h<<8))!=0x4f3b &&
    (l|((unsigned)h<<8))!=0x4f0e)) return false;
   c.pc=(uint16_t)(l|((unsigned)h<<8)); n=7; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 if(cpu && cycles && ((cpu->pc>=0x4f11 && cpu->pc<=0x4f2b) || cpu->pc==0x4f33 || cpu->pc==0x4f3b ||
    cpu->pc==0x48a8 || cpu->pc==0x48aa || cpu->pc==0x48ad ||
    (cpu->pc>=0x44fb && cpu->pc<=0x4504))) {
  static const uint8_t code[]={0x8e,0x37,0x4f,0x8e,0x2f,0x4f,0x8d,0x3a,0x4f,
   0x49,0xff,0x18,0x69,0x1c,0x8d,0x38,0x4f,0xa9,0x19,0x38,0xed,0x3a,0x4f,
   0x8d,0x32,0x4f,0x20,0xa8,0x48};
  static const uint8_t setup[]={0xa9,8,0x20,0xfb,0x44,0x4c,0x20,0xb9};
  static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
  if((cpu->p&0x28u) || !low_4e2c_next_frame(b) || b->mpr[5]!=0x70 ||
     (!(cpu->pc==0x4f33 || cpu->pc==0x4f3b || cpu->pc==0x48a8 ||
         cpu->pc==0x48aa || cpu->pc==0x48ad || (cpu->pc>=0x44fb && cpu->pc<=0x4504)) &&
      !word(b,0x2003,0x4eb4) &&
      !(jp_shape_bitmap_frame(b) && (word(b,0x2003,0x4f3b) ||
                                      word(b,0x2003,0x4f0e))))) return false;
  if(cpu->pc==0x4f33 && !word(b,0x2003,0x4f33)) return false;
  if(cpu->pc==0x4f3b && !word(b,0x2003,0x4f3b)) return false;
  for(unsigned i=0;i<sizeof code;i++)
   if(!eq(b,(uint16_t)(0x4f11u+i),code[i])) return false;
  for(unsigned i=0;i<sizeof setup;i++)
   if(!eq(b,(uint16_t)(0x48a8u+i),setup[i])) return false;
  for(unsigned i=0;i<sizeof mapper;i++)
   if(!eq(b,(uint16_t)(0x44fbu+i),mapper[i])) return false;
  bool map=cpu->pc>=0x44fb && cpu->pc<=0x4504;
  bool setup_pc=cpu->pc>=0x48a8 && cpu->pc<=0x48ad;
  bool direct=theron_v1_startup_jp_shape_direct_frame(b);
  uint16_t ptr=direct?0x4f08:word(b,0x21e2,0x4f2d)?0x4f2d:
      word(b,0x21e2,0x4f35)?0x4f35:
      word(b,0x21e2,0x4f08)?0x4f08:0;
  if((map || setup_pc) && !word(b,0x2003,0x4eb4) &&
     !word(b,0x2003,0x4f33) && !word(b,0x2003,0x4f3b) &&
     !word(b,0x2003,0x4f0e)) return false;
  if(cpu->pc==0x4f33 || cpu->pc==0x4f3b) {
   if(!eq(b,0x4f33,0x20) || !eq(b,0x4f34,0xa8) || !eq(b,0x4f35,0x48) ||
      !eq(b,0x4f3b,0x60)) return false;
  }
  if(map) {
   unsigned off=cpu->pc-0x44fbu;
   unsigned extra=off==0?0u:off==1?1u:off==8?1u:off==9?0u:2u;
   if(cpu->sp!=(uint8_t)(0xdfu+(direct?2u:0u)-extra) ||
      !word(b,st(cpu->sp,extra+1u),0x48ac) ||
      !ptr) return false;
  } else if(setup_pc) {
   if(cpu->sp!=(direct?0xe3u:0xe1u) || !ptr) return false;
  } else if(cpu->sp!=0xe3 || !jp_shape_bitmap_frame(b)) return false;
  TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
  switch(c.pc) {
  case 0x4f11: case 0x4f14: case 0x4f17: case 0x4f1f: case 0x4f28: {
   uint16_t dst=c.pc==0x4f11?0x4f37:c.pc==0x4f14?0x4f2f:
      c.pc==0x4f17?0x4f3a:c.pc==0x4f1f?0x4f38:0x4f32;
   if(!wr(b,dst,(c.pc==0x4f11 || c.pc==0x4f14)?c.x:c.a)) return false;
   c.pc+=3; n=5; break;
  }
  case 0x4f1a: c.a^=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x4f1c: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x4f1d: {
   uint8_t a=c.a; unsigned sum=(unsigned)a+0x1cu+(c.p&1u); c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(a^0x1cu)&(a^c.a)&0x80u)?0x40u:0u));
   nz(&c,c.a); c.pc+=2; n=2; break;
  }
  case 0x4f22: c.a=0x19; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x4f24: c.p|=1u; ++c.pc; n=2; break;
  case 0x4f25: {
   if(!rd(b,0x4f3a,&v)) return false;
   uint8_t a=c.a; unsigned sum=(unsigned)a+(uint8_t)~v+(c.p&1u);
   c.a=(uint8_t)sum; c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    (((a^v)&(a^c.a)&0x80u)?0x40u:0u));
   nz(&c,c.a); c.pc+=3; n=5; break;
  }
  case 0x4f2b: case 0x4f33:
   if(!push(b,&c,0x4f) || !push(b,&c,c.pc==0x4f2b?0x2d:0x35)) return false;
   c.pc=0x48a8; n=7; break;
  case 0x4f3b:
   if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
   { uint16_t raw=(uint16_t)(lo|((unsigned)hi<<8));
     if(raw!=0x4ec2 && raw!=0x4ec9 && raw!=0x4ed0) return false;
     c.pc=(uint16_t)(raw+1u); }
   n=7; break;
  case 0x48a8: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x48aa:
   if(!push(b,&c,0x48) || !push(b,&c,0xac)) return false;
   c.pc=0x44fb; n=7; break;
  case 0x44fb: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false;
   ++c.pc; n=3; break;
  case 0x44fc: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 0x44fd: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x44fe: {
   if(!rd(b,0x2000,&v)) return false;
   uint8_t a=c.a; unsigned sum=(unsigned)a+v+(c.p&1u); c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(a^v)&(a^c.a)&0x80u)?0x40u:0u));
   nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 0x4500:
   if(!theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
   c.pc+=2; n=5; break;
  case 0x4502: if(!pop(b,&c,&c.a)) return false;
   nz(&c,c.a); ++c.pc; n=4; break;
  case 0x4503: if(!pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
  case 0x4504:
   if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
      (uint16_t)(lo|((unsigned)hi<<8))!=0x48ac) return false;
   c.pc=0x48ad; n=7; break;
  case 0x48ad: if(b->mpr[5]!=0x70) return false; c.pc=0xb920; n=4; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 /* The second outline's terminator dispatches directly to $4EB4.
  * The saved far frame remains at $21E6 while $01/$02 are restored. */
 if(cpu && cycles && cpu->pc>=0x4eb4 && cpu->pc<=0x4ec1) {
  static const uint8_t code[]={0xa6,0x8b,0xbd,0x3c,0x4f,0x8d,0x36,0x4f,
   0xa2,0x34,0xad,0xb4,0x28,0x44,0x4e};
  if((cpu->p&0x28u) || cpu->sp!=0xe5 || !low_4e2c_next_frame(b) ||
     b->mpr[5]!=0x70 || !word(b,0x2003,0x4eb4)) return false;
  for(unsigned i=0;i<sizeof code;i++)
   if(!eq(b,(uint16_t)(0x4eb4u+i),code[i])) return false;
  TheronV1ColdCpu c=*cpu; unsigned n;
  switch(c.pc) {
  case 0x4eb4: if(!rd(b,0x208b,&c.x)) return false;
   nz(&c,c.x); c.pc+=2; n=4; break;
  case 0x4eb6: if(!rd(b,(uint16_t)(0x4f3cu+c.x),&c.a)) return false;
   nz(&c,c.a); c.pc+=3; n=5; break;
  case 0x4eb9: if(!wr(b,0x4f36,c.a)) return false;
   c.pc+=3; n=5; break;
  case 0x4ebc: c.x=0x34; nz(&c,c.x); c.pc+=2; n=2; break;
  case 0x4ebe: if(!rd(b,0x28b4,&c.a)) return false;
   nz(&c,c.a); c.pc+=3; n=5; break;
  case 0x4ec1: {
   uint16_t ret=(uint16_t)(c.pc+1u);
   if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
   c.pc=0x4f11; n=8; break;
  }
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }

 static const uint8_t code[]={0xc0,2,0xd0,8,0xa6,0x8b,0x20,0x00,0xc1,
    0x4c,0x0e,0x4f,0xc0,3,0xd0,0x19,0x20,0xa8,0x48};
 static const uint8_t more[]={0xc0,4,0xd0,0x6c,0xa9,2,0x20,0x4a,0xba};
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !((cpu->sp==0xe9 && low_4e2c_frame(b)) ||
      (cpu->sp==0xe5 && low_4e2c_next_frame(b))) ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x69) return false;
 for(unsigned i=0;i<sizeof code;i++)
    if(!eq(b,(uint16_t)(0x4e75u+i),code[i])) return false;
 for(unsigned i=0;i<sizeof more;i++)
  if(!eq(b,(uint16_t)(0x4e9eu+i),more[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0x4e75: case 0x4e81:
    v=c.pc==0x4e75?2u:3u;
    c.p=(uint8_t)((c.p&~1u)|(c.y>=v)); nz(&c,(uint8_t)(c.y-v));
    c.pc+=2; n=2; break;
 case 0x4e77: case 0x4e83:
    if(c.p&2u) { c.pc+=2; n=2; }
    else { c.pc=c.pc==0x4e77?0x4e81:0x4e9e; n=4; } break;
 case 0x4e79:
    if(!rd(b,0x208b,&c.x)) return false;
    nz(&c,c.x); c.pc+=2; n=4; break;
 case 0x4e7b: {
    if(!eq(b,0xc100,0x43) || !eq(b,0xc101,0x20) ||
       !push(b,&c,0x4e) || !push(b,&c,0x7d)) return false;
    c.pc=0xc100; n=7; break;
 }
 case 0x4e9e:
    c.p=(uint8_t)((c.p&~1u)|(c.y>=4u)); nz(&c,(uint8_t)(c.y-4u));
    c.pc+=2; n=2; break;
 case 0x4ea0:
    if(c.p&2u) { c.pc+=2; n=2; } else { c.pc=0x4f0e; n=4; } break;
 case 0x4ea2: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4ea4:
    if(!push(b,&c,0x4e) || !push(b,&c,0xa6)) return false;
    c.pc=0xba4a; n=7; break;
 case 0x4e85:
    if(!push(b,&c,0x4e) || !push(b,&c,0x87)) return false;
    c.pc=0x48a8; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* $C100 is a second sprite setup entry. Its two mapper calls save the
 * incoming MPR5 and select source data in MPR3 before the first bitmap. */
bool theron_v1_startup_jp_c100_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!c || (c->p&0x28u) || !low_4e2c_frame(b) || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || !word(b,0x21e8,0x4e7d)) return false;
 if(c->pc==0xc100 || c->pc==0xc102) return c->sp==0xe7;
 if(c->pc==0xc103 || c->pc==0xc105 || c->pc==0xc108 ||
    c->pc==0xc109 || c->pc==0xc10a || c->pc==0xc10c ||
    c->pc==0xc10e || c->pc==0xc111 || c->pc==0xc112 ||
    c->pc==0xc114 || c->pc==0xc117 || c->pc==0xc11a ||
    c->pc==0xc11b || c->pc==0xc11e || c->pc==0xc121 ||
    c->pc==0xc124 || c->pc==0xc127 || c->pc==0xc12a || c->pc==0xc12d ||
    c->pc==0xc135 || c->pc==0xc13d)
  return c->sp==0xe6 && eq(b,0x21e7,0x70);
 uint16_t base=c->pc>=0x44fbu && c->pc<=0x4504u?0x44fb:
               c->pc>=0x44e7u && c->pc<=0x44f0u?0x44e7:0;
 if(!base || !eq(b,0x21e7,0x70) || !word(b,0x21e5,base==0x44fb?0xc107:0xc116))
  return false;
 unsigned off=c->pc-base;
 if(off==4 || off==6) return false;
 unsigned extra=off==0 || off==9?0u:off==1 || off==8?1u:2u;
 return c->sp==(uint8_t)(0xe4u-extra);
}
bool theron_v1_startup_jp_c100_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x43,0x20,0x48,0xa9,0x08,0x20,0xfb,0x44,
  0x8a,0x18,0x69,0x03,0x85,0x07,0xbd,0x3f,0x29,0xaa,0xa9,0x0d,
  0x20,0xe7,0x44,0xbd,0xdf,0x76,0xaa,0xbd,0xf7,0x76,0x8d,0x40,0xc1,
  0xbd,0xff,0x76,0x8d,0x41,0xc1,0xbd,0x07,0x77,0x8d,0x42,0xc1,0x20,0x20,0xb9};
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
 if(!cycles || !theron_v1_startup_jp_c100_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xc100u+i),code[i])) return false;
 for(unsigned i=0;i<sizeof map;i++) {
  if(!eq(b,(uint16_t)(0x44e7u+i),map[i]) ||
     !eq(b,(uint16_t)(0x44fbu+i),i==6?0x20:map[i])) return false;
 }
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc>=0x44e7 && c.pc<=0x4504) {
  uint16_t base=c.pc>=0x44fb?0x44fb:0x44e7;
  unsigned off=c.pc-base;
  switch(off) {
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
  case 5:
   if(c.a!=(base==0x44fb?0x70:0x75) ||
      !theron_v1_scene_cold_bus_set_mpr(b,base==0x44fb?5:3,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
  case 9:
   if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else switch(c.pc) {
 case 0xc100: c.a=b->mpr[5]; c.pc+=2; n=4; break;
 case 0xc102: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 0xc103: case 0xc112: c.a=c.pc==0xc103?8:13; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xc105: case 0xc114: {
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
  c.pc=ret==0xc107?0x44fb:0x44e7; n=7; break;
 }
 case 0xc108: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
 case 0xc109: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xc10a: {
  unsigned sum=c.a+3u+(c.p&1u); uint8_t old=c.a; c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
   ((~(old^3u)&(old^c.a)&0x80u)?0x40u:0u));
  nz(&c,c.a); c.pc+=2; n=2; break;
 }
 case 0xc10c: if(!wr(b,0x2007,c.a)) return false; c.pc+=2; n=4; break;
 case 0xc10e: case 0xc117: case 0xc11b: case 0xc121: case 0xc127: {
  uint16_t addr=c.pc==0xc10e?0x293f:c.pc==0xc117?0x76df:
                c.pc==0xc11b?0x76f7:c.pc==0xc121?0x76ff:0x7707;
  if(!rd(b,(uint16_t)(addr+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 }
 case 0xc111: case 0xc11a: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
 case 0xc13d:
  if(!eq(b,0xc13d,0x20) || !word(b,0xc13e,0xc1df) ||
     !push(b,&c,0xc1) || !push(b,&c,0x3f)) return false;
  c.pc=0xc1df; n=7; break;
 case 0xc12d: case 0xc135: {
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!eq(b,c.pc,0x20) || !word(b,(uint16_t)(c.pc+1u),0xb920) ||
     !push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
  c.pc=0xb920; n=7; break;
 }
 case 0xc11e: case 0xc124: case 0xc12a:
  if(!wr(b,(uint16_t)(c.pc==0xc11e?0xc140:c.pc==0xc124?0xc141:0xc142),c.a)) return false;
  c.pc+=3; n=5; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* US bank-$69 sprite setup, with its own mapper and table addresses. */
bool theron_v1_startup_us_c100_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!c || (c->p&0x28u) || !low_4e31_frame(b,0xe9,0) || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || !word(b,0x21e8,0x4e82)) return false;
 if(c->pc==0xc100 || c->pc==0xc102) return c->sp==0xe7;
 if(c->pc==0xc103 || c->pc==0xc105 || c->pc==0xc108 ||
    c->pc==0xc109 || c->pc==0xc10a || c->pc==0xc10c ||
    c->pc==0xc10e || c->pc==0xc111 || c->pc==0xc112 ||
    c->pc==0xc114 || c->pc==0xc117 || c->pc==0xc11a ||
    c->pc==0xc11b || c->pc==0xc11e || c->pc==0xc121 ||
    c->pc==0xc124 || c->pc==0xc127 || c->pc==0xc12a || c->pc==0xc12d ||
    c->pc==0xc135 || c->pc==0xc13d)
  return c->sp==0xe6 && eq(b,0x21e7,0x70);
 uint16_t base=c->pc>=0x4501u && c->pc<=0x450au?0x4501:
               c->pc>=0x44edu && c->pc<=0x44f6u?0x44ed:0;
 if(!base || !eq(b,0x21e7,0x70) || !word(b,0x21e5,base==0x4501?0xc107:0xc116))
  return false;
 unsigned off=c->pc-base;
 if(off==4 || off==6) return false;
 unsigned extra=off==0 || off==9?0u:off==1 || off==8?1u:2u;
 return c->sp==(uint8_t)(0xe4u-extra);
}
bool theron_v1_startup_us_c100_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x43,0x20,0x48,0xa9,0x08,0x20,0x01,0x45,
  0x8a,0x18,0x69,0x03,0x85,0x07,0xbd,0x40,0x29,0xaa,0xa9,0x0d,
  0x20,0xed,0x44,0xbd,0x36,0x76,0xaa,0xbd,0x4e,0x76,0x8d,0x40,0xc1,
  0xbd,0x56,0x76,0x8d,0x41,0xc1,0xbd,0x5e,0x76,0x8d,0x42,0xc1,0x20,0xa3,0xb9};
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
 if(!cycles || !theron_v1_startup_us_c100_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(0xc100u+i),code[i])) return false;
 for(unsigned i=0;i<sizeof map;i++) {
  if(!eq(b,(uint16_t)(0x44edu+i),map[i]) ||
     !eq(b,(uint16_t)(0x4501u+i),i==6?0x20:map[i])) return false;
 }
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc>=0x44ed && c.pc<=0x450a) {
  uint16_t base=c.pc>=0x4501?0x4501:0x44ed;
  unsigned off=c.pc-base;
  switch(off) {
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
  case 5:
   if(c.a!=(base==0x4501?0x70:0x75) ||
      !theron_v1_scene_cold_bus_set_mpr(b,base==0x4501?5:3,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
  case 9:
   if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else switch(c.pc) {
 case 0xc100: c.a=b->mpr[5]; c.pc+=2; n=4; break;
 case 0xc102: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 0xc103: case 0xc112: c.a=c.pc==0xc103?8:13; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xc105: case 0xc114: {
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
  c.pc=ret==0xc107?0x4501:0x44ed; n=7; break;
 }
 case 0xc108: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
 case 0xc109: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xc10a: {
  unsigned sum=c.a+3u+(c.p&1u); uint8_t old=c.a; c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
   ((~(old^3u)&(old^c.a)&0x80u)?0x40u:0u));
  nz(&c,c.a); c.pc+=2; n=2; break;
 }
 case 0xc10c: if(!wr(b,0x2007,c.a)) return false; c.pc+=2; n=4; break;
 case 0xc10e: case 0xc117: case 0xc11b: case 0xc121: case 0xc127: {
  uint16_t addr=c.pc==0xc10e?0x2940:c.pc==0xc117?0x7636:
                c.pc==0xc11b?0x764e:c.pc==0xc121?0x7656:0x765e;
  if(!rd(b,(uint16_t)(addr+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 }
 case 0xc111: case 0xc11a: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
 case 0xc12d: case 0xc135: {
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!eq(b,c.pc,0x20) || !word(b,(uint16_t)(c.pc+1u),0xb9a3) ||
     !push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
  c.pc=0xb9a3; n=7; break;
 }
 case 0xc13d:
  if(!eq(b,0xc13d,0x20) || !word(b,0xc13e,0xc1df) ||
     !push(b,&c,0xc1) || !push(b,&c,0x3f)) return false;
  c.pc=0xc1df; n=7; break;
 case 0xc11e: case 0xc124: case 0xc12a:
  if(!wr(b,(uint16_t)(c.pc==0xc11e?0xc140:c.pc==0xc124?0xc141:0xc142),c.a)) return false;
  c.pc+=3; n=5; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_startup_jp_c100_return_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t tail[]={0x68,0x53,0x20,0x60};
 static const uint8_t jump[]={0x4c,0x0e,0x4f};
 if(!cpu || !cycles || (cpu->p&0x28u) || !low_4e2c_frame(b) ||
    b->mpr[5]!=0x70 ||
    (cpu->pc!=0x4e7e && !word(b,0x21e8,0x4e7d))) return false;
 for(unsigned i=0;i<sizeof tail;i++) if(!eq(b,(uint16_t)(0xc146u+i),tail[i])) return false;
 for(unsigned i=0;i<sizeof jump;i++) if(!eq(b,(uint16_t)(0x4e7eu+i),jump[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi;
 switch(c.pc) {
 case 0xc146:
  if(c.sp!=0xe6 || !eq(b,0x21e7,0x70) || !pop(b,&c,&c.a)) return false;
  nz(&c,c.a); ++c.pc; n=4; break;
 case 0xc147:
  if(c.sp!=0xe7 || c.a!=0x70 || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a))
   return false;
  c.pc+=2; n=5; break;
 case 0xc149:
  if(c.sp!=0xe7 || !pop(b,&c,&lo) || !pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=0x4e7d) return false;
  c.pc=0x4e7e; n=7; break;
 case 0x4e7e:
  if(c.sp!=0xe9) return false;
  c.pc=0x4f0e; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}


/* $DA7E resumes after the selected JP far call. The mapper at $43BF
 * returns to $DA85 with the original enclosing frame still on the stack. */
bool theron_v1_startup_da7e_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t frame[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 static const uint8_t code[]={0xa5,0xba,0xf0,0x2e,0x20,0xbf,0x43};
 static const uint8_t mapper[]={0xad,0xa1,0x27,0x85,0x07,0x60};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !eq(b,0x4036,0x4a))
  return false;
 bool sub=cpu->pc==0x43bf || cpu->pc==0x43c2 || cpu->pc==0x43c4;
 if(cpu->sp!=(sub?0xec:0xee)) return false;
 if(sub && (!eq(b,0x21ed,0x84) || !eq(b,0x21ee,0xda))) return false;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,(uint16_t)(0x21efu+i),frame[i])) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0xda7eu+i),code[i])) return false;
 for(unsigned i=0;i<sizeof mapper;i++)
  if(!eq(b,(uint16_t)(0x43bfu+i),mapper[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 switch(c.pc) {
 case 0xda7e: if(!rd(b,0x20ba,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xda80: c.pc=(c.p&2u)?0xdab0u:0xda82u; n=(c.p&2u)?4:2; break;
 case 0xda82: if(!push(b,&c,0xda) || !push(b,&c,0x84)) return false;
  c.pc=0x43bf; n=7; break;
 case 0x43bf: if(!rd(b,0x27a1,&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x43c2: if(!wr(b,0x2007,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x43c4: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
   (lo|((unsigned)hi<<8))!=0xda84) return false;
  c.pc=0xda85; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}


/* $DA85 sets up the JP glyph transfers. The two TII instructions
 * modify executable CD RAM and must run on the loaded transfer clock. */
static bool da85_frame(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 static const uint8_t frame[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 if(!b || !b->bound || !c || (c->p&0x28u) || c->sp!=0xee ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !eq(b,0x4036,0x4a)) return false;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,(uint16_t)(0x21efu+i),frame[i])) return false;
 return true;
}
bool theron_v1_startup_da85_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa9,1,0x05,9,0x85,9};
 if(!cycles || !da85_frame(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0xda85u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xda85: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xda87: if(!rd(b,0x2009,&v)) return false;
  c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xda89: if(!wr(b,0x2009,c.a)) return false; c.pc+=2; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
bool theron_v1_startup_da8b_tii(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 static const uint8_t code[]={0x73,0x8a,0x20,0xa5,0xda,2,0,
                              0x73,0x8c,0x20,0xac,0xda,2,0};
 if(!t || t->active || !da85_frame(b,c) || (ratio!=3 && ratio!=12) ||
    (c->pc!=0xda8b && c->pc!=0xda92)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0xda8bu+i),code[i])) return false;
 *t=(TheronV1NativeLoadedTia){.src=c->pc==0xda8b?0x208a:0x208c,
  .dst=c->pc==0xda8b?0xdaa5:0xdaac,.mode=2,.len=2,.ratio=ratio,
  .left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
bool theron_v1_startup_da99_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa5,0xa1,0x69,9,0x8d,0xaa,0xda};
 if(!cycles || !da85_frame(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0xda99u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xda99: if(!rd(b,0x20a1,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xda9b: {
  uint8_t a=c.a; unsigned sum=a+9u+(c.p&1u); c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(a^9u)&(a^c.a)&0x80u)?0x40u:0u)); nz(&c,c.a);
  c.pc+=2; n=2; break;
 }
 case 0xda9d: if(!wr(b,0xdaaa,c.a)) return false; c.pc+=3; n=5; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The second JP outline's horizontal caller keeps $BA85 below the
 * writer's $BACE frame. The first outline's frame is not interchangeable. */
bool theron_v1_startup_bacf_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(c && !(c->p&0x28u) && jp_ba_low_draw_frame(b) &&
    word(b,0x21de,0xba85) && word(b,0x2003,0xba56)) {
  if(c->sp==0xdd) {
   switch(c->pc) {
   case 0xbacf: case 0xbad1: case 0xbad2: case 0xbad4: case 0xbad5:
   case 0xbad7: case 0xbad9: case 0xbadb: case 0xbadd: case 0xbadf:
   case 0xbae2: case 0xbae4: return true;
   default: return false;
   }
  }
  return c->sp==0xdb && c->pc>=0xb8b7 && c->pc<=0xb8c2 &&
   word(b,0x21dc,0xbae1);
 }
 if(!b || !c || (c->p&0x28u) || !low_4e2c_next_frame(b) ||
    b->mpr[5]!=0x70 || !word(b,0x21e1,0xba85)) return false;
 if(c->sp==0xe0) {
  switch(c->pc) {
  case 0xbacd: case 0xbacf: case 0xbad1: case 0xbad2: case 0xbad4:
  case 0xbad5: case 0xbad7: case 0xbad9: case 0xbadb: case 0xbadd:
  case 0xbadf: case 0xbae2: case 0xbae4: return true;
  default: return false;
  }
 }
 if(c->sp!=0xde) return false;
 if(c->pc>=0xb8b7 && c->pc<=0xb8c2) return word(b,0x21df,0xbae1);
 if(c->pc>=0xbae5 && c->pc<0xbb5d) return word(b,0x21df,0xbace);
 return false;
}
bool theron_v1_startup_bacf_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa5,0xb9,0x18,0x65,0xbb,0x38,0xe9,8,
  0x90,0x0b,0xf0,9,0x85,0xb9,0x64,0xbb,0x20,0xb7,0xb8,0x80,0xe9,0x60};
 if(!cycles || !theron_v1_startup_bacf_owns(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!eq(b,(uint16_t)(0xbacfu+i),code[i])) return false;
 if(cpu->sp!=0xe0 && cpu->sp!=0xdd) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0xbacd:
  if(!eq(b,0xbacd,0x44) || !eq(b,0xbace,0x16) ||
     !push(b,&c,0xba) || !push(b,&c,0xce)) return false;
  c.pc=0xbae5; n=8; break;
 case 0xbacf: if(!rd(b,0x20b9,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xbad1: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xbad2: {
  if(!rd(b,0x20bb,&v)) return false;
  unsigned sum=c.a+v+(c.p&1u); uint8_t r=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(c.a^v)&(c.a^r)&0x80u)?0x40u:0u));
  c.a=r; nz(&c,r); c.pc+=2; n=4; break;
 }
 case 0xbad4: c.p|=1u; ++c.pc; n=2; break;
 case 0xbad5: {
  v=8; unsigned sum=c.a+(uint8_t)~v+(c.p&1u); uint8_t r=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    (((c.a^v)&(c.a^r)&0x80u)?0x40u:0u));
  c.a=r; nz(&c,r); c.pc+=2; n=2; break;
 }
 case 0xbad7: case 0xbad9: {
  bool take=c.pc==0xbad7?!(c.p&1u):!!(c.p&2u);
  c.pc=(uint16_t)(c.pc+2u+(take?9u+(c.pc==0xbad7?2u:0u):0u));
  n=take?4:2; break;
 }
 case 0xbadb: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 case 0xbadd: if(!wr(b,0x20bb,0)) return false; c.pc+=2; n=4; break;
 case 0xbadf:
  if(!push(b,&c,0xba) || !push(b,&c,0xe1)) return false;
  c.pc=0xb8b7; n=7; break;
 case 0xbae2: c.pc=0xbacd; n=4; break;
 case 0xbae4:
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=0xba85) return false;
  c.pc=0xba86; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The loaded $5D50/$5D52 call has a $6B saved bank and the live
 * $CDE0 frame, unlike the $CF57 object caller. The helper consumes its
 * own JSR return as an inline descriptor. Stop before the block transfer. */
bool theron_v1_startup_loaded_5d50_prefix_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !eq(b,0x4036,jp?0x4a:0x50))
  return false;
 uint16_t outer;
 if(!theron_v1_native_startup_outer_raw(b,jp,&outer)) return false;
 bool alt=outer==0x4624u;
 uint16_t target=jp?0xd9fbu:0xda0eu, helper=alt?0x453du:jp?0x453au:0x4540u;
 uint16_t site=alt?0x5d53u:jp?0x5d50u:0x5d52u;
 uint16_t wrapper=alt?0x45e0u:jp?0x45ddu:0x45e3u;
 unsigned off=0,depth=0;
 bool at_target=cpu->pc==target;
 if(at_target) {
  if(cpu->sp!=0xeau) return false;
 } else {
  off=(uint16_t)(cpu->pc-helper);
  switch(off) {
  case 0: case 2: case 4: depth=2; break;
  case 5: case 6: case 8: case 10: depth=1; break;
  case 11: case 13: case 15: case 17: depth=0; break;
  case 18: case 20: depth=1; break;
  case 21: case 23: depth=2; break;
  case 24: case 26: depth=3; break;
  case 27: case 28: case 30: case 33: case 34: case 36:
  case 38: case 39: case 41: case 44: case 47: case 50:
  case 57: case 59: case 61: depth=4; break;
  default: return false;
  }
  if(cpu->sp!=(uint8_t)(0xeau-depth)) return false;
  if(off<=4u && !word(b,st(cpu->sp,1u),(uint16_t)(target+2u))) return false;
  if(off==10u && !word(b,st(cpu->sp,0u),(uint16_t)(target+2u))) return false;
  if(off>=15u && (!eq(b,0x20d4,(uint8_t)(target+3u)) ||
       !eq(b,0x20d5,(uint8_t)((target+3u)>>8)))) return false;
  const uint8_t synthetic[]={(uint8_t)(target+3u),(uint8_t)((target+3u)>>8),
                              alt?0x7a:jp?0x77:0x7d,0x45};
  if(off>=18u)
   for(unsigned i=0;i<depth;i++)
    if(!eq(b,st(cpu->sp,i+1u),synthetic[4u-depth+i])) return false;
 }
 const uint8_t frame[]={(uint8_t)(wrapper+0x44u),(uint8_t)((wrapper+0x44u)>>8),
  0x6b,(uint8_t)(site+4u),(uint8_t)((site+4u)>>8),
  jp?0xfc:0x0a,jp?0xcd:0xce,(uint8_t)outer,(uint8_t)(outer>>8),0x6a,
  jp?0x14:0x27,0xcc,jp?0x77:0x7d,0x45,(uint8_t)outer,(uint8_t)(outer>>8),
  0x69,jp?0x04:0x07,0x42,0x3f,0x40};
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,st(cpu->sp,depth+i+1u),frame[i])) return false;
 const uint8_t call[]={0x20,(uint8_t)helper,(uint8_t)(helper>>8),0x03,0x86,0xbb};
 const uint8_t code[]={0x85,0xd8,0x84,0xd9,0x68,0x18,0x69,0x01,
  0x85,0xd4,0x68,0x69,0x00,0x85,0xd5,0xa9,0x45,0x48,0xa9,
  alt?0x7a:jp?0x77:0x7d,0x48,0xa5,0xd5,0x48,0xa5,0xd4,0x48,0xc2,
  0xb1,0xd4,0x8d,(uint8_t)(helper+0x37u),(uint8_t)((helper+0x37u)>>8),
  0x38,0x65,0xd6,0x85,0xd6,0xa8,0xe9,0x01,0x8d,
  (uint8_t)(helper+0x35u),(uint8_t)((helper+0x35u)>>8),0xad,
  (uint8_t)(helper+0x37u),(uint8_t)((helper+0x37u)>>8),0x99,0xff,0x22,0xc3,0xbb,0x20};
 for(unsigned i=0;i<sizeof call;i++) if(!eq(b,(uint16_t)(target+i),call[i])) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(helper+i),code[i])) return false;
 if(!eq(b,(uint16_t)(helper+0x36u),0x23) ||
    !eq(b,(uint16_t)(helper+0x38u),0x00) ||
    !eq(b,(uint16_t)(helper+0x39u),0xa4)) return false;
 if(off>=50u) {
  static const uint8_t tail[]={0xa4,0xd9,0xa5,0xd8,0x60};
  for(unsigned i=0;i<sizeof tail;i++)
   if(!eq(b,(uint16_t)(helper+57u+i),tail[i])) return false;
  if(off==50u) { *cycles=0; return true; }
 }
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(at_target) {
  uint16_t raw=(uint16_t)(target+2u);
  if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
  c.pc=helper; n=7;
 } else switch(off) {
 case 0: if(!wr(b,0x20d8,c.a)) return false; c.pc+=2; n=4; break;
 case 2: if(!wr(b,0x20d9,c.y)) return false; c.pc+=2; n=4; break;
 case 4: case 10: if(!pop(b,&c,&c.a)) return false;
  nz(&c,c.a); ++c.pc; n=4; break;
 case 5: case 33: c.p=off==5?(uint8_t)(c.p&~1u):(uint8_t)(c.p|1u);
  ++c.pc; n=2; break;
 case 6: case 11: case 34: case 39: {
  v=off==6?1u:off==11?0u:0xfeu;
  if(off==34u && !rd(b,0x20d6,&v)) return false;
  unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u)|
    ((~(c.a^v)&(c.a^a)&0x80u)?0x40u:0u));
  c.a=a; nz(&c,a); c.pc+=2; n=off==34u?4u:2u; break;
 }
 case 8: case 13: case 36:
  if(!wr(b,off==8?0x20d4:off==13?0x20d5:0x20d6,c.a)) return false;
  c.pc+=2; n=4; break;
 case 15: case 18: c.a=off==15?0x45:alt?0x7a:jp?0x77:0x7d;
  nz(&c,c.a); c.pc+=2; n=2; break;
 case 17: case 20: case 23: case 26:
  if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 21: case 24:
  if(!rd(b,off==21?0x20d5:0x20d4,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 27: c.y=0; ++c.pc; n=2; break;
 case 28:
  if(!rd(b,0x20d4,&lo) || !rd(b,0x20d5,&hi) ||
     !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=7; break;
 case 30: case 41:
  if(!wr(b,(uint16_t)(helper+(off==30?0x37u:0x35u)),c.a)) return false;
  c.pc+=3; n=5; break;
 case 38: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
 case 44:
  if(!rd(b,(uint16_t)(helper+0x37u),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 47: if(!wr(b,(uint16_t)(0x22ffu+c.y),c.a)) return false;
  c.pc+=3; n=5; break;
 case 57: case 59:
  if(!rd(b,off==57u?0x20d9:0x20d8,off==57u?&c.y:&c.a)) return false;
  nz(&c,off==57u?c.y:c.a); c.pc+=2; n=4; break;
 case 61:
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* $C3 TDD is indivisible for IRQ purposes. Advance the clock before each
 * bus access and retain its phase across video frames. Only the authenticated
 * helper's short, main-RAM transfer is supported here. */
static bool loaded_tdd_code(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,
    bool jp,uint16_t *dst,unsigned *len)
{
 uint16_t outer;
 if(!theron_v1_native_startup_outer_raw(b,jp,&outer)) return false;
 uint16_t helper=outer==0x4624u?0x453du:jp?0x453au:0x4540u;
 uint8_t lo,hi,n,m;
 if(c->pc!=helper+50u || !rd(b,helper+53u,&lo) || !rd(b,helper+54u,&hi) ||
    !rd(b,helper+55u,&n) || !rd(b,helper+56u,&m) ||
    hi!=0x23 || m!=0 || !n || n>32u || c->a!=n ||
    (lo!=(uint8_t)(c->y-1u) && lo!=(uint8_t)(c->y-2u)) ||
    !eq(b,0x20d6,c->y)) return false;
 *dst=(uint16_t)(0x2300u|lo); *len=n;
 const uint8_t op[]={0xc3,0xbb,0x20,lo,hi,n,m};
 for(unsigned i=0;i<sizeof op;i++)
  if(!eq(b,(uint16_t)(c->pc+i),op[i])) return false;
 return true;
}
bool theron_v1_startup_loaded_slot_tdd_begin(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu,unsigned ratio)
{
 unsigned len; uint16_t dst; uint8_t v;
 if(!t || t->active || (ratio!=3u && ratio!=12u) ||
    !theron_v1_startup_loaded_slot_tdd_code(b,cpu,&dst,&len)) return false;
 for(unsigned i=0;i<len;i++)
  if(!rd(b,(uint16_t)(0x20bbu-i),&v)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20bb,.dst=dst,.mode=6u,.len=len,
  .ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
}
bool theron_v1_startup_loaded_5d50_tdd_begin(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu,unsigned ratio,bool jp)
{
 if(!t || t->active || !cpu || (ratio!=3u && ratio!=12u)) return false;
 TheronV1ColdCpu c=*cpu; unsigned cycles,len; uint16_t dst;
 if(!theron_v1_startup_loaded_5d50_prefix_step(b,&c,&cycles,jp) || cycles ||
    !loaded_tdd_code(b,cpu,jp,&dst,&len) ||
    !eq(b,(uint16_t)(0x22ffu+cpu->y),cpu->a)) return false;
 uint8_t v;
 for(unsigned i=0;i<len;i++)
  if(!rd(b,(uint16_t)(0x20bbu-i),&v)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20bb,.dst=dst,.mode=5u,.len=len,
  .ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
}
TheronV1NativeTiaResult theron_v1_startup_loaded_5d50_tdd_step(
    TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,
    TheronV1HostAudioClockBridge *clock,uint64_t budget,bool jp)
{
 uint16_t dst; unsigned len,cycles; TheronV1ColdCpu check;
 if(!t || !t->active || (t->mode!=5u && t->mode!=6u) || t->phase>1u || !b || !c || !clock ||
    (t->ratio!=3u && t->ratio!=12u) || t->index>=t->len ||
    t->left>(uint64_t)(t->phase?6u:17u)*t->ratio ||
    memcmp(t->mpr,b->mpr,sizeof t->mpr) ||
    !(t->mode==6u ? jp && theron_v1_startup_loaded_slot_tdd_code(b,&t->cpu,&dst,&len) :
       loaded_tdd_code(b,&t->cpu,jp,&dst,&len)) ||
    t->src!=0x20bb || t->dst!=dst || t->len!=len) return THERON_NATIVE_TIA_ERROR;
 check=*c;
 if(check.pc!=t->cpu.pc || check.a!=t->cpu.a || check.x!=t->cpu.x ||
    check.y!=t->cpu.y || check.p!=t->cpu.p ||
    check.sp!=(uint8_t)(t->cpu.sp-(t->phase?3u:0u))) return THERON_NATIVE_TIA_ERROR;
 if(t->mode==6u && t->phase &&
    (!eq(b,st(c->sp,1),t->cpu.x) || !eq(b,st(c->sp,2),t->cpu.a) ||
     !eq(b,st(c->sp,3),t->cpu.y))) return THERON_NATIVE_TIA_ERROR;
 /* Recheck the enclosing source and frame before any transfer effects. */
 check=t->cpu;
 if(t->mode==5u && (!theron_v1_startup_loaded_5d50_prefix_step(b,&check,&cycles,jp) || cycles))
  return THERON_NATIVE_TIA_ERROR;
 uint64_t used=0;
 TheronV1HostAudioClockResult z=theron_v1_host_audio_clock_advance(clock,t->left,budget,&used);
 if(used>t->left) return THERON_NATIVE_TIA_ERROR;
 t->left-=used;
 if(z==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_NATIVE_TIA_FRAME;
 if(z!=THERON_V1_CLOCK_BRIDGE_ADVANCED || t->left) return THERON_NATIVE_TIA_ERROR;
 if(!t->phase) {
  if(!push(b,c,c->y) || !push(b,c,c->a) || !push(b,c,c->x))
   return THERON_NATIVE_TIA_ERROR;
  t->phase=1; t->left=6u*t->ratio;
 } else {
  uint8_t v;
  if(!rd(b,(uint16_t)(t->src-t->index),&v) ||
     !wr(b,(uint16_t)(t->dst-t->index),v)) return THERON_NATIVE_TIA_ERROR;
  if(++t->index==t->len) {
   if(!pop(b,c,&c->x) || !pop(b,c,&c->a) || !pop(b,c,&c->y))
    return THERON_NATIVE_TIA_ERROR;
   c->pc+=7u; t->active=false; return THERON_NATIVE_TIA_DONE;
  }
  t->left=6u*t->ratio;
 }
 return THERON_NATIVE_TIA_STEP;
}

/* The helper's RTS leaves the wrapper continuation above the original
 * $6B/$6A frames. The child has a separate JSR return on top. */
bool theron_v1_startup_loaded_5d50_tail_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !eq(b,0x4036,jp?0x4a:0x50))
  return false;
 uint16_t outer;
 if(!theron_v1_native_startup_outer_raw(b,jp,&outer)) return false;
 bool alt=outer==0x4624u;
 uint16_t target=jp?0xd9fbu:0xda0eu, child=alt?0x5b9au:jp?0x5b97u:0x5b99u;
 uint16_t wrapper=alt?0x45e0u:jp?0x45ddu:0x45e3u;
 uint16_t site=alt?0x5d53u:jp?0x5d50u:0x5d52u;
 uint8_t returnlo=alt?0x7a:jp?0x77:0x7d;
 bool sub=cpu->pc>=child && cpu->pc<=child+11u;
 unsigned depth=sub?2u:0u;
 if(cpu->sp!=(sub?0xe6u:0xe8u) ||
    (sub && !word(b,st(cpu->sp,1u),(uint16_t)(target+18u)))) return false;
 const uint8_t frame[]={returnlo,0x45,(uint8_t)(wrapper+0x44u),
  (uint8_t)((wrapper+0x44u)>>8),0x6b,(uint8_t)(site+4u),(uint8_t)((site+4u)>>8),
  jp?0xfc:0x0a,jp?0xcd:0xce,(uint8_t)outer,(uint8_t)(outer>>8),0x6a,
  jp?0x14:0x27,0xcc,jp?0x77:0x7d,0x45,(uint8_t)outer,(uint8_t)(outer>>8),
  0x69,jp?0x04:0x07,0x42,0x3f,0x40};
 for(unsigned i=0;i<sizeof frame;i++)
  if(!eq(b,st(cpu->sp,depth+i+1u),frame[i])) return false;
 const uint8_t code[]={0x20,alt?0x3d:jp?0x3a:0x40,0x45,0x03,0x86,0xbb,
  0xbd,jp?0x6f:0x70,0x29,0x85,0xb9,0xa5,0xb9,0xd0,0x01,0x60,
  0x20,(uint8_t)child,(uint8_t)(child>>8),0x85,0xba,0xa5,0xb9,0x29,0x10,
  0xf0,0x45,0xa6,0xbb,0xbd,jp?0x77:0x78,0x29,0x1d,jp?0x7b:0x7c,0x29,
  0xf0,0x24,0xa9,0x01,0x20,(uint8_t)wrapper,(uint8_t)(wrapper>>8),
  alt?0x2f:jp?0x2c:0x31,0x0e};
 const uint8_t subcode[]={0x8a,0x1a,0xa8,0xc5,0xdb,0xd0,0x03,0xa9,0x01,0x60,0x62,0x60};
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(target+i),code[i])) return false;
 for(unsigned i=0;i<sizeof subcode;i++) if(!eq(b,(uint16_t)(child+i),subcode[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(sub) switch((unsigned)(c.pc-child)) {
 case 0: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
 case 1: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
 case 2: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
 case 3: if(!rd(b,0x20db,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; break;
 case 5: {
  bool take=!(c.p&2u); c.pc=(uint16_t)(c.pc+2u+(take?3u:0u)); n=take?4:2; break;
 }
 case 7: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
 case 10: c.x=0; ++c.pc; n=2; break;
 case 9: case 11:
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
 default: return false;
 } else switch((unsigned)(c.pc-target)) {
 case 39: *cycles=0; return true; /* validated far-call handoff */
 case 4: if(!wr(b,0x20bb,c.x)) return false; c.pc+=2; n=4; break;
 case 6: if(!rd(b,(uint16_t)((jp?0x296fu:0x2970u)+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 9: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 case 11: if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 13: {
  bool take=!(c.p&2u); c.pc=(uint16_t)(c.pc+2u+(take?1u:0u)); n=take?4:2; break;
 }
 case 15: if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
 case 16: {
  uint16_t raw=(uint16_t)(c.pc+2u);
  if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
  c.pc=child; n=7; break;
 }
 case 19: if(!wr(b,0x20ba,c.a)) return false; c.pc+=2; n=4; break;
 case 21: if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 23: c.a&=0x10u; nz(&c,c.a); c.pc+=2; n=2; break;
 case 25: {
  bool take=!!(c.p&2u); c.pc=(uint16_t)(c.pc+2u+(take?0x45u:0u)); n=take?4:2; break;
 }
 case 27: if(!rd(b,0x20bb,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
 case 29: case 32: {
  bool second=(uint16_t)(c.pc-target)==32u;
  if(!rd(b,(uint16_t)((second?(jp?0x297bu:0x297cu):(jp?0x2977u:0x2978u))+c.x),&v))
   return false;
  c.a=second?(uint8_t)(c.a|v):v; nz(&c,c.a); c.pc+=3; n=5; break;
 }
 case 35: {
  bool take=!!(c.p&2u); c.pc=(uint16_t)(c.pc+2u+(take?0x24u:0u)); n=take?4:2; break;
 }
 case 37: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
