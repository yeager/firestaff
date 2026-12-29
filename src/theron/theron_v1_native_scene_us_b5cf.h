#ifndef THERON_V1_NATIVE_SCENE_US_B5CF_H
#define THERON_V1_NATIVE_SCENE_US_B5CF_H
#include "theron_v1_native_scene_us_b0b0.h"

typedef enum { UBPOST_INVALID, UBPOST_STEP, UBPOST_CALL, UBPOST_DONE } UbPostResult;
static inline UbPostResult ubpost_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t post[]={0xad,0x1c,0x27,0xd0,6,0x20,0x2b,0xa6,
  0x32,0,7,0x20,0xf8,0xb0,0xd0,7,0x20,0x88,0xc1,0xd1,0x63,0x11,0x82,0x60};
 static const uint8_t arg[]={0x20,0x83,0x59,0x86,0x57,0x84,0x58,0xa0,3,
  0xb1,1,0x85,0x52,0xa5,0x4b,0xc9,0xfe,0xd0,4,0xa5,0x4c,0xc9,0xff,
  0xd0,3,0x4c,0xea,0xa6,0x20,0x90,0xa2};
 static const uint8_t pred[]={0xa5,0x47,0xc9,0xa0,0xd0,6,0xa5,0x48,0x29,0x0c,0xc9,0x0c,0x60};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[4]<0x68 || b->mpr[4]>0x87 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !ub0_code(b,0xb5cf,post,sizeof post) || !ub0_code(b,0xa62b,arg,sizeof arg) ||
    !ub0_code(b,0xa6ea,(const uint8_t[]){0xa9,4,0x4c,0xa5,0x59},5) ||
    !ub0_code(b,0xb0f8,pred,sizeof pred) ||
    !ub0_code(b,0x21f8,(const uint8_t[]){0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40},8))
    return UBPOST_INVALID;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,l,h; UbPostResult r=UBPOST_STEP;
 if((c.pc>=0x5983u && c.pc<=0x59a2u) || (c.pc>=0x59a5u && c.pc<=0x59b8u)) {
    Ub0ParserResult q=ub0p_step(b,&c,&n);
    if(q==UB0P_INVALID || q==UB0P_CALL) return UBPOST_INVALID;
    *cpu=c; *cycles=n; return UBPOST_STEP;
 }
#define R(a,p) do { if(!theron_v1_scene_cold_bus_read(b,(a),(p))) return UBPOST_INVALID; } while(0)
#define W(a,v) do { if(!theron_v1_scene_cold_bus_write(b,(a),(v))) return UBPOST_INVALID; } while(0)
#define PUSH(v) do { if(!ub0_push(b,&c,(v))) return UBPOST_INVALID; } while(0)
#define POP(v) do { if(!ub00_pop(b,&c,&(v))) return UBPOST_INVALID; } while(0)
#define CMP(x) do { v=(x); c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); ub0_nz(&c,(uint8_t)(c.a-v)); } while(0)
 switch(c.pc) {
 case 0xb5cf: R(0x271c,&c.a); ub0_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xb5d2: c.pc=(c.p&2u)?0xb5d4u:0xb5dau; n=(c.p&2u)?2:4; break;
 case 0xb5d4: PUSH(0xb5); PUSH(0xd6); c.pc=0xa62b; n=7; break;
 case 0xa62b: PUSH(0xa6); PUSH(0x2d); c.pc=0x5983; n=7; break;
 case 0xa62e: W(0x2057,c.x); c.pc+=2; n=4; break;
 case 0xa630: W(0x2058,c.y); c.pc+=2; n=4; break;
 case 0xa632: c.y=3; ub0_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xa634: R(0x2001,&l); R(0x2002,&h); R((uint16_t)((l|((unsigned)h<<8))+c.y),&c.a); ub0_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0xa636: W(0x2052,c.a); c.pc+=2; n=4; break;
 case 0xa638: R(0x204b,&c.a); ub0_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa63a: CMP(0xfe); c.pc+=2; n=2; break;
 case 0xa63c: c.pc=(c.p&2u)?0xa63eu:0xa642u; n=(c.p&2u)?2:4; break;
 case 0xa63e: R(0x204c,&c.a); ub0_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa640: CMP(0xff); c.pc+=2; n=2; break;
 case 0xa642: c.pc=(c.p&2u)?0xa644u:0xa647u; n=(c.p&2u)?2:4; if(!(c.p&2u)) r=UBPOST_CALL; break;
 case 0xa644: c.pc=0xa6ea; n=4; break;
 case 0xa6ea: c.a=4; ub0_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa6ec: c.pc=0x59a5; n=4; break;
 case 0xb5da: PUSH(0xb5); PUSH(0xdc); c.pc=0xb0f8; n=7; break;
 case 0xb0f8: R(0x2047,&c.a); ub0_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb0fa: CMP(0xa0); c.pc+=2; n=2; break;
 case 0xb0fc: c.pc=(c.p&2u)?0xb0feu:0xb104u; n=(c.p&2u)?2:4; break;
 case 0xb0fe: R(0x2048,&c.a); ub0_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb100: c.a&=0x0c; ub0_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xb102: CMP(0x0c); c.pc+=2; n=2; break;
 case 0xb104: POP(l); POP(h); c.pc=(uint16_t)((l|((unsigned)h<<8))+1u); n=7; break;
 case 0xb5dd: c.pc=(c.p&2u)?0xb5dfu:0xb5e6u; n=(c.p&2u)?2:4; break;
 case 0xb5df: PUSH(0xb5); PUSH(0xe1); c.pc=0xc188; n=7; r=UBPOST_CALL; break;
 case 0xb5e6: POP(l); POP(h); c.pc=(uint16_t)((l|((unsigned)h<<8))+1u);
  if(c.pc!=0xb0abu) return UBPOST_INVALID; n=7; r=UBPOST_DONE; break;
 default: return UBPOST_INVALID;
 }
#undef R
#undef W
#undef PUSH
#undef POP
#undef CMP
 *cpu=c; *cycles=n; return r;
}
#endif
