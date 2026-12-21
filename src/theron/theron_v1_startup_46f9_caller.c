#include "theron_v1_startup_46f9_caller.h"
#include "theron_v1_startup_real_draw.h"
#include "theron_v1_selected_bitmap_prefix.h"
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool eq(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return rd(b,a,&x) && x==v; }
static uint16_t st(uint8_t sp,unsigned off)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+off)); }
static bool sw(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t v)
{ return eq(b,st(sp,off),(uint8_t)v) && eq(b,st(sp,off+1),(uint8_t)(v>>8)); }
static bool outer(TheronV1SceneColdMappedBus *b,uint8_t sp,bool jp)
{
 return sw(b,sp,1,jp?0x4577:0x457d) && sw(b,sp,3,jp?0x4621:0x4627) &&
  eq(b,st(sp,5),0x6a) && sw(b,sp,6,jp?0xcc1c:0xcc2f) &&
  sw(b,sp,8,jp?0x4577:0x457d) && sw(b,sp,10,jp?0x4621:0x4627) &&
  eq(b,st(sp,12),0x69) && sw(b,sp,13,jp?0x4204:0x4207) &&
  sw(b,sp,15,0x403f);
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(c->a>=v)); nz(c,(uint8_t)(c->a-v)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if(!wr(b,st(c->sp,0),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,st(c->sp,0),v); }
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t to)
{
 uint16_t raw=(uint16_t)(c->pc+2);
 if(!push(b,c,(uint8_t)(raw>>8)) || !push(b,c,(uint8_t)raw)) return false;
 c->pc=to; return true;
}
static bool ret(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
 uint8_t lo,hi;
 if(!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
 c->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); return true;
}
/* The sprite returns to $CCD7/$CCE5 with the original selected-slot
 * frame. Execute the row bookkeeping one instruction at a time. */
static bool post_sprite(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    unsigned *cycles,bool jp)
{
 static const uint8_t jp_code[]={
  0xa4,0xbb,0xb9,0x0e,0xcd,0x9d,0x3a,0x2e,0xa9,0x5e,0x9d,0x7a,0x2e,
  0xa9,0x0e,0x79,0x12,0xcd,0x9d,0xba,0x2e,0xa6,0xbb,0xad,0xf9,0x2d,
  0xd0,0x0a,0xad,0xfa,0x2d,0xd0,0x05,0xbd,0x73,0x29,0x10,0x04,
  0xa9,0x02,0x85,0xb8,0xee,0x26,0x29,0xa6,0xbb,0xa5,0xb8,0x20,0x3c,0x4c
 };
 uint16_t base=jp?0xccd7u:0xcce5u;
 unsigned off=(uint16_t)(cpu->pc-base);
 if(off>49u || b->mpr[3]!=0x6b || cpu->sp!=0xefu || !outer(b,cpu->sp,jp))
  return false;
 /* Check the instruction being executed, including regional operands. */
 static const uint8_t lengths[51]={
  2,0,3,0,0,3,0,0,2,0,3,0,0,2,0,3,0,0,3,0,0,2,0,3,0,0,
  2,0,3,0,0,2,0,3,0,0,2,0,2,0,2,0,3,0,0,2,0,2,0,3,0
 };
 unsigned len=lengths[off];
 if(!len) return false;
 for(unsigned i=0;i<len;i++) {
  unsigned at=off+i; uint8_t v=jp_code[at];
  if(!jp) {
   switch(at) {
   case 3: v=0x1c; break;
   case 6: v=0x3b; break;
   case 11: v=0x7b; break;
   case 16: v=0x20; break;
   case 19: v=0xbb; break;
   case 24: v=0xfa; break;
   case 29: v=0xfb; break;
   case 34: v=0x74; break;
   case 50: v=0x42; break;
   default: break;
   }
  }
  if(!eq(b,(uint16_t)(cpu->pc+i),v)) return false;
 }
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
 switch(off) {
 case 0: if(!rd(b,0x20bb,&c.y)) return false; nz(&c,c.y); c.pc+=2; n=4; break;
 case 2: case 15: {
  uint16_t a=(uint16_t)((jp?(off==2?0xcd0e:0xcd12):(off==2?0xcd1c:0xcd20))+c.y);
  if(!rd(b,a,&v)) return false;
  if(off==2) c.a=v;
  else { unsigned sum=c.a+v+(c.p&1u); uint8_t old=c.a; c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u)); }
  nz(&c,c.a); c.pc+=3; n=5; break;
 }
 case 5: case 10: case 18: {
  uint16_t a=(uint16_t)((off==5?(jp?0x2e3a:0x2e3b):
      off==10?(jp?0x2e7a:0x2e7b):(jp?0x2eba:0x2ebb))+c.x);
  if(!wr(b,a,c.a)) return false;
  c.pc+=3; n=5; break;
 }
 case 8: case 13: case 38:
  c.a=off==8?0x5e:off==13?0x0e:2; nz(&c,c.a); c.pc+=2; n=2; break;
 case 21: case 45: if(!rd(b,0x20bb,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
 case 23: case 28: case 47:
  if(!rd(b,off==23?(jp?0x2df9:0x2dfa):off==28?(jp?0x2dfa:0x2dfb):0x20b8,&c.a)) return false;
  nz(&c,c.a); c.pc+=off==47?2:3; n=4; break;
 case 26: case 31:
  if(!(c.p&2u)) { c.pc=(uint16_t)(base+38u); n=4; }
  else { c.pc+=2; n=2; } break;
 case 33:
  if(!rd(b,(uint16_t)((jp?0x2973:0x2974)+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 36:
  if(!(c.p&0x80u)) { c.pc=(uint16_t)(base+42u); n=4; }
  else { c.pc+=2; n=2; } break;
 case 40: if(!wr(b,0x20b8,c.a)) return false; c.pc+=2; n=4; break;
 case 42:
  if(!rd(b,0x2926,&v)) return false;
  ++v; nz(&c,v);
  if(!wr(b,0x2926,v)) return false;
  c.pc+=3; n=6; break;
 case 49: if(!call(b,&c,jp?0x4c3c:0x4c42)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* $4C3C/$4C42 prepares a writable instruction at $4C51/$4C57.
 * The selected-row caller and the saved X remain on the hardware stack.
 * Stop after the real JSR $48A8/$48AE. */
static bool sprite_row_setup(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    unsigned *cycles,bool jp)
{
 uint16_t base=jp?0x4c3cu:0x4c42u, caller=jp?0xcd08u:0xcd16u;
 uint16_t raw=(uint16_t)(caller+2u);
 unsigned off=(uint16_t)(cpu->pc-base);
 static const uint8_t jp_code[]={
  0xda,0xa0,0x09,0x84,0x07,0xa8,0xb9,0x5c,0x4c,0x8d,0x51,0x4c,
  0xbd,0x58,0x4c,0x8d,0x52,0x4c,0x20,0xa8,0x48
 };
 static const uint8_t us_code[]={
  0xda,0xa0,0x09,0x84,0x07,0xa8,0xb9,0x62,0x4c,0x8d,0x57,0x4c,
  0xbd,0x5e,0x4c,0x8d,0x58,0x4c,0x20,0xae,0x48
 };
 static const uint8_t lengths[21]={1,2,0,2,0,1,3,0,0,3,0,0,3,0,0,3,0,0,3,0,0};
 if(off>=sizeof lengths || !lengths[off] || cpu->sp!=(off==0?0xedu:0xecu) ||
    !sw(b,0xed,1,raw) || !outer(b,0xef,jp) || !eq(b,caller,0x20)) return false;
 const uint8_t *code=jp?jp_code:us_code;
 if(!eq(b,(uint16_t)(caller+1u),(uint8_t)base) ||
    !eq(b,(uint16_t)(caller+2u),(uint8_t)(base>>8))) return false;
 if(off && !eq(b,0x21edu,cpu->x)) return false;
 for(unsigned i=0;i<lengths[off];i++)
  if(!eq(b,(uint16_t)(cpu->pc+i),code[off+i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0;
 switch(off) {
 case 0: if(!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
 case 1: c.y=9; nz(&c,c.y); c.pc+=2; n=2; break;
 case 3: if(!wr(b,0x2007,c.y)) return false; c.pc+=2; n=4; break;
 case 5: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
 case 6: case 12:
  if(!rd(b,(uint16_t)((jp?(off==6?0x4c5c:0x4c58):(off==6?0x4c62:0x4c5e))+
      (off==6?c.y:c.x)),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 9: case 15:
  if(!wr(b,(uint16_t)((jp?0x4c51:0x4c57)+(off==15)),c.a)) return false;
  c.pc+=3; n=5; break;
 case 18: if(!call(b,&c,jp?0x48a8:0x48ae)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The real-slot draw calls the same bitmap initializer without the
 * sprite-row saved X. Its caller may itself be inside a BSR. */
static bool real_bitmap_frame(TheronV1SceneColdMappedBus *b,bool jp,
    uint8_t *anchor,uint16_t *raw)
{
 uint16_t draw=jp?0x4958u:0x495eu;
 const uint8_t call_code[]={0x20,jp?0xa8:0xae,0x48};
 if(!gr_code(b,(uint16_t)(draw+61u),call_code,sizeof call_code)) return false;
 const uint8_t candidates[]={0xe3,0xe1};
 for(unsigned i=0;i<sizeof candidates;i++) {
  uint8_t a=candidates[i];
  if(gr_real_draw_frame(b,jp,(uint8_t)(a+2u))) {
   *anchor=a; *raw=draw+63u; return true;
  }
 }
 return false;
}
/* $48A8/$48AE maps the source bank through $44FB/$4501, then
 * jumps to the mapped bitmap helper. The mapper preserves A and P. */
static bool sprite_row_map(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    unsigned *cycles,bool jp)
{
 uint16_t setup=jp?0x48a8u:0x48aeu, map=jp?0x44fbu:0x4501u;
 uint16_t row=jp?0x4c3cu:0x4c42u, caller=jp?0xcd08u:0xcd16u;
 static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 uint8_t anchor=0xea; uint16_t raw=0;
 bool real=real_bitmap_frame(b,jp,&anchor,&raw);
 if(real && !sw(b,anchor,1,raw)) return false;
 if(!real &&
    (!sw(b,0xea,1,(uint16_t)(row+20u)) || !eq(b,0x21ed,c.x) ||
     !sw(b,0xed,1,(uint16_t)(caller+2u)) || !outer(b,0xef,jp) ||
     !eq(b,(uint16_t)(row+18u),0x20) ||
     !eq(b,(uint16_t)(row+19u),(uint8_t)setup) ||
     !eq(b,(uint16_t)(row+20u),(uint8_t)(setup>>8)) ||
     !eq(b,caller,0x20) || !eq(b,(uint16_t)(caller+1u),(uint8_t)row) ||
     !eq(b,(uint16_t)(caller+2u),(uint8_t)(row>>8)))) return false;
 if(c.pc>=setup && c.pc<=setup+5u) {
  const uint8_t code[]={0xa9,0x08,0x20,(uint8_t)map,(uint8_t)(map>>8),
      0x4c,jp?0x20:0xa3,0xb9};
  if(c.sp!=anchor) return false;
  unsigned off=(unsigned)(c.pc-setup);
  unsigned len=off==0?2u:off==2?3u:off==5?3u:0u;
  if(!len) return false;
  for(unsigned i=0;i<len;i++)
   if(!eq(b,(uint16_t)(c.pc+i),code[off+i])) return false;
  switch(off) {
  case 0: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
  case 2: if(!call(b,&c,map)) return false; n=7; break;
  case 5:
   if(!rd(b,0x2000,&v) || b->mpr[5]!=(uint8_t)(v+8u)) return false;
   c.pc=jp?0xb920u:0xb9a3u; n=4; break;
  }
 } else {
  unsigned off=(unsigned)(c.pc-map);
  if(off>=sizeof mapper || !sw(b,(uint8_t)(anchor-2u),1,(uint16_t)(setup+4u))) return false;
  unsigned extra=off==0?0u:off==1?1u:off==8?1u:off==9?0u:2u;
  if(c.sp!=(uint8_t)(anchor-2u-extra) || !eq(b,c.pc,mapper[off])) return false;
  switch(off) {
  case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!eq(b,(uint16_t)(c.pc+1u),0) || !rd(b,0x2000,&v)) return false;
   unsigned sum=c.a+v+(c.p&1u); uint8_t old=c.a; c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
   nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 5:
   if(!eq(b,(uint16_t)(c.pc+1u),0x20) ||
      !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9:
   if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
/* $48A8's mapped target keeps the row setup's JSR and saved X.
 * The inline helper consumes that return as its saved $01/$02. */
/* Two genuine callers share the bank-$70 bitmap initializer. The row
 * caller saves X; the selected C7 caller has the complete reverse frame. */
/* The glyph far target calls $B920 with its saved MPR5 byte below
 * the JSR return. The helper later consumes that JSR return, so retain
 * the deeper frame as the identity of this caller throughout the helper. */
static bool bitmap_glyph_frame(TheronV1SceneColdMappedBus *b,bool jp,
    uint8_t *anchor,uint16_t *raw)
{
 if(!jp || b->mpr[6]!=0x6d || b->mpr[5]!=0x70) return false;
 uint8_t selected;
 if(theron_v1_selected_bitmap_glyph_frame(b,jp,&selected) &&
    (selected==0xe8u || selected==0xdbu || selected==0xcau)) {
  /* The indexed glyph jump may select the second JSR at $DA40.
   * Its inline helper consumes $DA42 instead of $DA3A. */
  if (eq(b,0x2001,0x42) && eq(b,0x2002,0xda)) {
   if (!eq(b,0xda40,0x20) || !eq(b,0xda41,0x20) || !eq(b,0xda42,0xb9))
    return false;
   *anchor=selected; *raw=0xda42; return true;
  }
  *anchor=selected; *raw=0xda3a; return true;
 }
 /* The direct glyph's $5981 helper consumes the JSR return and
  * reuses its two bytes for PHY/PHX. The saved MPR5 and all outer
  * frames remain intact. Qualify the continuation with the saved
  * pointer and the indirect jump destination. */
 const uint8_t direct_tail[]={0x70,0x21,0x46,0x6a,0xed,0x5d,0x18,0xce,
  0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 bool tail_ok=true;
 for(unsigned i=0;i<sizeof direct_tail;i++)
  if(!eq(b,(uint16_t)(0x21ebu+i),direct_tail[i])) tail_ok=false;
 if(eq(b,0x4036,0x4a) && tail_ok &&
    eq(b,0x2001,0x3a) && eq(b,0x2002,0xda) &&
    eq(b,0x2003,0x2a) && eq(b,0x2004,0xb9)) {
  *anchor=0xe8; *raw=0xda3a; return true;
 }
 const uint8_t candidates[]={0xcf,0xd0,0xd2};
 for(unsigned i=0;i<sizeof candidates;i++) {
  uint8_t sp=candidates[i];
  uint8_t lo,hi;
  if(!eq(b,st(sp,3),0x71) || !sw(b,sp,4,0x4621) ||
     !eq(b,st(sp,6),0x6b) || !sw(b,sp,7,0x5deb) ||
     !sw(b,sp,9,0xa417) || !sw(b,sp,11,0xa12e) ||
     !rd(b,st(sp,14),&lo) || !rd(b,st(sp,15),&hi) ||
     lo!=0xaa || hi!=0xa4) continue;
  *anchor=sp; *raw=0xda3a; return true;
 }
 return false;
}
/* The second US outline calls the same bitmap initializer. Its
 * inline descriptor replaces the normal row return on the stack. */
static bool bitmap_outline_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
 static const uint8_t outer[]={0x27,0x46,0x6a,0xd3,0xd9,0x7d,0x45,0xfb,
  0xda,0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,
  0x46,0x69,0x07,0x42,0x3f,0x40};
 if(jp || b->mpr[3]!=0x6f || b->mpr[5]!=0x70 || b->mpr[6]!=0x69 ||
    !sw(b,0xe3,1,0x4ec7) || !eq(b,0x4036,0x50) ||
    !eq(b,0x4f30,0x20) || !eq(b,0x4f31,0xae) || !eq(b,0x4f32,0x48)) return false;
 for(unsigned k=0;k<sizeof outer;k++)
  if(!eq(b,(uint16_t)(0x21e6u+k),outer[k])) return false;
 return true;
}
static bool bitmap_row_mapping(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint8_t anchor; uint16_t raw;
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[7]==0 &&
  ((b->mpr[3]==0x6b && b->mpr[5]==0x70 && b->mpr[6]==0x6b) ||
   bitmap_glyph_frame(b,jp,&anchor,&raw) || bitmap_outline_frame(b,jp));
}
static bool bitmap_row_frame(TheronV1SceneColdMappedBus *b,bool jp,
    uint8_t *anchor,uint16_t *raw)
{
 if(bitmap_glyph_frame(b,jp,anchor,raw)) return true;
 if(bitmap_outline_frame(b,jp)) { *anchor=0xe1; *raw=0x4f32; return true; }
 /* The second selected ground caller retains its inline gateway and
  * preceding JSR frame beneath the bitmap's return. */
 uint16_t ground=jp?0xc861u:0xc86fu;
 if(b->mpr[3]==0x6b && b->mpr[5]==0x70 && b->mpr[6]==0x6b &&
    sw(b,0xe5,3,jp?0x4577u:0x457du) &&
    sw(b,0xe5,5,jp?0xc81cu:0xc82au) &&
    sw(b,0xe5,7,jp?0x4577u:0x457du) &&
    sw(b,0xe5,9,jp?0x4621u:0x4627u) && eq(b,st(0xe5,11),0x6a) &&
    sw(b,0xe5,12,jp?0xce0bu:0xce1eu) &&
    sw(b,0xe5,14,jp?0x4577u:0x457du) &&
    sw(b,0xe5,16,jp?0xcca9u:0xccbcu) &&
    sw(b,0xe5,18,jp?0x4577u:0x457du) &&
    sw(b,0xe5,20,jp?0x4621u:0x4627u) && eq(b,st(0xe5,22),0x69) &&
    sw(b,0xe5,23,jp?0x4204u:0x4207u) && sw(b,0xe5,25,0x403fu) &&
    eq(b,0x4036,jp?0x4a:0x50) &&
    eq(b,(uint16_t)(ground+14u),0x20)) {
  *anchor=0xe5; *raw=(uint16_t)(ground+16u); return true;
 }
 if(real_bitmap_frame(b,jp,anchor,raw)) return true;
 if(sw(b,0xea,4,jp?0xcd0au:0xcd18u) && outer(b,0xef,jp)) {
  *anchor=0xea; *raw=jp?0x4c50u:0x4c56u; return true;
 }
 if(!eq(b,0x4036,jp?0x4a:0x50) ||
    !sw(b,0xe9,3,jp?0x4577u:0x457du) ||
    !sw(b,0xe9,5,jp?0x4621u:0x4627u) || !eq(b,st(0xe9,7),0x6a) ||
    !sw(b,0xe9,8,jp?0xce0bu:0xce1eu) ||
    !sw(b,0xe9,10,jp?0x4577u:0x457du) ||
    !sw(b,0xe9,12,jp?0xcca9u:0xccbcu) ||
    !sw(b,0xe9,14,jp?0x4577u:0x457du) ||
    !sw(b,0xe9,16,jp?0x4621u:0x4627u) || !eq(b,st(0xe9,18),0x69) ||
    !sw(b,0xe9,19,jp?0x4204u:0x4207u) || !sw(b,0xe9,21,0x403fu))
  return false;
 *anchor=0xe9; *raw=jp?0xc800u:0xc80eu; return true;
}
static bool bitmap_row_code(TheronV1SceneColdMappedBus *b,bool jp)
{
 static const uint8_t jp_code[]={0x73,0xa7,0x20,0x2c,0x2f,0x15,0x00,0x20,0x81,0x59};
 static const uint8_t us_code[]={0x73,0xa7,0x20,0x09,0x2f,0x15,0x00,0x20,0x83,0x59};
 uint16_t pc=jp?0xb920u:0xb9a3u;
 const uint8_t *code=jp?jp_code:us_code;
 for(unsigned i=0;i<sizeof jp_code;i++)
  if(!eq(b,(uint16_t)(pc+i),code[i])) return false;
 return true;
}
/* Before the inline helper pops the caller, the live stack owns the
 * return address. Afterwards its saved $01/$02 owns it, since PHY/PHX
 * reuse the original return slots. */
static void bitmap_live_raw(TheronV1SceneColdMappedBus *b,bool jp,
 uint16_t pc,uint8_t anchor,uint16_t *raw)
{
 uint16_t target=jp?0xb920u:0xb9a3u, helper=jp?0x5981u:0x5983u;
 if(pc==target || pc==target+7u || (pc>=helper && pc<=helper+18u)) {
  if(sw(b,anchor,1,0xda42u)) *raw=0xda42u;
  else if(sw(b,anchor,1,0xda3au)) *raw=0xda3au;
 }
}
bool theron_v1_startup_row_bitmap_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *cpu,bool jp)
{
 uint8_t anchor; uint16_t raw;
 if(!cpu || (cpu->p&0x28u) || !bitmap_row_mapping(b,jp) ||
    !bitmap_row_frame(b,jp,&anchor,&raw)) return false;
 uint16_t pc=cpu->pc, target=jp?0xb920u:0xb9a3u, helper=jp?0x5981u:0x5983u;
 bitmap_live_raw(b,jp,pc,anchor,&raw);
 if(pc==target || pc==target+7u)
  return cpu->sp==anchor && sw(b,anchor,1,raw);
 return pc>=helper && pc<=helper+31u &&
        cpu->sp>=(uint8_t)(anchor-2u) && cpu->sp<=(uint8_t)(anchor+2u);
}
bool theron_v1_startup_row_bitmap_begin(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu,bool jp,unsigned ratio)
{
 uint8_t anchor; uint16_t raw;
 if(!t || t->active || !b || !b->bound || !cpu || (ratio!=3 && ratio!=12) ||
    (cpu->p&0x28u) || cpu->pc!=(jp?0xb920u:0xb9a3u) ||
    !bitmap_row_mapping(b,jp) ||
    !bitmap_row_frame(b,jp,&anchor,&raw) || cpu->sp!=anchor ||
    !bitmap_row_code(b,jp)) return false;
 bitmap_live_raw(b,jp,cpu->pc,anchor,&raw);
 if(!sw(b,anchor,1,raw)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20a7u,.dst=jp?0x2f2cu:0x2f09u,
  .mode=3,.len=21,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static bool bitmap_row_inline(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 static const uint8_t helper[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 uint16_t target=jp?0xb920u:0xb9a3u, base=jp?0x5981u:0x5983u;
 uint8_t anchor; uint16_t raw;
 if(!bitmap_row_frame(b,jp,&anchor,&raw) || !bitmap_row_code(b,jp)) return false;
 bitmap_live_raw(b,jp,cpu->pc,anchor,&raw);
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi;
 if(c.pc==target+7u) {
  if(c.sp!=anchor || !sw(b,anchor,1,raw) || !call(b,&c,base)) return false;
  n=7;
 } else {
  unsigned off=(uint16_t)(c.pc-base);
  static const uint8_t lengths[34]={1,1,1,2,0,1,2,0,2,0,2,0,2,0,1,2,0,1,2,0,1,1,2,0,2,0,1,1,2,0,1,3,0,0};
  int delta=off==0?-2:off==1?-1:off<=14?0:off<=17?1:off<=20?2:off==21?1:0;
  uint8_t sp=(uint8_t)(anchor+delta);
  if(off>=sizeof helper || !lengths[off] || c.sp!=sp ||
     (off<20u && !sw(b,anchor,1,raw))) return false;
  if(off==0 && !sw(b,(uint8_t)(anchor-2u),1,(uint16_t)(target+9u))) return false;
  if(off>=10u && (!eq(b,0x2003,(uint8_t)(target+10u)) ||
      !eq(b,0x2004,(uint8_t)(target>>8)))) return false;
  if(off>=20u && (!eq(b,0x2001,(uint8_t)raw) || !eq(b,0x2002,(uint8_t)(raw>>8))))
   return false;
  for(unsigned i=0;i<lengths[off];i++)
   if(!eq(b,(uint16_t)(c.pc+i),helper[off+i])) return false;
  switch(off) {
  case 0: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
  case 1: if(!pop(b,&c,&c.y)) return false; nz(&c,c.y); ++c.pc; n=4; break;
  case 2: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
  case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2u:4u; break;
  case 5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
  case 6: if(!wr(b,0x2003,c.x)) return false; c.pc+=2; n=4; break;
  case 8: if(!wr(b,0x2004,c.y)) return false; c.pc+=2; n=4; break;
  case 10: case 12:
   if(!rd(b,off==10?0x2001:0x2002,off==10?&c.x:&c.y)) return false;
   nz(&c,off==10?c.x:c.y); c.pc+=2; n=4; break;
  case 14: case 17:
   if(!pop(b,&c,&c.a)) return false;
   nz(&c,c.a); ++c.pc; n=4; break;
  case 15: case 18:
   if(!wr(b,off==15?0x2001:0x2002,c.a)) return false;
   c.pc+=2; n=4; break;
  case 20: case 21:
   if(!push(b,&c,off==20?c.y:c.x)) return false;
   ++c.pc; n=3; break;
  case 22: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
  case 24: case 28:
   if(!rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
      !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=7; break;
  case 26: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
  case 27: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
  case 30: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
  case 31:
   if(!rd(b,0x2003,&lo) || !rd(b,0x2004,&hi)) return false;
   c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
bool theron_v1_startup_46f9_caller_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if (jp && b && cpu && cycles && !(cpu->p&0x28u) &&
     cpu->pc==0xda40u && (cpu->sp==0xeau || cpu->sp==0xddu || cpu->sp==0xccu) && b->mpr[6]==0x6d &&
     b->mpr[5]==0x70 && eq(b,0xda40,0x20) && eq(b,0xda41,0x20) &&
     eq(b,0xda42,0xb9) && eq(b,0x2003,0x40) && eq(b,0x2004,0xda)) {
  uint8_t anchor; uint16_t raw;
  if (!bitmap_glyph_frame(b,true,&anchor,&raw) ||
      cpu->sp!=(uint8_t)(anchor+2u) || !call(b,cpu,0xb920u)) return false;
  *cycles=7; return true;
 }
 if(bitmap_row_mapping(b,jp) && cpu && cycles && !(cpu->p&0x28u) &&
  (cpu->pc==(jp?0xb927u:0xb9aau) ||
   (cpu->pc>=(jp?0x5981u:0x5983u) && cpu->pc<=(jp?0x59a1u:0x59a3u))))
  return bitmap_row_inline(b,cpu,cycles,jp);
 if(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
  b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x68 &&
  b->mpr[3]==0x6b && b->mpr[6]==0x6b && b->mpr[7]==0 &&
  ((cpu->pc>=(jp?0x48a8u:0x48aeu) && cpu->pc<=(jp?0x48adu:0x48b3u)) ||
   (cpu->pc>=(jp?0x44fbu:0x4501u) && cpu->pc<=(jp?0x4504u:0x450au))))
  return sprite_row_map(b,cpu,cycles,jp);
 if(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
  b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x68 &&
  b->mpr[3]==0x6b && b->mpr[6]==0x6b && b->mpr[7]==0 &&
  cpu->pc>=(jp?0x4c3cu:0x4c42u) && cpu->pc<=(jp?0x4c4eu:0x4c54u))
  return sprite_row_setup(b,cpu,cycles,jp);
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
  b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
  b->mpr[3]!=0x6b || b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
  cpu->sp!=0xef || !outer(b,cpu->sp,jp)) return false;
 if(cpu->pc>=(jp?0xccd7u:0xcce5u) && cpu->pc<=(jp?0xcd0au:0xcd18u))
  return post_sprite(b,cpu,cycles,jp);
 uint16_t base=jp?0xcc9e:0xccac;
 static const uint8_t code_jp[]={
  0xbd,0x77,0x29,0x1d,0x7b,0x29,0xd0,0x07,0x62,0x20,0x3c,0x4c,
  0xa6,0xbb,0x60,0xa9,0x01,0x85,0xb8,0xa6,0xbb,0x20,0x60,0x5b,
  0x85,0xb9,0xa5,0x36,0xc9,0xff,0xd0,0x06,0xa5,0x37,0xc9,0xff,
  0xf0,0x08,0xa0,0x02,0xb1,0x14,0xf0,0x33,0x80,0x04,0xa9,0x66,
  0x85,0xb9,0xa6,0xba,0xa5,0xb9,0x20,0xd3,0x5d
 };
 static const uint8_t code_us[]={
  0xbd,0x78,0x29,0x1d,0x7c,0x29,0xd0,0x07,0x62,0x20,0x42,0x4c,
  0xa6,0xbb,0x60,0xa9,0x01,0x85,0xb8,0xa6,0xbb,0x20,0x62,0x5b,
  0x85,0xb9,0xa5,0x36,0xc9,0xff,0xd0,0x06,0xa5,0x37,0xc9,0xff,
  0xf0,0x08,0xa0,0x02,0xb1,0x14,0xf0,0x33,0x80,0x04,0xa9,0x66,
  0x85,0xb9,0xa6,0xba,0xa5,0xb9,0x20,0xd5,0x5d
 };
 const uint8_t *code=jp?code_jp:code_us;
 for(unsigned i=0;i<sizeof code_jp;i++) if(!eq(b,(uint16_t)(base+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 switch((uint16_t)(c.pc-base)) {
 case 0:
  if(!rd(b,(uint16_t)((jp?0x2977:0x2978)+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 3:
  if(!rd(b,(uint16_t)((jp?0x297b:0x297c)+c.x),&v)) return false;
  c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
 case 6: if(!(c.p&2u)) { c.pc=base+15; n=4; } else { c.pc+=2; n=2; } break;
 case 8: c.a=0; ++c.pc; n=2; break; /* CLA */
 case 9: if(!call(b,&c,jp?0x4c3c:0x4c42)) return false; n=7; break;
 case 12: if(!rd(b,0x20bb,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
 case 14: if(!ret(b,&c)) return false; n=7; break;
 case 15: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
 case 17: if(!wr(b,0x20b8,c.a)) return false; c.pc+=2; n=4; break;
 case 19: if(!rd(b,0x20bb,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
 case 21: if(!call(b,&c,jp?0x5b60:0x5b62)) return false; n=7; break;
 case 24: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 case 26: if(!rd(b,0x2036,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 28: cmp(&c,0xff); c.pc+=2; n=2; break;
 case 30: if(!(c.p&2u)) { c.pc=base+38; n=4; } else { c.pc+=2; n=2; } break;
 case 32: if(!rd(b,0x2037,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 34: cmp(&c,0xff); c.pc+=2; n=2; break;
 case 36: if(c.p&2u) { c.pc=base+46; n=4; } else { c.pc+=2; n=2; } break;
 case 38: c.y=2; nz(&c,c.y); c.pc+=2; n=2; break;
 case 40:
  if(!rd(b,0x2014,&lo) || !rd(b,0x2015,&hi) ||
   !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=7; break;
 case 42: if(c.p&2u) { c.pc=base+95; n=4; } else { c.pc+=2; n=2; } break;
 case 44: c.pc=base+50; n=4; break;
 case 46: c.a=0x66; nz(&c,c.a); c.pc+=2; n=2; break;
 case 48: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 case 50: if(!rd(b,0x20ba,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
 case 52: if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 54: if(!call(b,&c,jp?0x5dd3:0x5dd5)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
