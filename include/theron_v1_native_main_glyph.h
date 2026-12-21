#ifndef THERON_V1_NATIVE_MAIN_GLYPH_H
#define THERON_V1_NATIVE_MAIN_GLYPH_H
#include "theron_v1_startup_extra_glyph.h"

/* The selected scene writes its inline coordinates into $D668..$D66B.
 * The wrapper consumes the caller return, retaining the old $2001 on
 * stack. Its outer far frame stays at $21F9 throughout rendering. */
static inline bool main_glyph_outer(TheronV1SceneColdMappedBus *b,bool jp)
{
 const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,0x7e,0x40};
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[6]==0x6e && b->mpr[7]==0 &&
  gr_code(b,0x21f9,frame,sizeof frame) &&
  gr_code(b,0xd665,(const uint8_t[]){0x20,jp?0x3a:0x60,0x5e},3);
}
static inline bool main_glyph_tii_begin(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,unsigned ratio)
{
 const uint8_t code[]={0x73,0x8e,0x20,jp?0x2c:0x09,0x2f,0x18,0,
  0x86,0x9d,0x84,0x9e,0xa5,0x07,0x80,jp?0x95:0x8b};
 if(!t || t->active || !c || (c->p&0x28u) || c->sp!=0xf0u ||
  c->pc!=(jp?0xa47du:0xa30au) || (ratio!=3 && ratio!=12) ||
  !main_glyph_outer(b,jp) || b->mpr[5]!=0x71 ||
  !gr_word(b,0x21f1,(uint16_t)(jp?0x5e51:0x5e77)) ||
  !gr_word(b,0x2001,0xd667) || !gr_word(b,0x2003,jp?0x5e3d:0x5e63) ||
  !gr_code(b,c->pc,code,sizeof code)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x208e,.dst=jp?0x2f2c:0x2f09,
  .mode=3,.len=24,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
/* Execute the wrapper, inline reader, mapper and first glyph address loop.
 * TII is handled by the shared clocked transfer owner. The next actual
 * text renderer call is left with its real JSR frame. */
static inline bool main_glyph_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !main_glyph_outer(b,jp))
  return false;
 uint16_t w=jp?0x5e3a:0x5e60, h=jp?0x5981:0x5983;
 uint16_t map=jp?0x44fb:0x4501, tile=jp?0xa47d:0xa30a;
 const uint8_t wrapper[]={0x20,(uint8_t)h,(uint8_t)(h>>8),0x43,0x20,0x48,
  0xa9,9,0x20,(uint8_t)map,(uint8_t)(map>>8),0x43,0x10,0x48,0xad,0x73,
  0x28,0x48,0xa5,0x9f,0x48,0x20,(uint8_t)tile,(uint8_t)(tile>>8),
  0x20,jp?0x8c:0x19,jp?0xa4:0xa3};
 const uint8_t helper[]={0xfa,0x7a,0xe8,0xd0,1,0xc8,0x86,3,0x84,4,
  0xa6,1,0xa4,2,0x68,0x85,1,0x68,0x85,2,0x5a,0xda,0xa0,1,
  0xb1,1,0xaa,0xc8,0xb1,1,0xa8,0x6c,3,0x20};
 const uint8_t mapper[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
 if(!gr_code(b,w,wrapper,sizeof wrapper) || !gr_code(b,h,helper,sizeof helper) ||
    !gr_code(b,map,mapper,sizeof mapper)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi,v;
 if(c.pc==w) {
  if(c.sp!=0xf6 || b->mpr[5]!=0x70 || !gr_word(b,0x21f7,0xd667) ||
     !gr_jsr(b,&c,h)) return false;
  n=7;
 } else if(c.pc>=h && c.pc<=h+31u) {
  unsigned d=c.pc-h;
  uint8_t sp=d==0?0xf4:d==1?0xf5:d<=14?0xf6:d<=17?0xf7:
             d<=20?0xf8:d==21?0xf7:0xf6;
  if(c.sp!=sp || b->mpr[5]!=0x70 ||
     (d==0 && (!gr_word(b,0x21f5,w+2u) || !gr_word(b,0x21f7,0xd667)))) return false;
  switch(d) {
  case 0: case 1:
   if(!gr_pop(b,&c,d==0?&c.x:&c.y)) return false;
   gr_nz(&c,d==0?c.x:c.y); ++c.pc; n=4; break;
  case 2: ++c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2:4; break;
  case 5: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 6: case 8:
   if(!theron_v1_scene_cold_bus_write(b,d==6?0x2003:0x2004,d==6?c.x:c.y)) return false;
   c.pc+=2; n=4; break;
  case 10: case 12:
   if(!theron_v1_scene_cold_bus_read(b,d==10?0x2001:0x2002,d==10?&c.x:&c.y)) return false;
   gr_nz(&c,d==10?c.x:c.y); c.pc+=2; n=4; break;
  case 14: case 17:
   if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 15: case 18:
   if(!theron_v1_scene_cold_bus_write(b,d==15?0x2001:0x2002,c.a)) return false;
   c.pc+=2; n=4; break;
  case 20: case 21:
   if(!gr_push(b,&c,d==20?c.y:c.x)) return false;
   ++c.pc; n=3; break;
  case 22: c.y=1; gr_nz(&c,c.y); c.pc+=2; n=2; break;
  case 24: case 28:
   if(!theron_v1_scene_cold_bus_read(b,0x2001,&lo) ||
      !theron_v1_scene_cold_bus_read(b,0x2002,&hi) ||
      !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=7; break;
  case 26: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 27: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 30: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 31:
   if(!gr_word(b,0x2003,w+3u)) return false;
   c.pc=w+3u; n=7; break;
  default: return false;
  }
 } else if(c.pc>=map && c.pc<=map+9u) {
  unsigned d=c.pc-map;
  uint8_t sp=d==0||d==9?0xf3:d==1||d==8?0xf2:0xf1;
  if(c.sp!=sp || !gr_word(b,0x21f4,w+10u) || !gr_word(b,0x2001,0xd667) ||
     b->mpr[5]!=(d>=7?0x71:0x70)) return false;
  switch(d) {
  case 0: if(!gr_push(b,&c,c.p|0x10u)) return false; ++c.pc; n=3; break;
  case 1: if(!gr_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3:
   if(!theron_v1_scene_cold_bus_read(b,0x2000,&v)) return false;
   gr_adc(&c,v); c.pc+=2; n=4; break;
  case 5:
   if(c.a!=0x71 || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!gr_pop(b,&c,&c.a)) return false; gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!gr_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) || (lo|((unsigned)hi<<8))!=w+10u) return false;
   c.pc=w+11u; n=7; break;
  default: return false;
  }
 } else if(c.pc>=w+3u && c.pc<=w+24u) {
  unsigned d=c.pc-w;
  uint8_t sp=d<=5?0xf6:d<=8?0xf5:d<=13?0xf5:d<=17?0xf4:d<=20?0xf3:0xf2;
  if(c.sp!=sp || !gr_word(b,0x2001,0xd667) || !gr_word(b,0x2003,w+3u) ||
     b->mpr[5]!=(d<=8?0x70:0x71)) return false;
  switch(d) {
  case 3: case 11: c.a=b->mpr[d==3?5:4]; c.pc+=2; n=4; break;
  case 5: case 13: case 17: case 20:
   if(!gr_push(b,&c,c.a)) return false;
   ++c.pc; n=3; break;
  case 6: c.a=9; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 8: if(!gr_jsr(b,&c,map)) return false; n=7; break;
  case 14: case 18:
   if(!theron_v1_scene_cold_bus_read(b,d==14?0x2873:0x209f,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=d==14?3u:2u; n=d==14?5:4; break;
  case 21: if(!gr_jsr(b,&c,tile)) return false; n=7; break;
  case 24:
   if(c.sp!=0xf2 || b->mpr[5]!=0x71 ||
      !gr_jsr(b,&c,jp?0xa48c:0xa319)) return false;
   n=7; break;
  default: return false;
  }
 } else if(c.pc>=tile+7u && c.pc<=tile+13u) {
  if(c.sp!=0xf0 || b->mpr[5]!=0x71 ||
     !gr_word(b,0x21f1,w+23u) ||
     !gr_code(b,tile,(const uint8_t[]){0x73,0x8e,0x20,jp?0x2c:0x09,0x2f,0x18,0,
          0x86,0x9d,0x84,0x9e,0xa5,7,0x80,jp?0x95:0x8b},15)) return false;
  switch(c.pc-tile) {
  case 7: case 9:
   if(!theron_v1_scene_cold_bus_write(b,c.pc==tile+7u?0x209d:0x209e,
       c.pc==tile+7u?c.x:c.y)) return false;
   c.pc+=2; n=4; break;
  case 11:
   if(!theron_v1_scene_cold_bus_read(b,0x2007,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 13: c.pc=jp?0xa421:0xa2a4; n=4; break;
  default: return false;
  }
 } else if((c.pc>=(jp?0xa421u:0xa2a4u) && c.pc<=(jp?0xa47cu:0xa2fdu)) ||
           (c.pc>=(jp?0xa407u:0xa283u) && c.pc<(jp?0xa415u:0xa291u))) {
  if(b->mpr[5]!=0x71 || !gr_word(b,0x21f1,w+23u) ||
     !gr_word(b,0x2001,0xd667) ||
     !gr_glyph_hash(b,jp?0xa421:0xa2a4,jp?0x5c:0x5a,jp?0x2563eb52u:0xa7a8cffdu) ||
     !gr_glyph_hash(b,jp?0xa407:0xa283,14,0x5adb6e1au) ||
     !gr_glyph_loop_execute(b,&c,&n,jp,0xf0)) return false;

 } else return false;
 *cpu=c; *cycles=n; return true;
}
/* The text parser retains the real wrapper return at $21F1. */
static inline bool main_glyph_extra_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,uint8_t entry_sp)
{
 uint16_t w=jp?0x5e3a:0x5e60, base=jp?0xa48c:0xa319;
 if(!cpu || !cycles || (cpu->p&0x28u) || !main_glyph_outer(b,jp) ||
    b->mpr[5]!=0x71u || entry_sp!=0xf0u ||
    !gr_word(b,0x21f1,w+26u) || !gr_word(b,0x2001,0xd667u) ||
    !gr_word(b,0x2003,w+3u) ||
    !gr_code(b,w+24u,(const uint8_t[]){0x20,jp?0x8c:0x19,jp?0xa4:0xa3},3) ||
    !gr_glyph_hash(b,base,jp?47u:39u,jp?0x51c6d0c0u:0xb896d208u) ||
    (!jp && !gr_glyph_hash(b,0xa2feu,12,0x13758917u))) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(!jp && c.pc>=0xa2feu && c.pc<=0xa309u) {
  unsigned d=c.pc-0xa2feu;
  if(c.sp!=(uint8_t)(entry_sp-2u) ||
     !gr_word(b,(uint16_t)(0x2100u|(uint8_t)(entry_sp-1u)),0xa31au)) return false;
  switch(d) {
  case 0: c.y=3; gr_nz(&c,c.y); c.pc+=2; n=2; break;
  case 2: case 7:
   if(!theron_v1_scene_cold_bus_read(b,0x2001,&lo) ||
      !theron_v1_scene_cold_bus_read(b,0x2002,&hi) ||
      !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=7; break;
  case 6: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 4: case 9:
   if(!theron_v1_scene_cold_bus_write(b,d==4?0x2099:0x209a,c.a)) return false;
   c.pc+=2; n=4; break;
  case 11:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else {
  unsigned d=(uint16_t)(c.pc-base);
  bool saved=jp?(d==28u || d==42u):(d==16u || d==22u || d==36u);
  if(c.sp!=(uint8_t)(entry_sp-(saved?1u:0u))) return false;
  if(jp) switch(d) {
  case 0: case 5: case 11: case 25:
   lo=(d==11 || d==25)?0x99:1;
   if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|lo),&v) ||
      !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u+lo+1u),&hi) ||
      !theron_v1_scene_cold_bus_read(b,(uint16_t)((v|((unsigned)hi<<8))+c.y),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=7; break;
  case 2: case 7:
   if(!theron_v1_scene_cold_bus_write(b,d==2?0x2099:0x209a,c.a)) return false;
   c.pc+=2; n=4; break;
  case 4: case 24: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 9: c.y=0; ++c.pc; n=2; break;
  case 10: c.x=0; ++c.pc; n=2; break;
  case 13: case 17:
   c.pc+=(c.p&2u)?24u:2u; n=(c.p&2u)?4u:2u; break;
  case 15: gr_extra_cmp(&c,0x0a); c.pc+=2; n=2; break;
  case 19: gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 21: c.pc+=(c.p&0x80u)?2u:6u; n=(c.p&0x80u)?2u:4u; break;
  case 23: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 27: case 41:
   if(!gr_push(b,&c,c.y)) return false;
   ++c.pc; n=3; break;
  case 28: case 42:
   if(!gr_jsr(b,&c,d==28?0xa120u:0xa415u)) return false;
   n=7; break;
  case 37:
   if(!theron_v1_scene_cold_bus_write(b,0x2874,c.y)) return false;
   c.pc+=3; n=5; break;
  case 40:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  } else switch(d) {
  case 0:
   if(!gr_push(b,&c,(uint8_t)((c.pc+1u)>>8)) ||
      !gr_push(b,&c,(uint8_t)(c.pc+1u))) return false;
   c.pc=0xa2feu; n=8; break;
  case 2: c.y=0; ++c.pc; n=2; break;
  case 3:
   if(!theron_v1_scene_cold_bus_read(b,0x2099,&lo) ||
      !theron_v1_scene_cold_bus_read(b,0x209a,&hi) ||
      !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=7; break;
  case 5: case 9:
   c.pc+=(c.p&2u)?26u:2u; n=(c.p&2u)?4u:2u; break;
  case 7: case 11: gr_extra_cmp(&c,d==7?0x0a:0x0d); c.pc+=2; n=2; break;
  case 13: c.pc+=(c.p&2u)?2u:8u; n=(c.p&2u)?2u:4u; break;
  case 15: case 21: case 35:
   if(!gr_push(b,&c,c.y)) return false;
   ++c.pc; n=3; break;
  case 16: case 22: case 36:
   if(!gr_jsr(b,&c,d==22?0xa110u:0xa291u)) return false;
   n=7; break;
  case 31:
   if(!theron_v1_scene_cold_bus_write(b,0x2874,c.y)) return false;
   c.pc+=3; n=5; break;
  case 34:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
#endif
