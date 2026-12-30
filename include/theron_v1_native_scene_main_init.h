#ifndef THERON_V1_NATIVE_SCENE_MAIN_INIT_H
#define THERON_V1_NATIVE_SCENE_MAIN_INIT_H
#include "theron_v1_scene_cold_host.h"

typedef struct {
    uint8_t startup_call[5], startup_child[26], main[32], wrapper[0x4d], first[15], palette[0x44], mapper[10], upload[0x4b], writer[0x35], draw[0x56], route[6], route_inner[42], sprite[61], nested[0x9e], clip_dispatch[0x24], index_child[10], visibility[0x45], find_slot[0x20], visibility_next[0x20], sample_prepare[0x0c], visibility_scan[0x17], visibility_adj[0x10], visibility_after[0x15], visibility_join[0x73], visibility_post[0x75], index_prepare[6], index_post[4], visibility_bridge[6];
    uint16_t wrapper_pc, palette_pc, mapper_pc, upload_pc, writer_pc, draw_pc, route_pc, route_inner_pc, sprite_pc;
    uint32_t tag;
} TheronV1NativeMainInitSource;

typedef struct {
    uint16_t target, next_pc, external_resume_pc, sprite_resume_pc;
    uint8_t saved_mpr, sprite_resume_sp, inner_saved_mpr;
    bool active, inner, startup;
} TheronV1NativeMainInit;

/* The US IRQ can return into an actor already owned by the initializer.
 * In that case the initializer retains its nested trampoline state. */
static inline bool theron_v1_native_main_init_owns_irq_actor(
    bool active,const TheronV1NativeMainInitSource *source,
    const TheronV1NativeMainInit *state,uint16_t pc,uint8_t mpr6)
{
    return active && source && state && source->wrapper_pc==0x45e3u &&
        state->active && !state->inner && state->target==0xd342u &&
        pc==0xd342u && mpr6==0x6du;
}

typedef enum {
    THERON_MAIN_INIT_INVALID=-1,
    THERON_MAIN_INIT_STEP,
    THERON_MAIN_INIT_PALETTE,
    THERON_MAIN_INIT_FAR_CHILD,
    THERON_MAIN_INIT_RETURN
} TheronV1NativeMainInitResult;

/* Live $40D7 upload row frames. Transfer instructions are clocked separately. */
bool theron_v1_native_main_init_us_upload_pixel_owns(
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_native_main_init_us_upload_row_owns(
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_native_main_visibility_step(const TheronV1NativeMainInitSource *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_native_main_init_read(const uint8_t *,size_t,const char *,
    TheronV1NativeMainInitSource *);
/* Qualified $D9EF extent-copy frame. The transfer is clocked by the caller. */
bool theron_v1_native_main_init_us_extent_tii_owns(
    const TheronV1NativeMainInit *,TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
/* One source instruction. The caller advances clock and samples interrupts.
 * PALETTE and FAR_CHILD leave live JSR frames. Resume only after the actual
 * callee returns to its source continuation. RETURN means the outer RTS ran. */
TheronV1NativeMainInitResult theron_v1_native_main_init_step(
    const TheronV1NativeMainInitSource *,TheronV1NativeMainInit *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
#endif
