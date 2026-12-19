#include "theron_v1_native_startup_d55f.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(c->a>=v)); nz(c,(uint8_t)(c->a-v)); }
static void add(TheronV1ColdCpu *c,uint8_t v)
{
 unsigned n=c->a+v+(c->p&1u);
 uint8_t r=(uint8_t)n;
 c->p=(uint8_t)((c->p&~0x41u)|(n>255u)|((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u));
 c->a=r; nz(c,r);
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if(!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t raw)
{
 uint8_t l,h;
 return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&l) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&h) &&
        (uint16_t)(l|((uint16_t)h<<8))==raw;
}
/* The second scene far call has an additional live return word. Its
 * stack is two bytes lower than the original first-call fixture. */
static bool d55f_outer_at(TheronV1SceneColdMappedBus *b,bool jp,uint8_t sp,
    uint16_t scene_return)
{
 uint8_t v;
 return frame(b,sp,0,jp?0x4621:0x4627) &&
  rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+3u)),&v) && v==0x6a &&
  frame(b,sp,3,scene_return) && frame(b,sp,5,jp?0x4577:0x457d) &&
  frame(b,sp,7,jp?0x4621:0x4627) &&
  rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+10u)),&v) && v==0x69 &&
  frame(b,sp,10,jp?0x4204:0x4207) && frame(b,sp,12,0x403f);
}
bool theron_v1_startup_d55f_outer(TheronV1SceneColdMappedBus *b,bool jp)
{
 return d55f_outer_at(b,jp,0xf3u,jp?0xcbefu:0xcc04u) ||
        d55f_outer_at(b,jp,0xf1u,jp?0xcbf1u:0xcc04u);
}
static bool fingerprint(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint32_t h=UINT32_C(2166136261); uint8_t v;
 for(unsigned i=0;i<331u;i++) {
  if(!rd(b,(uint16_t)(0xd55fu+i),&v)) return false;
  h=(h^v)*UINT32_C(16777619);
 }
 return h==(jp?UINT32_C(0x55f6f03d):UINT32_C(0x9f21524a));
}

/* This source owner executes only the regional $6C:D55F routine. CALL
 * leaves the actual callee unexecuted. In particular the first call uses
 * the selector byte after JSR $453A/$4540, and returns to $D563.
 * RETURN has consumed the outer trampoline's raw return word. */
TheronV1StartupD55fResult theron_v1_startup_d55f_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 uint8_t region,v,lo,hi; uint16_t addr=0;
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6c || b->mpr[7]!=0 ||
    !rd(b,0x4036,&region) || region!=(jp?0x4a:0x50) ||
    !theron_v1_startup_d55f_outer(b,jp) || !fingerprint(b,jp)) return THERON_D55F_INVALID;
 uint8_t outer_sp=d55f_outer_at(b,jp,0xf1u,jp?0xcbf1u:0xcc04u)?0xf1u:0xf3u;
 uint8_t body_sp=(uint8_t)(outer_sp-2u);
 if (cpu->pc!=0xd55fu && !frame(b,body_sp,0,jp?0x4577u:0x457du))
  return THERON_D55F_INVALID;
 TheronV1ColdCpu c=*cpu;
 unsigned n=0,depth=0;
 TheronV1StartupD55fResult result=THERON_D55F_STEP;
#define G(x) do { if(!(x)) return THERON_D55F_INVALID; } while(0)
 switch(c.pc) {
 case 0xd55f: /* JSR */
  depth=0; G(c.sp==outer_sp); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); G(push(b,&c,0xd5) && push(b,&c,0x61)); c.pc=addr; result=THERON_D55F_CALL; break;
 case 0xd563: /* STX */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(wr(b,addr,c.x)); c.pc=0xd565; break;
 case 0xd565: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd567; break;
 case 0xd567: /* JSR */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); G(push(b,&c,0xd5) && push(b,&c,0x69)); c.pc=addr; result=THERON_D55F_CALL; break;
 case 0xd56a: /* CLX */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  c.x=0; c.pc=0xd56b; break;
 case 0xd56b: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.x); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd56e; break;
 case 0xd56e: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); G(rd(b,(uint16_t)(0x2000u|v),&lo) && rd(b,(uint16_t)(0x2000u|(uint8_t)(v+1u)),&hi)); addr=(uint16_t)((lo|((uint16_t)hi<<8))+c.y); G(wr(b,addr,c.a)); c.pc=0xd570; break;
 case 0xd570: /* INY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  ++c.y; nz(&c,c.y); c.pc=0xd571; break;
 case 0xd571: /* INX */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  ++c.x; nz(&c,c.x); c.pc=0xd572; break;
 case 0xd572: /* CMP */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); cmp(&c,v); c.pc=0xd574; break;
 case 0xd574: /* BNE */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  if (!(c.p&2u)) { c.pc=0xd56b; n=4; } else c.pc=0xd576; break;
 case 0xd576: /* DEY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  --c.y; nz(&c,c.y); c.pc=0xd577; break;
 case 0xd577: /* CLA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  c.a=0; c.pc=0xd578; break;
 case 0xd578: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); G(rd(b,(uint16_t)(0x2000u|v),&lo) && rd(b,(uint16_t)(0x2000u|(uint8_t)(v+1u)),&hi)); addr=(uint16_t)((lo|((uint16_t)hi<<8))+c.y); G(wr(b,addr,c.a)); c.pc=0xd57a; break;
 case 0xd57a: /* CLY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  c.y=0; c.pc=0xd57b; break;
 case 0xd57b: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.x); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd57e; break;
 case 0xd57e: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); G(rd(b,(uint16_t)(0x2000u|v),&lo) && rd(b,(uint16_t)(0x2000u|(uint8_t)(v+1u)),&hi)); addr=(uint16_t)((lo|((uint16_t)hi<<8))+c.y); G(wr(b,addr,c.a)); c.pc=0xd580; break;
 case 0xd580: /* INY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  ++c.y; nz(&c,c.y); c.pc=0xd581; break;
 case 0xd581: /* INX */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  ++c.x; nz(&c,c.x); c.pc=0xd582; break;
 case 0xd582: /* CMP */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); cmp(&c,v); c.pc=0xd584; break;
 case 0xd584: /* BNE */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  if (!(c.p&2u)) { c.pc=0xd57b; n=4; } else c.pc=0xd586; break;
 case 0xd586: /* DEY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  --c.y; nz(&c,c.y); c.pc=0xd587; break;
 case 0xd587: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.x); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd58a; break;
 case 0xd58a: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); G(rd(b,(uint16_t)(0x2000u|v),&lo) && rd(b,(uint16_t)(0x2000u|(uint8_t)(v+1u)),&hi)); addr=(uint16_t)((lo|((uint16_t)hi<<8))+c.y); G(wr(b,addr,c.a)); c.pc=0xd58c; break;
 case 0xd58c: /* INY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  ++c.y; nz(&c,c.y); c.pc=0xd58d; break;
 case 0xd58d: /* INX */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  ++c.x; nz(&c,c.x); c.pc=0xd58e; break;
 case 0xd58e: /* CMP */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); cmp(&c,v); c.pc=0xd590; break;
 case 0xd590: /* BNE */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  if (!(c.p&2u)) { c.pc=0xd587; n=4; } else c.pc=0xd592; break;
 case 0xd592: /* DEY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  --c.y; nz(&c,c.y); c.pc=0xd593; break;
 case 0xd593: /* CLA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  c.a=0; c.pc=0xd594; break;
 case 0xd594: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); G(rd(b,(uint16_t)(0x2000u|v),&lo) && rd(b,(uint16_t)(0x2000u|(uint8_t)(v+1u)),&hi)); addr=(uint16_t)((lo|((uint16_t)hi<<8))+c.y); G(wr(b,addr,c.a)); c.pc=0xd596; break;
 case 0xd596: /* INX */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  ++c.x; nz(&c,c.x); c.pc=0xd597; break;
 case 0xd597: /* INX */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  ++c.x; nz(&c,c.x); c.pc=0xd598; break;
 case 0xd598: /* LDY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); c.y=v; nz(&c,c.y); c.pc=0xd59a; break;
 case 0xd59a: /* JSR */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); G(push(b,&c,0xd5) && push(b,&c,0x9c)); c.pc=addr; result=THERON_D55F_CALL; break;
 case 0xd59d: /* LDY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.y=lo; nz(&c,c.y); c.pc=0xd59f; break;
 case 0xd59f: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd5a1; break;
 case 0xd5a1: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd5a4; break;
 case 0xd5a4: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd5a7; break;
 case 0xd5a7: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd5a9; break;
 case 0xd5a9: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd5ac; break;
 case 0xd5ac: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd5af; break;
 case 0xd5af: /* LDY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); c.y=v; nz(&c,c.y); c.pc=0xd5b1; break;
 case 0xd5b1: /* JSR */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); G(push(b,&c,0xd5) && push(b,&c,0xb3)); c.pc=addr; result=THERON_D55F_CALL; break;
 case 0xd5b4: /* LDY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.y=lo; nz(&c,c.y); c.pc=0xd5b6; break;
 case 0xd5b6: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd5b8; break;
 case 0xd5b8: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd5bb; break;
 case 0xd5bb: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd5be; break;
 case 0xd5be: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd5c0; break;
 case 0xd5c0: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd5c3; break;
 case 0xd5c3: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd5c6; break;
 case 0xd5c6: /* LDY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); c.y=v; nz(&c,c.y); c.pc=0xd5c8; break;
 case 0xd5c8: /* JSR */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); G(push(b,&c,0xd5) && push(b,&c,0xca)); c.pc=addr; result=THERON_D55F_CALL; break;
 case 0xd5cb: /* LDY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.y=lo; nz(&c,c.y); c.pc=0xd5cd; break;
 case 0xd5cd: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd5cf; break;
 case 0xd5cf: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd5d2; break;
 case 0xd5d2: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd5d5; break;
 case 0xd5d5: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd5d7; break;
 case 0xd5d7: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd5da; break;
 case 0xd5da: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd5dd; break;
 case 0xd5dd: /* INX */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  ++c.x; nz(&c,c.x); c.pc=0xd5de; break;
 case 0xd5de: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); c.a=v; nz(&c,c.a); c.pc=0xd5e0; break;
 case 0xd5e0: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(wr(b,addr,c.a)); c.pc=0xd5e2; break;
 case 0xd5e2: /* PHX */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=3;
  G(push(b,&c,c.x)); c.pc=0xd5e3; break;
 case 0xd5e3: /* LDA */
  depth=1; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd5e5; break;
 case 0xd5e5: /* LDX */
  depth=1; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.x=lo; nz(&c,c.x); c.pc=0xd5e7; break;
 case 0xd5e7: /* JSR */
  depth=1; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); G(push(b,&c,0xd5) && push(b,&c,0xe9)); c.pc=addr; result=THERON_D55F_CALL; break;
 case 0xd5ea: /* PLX */
  depth=1; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(pop(b,&c,&c.x)); nz(&c,c.x); c.pc=0xd5eb; break;
 case 0xd5eb: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); c.a=v; nz(&c,c.a); c.pc=0xd5ed; break;
 case 0xd5ed: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd5f0; break;
 case 0xd5f0: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd5f2; break;
 case 0xd5f2: /* CMP */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); cmp(&c,v); c.pc=0xd5f4; break;
 case 0xd5f4: /* BNE */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  if (!(c.p&2u)) { c.pc=0xd5fb; n=4; } else c.pc=0xd5f6; break;
 case 0xd5f6: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); c.a=v; nz(&c,c.a); c.pc=0xd5f8; break;
 case 0xd5f8: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd5fb; break;
 case 0xd5fb: /* PHY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=3;
  G(push(b,&c,c.y)); c.pc=0xd5fc; break;
 case 0xd5fc: /* LDY */
  depth=1; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); c.y=v; nz(&c,c.y); c.pc=0xd5fe; break;
 case 0xd5fe: /* JSR */
  depth=1; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); G(push(b,&c,0xd6) && push(b,&c,0x00)); c.pc=addr; result=THERON_D55F_CALL; break;
 case 0xd601: /* PLY */
  depth=1; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(pop(b,&c,&c.y)); nz(&c,c.y); c.pc=0xd602; break;
 case 0xd602: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd604; break;
 case 0xd604: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd607; break;
 case 0xd607: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd60a; break;
 case 0xd60a: /* INC */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=6;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&v)); ++v; nz(&c,v); G(wr(b,addr,v)); c.pc=0xd60c; break;
 case 0xd60c: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd60e; break;
 case 0xd60e: /* CMP */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); cmp(&c,v); c.pc=0xd610; break;
 case 0xd610: /* BCC */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  if (!(c.p&1u)) { c.pc=0xd5e2; n=4; } else c.pc=0xd612; break;
 case 0xd612: /* INX */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  ++c.x; nz(&c,c.x); c.pc=0xd613; break;
 case 0xd613: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); c.a=v; nz(&c,c.a); c.pc=0xd615; break;
 case 0xd615: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(wr(b,addr,c.a)); c.pc=0xd617; break;
 case 0xd617: /* PHX */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=3;
  G(push(b,&c,c.x)); c.pc=0xd618; break;
 case 0xd618: /* LDA */
  depth=1; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd61a; break;
 case 0xd61a: /* LDX */
  depth=1; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.x=lo; nz(&c,c.x); c.pc=0xd61c; break;
 case 0xd61c: /* JSR */
  depth=1; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); G(push(b,&c,0xd6) && push(b,&c,0x1e)); c.pc=addr; result=THERON_D55F_CALL; break;
 case 0xd61f: /* PLX */
  depth=1; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(pop(b,&c,&c.x)); nz(&c,c.x); c.pc=0xd620; break;
 case 0xd620: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.x); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd623; break;
 case 0xd623: /* INX */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  ++c.x; nz(&c,c.x); c.pc=0xd624; break;
 case 0xd624: /* SEC */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  c.p|=1u; c.pc=0xd625; break;
 case 0xd625: /* SBC */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); add(&c,(uint8_t)~v); c.pc=0xd627; break;
 case 0xd627: /* BEQ */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  if ((c.p&2u)) { c.pc=0xd642; n=4; } else c.pc=0xd629; break;
 case 0xd629: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(wr(b,addr,c.a)); c.pc=0xd62b; break;
 case 0xd62b: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); c.a=v; nz(&c,c.a); c.pc=0xd62d; break;
 case 0xd62d: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd630; break;
 case 0xd630: /* SXY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=3;
  { uint8_t t=c.x; c.x=c.y; c.y=t; } c.pc=0xd631; break;
 case 0xd631: /* ASL */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.x); G(rd(b,addr,&v));  { uint8_t carry=c.p&1u; (void)carry; c.p=(uint8_t)((c.p&~1u)|(v>>7)); v=(uint8_t)((v<<1)); } nz(&c,v); G(wr(b,addr,v)); c.pc=0xd634; break;
 case 0xd634: /* ROL */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.x); G(rd(b,addr,&v));  { uint8_t carry=c.p&1u; (void)carry; c.p=(uint8_t)((c.p&~1u)|(v>>7)); v=(uint8_t)((v<<1)|carry); } nz(&c,v); G(wr(b,addr,v)); c.pc=0xd637; break;
 case 0xd637: /* ROL */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.x); G(rd(b,addr,&v));  { uint8_t carry=c.p&1u; (void)carry; c.p=(uint8_t)((c.p&~1u)|(v>>7)); v=(uint8_t)((v<<1)|carry); } nz(&c,v); G(wr(b,addr,v)); c.pc=0xd63a; break;
 case 0xd63a: /* ROL */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.x); G(rd(b,addr,&v));  { uint8_t carry=c.p&1u; (void)carry; c.p=(uint8_t)((c.p&~1u)|(v>>7)); v=(uint8_t)((v<<1)|carry); } nz(&c,v); G(wr(b,addr,v)); c.pc=0xd63d; break;
 case 0xd63d: /* SXY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=3;
  { uint8_t t=c.x; c.x=c.y; c.y=t; } c.pc=0xd63e; break;
 case 0xd63e: /* DEC */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=6;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&v)); --v; nz(&c,v); G(wr(b,addr,v)); c.pc=0xd640; break;
 case 0xd640: /* BNE */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  if (!(c.p&2u)) { c.pc=0xd630; n=4; } else c.pc=0xd642; break;
 case 0xd642: /* INC */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=6;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&v)); ++v; nz(&c,v); G(wr(b,addr,v)); c.pc=0xd644; break;
 case 0xd644: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd646; break;
 case 0xd646: /* CMP */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); cmp(&c,v); c.pc=0xd648; break;
 case 0xd648: /* BCC */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  if (!(c.p&1u)) { c.pc=0xd617; n=4; } else c.pc=0xd64a; break;
 case 0xd64a: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); c.a=v; nz(&c,c.a); c.pc=0xd64c; break;
 case 0xd64c: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(wr(b,addr,c.a)); c.pc=0xd64e; break;
 case 0xd64e: /* STZ */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(wr(b,addr,0)); c.pc=0xd650; break;
 case 0xd650: /* STZ */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(wr(b,addr,0)); c.pc=0xd652; break;
 case 0xd652: /* STZ */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(wr(b,addr,0)); c.pc=0xd654; break;
 case 0xd654: /* STZ */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(wr(b,addr,0)); c.pc=0xd656; break;
 case 0xd656: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd658; break;
 case 0xd658: /* INA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  ++c.a; nz(&c,c.a); c.pc=0xd659; break;
 case 0xd659: /* ASLA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); c.pc=0xd65a; break;
 case 0xd65a: /* ASLA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); c.pc=0xd65b; break;
 case 0xd65b: /* LDX */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.x=lo; nz(&c,c.x); c.pc=0xd65d; break;
 case 0xd65d: /* JSR */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); G(push(b,&c,0xd6) && push(b,&c,0x5f)); c.pc=addr; result=THERON_D55F_CALL; break;
 case 0xd660: /* LDX */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); c.x=v; nz(&c,c.x); c.pc=0xd662; break;
 case 0xd662: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd664; break;
 case 0xd664: /* CLC */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  c.p&=(uint8_t)~1u; c.pc=0xd665; break;
 case 0xd665: /* ADC */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(rd(b,addr,&lo)); add(&c,lo); c.pc=0xd668; break;
 case 0xd668: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(wr(b,addr,c.a)); c.pc=0xd66a; break;
 case 0xd66a: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd66c; break;
 case 0xd66c: /* ADC */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(rd(b,addr,&lo)); add(&c,lo); c.pc=0xd66f; break;
 case 0xd66f: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(wr(b,addr,c.a)); c.pc=0xd671; break;
 case 0xd671: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd673; break;
 case 0xd673: /* ADC */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(rd(b,addr,&lo)); add(&c,lo); c.pc=0xd676; break;
 case 0xd676: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(wr(b,addr,c.a)); c.pc=0xd678; break;
 case 0xd678: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd67a; break;
 case 0xd67a: /* ADC */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(rd(b,addr,&lo)); add(&c,lo); c.pc=0xd67d; break;
 case 0xd67d: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(wr(b,addr,c.a)); c.pc=0xd67f; break;
 case 0xd67f: /* INY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  ++c.y; nz(&c,c.y); c.pc=0xd680; break;
 case 0xd680: /* INY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  ++c.y; nz(&c,c.y); c.pc=0xd681; break;
 case 0xd681: /* INY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  ++c.y; nz(&c,c.y); c.pc=0xd682; break;
 case 0xd682: /* INY */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  ++c.y; nz(&c,c.y); c.pc=0xd683; break;
 case 0xd683: /* DEX */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  --c.x; nz(&c,c.x); c.pc=0xd684; break;
 case 0xd684: /* BNE */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  if (!(c.p&2u)) { c.pc=0xd662; n=4; } else c.pc=0xd686; break;
 case 0xd686: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd688; break;
 case 0xd688: /* LDX */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.x=lo; nz(&c,c.x); c.pc=0xd68a; break;
 case 0xd68a: /* JSR */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); G(push(b,&c,0xd6) && push(b,&c,0x8c)); c.pc=addr; result=THERON_D55F_CALL; break;
 case 0xd68d: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd68f; break;
 case 0xd68f: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd692; break;
 case 0xd692: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd694; break;
 case 0xd694: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd697; break;
 case 0xd697: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd699; break;
 case 0xd699: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd69c; break;
 case 0xd69c: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd69e; break;
 case 0xd69e: /* STA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=5;
  G(rd(b,(uint16_t)(c.pc+1u),&lo) && rd(b,(uint16_t)(c.pc+2u),&hi)); addr=(uint16_t)(lo|((uint16_t)hi<<8)); addr=(uint16_t)(addr+c.y); G(wr(b,addr,c.a)); c.pc=0xd6a1; break;
 case 0xd6a1: /* INC */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=6;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&v)); ++v; nz(&c,v); G(wr(b,addr,v)); c.pc=0xd6a3; break;
 case 0xd6a3: /* LDA */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=4;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); addr=(uint16_t)(0x2000u|v); G(rd(b,addr,&lo)); c.a=lo; nz(&c,c.a); c.pc=0xd6a5; break;
 case 0xd6a5: /* CMP */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  G(rd(b,(uint16_t)(c.pc+1u),&v)); cmp(&c,v); c.pc=0xd6a7; break;
 case 0xd6a7: /* BCC */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=2;
  if (!(c.p&1u)) { c.pc=0xd64e; n=4; } else c.pc=0xd6a9; break;
 case 0xd6a9: /* RTS */
  depth=0; G(c.sp==(uint8_t)(body_sp-depth)); n=7;
  G(pop(b,&c,&lo) && pop(b,&c,&hi)); c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); result=THERON_D55F_RETURN; break;
 default: return THERON_D55F_INVALID;
 }
 if(cpu->sp!=(cpu->pc==0xd55fu ? outer_sp : (uint8_t)(body_sp-depth)) ||
    (cpu->pc!=0xd55fu && !frame(b,body_sp,0,jp?0x4577:0x457d)))
     return THERON_D55F_INVALID;
 *cpu=c; *cycles=n;
#undef G
 return result;
}
