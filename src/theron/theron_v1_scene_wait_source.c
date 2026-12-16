#include "theron_v1_scene_wait_source.h"

enum { C = 1u, Z = 2u, I = 4u, N = 128u };

static uint8_t nz(uint8_t p, uint8_t value)
{
    return (uint8_t)((p & ~(N | Z)) | (value & N) | (!value ? Z : 0u));
}

static bool available(const TheronV1SceneWait *w)
{
    return w && (w->stage == THERON_WAIT_IDLE || w->stage == THERON_WAIT_DONE);
}

static void enter(TheronV1SceneWait *w)
{
    w->saved_p = w->p;
    w->p &= (uint8_t)~I;
    w->stage = THERON_WAIT_SAMPLE;
}

bool theron_v1_scene_wait_begin(TheronV1SceneWait *w, uint8_t p)
{
    if (!available(w)) return false;
    *w = (TheronV1SceneWait){0};
    w->p = p;
    enter(w);
    return true;
}

bool theron_v1_scene_wait_counted_begin(TheronV1SceneWait *w, uint8_t p, uint8_t x)
{
    if (!available(w)) return false;
    *w = (TheronV1SceneWait){0};
    w->p = p; w->x = x; w->counted = true;
    if (p & Z) w->stage = THERON_WAIT_DONE;
    else enter(w);
    return true;
}

bool theron_v1_scene_wait_sample(TheronV1SceneWait *w, uint8_t timer)
{
    if (!w || w->stage != THERON_WAIT_SAMPLE) return false;
    w->sample = timer;
    w->p = nz(w->p, timer);
    w->stage = THERON_WAIT_COMPARE;
    return true;
}

bool theron_v1_scene_wait_compare(TheronV1SceneWait *w, uint8_t timer)
{
    if (!w || w->stage != THERON_WAIT_COMPARE) return false;
    uint8_t difference = (uint8_t)(w->sample - timer);
    w->p = nz((uint8_t)((w->p & ~C) | (w->sample >= timer ? C : 0u)), difference);
    if (!difference) return true;
    w->stage = THERON_WAIT_RESTORE;
    return true;
}

bool theron_v1_scene_wait_restore(TheronV1SceneWait *w)
{
    if (!w || w->stage != THERON_WAIT_RESTORE) return false;
    w->p = w->saved_p;
    if (w->counted) {
        --w->x;
        w->p = nz(w->p, w->x);
        w->stage = w->x ? THERON_WAIT_BETWEEN : THERON_WAIT_DONE;
    } else w->stage = THERON_WAIT_DONE;
    return true;
}

bool theron_v1_scene_wait_next(TheronV1SceneWait *w)
{
    if (!w || w->stage != THERON_WAIT_BETWEEN) return false;
    enter(w);
    return true;
}

TheronV1SceneMainRoute theron_v1_scene_main_after_wait(TheronV1SceneMainWait *m,
    TheronV1SceneWait *w, uint8_t *timer, uint8_t zp44)
{
    if (!m || m->route != THERON_MAIN_IDLE || !w || w->counted ||
        w->stage != THERON_WAIT_DONE || !timer) return THERON_MAIN_INVALID;
    *timer = 0;
    w->stage = THERON_WAIT_IDLE;
    m->route = (zp44 & 0x80u) ? THERON_MAIN_STEP_47D3 : THERON_MAIN_INIT_411F_4210;
    return m->route;
}

TheronV1SceneMainRoute theron_v1_scene_main_after_init(TheronV1SceneMainWait *m,
    uint8_t *zp44)
{
    if (!m || m->route != THERON_MAIN_INIT_411F_4210 || !zp44)
        return THERON_MAIN_INVALID;
    *zp44 = 0xffu;
    return m->route = THERON_MAIN_STEP_47D3;
}

TheronV1SceneMainRoute theron_v1_scene_main_after_step(TheronV1SceneMainWait *m,
    uint8_t zp44, uint8_t zpdb, uint8_t byte_2dfa)
{
    if (!m || m->route != THERON_MAIN_STEP_47D3) return THERON_MAIN_INVALID;
    if (!(zp44 & 0x80u)) return m->route = THERON_MAIN_INIT_411F_4210;
    if (!zpdb && !byte_2dfa) return m->route = THERON_MAIN_DISPLAY_4222;
    return m->route = THERON_MAIN_CONTINUE_4DBD;
}

TheronV1SceneMainRoute theron_v1_scene_main_after_display(TheronV1SceneMainWait *m)
{
    if (!m || m->route != THERON_MAIN_DISPLAY_4222) return THERON_MAIN_INVALID;
    return m->route = THERON_MAIN_CONTINUE_4DBD;
}
