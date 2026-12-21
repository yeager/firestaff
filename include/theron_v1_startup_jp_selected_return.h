#ifndef THERON_V1_STARTUP_JP_SELECTED_RETURN_H
#define THERON_V1_STARTUP_JP_SELECTED_RETURN_H
#include "theron_v1_startup_nested_glyph.h"
static inline bool gr_jp_selected_caller_outer(TheronV1SceneColdMappedBus *b);
/* The selected display uses the same restore code with a distinct
 * enclosing far frame and inline descriptor. */
static inline bool gr_jp_selected_return_outer(TheronV1SceneColdMappedBus *b)
{
 return (gr_nested_glyph_outer(b,true,0xd9u) || gr_jp_selected_caller_outer(b)) &&
  (b->mpr[5]==0x71u || b->mpr[5]==0x70u) && gr_return_code(b,true) &&
  gr_glyph_hash(b,0x59a3,22,0xf736c13bu);
}
static inline bool gr_jp_selected_return_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || (c->p&0x28u) || c->pc!=0x5e5eu ||
    (c->sp!=0xddu && c->sp!=0xdfu) || (ratio!=3u && ratio!=12u) || !gr_jp_selected_return_outer(b) ||
    b->mpr[5]!=0x71u || (!gr_word(b,0x2001,0xd1eau) && !gr_word(b,0x2001,0xd1d0u)) ||
    !gr_word(b,0x2003,0x5e3du) ||
    !gr_code(b,0x5e5e,(const uint8_t[]){0x73,0x2c,0x2f,0x8e,0x20,0x18,0x00},7)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2f2c,.dst=0x208e,.mode=3,
  .len=24,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool gr_jp_selected_return_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_jp_selected_return_outer(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc>=0x5e55u && c.pc<=0x5e6cu) {
  unsigned d=c.pc-0x5e3au;
  uint8_t sp=d==27?0xdbu:d<=30?0xdcu:d<=43?0xddu:d<=46?0xdeu:0xdfu;
  if((c.sp!=sp && c.sp!=(uint8_t)(sp+2u)) || b->mpr[5]!=(d<=47?0x71u:0x70u) ||
     (!gr_word(b,0x2001,0xd1eau) && !gr_word(b,0x2001,0xd1d0u)) || !gr_word(b,0x2003,0x5e3du)) return false;
  switch(d) {
  case 27: case 30: case 43: case 46:
   if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 28: case 31:
   if(!theron_v1_scene_cold_bus_write(b,d==28?0x209f:0x2873,c.a)) return false;
   c.pc+=d==28?2u:3u; n=d==28?4u:5u; break;
  case 34: c.x=5; gr_nz(&c,c.x); c.pc+=2; n=2; break;
  case 44: case 47:
   if((d==47 && c.a!=0x70u) ||
      !theron_v1_scene_cold_bus_set_mpr(b,d==44?4u:5u,c.a)) return false;
   c.pc+=2; n=5; break;
  case 49: c.a=c.x; gr_nz(&c,c.a); ++c.pc; n=2; break;
  case 50: c.pc=0x59a3u; n=4; break;
  default: return false;
  }
 } else if(c.pc>=0x59a3u && c.pc<=0x59b6u) {
  unsigned d=c.pc-0x59a3u;
  if((c.sp!=(d<=13?0xdfu:d<=16?0xe0u:0xe1u) &&
      c.sp!=(d<=13?0xe1u:d<=16?0xe2u:0xe3u)) || b->mpr[5]!=0x70u)
   return false;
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
/* $D1EF returns to the next wrapper call at $D1CE. The popped
 * $D1CD slot is dead and may have been reused by an interrupt. */
static inline bool gr_jp_selected_caller_outer(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t direct[]={0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 static const uint8_t nested[]={0x77,0x45,0x21,0x46,0x6a,0x30,0xdb,
  0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,
  0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 return b && b->bound && b->mpr[0]==0xffu && b->mpr[1]==0xf8u &&
  b->mpr[2]==0x68u && (b->mpr[5]==0x70u || b->mpr[5]==0x71u) && b->mpr[6]==0x6cu &&
  b->mpr[7]==0 && gr_eq(b,0x4036,0x4a) && gr_word(b,0x21e6,0xd15c) &&
  ((gr_word(b,0x21e4,0x4577) && gr_code(b,0x21e8,direct,sizeof direct)) ||
   (gr_word(b,0x21e4,0x4577) && gr_code(b,0x21e8,nested,sizeof nested)));
}
/* The selected caller's inline byte at $D1EB is mutable. */
static inline bool gr_jp_selected_caller_tail_code(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t code[]={0xad,0xeb,0xd1,0x18,0x69,0x18,0x8d,0xeb,0xd1,
  0x73,0xba,0x20,0x8a,0x20,0x02,0x00,0x20,0xea,0xd0,0x20,0x3a,0x5e};
 return gr_code(b,0xd1d5,code,sizeof code);
}
static inline bool gr_jp_selected_caller_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || (c->p&0x28u) || c->pc!=0xd1deu ||
    c->sp!=0xe3u || b->mpr[5]!=0x70u || !gr_jp_selected_caller_outer(b) ||
    !gr_jp_selected_caller_tail_code(b) || (ratio!=3u && ratio!=12u)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20ba,.dst=0x208a,.mode=3,.len=2,
    .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool gr_jp_selected_caller_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_jp_selected_caller_outer(b) ||
    b->mpr[5]!=0x70u || !gr_code(b,0xd1ce,(const uint8_t[]){0x20,0x3a,0x5e},3) ||
    !gr_eq(b,0xd1d3,0xf0) ||
    !gr_eq(b,0xd1ef,0x60)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 if(c.pc==0xd1efu && c.sp==0xe1u && gr_word(b,0x21e2,0xd1cdu) &&
    gr_word(b,0x2003,0xd1efu)) {
  uint8_t lo,hi;
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
 } else if(c.pc==0xd1efu && c.sp==0xe3u && gr_word(b,0x2003,0xd1efu) &&
           gr_word(b,0x21e4,0x4577u)) {
  uint8_t lo,hi;
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=0x4577u) return false;
  c.pc=0x4578u; n=7;
 } else if(c.sp==0xe3u && c.pc>=0xd1d5u && c.pc<=0xd1e5u &&
           gr_jp_selected_caller_tail_code(b)) {
  uint8_t v;
  switch(c.pc) {
  case 0xd1d5:
   if(!theron_v1_scene_cold_bus_read(b,0xd1eb,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=3; n=5; break;
  case 0xd1d8: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0xd1d9: gr_adc(&c,0x18); c.pc+=2; n=2; break;
  case 0xd1db:
   v=c.a;
   if(!theron_v1_scene_cold_bus_write(b,0xd1eb,v)) return false;
   c.pc+=3; n=5; break;
  case 0xd1e5:
   if(!gr_jsr(b,&c,0xd0ea)) return false;
   n=7; break;
  default: return false;
  }
 } else if(c.pc==0xd1e8u && c.sp==0xe3u &&
           gr_code(b,0xd1e8,(const uint8_t[]){0x20,0x3a,0x5e},3)) {
  if(!gr_jsr(b,&c,0x5e3au)) return false;
  n=7;
 } else if(c.pc==0xd1ceu && c.sp==0xe3u) {
  if(!gr_jsr(b,&c,0x5e3au)) return false;
  n=7;
 } else return false;
 *cpu=c; *cycles=n; return true;
}
/* The second selected call retains $D1D0 above the outer far frame.
 * The inline helper consumes that word, so subsequent steps rely on
 * the surviving suffix and the live helper stack. */
static inline bool gr_jp_selected_wrapper_frame(TheronV1SceneColdMappedBus *b)
{
 return gr_jp_selected_caller_outer(b) &&
  gr_code(b,0xd1ce,(const uint8_t[]){0x20,0x3a,0x5e},3) &&
  gr_eq(b,0xd1d3,0xf0);
}
/* Distinguish the two callers before dispatch. The first call retains
 * two fewer stack bytes and is owned by the display-wrapper adapter. */
static inline bool gr_jp_selected_wrapper_owns(const TheronV1ColdCpu *c)
{
 if(!c) return false;
 uint16_t pc=c->pc;
 if(pc==0x5e3au) return c->sp==0xe1u;
 if(pc>=0x5981u && pc<=0x59a2u) {
  uint8_t sp=pc==0x5981u?0xdfu:pc==0x5982u?0xe0u:
   pc<=0x598fu?0xe1u:pc<=0x5992u?0xe2u:
   pc<=0x5995u?0xe3u:pc==0x5996u?0xe2u:0xe1u;
  return c->sp==sp;
 }
 if(pc>=0x44fbu && pc<=0x4504u) {
  unsigned d=pc-0x44fbu;
  uint8_t sp=d==0?0xdeu:d==1?0xddu:d<=7?0xdcu:d==8?0xddu:0xdeu;
  return c->sp==sp;
 }
 if(pc>=0x5e3du && pc<=0x5e4fu) {
  uint8_t sp=pc<=0x5e3fu?0xe1u:pc<=0x5e47u?0xe0u:
   pc<=0x5e4bu?0xdfu:pc<=0x5e4eu?0xdeu:0xddu;
  return c->sp==sp;
 }
 return false;
}
/* The selected wrapper has a second enclosing JSR, so its tile and
 * glyph loop retain two extra stack bytes. */
static inline bool gr_jp_selected_tile_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0x73,0x8e,0x20,0x2c,0x2f,0x18,0x00,
  0x86,0x9d,0x84,0x9e,0xa5,0x07,0x80,0x95};
 return c && !(c->p&0x28u) && (c->sp==0xdbu ||
  (c->sp==0xd9u && c->pc>=0xa407u && c->pc<=0xa414u)) &&
  gr_jp_selected_wrapper_frame(b) && b->mpr[5]==0x71u &&
  gr_word(b,0x21dc,0x5e51u) &&
  gr_eq(b,0x21e0,b->mpr[4]) && gr_eq(b,0x21e1,0x70u) && gr_word(b,0x2003,0x5e3du) &&
  gr_code(b,0xa47d,code,sizeof code);
}
/* The selected first glyph returns with its saved wrapper registers
 * two slots above the earlier display caller. */
static inline bool gr_jp_selected_extra_frame(TheronV1SceneColdMappedBus *b)
{
 return gr_jp_selected_wrapper_frame(b) && b->mpr[5]==0x71u &&
  (gr_word(b,0x21dc,0x5e51u) || gr_word(b,0x21dc,0x5e54u)) &&
  gr_eq(b,0x21e0,b->mpr[4]) &&
  gr_eq(b,0x21e1,0x70u) && (gr_word(b,0x2001,0xd1eau) || gr_word(b,0x2001,0xd1d0u)) &&
  gr_word(b,0x2003,0x5e3du) && gr_return_code(b,true);
}
static inline bool gr_jp_selected_glyph_return_word(TheronV1SceneColdMappedBus *b)
{
 return gr_word(b,0x21e2,0xd1d0u) ||
  (gr_word(b,0x21e2,0xd1eau) &&
   gr_code(b,0xd1e8,(const uint8_t[]){0x20,0x3a,0x5e},3));
}
static inline bool gr_jp_selected_wrapper_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t wrapper[]={0x20,0x81,0x59,0x43,0x20,0x48,0xa9,0x09,
        0x20,0xfb,0x44,0x43,0x10,0x48,0xad,0x73,0x28,0x48,0xa5,0x9f,
        0x48,0x20,0x7d,0xa4};
    static const uint8_t helper[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
        0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
        0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
    static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
    if(!cpu || !cycles || (cpu->p&0x28u) || !gr_jp_selected_wrapper_frame(b) ||
        !gr_code(b,0x5e3a,wrapper,sizeof wrapper) ||
        !gr_code(b,0x5981,helper,sizeof helper) ||
        !gr_code(b,0x44fb,mapper,sizeof mapper)) return false;
    TheronV1ColdCpu c=*cpu;
    uint16_t pc=c.pc; unsigned n=0; uint8_t lo,hi,v,sp;
    if(pc==0x5e3a) {
        if(c.sp!=0xe1 || b->mpr[5]!=0x70 ||
            !gr_jp_selected_glyph_return_word(b) ||
            !gr_jsr(b,&c,0x5981)) return false;
        n=7;
    } else if(pc>=0x5981 && pc<=0x59a2) {
        sp=pc==0x5981?0xddu:pc==0x5982?0xdeu:
            pc<=0x598fu?0xdfu:pc<=0x5992u?0xe0u:
            pc<=0x5995u?0xe1u:pc==0x5996u?0xe0u:0xdfu;
        if(c.sp!=(uint8_t)(sp+2u) || b->mpr[5]!=0x70 ||
            (pc==0x5981 && (!gr_word(b,0x21e0,0x5e3cu) ||
                            !gr_jp_selected_glyph_return_word(b)))) return false;
        switch(pc) {
        case 0x5981: case 0x5982:
            if(!gr_pop(b,&c,pc==0x5981?&c.x:&c.y)) return false;
            gr_nz(&c,pc==0x5981?c.x:c.y); ++c.pc; n=4; break;
        case 0x5983: ++c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
        case 0x5984: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2:4; break;
        case 0x5986: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
        case 0x5987: case 0x5989:
            if(!theron_v1_scene_cold_bus_write(b,pc==0x5987?0x2003:0x2004,
                pc==0x5987?c.x:c.y)) return false;
            c.pc+=2; n=4; break;
        case 0x598b: case 0x598d:
            if(!theron_v1_scene_cold_bus_read(b,pc==0x598b?0x2001:0x2002,
                pc==0x598b?&c.x:&c.y)) return false;
            gr_nz(&c,pc==0x598b?c.x:c.y); c.pc+=2; n=4; break;
        case 0x598f: case 0x5992:
            if(!gr_pop(b,&c,&c.a)) return false;
            gr_nz(&c,c.a); ++c.pc; n=4; break;
        case 0x5990: case 0x5993:
            if(!theron_v1_scene_cold_bus_write(b,pc==0x5990?0x2001:0x2002,c.a))
                return false;
            c.pc+=2; n=4; break;
        case 0x5995: case 0x5996:
            if(!gr_push(b,&c,pc==0x5995?c.y:c.x)) return false;
            ++c.pc; n=3; break;
        case 0x5997: c.y=1; gr_nz(&c,c.y); c.pc+=2; n=2; break;
        case 0x5999: case 0x599d:
            if(!theron_v1_scene_cold_bus_read(b,0x2001,&lo) ||
                !theron_v1_scene_cold_bus_read(b,0x2002,&hi) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a))
                return false;
            gr_nz(&c,c.a); c.pc+=2; n=7; break;
        case 0x599b: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
        case 0x599c: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
        case 0x599f: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
        case 0x59a0:
            if(!gr_word(b,0x2003,0x5e3du)) return false;
            c.pc=0x5e3d; n=7; break;
        default: return false;
        }
    } else if(pc>=0x44fb && pc<=0x4504) {
        unsigned d=pc-0x44fb;
        sp=d==0?0xdcu:d==1?0xdbu:d<=7?0xdau:d==8?0xdbu:0xdcu;
        if(c.sp!=(uint8_t)(sp+2u) || !gr_word(b,0x21df,0x5e44u) ||
            b->mpr[5]!=(d>=7?0x71:0x70)) return false;
        switch(d) {
        case 0: if(!gr_push(b,&c,(uint8_t)(c.p|0x10u))) return false;
            ++c.pc; n=3; break;
        case 1: if(!gr_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
        case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: if(!theron_v1_scene_cold_bus_read(b,0x2000,&v)) return false;
            gr_adc(&c,v); c.pc+=2; n=4; break;
        case 5: if(c.a!=0x71 || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a))
                return false;
            c.pc+=2; n=5; break;
        case 7: if(!gr_pop(b,&c,&c.a)) return false;
            gr_nz(&c,c.a); ++c.pc; n=4; break;
        case 8: if(!gr_pop(b,&c,&c.p)) return false;
            c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 9:
            if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
                (lo|((unsigned)hi<<8))!=0x5e44u) return false;
            c.pc=0x5e45; n=7; break;
        default: return false;
        }
    } else if(pc>=0x5e3d && pc<=0x5e4f) {
        sp=pc<=0x5e3f?0xdfu:pc<=0x5e47?0xdeu:
            pc<=0x5e4bu?0xddu:pc<=0x5e4eu?0xdcu:0xdbu;
        /* The helper saves the previous $2001/$2002 on the stack;
         * $2003/$2004 holds the adjusted wrapper continuation. */
        if(c.sp!=(uint8_t)(sp+2u) || !gr_word(b,0x2003,0x5e3du) ||
            b->mpr[5]!=(pc<=0x5e42?0x70:0x71)) return false;
        switch(pc) {
        case 0x5e3d: case 0x5e45:
            c.a=b->mpr[pc==0x5e3d?5:4]; c.pc+=2; n=4; break;
        case 0x5e3f: case 0x5e47: case 0x5e4b: case 0x5e4e:
            if(!gr_push(b,&c,c.a)) return false;
            ++c.pc; n=3; break;
        case 0x5e40: c.a=9; gr_nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x5e42: if(!gr_jsr(b,&c,0x44fb)) return false; n=7; break;
        case 0x5e48: case 0x5e4c:
            if(!theron_v1_scene_cold_bus_read(b,pc==0x5e48?0x2873:0x209f,&c.a))
                return false;
            gr_nz(&c,c.a); c.pc+=pc==0x5e48?3u:2u; n=pc==0x5e48?5:4; break;
        case 0x5e4f: if(!gr_jsr(b,&c,0xa47d)) return false; n=7; break;
        default: return false;
        }
    } else return false;
    *cpu=c; *cycles=n; return true;
}

#endif
