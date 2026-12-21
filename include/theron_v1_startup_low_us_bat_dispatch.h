#ifndef THERON_V1_STARTUP_LOW_US_BAT_DISPATCH_H
#define THERON_V1_STARTUP_LOW_US_BAT_DISPATCH_H
#include "theron_v1_startup_low_us_bat.h"

/* $DB93 uses a two-byte inline target. The gateway preserves MPR6
 * because the target lies in the resident $68 window. */
static inline bool lub_db93_target_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t frame[]={0x27,0x46,0x6a,0x97,0xdb,0x7d,0x45,
  0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,
  0x07,0x42,0x3f,0x40};
 static const uint8_t code[]={0x85,0x8a,0x20,0x2c,0x45};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    cpu->sp!=0xe9u || (cpu->pc!=0x48b6u && cpu->pc!=0x48b8u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !lub_eq(b,0x4036,0x50))
  return false;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!lub_eq(b,(uint16_t)(0x21ea+i),frame[i])) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lub_eq(b,(uint16_t)(0x48b6u+i),code[i])) return false;
 for(unsigned i=0;i<5;i++)
  if(!lub_eq(b,(uint16_t)(0xdb93u+i),(const uint8_t[]){0x20,0xe3,0x45,0xb6,0x08}[i]))
   return false;
 TheronV1ColdCpu c=*cpu;
 if(c.pc==0x48b6u) {
  if(!lub_w(b,0x208a,c.a)) return false;
  c.pc=0x48b8u; *cycles=4;
 } else {
  if(!lub_w(b,0x21e9u,0x48) || !lub_w(b,0x21e8u,0xba)) return false;
  c.sp=0xe7; c.pc=0x452c; *cycles=7;
 }
 *cpu=c; return true;
}

/* The third display returns from the $DB43 far call into the same
 * dispatch block. Its enclosing frame differs from the $DAFB caller. */
static inline bool lub_third_dispatch_frame_at(TheronV1SceneColdMappedBus *b,uint16_t raw)
{
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
   0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
    !lub_eq(b,0x4036,0x50) || !lub_word(b,0x21ed,raw)) return false;
 /* After the predicate's nested JSR, the consumed far frame at
  * $21EA/$21EC is scratch. The outer frame begins at $21EF. */
 if(raw==0xdb43 && (!lub_word(b,0x21ea,0x4627) || !lub_eq(b,0x21ec,0x6a)))
  return false;
 /* $DBD3 returns through $4628 to $DBD8 with the same outer
  * frame. The saved $6A byte and adjusted return remain below SP. */
 if(raw==0xdbd7 && !lub_eq(b,0x21ec,0x6a)) return false;
 if(raw!=0xdb43 && raw!=0xdb70 && raw!=0xdbd7) return false;
 for(unsigned i=0;i<sizeof outer;i++)
  if(!lub_eq(b,(uint16_t)(0x21ef+i),outer[i])) return false;
 return true;
}

static inline bool lub_third_dispatch_frame(TheronV1SceneColdMappedBus *b)
{ return lub_third_dispatch_frame_at(b,0xdb43); }

/* The exit's first JSR enters the resident slot renderer. Its
 * inline helper has a separate frame; do not admit unrelated $D6AF calls. */
static inline bool lub_exit_draw_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
   0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 static const uint8_t code[]={0x20,0x40,0x45,0x07};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    cpu->pc!=0xd6afu || cpu->sp!=0xecu ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !lub_eq(b,0x4036,0x50) ||
    !lub_word(b,0x21ed,0xdbd2) ||
    !lub_word(b,0xdbd0,0xaf20) || !lub_eq(b,0xdbd2,0xd6)) return false;
 for(unsigned i=0;i<sizeof outer;i++) if(!lub_eq(b,0x21ef+i,outer[i])) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!lub_eq(b,0xd6af+i,code[i])) return false;
 if(!lub_w(b,0x21ec,0xd6) || !lub_w(b,0x21eb,0xb1)) return false;
 cpu->sp=0xea; cpu->pc=0x4540; *cycles=7; return true;
}

/* Resume the selected BAT caller after its inline stack restore. The next
 * far JSR and the zero branch remain separate source owners. */
static inline bool lub_dispatch_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0xa5,0xba,0xf0,0x44,0xa0,0x01,0xbd,0xb4,0x29,0x1d,0xbc,0x29,
  0x30,0x05,0xbd,0x64,0x29,0xf0,0x02,0xa0,0x0c,0xa9,0x37,
  0xa2,0x48,0x20,0xe3,0x45,0x99,0x0a};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xeeu ||
    !((lub_frame(b,0) && lub_word(b,0x21edu,0xdafbu)) ||
      (cpu->pc>=0xdb68u && cpu->pc<=0xdbe7u &&
       ((cpu->pc<=0xdb70u && lub_third_dispatch_frame(b)) ||
        (cpu->pc>=0xdb71u && cpu->pc<0xdbd8u &&
         lub_third_dispatch_frame_at(b,0xdb70)) ||
        (cpu->pc>=0xdbd8u && lub_third_dispatch_frame_at(b,0xdbd7)))))) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lub_eq(b,(uint16_t)(0xdafcu+i),code[i])) return false;
 /* The zero-$BA branch enters $DB68 without the next inline far
  * call. Keep the saved $DAFB caller and validate this separate block. */
 if(cpu->pc>=0xdb68u && cpu->pc<=0xdb9cu) {
  static const uint8_t branch[]={0xa5,0xba,0xf0,0x0b,0xa6,0xbb,0x20,0xa1,0xd6,
   0xa5,0xb9,0x09,0x40,0x85,0xb9,0xa6,0xbb,0xbd,0x48,0x29,0x38,0xe5,0x3f,
   0x29,0x03,0x85,0x8a,0xa5,0xb9,0x29,0x04,0xf0,0x0f,0xbd,0x44,0x29,0x38,
   0xe5,0x3f,0x29,0x03,0xa4,0x8a,0x20,0xe3,0x45,0xb6,0x08,0xa5,0xb9,0x29,
   0x08,0xf0,0x28};
  for(unsigned i=0;i<sizeof branch;i++)
   if(!lub_eq(b,(uint16_t)(0xdb68u+i),branch[i])) return false;
  TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
  switch(c.pc) {
  case 0xdb68: case 0xdb71: case 0xdb83: case 0xdb98:
   if(!lub_r(b,c.pc==0xdb68?0x20ba:0x20b9,&c.a)) return false;
   lub_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xdb6a: c.pc=(c.p&2u)?0xdb77u:0xdb6cu; n=(c.p&2u)?4:2; break;
  case 0xdb6c: case 0xdb77:
   if(!lub_r(b,0x20bb,&c.x)) return false;
   lub_nz(&c,c.x); c.pc+=2; n=4; break;
  case 0xdb73: c.a|=0x40u; lub_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xdb75: case 0xdb81:
   if(!lub_w(b,c.pc==0xdb75?0x20b9:0x208a,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0xdb79: case 0xdb89:
   if(!lub_r(b,(uint16_t)((c.pc==0xdb79?0x2948u:0x2944u)+c.x),&c.a)) return false;
   lub_nz(&c,c.a); c.pc+=3; n=5; break;
  case 0xdb7c: case 0xdb8c: c.p|=1u; ++c.pc; n=2; break;
  case 0xdb7d: case 0xdb8d: {
   if(!lub_r(b,0x203f,&v)) return false;
   uint8_t a=c.a; int diff=(int)a-v-((c.p&1u)?0:1); c.a=(uint8_t)diff;
   c.p=(uint8_t)((c.p&~0x41u)|(diff>=0?1u:0u)|(((a^v)&(a^c.a)&0x80u)?0x40u:0u));
   lub_nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 0xdb7f: case 0xdb8f: case 0xdb85: case 0xdb9a:
   c.a&=c.pc==0xdb85?4u:c.pc==0xdb9a?8u:3u;
   lub_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xdb87: c.pc=(c.p&2u)?0xdb98u:0xdb89u; n=(c.p&2u)?4:2; break;
  case 0xdb91: if(!lub_r(b,0x208a,&c.y)) return false;
   lub_nz(&c,c.y); c.pc+=2; n=4; break;
  case 0xdb9c: c.pc=(c.p&2u)?0xdbc6u:0xdb9eu; n=(c.p&2u)?4:2; break;
  /* JSR $D6A1 and $4540 remain explicit call boundaries. */
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 /* $DBC6 is the alternate exit from the BAT loop. Its RTS consumes
  * the saved $457D inline trampoline, not the $DAFB caller below it. */
 if(cpu->pc>=0xdbc6u && cpu->pc<=0xdbe7u) {
  static const uint8_t exit_code[]={
   0xa5,0xb9,0x29,0x80,0xf0,0x16,0xa9,0x01,0xa6,0xbb,0x20,0xaf,0xd6,
   0x20,0xe3,0x45,0x85,0x6c,0xa5,0xba,0xf0,0x06,0xa5,0xb9,0x09,0x40,
   0x85,0xb9,0xa6,0xbb,0x9e,0x70,0x29,0x60};
  for(unsigned i=0;i<sizeof exit_code;i++)
   if(!lub_eq(b,(uint16_t)(0xdbc6u+i),exit_code[i])) return false;
  TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi;
  switch(c.pc) {
  case 0xdbc6: case 0xdbd8: case 0xdbdc:
   if(!lub_r(b,c.pc==0xdbd8?0x20ba:0x20b9,&c.a)) return false;
   lub_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xdbc8: c.a&=0x80u; lub_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xdbca: c.pc=(c.p&2u)?0xdbe2u:0xdbccu; n=(c.p&2u)?4:2; break;
  case 0xdbcc: c.a=1; lub_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xdbce: case 0xdbe2:
   if(!lub_r(b,0x20bb,&c.x)) return false;
   lub_nz(&c,c.x); c.pc+=2; n=4; break;
  case 0xdbd0: case 0xdbd3: {
   uint16_t raw=(uint16_t)(c.pc+2u);
   if(!lub_w(b,0x21ee,(uint8_t)(raw>>8)) ||
      !lub_w(b,0x21ed,(uint8_t)raw)) return false;
   c.sp=0xec; c.pc=c.pc==0xdbd0u?0xd6afu:0x4540u; n=7; break;
  }
  case 0xdbd6: if(!lub_w(b,0x206c,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0xdbda: c.pc=(c.p&2u)?0xdbe2u:0xdbdcu; n=(c.p&2u)?4:2; break;
  case 0xdbde: c.a|=0x40u; lub_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xdbe0: if(!lub_w(b,0x20b9,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0xdbe4: if(!lub_w(b,(uint16_t)(0x2970u+c.x),0)) return false;
   c.pc+=3; n=5; break;
  case 0xdbe7:
   if(!lub_word(b,0x21ef,0x457d) || !lub_r(b,0x21ef,&lo) ||
      !lub_r(b,0x21f0,&hi)) return false;
   c.sp+=2; c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
  /* $DBD0 and $DBD3 enter separately owned callees. */
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xdafc: if(!lub_r(b,0x20ba,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xdafe: c.pc=(c.p&2u)?0xdb44u:0xdb00u; n=(c.p&2u)?4:2; break;
 case 0xdb00: c.y=1; lub_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xdb02: if(!lub_r(b,(uint16_t)(0x29b4u+c.x),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xdb05: if(!lub_r(b,(uint16_t)(0x29bcu+c.x),&v)) return false;
  c.a|=v; lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xdb08: c.pc=(c.p&0x80u)?0xdb0fu:0xdb0au; n=(c.p&0x80u)?4:2; break;
 case 0xdb0a: if(!lub_r(b,(uint16_t)(0x2964u+c.x),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xdb0d: c.pc=(c.p&2u)?0xdb11u:0xdb0fu; n=(c.p&2u)?4:2; break;
 case 0xdb0f: c.y=12; lub_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xdb11: c.a=0x37; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdb13: c.x=0x48; lub_nz(&c,c.x); c.pc+=2; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
