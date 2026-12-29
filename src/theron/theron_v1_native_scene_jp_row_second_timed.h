#ifndef THERON_V1_NATIVE_SCENE_JP_ROW_SECOND_TIMED_H
#define THERON_V1_NATIVE_SCENE_JP_ROW_SECOND_TIMED_H
#include "theron_v1_native_scene_jp_row_timed.h"
static inline bool jr150_add(TheronV1ColdCpu *c,uint8_t v)
{
 uint8_t old=c->a; unsigned sum=c->a+v+(c->p&1u); c->a=(uint8_t)sum;
 c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|((~(old^v)&(old^c->a)&0x80u)?0x40u:0u));
 jb29_nz(c,c->a); return true;
}
static inline bool jr150_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0,0x53,0x08,0x68,0x28,0x60,
  0x08,0x48,0x18,0x65,0,0x53,0x10,0x68,0x28,0x60};
 static const uint8_t entry[]={0xa5,0xc1,0x20,0xe7,0x44,0x1a,0x20,0xf1,0x44,0xa4,0xc0,0xb1,0xbe,0x85,0x9e,0xc8,0xc9,0x00,0xd0,0x05,0x84,0xc0,0x4c,0x21,0xc7,0x62,0x5f,0x9e,0x20,0xb1,0xbe,0xaa,0xc8,0xb1,0xbe,0xc8,0x5a,0xa4,0xbe,0x5a,0xa4,0xbf,0x5a,0x18,0x69,0x00,0x85,0xbe,0x8a,0x69,0x63,0x85,0xbf,0xa9,0x0c,0x20,0xe7,0x44,0xc2,0xa9,0x01,0x48,0x4f,0xc2,0x2e,0xef,0x9e,0x2b,0x20,0x5f,0xcc,0x0f,0x9b,0x14};
 static const uint8_t mask[]={0x46,0x9e,0xb0,0x1a};
 static const uint8_t resolved[]={0x98,0x18,0x65,0xbe,0xaa,0xa5,0xbf,0x69,0,
  0x85,0x15,0x98,0x18,0x69,0x08,0xa8,0xa5,0x15,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || !jr149_frame(b) ||
  !jb29_code(b,0xcd0a,entry,sizeof entry) || !jb29_code(b,0x44e7,map,sizeof map) ||
  !jb29_code(b,0xcc5f,mask,sizeof mask) || !jb29_code(b,0xcc7d,resolved,sizeof resolved) ||
  !jb29_code(b,0xcd68,(const uint8_t[]){0x8e,0x6f,0xcd,0x8d,0x70,0xcd,0x73},7)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi,v;
 if(c.pc>=0x44e7u && c.pc<=0x44fau) {
  bool second=c.pc>=0x44f1u; unsigned off=c.pc-(second?0x44f1u:0x44e7u);
  unsigned extra=off==0?0:off==1?1:off==8?1:off==9?0:2;
  uint16_t ret=second?0xcd12u:0xcd0eu;
  if(c.sp!=(uint8_t)(0xeeu-2u-extra) ||
     !jb29_code(b,0x21ed,(const uint8_t[]){(uint8_t)ret,(uint8_t)(ret>>8)},2)) return false;
  switch(off) {
  case 0: if(!jb29_push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!jb29_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: if(!jb29_read(b,0x2000,&v)) return false; jr150_add(&c,v); c.pc+=2; n=4; break;
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,second?4:3,c.a)) return false; c.pc+=2; n=5; break;
  case 7: if(!jr149_pop(b,&c,&c.a)) return false; jb29_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!jr149_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9:
   if(!jr149_pop(b,&c,&lo) || !jr149_pop(b,&c,&hi) || (uint16_t)(lo|((unsigned)hi<<8))!=ret) return false;
   c.pc=(uint16_t)(ret+1u); n=7; break;
  default: return false;
  }
 } else switch(c.pc) {
 case 0xcd0a:
  if(c.sp!=0xee || b->mpr[3]!=0x78 || b->mpr[4]!=0x79 ||
   !jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb},2) ||
   !jb29_read(b,0x20c1,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xcd0c: case 0xcd10: {
  if(c.sp!=0xee) { return false; } uint16_t ret=(uint16_t)(c.pc+2u);
  if(!jb29_push(b,&c,(uint8_t)(ret>>8)) || !jb29_push(b,&c,(uint8_t)ret)) return false;
  c.pc=c.pc==0xcd0c?0x44e7:0x44f1; n=7; break;
 }
 case 0xcd0f: ++c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xcd13: if(!jb29_read(b,0x20c0,&c.y)) return false; jb29_nz(&c,c.y); c.pc+=2; n=4; break;
 case 0xcd15:
  if(!jb29_read(b,0x20be,&lo) || !jb29_read(b,0x20bf,&hi) ||
   !jb29_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a) || c.a!=0x89) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0xcd17: if(!jb29_write(b,0x209e,c.a)) return false; c.pc+=2; n=4; break;
 case 0xcd19: ++c.y; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xcd1a: c.p|=1u; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xcd1c: if(c.p&2u) return false; c.pc=0xcd23; n=4; break;
 case 0xcd23: c.a=0; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xcd24:
  if(!jb29_read(b,0x209e,&v) || (v&0x20u)) return false;
  c.pc=0xcd47; n=8; break;
 case 0xcd47: if(!jb29_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 0xcd48: case 0xcd4b:
  if(!jb29_read(b,c.pc==0xcd48?0x20c2:0x209e,&v) ||
   (c.pc==0xcd48?!(v&0x10u):(v&0x40u))) return false;
  c.pc+=3; n=6; break;
 case 0xcd4e:
  if(c.sp!=0xed || !jb29_push(b,&c,0xcd) || !jb29_push(b,&c,0x50)) return false;
  c.pc=0xcc5f; n=7; break;
 case 0xcc5f:
  if(c.sp!=0xeb || !jb29_code(b,0x21ec,(const uint8_t[]){0x50,0xcd},2) ||
   !jb29_read(b,0x209e,&v)) return false;
  lo=(uint8_t)((v>>1)|((c.p&1u)<<7));
  c.p=(uint8_t)((c.p&~1u)|(v&1u)); jb29_nz(&c,lo);
  if(!jb29_write(b,0x209e,lo)) { return false; } c.pc+=2; n=6; break;
 case 0xcc61: if(!(c.p&1u)) return false; c.pc=0xcc7d; n=4; break;
 case 0xcc7d: case 0xcc88: c.a=c.y; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xcc7e: case 0xcc89: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xcc7f:
  if(!jb29_read(b,0x20be,&v)) { return false; } jr150_add(&c,v); c.pc+=2; n=4; break;
 case 0xcc81: c.x=c.a; jb29_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xcc82: case 0xcc8d:
  if(!jb29_read(b,c.pc==0xcc82?0x20bf:0x2015,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xcc84: case 0xcc8a:
  jr150_add(&c,c.pc==0xcc84?0:8); c.pc+=2; n=2; break;
 case 0xcc86: if(!jb29_write(b,0x2015,c.a)) return false; c.pc+=2; n=4; break;
 case 0xcc8c: c.y=c.a; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xcc8f:
  if(!jr149_pop(b,&c,&lo) || !jr149_pop(b,&c,&hi) || lo!=0x50 || hi!=0xcd) return false;
  c.pc=0xcd51; n=7; break;
 case 0xcd51:
  if(!jb29_read(b,0x209b,&v) || (v&1u)) return false;
  c.pc=0xcd68; n=8; break;
 case 0xcd68: case 0xcd6b:
  if(!jb29_write(b,c.pc==0xcd68?0xcd6f:0xcd70,c.pc==0xcd68?c.x:c.a)) return false;
  c.pc+=3; n=5; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
