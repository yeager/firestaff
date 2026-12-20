#ifndef THERON_V1_STARTUP_US_TILE_CALLER_H
#define THERON_V1_STARTUP_US_TILE_CALLER_H
#include "theron_v1_startup_us_tile_vdc.h"

/* US $A17A resumes after the first tile RTS. Subsequent calls retain
 * their actual BSR/JSR return addresses. The three tile entries are
 * handoffs; the small address adjustment and final copy are owned here. */
static inline bool gr_us_tile_caller_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,uint8_t sp)
{
 return c && !(c->p&0x28u) && gr_nested_glyph_frame(b,false,sp) &&
  gr_glyph_hash(b,0xa17a,0x40,0x35ac04d0u) &&
  gr_glyph_hash(b,0xa277,0x1a,0x77f50c49u);
}
static inline bool gr_us_tile_caller_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t sp)
{
 if(!cycles || !gr_us_tile_caller_frame(b,cpu,sp)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 bool sub=c.pc>=0xa277 && c.pc<=0xa290;
 if(sub) {
  if(c.sp!=(uint8_t)(sp-5u)) return false;
  uint16_t raw;
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
     !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi)) return false;
  raw=(uint16_t)(lo|((unsigned)hi<<8));
  if((c.pc<0xa283 && raw!=0xa182u && raw!=0xa1a8u) ||
     (c.pc>=0xa283 && raw!=0xa196u)) return false;
 } else if(c.pc==0xa1b9u && c.sp==(uint8_t)(sp-5u)) {
  if(!gr_word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),0xa193u)) return false;
 } else if(c.sp!=(uint8_t)(sp-3u)) return false;
#define R(a,v) do { if(!theron_v1_scene_cold_bus_read(b,(a),&(v))) return false; } while(0)
#define W(a,v) do { if(!theron_v1_scene_cold_bus_write(b,(a),(v))) return false; } while(0)
 switch(c.pc) {
 case 0xa17a: R(0x209d,c.a); gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa17c: case 0xa18e: case 0xa1a2:
  c.p=(uint8_t)((c.p&~1u)|(c.a>=3u)); gr_nz(&c,(uint8_t)(c.a-3u));
  c.pc+=2; n=2; break;
 case 0xa17e: case 0xa190: case 0xa1a4: {
  bool take=!(c.p&1u); uint16_t target=c.pc==0xa17e?0xa18cu:0xa1b2u;
  c.pc=take?target:(uint16_t)(c.pc+2u); n=take?4:2; break;
 }
 case 0xa180: case 0xa194: case 0xa1a6: {
  uint16_t raw=c.pc+2u, target=c.pc==0xa194?0xa283u:0xa277u;
  if(!gr_push(b,&c,(uint8_t)(raw>>8)) || !gr_push(b,&c,(uint8_t)raw)) return false;
  c.pc=target; n=7; break;
 }
 case 0xa183: case 0xa197: case 0xa1a9:
  R(0x209d,c.x); gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xa185: case 0xa199: case 0xa1ab: {
  uint16_t base=c.pc==0xa185?0xa108u:c.pc==0xa199?0xa100u:0xa108u;
  R((uint16_t)(base+c.x),c.a); gr_nz(&c,c.a); c.pc+=3; n=5; break;
 }
 case 0xa188: case 0xa19c: case 0xa1ae:
  c.y=c.pc==0xa188?6u:c.pc==0xa19c?8u:14u;
  gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xa18a: case 0xa192: case 0xa19e: case 0xa1b0: {
  uint16_t raw=c.pc+1u;
  if(!gr_push(b,&c,(uint8_t)(raw>>8)) || !gr_push(b,&c,(uint8_t)raw)) return false;
  n=c.pc==0xa1a6u?7u:8u;
  c.pc=c.pc==0xa18a?0xa1d3u:c.pc==0xa192?0xa1b2u:0xa1bau;
  break;
 }
 case 0xa18c: case 0xa1a0:
  R(c.pc==0xa18c?0x209eu:0x209du,c.a); gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa277: case 0xa283: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xa278: c.a=0x10; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa27a: case 0xa286: case 0xa28c: {
  R(c.pc==0xa27a?0x2093u:c.pc==0xa286?0x2093u:0x2094u,v);
  gr_adc(&c,v); c.pc+=2; n=4; break;
 }
 case 0xa27c: case 0xa288: case 0xa28e:
  W(c.pc==0xa28e?0x2094u:0x2093u,c.a); c.pc+=2; n=4; break;
 case 0xa27e: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2u:4u; break;
 case 0xa280: R(0x2094,v); ++v; W(0x2094,v); gr_nz(&c,v); c.pc+=2; n=6; break;
 case 0xa284: case 0xa28a:
  R(c.pc==0xa284?0x2097u:0x2098u,c.a); gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa282: case 0xa290:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 case 0xa1b2: return false; /* Clock the TII via gr_us_tile_caller_transfer. */
 case 0xa1b9:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
#undef R
#undef W
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_us_tile_caller_transfer(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,uint8_t sp,unsigned ratio)
{
 if(!t || t->active || (ratio!=3u && ratio!=12u) || !c || c->pc!=0xa1b2u ||
    !gr_us_tile_caller_frame(b,c,sp)) return false;
 bool direct=c->sp==(uint8_t)(sp-3u), sub=c->sp==(uint8_t)(sp-5u);
 if(!direct && !sub) return false;
 if(sub && !gr_word(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),0xa193u)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2095,.dst=0x2093,.mode=3,.len=2,
  .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
}
#endif
