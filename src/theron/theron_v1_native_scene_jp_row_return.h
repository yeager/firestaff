#ifndef THERON_V1_NATIVE_SCENE_JP_ROW_RETURN_H
#define THERON_V1_NATIVE_SCENE_JP_ROW_RETURN_H
#include "theron_v1_native_scene_jp_row_timed.h"
/* The $CC9B callback returns to $CB9C with the saved coordinates live. */
/* Validate the row pointer against the observed JP table stride.
 * Return words and the remaining frame bytes are checked by the caller. */
static inline bool jr237_row_pointer(TheronV1SceneColdMappedBus *b)
{
 uint8_t lo,hi;
 if(!jb29_read(b,0x21f1,&lo) || !jb29_read(b,0x21f2,&hi)) return false;
 unsigned row=lo|((unsigned)hi<<8);
 return row>=0x2bc0u && row<=0x3b80u && (row-0x2bc0u)%0x1c0u==0;
}
static inline bool jr237_row_return(TheronV1SceneColdMappedBus *b,uint16_t ret)
{
 return jb29_code(b,0x21ef,(const uint8_t[]){(uint8_t)ret,(uint8_t)(ret>>8)},2) &&
        jr237_row_pointer(b);
}
static inline bool jr237_frame(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return b && c && b->bound && !(c->p&0x28u) &&
  b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x68 &&
  ((b->mpr[3]==0x77 && b->mpr[4]==0x78) ||
   (((c->pc>=0x44e7 && c->pc<=0x44fa) || (c->pc>=0xcbe9 && c->pc<=0xcbed)) &&
    b->mpr[3]==0x78 && (b->mpr[4]==0x78 || b->mpr[4]==0x79)) ||
   (b->mpr[3]==0x78 && b->mpr[4]==0x79 &&
    ((c->pc>=0xc567 && c->pc<=0xc5a4) ||
     (c->pc>=0xcb85 && c->pc<=0xcb99) || (c->pc>=0xcbed && c->pc<=0xcbf8) ||
     (c->pc>=0xcb9c && c->pc<=0xcbd4 &&
      jr237_row_return(b,0xcb9b)) ||
     (c->pc>=0xcbd7 && c->pc<=0xcbe8 && jr237_row_return(b,0xcbd6))))) &&
  b->mpr[5]==0x69 &&
  b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0x21f3,(const uint8_t[]){0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},13) &&
  jb29_code(b,0xcb93,(const uint8_t[]){0xa5,0x22,0x48,0xa5,0x21,0x48,0x20,0x9b,0xcc,
   0xad,0xa4,0x27,0x1a,0x29,3,0x8d,0xa4,0x27,0xd0,7,0x73,0xa8,0x27,0xbe,0x20,3,0,
   0xc6,0xc4,0xd0,0xe7,0x20,0xdd,0x45,0x57,0xb6},36) &&
  jb29_code(b,0xcbb7,(const uint8_t[]){0xad,0xa3,0x27,0x1a,0x29,3,0x8d,0xa3,0x27,0xd0,9,
   0x73,0xa5,0x27,0xbe,0x20,3,0,0x80,0x0c,0x73,0xa8,0x27,0xbe,0x20,3,0,
   0xa9,4,0x20,0xf9,0xcb},32) &&
  jb29_code(b,0xcbd7,(const uint8_t[]){0x64,0x24,0x68,0x18,0x65,0x94,0x85,0x21,
   0x68,0x65,0x95,0x85,0x22,0xa5,0x9f,0x20,0xe7,0x44,0x1a,0x20,0xf1,0x44},22) &&
  jb29_code(b,0x44e7,(const uint8_t[]){0x08,0x48,0x18,0x65,0,0x53,0x08,0x68,0x28,0x60,
   0x08,0x48,0x18,0x65,0,0x53,0x10,0x68,0x28,0x60},20);
}
/* $CBED consumes the mapped coordinate through $C597/$C567, then
 * either resumes the $CB85 row or returns through the original caller. */
static inline bool jr237_post(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !jr237_frame(b,cpu) ||
    !((b->mpr[3]==0x77 && b->mpr[4]==0x78) ||
      (b->mpr[3]==0x78 && b->mpr[4]==0x79)) || b->mpr[5]!=0x69 ||
    !jb29_code(b,0xcbed,(const uint8_t[]){0xa5,0x97,0x20,0x97,0xc5,0xc6,0x8e,0xd0,0x8f,0xc6,0x08,0x60},12) ||
    !jb29_code(b,0xc567,(const uint8_t[]){0xb1,0xa0,0xc8,0x85,0x9e,0x29,0xff,0xf0,0x17,0x5f,0x9e,3,
     0xc8,0x80,0x11,0xa5,0x9e,0x29,0x1f,0x42,0x18,0x79,0x47,0xc5,0xef,0x9e,2,
     0x1a,0x1a,0x65,0x9c,0xa8,0xc0,0xc8,0x90,0x0b,0x18,0x98,0xc2,0x65,0xa0,0x85,0xa0,0x90,2,0xe6,0xa1,0x60,
     0xaa,0xf0,0x0a,0xa4,0x20,0x20,0x67,0xc5,0xca,0xd0,0xfa,0x84,0x20,0x60},62) ||
    !jb29_code(b,0xcb85,(const uint8_t[]){0xa5,0x8f,0x85,0xc4,0x9c,0xa4,0x27,0x73,0xbe,0x20,0xa8,0x27,3,0,
      0xa5,0x22,0x48,0xa5,0x21,0x48,0x20,0x9b,0xcc},23)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,l,h;
 bool sub=c.pc>=0xc567u && c.pc<=0xc596u;
 bool copy=c.pc>=0xc597u && c.pc<=0xc5a4u;
 if(sub) {
  if(c.sp!=0xee || !jb29_code(b,0x21ef,(const uint8_t[]){0x9e,0xc5,0xf1,0xcb},4)) return false;
 } else if(copy) {
  if(c.sp!=0xf0 || !jb29_code(b,0x21f1,(const uint8_t[]){0xf1,0xcb},2)) return false;
 } else if(c.sp!=((c.pc==0xcb96u || c.pc==0xcb98u)?0xf1u:0xf2u)) return false;
 switch(c.pc) {
 case 0xcbed: if(!jb29_read(b,0x2097,&c.a)) return false; jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xcbef: if(!jb29_push(b,&c,0xcb) || !jb29_push(b,&c,0xf1)) return false;
  c.pc=0xc597; n=7; break;
 case 0xc597: c.x=c.a; jb29_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xc598: c.pc=(c.p&2u)?0xc5a4:0xc59a; n=(c.p&2u)?4:2; break;
 case 0xc59a: if(!jb29_read(b,0x2020,&c.y)) return false; jb29_nz(&c,c.y); c.pc+=2; n=4; break;
 case 0xc59c: if(!jb29_push(b,&c,0xc5) || !jb29_push(b,&c,0x9e)) return false;
  c.pc=0xc567; n=7; break;
 case 0xc59f: --c.x; jb29_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xc5a0: c.pc=(c.p&2u)?0xc5a2:0xc59c; n=(c.p&2u)?2:4; break;
 case 0xc5a2: if(!jb29_write(b,0x2020,c.y)) return false; c.pc+=2; n=4; break;
 case 0xc596: case 0xc5a4: case 0xcbf8:
  if(!jb69_pop(b,&c,&l) || !jb69_pop(b,&c,&h)) return false;
  if((c.pc==0xc596 && (l!=0x9e || h!=0xc5)) ||
     (c.pc==0xc5a4 && (l!=0xf1 || h!=0xcb)) ||
     (c.pc==0xcbf8 && (l!=0xd2 || h!=0xc1))) return false;
  c.pc=(uint16_t)((l|((unsigned)h<<8))+1u); n=7; break;
 case 0xc567: if(!jb29_read(b,0x20a0,&l) || !jb29_read(b,0x20a1,&h) ||
   !jb29_read(b,(uint16_t)((l|((unsigned)h<<8))+c.y),&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0xc569: ++c.y; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xc56a: if(!jb29_write(b,0x209e,c.a)) return false; c.pc+=2; n=4; break;
 case 0xc56c: jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xc56e: c.pc=(c.p&2u)?0xc587:0xc570; n=(c.p&2u)?4:2; break;
 case 0xc570: if(!jb29_read(b,0x209e,&v)) return false;
  c.pc=(v&0x20u)?0xc573:0xc576; n=(v&0x20u)?6:8; break;
 case 0xc573: ++c.y; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xc574: c.pc=0xc587; n=4; break;
 case 0xc576: if(!jb29_read(b,0x209e,&c.a)) return false; jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xc578: c.a&=0x1f; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xc57a: v=c.a; c.a=c.y; c.y=v; ++c.pc; n=3; break;
 case 0xc57b: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xc57c: if(!jb29_read(b,(uint16_t)(0xc547u+c.y),&v)) return false;
  jblookup_adc(&c,v); c.pc+=3; n=5; break;
 case 0xc57f: if(!jb29_read(b,0x209e,&v)) return false;
  c.pc=(v&0x40u)?0xc584:0xc582; n=(v&0x40u)?8:6; break;
 case 0xc582: case 0xc583: ++c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xc584: if(!jb29_read(b,0x209c,&v)) return false; jblookup_adc(&c,v); c.pc+=2; n=4; break;
 case 0xc586: c.y=c.a; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xc587: v=(uint8_t)(c.y-0xc8u); c.p=(uint8_t)((c.p&~1u)|(c.y>=0xc8u));
  jb29_nz(&c,v); c.pc+=2; n=2; break;
 case 0xc589: c.pc=(c.p&1u)?0xc58b:0xc596; n=(c.p&1u)?2:4; break;
 case 0xc58b: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xc58c: c.a=c.y; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xc58d: c.y=0; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xc58e: if(!jb29_read(b,0x20a0,&v)) return false; jblookup_adc(&c,v); c.pc+=2; n=4; break;
 case 0xc590: if(!jb29_write(b,0x20a0,c.a)) return false; c.pc+=2; n=4; break;
 case 0xc592: c.pc=(c.p&1u)?0xc594:0xc596; n=(c.p&1u)?2:4; break;
 case 0xc594: if(!jb29_read(b,0x20a1,&v) || !jb29_write(b,0x20a1,(uint8_t)(v+1u))) return false;
  jb29_nz(&c,(uint8_t)(v+1u)); c.pc+=2; n=6; break;
 case 0xcbf2: case 0xcbf6: {
  uint16_t a=c.pc==0xcbf2?0x208e:0x2008;
  if(!jb29_read(b,a,&v) || !jb29_write(b,a,(uint8_t)(v-1u))) return false;
  jb29_nz(&c,(uint8_t)(v-1u)); c.pc+=2; n=6; break;
 }
 case 0xcbf4: c.pc=(c.p&2u)?0xcbf6:0xcb85; n=(c.p&2u)?2:4; break;
 case 0xcb85: if(!jb29_read(b,0x208f,&c.a)) return false; jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xcb87: if(!jb29_write(b,0x20c4,c.a)) return false; c.pc+=2; n=4; break;
 case 0xcb89: if(!jb29_write(b,0x27a4,0)) return false; c.pc+=3; n=5; break;
 case 0xcb93: case 0xcb96:
  if(!jb29_read(b,c.pc==0xcb93?0x2022:0x2021,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xcb95: case 0xcb98: if(!jb29_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 0xcb99: if(!jb29_push(b,&c,0xcb) || !jb29_push(b,&c,0x9b)) return false;
  c.pc=0xcc9b; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* $C1D3 restores the bank saved by the row caller before clearing the
 * scene and continuing the source far-dispatch chain. */
static inline bool jr238_cleanup_frame(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 &&
  ((b->mpr[3]==0x77 && b->mpr[4]==0x78) ||
   (b->mpr[3]==0x78 && b->mpr[4]==0x79)) &&
  (b->mpr[5]==0x69 || b->mpr[5]==0x70) && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0xc1d0,(const uint8_t[]){0x20,0x5a,0xcb,0x68,0x53,0x20,
   0x20,0x17,0x59,0xad,0x2b,0x27,0x4c,0xa3,0x59},15) &&
  jb29_code(b,0x21f6,(const uint8_t[]){0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10);
}
static inline bool jr238_cleanup_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !jr238_cleanup_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xc1d3:
  if(c.sp!=0xf4 || b->mpr[5]!=0x69 ||
     !jb29_code(b,0x21f5,(const uint8_t[]){0x70},1) || !jb69_pop(b,&c,&c.a)) return false;
  jb29_nz(&c,c.a); ++c.pc; n=4; break;
 case 0xc1d4:
  if(c.sp!=0xf5 || b->mpr[5]!=0x69 || c.a!=0x70 ||
     !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
  c.pc+=2; n=5; break;
 case 0xc1d6:
  if(c.sp!=0xf5 || b->mpr[5]!=0x70 ||
     !jb29_push(b,&c,0xc1) || !jb29_push(b,&c,0xd8)) return false;
  c.pc=0x5917; n=7; break;
 case 0xc1d9:
  if(c.sp!=0xf5 || b->mpr[5]!=0x70 || !jb29_read(b,0x272b,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xc1dc:
  if(c.sp!=0xf5 || b->mpr[5]!=0x70) return false;
  c.pc=0x59a3; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool jr237_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(cpu && ((cpu->pc>=0xc567u && cpu->pc<=0xc5a4u) ||
    (cpu->pc>=0xcb85u && cpu->pc<=0xcb98u) || (cpu->pc>=0xcbedu && cpu->pc<=0xcbf8u)))
  return jr237_post(b,cpu,cycles);
 if(!cycles || !jr237_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc>=0x44e7u && c.pc<=0x44fau) {
  bool second=c.pc>=0x44f1u; unsigned off=c.pc-(second?0x44f1u:0x44e7u);
  unsigned extra=off==0?0:off==1?1:off==8?1:off==9?0:2;
  uint16_t ret=second?0xcbecu:0xcbe8u;
  if(c.sp!=(uint8_t)(0xf0u-extra) ||
     !jb29_code(b,0x21f1,(const uint8_t[]){(uint8_t)ret,(uint8_t)(ret>>8)},2)) return false;
  switch(off) {
  case 0: if(!jb29_push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!jb29_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: if(!jb29_read(b,0x2000,&v)) return false; jblookup_adc(&c,v); c.pc+=2; n=4; break;
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,second?4:3,c.a)) return false; c.pc+=2; n=5; break;
  case 7: if(!jb69_pop(b,&c,&c.a)) return false; jb29_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!jb69_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9: if(!jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi) ||
    (uint16_t)(lo|((unsigned)hi<<8))!=ret) return false;
   c.pc=(uint16_t)(ret+1u); n=7; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 switch(c.pc) {
 case 0xcb9c:
  if(c.sp!=0xf0 ||
     !(jr237_row_return(b,0xcb9b) ||
       jb29_code(b,0x21f1,(const uint8_t[]){0xc0,0x2b},2)) ||
     !jb29_read(b,0x27a4,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xcb9f: ++c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xcba0: c.a&=3; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xcba2: if(!jb29_write(b,0x27a4,c.a)) return false; c.pc+=3; n=5; break;
 case 0xcba5: c.pc=(c.p&2u)?0xcba7:0xcbae; n=(c.p&2u)?2:4; break;
 /* $CBA7 is clocked as TII by the timed owner. */
 case 0xcbae: case 0xcbb0:
  if(c.pc==0xcbae) { if(!jb29_read(b,0x20c4,&v) || !jb29_write(b,0x20c4,(uint8_t)(v-1u))) return false;
   jb29_nz(&c,(uint8_t)(v-1u)); c.pc+=2; n=6; }
  else { c.pc=(c.p&2u)?0xcbb2:0xcb99; n=(c.p&2u)?2:4; } break;
 case 0xcbd4:
  if(c.sp!=0xf0 || !jb29_push(b,&c,0xcb) || !jb29_push(b,&c,0xd6)) return false;
  c.pc=0xcbf9; n=7; break;
 case 0xcbd7: if(!jb29_write(b,0x2024,0)) return false; c.pc+=2; n=4; break;
 case 0xcbd9: case 0xcbdf:
  if(!jb69_pop(b,&c,&c.a)) return false; jb29_nz(&c,c.a); ++c.pc; n=4; break;
 case 0xcbda: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xcbdb: case 0xcbe0:
  if(!jb29_read(b,c.pc==0xcbdb?0x2094:0x2095,&v)) return false;
  jblookup_adc(&c,v); c.pc+=2; n=4; break;
 case 0xcbdd: case 0xcbe2:
  if(!jb29_write(b,c.pc==0xcbdd?0x2021:0x2022,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xcbe4: if(!jb29_read(b,0x209f,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xcbe6: case 0xcbea: {
  if(c.sp!=0xf2) return false;
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!jb29_push(b,&c,(uint8_t)(ret>>8)) || !jb29_push(b,&c,(uint8_t)ret)) return false;
  c.pc=c.pc==0xcbe6?0x44e7:0x44f1; n=7; break;
 }
 case 0xcbe9: ++c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xcbb2:
   if(c.sp!=0xf0 || !jb29_push(b,&c,0xcb) || !jb29_push(b,&c,0xb4)) return false;
  c.pc=0x45dd; n=7; break;
 case 0xcbb7: if(!jb29_read(b,0x27a3,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xcbba: ++c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xcbbb: c.a&=3; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xcbbd: if(!jb29_write(b,0x27a3,c.a)) return false; c.pc+=3; n=5; break;
 case 0xcbc0: c.pc=(c.p&2u)?0xcbc2:0xcbcb; n=(c.p&2u)?2:4; break;
 case 0xcbc9: c.pc=0xcbd7; n=4; break;
 /* $CBC2 and $CBCB are clocked TII operations. */
 case 0xcbd2: c.a=4; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xcb99:
  if(c.sp!=0xf0 || !jb29_push(b,&c,0xcb) || !jb29_push(b,&c,0x9b)) return false;
  c.pc=0xcc9b; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
