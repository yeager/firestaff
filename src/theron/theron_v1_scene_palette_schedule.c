#include "theron_v1_scene_palette_schedule.h"

static bool waiting(const TheronV1PaletteSchedule *s)
{
    return s && s->phase >= THERON_PAL_SPRITE_FIRST &&
        s->phase <= THERON_PAL_BACKGROUND_SECOND;
}

bool theron_v1_palette_schedule_sprite(TheronV1PaletteSchedule *s,
    const TheronV1SceneSpritePaletteSource *source, uint8_t base,
    const TheronV1ScenePaletteBank *bank, uint8_t *mpr3,
    uint8_t scratch[64], TheronV1SceneIrqPalette *queue)
{
    if (!s || s->phase != THERON_PAL_SCHEDULE_IDLE) return false;
    if (theron_v1_scene_sprite_palette_begin(&s->sprite,source,base,bank,mpr3,
            scratch,queue)!=THERON_SPRITE_PALETTE_WAIT_FIRST) return false;
    s->phase=THERON_PAL_SPRITE_FIRST;
    return true;
}

bool theron_v1_palette_schedule_background(TheronV1PaletteSchedule *s,
    const TheronV1ScenePaletteOwnerSource *source, uint8_t base,
    const TheronV1ScenePaletteBank *bank, uint8_t *mpr3,
    uint8_t scratch[64], TheronV1SceneIrqPalette *queue)
{
    if (!s || s->phase != THERON_PAL_SPRITE_DONE) return false;
    if (theron_v1_scene_background_begin(&s->background,source,base,bank,mpr3,
            scratch,queue)!=THERON_PALETTE_OWNER_WAIT_FIRST) return false;
    s->phase=THERON_PAL_BACKGROUND_FIRST;
    return true;
}

TheronV1SceneVblankWaitResult theron_v1_palette_schedule_wait_enter(
    TheronV1PaletteSchedule *s, const TheronV1SceneVblankWaitSource *source,
    bool *irq_enabled)
{
    if (!waiting(s) || s->entered) return THERON_VBLANK_WAIT_INVALID;
    TheronV1SceneVblankWaitResult r=
        theron_v1_scene_vblank_wait_enter(source,&s->wait,irq_enabled);
    if (r==THERON_VBLANK_WAIT_SAMPLE) s->entered=true;
    return r;
}

TheronV1SceneVblankWaitResult theron_v1_palette_schedule_wait_sample(
    TheronV1PaletteSchedule *s, const TheronV1SceneVblankWaitSource *source,
    const TheronV1SceneClock *clock)
{
    if (!waiting(s) || !s->entered || s->sampled) return THERON_VBLANK_WAIT_INVALID;
    TheronV1SceneVblankWaitResult r=
        theron_v1_scene_vblank_wait_sample(source,&s->wait,clock);
    if (r==THERON_VBLANK_WAIT_PENDING) s->sampled=true;
    return r;
}

TheronV1SceneVblankWaitResult theron_v1_palette_schedule_wait_poll(
    TheronV1PaletteSchedule *s, const TheronV1SceneVblankWaitSource *source,
    const TheronV1SceneClock *clock, bool *irq_enabled)
{
    if (!waiting(s) || !s->sampled || s->returned) return THERON_VBLANK_WAIT_INVALID;
    TheronV1SceneVblankWaitResult r=
        theron_v1_scene_vblank_wait_poll(source,&s->wait,clock,irq_enabled);
    if (r==THERON_VBLANK_WAIT_DONE) s->returned=true;
    return r;
}

bool theron_v1_palette_schedule_resume(TheronV1PaletteSchedule *s,
    const uint8_t pair[2], uint8_t scratch[64],
    TheronV1SceneIrqPalette *queue, uint8_t *redraw)
{
    if (!waiting(s) || !s->returned) return false;
    TheronV1PaletteSchedulePhase next;
    switch (s->phase) {
    case THERON_PAL_SPRITE_FIRST:
        if (theron_v1_scene_sprite_palette_after_first(&s->sprite,pair,scratch,queue)
            !=THERON_SPRITE_PALETTE_WAIT_SECOND) return false;
        next=THERON_PAL_SPRITE_SECOND; break;
    case THERON_PAL_SPRITE_SECOND:
        if (theron_v1_scene_sprite_palette_after_second(&s->sprite,redraw)
            !=THERON_SPRITE_PALETTE_DONE) return false;
        next=THERON_PAL_SPRITE_DONE; break;
    case THERON_PAL_BACKGROUND_FIRST:
        if (theron_v1_scene_background_after_first_wait(&s->background,scratch,queue)
            !=THERON_PALETTE_OWNER_WAIT_SECOND) return false;
        next=THERON_PAL_BACKGROUND_SECOND; break;
    case THERON_PAL_BACKGROUND_SECOND:
        if (theron_v1_scene_background_after_second_wait(&s->background)
            !=THERON_PALETTE_OWNER_DONE) return false;
        next=THERON_PAL_BACKGROUND_DONE; break;
    default: return false;
    }
    s->phase=next;
    s->entered=s->sampled=s->returned=false;
    return true;
}

bool theron_v1_palette_schedule_resume_sprite_first(
    TheronV1PaletteSchedule *s,uint8_t base,const TheronV1ScenePaletteBank *mpr2,
    uint8_t scratch[64],TheronV1SceneIrqPalette *queue)
{
    if (!s || s->phase!=THERON_PAL_SPRITE_FIRST || !mpr2 ||
        mpr2->bank!=base || !mpr2->bytes || mpr2->size<0x11fu) return false;
    const uint8_t pair[2]={mpr2->bytes[0x11du],mpr2->bytes[0x11eu]};
    return theron_v1_palette_schedule_resume(s,pair,scratch,queue,NULL);
}

TheronV1ScenePaletteOwnerRoute theron_v1_palette_schedule_base_zero(
    TheronV1PaletteSchedule *s, const TheronV1ScenePaletteOwnerSource *source,
    uint8_t base, uint8_t zp29, const TheronV1ScenePaletteBank *bank74,
    const TheronV1ScenePaletteBank *bank76, uint8_t *mpr3, uint8_t *selector,
    uint8_t scratch[32], TheronV1SceneMainDisplayRam *ram)
{
    if (!s || s->phase != THERON_PAL_BACKGROUND_DONE || !ram)
        return THERON_PALETTE_OWNER_INVALID;
    TheronV1ScenePaletteOwnerRoute r=theron_v1_scene_base_zero(source,base,zp29,
        bank74,bank76,mpr3,selector,scratch,&ram->palette_2dfe);
    if (r==THERON_PALETTE_OWNER_DONE) s->phase=THERON_PAL_BASE_DONE;
    else if (r==THERON_PALETTE_OWNER_CONTINUE_C1E4) s->phase=THERON_PAL_BASE_EXTERNAL;
    return r;
}

bool theron_v1_palette_schedule_base_map(TheronV1PaletteSchedule *s,
    const TheronV1ScenePaletteOwnerSource *source, uint8_t base, uint8_t *mpr3)
{
    if (!s || s->phase!=THERON_PAL_BACKGROUND_DONE ||
        !theron_v1_scene_base_map(source,base,mpr3)) return false;
    s->phase=THERON_PAL_BASE_MAPPED;
    return true;
}

TheronV1ScenePaletteOwnerRoute theron_v1_palette_schedule_base_read(
    TheronV1PaletteSchedule *s, const TheronV1ScenePaletteOwnerSource *source,
    uint8_t base, const uint8_t *live_zp29, const TheronV1ScenePaletteBank *bank74,
    const TheronV1ScenePaletteBank *bank76, uint8_t *mpr3, uint8_t *selector,
    uint8_t scratch[32], TheronV1SceneMainDisplayRam *ram)
{
    if (!s || s->phase!=THERON_PAL_BASE_MAPPED || !live_zp29 || !mpr3 ||
        *mpr3!=(uint8_t)(base+12u) || !ram) return THERON_PALETTE_OWNER_INVALID;
    /* $C1D7 samples $29 after the mapper returns. The caller provides the
     * live MPR3 window and must service any intervening IRQ first. */
    TheronV1ScenePaletteOwnerRoute r=theron_v1_scene_base_zero(source,base,
        *live_zp29,bank74,bank76,mpr3,selector,scratch,&ram->palette_2dfe);
    if (r==THERON_PALETTE_OWNER_DONE) s->phase=THERON_PAL_BASE_DONE;
    else if (r==THERON_PALETTE_OWNER_CONTINUE_C1E4) s->phase=THERON_PAL_BASE_EXTERNAL;
    return r;
}

TheronV1ScenePaletteOwnerRoute theron_v1_palette_schedule_base_index(
    TheronV1PaletteSchedule *s, const TheronV1SceneBaseContinuation *continuation,
    const TheronV1ScenePaletteOwnerSource *source, uint8_t base, uint8_t y,
    const uint8_t *table, size_t table_size, const TheronV1ScenePaletteBank *bank76,
    uint8_t *mpr3, uint8_t *selector, uint8_t scratch[32],
    TheronV1SceneMainDisplayRam *ram)
{
    if (!s || s->phase!=THERON_PAL_BASE_EXTERNAL || !continuation ||
        continuation->call!=THERON_BASE_CALL_DONE || !ram)
        return THERON_PALETTE_OWNER_INVALID;
    TheronV1ScenePaletteOwnerRoute r=theron_v1_scene_base_index(source,base,y,
        table,table_size,bank76,mpr3,selector,scratch,&ram->palette_2dfe);
    if (r==THERON_PALETTE_OWNER_DONE) s->phase=THERON_PAL_BASE_DONE;
    return r;
}

TheronV1SceneMainDisplayRoute theron_v1_palette_schedule_display_begin(
    TheronV1PaletteSchedule *s, TheronV1SceneMainDisplay *display,
    const TheronV1SceneMainDisplaySource *source, TheronV1SceneMainDisplayRam *ram,
    uint8_t base)
{
    if (!s || s->phase != THERON_PAL_BASE_DONE) return THERON_MAIN_DISPLAY_INVALID;
    TheronV1SceneMainDisplayRoute r=theron_v1_scene_main_display_begin(display,source,ram,base);
    if (r==THERON_MAIN_DISPLAY_CALL_A097) s->phase=THERON_PAL_DRAW_EXTERNAL;
    return r;
}

TheronV1SceneMainDisplayRoute theron_v1_palette_schedule_after_a097(
    TheronV1PaletteSchedule *s, TheronV1SceneMainDisplay *display,
    TheronV1SceneMainDisplayRam *ram)
{
    if (!s || s->phase != THERON_PAL_DRAW_EXTERNAL) return THERON_MAIN_DISPLAY_INVALID;
    TheronV1SceneMainDisplayRoute r=theron_v1_scene_main_display_after_a097(display,ram);
    if (r==THERON_MAIN_DISPLAY_MERGE) s->phase=THERON_PAL_MERGE_READY;
    return r;
}

TheronV1ScenePalettePublicationRoute theron_v1_palette_schedule_publish_begin(
    TheronV1PaletteSchedule *s, TheronV1SceneMainDisplay *display,
    TheronV1SceneMainDisplayRam *ram, TheronV1SceneIrqPalette *queue)
{
    if (!s || s->phase != THERON_PAL_MERGE_READY)
        return THERON_PALETTE_PUBLISH_INVALID;
    TheronV1ScenePalettePublicationRoute r=
        theron_v1_scene_palette_publish_begin(display,ram,queue);
    if (r==THERON_PALETTE_PUBLISH_DONE) s->phase=THERON_PAL_COMPLETE;
    else if (r==THERON_PALETTE_PUBLISH_CLEAR_COUNTER) s->phase=THERON_PAL_PUBLISH_CLEAR;
    return r;
}

TheronV1ScenePalettePublicationRoute theron_v1_palette_schedule_publish_finish(
    TheronV1PaletteSchedule *s, TheronV1SceneMainDisplay *display,
    TheronV1SceneMainDisplayRam *ram)
{
    if (!s || s->phase != THERON_PAL_PUBLISH_CLEAR)
        return THERON_PALETTE_PUBLISH_INVALID;
    TheronV1ScenePalettePublicationRoute r=theron_v1_scene_palette_publish_finish(display,ram);
    if (r==THERON_PALETTE_PUBLISH_DONE) s->phase=THERON_PAL_COMPLETE;
    return r;
}
