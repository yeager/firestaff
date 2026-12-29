#ifndef THERON_V1_NATIVE_SCENE_US_B0B0_H
#define THERON_V1_NATIVE_SCENE_US_B0B0_H
#include "theron_v1_native_scene_us_b00b.h"

typedef enum { UB0P_INVALID, UB0P_STEP, UB0P_CALL, UB0P_DONE } Ub0ParserResult;
static inline Ub0ParserResult ub0p_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t parser[]={0x20,0x83,0x59,0x9c,0x1c,0x27,0xa0,1,
  0xb1,1,0xc9,0xff,0xf0,0x35,0x29,0xe0,0xc9,0xe0,0xd0,8,0xb1,1,0xc5,0x47,
  0xf0,0x15,0x80,4,0xc5,0x47,0xf0,5,0xc8,0xc8,0xc8,0x80,0xe3,0xb1,1,0x29,
  0x1f,0xf0,4,0x25,0x48,0xf0,0xf1,0xc8,0xb1,1,0x8d,0xee,0xb0,0xc8,0xb1,
  1,0x8d,0xef,0xb0,0xc8,0x5a,0x20};
 static const uint8_t tail[]={0x7a,0x80,0xc5,0x98,0x1a,0x4c,0xa5,0x59};
 static const uint8_t helper[]={0xfa,0x7a,0xe8,0xd0,1,0xc8,0x86,3,0x84,4,
  0xa6,1,0xa4,2,0x68,0x85,1,0x68,0x85,2,0x5a,0xda,0xa0,1,0xb1,1,0xaa,
  0xc8,0xb1,1,0xa8,0x6c,3,0x20};
 static const uint8_t dispatch[]={0x18,0x65,1,0x85,3,0x90,2,0xe6,2,0xa5,
  2,0x85,4,0x68,0x85,1,0x68,0x85,2,0x6c,3,0x20};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[4]<0x68 || b->mpr[4]>0x87 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !ub0_code(b,0xb0b0,parser,sizeof parser) ||
    !ub0_code(b,0xb0f0,tail,sizeof tail) ||
    !ub0_code(b,0x5983,helper,sizeof helper) ||
    !ub0_code(b,0x59a5,dispatch,sizeof dispatch) ||
    !ub0_code(b,0xb5b9,(const uint8_t[]){0x20,0xb0,0xb0},3) ||
    !ub0_code(b,0x21f8,(const uint8_t[]){0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40},8))
    return UB0P_INVALID;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,l,h; Ub0ParserResult r=UB0P_STEP;
#define R(a,p) do { if(!theron_v1_scene_cold_bus_read(b,(a),(p))) return UB0P_INVALID; } while(0)
#define W(a,v) do { if(!theron_v1_scene_cold_bus_write(b,(a),(v))) return UB0P_INVALID; } while(0)
#define PUSH(v) do { if(!ub0_push(b,&c,(v))) return UB0P_INVALID; } while(0)
#define POP(v) do { if(!ub00_pop(b,&c,&(v))) return UB0P_INVALID; } while(0)
#define IND() do { R(0x2001,&l); R(0x2002,&h); R((uint16_t)((l|((unsigned)h<<8))+c.y),&c.a); } while(0)
#define CMP(x) do { v=(x); c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); ub0_nz(&c,(uint8_t)(c.a-v)); } while(0)
 if(c.pc==0xb0b0u) {
  if(c.sp!=0xf5 || !(ub0_code(b,0x21f6,(const uint8_t[]){0xbb,0xb5},2) ||
      (ub0_code(b,0x21f6,(const uint8_t[]){0x88,0xb6},2) &&
       ub0_code(b,0xb686,(const uint8_t[]){0x20,0xb0,0xb0},3)) ||
      (ub0_code(b,0x21f6,(const uint8_t[]){0x5a,0xb7},2) &&
       ub0_code(b,0xb758,(const uint8_t[]){0x20,0xb0,0xb0},3)) ||
      (ub0_code(b,0x21f6,(const uint8_t[]){0x06,0xb8},2) &&
       ub0_code(b,0xb804,(const uint8_t[]){0x20,0xb0,0xb0},3)) ||
      (ub0_code(b,0x21f6,(const uint8_t[]){0x5f,0xb8},2) &&
       ub0_code(b,0xb85d,(const uint8_t[]){0x20,0xb0,0xb0},3)) ||
      (ub0_code(b,0x21f6,(const uint8_t[]){0xbf,0xb8},2) &&
       ub0_code(b,0xb8bd,(const uint8_t[]){0x20,0xb0,0xb0},3))))
   return UB0P_INVALID;
  PUSH(0xb0); PUSH(0xb2); c.pc=0x5983; n=7;
 } else if(c.pc>=0x5983u && c.pc<=0x59a2u) {
  switch(c.pc) {
  case 0x5983: { uint8_t lo,hi; R((uint16_t)(0x2100u+(uint8_t)(c.sp+1u)),&lo); R((uint16_t)(0x2100u+(uint8_t)(c.sp+2u)),&hi); if(!((lo==0xb2 && hi==0xb0)||(lo==0x2d && hi==0xa6))) return UB0P_INVALID; } POP(c.x); ub0_nz(&c,c.x); ++c.pc; n=4; break;
  case 0x5984: POP(c.y); ub0_nz(&c,c.y); ++c.pc; n=4; break;
  case 0x5985: ++c.x; ub0_nz(&c,c.x); ++c.pc; n=2; break;
  case 0x5986: c.pc=(c.p&2u)?0x5988u:0x5989u; n=(c.p&2u)?2:4; break;
  case 0x5988: ++c.y; ub0_nz(&c,c.y); ++c.pc; n=2; break;
  case 0x5989: W(0x2003,c.x); c.pc+=2; n=4; break;
  case 0x598b: W(0x2004,c.y); c.pc+=2; n=4; break;
  case 0x598d: R(0x2001,&c.x); ub0_nz(&c,c.x); c.pc+=2; n=4; break;
  case 0x598f: R(0x2002,&c.y); ub0_nz(&c,c.y); c.pc+=2; n=4; break;
  case 0x5991: case 0x5994:
   POP(c.a); ub0_nz(&c,c.a); ++c.pc; n=4; break;
  case 0x5992: case 0x5995:
   W(c.pc==0x5992u?0x2001u:0x2002u,c.a); c.pc+=2; n=4; break;
  case 0x5997: PUSH(c.y); ++c.pc; n=3; break;
  case 0x5998: PUSH(c.x); ++c.pc; n=3; break;
  case 0x5999: c.y=1; ub0_nz(&c,c.y); c.pc+=2; n=2; break;
  case 0x599b: case 0x599f: IND(); ub0_nz(&c,c.a); c.pc+=2; n=7; break;
  case 0x599d: c.x=c.a; ub0_nz(&c,c.x); ++c.pc; n=2; break;
  case 0x599e: ++c.y; ub0_nz(&c,c.y); ++c.pc; n=2; break;
  case 0x59a1: c.y=c.a; ub0_nz(&c,c.y); ++c.pc; n=2; break;
  case 0x59a2: R(0x2003,&l); R(0x2004,&h); c.pc=(uint16_t)(l|((unsigned)h<<8));
   if(c.pc!=0xb0b3u && c.pc!=0xa62eu) return UB0P_INVALID; n=7; break;
  default: return UB0P_INVALID;
  }
 } else if(c.pc>=0xb0b3u && c.pc<=0xb0f8u) {
  switch(c.pc) {
  case 0xb0b3: W(0x271c,0); c.pc+=3; n=5; break;
  case 0xb0b6: c.y=1; ub0_nz(&c,c.y); c.pc+=2; n=2; break;
  case 0xb0b8: case 0xb0c4: case 0xb0d5: case 0xb0e0: case 0xb0e6:
   IND(); ub0_nz(&c,c.a); c.pc+=2; n=7; break;
  case 0xb0ba: CMP(0xff); c.pc+=2; n=2; break;
  case 0xb0bc: c.pc=(c.p&2u)?0xb0f3u:0xb0beu; n=(c.p&2u)?4:2; break;
  case 0xb0be: c.a&=0xe0; ub0_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xb0c0: CMP(0xe0); c.pc+=2; n=2; break;
  case 0xb0c2: c.pc=(c.p&2u)?0xb0c4u:0xb0ccu; n=(c.p&2u)?2:4; break;
  case 0xb0c6: case 0xb0cc: R(0x2047,&v); CMP(v); c.pc+=2; n=4; break;
  case 0xb0c8: c.pc=(c.p&2u)?0xb0dfu:0xb0cau; n=(c.p&2u)?4:2; break;
  case 0xb0ca: c.pc=0xb0d0; n=4; break;
  case 0xb0ce: c.pc=(c.p&2u)?0xb0d5u:0xb0d0u; n=(c.p&2u)?4:2; break;
  case 0xb0d0: case 0xb0d1: case 0xb0d2: case 0xb0df: case 0xb0e5: case 0xb0eb:
   ++c.y; ub0_nz(&c,c.y); ++c.pc; n=2; break;
  case 0xb0d3: c.pc=0xb0b8; n=4; break;
  case 0xb0d7: c.a&=0x1f; ub0_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xb0d9: c.pc=(c.p&2u)?0xb0dfu:0xb0dbu; n=(c.p&2u)?4:2; break;
  case 0xb0db: R(0x2048,&v); c.a&=v; ub0_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xb0dd: c.pc=(c.p&2u)?0xb0d0u:0xb0dfu; n=(c.p&2u)?4:2; break;
  case 0xb0e2: case 0xb0e8:
   W(c.pc==0xb0e2u?0xb0eeu:0xb0efu,c.a); c.pc+=3; n=5; break;
  case 0xb0ec: PUSH(c.y); ++c.pc; n=3; break;
  case 0xb0ed:
   R(0xb0ee,&l); R(0xb0ef,&h);
   if(h!=0xb5 && h!=0xb6 &&
      !(h==0xb8 && (l==0x2c || l==0x85 || l==0xe0) &&
        ((l==0x2c && ub0_code(b,0xb804,(const uint8_t[]){0x20,0xb0,0xb0,0,0x2c,0xb8},6) &&
         ub0_code(b,0xb82c,(const uint8_t[]){0x20,0xdf,0xc1,0x11,0x7e,0x10,0,0xd7,0x77,0x10,0x60},11)) ||
        (l==0xe0 && ub0_code(b,0xb8bd,(const uint8_t[]){0x20,0xb0,0xb0},3) &&
         ub0_code(b,0xb8e0,(const uint8_t[]){0x20,0xdf,0xc1,0x85,0x69,0x10,0x82,0x60},8)) ||
        (l==0x85 && ub0_code(b,0xb85d,(const uint8_t[]){0x20,0xb0,0xb0,0,0x85,0xb8},6) &&
         ub0_code(b,0xb885,(const uint8_t[]){0x20,0xdf,0xc1,0xd7,0x77,0x10,0,0x11,0x7e,0x10,0x60},11)))))
     return UB0P_INVALID;
   PUSH(0xb0); PUSH(0xef); c.pc=(uint16_t)(l|((unsigned)h<<8)); n=7; r=UB0P_CALL; break;
  case 0xb0f0: POP(c.y); ub0_nz(&c,c.y); ++c.pc; n=4; break;
  case 0xb0f1: c.pc=0xb0b8; n=4; break;
  case 0xb0f3: c.a=c.y; ub0_nz(&c,c.a); ++c.pc; n=2; break;
  case 0xb0f4: ++c.a; ub0_nz(&c,c.a); ++c.pc; n=2; break;
  case 0xb0f5: c.pc=0x59a5; n=4; break;
  default: return UB0P_INVALID;
  }
 } else if(c.pc>=0x59a5u && c.pc<=0x59b8u) {
  switch(c.pc) {
  case 0x59a5: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x59a6: R(0x2001,&v); { unsigned sum=c.a+v+(c.p&1u); uint8_t a=c.a;
   c.a=(uint8_t)sum; c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(a^v)&(a^c.a)&0x80u)?0x40u:0u)); ub0_nz(&c,c.a); } c.pc+=2; n=4; break;
  case 0x59a8: case 0x59b0: case 0x59b3: case 0x59b6:
   W(c.pc==0x59a8u?0x2003u:c.pc==0x59b0u?0x2004u:c.pc==0x59b3u?0x2001u:0x2002u,c.a);
   c.pc+=2; n=4; break;
  case 0x59aa: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2:4; break;
  case 0x59ac: R(0x2002,&v); ++v; W(0x2002,v); ub0_nz(&c,v); c.pc+=2; n=6; break;
  case 0x59ae: R(0x2002,&c.a); ub0_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0x59b2: case 0x59b5: POP(c.a); ub0_nz(&c,c.a); ++c.pc; n=4; break;
  case 0x59b8: R(0x2003,&l); R(0x2004,&h); c.pc=(uint16_t)(l|((unsigned)h<<8));
   if(c.pc!=0xb5cfu && c.pc!=0xb5dau && c.pc!=0xb69cu && c.pc!=0xb6a7u && c.pc!=0xb73fu && c.pc!=0xb768u && c.pc!=0xb773u && c.pc!=0xb814u && c.pc!=0xb81fu && c.pc!=0xb86du && c.pc!=0xb878u && c.pc!=0xb8c0u && c.pc!=0xb8a2u && c.pc!=0xb8cdu && c.pc!=0xb8d3u) return UB0P_INVALID; n=7; r=UB0P_DONE; break;
  default: return UB0P_INVALID;
  }
 } else return UB0P_INVALID;
#undef R
#undef W
#undef PUSH
#undef POP
#undef IND
#undef CMP
 *cpu=c; *cycles=n; return r;
}
#endif
