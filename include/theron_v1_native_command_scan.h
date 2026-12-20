#ifndef THERON_V1_NATIVE_COMMAND_SCAN_H
#define THERON_V1_NATIVE_COMMAND_SCAN_H
#include "theron_v1_native_game_command.h"

/* The first selected command resumes after its MPR3 mapper. The code is
 * source-qualified before the bridge owns this bounded scan. */
static inline bool cs_read(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static inline bool cs_write(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static inline void cs_nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static inline bool cs_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint8_t lo,hi;
 return theron_v1_native_game_command_far_target_frame(b,jp) &&
  cs_read(b,0x21e5,&lo) && cs_read(b,0x21e6,&hi) &&
  lo==0x5c && hi==0xc4;
}
static inline bool cs_source(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint32_t h=2166136261u; uint8_t v;
 for(uint16_t a=0xdae5;a<0xdb12;a++) {
  if(!cs_read(b,a,&v)) return false;
  h=(h^v)*16777619u;
 }
 return h==(jp?0x944e7b85u:0xd43ea841u);
}
static inline bool theron_v1_native_command_scan_begin(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp)
{
 return c && c->pc==0xdae5 && c->sp==0xdf && !(c->p&0x28u) &&
  cs_frame(b,jp) && cs_source(b,jp);
}
/* The TII at $DB0A has a separate interrupt-atomic clock owner. */
static inline bool theron_v1_native_command_scan_transfer(
 TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,bool jp,unsigned ratio)
{
 if(!t || t->active || !c || c->pc!=0xdb0a || c->sp!=0xdf ||
    (c->p&0x28u) || (ratio!=3u && ratio!=12u) || !cs_frame(b,jp) ||
    !cs_source(b,jp)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20ba,.dst=0x2036,.mode=3,
     .len=2,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool theron_v1_native_command_scan_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 if(!cpu || !cycles || cpu->sp!=0xdf || (cpu->p&0x28u) ||
    !cs_frame(b,jp) || !cs_source(b,jp)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 switch(c.pc) {
 case 0xdae5:
  if(!cs_read(b,0x20b9,&c.x)) return false;
  cs_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xdae7:
  if(!cs_read(b,(uint16_t)((jp?0x6939u:0x690du)+c.x),&c.a)) return false;
  cs_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xdaea: case 0xdafe: case 0xdb06:
  if((c.pc==0xdaea && (c.p&2u)) ||
     (c.pc!=0xdaea && !(c.p&2u))) {
   c.pc=c.pc==0xdaea?0xdb08:c.pc==0xdafe?0xdb04:0xdafa; n=4;
  } else { c.pc+=2; n=2; }
  break;
 case 0xdaec: v=c.a; c.a=c.x; c.x=v; ++c.pc; n=3; break;
 case 0xdaed:
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  cs_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xdaee: c.y=c.a; cs_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xdaef: case 0xdaf4:
  if(!cs_read(b,(uint16_t)((jp?0x6a84u:0x6a58u)+c.y+
       (c.pc==0xdaf4?1u:0u)),&c.a)) return false;
  cs_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xdaf2: case 0xdaf7:
  if(!cs_write(b,c.pc==0xdaf2?0x2014:0x2015,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xdaf9: c.y=0; ++c.pc; n=2; break;
 case 0xdafa:
  if(!cs_read(b,0x2014,&lo) || !cs_read(b,0x2015,&hi) ||
     !cs_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  cs_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0xdafc:
  if(!cs_read(b,0x20b8,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u));
  cs_nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; break;
 case 0xdb00: case 0xdb08:
  c.a=c.pc==0xdb00?1u:0u; cs_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdb02: c.pc=0xdb0a; n=4; break;
 case 0xdb04: ++c.y; cs_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xdb05: --c.x; cs_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xdb11:
  if(!cs_read(b,0x21e0,&lo) || !cs_read(b,0x21e1,&hi) ||
     (lo|((unsigned)hi<<8))!=(jp?0x4577u:0x457du)) return false;
  c.sp=0xe1; c.pc=jp?0x4578u:0x457eu; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
