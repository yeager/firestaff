#include "theron_v1_startup_cde0.h"
#include "theron_v1_native_startup_bounds.h"
#include "theron_v1_native_game_command.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool byte(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return rd(b,a,&x) && x==v; }
static bool word(TheronV1SceneColdMappedBus *b,uint16_t a,uint16_t v)
{ return byte(b,a,(uint8_t)v) && byte(b,(uint16_t)(a+1u),(uint8_t)(v>>8)); }
static uint16_t stack(uint8_t sp,unsigned off)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+off)); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,bool jp)
{
 uint8_t root_sp=(uint8_t)(sp+off);
 uint16_t outer=jp?0x4621u:0x4627u,live;
 if(root_sp==0xf1u && theron_v1_native_startup_outer_raw(b,jp,&live)) outer=live;
 bool legacy=root_sp==0xf1u && word(b,stack(sp,off+4u),jp?0xcc14u:0xcc27u);
 bool selected=root_sp==0xedu && b->mpr[3]>=0x68u && b->mpr[3]<=0x87u &&
    word(b,stack(sp,off+4u),jp?0xd85cu:0xd86fu);
 if (selected) {
  /* The selected scene itself is inside the $6A far trampoline. */
  return word(b,stack(sp,off+1u),jp?0x4621u:0x4627u) &&
   byte(b,stack(sp,off+3u),0x6a) &&
   word(b,stack(sp,off+6u),jp?0x4577u:0x457du) &&
   word(b,stack(sp,off+8u),jp?0xcc94u:0xcca7u) &&
   word(b,stack(sp,off+10u),jp?0x4577u:0x457du) &&
   word(b,stack(sp,off+12u),jp?0x4621u:0x4627u) &&
   byte(b,stack(sp,off+14u),0x69) &&
   word(b,stack(sp,off+15u),jp?0x4204u:0x4207u) &&
   word(b,stack(sp,off+17u),0x403fu);
 }
 return legacy && word(b,stack(sp,off+1u),outer) &&
  byte(b,stack(sp,off+3u),0x6au) &&
  word(b,stack(sp,off+6u),jp?0x4577u:0x457du) &&
  word(b,stack(sp,off+8u),outer) &&
  byte(b,stack(sp,off+10u),0x69u) &&
  word(b,stack(sp,off+11u),jp?0x4204u:0x4207u) &&
  word(b,stack(sp,off+13u),0x403fu);
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(c->a>=v)); nz(c,(uint8_t)(c->a-v)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
 if (!wr(b,stack(c->sp,0),v)) return false;
 --c->sp; return true;
}
static bool jsr(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t to)
{
 uint16_t raw=(uint16_t)(c->pc+2u);
 if (!push(b,c,(uint8_t)(raw>>8)) || !push(b,c,(uint8_t)raw)) return false;
 c->pc=to; return true;
}
static bool rts(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
 uint8_t lo,hi;
 ++c->sp; if (!rd(b,stack(c->sp,0),&lo)) return false;
 ++c->sp; if (!rd(b,stack(c->sp,0),&hi)) return false;
 c->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); return true;
}
bool theron_v1_startup_cde0_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
     b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
     b->mpr[6]!=0x6b || b->mpr[7]!=0 || !byte(b,0x4036,jp?0x4a:0x50))
  return false;
 uint16_t outer=0; bool alternate=theron_v1_native_startup_outer_raw(b,jp,&outer) && outer==0x4624u;
 uint16_t base=jp?0xcde0u:0xcdeeu, child=alternate?0x5ba6u:jp?0x5ba3u:0x5ba5u;
 uint16_t wait=alternate?0x4529u:jp?0x4526u:0x452cu,
          next=alternate?0x5d53u:jp?0x5d50u:0x5d52u;
 uint8_t slot=jp?0x1cu:0x1du, count=jp?0x1eu:0x1fu;
 const uint8_t code[]={
  0xad,slot,0x2e,0xf0,0x31,0xee,0x22,0x29,0xee,0x25,0x29,
  0x20,(uint8_t)wait,(uint8_t)(wait>>8),0xae,slot,0x2e,0xca,
  0x9c,slot,0x2e,0xa9,0x90,0x20,(uint8_t)child,(uint8_t)(child>>8),
  0x20,(uint8_t)next,(uint8_t)(next>>8),0xee,count,0x2e,
  0xad,0x0d,0x29,0xc9,0x07,0x90,0x0c,0xc9,0x0b,0xb0,0x08,
  0xa9,0x06,0x8d,0x0d,0x29,0x8e,0x0e,0x29,0xee,0x23,0x29,0x60};
 const uint8_t child_code[]={0x1d,jp?0x6f:0x70,0x29,0x9d,jp?0x6f:0x70,0x29,0x60};
 for (unsigned i=0;i<sizeof code;i++) if (!byte(b,(uint16_t)(base+i),code[i])) return false;
 for (unsigned i=0;i<sizeof child_code;i++) if (!byte(b,(uint16_t)(child+i),child_code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 if (c.pc>=child && c.pc<=child+6u) {
  /* $CDF7/$CE05 JSR leaves its real return above the far frame. */
  if ((c.sp!=0xefu && c.sp!=0xebu) || !word(b,stack(c.sp,1u),(uint16_t)(base+25u)) ||
      !frame(b,c.sp,2u,jp)) return false;
  uint16_t addr=(uint16_t)((jp?0x296fu:0x2970u)+c.x);
  switch ((unsigned)(c.pc-child)) {
  case 0:
   if (!rd(b,addr,&v)) return false;
   c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
  case 3: if (!wr(b,addr,c.a)) return false; c.pc+=3; n=5; break;
  case 6: if (!rts(b,&c)) return false; n=7; break;
  default: return false;
  }
 } else {
  if ((c.sp!=0xf1u && c.sp!=0xedu) || !frame(b,c.sp,0,jp)) return false;
  switch ((unsigned)(uint16_t)(c.pc-base)) {
  case 0: if (!rd(b,(uint16_t)(0x2e00u|slot),&c.a)) return false;
   nz(&c,c.a); c.pc+=3; n=5; break;
  case 3: if(c.p&2u) { c.pc=(uint16_t)(base+0x36u); n=4; }
   else { c.pc+=2; n=2; } break;
  case 5: case 8: case 29: case 51: {
   uint16_t addr=(uint16_t)(code[(uint16_t)(c.pc-base)+1u]|
       ((uint16_t)code[(uint16_t)(c.pc-base)+2u]<<8));
   if (!rd(b,addr,&v)) return false;
   ++v; if (!wr(b,addr,v)) return false;
   nz(&c,v); c.pc+=3; n=7; break;
  }
  case 11: if (!jsr(b,&c,wait)) return false; n=7; break;
  case 14: if (!rd(b,(uint16_t)(0x2e00u|slot),&c.x)) return false;
   nz(&c,c.x); c.pc+=3; n=5; break;
  case 17: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
  case 18: if (!wr(b,(uint16_t)(0x2e00u|slot),0)) return false;
   c.pc+=3; n=5; break;
  case 21: c.a=0x90; nz(&c,c.a); c.pc+=2; n=2; break;
  case 23: if (!jsr(b,&c,child)) return false; n=7; break;
  case 26: if (!jsr(b,&c,next)) return false; n=7; break;
  case 32: if (!rd(b,0x290d,&c.a)) return false;
   nz(&c,c.a); c.pc+=3; n=5; break;
  case 35: case 39: cmp(&c,code[(uint16_t)(c.pc-base)+1u]); c.pc+=2; n=2; break;
  case 37: case 41: {
   unsigned off=(uint16_t)(c.pc-base);
   bool take=off==37?!(c.p&1u):!!(c.p&1u);
   c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)code[off+1u]:0)); n=take?4:2; break;
  }
  case 43: c.a=6; nz(&c,c.a); c.pc+=2; n=2; break;
  case 45: if (!wr(b,0x290d,c.a)) return false; c.pc+=3; n=5; break;
  case 48: if (!wr(b,0x290e,c.x)) return false; c.pc+=3; n=5; break;
  case 54: if (!rts(b,&c)) return false; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

/* The VBlank wait is a real polling loop. The enclosing $6B frame and
 * the JSR at $CDF0/$CDFE must remain live throughout the saved-P lifetime. */
bool theron_v1_startup_cde0_wait_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
     b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
     b->mpr[6]!=0x6b || b->mpr[7]!=0 || !byte(b,0x4036,jp?0x4a:0x50))
  return false;
 uint16_t outer=0;
 bool alternate=theron_v1_native_startup_outer_raw(b,jp,&outer) && outer==0x4624u;
 uint16_t base=alternate?0x4529u:jp?0x4526u:0x452cu;
 uint16_t caller=jp?0xcde0u:0xcdeeu;
 static const uint8_t code[]={0x08,0x58,0xad,0xb7,0x28,0xcd,0xb7,0x28,0xf0,0xfb,0x28,0x60};
 unsigned off=(uint16_t)(cpu->pc-base);
 if (off!=0u && off!=1u && off!=2u && off!=5u && off!=8u && off!=10u && off!=11u)
  return false;
 bool saved=off!=0u && off!=11u;
 if (!frame(b,cpu->sp,saved?3u:2u,jp) ||
     !word(b,stack(cpu->sp,saved?2u:1u),(uint16_t)(caller+13u))) return false;
 uint8_t v;
 if (saved && (!rd(b,stack(cpu->sp,1u),&v) || !(v&0x10u) || (v&0x20u)))
  return false;
 if (!byte(b,(uint16_t)(caller+11u),0x20) ||
     !word(b,(uint16_t)(caller+12u),base)) return false;
 for (unsigned i=0;i<sizeof code;i++)
  if (!byte(b,(uint16_t)(base+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(off) {
 case 0:
  if (!push(b,&c,(uint8_t)(c.p|0x10u))) return false;
  ++c.pc; n=3; break;
 case 1: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
 case 2:
  if (!rd(b,0x28b7,&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 5:
  if (!rd(b,0x28b7,&v)) return false;
  cmp(&c,v); c.pc+=3; n=5; break;
 case 8:
  if (c.p&2u) { c.pc=(uint16_t)(base+5u); n=4; }
  else { c.pc+=2; n=2; } break;
 case 10:
  ++c.sp; if (!rd(b,stack(c.sp,0),&c.p)) return false;
  ++c.pc; n=4; break;
 case 11: if (!rts(b,&c)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The next inline far call retains the $6B child and its enclosing
 * $6A caller. The JP alternate wrapper relocates the call by three bytes. */
bool theron_v1_startup_cde0_next_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp)
{
 if (!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
     b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[6]!=0x6b ||
     b->mpr[7]!=0 || !byte(b,0x4036,jp?0x4a:0x50) ||
     c->sp!=0xefu || !frame(b,c->sp,2u,jp)) return false;
 uint16_t outer=0;
 bool alternate=theron_v1_native_startup_outer_raw(b,jp,&outer) && outer==0x4624u;
 uint16_t base=alternate?0x5d53u:jp?0x5d50u:0x5d52u;
 uint16_t wrapper=alternate?0x45e0u:jp?0x45ddu:0x45e3u;
 const uint8_t call[]={0x20,(uint8_t)wrapper,(uint8_t)(wrapper>>8),
  jp?0xfb:0x0e,jp?0x59:0x5a,0x60};
 if(c->pc!=base || !word(b,stack(c->sp,1u),jp?0xcdfcu:0xce0au) ||
    !byte(b,(uint16_t)((jp?0xcde0u:0xcdeeu)+26u),0x20) ||
    !word(b,(uint16_t)((jp?0xcde0u:0xcdeeu)+27u),base)) return false;
 for(unsigned i=0;i<sizeof call;i++)
  if(!byte(b,(uint16_t)(base+i),call[i])) return false;
 return true;
}

bool theron_v1_startup_cde0_caller_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 uint16_t outer;
 if(!theron_v1_native_startup_outer_raw(b,jp,&outer)) return false;
 if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
     b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
     b->mpr[6]!=0x6a || b->mpr[7]!=0 || cpu->sp!=0xf6 ||
     !byte(b,0x4036,jp?0x4a:0x50) ||
     !word(b,stack(cpu->sp,1),jp?0x4577:0x457d) ||
     !word(b,stack(cpu->sp,3),outer) ||
     !byte(b,stack(cpu->sp,5),0x69) ||
     !word(b,stack(cpu->sp,6),jp?0x4204:0x4207) ||
     !word(b,stack(cpu->sp,8),0x403f)) return false;
 uint16_t base=jp?0xcc09u:0xcc1cu;
 bool alternate=outer==0x4624u;
 uint16_t trampoline=alternate?0x45e0u:jp?0x45ddu:0x45e3u;
 const uint8_t code[]={0x20,(uint8_t)trampoline,(uint8_t)(trampoline>>8),0x02,0xaf,
  0x80,0x0d,0x20,(uint8_t)trampoline,(uint8_t)(trampoline>>8),jp?0xe0:0xee,0x6d,
  0xa6,0xda,0xca,0x20,(uint8_t)trampoline,(uint8_t)(trampoline>>8),jp?0x77:0x85,0x6c,0xa6,0x40};
 for (unsigned i=0;i<sizeof code;i++)
  if (!byte(b,(uint16_t)(base+i),code[i])) return false;
 /* After the third far return the caller restores X/Y, computes the
  * two-bit slot, and reaches the source-owned $50AF/$50B4 call. */
 const uint8_t tail[]={0xa6,0x40,0xa4,0x41,0xa5,0x3f,0x18,0x69,0x02,
  0x29,0x03,0x85,0xb8,0xa5,0x3f,0x20,alternate?0xb2:jp?0xaf:0xb4,0x50,
  0x20,alternate?0x37:jp?0x34:0x39,0x50};
 if ((uint16_t)(cpu->pc-base)>=20u)
  for (unsigned i=0;i<sizeof tail;i++)
   if (!byte(b,(uint16_t)(base+20u+i),tail[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 uint8_t v;
 switch ((uint16_t)(c.pc-base)) {
 case 20: if (!rd(b,0x2040,&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 22: if (!rd(b,0x2041,&c.y)) return false;
  nz(&c,c.y); c.pc+=2; n=4; break;
 case 24: case 33: if (!rd(b,0x203f,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 26: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 27: {
  unsigned sum=(unsigned)c.a+2u+(c.p&1u); v=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u)|
      ((~(c.a^2u)&(c.a^v)&0x80u)?0x40u:0u));
  c.a=v; nz(&c,c.a); c.pc+=2; n=2; break;
 }
 case 29: c.a&=3u; nz(&c,c.a); c.pc+=2; n=2; break;
 case 31: if (!wr(b,0x20b8,c.a)) return false; c.pc+=2; n=4; break;
 case 35: case 38: {
  bool reference=(uint16_t)(c.pc-base)==38u;
  uint16_t raw=(uint16_t)(c.pc+2u);
  if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
  c.pc=reference?(alternate?0x5037u:jp?0x5034u:0x5039u):
      (alternate?0x50b2u:jp?0x50afu:0x50b4u); n=7; break;
 }
 case 5: c.pc=(uint16_t)(c.pc+2u+0x0du); n=4; break;
 case 12:
  if (!rd(b,0x20da,&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 14: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* $50AF/$50B4 offsets the live X/Y coordinates by the direction table.
 * This foreground caller is distinct from the record-list pointer helpers
 * occupying the same logical addresses in another mapping. */
bool theron_v1_startup_cde0_neighbor_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
     b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
     b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
     !byte(b,0x4036,jp?0x4a:0x50)) return false;
 bool reference=cpu->sp==0xf0u &&
     theron_v1_native_game_command_reference_exit_frame(b,jp) &&
     word(b,stack(cpu->sp,1u),jp?0xcd97u:0xcdaau) &&
     word(b,stack(cpu->sp,3u),jp?0x4577u:0x457du);
 bool record=cpu->sp==0xf4u &&
     word(b,stack(cpu->sp,1u),jp?0xcc2eu:0xcc41u) &&
     word(b,stack(cpu->sp,3u),jp?0x4577u:0x457du) &&
     word(b,stack(cpu->sp,5u),jp?0x4621u:0x4627u) &&
     byte(b,stack(cpu->sp,7u),0x69) &&
     word(b,stack(cpu->sp,8u),jp?0x4204u:0x4207u) &&
     word(b,stack(cpu->sp,10u),0x403f);
 if (!reference && !record) return false;
 if (reference &&
     (!byte(b,jp?0xcd95u:0xcda8u,0x20) ||
      !word(b,jp?0xcd96u:0xcda9u,jp?0x50afu:0x50b4u))) return false;
 uint16_t base=jp?0x50afu:0x50b4u, table=jp?0x5084u:0x5089u;
 uint32_t hash=UINT32_C(2166136261); uint8_t v;
 for (unsigned i=0;i<24;i++) {
  if (!rd(b,(uint16_t)(base+i),&v)) return false;
  hash=(hash^v)*UINT32_C(16777619);
 }
 if (hash!=(jp?UINT32_C(0x136d016c):UINT32_C(0x092277ce))) return false;
 hash=UINT32_C(2166136261);
 for (unsigned i=0;i<8;i++) {
  if (!rd(b,(uint16_t)(table+i),&v)) return false;
  hash=(hash^v)*UINT32_C(16777619);
 }
 if (hash!=UINT32_C(0xa3f9d185)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch ((uint16_t)(c.pc-base)) {
 case 0: if (!wr(b,0x2032,c.x)) return false; c.pc+=2; n=4; break;
 case 2: if (!wr(b,0x2033,c.y)) return false; c.pc+=2; n=4; break;
 case 4: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
 case 5: case 14:
  if (c.y>=4 || !rd(b,(uint16_t)(table+(c.pc==base+14u?4u:0u)+c.y),&c.a))
   return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 8: case 17: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 9: case 18: {
  bool second=(uint16_t)(c.pc-base)==18u;
  if (!rd(b,second?0x2033:0x2032,&v)) return false;
  unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t out=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u)|
      ((~(c.a^v)&(c.a^out)&0x80u)?0x40u:0u));
  c.a=out; nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 11: case 20:
  if (!wr(b,(uint16_t)(0x2032u+((uint16_t)(c.pc-base)==20u)),c.a)) return false;
  c.pc+=2; n=4; break;
 case 13: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
 case 22: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
 case 23: if (!rts(b,&c)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The $CC2F/$CC42 reference call returns with the play far frame live. */
static bool reference_tail_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned off,bool jp)
{
 return word(b,stack(sp,off+1u),jp?0x4577:0x457d) &&
  word(b,stack(sp,off+3u),jp?0x4621:0x4627) &&
  byte(b,stack(sp,off+5u),0x69) &&
  word(b,stack(sp,off+6u),jp?0x4204:0x4207) &&
  word(b,stack(sp,off+8u),0x403f);
}
bool theron_v1_startup_reference_tail_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
  b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
  b->mpr[6]!=0x6a || b->mpr[7]!=0 || !byte(b,0x4036,jp?0x4a:0x50))
  return false;
 /* The taken branch at $CC40/$CC53 reaches the reference exit.
  * The called services retain their own execution boundaries. */
 uint16_t exit_pc=jp?0xcc9au:0xccadu;
 if(cpu->pc>=exit_pc && cpu->pc<=exit_pc+16u) {
  const uint8_t bytes[]={0xad,jp?0xfb:0xfc,0x2e,0xd0,0x06,0xa6,0xba,
   0x20,0x02,0xc0,0x60,0xa9,0xa0,0x20,jp?0x3f:0x52,0xcd,0x60};
  if(cpu->sp!=0xf6u || !reference_tail_frame(b,cpu->sp,0,jp)) return false;
  unsigned off=(uint16_t)(cpu->pc-exit_pc);
  unsigned len=off==0u || off==7u || off==13u?3u:
      off==10u || off==16u?1u:2u;
  switch(off) {
  case 0: case 3: case 5: case 7: case 10: case 11: case 13: case 16: break;
  default: return false;
  }
  for(unsigned i=0;i<len;i++)
   if(!byte(b,(uint16_t)(cpu->pc+i),bytes[off+i])) return false;
  TheronV1ColdCpu c=*cpu; unsigned n=0;
  switch(off) {
  case 0: if(!rd(b,jp?0x2efb:0x2efc,&c.a)) return false;
   nz(&c,c.a); c.pc+=3; n=5; break;
  case 3: if(!(c.p&2u)) { c.pc+=8; n=4; } else { c.pc+=2; n=2; } break;
  case 5: if(!rd(b,0x20ba,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
  case 7: if(!jsr(b,&c,0xc002)) return false; n=7; break;
  case 11: c.a=0xa0; nz(&c,c.a); c.pc+=2; n=2; break;
  case 13: if(!jsr(b,&c,jp?0xcd3fu:0xcd52u)) return false; n=7; break;
  case 10: case 16: if(!rts(b,&c)) return false; n=7; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 uint16_t base=jp?0xcc32u:0xcc45u, type=jp?0x510cu:0x5111u;
 uint16_t facing=jp?0x5104u:0x5109u;
 const uint8_t code[]={0xa9,0x0d,0x85,0xb9,0xa5,0x36,0xc9,0xfe,
  0xd0,0x04,0xa5,0x37,0xc9,0xff,0xf0,0x58,0x20,(uint8_t)type,
  (uint8_t)(type>>8),0xc9,0x04,0x90,0x4c,0x85,0xb7,0x20,
  (uint8_t)facing,(uint8_t)(facing>>8),0xc5,0xb8,0xd0,0x43,0x20,jp?0xef:0xf1,0x53};
 const uint8_t facing_code[]={0xa5,0x37,0x2a,0x2a,0x2a,0x29,0x03,0x60};
 const uint8_t type_code[]={0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
 for(unsigned i=0;i<sizeof code;i++) if(!byte(b,(uint16_t)(base+i),code[i])) return false;
 for(unsigned i=0;i<sizeof type_code;i++)
  if(!byte(b,(uint16_t)(type+i),type_code[i])) return false;
 for(unsigned i=0;i<sizeof facing_code;i++)
  if(!byte(b,(uint16_t)(facing+i),facing_code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
 if(c.pc>=facing && c.pc<facing+sizeof facing_code) {
  if(c.sp!=0xf4 || !word(b,stack(c.sp,1u),(uint16_t)(base+27u)) ||
   !reference_tail_frame(b,c.sp,2u,jp)) return false;
  switch((unsigned)(c.pc-facing)) {
  case 0: if(!rd(b,0x2037,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
  case 2: case 3: case 4: {
   uint8_t carry=c.p&1u;
   c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
   nz(&c,c.a); ++c.pc; n=2; break;
  }
  case 5: c.a&=3u; nz(&c,c.a); c.pc+=2; n=2; break;
  case 7: if(!rts(b,&c)) return false; n=7; break;
  default: return false;
  }
 } else if(c.pc>=type && c.pc<type+sizeof type_code) {
  if(c.sp!=0xf4 || !word(b,stack(c.sp,1u),(uint16_t)(base+18u)) ||
   !reference_tail_frame(b,c.sp,2u,jp)) return false;
  switch((unsigned)(c.pc-type)) {
  case 0: if(!rd(b,0x2037,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
  case 2: c.a&=0x3c; nz(&c,c.a); c.pc+=2; n=2; break;
  case 4: case 5: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
   nz(&c,c.a); ++c.pc; n=2; break;
  case 6: if(!rts(b,&c)) return false; n=7; break;
  default: return false;
  }
 } else {
  if(c.sp!=0xf6 || !reference_tail_frame(b,c.sp,0,jp)) return false;
  switch((uint16_t)(c.pc-base)) {
  case 0: c.a=0x0d; nz(&c,c.a); c.pc+=2; n=2; break;
  case 2: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
  case 4: case 10:
   if(!rd(b,(uint16_t)(c.pc-base==4?0x2036:0x2037),&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=4; break;
  case 6: case 12: case 19: cmp(&c,code[(uint16_t)(c.pc-base)+1u]);
   c.pc+=2; n=2; break;
  case 8: case 14: case 21: {
   unsigned off=(uint16_t)(c.pc-base);
   bool take=off==8?!(c.p&2u):off==14?!!(c.p&2u):!(c.p&1u);
   c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)code[off+1u]:0));
   n=take?4:2; break;
  }
  case 16: if(!jsr(b,&c,type)) return false; n=7; break;
  case 23: if(!wr(b,0x20b7,c.a)) return false; c.pc+=2; n=4; break;
  case 25: if(!jsr(b,&c,facing)) return false; n=7; break;
  case 28: if(!rd(b,0x20b8,&v)) return false; cmp(&c,v); c.pc+=2; n=4; break;
  case 30: {
   bool take=!(c.p&2u);
   c.pc=(uint16_t)(c.pc+2u+(take?0x43u:0u)); n=take?4:2; break;
  }
  case 32: if(!jsr(b,&c,jp?0x53efu:0x53f1u)) return false; n=7; break;
  default: return false;
  }
 }
 (void)v; *cpu=c; *cycles=n; return true;
}

/* The selected reference branch calls the shared pointer routine, then
 * branches back to the reference selector. */
bool theron_v1_startup_reference_pointer_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !byte(b,0x4036,jp?0x4a:0x50))
  return false;
 uint16_t at=jp?0xcc95u:0xcca8u, pointer=jp?0x5179u:0x517eu;
 const uint8_t code[]={0x20,(uint8_t)pointer,(uint8_t)(pointer>>8),0x80,0x9c};
 for(unsigned i=0;i<sizeof code;i++)
  if(!byte(b,(uint16_t)(at+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 if(c.sp!=0xf6u || !reference_tail_frame(b,c.sp,0,jp)) return false;
 if(c.pc==at) {
  if(!jsr(b,&c,pointer)) return false;
  n=7;
 } else if(c.pc==at+3u) {
  c.pc=(uint16_t)(c.pc+2u+(int8_t)0x9c); n=4;
 } else return false;
 *cpu=c; *cycles=n; return true;
}

/* $CC55/$CC68 calls the projection helper. Its mapper also runs with
 * PHP/PHA temporaries on the stack. The indirect jump remains a handoff. */
bool theron_v1_startup_reference_project_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp)
{
 if (!b || !b->bound || !c || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
     b->mpr[2]!=0x68 || b->mpr[6]!=0x6a || b->mpr[7]!=0) return false;
 uint16_t base=jp?0xcc32u:0xcc45u, project=jp?0x5434u:0x5436u;
 uint16_t mapper=jp?0x44e7u:0x44edu;
 unsigned off=0;
 if(c->pc>=project && c->pc<project+0x2bu) {
  switch((unsigned)(c->pc-project)) {
  case 0: case 1: case 3: case 6: case 9: case 11: case 13:
  case 14: case 16: case 17: case 19: case 20: case 22: case 24:
  case 25: case 27: case 29: case 31: case 32: case 34: case 36:
  case 38: case 40: case 42: break;
  default: return false;
  }
  if(c->sp!=0xf4u || !word(b,stack(c->sp,1),(uint16_t)(base+37u))) return false;
  off=2;
 } else if(c->pc>=mapper && c->pc<mapper+10u) {
  unsigned k=(unsigned)(c->pc-mapper);
  if(k!=0 && k!=1 && k!=2 && k!=3 && k!=5 && k!=7 && k!=8 && k!=9)
   return false;
  unsigned extra=k==0 || k==9?0u:k==1 || k==8?1u:2u;
  if(c->sp==(uint8_t)(0xf2u-extra) &&
     word(b,stack(c->sp,extra+1u),(uint16_t)(project+5u)) &&
     word(b,stack(c->sp,extra+3u),(uint16_t)(base+37u))) off=extra+4u;
  else if(c->sp==(uint8_t)(0xf4u-extra) &&
          word(b,stack(c->sp,extra+1u),(uint16_t)(base+76u))) off=extra+2u;
  else return false;
 } else return false;
 return reference_tail_frame(b,c->sp,off,jp);
}
bool theron_v1_startup_reference_project_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !byte(b,0x4036,jp?0x4a:0x50))
  return false;
 uint16_t base=jp?0xcc32u:0xcc45u, project=jp?0x5434u:0x5436u;
 uint16_t mapper=jp?0x44e7u:0x44edu, table=jp?0xccabu:0xccbeu;
 const uint8_t code[]={0x20,(uint8_t)project,(uint8_t)(project>>8),
  0xa0,3,0xb1,0x14,0x85,0xb3,0xc8,0xb1,0x14,0x85,0xb4,0xa5,0xb7,
  0xc9,0x0b,0xb0,0x2c,0x38,0xe9,5,0x90,0x27,0x0a,0xa8,
  0xb9,(uint8_t)table,(uint8_t)(table>>8),0x85,0x8a,
  0xb9,(uint8_t)(table+1u),(uint8_t)(table>>8),0x85,0x8b,
  0xa9,3,0x20,(uint8_t)mapper,(uint8_t)(mapper>>8),0x6c,0x8a,0x20};
 for(unsigned i=0;i<sizeof code;i++)
  if(!byte(b,(uint16_t)(base+35u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi,v;
 if(c.sp!=0xf6u || !reference_tail_frame(b,c.sp,0,jp)) return false;
 switch((unsigned)(uint16_t)(c.pc-(base+35u))) {
 case 0: if(!jsr(b,&c,project)) return false; n=7; break;
 case 3: c.y=3; nz(&c,c.y); c.pc+=2; n=2; break;
 case 5: case 10:
  if(!rd(b,0x2014,&lo) || !rd(b,0x2015,&hi) ||
   !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=7; break;
 case 7: case 12:
  if(!wr(b,(uint16_t)(0x20b3u+((uint16_t)(c.pc-base)==47u)),c.a)) return false;
  c.pc+=2; n=4; break;
 case 9: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
 case 14: if(!rd(b,0x20b7,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 16: cmp(&c,0x0b); c.pc+=2; n=2; break;
 case 18: case 23: {
  bool take=(c.pc-(base+35u))==18 ? !!(c.p&1u) : !(c.p&1u);
  unsigned off=(uint16_t)(c.pc-(base+35u));
  c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)code[off+1u]:0));
  n=take?4:2; break;
 }
 case 20: c.p|=1u; ++c.pc; n=2; break;
 case 21: {
  v=5; unsigned sum=(unsigned)c.a+(uint8_t)~v+(c.p&1u);
  uint8_t out=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u)|
     (((c.a^v)&(c.a^out)&0x80u)?0x40u:0u));
  c.a=out; nz(&c,c.a); c.pc+=2; n=2; break;
 }
 case 25: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  nz(&c,c.a); ++c.pc; n=2; break;
 case 26: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
 case 27: case 32:
  if(!rd(b,(uint16_t)(table+((c.pc-(base+35u))==32u?1u:0u)+c.y),&c.a))
   return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 30: case 35:
  if(!wr(b,(uint16_t)(0x208au+((c.pc-(base+35u))==35u)),c.a)) return false;
  c.pc+=2; n=4; break;
 case 37: c.a=3; nz(&c,c.a); c.pc+=2; n=2; break;
 case 39: if(!jsr(b,&c,mapper)) return false; n=7; break;
 case 42:
  if(!rd(b,0x208a,&lo) || !rd(b,0x208b,&hi)) return false;
  c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_startup_reference_exit_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_native_game_command_reference_exit_frame(b,jp)) return false;
 if(cpu->pc==(jp?0xcd3fu:0xcd52u)) {
  TheronV1ColdCpu c=*cpu;
  if(c.sp!=0xf4u || !word(b,0x21f7u,jp?0x4577u:0x457du) ||
     !jsr(b,&c,jp?0x453au:0x4540u)) return false;
  *cpu=c; *cycles=7; return true;
 }
 /* After the index helper returns, read the selected slot word.
  * The nonempty path saves Y before its next gateway call. */
 uint16_t slot=jp?0xcda1u:0xcdb4u;
 if(cpu->pc>=slot && cpu->pc<=slot+37u) {
  const uint8_t code[]={0xb9,jp?0x0b:0x0c,0x2c,0x85,0x36,
   0xb9,jp?0x83:0x84,0x2c,0x85,0x37,0xc9,0xff,0xd0,0x06,
   0xa5,0x36,0xc9,0xff,0xf0,0x0b,0xa6,0x32,0xa4,0x33,0x5a,
   0x20,jp?0x8b:0x8d,0x5d,0x7a,0x84,0x33,0xe6,0xb9,0xa5,0xb9,
   0xc9,0x1e,0x90,0xd2};
  unsigned off=(uint16_t)(cpu->pc-slot);
  if((cpu->sp!=0xf2u && !(cpu->sp==0xf1u && (off==25u || off==28u))) ||
     !word(b,0x21f3u,jp?0x4577u:0x457du)) return false;
  for(unsigned i=0;i<sizeof code;i++)
   if(!byte(b,(uint16_t)(slot+i),code[i])) return false;
  TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
  switch(off) {
  case 0: case 5: {
   uint16_t table=(uint16_t)((off==0?(jp?0x2c0bu:0x2c0cu):
       (jp?0x2c83u:0x2c84u))+c.y);
   if(!rd(b,table,&c.a)) return false;
   nz(&c,c.a); c.pc+=3; n=5; break;
  }
  case 3: case 8:
   if(!wr(b,off==3?0x2036u:0x2037u,c.a)) return false;
   c.pc+=2; n=4; break;
  case 10: case 16: case 35:
   cmp(&c,off==35?0x1e:0xff); c.pc+=2; n=2; break;
  case 12: case 18: case 37: {
   bool take=off==12?!(c.p&2u):off==18?!!(c.p&2u):!(c.p&1u);
   c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)code[off+1u]:0));
   n=take?4:2; break;
  }
  case 14: case 20: case 22: case 33:
   if(!rd(b,(uint16_t)(0x2000u|code[off+1u]),&v)) return false;
   if(off==20) { c.x=v; nz(&c,c.x); }
   else if(off==22) { c.y=v; nz(&c,c.y); }
   else { c.a=v; nz(&c,c.a); }
   c.pc+=2; n=4; break;
  case 24:
   if(!push(b,&c,c.y)) return false;
   ++c.pc; n=3; break;
  case 25:
   /* The saved Y is above the outer gateway frame. */
   if(c.sp!=0xf1u || !jsr(b,&c,jp?0x5d8bu:0x5d8du)) return false;
   n=7; break;
  case 28:
   ++c.sp; if(!rd(b,stack(c.sp,0),&c.y)) return false;
   nz(&c,c.y); ++c.pc; n=4; break;
  case 29:
   if(!wr(b,0x2033u,c.y)) return false;
   c.pc+=2; n=4; break;
  case 31:
   if(!rd(b,0x20b9u,&v)) return false;
   ++v; if(!wr(b,0x20b9u,v)) return false;
   nz(&c,v); c.pc+=2; n=6; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 /* The type helper returns to the full-slot caller, with the selected
  * reference frame still below its own JSR. */
 uint16_t type=jp?0x510cu:0x5111u, full=jp?0xcdc8u:0xcddbu;
 if (cpu->pc>=type && cpu->pc<=type+6u) {
  const uint8_t code[]={0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
  if(cpu->sp!=0xf0u || !word(b,0x21f1u,(uint16_t)(full+21u)) ||
     !byte(b,(uint16_t)(full+19u),0x20) ||
     !word(b,(uint16_t)(full+20u),type)) return false;
  for(unsigned i=0;i<sizeof code;i++)
   if(!byte(b,(uint16_t)(type+i),code[i])) return false;
  TheronV1ColdCpu c=*cpu; unsigned n;
  switch((unsigned)(c.pc-type)) {
  case 0: if(!rd(b,0x2037,&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=4; break;
  case 2: c.a&=0x3cu; nz(&c,c.a); c.pc+=2; n=2; break;
  case 4: case 5: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
   nz(&c,c.a); ++c.pc; n=2; break;
  case 6: if(!rts(b,&c)) return false; n=7; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 if(cpu->sp!=0xf2u || !word(b,0x21f3u,jp?0x4577u:0x457du)) return false;
 /* A full selected-slot scan falls through the BCC into the ordinary
  * reference projector. Its JSR has the same target as the equal-type
  * path, but the live caller frame and return address are different. */
 if (cpu->pc>=full && cpu->pc<=full+42u) {
  const uint8_t code[]={0xa6,0x32,0xa4,0x33,0x20,jp?0x34:0x39,0x50,
   0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,0xc9,0xff,0xf0,0x19,
   0x20,jp?0x0c:0x11,0x51,0xc9,0x03,0x90,0x0d,
   0x20,jp?0x42:0x47,0x51,0xa0,0x02,0xb1,0x3a,0x29,0x80,
   0x91,0x3a,0x80,0x05,0x20,jp?0x79:0x7e,0x51,0x80,0xdb};
  for(unsigned i=0;i<sizeof code;i++)
   if(!byte(b,(uint16_t)(full+i),code[i])) return false;
  TheronV1ColdCpu c=*cpu; unsigned n;
  switch((unsigned)(c.pc-full)) {
  case 0: if(!rd(b,0x2032,&c.x)) return false;
   nz(&c,c.x); c.pc+=2; n=4; break;
  case 2: if(!rd(b,0x2033,&c.y)) return false;
   nz(&c,c.y); c.pc+=2; n=4; break;
  case 4: if(!jsr(b,&c,jp?0x5034u:0x5039u)) return false;
   n=7; break;
  case 7: case 13:
   if(!rd(b,(uint16_t)(0x2000u|code[(unsigned)(c.pc-full)+1u]),&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=4; break;
  case 9: case 15: cmp(&c,code[(unsigned)(c.pc-full)+1u]); c.pc+=2; n=2; break;
  case 11: case 17: {
   unsigned off=(unsigned)(c.pc-full);
   bool take=off==11?!(c.p&2u):!!(c.p&2u);
   c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)code[off+1u]:0));
   n=take?4:2; break;
  }
  case 19: case 26: case 39: {
   uint16_t target=(c.pc==full+19u)?type:(c.pc==full+26u)?
       (jp?0x5142u:0x5147u):(jp?0x5179u:0x517eu);
   if(!jsr(b,&c,target)) return false;
   n=7; break;
  }
  case 22: cmp(&c,3); c.pc+=2; n=2; break;
  case 24:
   if(!(c.p&1u)) { c.pc+=15; n=4; }
   else { c.pc+=2; n=2; }
   break;
  case 29: c.y=2; nz(&c,c.y); c.pc+=2; n=2; break;
  case 31: case 35: {
   uint8_t lo,hi;
   if(!rd(b,0x203a,&lo) || !rd(b,0x203b,&hi)) return false;
   uint16_t addr=(uint16_t)((lo|((unsigned)hi<<8))+c.y);
   if(c.pc==full+31u) {
    if(!rd(b,addr,&c.a)) return false;
    nz(&c,c.a);
   } else if(!wr(b,addr,c.a)) return false;
   c.pc+=2; n=7; break;
  }
  case 33: c.a&=0x80u; nz(&c,c.a); c.pc+=2; n=2; break;
  case 37: c.pc+=7; n=4; break;
  case 42: c.pc=full+7u; n=4; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 /* After the builder, the full-slot path checks the scene state.
  * The block transfer is one instruction. Its temporary
  * register saves remain in stack RAM after the registers are restored. */
 if ((cpu->pc>=full+44u && cpu->pc<=full+57u) || cpu->pc==full+70u) {
  const uint8_t code[]={0xa5,0xda,0xc9,0x01,0xd0,0x14,0x73,
      0x2b,0x29,0x2e,0x29,0x03,0x00,0x82};
  if(cpu->pc==full+70u) {
   if(!byte(b,(uint16_t)(full+70u),0xae) ||
      !word(b,(uint16_t)(full+71u),jp?0x2e39u:0x2e3au) ||
      !byte(b,(uint16_t)(full+73u),0x20)) return false;
  } else {
   for(unsigned i=0;i<sizeof code;i++)
    if(!byte(b,(uint16_t)(full+44u+i),code[i])) return false;
   if(!byte(b,(uint16_t)(full+58u),0x20)) return false;
  }
  TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
  switch((unsigned)(c.pc-full)) {
  case 44: if(!rd(b,0x20da,&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=4; break;
  case 46: cmp(&c,1); c.pc+=2; n=2; break;
  case 48:
   if(!(c.p&2u)) { c.pc+=22; n=4; } else { c.pc+=2; n=2; }
   break;
  case 50:
   if(!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
   for(unsigned i=0;i<3u;i++)
    if(!rd(b,(uint16_t)(0x292bu+i),&v) ||
       !wr(b,(uint16_t)(0x292eu+i),v)) return false;
   ++c.sp; if(!rd(b,stack(c.sp,0),&c.x)) return false;
   ++c.sp; if(!rd(b,stack(c.sp,0),&c.a)) return false;
   ++c.sp; if(!rd(b,stack(c.sp,0),&c.y)) return false;
   c.pc+=7; n=35; break;
  case 57: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags */
  case 70: if(!rd(b,jp?0x2e39u:0x2e3au,&c.x)) return false;
   nz(&c,c.x); c.pc+=3; n=5; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 /* Nonzero reference exits offset the coordinates, then call the
  * shared index routine. The latter remains a separate owner. */
 uint16_t neighbor=jp?0xcd8cu:0xcd9fu;
 if(cpu->pc>=neighbor && cpu->pc<=neighbor+18u) {
  const uint8_t bytes[]={0x9c,jp?0xf9:0xfa,0x2d,0xa6,0x40,0xa4,0x41,
   0xa5,0x3f,0x20,jp?0xaf:0xb4,0x50,0x64,0xb9,0xa6,0xba,0xa5,0xb9,
   0x20};
  for(unsigned i=0;i<sizeof bytes;i++)
   if(!byte(b,(uint16_t)(neighbor+i),bytes[i])) return false;
  TheronV1ColdCpu c=*cpu; unsigned n;
  switch((uint16_t)(c.pc-neighbor)) {
  case 0:
   if(!wr(b,jp?0x2df9u:0x2dfau,0)) return false;
   c.pc+=3; n=5; break;
  case 18:
   if(!byte(b,(uint16_t)(neighbor+19u),jp?0x8du:0x8fu) ||
      !byte(b,(uint16_t)(neighbor+20u),0x5bu) ||
      !jsr(b,&c,jp?0x5b8du:0x5b8fu)) return false;
   n=7; break;
  case 12:
   if(!wr(b,0x20b9u,0)) return false;
   c.pc+=2; n=4; break;
  case 3: case 5: case 7: case 14: case 16: {
   uint16_t off=(uint16_t)(c.pc-neighbor);
   uint8_t zp=bytes[off+1u],v;
   if(!rd(b,(uint16_t)(0x2000u|zp),&v)) return false;
   if(off==3 || off==14) { c.x=v; nz(&c,c.x); }
   else if(off==5) { c.y=v; nz(&c,c.y); }
   else { c.a=v; nz(&c,c.a); }
   c.pc+=2; n=4; break;
  }
  case 9:
   if(!jsr(b,&c,jp?0x50afu:0x50b4u)) return false;
   n=7; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 uint16_t base=jp?0xcd43u:0xcd56u;
 const uint8_t code[]={0x85,0xbb,0xa5,0xda,0x38,0xe9,0x01,0x85,0xba,
  0xa5,0xbb,0xc9,0xa2,0xd0,0x3a,0x20,0x00,0xc0};
 for(unsigned i=0;i<sizeof code;i++)
  if(!byte(b,(uint16_t)(base+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
 switch((uint16_t)(c.pc-base)) {
 case 0: if(!wr(b,0x20bb,c.a)) return false; c.pc+=2; n=4; break;
 case 2: if(!rd(b,0x20da,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 4: c.p|=1u; ++c.pc; n=2; break;
 case 5: {
  unsigned sum=(unsigned)c.a+0xfeu+(c.p&1u); uint8_t out=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u)|
    (((c.a^1u)&(c.a^out)&0x80u)?0x40u:0u));
  c.a=out; nz(&c,c.a); c.pc+=2; n=2; break;
 }
 case 7: if(!wr(b,0x20ba,c.a)) return false; c.pc+=2; n=4; break;
 case 9: if(!rd(b,0x20bb,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 11: cmp(&c,0xa2); c.pc+=2; n=2; break;
 case 13:
  if(!(c.p&2u)) { c.pc+=0x3cu; n=4; } else { c.pc+=2; n=2; }
  break;
 case 15: if(!jsr(b,&c,0xc000)) return false; n=7; break;
 default: return false;
 }
 (void)v; *cpu=c; *cycles=n; return true;
}
