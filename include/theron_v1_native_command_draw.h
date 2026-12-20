#ifndef THERON_V1_NATIVE_COMMAND_DRAW_H
#define THERON_V1_NATIVE_COMMAND_DRAW_H
#include "theron_v1_scene_cold_mapped_bus.h"
#include "theron_v1_scene_cold_host.h"
#include "theron_v1_native_loaded_entry.h"

/* Source-qualified $6F:$CFB1 table and coordinate calculation. The
 * subsequent far calls retain their own owners. */
static inline bool cdw_read(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static inline bool cdw_write(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static inline void cdw_nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static inline void cdw_cmp(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(c->a>=v)); cdw_nz(c,(uint8_t)(c->a-v)); }
static inline void cdw_adc(TheronV1ColdCpu *c,uint8_t v)
{
 unsigned sum=c->a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
 c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
     ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u));
 c->a=r; cdw_nz(c,r);
}
static inline void cdw_sbc(TheronV1ColdCpu *c,uint8_t v)
{
 unsigned a=c->a, sub=(unsigned)v+((c->p&1u)?0u:1u);
 uint8_t r=(uint8_t)(a-sub);
 c->p=(uint8_t)((c->p&~0x41u)|(a>=sub?1u:0u)|
     (((a^v)&(a^r)&0x80u)?0x40u:0u));
 c->a=r; cdw_nz(c,r);
}
static inline bool cdw_word(TheronV1SceneColdMappedBus *b,uint16_t a,uint16_t w)
{
 uint8_t lo,hi;
 return cdw_read(b,a,&lo) && cdw_read(b,(uint16_t)(a+1u),&hi) &&
     (uint16_t)(lo|((uint16_t)hi<<8))==w;
}
/* The second and third commands share $CF8F, but retain different
 * source JSR frames beneath the inline gateway. */
static inline bool cdw_command_frame(TheronV1SceneColdMappedBus *b,uint16_t address,bool jp)
{
 if(cdw_word(b,address,0xd0a9u)) return true;
 if(jp || !cdw_word(b,address,0xd107u)) return false;
 const uint8_t call[]={0x20,0x8f,0xcf};
 uint8_t v;
 for(unsigned i=0;i<sizeof call;i++)
  if(!cdw_read(b,(uint16_t)(0xd105u+i),&v) || v!=call[i]) return false;
 return true;
}
static inline bool cdw_push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
 if(!cdw_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
 --c->sp; return true;
}
static inline bool cdw_pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return cdw_read(b,(uint16_t)(0x2100u|c->sp),v); }
static inline bool cdw_source(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint32_t hash=UINT32_C(2166136261); uint8_t v;
 for(unsigned i=0;i<0x6au;i++) {
  if(!cdw_read(b,(uint16_t)(0xcfb1u+i),&v)) return false;
  hash=(hash^v)*UINT32_C(16777619);
 }
 return hash==(jp?UINT32_C(0xb8c79f07):UINT32_C(0xeadb8e65));
}
static inline bool theron_v1_command_draw_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 if(!b || !b->bound || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
    b->mpr[6]!=0x6fu || !cpu || !cycles || (cpu->p&0x28u) ||
    !cdw_source(b,jp)) return false;
 TheronV1ColdCpu c=*cpu;
 uint16_t mapper=jp?0x44e7u:0x44edu;
 unsigned n=0; uint8_t v;
 uint16_t random=jp?0x463eu:0x4644u, mix=(uint16_t)(random+0x23u);
 uint16_t face=jp?0x511au:0x511fu;
 if(c.pc==0xd046u || (c.pc>=face && c.pc<face+16u)) {
  const uint8_t call[]={0x20,jp?0x1a:0x1f,0x51,0x73,0xb9,0x20,0x45,0x20,2,0};
  const uint8_t code[]={0x29,3,0x4a,0x6a,0x6a,0x85,0xc4,0xa5,0x37,
      0x29,0x3f,0x05,0xc4,0x85,0x37,0x60};
  for(unsigned i=0;i<sizeof call;i++)
   if(!cdw_read(b,(uint16_t)(0xd046u+i),&v) || v!=call[i]) return false;
  for(unsigned i=0;i<sizeof code;i++)
   if(!cdw_read(b,(uint16_t)(face+i),&v) || v!=code[i]) return false;
  if(!cdw_word(b,0x21dcu,jp?0x4577u:0x457du) ||
     !cdw_command_frame(b,0x21deu,jp)) return false;
  if(c.pc==0xd046u) {
   if(c.sp!=0xdbu || !cdw_push(b,&c,0xd0) || !cdw_push(b,&c,0x48)) return false;
   c.pc=face; n=7;
  } else {
   if(c.sp!=0xd9u || !cdw_word(b,0x21dau,0xd048u)) return false;
   switch(c.pc-face) {
   case 0: c.a&=3u; cdw_nz(&c,c.a); c.pc+=2; n=2; break;
   case 2: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
    cdw_nz(&c,c.a); ++c.pc; n=2; break;
   case 3: case 4: {
    unsigned carry=c.a&1u, old=c.p&1u;
    c.a=(uint8_t)((c.a>>1)|(old<<7)); c.p=(uint8_t)((c.p&~1u)|carry);
    cdw_nz(&c,c.a); ++c.pc; n=2; break;
   }
   case 5: if(!cdw_write(b,0x20c4,c.a)) return false;
    c.pc+=2; n=4; break;
   case 7: if(!cdw_read(b,0x2037,&c.a)) return false;
    cdw_nz(&c,c.a); c.pc+=2; n=4; break;
   case 9: c.a&=0x3fu; cdw_nz(&c,c.a); c.pc+=2; n=2; break;
   case 11: if(!cdw_read(b,0x20c4,&v)) return false;
    c.a|=v; cdw_nz(&c,c.a); c.pc+=2; n=4; break;
   case 13: if(!cdw_write(b,0x2037,c.a)) return false;
    c.pc+=2; n=4; break;
   case 15: {
    uint8_t lo,hi;
    if(!cdw_pop(b,&c,&lo) || !cdw_pop(b,&c,&hi) ||
       (uint16_t)(lo|((uint16_t)hi<<8))!=0xd048u) return false;
    c.pc=0xd049; n=7; break;
   }
   default: return false;
   }
  }
  *cpu=c; *cycles=n; return true;
 }
 if(c.pc==0xcfd6u || c.pc==0xcfd9u || c.pc==0xd03au ||
    c.pc==0xd03du || c.pc==0xd03fu || c.pc==0xd042u ||
    (c.pc>=random && c.pc<random+12u) || (c.pc>=mix && c.pc<mix+0x1au)) {
  uint32_t hash=UINT32_C(2166136261);
  for(unsigned i=0;i<0x3bu;i++) {
   if(!cdw_read(b,(uint16_t)(random+i),&v)) return false;
   hash=(hash^v)*UINT32_C(16777619);
  }
  if(hash!=(jp?UINT32_C(0x80e27b70):UINT32_C(0xd601232c)) ||
     !cdw_word(b,0x21dcu,jp?0x4577u:0x457du) ||
     !cdw_command_frame(b,0x21deu,jp)) return false;
  if(c.pc==0xcfd6u || c.pc==0xcfd9u || c.pc==0xd03au ||
     c.pc==0xd03du || c.pc==0xd03fu || c.pc==0xd042u) {
   if(c.sp!=0xdbu) return false;
   if(c.pc==0xcfd6u) {
    if(!cdw_push(b,&c,0xcf) || !cdw_push(b,&c,0xd8)) return false;
    c.pc=random; n=7;
   } else if(c.pc==0xcfd9u) {
    c.pc=(c.p&2u)?0xcfdbu:0xcfb9u; n=(c.p&2u)?2u:4u;
   } else {
    const uint8_t code[]={0x20,jp?0x44:0x4a,0x46,0xd0,5,
     0x20,jp?0x44:0x4a,0x46,0x80,2,0xa5,0xb8};
    for(unsigned i=0;i<sizeof code;i++)
     if(!cdw_read(b,(uint16_t)(0xd03au+i),&v) || v!=code[i]) return false;
    if(c.pc==0xd03du) { c.pc=(c.p&2u)?0xd03fu:0xd044u; n=(c.p&2u)?2u:4u; }
    else if(c.pc==0xd042u) { c.pc=0xd046u; n=4; }
    else {
     if(!cdw_push(b,&c,0xd0) || !cdw_push(b,&c,c.pc==0xd03au?0x3c:0x41)) return false;
     c.pc=(uint16_t)(random+6u); n=7;
    }
   }
  } else if(c.pc>=random && c.pc<random+12u) {
   uint16_t selector=c.pc>=random+6u?(uint16_t)(random+6u):random;
   if(c.sp!=0xd9u || !(cdw_word(b,0x21dau,0xcfd8u) ||
       cdw_word(b,0x21dau,0xd03cu) || cdw_word(b,0x21dau,0xd041u))) return false;
   switch(c.pc-selector) {
   case 0:
    if(!cdw_push(b,&c,(uint8_t)((random+2u)>>8)) ||
       !cdw_push(b,&c,(uint8_t)(random+2u))) return false;
    c.pc=mix; n=7; break;
   case 3: c.a&=selector==random?1u:3u; cdw_nz(&c,c.a); c.pc+=2; n=2; break;
   case 5: {
    uint8_t lo,hi;
    if(!cdw_pop(b,&c,&lo) || !cdw_pop(b,&c,&hi) ||
       !((lo==0xd8u && hi==0xcfu) || (lo==0x3cu && hi==0xd0u) ||
         (lo==0x41u && hi==0xd0u))) return false;
    c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
   }
   default: return false;
   }
  } else {
   if(c.sp!=0xd7u ||
      !(cdw_word(b,0x21d8u,(uint16_t)(random+2u)) ||
        cdw_word(b,0x21d8u,(uint16_t)(random+8u))) ||
      !(cdw_word(b,0x21dau,0xcfd8u) || cdw_word(b,0x21dau,0xd03cu) ||
        cdw_word(b,0x21dau,0xd041u))) return false;
   switch(c.pc-mix) {
   case 0: case 4:
    if(!cdw_read(b,0x28b9u,&c.a)) return false;
    cdw_nz(&c,c.a); c.pc+=3; n=5; break;
   case 3: {
    unsigned carry=c.a>>7; c.a<<=1;
    c.p=(uint8_t)((c.p&~1u)|carry); cdw_nz(&c,c.a); ++c.pc; n=2; break;
   }
   case 7: {
    unsigned carry=c.a>>7, old=c.p&1u;
    c.a=(uint8_t)((c.a<<1)|old); c.p=(uint8_t)((c.p&~1u)|carry);
    cdw_nz(&c,c.a); ++c.pc; n=2; break;
   }
   case 8: case 18: cdw_adc(&c,c.pc-mix==8?0x4eu:0xc3u);
    c.pc+=2; n=2; break;
   case 10: c.a^=0x3au; cdw_nz(&c,c.a); c.pc+=2; n=2; break;
   case 12: case 20:
    if(!cdw_write(b,c.pc-mix==12?0x28b9u:0x28bau,c.a)) return false;
    c.pc+=3; n=5; break;
   case 15: if(!cdw_read(b,0x28bau,&v)) return false;
    c.a^=v; cdw_nz(&c,c.a); c.pc+=3; n=5; break;
   case 23: {
    uint8_t lo,hi;
    if(!cdw_pop(b,&c,&lo) || !cdw_pop(b,&c,&hi) ||
       !((uint16_t)(lo|((uint16_t)hi<<8))==(uint16_t)(random+2u) ||
         (uint16_t)(lo|((uint16_t)hi<<8))==(uint16_t)(random+8u))) return false;
    c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
   }
   default: return false;
   }
  }
 } else if(c.pc>=mapper && c.pc<mapper+10u) {
  const uint8_t code[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
  for(unsigned i=0;i<sizeof code;i++)
   if(!cdw_read(b,(uint16_t)(mapper+i),&v) || v!=code[i]) return false;
  unsigned off=c.pc-mapper;
  unsigned frame=off==1u || off==8u ? 2u : off>=2u && off<=7u ? 3u : 1u;
  if(!cdw_word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+frame)),0xcfbdu) ||
     !cdw_word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+frame+2u)),jp?0x4577u:0x457du) ||
     !cdw_command_frame(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+frame+4u)),jp)) return false;
  switch(off) {
  case 0: if(!cdw_push(b,&c,(uint8_t)(c.p|0x10u))) return false;
   ++c.pc; n=3; break;
  case 1: if(!cdw_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!cdw_read(b,0x2000,&v)) return false;
   unsigned sum=c.a+v+(c.p&1u); uint8_t r=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
      ((~(c.a^v)&(c.a^r)&0x80u)?0x40u:0u));
   c.a=r; cdw_nz(&c,r); c.pc+=2; n=4; break;
  }
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!cdw_pop(b,&c,&c.a)) return false;
   cdw_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!cdw_pop(b,&c,&c.p)) return false;
   c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9:
   if(!cdw_word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),0xcfbdu) ||
      !cdw_pop(b,&c,&v) || !cdw_pop(b,&c,&v)) return false;
   c.pc=0xcfbe; n=7; break;
  default: return false;
  }
 } else {
  if(c.sp!=0xdbu || !cdw_word(b,0x21dcu,jp?0x4577u:0x457du) ||
     !cdw_command_frame(b,0x21deu,jp)) return false;
  switch(c.pc) {
  case 0xcfb1: if(!cdw_write(b,0x20b6,c.a)) return false; c.pc+=2; n=4; break;
  case 0xcfb3: v=c.x; c.p=(uint8_t)((c.p&~1u)|(v>=0x12u));
   cdw_nz(&c,(uint8_t)(v-0x12u)); c.pc+=2; n=2; break;
  case 0xcfb5: c.pc=(c.p&2u)?0xcfb7u:0xcfb9u; n=(c.p&2u)?2u:4u; break;
  case 0xcfb7: if(!cdw_read(b,0x20b5,&v) || !cdw_write(b,0x20b5,(uint8_t)(v+1u))) return false;
   cdw_nz(&c,(uint8_t)(v+1u)); c.pc+=2; n=6; break;
  case 0xcfb9: c.a=3; cdw_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xcfbb:
   if(!cdw_push(b,&c,0xcf) || !cdw_push(b,&c,0xbd)) return false;
   c.pc=mapper; n=7; break;
  case 0xcfbe: case 0xcfc0: case 0xcfc5: {
   if(c.pc==0xcfbeu) { if(!cdw_read(b,0x20b6,&c.y)) return false; c.pc+=2; n=4; }
   else { if(!cdw_read(b,(uint16_t)((c.pc==0xcfc0u?0x76beu:0x76bfu)+c.y),&c.a)) return false;
    c.pc+=3; n=5; }
   cdw_nz(&c,c.pc==0xcfc0u?c.y:c.a); break;
  }
  case 0xcfc3: case 0xcfc8:
   if(!cdw_write(b,c.pc==0xcfc3u?0x20b2u:0x20b3u,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0xcfca: case 0xcfcb: ++c.y; cdw_nz(&c,c.y); ++c.pc; n=2; break;
  case 0xcfcc: if(!cdw_write(b,0x20b6,c.y)) return false; c.pc+=2; n=4; break;
  case 0xcfce: if(!cdw_read(b,0x20b2,&v)) return false;
   c.a|=v; cdw_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xcfd0: c.pc=(c.p&2u)?0xcfaeu:0xcfd2u; n=(c.p&2u)?4u:2u; break;
  case 0xcfd2: case 0xcfdb: case 0xcfe1: case 0xcfe5:
  case 0xcfec: case 0xcff6: case 0xcffa: case 0xd001: case 0xd010:
   if(!cdw_read(b,c.pc==0xcfd2u || c.pc==0xcfdbu || c.pc==0xcfe5u ||
      c.pc==0xcffau?0x20b3u:0x20b2u,&c.a)) return false;
   cdw_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xcfd4: c.pc=(c.p&0x80u)?0xcfd6u:0xcfdbu; n=(c.p&0x80u)?2u:4u; break;
  case 0xcfdd: c.a&=0x7f; cdw_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xcfdf: case 0xcff0: case 0xd005: case 0xd00d: case 0xd014:
   if(!cdw_write(b,c.pc==0xcfdfu?0x20b3u:c.pc==0xd00du?0x20b4u:0x20b2u,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0xcfe3: case 0xcff8: cdw_cmp(&c,c.pc==0xcfe3u?0x7fu:0x45u); c.pc+=2; n=2; break;
  case 0xcfe7: case 0xcfee: case 0xcffc: case 0xd003: case 0xd012:
   cdw_sbc(&c,c.pc==0xcfe7u || c.pc==0xcffcu?0u:c.pc==0xcfeeu?0x7fu:c.pc==0xd003u?0x45u:0x17u);
   c.pc+=2; n=2; break;
  case 0xcfe9: case 0xcffe:
   c.pc=(c.p&1u)?(uint16_t)(c.pc+2u):(c.pc==0xcfe9u?0xcff6u:0xd00bu);
   n=(c.p&1u)?2u:4u; break;
  case 0xcfeb: case 0xd000: case 0xd00f: c.p|=1u; ++c.pc; n=2; break;
  case 0xcff2: case 0xd007: case 0xd00b: case 0xd016:
   c.a=c.pc==0xcff2u?0x0au:c.pc==0xd007u?6u:c.pc==0xd00bu?0u:5u;
   cdw_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xcff4: case 0xd009: c.pc=0xd018; n=4; break;
  case 0xd01d:
   if(!cdw_read(b,0xd01du,&v) || v!=0xf0u ||
      !cdw_read(b,0xd01eu,&v) || v!=0x9au) return false;
   c.pc=(c.p&2u)?0xcfb9u:0xd01fu; n=(c.p&2u)?4u:2u; break;
  case 0xd044: if(!cdw_read(b,0x20b8,&c.a)) return false;
   cdw_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xd01f: case 0xd022: case 0xd024: case 0xd026: case 0xd028:
  case 0xd02a: case 0xd02c: case 0xd02e: case 0xd030: case 0xd032:
  case 0xd034: case 0xd036: case 0xd038: {
   const uint8_t code[]={0xf0,0x9a,0x20,jp?0x42:0x47,0x51,0xa0,2,
    0xb1,0x3a,0x29,0x80,0x05,0xb2,0x91,0x3a,0xa0,3,0xb1,0x3a,
    0x05,0xb5,0x91,0x3a,0xa5,0xb8,0xc9,0xff,0xf0,0x05};
   for(unsigned i=0;i<sizeof code;i++)
    if(!cdw_read(b,(uint16_t)(0xd01du+i),&v) || v!=code[i]) return false;
   uint8_t lo,hi;
   switch(c.pc) {
   case 0xd01f:
    if(!cdw_push(b,&c,0xd0) || !cdw_push(b,&c,0x21)) return false;
    c.pc=jp?0x5142u:0x5147u; n=7; break;
   case 0xd022: case 0xd02c:
    c.y=c.pc==0xd022u?2u:3u; cdw_nz(&c,c.y); c.pc+=2; n=2; break;
   case 0xd024: case 0xd02e: case 0xd02a: case 0xd032: {
    if(!cdw_read(b,0x203a,&lo) || !cdw_read(b,0x203b,&hi)) return false;
    uint16_t a=(uint16_t)((lo|((uint16_t)hi<<8))+c.y);
    if(c.pc==0xd02au || c.pc==0xd032u) {
     if(!cdw_write(b,a,c.a)) return false;
     c.pc+=2; n=7;
    } else {
     if(!cdw_read(b,a,&c.a)) return false;
     cdw_nz(&c,c.a); c.pc+=2; n=7;
    }
    break;
   }
   case 0xd026: c.a&=0x80u; cdw_nz(&c,c.a); c.pc+=2; n=2; break;
   case 0xd028: case 0xd030:
    if(!cdw_read(b,c.pc==0xd028u?0x20b2u:0x20b5u,&v)) return false;
    c.a|=v; cdw_nz(&c,c.a); c.pc+=2; n=4; break;
   case 0xd034: if(!cdw_read(b,0x20b8,&c.a)) return false;
    cdw_nz(&c,c.a); c.pc+=2; n=4; break;
   case 0xd036: cdw_cmp(&c,0xff); c.pc+=2; n=2; break;
   case 0xd038: c.pc=(c.p&2u)?0xd03fu:0xd03au; n=(c.p&2u)?4u:2u; break;
   default: return false;
   }
   break;
  }
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
/* The two-byte TII is clocked atomically by the bridge. */
static inline bool theron_v1_command_draw_transfer(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,unsigned ratio)
{
 const uint8_t code[]={0x73,0xb9,0x20,0x45,0x20,2,0};
 uint8_t v;
 if(!t || t->active || !c || c->pc!=0xd049u || c->sp!=0xdbu ||
    (c->p&0x28u) || (ratio!=3u && ratio!=12u) || !cdw_source(b,jp) ||
    !cdw_word(b,0x21dcu,jp?0x4577u:0x457du) || !cdw_command_frame(b,0x21deu,jp))
  return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!cdw_read(b,(uint16_t)(0xd049u+i),&v) || v!=code[i]) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20b9,.dst=0x2045,.mode=3,
    .len=2,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
#endif
