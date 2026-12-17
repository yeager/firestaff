#include "theron_v1_scene_direction_flow_execute.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_direction_execute_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionExecuteSource *out)
{
    TheronV1SceneDirectionExecuteSource s={0};
    if (!out || !theron_v1_scene_direction_check_read(track,size,md5,&s.check) ||
        !theron_v1_scene_direction_default_read(track,size,md5,&s.fallback)) return false;
    s.jp=s.check.dispatch.coordinates.jp;
    static const uint8_t extension[]={0x12,0xff,0x11,0x88,0x10,0x76,
        0x0f,0x62,0x0e,0x4f,0x0d,0x3d};
    if (s.jp!=s.fallback.jp ||
        !scene_media_copy_user(track,size,md5,(s.jp?0x81800u:0x82000u)+3u*8192u+
            ((s.jp?0xd5a7u:0xd5b5u)&8191u),s.special18,sizeof s.special18) ||
        memcmp(s.special18,s.fallback.special.table,14) ||
        memcmp(s.special18+14,extension,sizeof extension)) return false;
    s.ready=true; *out=s;
    return true;
}

static bool bound(const TheronV1SceneDirectionExecuteSource *src,
    const TheronV1SceneDirectionFlowSource *fs,const TheronV1SceneLiveIrq *irq,
    const TheronV1SceneDirectionFlowState *s,const TheronV1SceneDirectionFlow *f)
{
    return src && src->ready && fs && fs->ready && fs->bridge.ready &&
        src->jp==fs->sub312.jp && irq && irq->pad && irq->sprites && s && f &&
        f->source==fs && f->irq==irq && f->state==s && f->bridge_enabled &&
        f->bridge.ram==&s->bridge_ram && s->bridge_ram.irq==irq &&
        s->bridge_ram.zero==&s->zero && s->bridge_ram.sub==&s->sub312 && f->binary;
}

/* The modeled $D4EC exits end in LDA #0, a negative record byte,
 * LDA #1 or LDA #$50. Each sets N/Z from the returned A. */
static bool check_one(const TheronV1SceneDirectionExecuteSource *src,
    const TheronV1SceneDirectionExecuteInputs *in,TheronV1SceneDirectionFollowState *live,
    TheronV1SceneDirectionCheckReceipt *receipt,bool *n,bool *z)
{
    if (!in || !in->zp_c6 || !live || !receipt || !n || !z) return false;
    uint8_t mode=live->input.gate.mode_290d;
    if (!mode || (mode>=13u && !live->zp_db)) {
        TheronV1SceneDirectionDefaultInputs d={&src->fallback,in->special_table,
            in->special_size,live->zp_db,in->entry_y,in->visibility};
        if (!theron_v1_scene_direction_check_default(&d,&live->input.gate.mode_290d,
                &live->sprite,receipt)) return false;
    } else {
        TheronV1SceneDirectionSpecialInputs special={&src->fallback.special,
            in->special_table,in->special_size,live->sprite.sprite_x_2e7a,in->visibility};
        if (!theron_v1_scene_direction_check_with_special(&src->check,in->mpr3,
                in->mpr3_size,mode,live->input.gate.aux_290e,&special,
                &live->sprite,receipt)) return false;
    }
    live->input.c7=receipt->c7; live->input.c8=receipt->c8;
    live->input.c9=receipt->cpu.c9; live->input.ca=receipt->cpu.ca;
    live->input.sprite_y_2e3a=live->sprite.sprite_y_2e3a;
    *n=(receipt->cpu.a&0x80u)!=0; *z=receipt->cpu.a==0;
    return true;
}

static bool page_ok(const uint8_t *page,size_t size,const uint8_t *count)
{
    return page && size==8192u && count;
}

static void pointer_write(TheronV1SceneLiveIrq *irq,
    const TheronV1SceneDirectionExecuteInputs *in,const TheronV1SceneDirectionCheckReceipt *r)
{
    if (r->pointer) {
        irq->pad->zp_c5=(uint8_t)r->pointer;
        *in->zp_c6=(uint8_t)(r->pointer>>8u);
    }
}

TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_execute_check(
    const TheronV1SceneDirectionExecuteSource *src,const TheronV1SceneDirectionFlowSource *fs,
    TheronV1SceneLiveIrq *irq,TheronV1SceneDirectionFlowState *s,TheronV1SceneDirectionFlow *f,
    const TheronV1SceneDirectionExecuteInputs *in,const uint8_t *page,size_t size,uint8_t *count)
{
    if (!bound(src,fs,irq,s,f) || f->bridge_pending!=THERON_BRIDGE_CALL_D4EC ||
        !page_ok(page,size,count) || !theron_v1_scene_direction_bridge_reload(
            &s->bridge_ram,&f->bridge)) return THERON_DIRECTION_FLOW_INVALID;
    TheronV1SceneDirectionFollowState live=f->bridge.live;
    TheronV1SceneDirectionCheckReceipt receipt;
    bool n,z;
    if (!check_one(src,in,&live,&receipt,&n,&z)) return THERON_DIRECTION_FLOW_INVALID;
    f->bridge.live=live;
    if (!theron_v1_scene_direction_bridge_publish(&s->bridge_ram,&f->bridge))
        return THERON_DIRECTION_FLOW_INVALID;
    pointer_write(irq,in,&receipt);
    return theron_v1_scene_direction_flow_after_check(fs,irq,s,f,receipt.cpu.a,n,z,page,size,count);
}

bool theron_v1_scene_direction_special18(
    const TheronV1SceneDirectionExecuteSource *src,const uint8_t *window,size_t size,
    uint8_t sprite_x,TheronV1SceneSpecial18Result *out)
{
    if (!src || !src->ready || !window || size!=sizeof src->special18 ||
        !out || memcmp(window,src->special18,size)) return false;
    TheronV1SceneSpecial18Result r={.a=sprite_x,.x=0x18};
    if (sprite_x==0xffu) {
        r.z=true; r.c=true;
    } else {
        /* CMP $D5A8,X, DEX twice until BCC. The $FF threshold
         * at X=$0E guarantees termination for every non-$FF input. */
        while (sprite_x>=window[r.x+1u]) r.x=(uint8_t)(r.x-2u);
        r.a=window[r.x];
    }
    *out=r;
    return true;
}

TheronV1SceneDirectionFlowRoute theron_v1_scene_direction_execute_special(
    const TheronV1SceneDirectionExecuteSource *src,const TheronV1SceneDirectionFlowSource *fs,
    TheronV1SceneLiveIrq *irq,TheronV1SceneDirectionFlowState *s,TheronV1SceneDirectionFlow *f,
    const uint8_t *window,size_t window_size,const uint8_t *page,size_t size,uint8_t *count)
{
    if (!bound(src,fs,irq,s,f) || f->bridge_pending!=THERON_BRIDGE_CALL_D588 ||
        !page_ok(page,size,count)) return THERON_DIRECTION_FLOW_INVALID;
    TheronV1SceneSpecial18Result r;
    if (!theron_v1_scene_direction_special18(src,window,window_size,
            irq->sprites->x_low[0],&r)) return THERON_DIRECTION_FLOW_INVALID;
    return theron_v1_scene_direction_flow_after_special(fs,irq,s,f,r.a,page,size,count);
}

bool theron_v1_scene_direction_execute_search_begin(
    const TheronV1SceneDirectionExecuteSource *src,const TheronV1SceneDirectionFlowSource *fs,
    TheronV1SceneLiveIrq *irq,TheronV1SceneDirectionFlowState *s,TheronV1SceneDirectionFlow *f,
    TheronV1SceneSearchState *search,TheronV1SceneDirectionExecuteSearch *token)
{
    if (!bound(src,fs,irq,s,f) || !search || !token || token->flow || token->search ||
        (f->bridge_pending!=THERON_BRIDGE_CALL_SEARCH &&
         f->bridge_pending!=THERON_BRIDGE_CALL_TAIL_SEARCH) ||
        !theron_v1_scene_direction_bridge_reload(&s->bridge_ram,&f->bridge)) return false;
    TheronV1SceneSearchState next=*search;
    TheronV1SceneDirectionFollowState live=f->bridge.live;
    next.mode_290d=live.input.gate.mode_290d; next.aux_290e=live.input.gate.aux_290e;
    next.packed_2eba=live.sprite.sprite_flags_2eba; next.coord_2e3a=live.sprite.sprite_y_2e3a;
    next.zp_cd=live.sprite.zp_cd;
    if (theron_v1_scene_search_begin(&src->check.search,&next)!=THERON_SEARCH_CHECK)
        return false;
    live.input.gate.aux_290e=next.aux_290e;
    f->bridge.live=live;
    if (!theron_v1_scene_direction_bridge_publish(&s->bridge_ram,&f->bridge)) return false;
    *search=next; *token=(TheronV1SceneDirectionExecuteSearch){f,search};
    return true;
}

TheronV1SceneDirectionExecuteResult theron_v1_scene_direction_execute_search_step(
    const TheronV1SceneDirectionExecuteSource *src,const TheronV1SceneDirectionFlowSource *fs,
    TheronV1SceneLiveIrq *irq,TheronV1SceneDirectionFlowState *s,TheronV1SceneDirectionFlow *f,
    TheronV1SceneSearchState *search,TheronV1SceneDirectionExecuteSearch *token,
    const TheronV1SceneDirectionExecuteInputs *in,const uint8_t *page,size_t size,
    uint8_t *count,TheronV1SceneDirectionFlowRoute *out)
{
    if (!bound(src,fs,irq,s,f) || !search || !token || token->flow!=f ||
        token->search!=search || !out || !page_ok(page,size,count) ||
        (f->bridge_pending!=THERON_BRIDGE_CALL_SEARCH &&
         f->bridge_pending!=THERON_BRIDGE_CALL_TAIL_SEARCH) ||
        !theron_v1_scene_direction_bridge_reload(&s->bridge_ram,&f->bridge))
        return THERON_EXECUTE_INVALID;
    TheronV1SceneDirectionFollowState live=f->bridge.live;
    TheronV1SceneSearchState next=*search;
    if (next.mode_290d!=live.input.gate.mode_290d || next.aux_290e!=live.input.gate.aux_290e ||
        next.packed_2eba!=live.sprite.sprite_flags_2eba ||
        next.coord_2e3a!=live.sprite.sprite_y_2e3a || next.zp_cd!=live.sprite.zp_cd)
        return THERON_EXECUTE_INVALID;
    TheronV1SceneDirectionCheckReceipt receipt;
    bool n,z;
    if (!check_one(src,in,&live,&receipt,&n,&z)) return THERON_EXECUTE_INVALID;
    next.mode_290d=live.input.gate.mode_290d;
    next.packed_2eba=live.sprite.sprite_flags_2eba;
    next.coord_2e3a=live.sprite.sprite_y_2e3a; next.zp_cd=live.sprite.zp_cd;
    TheronV1SceneSearchCheck check=n?THERON_SEARCH_NEGATIVE:
        z?THERON_SEARCH_IS_ZERO:THERON_SEARCH_NONZERO;
    TheronV1SceneSearchRoute route=theron_v1_scene_search_resume(&src->check.search,&next,check);
    if (route==THERON_SEARCH_INVALID) return THERON_EXECUTE_INVALID;
    live.input.gate.mode_290d=next.mode_290d; live.input.gate.aux_290e=next.aux_290e;
    f->bridge.live=live;
    if (!theron_v1_scene_direction_bridge_publish(&s->bridge_ram,&f->bridge))
        return THERON_EXECUTE_INVALID;
    pointer_write(irq,in,&receipt);
    *search=next;
    if (route==THERON_SEARCH_CHECK || route==THERON_SEARCH_TAIL_CHECK)
        return THERON_EXECUTE_MORE;
    uint8_t a=route==THERON_SEARCH_ZERO?0:route==THERON_SEARCH_ONE?1:receipt.cpu.a;
    bool result_z=route==THERON_SEARCH_ZERO || (route==THERON_SEARCH_TAIL_RESULT && z);
    *token=(TheronV1SceneDirectionExecuteSearch){0};
    *out=theron_v1_scene_direction_flow_after_search(fs,irq,s,f,a,result_z,page,size,count);
    return THERON_EXECUTE_YIELD;
}
