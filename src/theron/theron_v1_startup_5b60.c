#include "theron_v1_startup_5b60.h"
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
 return sw(b,sp,d+1,jp?0xccb5:0xccc3) &&
  sw(b,sp,d+3,jp?0x4577:0x457d) && sw(b,sp,d+5,jp?0x4621:0x4627) &&
  eq(b,st(sp,d+7),0x6a) && sw(b,sp,d+8,jp?0xcc1c:0xcc2f) &&
  sw(b,sp,d+10,jp?0x4577:0x457d) && sw(b,sp,d+12,jp?0x4621:0x4627) &&
  eq(b,st(sp,d+14),0x69) && sw(b,sp,d+15,jp?0x4204:0x4207) &&
  sw(b,sp,d+17,0x403f);
}
/* The low-JP bitmap path calls the same routine from $C66A.
 * Its far frames remain below this local call. */
static bool low_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned d)
{
 static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 if(!sw(b,sp,d+1,0xc66c) || !sw(b,sp,d+3,0xdbac)) return false;
 for(unsigned i=0;i<sizeof outer;i++)
  if(!eq(b,st(sp,d+5+i),outer[i])) return false;
 return eq(b,0xc66a,0x20) && eq(b,0xc66b,0x60) && eq(b,0xc66c,0x5b) &&
  eq(b,0xdbaa,0x20) && eq(b,0xdbab,0x4e) && eq(b,0xdbac,0xc6);
}
/* JP pose scan calls $5B60 from $DC38. The original far frame
 * and initializer frame remain below the scan's JSR. */
static bool pose_scan_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x4d,0xc1,0x77,0x45,0x21,0x46,0x69,0x89,0x5d,0x09,0x42,0x3f,0x40};
 static const uint8_t inner[]={0x3a,0xdc,0x77,0x45,0x1d,0xd9,0x21,0x46,0x6e,0xd9,0xc2};
 bool third=eq(b,0x21e8u,0x6cu) && eq(b,0x21e9u,0xdcu);
 bool second=eq(b,0x21e8u,0x51u) && eq(b,0x21e9u,0xdcu);
 for(unsigned i=(second || third)?2u:0u;i<sizeof inner;i++) if(!eq(b,(uint16_t)(0x21e8u+i),inner[i])) return false;
 for(unsigned i=0;i<sizeof outer;i++) if(!eq(b,(uint16_t)(0x21f3u+i),outer[i])) return false;
 return third ? (eq(b,0xdc6au,0x20u) && eq(b,0xdc6bu,0x62u) && eq(b,0xdc6cu,0x5bu)) :
  second ? (eq(b,0xdc4fu,0x20u) && eq(b,0xdc50u,0x62u) && eq(b,0xdc51u,0x5bu)) :
  (eq(b,0xdc38u,0x20u) && eq(b,0xdc39u,0x60u) && eq(b,0xdc3au,0x5bu));
}
/* US pose scan has the same enclosing far frame with regional return words. */
static bool pose_us_scan_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x4d,0xc1,0x7d,0x45,0x27,0x46,0x69,0x8b,0x5d,0x0c,0x42,0x3f,0x40};
 static const uint8_t inner[]={0x7d,0x45,0x30,0xd9,0x27,0x46,0x6e,0xd9,0xc2};
 bool first=eq(b,0x21e8,0x4d) && eq(b,0x21e9,0xdc);
 bool second=eq(b,0x21e8,0x64) && eq(b,0x21e9,0xdc);
 bool third=eq(b,0x21e8,0x7f) && eq(b,0x21e9,0xdc);
 if(!first && !second && !third) return false;
 for(unsigned i=0;i<sizeof inner;i++) if(!eq(b,(uint16_t)(0x21ea+i),inner[i])) return false;
 for(unsigned i=0;i<sizeof outer;i++) if(!eq(b,(uint16_t)(0x21f3+i),outer[i])) return false;
 uint16_t site=first?0xdc4bu:second?0xdc62u:0xdc7du;
 return eq(b,site,0x20) && eq(b,site+1u,first?0x62:0x64) && eq(b,site+2u,0x5b);
}
/* $C67D calls $5B62 directly on the US low-bank path. */
static bool us_low_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned d)
{
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 if(!sw(b,sp,d+1,0xc67f) || !sw(b,sp,d+3,0xdbbf)) return false;
 for(unsigned i=0;i<sizeof outer;i++)
  if(!eq(b,st(sp,d+5+i),outer[i])) return false;
 return eq(b,0xc67d,0x20) && eq(b,0xc67e,0x62) && eq(b,0xc67f,0x5b);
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
bool theron_v1_startup_5b60_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 bool scan=b && b->mpr[6]==0x6au && (jp ? pose_scan_frame(b) : pose_us_scan_frame(b));
 bool low=b && jp && b->mpr[6]==0x6au && !scan;
 bool us_low=b && !jp && b->mpr[6]==0x6au && !scan;
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
  b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
  (scan ? (b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[5]<0x68 || b->mpr[5]>0x8f) :
   (low || us_low) ? (b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[5]!=0x70) :
   (b->mpr[3]!=0x6b || b->mpr[6]!=0x6b)) || b->mpr[7]!=0) return false;
 uint16_t base=jp?0x5b60:0x5b62, caller=jp?0xccb3:0xccc1;
 const uint8_t code[]={
  0xa9,1,0xda,0x20,jp?0x8d:0x8f,0x5b,
  0xb9,jp?0x0b:0x0c,0x2c,0x85,0x36,0xb9,jp?0x83:0x84,0x2c,0x85,0x37,
  0xa5,0x36,0xc9,0xff,0xd0,6,0xa5,0x37,0xc9,0xff,0xf0,0x0d,
  0x20,jp?0xe4:0xe6,0x5b,0x48,0x20,jp?0xef:0xf1,0x53,
  0x20,jp?0x34:0x36,0x54,0x68,0x80,2,0xa9,0xff,0xfa,0x60,
  0x0a,0x0a,0x85,0x8a,0x8a,0x18,0x65,0x8a,0xa8,0x60
 };
 if(!scan && !low && !us_low && (!eq(b,caller,0x20) || !eq(b,(uint16_t)(caller+1),(uint8_t)base) ||
    !eq(b,(uint16_t)(caller+2),0x5b))) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!eq(b,(uint16_t)(base+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned off=(uint16_t)(c.pc-base),d,n=0; uint8_t v;
 if(off>=sizeof code) return false;
 if(off>=45) {
  /* $5B8D helper's JSR and saved X sit above the startup frame. */
  d=3;
  if(c.sp!=(scan?0xe4:(low || us_low)?0xe7:0xea) ||
    !(scan?(jp?pose_scan_frame(b):pose_us_scan_frame(b)):us_low?us_low_frame(b,c.sp,d):low?low_frame(b,c.sp,d):frame(b,c.sp,d,jp)) ||
    !sw(b,c.sp,1,(uint16_t)(base+5))) return false;
  switch(off) {
  case 45: case 46: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
   nz(&c,c.a); ++c.pc; n=2; break;
  case 47: if(!wr(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
  case 49: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
  case 50: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 51: {
   if(!rd(b,0x208a,&v)) return false;
   unsigned sum=c.a+v+(c.p&1u); uint8_t old=c.a; c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u)); nz(&c,c.a);
   c.pc+=2; n=4; break;
  }
  case 53: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
  case 54: if(!ret(b,&c)) return false; n=7; break;
  default: return false;
  }
 } else {
  d=off<=2?0u:off>=32 && off<=38?2u:off==44?0u:1u;
  /* PHA at +31 adds a byte until PLA at +38 executes. */
  if(off==31) d=1;
  if(c.sp!=(uint8_t)((scan?0xe7u:(low || us_low)?0xeau:0xedu)-d) ||
     !(scan?(jp?pose_scan_frame(b):pose_us_scan_frame(b)):us_low?us_low_frame(b,c.sp,d):low?low_frame(b,c.sp,d):frame(b,c.sp,d,jp))) return false;
  switch(off) {
  case 0: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
  case 2: if(!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
  case 3: if(!call(b,&c,base+45)) return false; n=7; break;
  case 6: case 11:
   if(!rd(b,(uint16_t)((off==6?(jp?0x2c0b:0x2c0c):(jp?0x2c83:0x2c84))+c.y),&c.a)) return false;
   nz(&c,c.a); c.pc+=3; n=5; break;
  case 9: case 14: if(!wr(b,off==9?0x2036:0x2037,c.a)) return false; c.pc+=2; n=4; break;
  case 16: case 22: if(!rd(b,off==16?0x2036:0x2037,&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=4; break;
  case 18: case 24: cmp(&c,0xff); c.pc+=2; n=2; break;
  case 20: if(!(c.p&2u)) { c.pc=base+28; n=4; } else { c.pc+=2; n=2; } break;
  case 26: if(c.p&2u) { c.pc=base+41; n=4; } else { c.pc+=2; n=2; } break;
  case 28: if(!call(b,&c,base+132)) return false; n=7; break;
  case 31: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 32: if(!call(b,&c,jp?0x53ef:0x53f1)) return false; n=7; break;
  case 35: if(!call(b,&c,jp?0x5434:0x5436)) return false; n=7; break;
  case 38: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 39: c.pc=base+43; n=4; break;
  case 41: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
  case 43: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
  case 44: if(!ret(b,&c)) return false; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
