#ifndef THERON_V1_STARTUP_JP_LIVE_GLYPH_H
#define THERON_V1_STARTUP_JP_LIVE_GLYPH_H
#include "theron_v1_startup_jp_selected_return.h"
#include "theron_v1_startup_extra_glyph.h"
#include "theron_v1_startup_jp_normalize.h"
#include "theron_v1_startup_jp_compact_address.h"
#include "theron_v1_startup_jp_compact_mapper.h"
#include "theron_v1_startup_jp_tile_caller.h"
#include "theron_v1_startup_jp_compact_rows.h"
#include "theron_v1_startup_jp_post_glyph.h"
#include "theron_v1_startup_jp_bios_tai.h"
#include "theron_v1_startup_jp_glyph_copy.h"
#include "theron_v1_native_collision_glyph_address.h"
/* The second selected wrapper has a distinct enclosing return. This
 * dispatcher executes only the source-qualified glyph instructions. A
 * transfer or far call is reported before its instruction is executed. */
typedef enum {
 GR_JP_LIVE_INVALID=-1, GR_JP_LIVE_STEP, GR_JP_LIVE_TRANSFER,
 GR_JP_LIVE_FAR, GR_JP_LIVE_RETURN
} GrJpLiveResult;
static inline GrJpLiveResult gr_jp_live_glyph_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *c,unsigned *cycles)
{
 if(!b || !c || !cycles || (c->p&0x28u)) return GR_JP_LIVE_INVALID;
 uint16_t pc=c->pc;
 if(pc==0x5e55u && gr_jp_selected_return_outer(b) && c->sp==0xddu)
  return GR_JP_LIVE_RETURN;
 if(pc>=0xa496u && pc<=0xa4dau && gr_jp_post_glyph_frame(b,0xdbu)) {
  if(!gr_jp_post_glyph_step(b,c,cycles,0xdbu)) return GR_JP_LIVE_INVALID;
 } else if(pc>=0xa48cu && pc<=0xa4bau) {
  if(!gr_jp_selected_extra_frame(b) || !gr_extra_glyph_step(b,c,cycles,true,0xdbu))
   return GR_JP_LIVE_INVALID;
 } else if(pc>=0xa120u && pc<=0xa142u) {
  if(pc==0xa135u) return gr_nested_glyph_frame(b,true,0xdbu) ?
   GR_JP_LIVE_TRANSFER:GR_JP_LIVE_INVALID;
  bool ok=pc<=0xa134u ? gr_nested_glyph_step(b,c,cycles,true,0xdbu) :
   gr_nested_glyph_tail_step(b,c,cycles,true,0xdbu);
  if(!ok) return GR_JP_LIVE_INVALID;
 } else if(pc>=0xa144u && pc<=0xa197u) {
  if(pc==0xa190u) return gr_jp_bios_tai_frame(b,c,0xdbu) ?
   GR_JP_LIVE_TRANSFER:GR_JP_LIVE_INVALID;
  bool ok=pc==0xa197u ? gr_jp_bios_call_step(b,c,cycles,0xdbu) :
   gr_jp_nested_dispatch_step(b,c,cycles,0xdbu);
  if(!ok) return GR_JP_LIVE_INVALID;
 } else if(pc>=0xa19au && pc<=0xa236u) {
  bool ok=pc<=0xa208u ? gr_jp_normalize_step(b,c,cycles,0xdbu) :
   gr_jp_glyph_copy_step(b,c,cycles,0xdbu);
  if(!ok) return GR_JP_LIVE_INVALID;
 } else if((pc>=0xa2b6u && pc<0xa2d9u) ||
           (pc>=0x44f1u && pc<=0x44fau) ||
           (pc>=0xa2dau && pc<=0xa2fcu)) {
  bool ok=pc>=0x44f1u && pc<=0x44fau ?
   gr_jp_compact_mapper_step(b,c,cycles,0xdbu) :
   pc<0xa2d9u ? gr_jp_compact_address_step(b,c,cycles,0xdbu) :
   pc<0xa2f6u ? gr_jp_compact_rows_step(b,c,cycles,0xdbu) :
   gr_jp_compact_tile_entry_step(b,c,cycles,0xdbu);
  if(!ok) return GR_JP_LIVE_INVALID;
 } else if(pc>=0xa3fbu && pc<=0xa414u && c->sp==0xd6u) {
  if(!gr_jp_tile_caller_step(b,c,cycles,0xdbu)) return GR_JP_LIVE_INVALID;
 } else if(pc>=0xa415u && pc<=0xa47cu) {
  if(!theron_v1_collision_glyph_address_step(b,c,cycles,true,0xd8u))
   return GR_JP_LIVE_INVALID;
 } else if(pc>=0xa407u && pc<=0xa414u) {
  if(!theron_v1_collision_glyph_address_step(b,c,cycles,true,0xd8u))
   return GR_JP_LIVE_INVALID;
 } else if(pc==0x5de9u) {
  if(!collision_glyph_mapper_frame(b,true,0xd8u) || c->sp!=0xd2u ||
     !gr_jsr(b,c,0x45ddu)) return GR_JP_LIVE_INVALID;
  *cycles=7; return GR_JP_LIVE_FAR;
 } else if(pc>=0x5de6u && pc<=0x5deeu) {
  if(!theron_v1_collision_glyph_mapper_step(b,c,cycles,true,0xd8u))
   return GR_JP_LIVE_INVALID;
 } else if((pc>=0xa496u && pc<=0xa4dau) ||
           (pc>=0xa3fbu && pc<=0xa406u)) {
  if(!gr_jp_post_glyph_step(b,c,cycles,0xdbu)) return GR_JP_LIVE_INVALID;
 } else if(pc==0xa336u) {
  return gr_jp_tile_caller_frame(b,c,0xdbu) ? GR_JP_LIVE_TRANSFER:GR_JP_LIVE_INVALID;
 } else if((pc>=0xa239u && pc<=0xa23fu) ||
           (pc>=0xa2feu && pc<=0xa33du)) {
  bool ok=pc>=0xa2feu ? gr_jp_tile_caller_step(b,c,cycles,0xdbu) :
   gr_jp_pose_caller_step(b,c,cycles,0xdbu);
  if(!ok) return GR_JP_LIVE_INVALID;
 } else if(pc>=0xa33eu && pc<=0xa356u) {
  if(!gr_jp_third_tile_step(b,c,cycles,0xdbu)) return GR_JP_LIVE_INVALID;
 } else if(pc>=0xa357u && pc<=0xa3fau) {
  if(pc==0xa37du || pc==0xa386u || pc==0xa3e9u || pc==0xa3f2u)
   return gr_jp_tile_vdc_frame(b,c,0xdbu) ? GR_JP_LIVE_TRANSFER:GR_JP_LIVE_INVALID;
  if(!gr_jp_compact_tile_setup_step(b,c,cycles,0xdbu) &&
     !gr_jp_tile_vdc_step(b,c,cycles,0xdbu)) return GR_JP_LIVE_INVALID;
 } else return GR_JP_LIVE_INVALID;
 return *cycles ? GR_JP_LIVE_STEP : GR_JP_LIVE_INVALID;
}
static inline bool gr_jp_live_glyph_transfer(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(c->pc==0xa135u) return gr_nested_glyph_tii(t,b,c,true,0xdbu,ratio);
 if(c->pc==0xa190u) return gr_jp_bios_tai_begin(t,b,c,0xdbu,ratio);
 if(c->pc==0xa336u) return gr_jp_tile_caller_transfer(t,b,c,0xdbu,ratio);
 return gr_jp_tile_vdc_transfer(t,b,c,0xdbu,ratio);
}
#endif
