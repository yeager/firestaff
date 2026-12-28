#ifndef THERON_V1_STARTUP_LOW_JP_SCENE_BITMAP_H
#define THERON_V1_STARTUP_LOW_JP_SCENE_BITMAP_H
#include "theron_v1_startup_low_jp_post.h"
#include "theron_v1_selected_pixel.h"
#include "theron_v1_selected_bitmap_mask.h"
#include "theron_v1_selected_bitmap_tail.h"
#include "theron_v1_selected_bitmap_mask.h"
#include "theron_v1_selected_bitmap_tail.h"

/* The scene reaches the same direct $4B56 call as the low draw. The
 * $4B58 return and $4621 trampoline remain live on the hardware stack.
 * The inline helper consumes the JSR return and resumes at $B92A. */
static inline bool gr_low_jp_scene_bitmap_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 return c && c->sp==0xe2u && gr_low_jp_draw_bitmap_frame(b,c) &&
     gr_word(b,0x21e3u,0x4b58u);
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
 unsigned off=c->pc-0x5981u;
 int delta=off==0?-2:off==1?-1:off<=14u?0:
    off<=17u?1:off<=20u?2:off==21u?1:0;
 return c->sp==(uint8_t)(0xe2+delta) &&
     (off>14u || gr_word(b,0x21e3u,0x4b58u));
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
 return c && c->sp==0xe2u && gr_low_jp_draw_b92a_frame(b,c) &&
     gr_word(b,0x2001u,0x4b58u);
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
     gr_word(b,0x2001u,0x4b58u);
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
     gr_word(b,0x2001u,0x4b58u);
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
     gr_word(b,0x2001u,0x4b58u);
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
     gr_word(b,0x2001u,0x4b58u);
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
     theron_v1_selected_pixel_low_jp_draw_shift(b)==3u &&
     ((c->pc<=0xb9ccu && c->sp==0xe0u) ||
      (c->pc>=0xba05u && c->sp==0xdeu));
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
     c->sp==0xe0u && theron_v1_selected_pixel_low_jp_draw_shift(b)==3u;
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
static inline bool gr_low_jp_scene_bitmap_tail_step(
 const TheronV1SelectedRectAddressSource *r,const TheronV1SelectedBitmapSource *s,
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *cycles)
{
 return s && s->jp && theron_v1_selected_pixel_low_jp_draw_shift(b)==3u &&
     theron_v1_selected_bitmap_tail_step(r,s,b,c,cycles);
}

/* After the mask path returns to $B95B, the direct scene has SP $E2.
 * The selected tail validates the instruction window and stack in its
 * own step. Its ownership predicate also covers the row continuation. */
static inline bool gr_low_jp_scene_bitmap_tail_frame(
 const TheronV1SelectedBitmapSource *s,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 return s && s->jp && theron_v1_selected_pixel_low_jp_draw_shift(b)==3u &&
     theron_v1_selected_bitmap_tail_owns(s,b,c);
}
#endif
