#ifndef THERON_V1_STARTUP_LOW_JP_SCENE_BITMAP_H
#define THERON_V1_STARTUP_LOW_JP_SCENE_BITMAP_H
#include "theron_v1_startup_low_jp_post.h"
#include "theron_v1_selected_pixel.h"
#include "theron_v1_selected_bitmap_mask.h"
#include "theron_v1_selected_bitmap_tail.h"
#include "theron_v1_selected_bitmap_mask.h"
#include "theron_v1_selected_bitmap_tail.h"

/* Both BSRs call the same bitmap setup. The second return is valid
 * only when its adjacent coordinate loads and BSR still match the source. */
static inline bool gr_low_jp_scene_threshold_outer(TheronV1SceneColdMappedBus *b)
{
 if(gr_word(b,0x21e4u,0x4b6eu)) return true;
 return gr_word(b,0x21e4u,0x4b7eu) &&
  gr_code(b,0x4b6fu,(const uint8_t[]){0xbd,0xb7,0x29,0x85,0x8a,
   0xbd,0xbb,0x29,0x85,0x8b,0xa0,0x5e,0xa9,0x0d,0x44,0x22,0x20,0xbf,0x43,
   0x20,0xa8,0x48},22);
}
/* The scene reaches the same direct $4B56 call as the low draw. The
 * $4B58 return and $4621 trampoline remain live on the hardware stack.
 * The inline helper consumes the JSR return and resumes at $B92A. */
static inline bool gr_low_jp_scene_bitmap_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 return c && gr_low_jp_draw_bitmap_frame(b,c);
}
static inline bool gr_low_jp_scene_bitmap_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 return gr_low_jp_scene_bitmap_frame(b,c) &&
     gr_low_jp_draw_bitmap_tii(t,b,c,ratio);
}
static inline bool gr_low_jp_scene_bitmap_call(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *c,unsigned *cycles)
{
 return gr_low_jp_scene_bitmap_frame(b,c) &&
     gr_low_jp_draw_bitmap_call(b,c,cycles);
}
/* At $5981 the JSR return occupies two bytes below the $4B58
 * return. Subsequent pops consume both words. The helper is identical
 * to the direct low-draw path and preserves its instruction flags. */
static inline bool gr_low_jp_scene_bitmap_inline_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 if(!c || !gr_low_jp_draw_inline_frame(b,c)) return false;
 return true;
}
static inline bool gr_low_jp_scene_bitmap_inline_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *cycles)
{
 return gr_low_jp_scene_bitmap_inline_frame(b,c) &&
     gr_low_jp_draw_inline_step(b,c,cycles);
}
static inline bool gr_low_jp_scene_bitmap_b92a_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && gr_low_jp_draw_b92a_frame(b,c) &&
     gr_low_jp_draw_direct_word(b,0x2001u);
}
static inline bool gr_low_jp_scene_bitmap_b92a_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *cycles)
{
 return gr_low_jp_scene_bitmap_b92a_frame(b,c) &&
     gr_low_jp_draw_b92a_step(b,c,cycles);
}

/* $B943 calls the rectangle helper at $B8C3. Its $B945 return
 * sits below the same direct $4B58 caller established by the inline
 * descriptor. The helper returns to the bitmap row prefix. */
static inline bool gr_low_jp_scene_bitmap_rect_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && gr_low_jp_draw_rect_frame(b,c) &&
     gr_low_jp_draw_direct_word(b,0x2001u);
}
static inline bool gr_low_jp_scene_bitmap_rect_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *cycles)
{
 return gr_low_jp_scene_bitmap_rect_frame(b,c) &&
     gr_low_jp_draw_rect_step(b,c,cycles);
}
static inline bool gr_low_jp_scene_bitmap_empty_tii(
 TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,unsigned ratio)
{
 return gr_low_jp_scene_bitmap_rect_frame(b,c) &&
     gr_low_jp_draw_empty_tii(t,b,c,ratio);
}
static inline bool gr_low_jp_scene_bitmap_row_prefix_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return gr_low_jp_draw_row_prefix_frame(b,c) &&
     gr_low_jp_draw_direct_word(b,0x2001u);
}
static inline bool gr_low_jp_scene_bitmap_row_prefix_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *cycles)
{
 return gr_low_jp_scene_bitmap_row_prefix_frame(b,c) &&
     gr_low_jp_draw_row_prefix_step(b,c,cycles);
}

/* The bitmap row calls $B8A9 with the $B8F4 or $B908 return below
 * the $B947 row return. This scene entered through the direct $4B58
 * caller, so the stack positions match the direct bitmap path. */
static inline bool gr_low_jp_scene_bitmap_row_loop_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return gr_low_jp_draw_row_loop_frame(b,c) &&
     gr_low_jp_draw_direct_word(b,0x2001u);
}
static inline bool gr_low_jp_scene_bitmap_row_loop_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *cycles)
{
 return gr_low_jp_scene_bitmap_row_loop_frame(b,c) &&
     gr_low_jp_draw_row_loop_step(b,c,cycles);
}
static inline bool gr_low_jp_scene_bitmap_row_tii(
 TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,unsigned ratio)
{
 return gr_low_jp_scene_bitmap_row_loop_frame(b,c) &&
     gr_low_jp_draw_row_tii(t,b,c,ratio);
}
static inline bool gr_low_jp_scene_bitmap_row_return_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return gr_low_jp_draw_row_return_frame(b,c) &&
     gr_low_jp_draw_direct_word(b,0x2001u);
}
static inline bool gr_low_jp_scene_bitmap_row_return_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *cycles)
{
 return gr_low_jp_scene_bitmap_row_return_frame(b,c) &&
     gr_low_jp_draw_row_return_step(b,c,cycles);
}

/* $B952 copies the two row-address bytes before the $B959 pixel
 * writer call. The direct caller retains $4B58 and SP $E2. The timed
 * transfer advances PC to $B959 only when its byte budget completes. */
static inline bool gr_low_jp_scene_bitmap_row_return_tii(
 TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,unsigned ratio)
{
 return gr_low_jp_scene_bitmap_row_return_frame(b,c) &&
     gr_low_jp_draw_row_return_tii(t,b,c,ratio);
}

/* $B959 pushes $B95A before entering the source-qualified pixel writer.
 * The direct scene path has the same stack shape as the direct low draw.
 * The pixel owner validates both the retained return and the source bytes. */
static inline bool gr_low_jp_scene_bitmap_pixel_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return b && c && c->pc>=0xb9a1u && c->pc<=0xba49u &&
     theron_v1_selected_pixel_low_jp_draw_shift(b)>=3u &&
     ((c->pc<=0xb9ccu && c->sp==0xe0u+gr_low_jp_draw_direct_shift(b)) ||
      (c->pc>=0xba05u && c->sp==0xdeu+gr_low_jp_draw_direct_shift(b)));
}
static inline bool gr_low_jp_scene_bitmap_pixel_step(
 const TheronV1SelectedPixelSource *s,TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *c,unsigned *cycles)
{
 return s && s->jp && gr_low_jp_scene_bitmap_pixel_frame(b,c) &&
     theron_v1_selected_pixel_step(s,b,c,cycles);
}
static inline bool gr_low_jp_scene_bitmap_pixel_transfer(
 TheronV1NativeLoadedTia *t,const TheronV1SelectedPixelSource *s,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 return s && s->jp && gr_low_jp_scene_bitmap_pixel_frame(b,c) &&
     theron_v1_selected_pixel_transfer_begin(t,s,b,c,ratio);
}

/* After the pixel writer returns, $B9CD reads the bit mask and
 * $B9F3/$B9FC perform timed transfers. The direct scene retains the
 * $4B58 caller and has SP $E0 throughout this mask path. */
static inline bool gr_low_jp_scene_bitmap_mask_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return b && c && c->pc>=0xb9cdu && c->pc<=0xba04u &&
     c->sp==0xe0u+gr_low_jp_draw_direct_shift(b) && theron_v1_selected_pixel_low_jp_draw_shift(b)>=3u;
}
static inline bool gr_low_jp_scene_bitmap_mask_step(
 const TheronV1SelectedBitmapSource *s,TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *c,unsigned *cycles)
{
 return s && s->jp && gr_low_jp_scene_bitmap_mask_frame(b,c) &&
     theron_v1_selected_bitmap_mask_step(s,b,c,cycles);
}
static inline bool gr_low_jp_scene_bitmap_mask_transfer(
 const TheronV1SelectedBitmapSource *s,TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 return s && s->jp && gr_low_jp_scene_bitmap_mask_frame(b,c) &&
     theron_v1_selected_bitmap_transfer_begin(s,t,b,c,ratio);
}
static inline bool gr_low_jp_scene_bitmap_tail_frame(
 const TheronV1SelectedBitmapSource *,TheronV1SceneColdMappedBus *,
 const TheronV1ColdCpu *);
static inline bool gr_low_jp_scene_bitmap_tail_step(
 const TheronV1SelectedRectAddressSource *r,const TheronV1SelectedBitmapSource *s,
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *cycles)
{
 return gr_low_jp_scene_bitmap_tail_frame(s,b,c) &&
     theron_v1_selected_bitmap_tail_step(r,s,b,c,cycles);
}

/* After the mask path returns to $B95B, the direct scene has SP $E2.
 * The selected tail validates the instruction window and stack in its
 * own step. Its ownership predicate also covers the row continuation. */
static inline bool gr_low_jp_scene_bitmap_tail_frame(
 const TheronV1SelectedBitmapSource *s,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 if (!s || !s->jp || !b || !c) return false;
 if (theron_v1_selected_pixel_low_jp_draw_shift(b)>=3u)
     return theron_v1_selected_bitmap_tail_owns(s,b,c);
 /* $59B1 restores $01. At $59B3 the caller pointer is no longer
  * present, and the saved jump target in $03/$04 identifies this
  * direct $4B58 caller as $4B5E. The tail owner checks the retained
  * trampoline, source bytes and exact stack state. */
 return c->pc>=0x59b3u && c->pc<=0x59b6u &&
     (gr_word(b,0x2003u,0x4b5eu) ||
      (gr_word(b,0x2003u,0x4b8au) && gr_code(b,0x4b82u,(const uint8_t[]){0x20,0xa8,0x48},3))) &&
     theron_v1_selected_bitmap_tail_owns(s,b,c);
}


/* $4B5E resumes after the direct bitmap restores $01/$02. PLX
 * consumes the saved index above the $4621 trampoline. */
static inline bool gr_low_jp_scene_bitmap_resume_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0xfa,0xbd,0xaf,0x29,0x85,0x8a,
  0xbd,0xb3,0x29,0x85,0x8b,0xa0,0x46,0xa9,0x07,0x44,0x32};
 if(!b || !c || (c->p&0x28u) || b->mpr[3]!=0x6du ||
    b->mpr[5]!=0x70u || b->mpr[6]!=0x69u ||
    !gr_low_jp_scene_caller_root(b) ||
    !gr_code(b,0x4b5eu,code,sizeof code) ||
    !gr_word(b,0x2003u,0x4b5eu)) return false;
 switch(c->pc) {
 case 0x4b5e: return c->sp==0xe4u;
 case 0x4b5f: case 0x4b62: case 0x4b64: case 0x4b67:
 case 0x4b69: case 0x4b6b: case 0x4b6d: return c->sp==0xe5u;
 default: return false;
 }
}
static inline bool gr_low_jp_scene_bitmap_resume_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_scene_bitmap_resume_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0x4b5e:
  if(!gr_pop(b,&c,&c.x)) return false;
  gr_nz(&c,c.x); ++c.pc; n=4; break;
 case 0x4b5f: case 0x4b64:
  if(!lus_r(b,(uint16_t)((c.pc==0x4b5fu?0x29afu:0x29b3u)+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4b62: case 0x4b67:
  if(!lus_w(b,c.pc==0x4b62u?0x208au:0x208bu,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x4b69: c.y=0x46; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0x4b6b: c.a=7; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4b6d:
  if(!gr_push(b,&c,0x4bu) || !gr_push(b,&c,0x6eu)) return false;
  c.pc=0x4ba1u; n=8; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* $4BA1 saves X, then patches the row drawing operands in the
 * $4BF8/$4Cxx code. The scene's $4B6E BSR return remains on the stack. */
static inline bool gr_low_jp_scene_bitmap_setup_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0xda,0x8d,0xf8,0x4b,0x8c,0xfa,0x4b,
  0x8c,0x37,0x4c,0x98,0x18,0x69,0x08,0x8d,0x02,0x4c,0xc8,0xc8,
  0x8c,0x1b,0x4c,0x8c,0x2f,0x4c,0xa5,0x8b,0x69,0x04,0xc9,0x0c,
  0x90,0x06,0xa9,0xff,0x85,0x8a,0xa9,0x0b};
 if(!b || !c || (c->p&0x28u) || b->mpr[3]!=0x6du ||
    b->mpr[5]!=0x70u || b->mpr[6]!=0x69u ||
    !gr_low_jp_scene_caller_root(b) ||
    !gr_low_jp_scene_threshold_outer(b) ||
    !gr_code(b,0x4ba1u,code,sizeof code)) return false;
 if(c->pc==0x4ba1u) return c->sp==0xe3u;
 if(c->sp!=0xe2u) return false;
 if(c->pc>=0x4bc8u && c->pc<=0x4bdcu)
  return gr_code(b,0x4bc8u,(const uint8_t[]){0x4a,0x66,0x8a,0x4a,
   0x66,0x8a,0x4a,0x66,0x8a,0x4a,0x66,0x8a,0x4a,0x66,0x8a,
   0xa5,0x8a,0xf0,0x5f},19) &&
   (c->pc==0x4bc8u || c->pc==0x4bc9u || c->pc==0x4bcbu ||
    c->pc==0x4bccu || c->pc==0x4bceu || c->pc==0x4bcfu ||
    c->pc==0x4bd1u || c->pc==0x4bd2u || c->pc==0x4bd4u ||
    c->pc==0x4bd5u || c->pc==0x4bd7u || c->pc==0x4bd9u);
 switch(c->pc) {
 case 0x4ba2: case 0x4ba5: case 0x4ba8: case 0x4bab:
 case 0x4bac: case 0x4bad: case 0x4baf: case 0x4bb2:
 case 0x4bb3: case 0x4bb4: case 0x4bb7: case 0x4bba:
 case 0x4bbc: case 0x4bbe: case 0x4bc0: case 0x4bc2:
 case 0x4bc4: case 0x4bc6: return true;
 default: return false;
 }
}
static inline bool gr_low_jp_scene_bitmap_setup_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_scene_bitmap_setup_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0x4bc8: case 0x4bcb: case 0x4bce: case 0x4bd1: case 0x4bd4:
  c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; gr_nz(&c,c.a);
  ++c.pc; n=2; break;
 case 0x4bc9: case 0x4bcc: case 0x4bcf: case 0x4bd2: case 0x4bd5:
  if(!lus_r(b,0x208au,&v)) return false;
  { uint8_t out=(uint8_t)((v>>1)|((c.p&1u)<<7));
    c.p=(uint8_t)((c.p&~1u)|(v&1u)); gr_nz(&c,out);
    if(!lus_w(b,0x208au,out)) return false; }
  c.pc+=2; n=6; break;
 case 0x4bd7: if(!lus_r(b,0x208au,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0x4bd9: c.pc+=(c.p&2u)?0x61u:2u; n=(c.p&2u)?4:2; break;
 case 0x4ba1: if(!gr_push(b,&c,c.x)) return false; ++c.pc; n=3; break;
 case 0x4ba2: case 0x4ba5: case 0x4ba8: case 0x4bb4: case 0x4bb7:
  if(!lus_w(b,c.pc==0x4ba2u?0x4bf8u:c.pc==0x4ba5u?0x4bfau:
      c.pc==0x4ba8u?0x4c37u:c.pc==0x4bb4u?0x4c1bu:0x4c2fu,
      c.pc==0x4ba2u?c.a:c.y)) return false;
  c.pc+=3; n=5; break;
 case 0x4bab: c.a=c.y; gr_nz(&c,c.a); ++c.pc; n=2; break;
 case 0x4bac: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x4bad: gr_adc(&c,8u); c.pc+=2; n=2; break;
 case 0x4baf: if(!lus_w(b,0x4c02u,c.a)) return false; c.pc+=3; n=5; break;
 case 0x4bb2: case 0x4bb3: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0x4bba: if(!lus_r(b,0x208bu,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0x4bbc: gr_adc(&c,4u); c.pc+=2; n=2; break;
 case 0x4bbe:
  v=(uint8_t)(c.a-12u);
  c.p=(uint8_t)((c.p&~1u)|(c.a>=12u?1u:0u)); gr_nz(&c,v);
  c.pc+=2; n=2; break;
 case 0x4bc0: c.pc+=(c.p&1u)?2u:8u; n=(c.p&1u)?2u:4u; break;
 case 0x4bc2: case 0x4bc6:
  c.a=c.pc==0x4bc2u?0xffu:0x0bu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4bc4: if(!lus_w(b,0x208au,c.a)) return false; c.pc+=2; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
