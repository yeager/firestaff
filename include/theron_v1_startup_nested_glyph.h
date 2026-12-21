#ifndef THERON_V1_STARTUP_NESTED_GLYPH_H
#define THERON_V1_STARTUP_NESTED_GLYPH_H
#include "theron_v1_startup_ground_cont_renderer.h"
#include "theron_v1_startup_ground_second_renderer.h"
#include "theron_v1_startup_low_jp_tile.h"
#include "theron_v1_startup_low_us_glyph_copy.h"

/* The first display call can retain an additional caller word below its
 * saved mapper registers. The live second glyph has its own stack layout. */
static inline bool gr_us_display_live_outer_bytes(TheronV1SceneColdMappedBus *b,
 const uint8_t *bytes,unsigned n)
{
 for(unsigned i=0;i<n;i++)
  if(!gr_eq(b,(uint16_t)(0x2100u|(uint8_t)(0xe4u+i)),bytes[i])) return false;
 return true;
}
static inline bool gr_us_display_live_outer(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0xcd,0xd1,0x7d,0x45,0x5c,0xd1,0x7d,0x45,
  0x27,0x46,0x6a,0x43,0xdb,0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07};
 static const uint8_t second[]={0x7d,0x45,0x5c,0xd1,0x7d,0x45,0x27,0x46,
  0x6a,0x43,0xdb,0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,
  0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 /* The third selected display uses the same glyph code with
  * $D184/$D19E below the saved $457D return. */
 bool selected=gr_word(b,0x21e4,0x457d) &&
  (gr_word(b,0x21e6,0xd184) || gr_word(b,0x21e6,0xd19e)) &&
  gr_code(b,0x21e8,second+4,sizeof second-4) &&
  gr_code(b,0xd1e8,(const uint8_t[]){0x20,0x60,0x5e},3);
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
  b->mpr[6]==0x6c && b->mpr[7]==0 && gr_eq(b,0x4036,0x50) &&
  (selected || gr_us_display_live_outer_bytes(b,outer,sizeof outer) ||
   gr_code(b,0x21e4,second,sizeof second)) &&
  gr_code(b,0xd1ce,(const uint8_t[]){0x20,0x60,0x5e},3);
}
/* The second selected wrapper shares the first wrapper's entry SP, but
 * has a different inline descriptor and enclosing stack. */
static inline bool gr_nested_glyph_outer(TheronV1SceneColdMappedBus *b,bool jp,
                                          uint8_t sp)
{
 /* The live JP extra glyph retains the outer $DB30 frame. Its
  * wrapper return and saved registers are below the far-call frame. */
 if(jp && sp==0xdbu && b && b->bound) {
  static const uint8_t outer[]={0x77,0x45,0x5c,0xd1,0x77,0x45,0x21,0x46,
   0x6a,0x30,0xdb,0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,
   0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
  if(b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x68 &&
     b->mpr[5]==0x71 && b->mpr[6]==0x6c && b->mpr[7]==0 &&
     gr_eq(b,0x4036,0x4a) && gr_code(b,0x21e4,outer,sizeof outer) &&
     gr_word(b,0x21dc,0x5e54) &&
     gr_code(b,0xa4a7,(const uint8_t[]){0x5a,0x20,0x20,0xa1},4) &&
     gr_code(b,0xa12c,(const uint8_t[]){0x20,0x15,0xa4},3) &&
     gr_return_code(b,true)) return true;
 }
 if(!jp && sp==0xdbu)
  return gr_us_display_live_outer(b);
 /* The second display wrapper retains its own inline caller. */
 if(!jp && sp==0xd9u && b && b->bound && b->mpr[6]==0x6cu &&
    b->mpr[5]==0x71u && gr_eq(b,0x4036,0x50) &&
    gr_word(b,0x21e2,0xd1cdu) && gr_word(b,0x21e4,0x457du) &&
    gr_word(b,0x21e6,0xd15cu) && gr_word(b,0x21e8,0x457du)) {
  static const uint8_t outer[]={0x27,0x46,0x6a,0x43,0xdb,0x7d,0x45,0x6f,
   0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
  if(gr_code(b,0x21ea,outer,sizeof outer)) return true;
 }
 /* The low-US display retains its divide caller below the wrapper.
  * The saved pre-inline pointer at $21E0 is live but varies. */
 if(!jp && sp==0xd9u) {
  static const uint8_t outer[]={0xcd,0xd1,0x7d,0x45,0x5c,0xd1,
   0x7d,0x45,0x27,0x46,0x6a,0x43,0xdb,0x7d,0x45,0x6f,0xce,
   0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
  if(b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
   b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
   b->mpr[6]==0x6c && b->mpr[7]==0 && gr_eq(b,0x4036,0x50) &&
   gr_code(b,0x21e2,outer,sizeof outer)) return true;
 }
 /* A second local BSR in the selected display retains its own
  * $D1CD return and the $D184/$D19E enclosing BSR. */
 if(jp && sp==0xdbu && b && b->bound && b->mpr[0]==0xffu &&
    b->mpr[1]==0xf8u && b->mpr[2]==0x68u && b->mpr[6]==0x6cu &&
    b->mpr[7]==0 && gr_eq(b,0x4036,0x4a) && gr_word(b,0x21e4,0x4577u) &&
    (gr_word(b,0x21e6,0xd184u) || gr_word(b,0x21e6,0xd19eu)) &&
    gr_code(b,0xd1ccu,(const uint8_t[]){0x44,0x17,0x20,0x3a,0x5e},5) &&
    gr_code(b,0xd1e5u,(const uint8_t[]){0x20,0xea,0xd0,0x20,0x3a,0x5e},6)) {
  static const uint8_t direct[]={0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
  static const uint8_t nested[]={0x77,0x45,0x21,0x46,0x6a,0x30,0xdb,
   0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,
   0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
  if(gr_code(b,0x21e8,direct,sizeof direct) ||
     gr_code(b,0x21e8,nested,sizeof nested)) return true;
 }
 /* The US selected rectangle's second glyph retains its local BSR
  * above the enclosing reverse frame. Both source BSR sites are valid. */
 if(!jp && sp==0xd9u && b && b->bound && b->mpr[0]==0xffu &&
    b->mpr[1]==0xf8u && b->mpr[2]==0x68u && b->mpr[3]>=0x68u &&
    b->mpr[3]<=0x87u && b->mpr[5]==0x71u && b->mpr[6]==0x6cu &&
    b->mpr[7]==0 && gr_eq(b,0x4036,0x50) &&
    gr_word(b,0x21e2,0xd1cdu) && gr_word(b,0x21e4,0x457du) &&
    (gr_word(b,0x21e6,0xd184u) || gr_word(b,0x21e6,0xd19eu)) &&
    gr_word(b,0x21e8,0x457du) && gr_word(b,0x21ea,0x4627u) &&
    gr_eq(b,0x21ec,0x6a) && gr_word(b,0x21ed,0xdb43u) &&
    gr_code(b,0x21ef,(const uint8_t[]){0x7d,0x45,0x6f,0xce,0x7d,0x45,
      0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40},17) &&
    gr_code(b,0xd1e8,(const uint8_t[]){0x20,0x60,0x5e},3) &&
    gr_code(b,0xd1a6,(const uint8_t[]){0x20,0x40,0x45,0x02,0x0a,0x0a},6))
  return true;
 if(jp && sp==0xd9u && b && b->bound && b->mpr[0]==0xffu &&
    b->mpr[1]==0xf8u && b->mpr[2]==0x68u && b->mpr[6]==0x6cu &&
    b->mpr[7]==0 && gr_eq(b,0x4036,0x4a) &&
    gr_word(b,0x21e2,0xd1cdu) && gr_word(b,0x21e4,0x4577u) &&
    (gr_word(b,0x21e6,0xd184u) || gr_word(b,0x21e6,0xd19eu)) &&
    gr_code(b,0xd1ccu,(const uint8_t[]){0x44,0x17,0x20,0x3a,0x5e},5) &&
    gr_code(b,0xd1e5u,(const uint8_t[]){0x20,0xea,0xd0,0x20,0x3a,0x5e},6)) {
  static const uint8_t direct[]={0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
  static const uint8_t nested[]={0x77,0x45,0x21,0x46,0x6a,0x30,0xdb,
   0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,
   0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
  if(gr_code(b,0x21e8,direct,sizeof direct) ||
     gr_code(b,0x21e8,nested,sizeof nested)) return true;
 }
 /* The selected display returns directly to $4204 rather than through
  * the deeper $DB30 frame. Its extra-glyph entry uses SP=$D9. */
 /* The second selected wrapper has consumed the $D1D0 return.
  * The earlier $D1CD slot is dead and can be reused by an interrupt. */
 if(jp && sp==0xdbu && gr_word(b,0x21e4,0x4577) &&
    gr_word(b,0x21e6,0xd15c) && gr_word(b,0x21e8,0x4577) &&
    gr_word(b,0x21ea,0x4621) && gr_eq(b,0x21ec,0x6a) &&
    gr_word(b,0x2001,0xd1ea)) {
  static const uint8_t outer[]={0x77,0x45,0x21,0x46,0x6a,0x30,0xdb,
   0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,
   0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
  return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
   b->mpr[2]==0x68 && b->mpr[6]==0x6c && b->mpr[7]==0 &&
   gr_eq(b,0x4036,0x4a) && gr_code(b,0x21e8,outer,sizeof outer) &&
   gr_word(b,0x2001,0xd1ea) &&
   gr_code(b,0xd1e8,(const uint8_t[]){0x20,0x3a,0x5e},3);
 }
 if(jp && sp==0xdbu) {
  static const uint8_t direct[]={0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
  static const uint8_t nested[]={0x77,0x45,0x21,0x46,0x6a,0x30,0xdb,
   0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,
   0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
  return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
   b->mpr[2]==0x68 && b->mpr[6]==0x6c && b->mpr[7]==0 &&
   gr_eq(b,0x4036,0x4a) && gr_word(b,0x21e4,0x4577) &&
   gr_word(b,0x21e6,0xd15c) &&
   (gr_code(b,0x21e8,direct,sizeof direct) || gr_code(b,0x21e8,nested,sizeof nested));
 }
 if(jp && sp==0xd9u) {
  static const uint8_t outer[]={0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
  /* The same selected glyph also runs under the nested $DB30 return.
   * Keep the full extra far frame, including both mapper saves. */
  static const uint8_t nested[]={0x77,0x45,0x21,0x46,0x6a,0x30,0xdb,
   0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,
   0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
  return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
   b->mpr[2]==0x68 && b->mpr[6]==0x6c && b->mpr[7]==0 &&
   gr_eq(b,0x4036,0x4a) && gr_word(b,0x21e2,0xd1cd) &&
   gr_word(b,0x21e4,0x4577) && gr_word(b,0x21e6,0xd15c) &&
   (gr_code(b,0x21e8,outer,sizeof outer) ||
    gr_code(b,0x21e8,nested,sizeof nested));
 }
 return sp==0xe6u ? (jp ? gr_low_jp_frame(b,false) : lus_copy_outer(b)) :
        sp==0xdfu ? (gr_outer(b,jp) || gr_second_renderer_outer(b,jp)) :
        sp==0xddu && gr_cont_outer(b,jp);
}
static inline uint16_t gr_nested_glyph_raw(TheronV1SceneColdMappedBus *b,bool jp,
                                            uint8_t sp)
{
 return sp==0xe6u ? (jp?0xdaa2u:0xdab5u) :
        sp==0xddu ? (jp?0xc847u:0xc855u) :
        gr_second_renderer_outer(b,jp) ? (jp?0xc893u:0xc8a1u) :
                                         (jp?0xc76du:0xc77bu);
}
/* $A110/$A120 saves registers around the optional address calculation.
 * entry_sp is the enclosing extra-glyph entry, before PHY and JSR.
 * The address helper and following TII have separate clocked owners. */
static inline bool gr_nested_glyph_frame(TheronV1SceneColdMappedBus *b,bool jp,
                                         uint8_t entry_sp)
{
 if(entry_sp!=0xdfu && entry_sp!=0xddu && entry_sp!=0xe6u &&
    !(!jp && (entry_sp==0xd9u || entry_sp==0xdbu)) && !(jp && (entry_sp==0xd9u || entry_sp==0xdbu))) return false;
 uint16_t raw=jp?0xa4aau:0xa331u;
 uint16_t w=jp?0x5e3au:0x5e60u;
 if(!b) return false;
 TheronV1SceneColdMappedBus outer=*b;
 if(jp && entry_sp==0xe6u) {
  uint8_t bank,saved;
  if(!theron_v1_scene_cold_bus_read(b,0x2000,&bank) ||
     !theron_v1_scene_cold_bus_read(b,0x21eb,&saved)) return false;
  if(b->mpr[4]==(uint8_t)(bank+12u)) outer.mpr[4]=saved;
 }
 return gr_nested_glyph_outer(&outer,jp,entry_sp) &&
  b->mpr[5]==0x71u &&
  (gr_word(b,(uint16_t)(0x2100u|(uint8_t)(entry_sp-2u)),raw) ||
   (jp && (entry_sp==0xe6u || entry_sp==0xd9u || entry_sp==0xdbu) &&
    gr_word(b,(uint16_t)(0x2100u|(uint8_t)(entry_sp-2u)),0xa4b8u) &&
    gr_code(b,0xa4b6u,(const uint8_t[]){0x20,0x15,0xa4},3))) &&
  gr_word(b,(uint16_t)(0x2100u|(uint8_t)(entry_sp+1u)),w+26u) &&
  (gr_word(b,0x2001u,entry_sp==0xd9u?0xd1eau:entry_sp==0xdbu?0xd1d0u:gr_nested_glyph_raw(b,jp,entry_sp)) ||
   (jp && entry_sp==0xd9u && gr_word(b,0x2001u,0xd1d0u) &&
    gr_word(b,0x21e6,0xd184u)) ||
   (jp && entry_sp==0xd9u && gr_word(b,0x2001u,0xd1d0u) &&
    gr_word(b,0x21e6,0xd19eu)) ||
   (jp && entry_sp==0xd9u && gr_word(b,0x2001u,0xd1d0u) &&
    (gr_word(b,0x21e6,0xd184u) || gr_word(b,0x21e6,0xd19eu))) ||
   (jp && entry_sp==0xdbu && gr_word(b,0x2001u,0xd1eau) &&
    gr_code(b,0xd1e8u,(const uint8_t[]){0x20,0x3a,0x5e},3)) ||
   (!jp && entry_sp==0xdbu && gr_us_display_live_outer(b) &&
    (gr_word(b,0x2001u,0xd1eau) ||
     (gr_word(b,0x2001u,0xd1d0u) &&
      (gr_word(b,0x21e6u,0xd184u) || gr_word(b,0x21e6u,0xd19eu))))) ||
   (!jp && entry_sp==0xe6u && gr_word(b,0x2001u,0xdabcu)) ||
   (jp && entry_sp==0xe6u && gr_word(b,0x2001u,0xdaa9u))) &&
  /* The live bitmap's inline helper replaces $2003 with $DA48.
   * The enclosing $A4AA/$5E54 frame still identifies this caller. */
  (gr_word(b,0x2003u,w+3u) ||
   (jp && entry_sp==0xdbu && gr_word(b,0x21d9u,0xa4aau) &&
    gr_word(b,0x21dcu,0x5e54u) && gr_word(b,0x2003u,0xda48u))) &&
  gr_return_code(b,jp);
}
static inline bool gr_nested_glyph_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,uint8_t entry_sp)
{
 uint16_t base=jp?0xa120u:0xa110u;
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !gr_nested_glyph_frame(b,jp,entry_sp) ||
    !gr_glyph_hash(b,base,jp?22u:20u,jp?0x36254607u:0x1764d943u))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned d=(uint16_t)(c.pc-base),n=0;
 unsigned extra=jp?(d==0?0u:d==1?1u:d<=15?2u:d==16?1u:0u):
                    (d==0?0u:d<=14?1u:0u);
 if(c.sp!=(uint8_t)(entry_sp-3u-extra)) return false;
 switch(d) {
 case 0:
  if(jp) {if(!gr_push(b,&c,c.x)) return false; ++c.pc; n=3; break;}
  /* fall through */
 case 1:
  if(d==1u && !jp) goto decode;
  if(!gr_push(b,&c,c.a)) return false;
  ++c.pc; n=3; break;
 case 2: case 4: case 6: case 8: case 10: case 12:
  /* Decode only the instruction offsets shared by the two layouts. */
  goto decode;
 default: goto decode;
 }
 goto done;
decode:
 if(d==(jp?2u:1u) || d==(jp?8u:7u)) {
  if(!theron_v1_scene_cold_bus_read(b,d==(jp?2u:1u)?0x2007u:0x209fu,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4;
 } else if(d==(jp?4u:3u)) {
  c.p=(uint8_t)((c.p&~1u)|(c.a>=11u?1u:0u)); gr_nz(&c,(uint8_t)(c.a-11u));
  c.pc+=2; n=2;
 } else if(d==(jp?6u:5u) || d==(jp?10u:9u)) {
  c.pc=!(c.p&2u)?(uint16_t)(base+(jp?15u:14u)):(uint16_t)(c.pc+2u);
  n=!(c.p&2u)?4u:2u;
 } else if(d==(jp?12u:11u)) {
  if(!gr_jsr(b,&c,jp?0xa415u:0xa291u)) return false;
  n=7;
 } else if(d==(jp?15u:14u)) {
  if(!gr_pop(b,&c,&c.a)) return false;
  gr_nz(&c,c.a); ++c.pc; n=4;
 } else if(jp && d==16u) {
  if(!gr_pop(b,&c,&c.x)) return false;
  gr_nz(&c,c.x); ++c.pc; n=4;
 } else if(d==(jp?17u:15u)) {
  if(!theron_v1_scene_cold_bus_read(b,0x20a0u,&c.y)) return false;
  gr_nz(&c,c.y); c.pc+=2; n=4;
 } else if(d==(jp?19u:17u)) {
  if(!theron_v1_scene_cold_bus_write(b,0x20a4u,c.y)) return false;
  c.pc+=2; n=4;
 } else return false;
done:
 *cpu=c; *cycles=n; return true;
}
/* The nested glyph copies two bytes in main RAM. The block instruction
 * remains interrupt-atomic while the shared device clock advances. */
static inline bool gr_nested_glyph_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,
 uint8_t entry_sp,unsigned ratio)
{
 uint16_t pc=jp?0xa135u:0xa123u;
 const uint8_t code[]={0x73,0x93,0x20,0x95,0x20,0x02,0x00,
                       0xa0,0x07,0x84,0xa1,0xa0,0xfe,0x84,0xa2};
 if(!t || t->active || !c || (c->p&0x28u) || c->pc!=pc ||
    c->sp!=(uint8_t)(entry_sp-3u) || (ratio!=3u && ratio!=12u) ||
    !gr_nested_glyph_frame(b,jp,entry_sp) || !gr_code(b,pc,code,sizeof code))
  return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2093,.dst=0x2095,.mode=3,
                             .len=2,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
/* Resume after the timed copy through the two zero-page stores. */
static inline bool gr_nested_glyph_tail_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,uint8_t entry_sp)
{
 uint16_t pc=jp?0xa13cu:0xa12au;
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    cpu->sp!=(uint8_t)(entry_sp-3u) || !gr_nested_glyph_frame(b,jp,entry_sp) ||
    !gr_code(b,pc,(const uint8_t[]){0xa0,0x07,0x84,0xa1,0xa0,0xfe,0x84,0xa2},8))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch((uint16_t)(c.pc-pc)) {
 case 0: case 4: c.y=c.pc==pc?7u:0xfeu; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 2: case 6:
  if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|((c.pc==pc+2u)?0xa1u:0xa2u)),c.y))
   return false;
  c.pc+=2; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
