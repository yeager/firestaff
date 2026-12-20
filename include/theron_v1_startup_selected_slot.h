#ifndef THERON_V1_STARTUP_SELECTED_SLOT_H
#define THERON_V1_STARTUP_SELECTED_SLOT_H
#include "theron_v1_startup_selected_caller.h"

/* Selected slot: stop before the two distinct callees. The two stores
 * modify inline operands in the caller's mapped CD RAM, not ROM. */
static inline bool theron_v1_startup_selected_slot_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !sc_frame(b,jp) || !sc_region(b,jp))
  return false;
 uint16_t start=jp?0xce2eu:0xce41u, empty=jp?0xce55u:0xce68u;
 uint16_t table=jp?0x4f3cu:0x4f41u;
 uint16_t operand1=jp?0xce46u:0xce59u, operand2=jp?0xce4du:0xce60u;
 uint16_t call=jp?0x5d97u:0x5d99u, emptycall=jp?0x5ba3u:0x5ba5u;
 uint16_t next=jp?0xd9fbu:0xda0eu;
 const uint8_t code[]={0xbd,(uint8_t)table,(uint8_t)(table>>8),
  0x8d,(uint8_t)operand1,(uint8_t)(operand1>>8),
  0x8d,(uint8_t)operand2,(uint8_t)(operand2>>8),0xa5,0xba,
  0x20,(uint8_t)call,(uint8_t)(call>>8)};
 const uint8_t blank[]={0xa9,0x5b,0x20,(uint8_t)emptycall,
  (uint8_t)(emptycall>>8),0x20,(uint8_t)next,(uint8_t)(next>>8),0x60};
 if(!sc_code(b,start,code,sizeof code) || !sc_code(b,empty,blank,sizeof blank))
  return false;
 const uint8_t bit[]={0x1d,jp?0x6f:0x70,0x29,0x9d,jp?0x6f:0x70,0x29,0x60};
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 uint16_t follow=jp?0xd9fbu:0xda0eu, helper=jp?0x453au:0x4540u;
 const uint8_t follow_code[]={0x20,(uint8_t)helper,(uint8_t)(helper>>8),
                             0x03,0x86,0xbb};
 if(c.pc==call+5u) {
  uint8_t lo,hi;
  if(c.sp!=0xf0u || !sc_word(b,0xf1,(uint16_t)(start+13u)) ||
     !sc_code(b,call+5u,(const uint8_t[]){0x60},1) ||
     !dc_pop(b,&c,&lo) || !dc_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
  *cpu=c; *cycles=7; return true;
 }
 if(c.pc==empty+5u || c.pc==follow) {
  if((c.pc==empty+5u && c.sp!=0xf2u) || !sc_code(b,empty+5u,
      (const uint8_t[]){0x20,(uint8_t)follow,(uint8_t)(follow>>8),0x60},4) ||
     !sc_code(b,follow,follow_code,sizeof follow_code)) return false;
  if(c.pc==empty+5u) {
   if(!sc_jsr(b,&c,follow)) return false;
  } else {
   if(!sc_word(b,0xf1,(uint16_t)(empty+7u)) || c.sp!=0xf0u ||
      !sc_jsr(b,&c,helper)) return false;
  }
  *cpu=c; *cycles=7; return true;
 }
 if(c.pc==call || c.pc==emptycall || c.pc==emptycall+3u ||
    c.pc==emptycall+6u) {
  /* The selected caller's JSR remains below the callee's return. */
  if(!sc_word(b,0xf1,c.pc==call?(uint16_t)(start+13u):
                            (uint16_t)(empty+4u))) return false;
  if(c.pc==call) return false; /* far gateway is owned separately */
  else {
   if(c.sp!=0xf0u || !sc_code(b,emptycall,bit,sizeof bit)) return false;
   if(c.pc==emptycall) {
    if(!dc_r(b,(uint16_t)((jp?0x296fu:0x2970u)+c.x),&v)) return false;
    c.a|=v; dc_nz(&c,c.a); c.pc+=3; n=5;
   } else if(c.pc==emptycall+3u) {
    if(!dc_w(b,(uint16_t)((jp?0x296fu:0x2970u)+c.x),c.a)) return false;
    c.pc+=3; n=5;
   } else {
    if(!dc_pop(b,&c,&lo)||!dc_pop(b,&c,&hi)) return false;
    c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
   }
  }
  *cpu=c; *cycles=n; return true;
 }
 if(c.sp!=0xf2u) return false;
 switch((uint16_t)(c.pc-start)) {
 case 0:
  if(!dc_r(b,(uint16_t)(table+c.x),&c.a)) return false;
  dc_nz(&c,c.a); c.pc+=3; n=5; break;
 case 3: case 6:
  if(!dc_w(b,c.pc==start+3u?operand1:operand2,c.a)) return false;
  c.pc+=3; n=5; break;
 case 11: if(!sc_jsr(b,&c,call)) return false; n=7; break;
 case 9:
  if(!dc_r(b,0x20ba,&v)) return false;
  c.a=v; dc_nz(&c,c.a); c.pc+=2; n=4; break;
 default:
  if(c.pc==empty+2u) {
   if(!sc_jsr(b,&c,emptycall)) return false;
   n=7; break;
  }
  if(c.pc!=empty) return false;
  c.a=0x5b; dc_nz(&c,c.a); c.pc+=2; n=2; break;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
