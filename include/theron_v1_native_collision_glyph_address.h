#ifndef THERON_V1_NATIVE_COLLISION_GLYPH_ADDRESS_H
#define THERON_V1_NATIVE_COLLISION_GLYPH_ADDRESS_H
#include "theron_v1_startup_low_us_collision_frame.h"
#include "theron_v1_startup_ground_glyph_loop.h"
#include "theron_v1_startup_low_jp_tile.h"
#include "theron_v1_startup_selected_slot.h"
#include "theron_v1_startup_ground_cont_renderer.h"
#include "theron_v1_startup_low_us_glyph_copy.h"
#include "theron_v1_startup_nested_glyph.h"

/* The newline branch calls $A415 directly from $A4B6, with a saved Y
 * above the enclosing wrapper return. It has no $A120 save frame. */
static inline bool collision_glyph_direct_frame(TheronV1SceneColdMappedBus *b,
 bool jp,uint8_t sp)
{
 /* The live JP extra glyph calls $A415 directly. Its enclosing
  * $A120 and $A4A8 returns remain above the saved registers. */
 if(jp && sp==0xd4u) {
  static const uint8_t outer[]={0x77,0x45,0x5c,0xd1,0x77,0x45,0x21,0x46,
   0x6a,0x30,0xdb,0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,
   0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
  return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
   b->mpr[2]==0x68 && b->mpr[5]==0x71 && b->mpr[6]==0x6c &&
   b->mpr[7]==0 && gr_eq(b,0x4036,0x4a) &&
   gr_word(b,0x21d5,0xa12e) && gr_word(b,0x21d9,0xa4aa) &&
   gr_word(b,0x21dc,0x5e54) && gr_code(b,0x21e4,outer,sizeof outer) &&
   gr_code(b,0xa12c,(const uint8_t[]){0x20,0x15,0xa4},3) &&
   gr_code(b,0xa4a7,(const uint8_t[]){0x5a,0x20,0x20,0xa1},4) &&
   gr_return_code(b,true);
 }
 /* The low-JP wrapper has its own live return and saved mapper banks. */
 if(jp && sp==0xe3u)
  return gr_low_jp_frame(b,false) &&
   gr_word(b,0x21e4u,0xa4b8u) && gr_word(b,0x21e7u,0x5e54u) &&
   gr_code(b,0xa4b5u,(const uint8_t[]){0x5a,0x20,0x15,0xa4},4) &&
   gr_return_code(b,true);
 /* Low-US display's optional glyph retains the divide caller. */
 if(!jp && sp==0xd6u) {
  static const uint8_t outer[]={0xcd,0xd1,0x7d,0x45,0x5c,0xd1,
   0x7d,0x45,0x27,0x46,0x6a,0x43,0xdb,0x7d,0x45,0x6f,0xce,
   0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
  return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
   b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
   b->mpr[5]==0x71 && b->mpr[6]==0x6c && b->mpr[7]==0 &&
   gr_eq(b,0x4036,0x50) && gr_code(b,0x21e2,outer,sizeof outer) &&
   gr_word(b,0x21da,0x5e7a) && gr_word(b,0x2001,0xd1ea) &&
   gr_word(b,0x2003,0x5e63) && gr_return_code(b,false) &&
   gr_glyph_hash(b,0xa319,39u,0xb896d208u) &&
   ((gr_word(b,0x21d7,0xa32b) &&
     gr_code(b,0xa328,(const uint8_t[]){0x5a,0x20,0x91,0xa2},4)) ||
    (gr_word(b,0x21d7,0xa33f) &&
     gr_code(b,0xa33c,(const uint8_t[]){0x5a,0x20,0x91,0xa2},4)));
 }
 /* The live first display call retains the direct address JSR and
  * the saved Y above the wrapper's $5E7A return. */
 if(!jp && sp==0xd8u && gr_us_display_live_outer(b) && b->mpr[5]==0x71u &&
    gr_word(b,0x21db,0x5e7a) && gr_word(b,0x2001,0xd1d0) &&
    gr_word(b,0x2003,0x5e63) && gr_return_code(b,false))
  return (gr_word(b,0x21d9,0xa32b) &&
    gr_code(b,0xa328,(const uint8_t[]){0x5a,0x20,0x91,0xa2},4)) ||
   (gr_word(b,0x21d9,0xa33f) &&
    gr_code(b,0xa33c,(const uint8_t[]){0x5a,0x20,0x91,0xa2},4));
 /* The second selected US wrapper calls the same address body from
  * its own $A329/$A33D list, retaining the $5E7A return below it. */
 if(!jp && sp==0xdcu && gr_second_renderer_outer(b,false) &&
    gr_word(b,0x2001u,0xc8a1u))
  return gr_second_renderer_outer(b,false) && b->mpr[5]==0x71u &&
   gr_word(b,0x21e0u,0x5e7au) && gr_word(b,0x2001u,0xc8a1u) &&
   gr_word(b,0x2003u,0x5e63u) && gr_return_code(b,false) &&
   gr_glyph_hash(b,0xa319u,39u,0xb896d208u) &&
   ((gr_word(b,0x21ddu,0xa32bu) &&
     gr_code(b,0xa328u,(const uint8_t[]){0x5a,0x20,0x91,0xa2},4)) ||
    (gr_word(b,0x21ddu,0xa33fu) &&
     gr_code(b,0xa33cu,(const uint8_t[]){0x5a,0x20,0x91,0xa2},4)));
 /* The low-US list can call the address body directly after its PHY.
  * The saved Y and list return replace the selected-slot mapper saves. */
 if(!jp && sp==0xe3u)
  return lus_copy_outer(b) && gr_word(b,0x21e7u,0x5e7au) &&
   ((gr_word(b,0x21e4u,0xa32bu) &&
     gr_code(b,0xa328u,(const uint8_t[]){0x5a,0x20,0x91,0xa2},4)) ||
    (gr_word(b,0x21e4u,0xa33fu) &&
     gr_code(b,0xa33cu,(const uint8_t[]){0x5a,0x20,0x91,0xa2},4))) &&
   gr_return_code(b,false);
 /* The optional glyph wrapper saves A and, in JP, X before
  * calling the same address body. These bytes remain live until RTS. */
 if((jp && sp==0xe5u) || (!jp && sp==0xe6u)) {
  uint8_t m4,m5;
  return sc_frame(b,jp) && sc_region(b,jp) && b->mpr[5]==0x71u &&
   sc_word(b,(unsigned)sp+1u,jp?0xa12eu:0xa11du) &&
   sc_word(b,0xeau,jp?0xa4aau:0xa331u) &&
   sc_word(b,0xedu,jp?0x5e1bu:0x5e55u) &&
   dc_r(b,0x21efu,&m4) && m4==b->mpr[4] &&
   dc_r(b,0x21f0u,&m5) && m5>=0x68u && m5<=0x87u &&
   sc_code(b,jp?0xa12cu:0xa11bu,
    (const uint8_t[]){0x20,jp?0x15:0x91,jp?0xa4:0xa2},3) &&
   sc_code(b,jp?0xa4a7u:0xa32eu,
    (const uint8_t[]){0x5a,0x20,jp?0x20:0x10,0xa1},4);
 }
 /* Selected list calls have a saved Y and surface return below
  * the glyph JSR, followed by the two saved mapper banks. */
 if(sp==0xe9u) {
  uint8_t m4,m5;
  return sc_frame(b,jp) && sc_region(b,jp) && b->mpr[5]==0x71u &&
   sc_word(b,0xedu,jp?0x5e1bu:0x5e55u) &&
   dc_r(b,0x21efu,&m4) && m4==b->mpr[4] &&
   dc_r(b,0x21f0u,&m5) && m5>=0x68u && m5<=0x87u &&
   (jp ? sc_word(b,0xeau,0xa4b8u) && sc_code(b,0xa4b5u,
      (const uint8_t[]){0x5a,0x20,0x15,0xa4},4) :
     ((sc_word(b,0xeau,0xa32bu) && sc_code(b,0xa328u,
       (const uint8_t[]){0x5a,0x20,0x91,0xa2},4)) ||
      (sc_word(b,0xeau,0xa33fu) && sc_code(b,0xa33cu,
       (const uint8_t[]){0x5a,0x20,0x91,0xa2},4))));
 }
 uint8_t outer=(uint8_t)(sp+3u);
 if((outer!=0xdfu && outer!=0xddu) || !b || !b->bound ||
    !(outer==0xdfu?gr_outer(b,jp):gr_cont_outer(b,jp)) || b->mpr[5]!=0x71u)
  return false;
 if(jp) return gr_word(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),0xa4b8u) &&
  gr_word(b,(uint16_t)(0x2100u|(uint8_t)(sp+4u)),0x5e54u) &&
  gr_code(b,0xa4b5u,(const uint8_t[]){0x5a,0x20,0x15,0xa4,0x80,0xf2},6) &&
  gr_return_code(b,true);
 uint16_t at=(uint16_t)(0x2100u|(uint8_t)(sp+1u));
 return gr_word(b,(uint16_t)(0x2100u|(uint8_t)(sp+4u)),0x5e7au) &&
  gr_word(b,0x2001u,outer==0xddu?0xc855u:0xc77bu) && gr_word(b,0x2003u,0x5e63u) &&
  gr_return_code(b,false) && gr_glyph_hash(b,0xa319u,39u,0xb896d208u) &&
  gr_code(b,0xa340u,(const uint8_t[]){0x80,0xf2},2) &&
  ((gr_word(b,at,0xa32bu) &&
    gr_code(b,0xa328u,(const uint8_t[]){0x5a,0x20,0x91,0xa2,0x80,0x06},6)) ||
   (gr_word(b,at,0xa33fu) &&
    gr_code(b,0xa33cu,(const uint8_t[]){0x5a,0x20,0x91,0xa2,0x80,0xf2},6)));
}

/* Direct US glyph calls resume at a BRA after the callee returns. */
static inline bool gr_us_direct_glyph_return_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(entry_sp-1u) ||
    !b || !b->bound || b->mpr[5]!=0x71u ||
    !(entry_sp==0xd9u?collision_glyph_direct_frame(b,false,0xd6u):
      entry_sp==0xdfu?(gr_outer(b,false) || gr_second_renderer_outer(b,false)):entry_sp==0xddu && gr_cont_outer(b,false)) ||
    !gr_return_code(b,false) || !gr_glyph_hash(b,0xa319u,39u,0xb896d208u) ||
    !gr_code(b,0xa340u,(const uint8_t[]){0x80,0xf2},2) ||
    (cpu->pc!=0xa32cu && cpu->pc!=0xa340u)) return false;
 cpu->pc=0xa334u; *cycles=4; return true;
}

/* The enclosing owner must validate the live glyph caller frame. glyph_sp
 * is the SP on entry to $A110/$A120, before its PHA and nested JSR. */
static inline bool collision_glyph_address_frame(TheronV1SceneColdMappedBus *b,
 bool jp,uint8_t glyph_sp)
{
 /* The live second display's optional glyph calls this address body
  * through $A11B. Its saved A and enclosing wrapper remain on stack. */
 if(!jp && glyph_sp==0xd6u && gr_nested_glyph_frame(b,false,0xd9u) &&
    gr_word(b,0x21d4u,0xa11du) && gr_word(b,0x21d7u,0xa331u) &&
    gr_word(b,0x21dau,0x5e7au) &&
    gr_code(b,0xa11bu,(const uint8_t[]){0x20,0x91,0xa2},3) &&
    gr_code(b,0xa32eu,(const uint8_t[]){0x5a,0x20,0x10,0xa1},4) &&
    gr_return_code(b,false)) return true;

 if(!jp && glyph_sp==0xd8u && gr_us_display_live_outer(b) &&
    b->mpr[5]==0x71u && gr_word(b,0x21d6,0xa11d) &&
    gr_word(b,0x21d9,0xa331) && gr_word(b,0x21dc,0x5e7a) &&
    gr_word(b,0x2001,0xd1d0) && gr_word(b,0x2003,0x5e63) &&
    gr_code(b,0xa11b,(const uint8_t[]){0x20,0x91,0xa2},3) &&
    gr_code(b,0xa32e,(const uint8_t[]){0x5a,0x20,0x10,0xa1},4) &&
    gr_return_code(b,false)) return true;

 /* The selected slot calls the same address body directly after its
  * two mapper calls. MPR4 and MPR5 are saved below this JSR. */
 if(glyph_sp==0xecu) {
  uint8_t m4,m5;
  return sc_frame(b,jp) && sc_region(b,jp) && b->mpr[5]==0x71u &&
   sc_word(b,0xedu,jp?0x5e0eu:0x5e1au) &&
   dc_r(b,0x21efu,&m4) && m4>=0x68u && m4<=0x87u &&
   dc_r(b,0x21f0u,&m5) && m5>=0x68u && m5<=0x87u &&
   gr_code(b,jp?0x5e0cu:0x5e18u,
    (const uint8_t[]){0x20,jp?0x18:0x99,jp?0xa4:0xa2},3);
 }
 if(jp && glyph_sp==0xd8u && gr_nested_glyph_outer(b,true,0xdbu) &&
    b->mpr[5]==0x71 && gr_word(b,0x21dcu,0x5e54u) &&
    gr_word(b,0x2003u,0x5e3du) && gr_return_code(b,true)) {
  bool nested=gr_word(b,0x21d5u,0xa12eu) && gr_word(b,0x21d9u,0xa4aau) &&
   gr_code(b,0xa12cu,(const uint8_t[]){0x20,0x15,0xa4},3) &&
   gr_code(b,0xa4a7u,(const uint8_t[]){0x5a,0x20,0x20,0xa1},4);
  bool direct=gr_word(b,0x21d9u,0xa4b8u) &&
   gr_code(b,0xa4b5u,(const uint8_t[]){0x5a,0x20,0x15,0xa4},4);
  if(nested || direct) return true;
 }
 if(collision_glyph_direct_frame(b,jp,glyph_sp)) return true;
 /* The US display's second glyph retains the $D1CD caller and
  * the extra $A110 frame, with bank $6C restored after the far call. */
 if(!jp && glyph_sp==0xd6u && b && b->bound &&
    b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x68 &&
    b->mpr[3]>=0x68 && b->mpr[3]<=0x87 && b->mpr[5]==0x71 &&
    b->mpr[6]==0x6c && b->mpr[7]==0 && gr_eq(b,0x4036,0x50) &&
    gr_word(b,0x21d4,0xa11d) && gr_word(b,0x21d7,0xa331) &&
    gr_word(b,0x21da,0x5e7a) && gr_word(b,0x21e2,0xd1cd) &&
    gr_word(b,0x21e4,0x457d) && (gr_word(b,0x21e6,0xd15c) || gr_word(b,0x21e6,0xd184) ||
    gr_word(b,0x21e6,0xd19e)) &&
    gr_word(b,0x21e8,0x457d) && gr_word(b,0x2001,0xd1ea) &&
    gr_word(b,0x2003,0x5e63) &&
    gr_code(b,0xa11b,(const uint8_t[]){0x20,0x91,0xa2},3) &&
    gr_code(b,0xa32e,(const uint8_t[]){0x5a,0x20,0x10,0xa1},4) &&
    gr_return_code(b,false)) {
  static const uint8_t outer[]={0x27,0x46,0x6a,0x43,0xdb,0x7d,0x45,0x6f,
   0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
  if(gr_code(b,0x21ea,outer,sizeof outer)) return true;
 }
 /* A nested $A120 call retains both its own return and the
  * enclosing extra-glyph return above the low-JP wrapper. */
 if(jp && glyph_sp==0xe3u)
  return gr_low_jp_frame(b,false) && b->mpr[5]==0x71u &&
   gr_word(b,0x21e0u,0xa12eu) && gr_word(b,0x21e4u,0xa4aau) &&
   gr_word(b,0x21e7u,0x5e54u) &&
   gr_code(b,0xa12cu,(const uint8_t[]){0x20,0x15,0xa4},3) &&
   gr_code(b,0xa4a7u,(const uint8_t[]){0x5a,0x20,0x20,0xa1},4) &&
   gr_return_code(b,true);

 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[5]!=0x71 || b->mpr[6]!=0x6b ||
    b->mpr[7]!=0 || (glyph_sp!=0xdcu && glyph_sp!=0xdfu && glyph_sp!=0xddu && glyph_sp!=0xd6u))
  return false;
 uint16_t at=(uint16_t)(0x2100u|(uint8_t)(glyph_sp-2u));
 uint8_t lo,hi;
 return gr_word(b,at,jp?0xa12eu:0xa11du) &&
  gr_code(b,jp?0xa12cu:0xa11bu,(const uint8_t[]){0x20,jp?0x15:0x91,jp?0xa4:0xa2},3) &&
  theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(glyph_sp+1u)),&lo) &&
  theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(glyph_sp+2u)),&hi) &&
  gr_code(b,(uint16_t)((lo|((unsigned)hi<<8))-2u),
          (const uint8_t[]){0x20,jp?0x20:0x10,0xa1},3);
}

/* Execute the selected glyph address calculation. The JSR to $5DE6/$5DE8
 * and the small arithmetic helper are real stack operations. The enclosing
 * owner handles the mapper's far gateway and routes its return here. */
static inline bool theron_v1_collision_glyph_address_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,
 bool jp,uint8_t glyph_sp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !collision_glyph_address_frame(b,jp,glyph_sp) ||
    !gr_glyph_hash(b,jp?0xa415:0xa291,jp?104u:109u,
                   jp?0xf9f8a5a9u:0xa3867e41u) ||
    !gr_glyph_hash(b,jp?0xa407:0xa283,14,0x5adb6e1au)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 bool direct=glyph_sp==0xecu || collision_glyph_direct_frame(b,jp,glyph_sp) ||
  (jp && glyph_sp==0xd8u && gr_word(b,0x21d9u,0xa4b8u));
 uint8_t sp=direct?glyph_sp:(uint8_t)(glyph_sp-((jp && glyph_sp==0xd8u)?4u:3u));
 uint16_t helper=jp?0xa407:0xa283;
 if(c.pc>=helper && c.pc<helper+14u) {
  unsigned d=c.pc-helper;
  if(c.sp!=(uint8_t)(sp-2u) ||
     !gr_word(b,(uint16_t)(0x2100u|(uint8_t)(sp-1u)),jp?0xa464:0xa2e7)) return false;
  switch(d) {
  case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 1: case 7:
   if(!theron_v1_scene_cold_bus_read(b,d==1?0x2097:0x2098,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 3: case 9:
   if(!theron_v1_scene_cold_bus_read(b,d==3?0x2093:0x2094,&v)) return false;
   gr_adc(&c,v); c.pc+=2; n=4; break;
  case 5: case 11:
   if(!theron_v1_scene_cold_bus_write(b,d==5?0x2093:0x2094,c.a)) return false;
   c.pc+=2; n=4; break;
  case 13:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else {
  if(c.sp!=sp) return false;
  if(c.pc==(jp?0xa415u:0xa291u)) {
   if(!gr_jsr(b,&c,jp?0x5de6u:0x5de8u)) return false;
   n=7;
  } else if(!jp && c.pc==0xa294u) {
   c.a=0x46; gr_nz(&c,c.a); c.pc+=2; n=2;
  } else if(!jp && c.pc==0xa296u) {
   if(!theron_v1_scene_cold_bus_write(b,0x2934,c.a)) return false;
   c.pc+=3; n=5;
  } else if(c.pc==(jp?0xa418u:0xa299u)) {
   if(!theron_v1_scene_cold_bus_read(b,0x2873,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=3; n=5;
  } else if(c.pc==(jp?0xa41bu:0xa29cu)) {
   if(!theron_v1_scene_cold_bus_write(b,0x209d,c.a)) return false;
   c.pc+=2; n=4;
  } else if(jp && c.pc==0xa41du) {
   if(!theron_v1_scene_cold_bus_write(b,0x209e,0)) return false;
   ++c.pc; ++c.pc; n=4;
  } else if(!jp && c.pc==0xa29eu) {
   c.a=0x12; gr_nz(&c,c.a); c.pc+=2; n=2;
  } else if(!jp && c.pc==0xa2a0u) {
   if(!theron_v1_scene_cold_bus_write(b,0x209e,c.a)) return false;
   c.pc+=2; n=4;
  } else {
   uint16_t u=(uint16_t)(c.pc-(jp?0x17du:0u));
   switch(u) {
   case 0xa2a2:
    if(!theron_v1_scene_cold_bus_read(b,0x2007,&c.a)) return false;
    gr_nz(&c,c.a); c.pc+=2; n=4; break;
   case 0xa2a4: case 0xa2a5: case 0xa2a6:
   case 0xa2cf: case 0xa2d2: case 0xa2d5: case 0xa2d8:
    gr_shift(&c,false); ++c.pc; n=2; break;
   case 0xa2a7: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
   case 0xa2a8: case 0xa2ad: case 0xa2ca: {
    uint16_t addr=(uint16_t)((jp?0x4842u:0x4848u)+c.x+
       (u==0xa2a8?2u:u==0xa2ad?3u:0u));
    if(!theron_v1_scene_cold_bus_read(b,addr,&c.a)) return false;
    gr_nz(&c,c.a); c.pc+=3; n=5; break;
   }
   case 0xa2ab: case 0xa2b0: case 0xa2be: case 0xa2c4:
   case 0xa2c8: case 0xa2db: case 0xa2ef: case 0xa2f5: case 0xa2f9: {
    uint8_t z=u==0xa2ab?0x93:u==0xa2b0?0x94:u==0xa2be?0x93:
      u==0xa2c4?0x94:u==0xa2c8?0x9f:u==0xa2db?0x97:
      u==0xa2ef?0x9d:u==0xa2f5?0x9e:0xa0;
    if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|z),c.a)) return false;
    c.pc+=2; n=4; break;
   }
   case 0xa2b2: case 0xa2c0: case 0xa2dd: case 0xa2eb: case 0xa2f1:
    v=u==0xa2b2||u==0xa2eb?0x9d:u==0xa2c0?0x97:0x9e;
    if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|v),&c.a)) return false;
    gr_nz(&c,c.a); c.pc+=2; n=4; break;
   case 0xa2b4: case 0xa2ed: case 0xa2f3:
    c.a&=u==0xa2b4?0xf8u:7u; gr_nz(&c,c.a); c.pc+=2; n=2; break;
   case 0xa2b6: case 0xa2cd:
    if(!theron_v1_scene_cold_bus_write(b,u==0xa2b6?0x2097:0x2098,0)) return false;
    c.pc+=2; n=4; break;
   case 0xa2b8: gr_shift(&c,false); ++c.pc; n=2; break;
   case 0xa2b9: case 0xa2d0: case 0xa2d3: case 0xa2d6: case 0xa2d9: {
    uint16_t addr=u==0xa2b9?0x2097:0x2098;
    if(!theron_v1_scene_cold_bus_read(b,addr,&v)) return false;
    uint8_t r=(uint8_t)((v<<1)|(c.p&1u));
    if(!theron_v1_scene_cold_bus_write(b,addr,r)) return false;
    c.p=(uint8_t)((c.p&~1u)|(v>>7)); gr_nz(&c,r); c.pc+=2; n=6; break;
   }
   case 0xa2bb: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
   case 0xa2bc: case 0xa2c2:
    if(!theron_v1_scene_cold_bus_read(b,u==0xa2bc?0x2093:0x2094,&v)) return false;
    gr_adc(&c,v); c.pc+=2; n=4; break;
   case 0xa2c6: c.a=0x35; gr_nz(&c,c.a); c.pc+=2; n=2; break;
   case 0xa2df: case 0xa2e0: case 0xa2e1:
    gr_shift(&c,true); ++c.pc; n=2; break;
   case 0xa2e2: c.pc+=(c.p&2u)?9u:2u; n=(c.p&2u)?4u:2u; break;
   case 0xa2e4: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
   case 0xa2e5:
    if(!gr_jsr(b,&c,helper)) return false;
    n=7; break;
   case 0xa2e8: --c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
   case 0xa2e9: c.pc=(uint16_t)(c.pc+((c.p&2u)?2:-4)); n=(c.p&2u)?2u:4u; break;
   case 0xa2f7: c.a=6; gr_nz(&c,c.a); c.pc+=2; n=2; break;
   case 0xa2fb:
    if(!theron_v1_scene_cold_bus_write(b,0x20a3,0)) return false;
    c.pc+=2; n=4; break;
   case 0xa2fd:
    if(jp) { c.y=3; gr_nz(&c,c.y); c.pc+=2; n=2; break; }
    /* US RTS; the JP variant has LDY #3 before its RTS. */
    /* fall through */
   case 0xa2ff:
    if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
    uint16_t raw=(uint16_t)(lo|((unsigned)hi<<8));
    if(raw!=(glyph_sp==0xecu?(jp?0x5e0eu:0x5e1au):
             ((jp && (glyph_sp==0xe5u || glyph_sp==0xd4u)) || (!jp && glyph_sp==0xe6u))?
               (jp?0xa12eu:0xa11du):direct?0xa4b8u:jp?0xa12eu:0xa11du) &&
       !(!jp && direct && glyph_sp!=0xecu && (raw==0xa32bu || raw==0xa33fu))) return false;
    c.pc=(uint16_t)(raw+1u); n=7; break;
   default: return false;
   }
  }
 }
 *cpu=c; *cycles=n; return n!=0;
}

/* $5DE6/$5DE8 is called by the address calculation. Its far gateway
 * remains a distinct owner. Resume at $5DEE/$5DF0 only after that gateway
 * has restored the original bank and stack. */
static inline bool collision_glyph_mapper_frame(
 TheronV1SceneColdMappedBus *b,bool jp,uint8_t glyph_sp)
{
 return collision_glyph_address_frame(b,jp,glyph_sp) &&
  gr_word(b,(uint16_t)(0x2100u|(uint8_t)(glyph_sp-
   (collision_glyph_direct_frame(b,jp,glyph_sp)?1u:
    (jp && (glyph_sp==0xe3u || glyph_sp==0xd8u))?5u:4u))),jp?0xa417u:0xa293u) &&
  gr_code(b,jp?0x5de6u:0x5de8u,
    (const uint8_t[]){0x9c,0x73,0x28,0x20,jp?0xdd:0xe3,0x45,
                      jp?0x2c:0x67,0xba},8) &&
  (jp ? gr_code(b,0x5deeu,(const uint8_t[]){0x60},1) :
   gr_code(b,0x5df0u,(const uint8_t[]){0x73,0x32,0x29,0x31,0x29,0x03,0x00,
                                     0x9c,0x34,0x29,0x60},11));
}
static inline bool theron_v1_collision_glyph_mapper_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,
 bool jp,uint8_t glyph_sp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    cpu->sp!=(uint8_t)(glyph_sp-(collision_glyph_direct_frame(b,jp,glyph_sp)?2u:
     (jp && (glyph_sp==0xe3u || glyph_sp==0xd8u))?6u:5u)) ||
    !collision_glyph_mapper_frame(b,jp,glyph_sp)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 uint16_t base=jp?0x5de6u:0x5de8u;
 if(c.pc==base) {
  if(!theron_v1_scene_cold_bus_write(b,0x2873,0)) return false;
  c.pc+=3; n=5;
 } else if(c.pc==base+3u) {
  if(!gr_jsr(b,&c,jp?0x45ddu:0x45e3u)) return false;
  n=7;
 } else if(!jp && c.pc==0x5df7u) {
  if(!theron_v1_scene_cold_bus_write(b,0x2934,0)) return false;
  c.pc+=3; n=5;
 } else if(c.pc==(jp?0x5deeu:0x5dfau)) {
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
     (uint16_t)(lo|((unsigned)hi<<8))!=(jp?0xa417u:0xa293u)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
 } else return false;
 *cpu=c; *cycles=n; return true;
}
static inline bool theron_v1_collision_glyph_mapper_transfer_begin(
 TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *cpu,uint8_t glyph_sp,unsigned ratio)
{
 if(!t || t->active || !cpu || cpu->pc!=0x5df0u ||
    cpu->sp!=(uint8_t)(glyph_sp-(collision_glyph_direct_frame(b,false,glyph_sp)?2u:5u)) || (cpu->p&0x28u) ||
    (ratio!=3 && ratio!=12) || !collision_glyph_mapper_frame(b,false,glyph_sp))
  return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2932,.dst=0x2931,.mode=3,.len=3,
                             .ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}

/* After the low-list mapper's far call, the US path performs a three-byte
 * overlapping TII, clears the fourth byte, and returns to the address body. */
static inline bool theron_v1_startup_low_us_collision_tii(
 TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || c->pc!=0x5df0u || c->sp!=0xe1u ||
    (c->p&0x28u) || (ratio!=3u && ratio!=12u) ||
    !collision_glyph_mapper_frame(b,false,0xe3u)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2932,.dst=0x2931,.mode=3,
                             .len=3,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool theron_v1_startup_low_us_collision_resume(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xe1u ||
    !collision_glyph_mapper_frame(b,false,0xe3u)) return false;
 TheronV1ColdCpu c=*cpu; uint8_t lo,hi; unsigned n;
 if(c.pc==0x5df7u) {
  if(!theron_v1_scene_cold_bus_write(b,0x2934,0)) return false;
  c.pc=0x5dfau; n=5;
 } else if(c.pc==0x5dfau) {
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) || (lo|((unsigned)hi<<8))!=0xa293u)
   return false;
  c.pc=0xa294u; n=7;
 } else return false;
 *cpu=c; *cycles=n; return true;
}
#endif
