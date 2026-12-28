#include "theron_v1_startup_46f9.h"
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
 if(jp && (uint8_t)(sp+d)==0xe0u &&
    sw(b,sp,d+1,0xcc9du) && sw(b,sp,d+3,0x4577u)) {
  return sw(b,sp,d+5,0x4621u) && eq(b,st(sp,d+7),0x6a) &&
   (sw(b,sp,d+8,0xdc4au) || sw(b,sp,d+8,0xdc86u)) && sw(b,sp,d+10,0x4577u) &&
   sw(b,sp,d+12,0xd91du) && sw(b,sp,d+14,0x4621u) &&
   eq(b,st(sp,d+16),0x6e) && sw(b,sp,d+17,0xc2d9u) &&
   sw(b,sp,d+19,0xc14du) && sw(b,sp,d+21,0x4577u) &&
   sw(b,sp,d+23,0x4621u) && eq(b,st(sp,d+25),0x69) &&
   sw(b,sp,d+26,0x5d89u) && sw(b,sp,d+28,0x4209u) && sw(b,sp,d+30,0x403fu);
 }
 if(jp && (uint8_t)(sp+d)==0xe0u) {
  return sw(b,sp,d+1,0xd25cu) && eq(b,st(sp,d+3),0x80) &&
   sw(b,sp,d+4,0xd224u) && sw(b,sp,d+6,0x4621u) &&
   eq(b,st(sp,d+8),0x6a) && sw(b,sp,d+9,0xcab5u) &&
   sw(b,sp,d+11,0xc6a7u) && sw(b,sp,d+13,0xdbacu) &&
   sw(b,sp,d+15,0x4577u) && sw(b,sp,d+17,0xce5cu) &&
   sw(b,sp,d+19,0x4577u) && sw(b,sp,d+21,0xcca9u) &&
   sw(b,sp,d+23,0x4577u) && sw(b,sp,d+25,0x4621u) &&
   eq(b,st(sp,d+27),0x69) && sw(b,sp,d+28,0x4204u) &&
   sw(b,sp,d+30,0x403fu);
 }
 return sw(b,sp,d+1,jp?0xcc9d:0xccab) &&
  sw(b,sp,d+3,jp?0x4577:0x457d) &&
  sw(b,sp,d+5,jp?0x4621:0x4627) && eq(b,st(sp,d+7),0x6a) &&
  sw(b,sp,d+8,jp?0xcc1c:0xcc2f) &&
  sw(b,sp,d+10,jp?0x4577:0x457d) &&
  sw(b,sp,d+12,jp?0x4621:0x4627) && eq(b,st(sp,d+14),0x69) &&
  sw(b,sp,d+15,jp?0x4204:0x4207) && sw(b,sp,d+17,0x403f);
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if(!wr(b,st(c->sp,0),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,st(c->sp,0),v); }
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t target)
{
 uint16_t raw=(uint16_t)(c->pc+2u);
 if(!push(b,c,(uint8_t)(raw>>8)) || !push(b,c,(uint8_t)raw)) return false;
 c->pc=target; return true;
}
static bool ret(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
 uint8_t lo,hi;
 if(!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
 c->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); return true;
}
static bool indirect(TheronV1SceneColdMappedBus *b,uint8_t y,uint16_t *a)
{
 uint8_t lo,hi;
 if(!rd(b,0x208a,&lo) || !rd(b,0x208b,&hi)) return false;
 *a=(uint16_t)((lo|((uint16_t)hi<<8))+y); return true;
}
static bool step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,uint8_t direct_root,bool wrapped)
{
 bool special=direct_root!=0;
 bool direct=special && !wrapped;
 uint8_t root=direct_root;
 uint16_t direct_raw=wrapped?(root==0xe2u?(jp?0xd242u:0xd250u):(jp?0x4621u:0x4627u)):
     (root==0xe3u?(jp?0xd224u:0xd232u):(jp?0xd236u:0xd244u));

 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6b || b->mpr[7]!=0) return false;
 bool special_frame= !special || (sw(b,root,1,direct_raw) &&
     sw(b,0xe3u,3,jp?0x4621u:0x4627u) &&
     (root==0xe3u || root==0xe5u || eq(b,0x21e5u,0x80)));
 if(!special_frame) return false;
 bool scan_frame=jp && frame(b,0xe0u,0,true) && eq(b,0x4036u,0x4au);
 uint16_t scan=jp?0x46d4:0x46da, entry=jp?0x46f9:0x46ff;
 uint16_t mapper=jp?0x44e7:0x44ed, caller=jp?0xcc9b:0xcca9;
 const uint8_t code[]={
  0x85,0x8c,0xa9,0x03,0x20,(uint8_t)mapper,0x44,0xc2,
  0xb1,0x8a,0xf0,0x18,0xc8,0xc8,0xc9,0xff,
  0xf0,0x0f,0xc6,0x8d,0x10,0x08,0xb1,0x8a,
  0x29,0x7f,0x05,0x8c,0x91,0x8a,0xca,0xf0,
  0x03,0xc8,0x80,0xe4,0x60,0xda,0x86,0x8d,
  0xe8,0x44,0xd5,0xfa,0x60
 };
 const uint8_t mapcode[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
 bool low=jp && sw(b,0xe0,1,0xd25cu) && eq(b,0x21e3,0x80) &&
  sw(b,0xe0,4,0xd224u) && sw(b,0xe0,6,0x4621u) &&
  eq(b,0x21e8,0x6a) && sw(b,0xe0,9,0xcab5u) &&
  eq(b,0xd24d,0x4c) && eq(b,0xd24e,0xf9) && eq(b,0xd24f,0x46);
 if (!jp) low=sw(b,0xe0,1,0xd26au) && eq(b,0x21e3,0x80) &&
  sw(b,0xe0,4,0xd232u) && sw(b,0xe0,6,0x4627u) &&
  eq(b,0x21e8,0x6a) && sw(b,0xe0,9,0xcac8u) &&
  eq(b,0xd25b,0x4c) && eq(b,0xd25c,0xff) && eq(b,0xd25d,0x46);
 if (!low && (!eq(b,caller,0x20) || !eq(b,(uint16_t)(caller+1),(uint8_t)entry) ||
    !eq(b,(uint16_t)(caller+2),0x46))) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(scan+i),code[i])) return false;
 for(unsigned i=0;i<sizeof mapcode;i++) if(!eq(b,(uint16_t)(mapper+i),mapcode[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned d,n=0; uint8_t v,w; uint16_t a;
 if(c.pc>=mapper && c.pc<=mapper+9u) {
  unsigned off=(unsigned)(c.pc-mapper);
  if(off==4 || off==6) return false;
  d=off==0?5u:off==1?6u:off==8?6u:off==9?5u:7u;
  if(direct) d-=3u;
  if(c.sp!=(uint8_t)((special?root:(low || scan_frame)?0xe0u:0xedu)-d) ||
     ((special || low)?false:!frame(b,c.sp,d,jp)) ||
     !sw(b,c.sp,d-(direct?1u:4u),(uint16_t)(scan+6u)) ||
     (!direct && !sw(b,c.sp,d-2u,(uint16_t)(entry+5u))) ||
     (off>=7u && b->mpr[3]!=0x6b)) return false;
  switch(off) {
  case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!rd(b,0x2000,&v)) return false;
   unsigned sum=c.a+v+(c.p&1u); uint8_t old=c.a;
   c.a=(uint8_t)sum; c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
      ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u)); nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false; c.pc+=2; n=5; break;
  case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9: if(!ret(b,&c)) return false; n=7; break;
  default: return false;
  }
 } else if(c.pc>=scan && c.pc<entry) {
  unsigned off=(unsigned)(c.pc-scan);
  d=direct?0u:3u;
  if(c.sp!=(uint8_t)((special?root:(low || scan_frame)?0xe0u:0xedu)-d) ||
     ((special || low)?false:!frame(b,c.sp,d,jp)) ||
     (!direct && !sw(b,c.sp,1,(uint16_t)(entry+5u))) ||
     (off>=7u && b->mpr[3]!=0x6b)) return false;
  switch(off) {
  case 0: if(!wr(b,0x208c,c.a)) return false; c.pc+=2; n=4; break;
  case 2: c.a=3; nz(&c,c.a); c.pc+=2; n=2; break;
  case 4: if(!call(b,&c,mapper)) return false; n=7; break;
  case 7: c.y=0; ++c.pc; n=2; break; /* CLY does not affect P */
  case 8: case 22:
   if(!indirect(b,c.y,&a) || !rd(b,a,&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=7; break;
  case 10: case 31:
   if(c.p&2u) { c.pc=(uint16_t)(scan+36u); n=4; }
   else { c.pc+=2; n=2; } break;
  case 12: case 13: case 33: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
  case 14: c.p=(uint8_t)((c.p&~1u)|(c.a>=0xffu)); nz(&c,(uint8_t)(c.a-0xffu)); c.pc+=2; n=2; break;
  case 16: if(c.p&2u) { c.pc=(uint16_t)(scan+33u); n=4; } else { c.pc+=2; n=2; } break;
  case 18: if(!rd(b,0x208d,&v)) return false; --v;
   if(!wr(b,0x208d,v)) return false;
   nz(&c,v); c.pc+=2; n=6; break;
  case 20: if(!(c.p&0x80u)) { c.pc=(uint16_t)(scan+30u); n=4; } else { c.pc+=2; n=2; } break;
  case 24: c.a&=0x7fu; nz(&c,c.a); c.pc+=2; n=2; break;
  case 26: if(!rd(b,0x208c,&w)) return false; c.a|=w; nz(&c,c.a); c.pc+=2; n=4; break;
  case 28: if(!indirect(b,c.y,&a) || !wr(b,a,c.a)) return false; c.pc+=2; n=7; break;
  case 30: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
  case 34: c.pc=scan+8u; n=4; break;
  case 36: if(!ret(b,&c)) return false; n=7; break;
  default: return false;
  }
 } else if(!direct && c.pc>=entry && c.pc<=entry+7u) {
  unsigned off=(unsigned)(c.pc-entry);
  d=off==0?0u:off<=4?1u:off==6?1u:0u;
  if(c.sp!=(uint8_t)((special?root:(low || scan_frame)?0xe0u:0xedu)-d) ||
     (!special && !low && !frame(b,c.sp,d,jp)) ||
     (off>=6u && b->mpr[3]!=0x6b)) return false;
  switch(off) {
  case 0: if(!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
  case 1: if(!wr(b,0x208d,c.x)) return false; c.pc+=2; n=4; break;
  case 3: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
  case 4: {
   uint16_t raw=(uint16_t)(c.pc+1u);
   if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
   c.pc=scan; n=8; break;
  }
  case 6: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
  case 7: if(!ret(b,&c)) return false; n=7; break;
  default: return false;
  }
 } else return false;
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_startup_46f9_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{ return step(b,cpu,cycles,jp,0,false); }
bool theron_v1_startup_46f9_direct_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t root)
{ return (root==0xe3u || root==0xe2u) && step(b,cpu,cycles,true,root,false); }

bool theron_v1_startup_46f9_wrapped_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t root)
{ return (root==0xe2u || root==0xe5u) && step(b,cpu,cycles,true,root,true); }

bool theron_v1_startup_46ff_direct_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t root)
{ return (root==0xe3u || root==0xe2u) && step(b,cpu,cycles,false,root,false); }

bool theron_v1_startup_46ff_wrapped_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t root)
{ return (root==0xe2u || root==0xe5u) && step(b,cpu,cycles,false,root,true); }
