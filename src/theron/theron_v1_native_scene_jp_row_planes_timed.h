#ifndef THERON_V1_NATIVE_SCENE_JP_ROW_PLANES_TIMED_H
#define THERON_V1_NATIVE_SCENE_JP_ROW_PLANES_TIMED_H
#include "theron_v1_native_scene_jp_row_second_timed.h"
static inline bool jr151_frame(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]==0x77 && b->mpr[4]==0x78 &&
  (b->mpr[5]==0x69 || b->mpr[5]==0x70 || (b->mpr[5]>=0x72 && b->mpr[5]<=0x75)) &&
  b->mpr[6]==0x69 && b->mpr[7]==0 &&
  (/* The $32C0 row retains the zero accumulator below the plane calls.
     * Its first TII has overwritten the earlier nested return. */
   ((b->mpr[5]==0x69u || b->mpr[5]==0x72u) &&
    jb29_code(b,0x21ee,(const uint8_t[]){0,0x9b,0xcb,0xc0,0x32,
     0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},18)) ||
   ((b->mpr[5]==0x69u || b->mpr[5]==0x72u) &&
    jb29_code(b,0x21ee,(const uint8_t[]){0,0x9b,0xcb,0x80,0x34,
     0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},18)) ||
   ((b->mpr[5]==0x69u || b->mpr[5]==0x72u) &&
    jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x80,0x34,
     0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},17)) ||
   jb29_code(b,0x21f1,(const uint8_t[]){0xc0,0x2b,0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},15) ||
   ((b->mpr[5]==0x69u || b->mpr[5]==0x72u) && jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x80,0x2d,
    0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},17)) ||
   ((b->mpr[5]==0x69u || b->mpr[5]==0x72u) && jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x40,0x2f,
    0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},17)) ||
   ((b->mpr[5]==0x69u || b->mpr[5]==0x72u) && jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x00,0x31,
    0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},17)));
}
/* The four TII source operands are patched by $CD7F/$CD82 and
 * the corresponding subsequent plane instructions. */
static inline bool jr151_tii_source(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,uint16_t *src,uint16_t *dst)
{
 if(!c || !src || !dst || (c->p&0x28u) || c->sp!=0xedu ||
    !jr151_frame(b) || b->mpr[5]!=0x72u) return false;
 uint16_t d;
 switch(c->pc) {
 case 0xcd85: d=0x2062; break;
 case 0xcd98: d=0x206a; break;
 case 0xcdab: d=0x2072; break;
 case 0xcdbe: d=0x207a; break;
 default: return false;
 }
 uint8_t lo,hi;
 if(!jb29_read(b,(uint16_t)(c->pc+1u),&lo) ||
    !jb29_read(b,(uint16_t)(c->pc+2u),&hi)) return false;
 uint16_t s=(uint16_t)(lo|((unsigned)hi<<8));
 if(s!=(uint16_t)(((unsigned)c->a<<8)|c->x) ||
    !((s>=0xa000u && s<=0xbff8u) || (c->pc==0xcdbeu && s>=0x6000u && s<=0x7ff8u && b->mpr[3]==0x77u)) ||
    !jb29_code(b,c->pc,(const uint8_t[]){0x73,lo,hi,(uint8_t)d,(uint8_t)(d>>8),8,0},7))
  return false;
 *src=s; *dst=d; return true;
}
static inline bool jr151_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
 static const uint8_t resolve[]={0x46,0x9e,0xb0,0x1a,0xb1,0xbe,0x85,0x14,0xc8,
  0xb1,0xbe,0xc8,0xaa,0x29,0x03,0x18,0x69,0x0a,0x20,0xfb,0x44,0x8a,0x29,
  0xfc,0xaa,0xa5,0x14,0x69,0xa0,0x60};
 static const uint8_t planes[]={0xa9,0x01,0x85,0x9b,0x0f,0xc2,0x10,0x20,0x5f,0xcc,0x8e,0x86,0xcd,0x8d,0x87,0xcd,0x73,0x00,0xa0,0x62,0x20,0x08,0x00,0x1f,0xc2,0x10,0x20,0x5f,0xcc,0x8e,0x99,0xcd,0x8d,0x9a,0xcd,0x73,0x00,0xa0,0x6a,0x20,0x08,0x00,0x2f,0xc2,0x10,0x20,0x5f,0xcc,0x8e,0xac,0xcd,0x8d,0xad,0xcd,0x73,0x00,0xa0,0x72,0x20,0x08,0x00,0x3f,0xc2,0x10,0x20,0x5f,0xcc,0x8e,0xbf,0xcd,0x8d,0xc0,0xcd,0x73,0x00,0xa0,0x7a,0x20,0x08,0x00};
 if(!cpu || !cycles || (cpu->p&0x28u) || !jr151_frame(b) ||
  !jb29_code(b,0x44fb,mapper,sizeof mapper) || !jb29_code(b,0xcc5f,resolve,sizeof resolve) ||
  !jb29_code(b,0xcc7d,(const uint8_t[]){0x98,0x18,0x65,0xbe,0xaa,0xa5,0xbf,0x69,0,
   0x85,0x15,0x98,0x18,0x69,0x08,0xa8,0xa5,0x15,0x60},19))
  return false;
 /* Each TII has a writable source operand. Check its opcode and fixed
  * destination/length separately rather than trusting that operand. */
 for(unsigned i=0;i<sizeof planes;i++) {
  unsigned pc=0xcd75u+i;
  if((pc>=0xcd86 && pc<=0xcd87) || (pc>=0xcd99 && pc<=0xcd9a) ||
     (pc>=0xcdac && pc<=0xcdad) || (pc>=0xcdbf && pc<=0xcdc0)) continue;
  if(!jb29_eq(b,(uint16_t)pc,planes[i])) return false;
 }
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi,v;
 if(c.pc>=0x44fb && c.pc<=0x4504) {
  unsigned off=c.pc-0x44fb, extra=off==0?0:off==1?1:off==8?1:off==9?0:2;
  if(c.sp!=(uint8_t)(0xebu-2u-extra) ||
     !jb29_code(b,0x21ea,(const uint8_t[]){0x73,0xcc},2)) return false;
  switch(off) {
  case 0: if(!jb29_push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!jb29_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: if(!jb29_read(b,0x2000,&v)) return false; jr150_add(&c,v); c.pc+=2; n=4; break;
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false; c.pc+=2; n=5; break;
  case 7: if(!jr149_pop(b,&c,&c.a)) return false; jb29_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!jr149_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9:
   if(!jr149_pop(b,&c,&lo) || !jr149_pop(b,&c,&hi) || lo!=0x73 || hi!=0xcc) return false;
   c.pc=0xcc74; n=7; break;
  default: return false;
  }
 } else if(c.pc>=0xcc5f && c.pc<=0xcc7c) {
  switch(c.pc) {
  case 0xcc5f:
   if(c.sp!=0xeb || !jb29_read(b,0x209e,&v)) return false;
   lo=(uint8_t)(v>>1); c.p=(uint8_t)((c.p&~1u)|(v&1u));
   jb29_nz(&c,lo); if(!jb29_write(b,0x209e,lo)) return false; c.pc+=2; n=6; break;
  case 0xcc61: if(c.p&1u) { c.pc=0xcc7d; n=4; } else { c.pc+=2; n=2; } break;
  case 0xcc63: case 0xcc68:
   if(!jb29_read(b,0x20be,&lo) || !jb29_read(b,0x20bf,&hi) ||
    !jr150_read_data(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=2; n=7; break;
  case 0xcc65: if(!jb29_write(b,0x2014,c.a)) return false; c.pc+=2; n=4; break;
  case 0xcc67: case 0xcc6a: ++c.y; jb29_nz(&c,c.y); ++c.pc; n=2; break;
  case 0xcc6b: case 0xcc74: c.x=c.pc==0xcc6b?c.a:c.x; if(c.pc==0xcc74) c.a=c.x;
   jb29_nz(&c,c.pc==0xcc6b?c.x:c.a); ++c.pc; n=2; break;
  case 0xcc6c: case 0xcc75: c.a&=c.pc==0xcc6c?3u:0xfcu; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xcc6e: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0xcc6f: case 0xcc7a: jr150_add(&c,c.pc==0xcc6f?0x0a:0xa0); c.pc+=2; n=2; break;
  case 0xcc71:
   if(c.sp!=0xeb || !jb29_push(b,&c,0xcc) || !jb29_push(b,&c,0x73)) return false;
   c.pc=0x44fb; n=7; break;
  case 0xcc77: c.x=c.a; jb29_nz(&c,c.x); ++c.pc; n=2; break;
  case 0xcc78: if(!jb29_read(b,0x2014,&c.a)) return false; jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xcc7c:
   if(!jr149_pop(b,&c,&lo) || !jr149_pop(b,&c,&hi) || hi!=0xcd ||
    (lo!=0x7e && lo!=0xa4 && lo!=0xb7)) return false;
   c.pc=(uint16_t)((hi<<8|lo)+1u); n=7; break;
  default: return false;
  }
 } else if(c.pc>=0xcc7d && c.pc<=0xcc8f) {
  switch(c.pc) {
  case 0xcc7d: case 0xcc88: c.a=c.y; jb29_nz(&c,c.a); ++c.pc; n=2; break;
  case 0xcc7e: case 0xcc89: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0xcc7f: if(!jb29_read(b,0x20be,&v)) return false; jr150_add(&c,v); c.pc+=2; n=4; break;
  case 0xcc81: c.x=c.a; jb29_nz(&c,c.x); ++c.pc; n=2; break;
  case 0xcc82: case 0xcc8d:
   if(!jb29_read(b,c.pc==0xcc82?0x20bf:0x2015,&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xcc84: case 0xcc8a: jr150_add(&c,c.pc==0xcc84?0:8); c.pc+=2; n=2; break;
  case 0xcc86: if(!jb29_write(b,0x2015,c.a)) return false; c.pc+=2; n=4; break;
  case 0xcc8c: c.y=c.a; jb29_nz(&c,c.y); ++c.pc; n=2; break;
  case 0xcc8f:
   if(!jr149_pop(b,&c,&lo) || !jr149_pop(b,&c,&hi) || hi!=0xcd ||
    (lo!=0x7e && lo!=0xa4 && lo!=0xb7)) return false;
   c.pc=(uint16_t)((hi<<8|lo)+1u); n=7; break;
  default: return false;
  }
 } else switch(c.pc) {
 case 0xcd75: if(c.sp!=0xed || !jb29_code(b,0x21ee,(const uint8_t[]){0},1)) return false;
  c.a=1; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xcd77: if(!jb29_write(b,0x209b,c.a)) return false; c.pc+=2; n=4; break;
 case 0xcd79: case 0xcd8c: case 0xcd9f: case 0xcdb2: {
  unsigned bit=c.pc==0xcd79?0:c.pc==0xcd8c?1:c.pc==0xcd9f?2:3;
  if(!jb29_read(b,0x20c2,&v)) return false;
  if(v&(1u<<bit)) { c.pc+=3; n=6; } else { c.pc+=19; n=8; }
  break;
 }
 case 0xcd7c: case 0xcd8f: case 0xcda2: case 0xcdb5: {
  if(c.sp!=0xed) { return false; } uint16_t ret=(uint16_t)(c.pc+2u);
  if(!jb29_push(b,&c,(uint8_t)(ret>>8)) || !jb29_push(b,&c,(uint8_t)ret)) return false;
  c.pc=0xcc5f; n=7; break;
 }
 case 0xcd7f: case 0xcd82: case 0xcd92: case 0xcd95:
 case 0xcda5: case 0xcda8: case 0xcdb8: case 0xcdbb: {
  unsigned delta=(c.pc>=0xcdb8?0x39:c.pc>=0xcda5?0x26:c.pc>=0xcd92?0x13:0);
  bool high=c.pc==0xcd82 || c.pc==0xcd95 || c.pc==0xcda8 || c.pc==0xcdbb;
  if(!jb29_write(b,(uint16_t)((high?0xcd87:0xcd86)+delta),high?c.a:c.x)) return false;
  c.pc+=3; n=5; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
