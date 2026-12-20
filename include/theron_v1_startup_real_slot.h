#ifndef THERON_V1_STARTUP_REAL_SLOT_H
#define THERON_V1_STARTUP_REAL_SLOT_H
#include "theron_v1_startup_ground_continue.h"
#include "theron_v1_startup_ground_glyph_loop.h"

/* JMP ($2003) adds the restored X=$05 to the inline descriptor.
 * The first return enters the band tests, the second the loop advance.
 * The caller retains ownership of a $4958/$495E drawing call. */
static inline bool gr_real_slot_second_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
 const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x19:0x27,0xc8,
  jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
  jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
  jp?0x21:0x27,0x46,0x69,jp?4:7,0x42,0x3f,0x40};
 uint8_t count;
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]==0x6b && b->mpr[5]==0x70 &&
  b->mpr[6]==0x6b && b->mpr[7]==0 && gr_eq(b,0x4036,jp?0x4a:0x50) &&
  gr_code(b,0x21e8,frame,sizeof frame) &&
  theron_v1_scene_cold_bus_read(b,0x21e6,&count) && count>=1 && count<=6 &&
  gr_continue_source(b,jp);
}
static inline bool gr_real_slot_second_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_real_slot_second_frame(b,jp))
  return false;
 uint16_t s=jp?0xc84cu:0xc85au, desc=jp?0xc848u:0xc856u, loop=jp?0xc83du:0xc84bu;
 if(!gr_glyph_hash(b,s,15,jp?0x406002d4u:0xbe433054u)) return false;
 TheronV1ColdCpu c=*cpu; unsigned d=(uint16_t)(c.pc-s),n; uint8_t lo,hi;
 if(c.sp!=(d<=9u?0xe5u:d<=13u?0xe6u:0xe7u)) return false;
 switch(d) {
 case 0:
  if(!theron_v1_scene_cold_bus_read(b,desc,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 3: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 4: gr_add(&c,0x0e); c.pc+=2; n=2; break;
 case 6:
  if(!theron_v1_scene_cold_bus_write(b,desc,c.a)) return false;
  c.pc+=3; n=5; break;
 case 9:
  if(!gr_pop(b,&c,&c.x)) return false;
  gr_nz(&c,c.x); ++c.pc; n=4; break;
 case 10: --c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 11:
  c.pc=(c.p&2u)?(uint16_t)(c.pc+2u):loop; n=(c.p&2u)?2u:4u; break;
 case 13:
  if(!gr_pop(b,&c,&c.x)) return false;
  gr_nz(&c,c.x); ++c.pc; n=4; break;
 case 14:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=(jp?0x4577u:0x457du)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_real_slot_first_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 uint16_t s=jp?0xc772u:0xc780u;
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_outer(b,jp) ||
    b->mpr[5]!=0x70u || !gr_glyph_hash(b,s,80,jp?0x2dd2ce56u:0xb8be0606u))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned d=(uint16_t)(c.pc-s),n;
 uint8_t v,lo,hi;
 bool sub=d>=61u && d<=79u;
 if(sub) {
  if(c.sp!=0xe5u ||
     (!gr_word(b,0x21e6,s+38u) && !gr_word(b,0x21e6,s+46u) &&
      !gr_word(b,0x21e6,s+50u))) return false;
 } else if(c.sp!=0xe7u) return false;
 switch(d) {
 case 0: case 4: case 13: case 22: case 51: case 61: case 70:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|
       (d==0?0xbbu:d==4||d==61?0xb8u:d==13||d==51?0xb9u:d==22?0xbau:0xb7u)),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 2: c.pc+=(c.p&2u)?2u:31u; n=(c.p&2u)?2u:4u; break;
 case 6: case 15: case 24: case 53: case 63: case 72: {
  unsigned target=d==6?13u:d==15?22u:d==24?31u:d==53?60u:d==63?70u:79u;
  if(c.p&2u) {c.pc=s+target; n=4;} else {c.pc+=2; n=2;} break;
 }
 case 8: case 17: case 26: case 55: case 65: case 74:
  c.a=d==8?8:d==17?9:d==26?10:d==55?7:d==65?6:5;
  gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 10: case 19: case 28: case 57: case 67: case 76:
  if(!gr_jsr(b,&c,jp?0x4958u:0x495eu)) return false;
  n=7; break;
 case 31: c.pc=s+60u; n=4; break;
 case 33: case 41:
  v=d==33?1:2; c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u));
  gr_nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=2; break;
 case 35: case 43:
  c.pc+=(c.p&2u)?2u:(d==35?6u:6u); n=(c.p&2u)?2u:4u; break;
 case 37: case 45: case 49: {
  uint16_t raw=(uint16_t)(c.pc+1u);
  if(!gr_push(b,&c,(uint8_t)(raw>>8)) || !gr_push(b,&c,(uint8_t)raw)) return false;
  c.pc=s+(d==37?70u:61u); n=8; break;
 }
 case 39: c.pc=s+13u; n=4; break;
 case 47: c.pc=s+22u; n=4; break;
 case 60: case 79:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
