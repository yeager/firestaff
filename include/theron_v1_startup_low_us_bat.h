#ifndef THERON_V1_STARTUP_LOW_US_BAT_H
#define THERON_V1_STARTUP_LOW_US_BAT_H
#include "theron_v1_native_loaded_entry.h"

static inline bool lub_r(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static inline bool lub_w(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static inline bool lub_eq(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return lub_r(b,a,&x) && x==v; }
static inline bool lub_word(TheronV1SceneColdMappedBus *b,uint16_t a,uint16_t v)
{ return lub_eq(b,a,(uint8_t)v) && lub_eq(b,(uint16_t)(a+1),(uint8_t)(v>>8)); }
/* The selected renderer may retain an additional $CCBC return between
 * the two $457D frames. The $DB19 caller was observed with and without
 * that return. Keep both complete stack layouts qualified. */
static inline bool lub_wait_outer_frame(TheronV1SceneColdMappedBus *b,
    const uint8_t *frame,unsigned size)
{
 bool exact=true;
 for(unsigned i=0;i<size;i++)
  if(!lub_eq(b,(uint16_t)(0x21ea+i),frame[i])) { exact=false; break; }
 if(exact) return true;
 if(size==22 && frame[3]==0x97 && lub_eq(b,0x21ed,0x19)) {
  for(unsigned i=0;i<size;i++)
   if(i!=3 && !lub_eq(b,(uint16_t)(0x21ea+i),frame[i])) return false;
  return true;
 }
 if(size==20 && frame[3]==0x19 && lub_word(b,0x21f5,0xccbc)) {
  for(unsigned i=0;i<size;i++)
   if(!lub_eq(b,(uint16_t)(0x21ea+i+(i>=11?2:0)),
       i==3 && lub_eq(b,0x21ed,0x3c) ? 0x3c : frame[i])) return false;
  return true;
 }
 return false;
}
/* The live low-US $DAF9 call enters the inline BAT helper at $D974.
 * Its outer JSR and selected renderer frame remain below the helper. */
static inline bool lub_frame(TheronV1SceneColdMappedBus *b,unsigned stage)
{
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
   0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 static const uint8_t call[]={0x20,0x40,0x45,0x01,0x86,0xbb};
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !lub_eq(b,0x4036,0x50) ||
    !lub_word(b,0x21ed,0xdafb) || !lub_eq(b,0xdaf9,0x20) ||
    !lub_word(b,0xdafa,0xd974)) return false;
 for(unsigned i=0;i<sizeof outer;i++) if(!lub_eq(b,(uint16_t)(0x21ef+i),outer[i])) return false;
 for(unsigned i=0;i<sizeof call;i++) if(!lub_eq(b,(uint16_t)(0xd974+i),call[i])) return false;
 if(stage==1) return lub_word(b,0x21eb,0xd976);
 if(stage==2) return lub_word(b,0x21e9,0xd977) && lub_word(b,0x21eb,0x457d);
 if(stage==3) return lub_word(b,0x21eb,0x457d);
 return stage==0;
}
static inline void lub_nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
/* Execute only the source-qualified caller, leaving either branch target
 * to its own owner. The inline helper itself uses the existing timed owner. */
static inline bool lub_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x20,0x40,0x45,0x01,0x86,0xbb,0x9c,0xb4,0x28,
  0xa9,0x00,0xdd,0x78,0x29,0xa9,0x00,0xfd,0x7c,0x29,0xb0,0x06};
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    (cpu->pc==0xd974u ? (cpu->sp!=0xecu || !lub_frame(b,0)) :
                         (cpu->sp!=0xeau || !lub_frame(b,3)))) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!lub_eq(b,(uint16_t)(0xd974+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v; unsigned sum;
 switch(c.pc) {
 case 0xd974:
  if(!lub_w(b,0x21ec,0xd9) || !lub_w(b,0x21eb,0x76)) return false;
  c.sp=0xea; c.pc=0x4540; n=7; break;
 case 0xd978: if(!lub_w(b,0x20bb,c.x)) return false; c.pc+=2; n=4; break;
 case 0xd97a: if(!lub_w(b,0x28b4,0)) return false; c.pc+=3; n=5; break;
 case 0xd97d: case 0xd982: c.a=0; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd97f:
  if(!lub_r(b,(uint16_t)(0x2978u+c.x),&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u)); lub_nz(&c,(uint8_t)(c.a-v));
  c.pc+=3; n=5; break;
 case 0xd984: {
  if(!lub_r(b,(uint16_t)(0x297cu+c.x),&v)) return false;
  uint8_t old=c.a; sum=(unsigned)old+(v^255u)+(c.p&1u); c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    (((old^c.a)&(old^v)&0x80u)?0x40u:0u));
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 }
 case 0xd987: c.pc=(c.p&1u)?0xd98fu:0xd989u; n=(c.p&1u)?4u:2u; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
