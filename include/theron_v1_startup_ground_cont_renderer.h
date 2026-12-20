#ifndef THERON_V1_STARTUP_GROUND_CONT_RENDERER_H
#define THERON_V1_STARTUP_GROUND_CONT_RENDERER_H
#include "theron_v1_startup_ground_continue.h"
#include "theron_v1_startup_ground_return.h"

/* The $C845/$C853 caller leaves two saved X bytes above the selected
 * gateway. All inner stack positions are shifted by two. The caller
 * owns those bytes until its later continuation. */
static inline bool gr_cont_outer(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint8_t count;
 const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x19:0x27,0xc8,
  jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
  jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
  jp?0x21:0x27,0x46,0x69,jp?4:7,0x42,0x3f,0x40};
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]==0x6b && b->mpr[6]==0x6b && b->mpr[7]==0 &&
  gr_eq(b,0x4036,jp?0x4a:0x50) && gr_code(b,0x21e8,frame,sizeof frame) &&
  theron_v1_scene_cold_bus_read(b,0x21e6u,&count) && count>=1u && count<=6u &&
  gr_continue_source(b,jp) &&
  gr_code(b,jp?0xc845u:0xc853u,
      (const uint8_t[]){0x20,jp?0x3a:0x60,0x5e},3);
}
static inline bool theron_v1_startup_ground_cont_renderer_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 static const uint8_t helper[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
 const uint8_t wrapper[]={0x20,jp?0x81:0x83,0x59,0x43,0x20,0x48,0xa9,0x09,
  0x20,jp?0xfb:0x01,jp?0x44:0x45,0x43,0x10,0x48,0xad,0x73,0x28,
  0x48,0xa5,0x9f,0x48,0x20,jp?0x7d:0x0a,jp?0xa4:0xa3};
 uint16_t w=jp?0x5e3a:0x5e60,h=jp?0x5981:0x5983,m=jp?0x44fb:0x4501;
 uint16_t raw=jp?0xc847:0xc855;
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_cont_outer(b,jp) ||
    !gr_code(b,w,wrapper,sizeof wrapper)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0;
 uint8_t lo,hi,v;
 if(c.pc>=h && c.pc<h+sizeof helper) {
  unsigned d=c.pc-h; uint8_t sp;
  switch(d) {
  case 0: sp=0xe1; break;
  case 1: sp=0xe2; break;
  case 2: case 3: case 5: case 6: case 8: case 10: case 12: case 14: sp=0xe3; break;
  case 15: case 17: case 21: sp=0xe4; break;
  case 18: case 20: sp=0xe5; break;
  case 22: case 24: case 26: case 27: case 28: case 30: case 31: sp=0xe3; break;
  default: return false;
  }
  if(c.sp!=sp || b->mpr[5]!=0x70 || !gr_code(b,h,helper,sizeof helper) ||
     (d==0 && !gr_word(b,0x21e2,h==0x5981?0x5e3c:0x5e62)) ||
     (d<=14 && !gr_word(b,0x21e4,raw)) ||
     ((d==15 || d==17) && !gr_eq(b,0x21e5,(uint8_t)(raw>>8))) ||
     (d>=18 && !gr_eq(b,0x2001,(uint8_t)raw)) ||
     (d>=20 && !gr_eq(b,0x2002,(uint8_t)(raw>>8))) ||
     (d>=22 && !gr_word(b,0x2003,w+3u))) return false;
  switch(d) {
  case 0: if(!gr_pop(b,&c,&c.x)) return false; gr_nz(&c,c.x); ++c.pc; n=4; break;
  case 1: if(!gr_pop(b,&c,&c.y)) return false; gr_nz(&c,c.y); ++c.pc; n=4; break;
  case 2: ++c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2u:4u; break;
  case 5: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 6: case 8:
   if(!theron_v1_scene_cold_bus_write(b,d==6?0x2003:0x2004,d==6?c.x:c.y)) return false;
   c.pc+=2; n=4; break;
  case 10: case 12:
   if(!theron_v1_scene_cold_bus_read(b,d==10?0x2001:0x2002,&v)) return false;
   if(d==10) c.x=v; else c.y=v; gr_nz(&c,v); c.pc+=2; n=4; break;
  case 14: case 17:
   if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 15: case 18:
   if(!theron_v1_scene_cold_bus_write(b,d==15?0x2001:0x2002,c.a)) return false;
   c.pc+=2; n=4; break;
  case 20: case 21: if(!gr_push(b,&c,d==20?c.y:c.x)) return false; ++c.pc; n=3; break;
  case 22: c.y=1; gr_nz(&c,c.y); c.pc+=2; n=2; break;
  case 24: case 28:
   if(!theron_v1_scene_cold_bus_read(b,0x2001,&lo) ||
      !theron_v1_scene_cold_bus_read(b,0x2002,&hi) ||
      !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=7; break;
  case 26: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 27: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 30: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 31: c.pc=w+3u; n=7; break;
  default: return false;
  }
 } else if(c.pc>=m && c.pc<m+10u) {
  unsigned d=c.pc-m, pushed=d==0||d==9?0u:d==1||d==8?1u:2u;
  if(c.sp!=(uint8_t)(0xe0u-pushed) || !gr_word(b,0x21e1,(uint16_t)(w+10u)) ||
     !gr_code(b,m,map,sizeof map) || !gr_word(b,0x2001,raw) ||
     !gr_word(b,0x2003,w+3u) || b->mpr[5]!=(d>=7u?0x71u:0x70u)) return false;
  switch(d) {
  case 0: if(!gr_push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!gr_push(b,&c,c.a)) return false;
   ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!theron_v1_scene_cold_bus_read(b,0x2000,&v) || v!=0x68) return false;
   uint8_t old=c.a; unsigned sum=old+v+(c.p&1u); c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u)); gr_nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 5: if(c.a!=0x71u || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!gr_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else if(c.pc>=w && c.pc<=w+21u) {
  unsigned d=c.pc-w;
  if(c.sp!=(d<=5u?0xe3u:d<=8u?0xe2u:d<=13u?0xe2u:d<=17u?0xe1u:d<=20u?0xe0u:0xdfu) ||
     b->mpr[5]!=(d<=8u?0x70u:0x71u)) return false;
  if(d==0) {
   if(!gr_word(b,0x21e4,raw)) return false;
  } else if(!gr_word(b,0x2001,raw) || !gr_word(b,0x2003,w+3u)) return false;
  switch(d) {
  case 0: if(!gr_jsr(b,&c,h)) return false; n=7; break;
  case 3: c.a=b->mpr[5]; c.pc+=2; n=4; break;
  case 5: case 13: case 17: case 20:
   if(!gr_push(b,&c,c.a)) return false;
   ++c.pc; n=3; break;
  case 6: c.a=9; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 8: if(!gr_jsr(b,&c,m)) return false; n=7; break;
  case 11: c.a=b->mpr[4]; c.pc+=2; n=4; break;
  case 14: case 18:
   if(!theron_v1_scene_cold_bus_read(b,d==14?0x2873:0x209f,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=d==14?3u:2u; n=d==14?5u:4u; break;
  case 21: if(!gr_jsr(b,&c,jp?0xa47d:0xa30a)) return false; n=7; break;
  default: return false;
  }
 } else return false;
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_cont_glyph_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint16_t w=jp?0x5e3a:0x5e60, raw=jp?0xc847:0xc855;
 const uint8_t call[]={0x20,jp?0x7d:0x0a,jp?0xa4:0xa3};
 const uint8_t code[]={0x73,0x8e,0x20,jp?0x2c:0x09,0x2f,0x18,0x00,
                       0x86,0x9d,0x84,0x9e,0xa5,0x07,0x80,jp?0x95:0x8b};
 return gr_cont_outer(b,jp) && b->mpr[5]==0x71u &&
  gr_word(b,0x21de,(uint16_t)(w+23u)) && gr_eq(b,0x21e3,0x70u) &&
  gr_word(b,0x2001,raw) &&
  gr_word(b,0x2003,(uint16_t)(w+3u)) && gr_code(b,(uint16_t)(w+21u),call,sizeof call) &&
  gr_code(b,jp?0xa47d:0xa30a,code,sizeof code);
}
static inline bool theron_v1_startup_ground_cont_glyph_begin(
 TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,bool jp,unsigned ratio)
{
 if(!t || t->active || !c || (c->p&0x28u) || c->sp!=0xddu ||
    c->pc!=(jp?0xa47du:0xa30au) || (ratio!=3u && ratio!=12u) ||
    !gr_cont_glyph_frame(b,jp)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x208e,.dst=jp?0x2f2c:0x2f09,.mode=3,
     .len=24,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool theron_v1_startup_ground_cont_glyph_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xddu ||
    !gr_cont_glyph_frame(b,jp)) return false;
 uint16_t base=jp?0xa47d:0xa30a;
 TheronV1ColdCpu c=*cpu; unsigned n;
 if(c.pc==base+7u || c.pc==base+9u) {
  if(!theron_v1_scene_cold_bus_write(b,c.pc==base+7u?0x209d:0x209e,
       c.pc==base+7u?c.x:c.y)) return false;
  c.pc+=2u; n=4;
 } else if(c.pc==base+11u) {
  if(!theron_v1_scene_cold_bus_read(b,0x2007,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2u; n=4;
 } else if(c.pc==base+13u) {
  c.pc=jp?0xa421u:0xa2a4u; n=4;
 } else return false;
 *cpu=c; *cycles=n; return true;
}
static inline bool theron_v1_startup_ground_cont_glyph_loop_begin(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp)
{
 return c && !(c->p&0x28u) && c->sp==0xddu &&
  c->pc==(jp?0xa421u:0xa2a4u) && gr_cont_glyph_frame(b,jp) &&
  gr_glyph_hash(b,jp?0xa421:0xa2a4,jp?0x5c:0x5a,jp?0x2563eb52u:0xa7a8cffdu) &&
  gr_glyph_hash(b,jp?0xa407:0xa283,14,0x5adb6e1au);
}
/* One authentic instruction. The caller clocks cycles before interrupt
 * sampling. true includes the final RTS; stop at wrapper+24, SP=$E1. */
static inline bool gr_glyph_loop_execute(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,uint8_t entry_sp)
{
 if(!cpu || !cycles || (cpu->p&0x28u)) return false;
 uint16_t base=jp?0xa421:0xa2a4, helper=jp?0xa407:0xa283;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 if(c.pc>=helper && c.pc<helper+14u) {
  unsigned d=c.pc-helper;
  if(c.sp!=(uint8_t)(entry_sp-2u) ||
      !gr_word(b,(uint16_t)(0x2100u|(uint8_t)(entry_sp-1u)),(uint16_t)(base+0x43u))) return false;
  switch(d) {
  case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 1: case 7:
   if(!theron_v1_scene_cold_bus_read(b,d==1?0x2097:0x2098,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 3: case 9:
   if(!theron_v1_scene_cold_bus_read(b,d==3?0x2093:0x2094,&v)) return false;
   gr_adc(&c,v); c.pc+=2; n=4; break;
  case 5: case 11:
   if(!theron_v1_scene_cold_bus_write(b,d==5?0x2093:0x2094,c.a)) return false;
   c.pc+=2; n=4; break;
  case 13:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else {
  if(c.sp!=entry_sp || c.pc<base || c.pc>base+(jp?0x5bu:0x59u)) return false;
  unsigned d=c.pc-base;
  switch(d) {
  case 0: case 1: case 2: gr_shift(&c,false); ++c.pc; n=2; break;
  case 3: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 4: case 9: case 0x26: {
   uint16_t addr=(uint16_t)((jp?0x4842u:0x4848u)+c.x+
                  (d==4?2u:d==9?3u:0u));
   if(!theron_v1_scene_cold_bus_read(b,addr,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=3; n=5; break;
  }
  case 7: case 12: case 0x1a: case 0x20: case 0x24: case 0x37:
  case 0x4b: case 0x51: case 0x55:
   v=d==7?0x93:d==12?0x94:d==0x1a?0x93:d==0x20?0x94:
     d==0x24?0x9f:d==0x37?0x97:d==0x4b?0x9d:d==0x51?0x9e:0xa0;
   if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|v),c.a)) return false;
   c.pc+=2; n=4; break;
  case 0x0e: case 0x1c: case 0x39: /* $9D, $97, $9E */
  case 0x47: case 0x4d: {
   v=d==0x0e||d==0x47?0x9d:d==0x1c?0x97:0x9e;
   if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|v),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 0x10: case 0x49: case 0x4f:
   if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+d+1u),&v)) return false;
   c.a&=v; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x12: case 0x29:
   if(!theron_v1_scene_cold_bus_write(b,d==0x12?0x2097:0x2098,0)) return false;
   c.pc+=2; n=4; break;
  case 0x14: gr_shift(&c,false); ++c.pc; n=2; break;
  case 0x2b: case 0x2e: case 0x31: case 0x34:
   gr_shift(&c,false); ++c.pc; n=2; break;
  case 0x15: case 0x2c: case 0x2f: case 0x32: case 0x35: {
   uint16_t a=d==0x15?0x2097:0x2098;
   if(!theron_v1_scene_cold_bus_read(b,a,&v)) return false;
   uint8_t r=(uint8_t)((v<<1)|(c.p&1u));
   if(!theron_v1_scene_cold_bus_write(b,a,r)) return false;
   c.p=(uint8_t)((c.p&~1u)|(v>>7)); gr_nz(&c,r); c.pc+=2; n=6; break;
  }
  case 0x17: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x18: case 0x1e:
   if(!theron_v1_scene_cold_bus_read(b,d==0x18?0x2093:0x2094,&v)) return false;
   gr_adc(&c,v); c.pc+=2; n=4; break;
  case 0x22: c.a=0x35; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x3b: case 0x3c: case 0x3d:
   gr_shift(&c,true); ++c.pc; n=2; break;
  case 0x3e: c.pc+=(c.p&2u)?9u:2u; n=(c.p&2u)?4u:2u; break;
  case 0x40: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 0x41: if(!gr_jsr(b,&c,helper)) return false; n=7; break;
  case 0x44: --c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 0x45: c.pc=(uint16_t)(c.pc+((c.p&2u)?2:-4)); n=(c.p&2u)?2u:4u; break;
  case 0x53: c.a=6; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x57: /* STZ $A3 */
   if(!theron_v1_scene_cold_bus_write(b,0x20a3,0)) return false;
   c.pc+=2; n=4; break;
  case 0x59:
   if(!jp) goto ret;
   c.y=3; gr_nz(&c,c.y); c.pc+=2; n=2; break;
  case 0x5b:
   if(!jp) return false;
   goto ret;
  default: return false;
  }
  goto done;
 ret:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
 }
 done: *cpu=c; *cycles=n; return true;
}
static inline bool gr_cont_return_begin(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,bool jp)
{
 uint16_t w=jp?0x5e3a:0x5e60;
 return c && !(c->p&0x28u) && c->pc==w+24u && c->sp==0xdfu &&
  gr_cont_outer(b,jp) && b->mpr[5]==0x71u &&
  gr_word(b,0x21de,w+23u) &&
  gr_eq(b,0x21e3,0x70u) && gr_word(b,0x2001,jp?0xc847:0xc855) &&
  gr_word(b,0x2003,w+3u) &&
  gr_return_code(b,jp) &&
  gr_glyph_hash(b,jp?0x59a3:0x59a5,22,0xf736c13bu) &&
  gr_glyph_hash(b,jp?0xc8b7:0xc8c5,40,jp?0x2726897au:0xbba3f191);
}
/* A loaded caller can arrive after the wrapper's JMP instead of
 * retaining the bridge's continuation phase. Admit only the same selected
 * frame and source-qualified return state. */
static inline bool gr_cont_return_resume(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,bool jp)
{
 return c && !(c->p&0x28u) && c->pc==(jp?0x59a3u:0x59a5u) &&
  c->sp==0xe3u && b && b->bound && b->mpr[5]==0x70u &&
  gr_cont_outer(b,jp) && gr_return_code(b,jp) &&
  gr_glyph_hash(b,c->pc,22,0xf736c13bu) &&
  gr_word(b,0x2001u,jp?0xc847u:0xc855u) &&
  gr_word(b,0x2003u,jp?0x5e3du:0x5e63u);
}
static inline bool gr_cont_return_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,unsigned ratio)
{
 if(!t || t->active || !c || (c->p&0x28u) || c->sp!=0xe1u ||
    c->pc!=(jp?0x5e5eu:0x5e84u) || (ratio!=3u && ratio!=12u) ||
    !gr_cont_outer(b,jp) || b->mpr[5]!=0x71u || !gr_eq(b,0x21e3,0x70u)) return false;
 *t=(TheronV1NativeLoadedTia){.src=jp?0x2f2c:0x2f09,.dst=0x208e,.mode=3,
  .len=24,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
/* Execute one instruction, excluding the reverse TII. Stops at the next
 * far/mapper JSR or alternate branch, before the next owner takes over. */
static inline bool gr_cont_return_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_cont_outer(b,jp)) return false;
 uint16_t w=jp?0x5e3a:0x5e60, h=jp?0x59a3:0x59a5;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 if(c.pc>=w+24u && c.pc<=w+50u) {
  unsigned d=c.pc-w;
  uint8_t sp=d==24 || d==27?0xdf:d<=30?0xe0:d<=43?0xe1:d<=46?0xe2:0xe3;
  if(c.sp!=sp || b->mpr[5]!=(d<=47u?0x71u:0x70u) ||
     !gr_word(b,0x2001,jp?0xc847:0xc855) || !gr_word(b,0x2003,w+3u) ||
     !gr_eq(b,0x21e3,0x70u)) return false;
  switch(d) {
  case 24:
   if(!gr_jsr(b,&c,jp?0xa48cu:0xa319u)) return false;
   n=7; break;
  case 27: case 30: case 43: case 46:
   if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 28:
   if(!theron_v1_scene_cold_bus_write(b,0x209f,c.a)) return false;
   c.pc+=2; n=4; break;
  case 31:
   if(!theron_v1_scene_cold_bus_write(b,0x2873,c.a)) return false;
   c.pc+=3; n=5; break;
  case 34: c.x=5; gr_nz(&c,c.x); c.pc+=2; n=2; break;
  case 44: case 47:
   /* PLA supplies the saved MPR4. An IRQ may reuse its stack
    * slot before TAM, so only the separately fixed MPR5 is checked. */
   if((d==47 && c.a!=0x70u) ||
      !theron_v1_scene_cold_bus_set_mpr(b,d==44?4u:5u,c.a)) return false;
   c.pc+=2; n=5; break;
  case 49: c.a=c.x; gr_nz(&c,c.a); ++c.pc; n=2; break;
  case 50: c.pc=h; n=4; break;
  default: return false;
  }
 } else if(c.pc>=h && c.pc<=h+19u) {
  unsigned d=c.pc-h;
  uint8_t sp=d<=13u?0xe3u:d<=16u?0xe4u:0xe5u;
  if(c.sp!=sp || b->mpr[5]!=0x70u) return false;
  switch(d) {
  case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 1:
   if(!theron_v1_scene_cold_bus_read(b,0x2001,&v)) return false;
   gr_adc(&c,v); c.pc+=2; n=4; break;
  case 3: case 11: case 14: case 17:
   if(!theron_v1_scene_cold_bus_write(b,d==3?0x2003:d==11?0x2004:d==14?0x2001:0x2002,c.a))
    return false;
   c.pc+=2; n=4; break;
  case 5: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2u:4u; break;
  case 7:
   if(!theron_v1_scene_cold_bus_read(b,0x2002,&v)) return false;
   ++v;
   if(!theron_v1_scene_cold_bus_write(b,0x2002,v)) return false;
   gr_nz(&c,v); c.pc+=2; n=6; break;
  case 9:
   if(!theron_v1_scene_cold_bus_read(b,0x2002,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 13: case 16:
   if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 19:
   if(!theron_v1_scene_cold_bus_read(b,0x2003,&lo) ||
      !theron_v1_scene_cold_bus_read(b,0x2004,&hi)) return false;
   c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
  default: return false;
  }
 } else return false;
 *cpu=c; *cycles=n; return true;
}
/* The selected ground caller retains two saved X bytes. */
static inline bool theron_v1_startup_ground_cont_glyph_loop_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 return gr_cont_glyph_frame(b,jp) && gr_glyph_loop_execute(b,cpu,cycles,jp,0xddu);
}
#endif
