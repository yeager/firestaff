#ifndef THERON_V1_STARTUP_US_DISPLAY_SECOND_H
#define THERON_V1_STARTUP_US_DISPLAY_SECOND_H
#include "theron_v1_startup_us_display_glyph.h"
#include "theron_v1_startup_extra_glyph.h"
#include "theron_v1_startup_us_extra_tail.h"
#include "theron_v1_native_collision_glyph_address.h"

/* The display wrapper's second glyph has a deeper frame than the low-US
 * wrapper. The first glyph has already returned and restored its caller. */
/* The third display retains the same wrapper saves two slots higher. */
static inline bool lus_display_second_live(TheronV1SceneColdMappedBus *b)
{
 return lus_live_finish_outer(b) ||
  (lus_third_glyph_frame(b) && lub_eq(b,0x21e1,0x70u) &&
   (lub_word(b,0x21dc,0x5e77u) || lub_word(b,0x21dc,0x5e7au)));
}
static inline bool lus_display_second_frame(TheronV1SceneColdMappedBus *b)
{
 return lus_display_glyph_frame(b) && b->mpr[5]==0x71u &&
  lub_eq(b,lus_display_second_live(b)?0x21e1:0x21df,0x70u) &&
  gr_code(b,0x5e78,(const uint8_t[]){0x20,0x19,0xa3},3);
}
static inline bool lus_display_second_owns(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 if(!c || (c->p&0x28u) || !lus_display_second_frame(b)) return false;
 if(c->pc==0x5e78u) return c->sp==(lus_display_second_live(b)?0xddu:0xdbu);
 bool glyph=(c->pc>=0xa319u && c->pc<0xa332u) ||
            (c->pc>=0xa338u && c->pc<=0xa341u) ||
            (c->pc>=0xa2feu && c->pc<=0xa309u);
 return glyph && gr_word(b,lus_display_second_live(b)?0x21dc:0x21da,0x5e7au);
}
static inline bool lus_display_second_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *c,unsigned *cycles)
{
 if(!cycles || !lus_display_second_owns(b,c)) return false;
 if(c->pc==0x5e78u) {
  if(!lusdt_jsr(b,c,0xa319u)) return false;
  *cycles=7; return true;
 }
 return gr_extra_glyph_step(b,c,cycles,false,lus_display_second_live(b)?0xdbu:0xd9u);
}
static inline bool lus_display_second_loop_owns(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 if(!c || !collision_glyph_direct_frame(b,false,0xd6u)) return false;
 return ((c->pc>=0xa2a4u && c->pc<=0xa2fdu && c->sp==0xd6u) ||
         (c->pc>=0xa283u && c->pc<=0xa290u && c->sp==0xd4u));
}
static inline bool lus_display_second_list_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(((cpu->pc==0xa335u || cpu->pc==0xa336u)?0xd9u:0xd8u)
        +(lus_display_second_live(b)?2u:0u)) ||
    !lus_display_second_frame(b) || !gr_word(b,lus_display_second_live(b)?0x21dc:0x21da,0x5e7a) ||
    !gr_glyph_hash(b,0xa319u,39u,0xb896d208u)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xa32c: c.pc=0xa334; n=4; break;
 case 0xa334: if(!gr_pop(b,&c,&c.y)) return false;
  gr_nz(&c,c.y); ++c.pc; n=4; break;
 case 0xa335: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xa336: c.pc=0xa31c; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The second glyph has returned to the wrapper. Restore its saved
 * video bytes, clock the copy and restore the original mapper banks. */
static inline bool lus_display_finish_owns(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 if(!c || (c->p&0x28u) || !lus_display_glyph_frame(b)) return false;
 static const uint8_t code[]={0x68,0x85,0x9f,0x68,0x8d,0x73,0x28,
  0xa2,0x05,0x73,0x09,0x2f,0x8e,0x20,0x18,0x00,0x68,0x53,0x10,
  0x68,0x53,0x20,0x8a,0x4c,0xa5,0x59};
 if(!gr_code(b,0x5e7b,code,sizeof code)) return false;
 switch(c->pc) {
 case 0x5e7b: return c->sp==0xdb && b->mpr[5]==0x71;
 case 0x5e7c: case 0x5e7e: return c->sp==0xdc && b->mpr[5]==0x71;
 case 0x5e7f: case 0x5e82: case 0x5e84: case 0x5e8b:
  return c->sp==0xdd && b->mpr[5]==0x71;
 case 0x5e8c: case 0x5e8e: return c->sp==0xde && b->mpr[5]==0x71;
 case 0x5e8f: return c->sp==0xdf && b->mpr[5]==0x71;
 case 0x5e91: case 0x5e92: return c->sp==0xdf && b->mpr[5]==0x70;
 default: return false;
 }
}
static inline bool lus_display_finish_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !lus_display_finish_owns(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0x5e7b: case 0x5e7e:
  if(!lus_pop(b,&c,&c.a)) return false;
  lus_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x5e7c:
  if(!lus_w(b,0x209f,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x5e7f:
  if(!lus_w(b,0x2873,c.a)) return false;
  c.pc+=3; n=5; break;
 case 0x5e82: c.x=5; lus_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0x5e8b: case 0x5e8e:
  if(!lus_pop(b,&c,&c.a)) return false;
  lus_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x5e8c: case 0x5e8f:
  if(!theron_v1_scene_cold_bus_set_mpr(b,c.pc==0x5e8c?4u:5u,c.a)) return false;
  c.pc+=2; n=5; break;
 case 0x5e91: c.a=c.x; lus_nz(&c,c.a); ++c.pc; n=2; break;
 case 0x5e92: c.pc=0x59a5; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool lus_display_finish_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || c->pc!=0x5e84 || !lus_display_finish_owns(b,c) ||
    (ratio!=3 && ratio!=12)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2f09,.dst=0x208e,.mode=3,.len=24,
  .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
}
/* The optional glyph and its tile helpers share the display's live
 * frame. Gateway entry is left to the far-call owner. */
static inline bool lus_display_nested_owns(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 if(!c || !lus_display_second_frame(b)) return false;
 uint16_t pc=c->pc;
 bool code=(pc>=0xa110 && pc<=0xa129) || (pc>=0xa12a && pc<=0xa153) ||
  (pc>=0xa156 && pc<=0xa290) || (pc>=0xa291 && pc<=0xa2fd) ||
  (pc>=0xa332 && pc<=0xa361) || (pc>=0x44f7 && pc<=0x4500) ||
  (pc>=0x5de8 && pc<=0x5dfa);
 return code && gr_nested_glyph_frame(b,false,0xd9u);
}
#endif
