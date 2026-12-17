#include "theron_v1_scene_direction_display.h"
#include "theron_v1_scene_media_internal.h"

static uint32_t fingerprint(const uint8_t *p,size_t n)
{
    uint32_t h=2166136261u;
    while (n--) h=(h^*p++)*16777619u;
    return h;
}

bool theron_v1_scene_direction_display_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionDisplaySource *out)
{
    bool jp=scene_media_jp(md5);
    uint8_t code[85], refresh[25];
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    size_t off=(jp?0x81800u:0x82000u)+3u*8192u+
        ((jp?0xd5c1u:0xd5cfu)&8191u);
    if (!scene_media_copy_user(track,size,md5,off,code,sizeof code) ||
        fingerprint(code,sizeof code)!=(jp?0x798299f7u:0xe3ecfc95u) ||
        !scene_media_copy_user(track,size,md5,(jp?0x81800u:0x82000u)+3u*8192u+
            ((jp?0xd2f9u:0xd307u)&8191u),refresh,sizeof refresh) ||
        fingerprint(refresh,sizeof refresh)!=(jp?0xb932d20eu:0x65f68766u)) return false;
    *out=(TheronV1SceneDirectionDisplaySource){true,jp};
    return true;
}

static bool valid(const TheronV1SceneDirectionDisplaySource *source,
    const TheronV1SceneLiveIrq *irq,const TheronV1SceneDirectionZeroState *state,
    const TheronV1SceneDirectionZeroContinuation *parent)
{
    return source && source->ready && irq && irq->pad && irq->sprites && state &&
        parent && parent->irq==irq && parent->stage==1u;
}

static void read_aliases(const TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionZeroState *s)
{
    s->input_28b8=irq->pad->input_28b8;
    s->x_2e7a=irq->sprites->x_low[0];
    s->y_2e3a=irq->sprites->y_low[0];
    s->flags_2eba=irq->sprites->flags[0];
}

static void write_aliases(TheronV1SceneLiveIrq *irq,
    const TheronV1SceneDirectionZeroState *s)
{
    irq->pad->input_28b8=s->input_28b8;
    irq->sprites->x_low[0]=s->x_2e7a;
    irq->sprites->y_low[0]=s->y_2e3a;
    irq->sprites->flags[0]=s->flags_2eba;
}

/* $D5F5–$D615. Stage 2 resumes after the X-boundary D2F9 call. */
static TheronV1SceneDirectionDisplayRoute check_x(
    TheronV1SceneDirectionZeroState *s,unsigned *stage)
{
    uint8_t x=s->x_2e7a;
    if (x>=0x2eu && x<0xb6u) {
        *stage=0;
        return THERON_DIRECTION_DISPLAY_DONE;
    }
    if (x>=0xb6u && x<0xe2u) {
        s->x_2e7a=0xb6u; *stage=0;
        return THERON_DIRECTION_DISPLAY_DONE;
    }
    s->x_2e7a=0x2eu;
    s->last_dirs_2912=0;
    *stage=2;
    return THERON_DIRECTION_DISPLAY_CALL_D2F9;
}

TheronV1SceneDirectionDisplayRoute theron_v1_scene_direction_display_begin(
    const TheronV1SceneDirectionDisplaySource *source,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionZeroState *state,TheronV1SceneDirectionZeroContinuation *parent,
    TheronV1SceneDirectionDisplayContinuation *call)
{
    if (!valid(source,irq,state,parent) || !call || call->stage || call->irq ||
        call->parent) return THERON_DIRECTION_DISPLAY_INVALID;
    TheronV1SceneDirectionZeroState s=*state;
    read_aliases(irq,&s);
    unsigned y=((s.flags_2eba&1u)<<7u)|(s.y_2e3a>>1u);
    unsigned stage=0;
    TheronV1SceneDirectionDisplayRoute route;
    if (y>=0x6fu && y<0xd0u) {
        s.y_2e3a=0xdeu; s.flags_2eba=0;
        s.input_28b8 &= 0xa0u;
        s.last_dirs_2912=0;
        stage=1;
        route=THERON_DIRECTION_DISPLAY_CALL_D2F9;
    } else {
        if (y>=0xd0u) { s.y_2e3a=0; s.flags_2eba=0; }
        route=check_x(&s,&stage);
    }
    *state=s; write_aliases(irq,&s);
    *call=(TheronV1SceneDirectionDisplayContinuation){irq,parent,stage?stage:3u};
    return route;
}

TheronV1SceneDirectionDisplayRoute theron_v1_scene_direction_display_resume(
    const TheronV1SceneDirectionDisplaySource *source,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionZeroState *state,TheronV1SceneDirectionZeroContinuation *parent,
    TheronV1SceneDirectionDisplayContinuation *call)
{
    if (!valid(source,irq,state,parent) || !call || call->irq!=irq ||
        call->parent!=parent || (call->stage!=1u && call->stage!=2u))
        return THERON_DIRECTION_DISPLAY_INVALID;
    TheronV1SceneDirectionZeroState s=*state;
    read_aliases(irq,&s);
    unsigned stage=0;
    TheronV1SceneDirectionDisplayRoute route=THERON_DIRECTION_DISPLAY_DONE;
    /* $D5E5 tests the current mode after D2F9 returns. */
    if (call->stage==1u && !irq->pad->mode_290d) route=check_x(&s,&stage);
    *state=s; write_aliases(irq,&s);
    *call=(TheronV1SceneDirectionDisplayContinuation){irq,parent,stage?stage:3u};
    return route;
}

bool theron_v1_scene_direction_refresh_begin(
    const TheronV1SceneDirectionDisplaySource *source,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionDisplayContinuation *display,TheronV1SceneDirectionRefresh *r)
{
    if (!source || !source->ready || !irq || !irq->pad || !irq->sprites ||
        !display || display->irq!=irq || !display->parent ||
        display->parent->irq!=irq || display->parent->stage!=1u ||
        (display->stage!=1u && display->stage!=2u) || !r || r->display)
        return false;
    *r=(TheronV1SceneDirectionRefresh){display,irq->pad->mode_290d};
    return true;
}

bool theron_v1_scene_direction_refresh_finish(
    const TheronV1SceneDirectionDisplaySource *source,TheronV1SceneLiveIrq *irq,
    TheronV1SceneDirectionDisplayContinuation *display,TheronV1SceneDirectionRefresh *r,
    const uint8_t *page3,size_t size,uint8_t *count_2923)
{
    if (!source || !source->ready || !irq || !irq->pad || !irq->sprites ||
        !display || display->irq!=irq || !display->parent ||
        display->parent->irq!=irq || display->parent->stage!=1u ||
        (display->stage!=1u && display->stage!=2u) || !r || r->display!=display ||
        !page3 || size!=8192u || !count_2923) return false;
    size_t table=source->jp?0x17f4u:0x1802u;
    if (page3[table+r->prior_mode]!=page3[table+irq->pad->mode_290d]) {
        ++irq->sprites->gate_2922;
        ++*count_2923;
    }
    *r=(TheronV1SceneDirectionRefresh){0};
    return true;
}
