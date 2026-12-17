#include "theron_v1_scene_object_render.h"

#define RENDER_TAG UINT32_C(0x4f524431)

bool theron_v1_scene_object_render_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneObjectRenderSource *out)
{
    TheronV1SceneObjectRenderSource s={0};
    if (!out || !theron_v1_scene_object_pipeline_read(track,size,md5,&s.object) ||
        !theron_v1_scene_bitmap_source_read(track,size,md5,&s.bitmap) ||
        !theron_v1_scene_row_callback_source_read(track,size,md5,&s.row)) return false;
    s.tag=RENDER_TAG;
    *out=s;
    return true;
}

TheronV1SceneObjectRenderAction theron_v1_scene_object_render_begin(
    const TheronV1SceneObjectRenderSource *s,const TheronV1BitmapBlockBus *b,
    TheronV1SceneMapMpr map,uint16_t caller,uint8_t mpr5,bool decimal,
    TheronV1SceneObjectRender *state,uint16_t *next)
{
    if (!s || s->tag!=RENDER_TAG || !b || !b->map_mpr5 || !state || !next)
        return THERON_OBJECT_RENDER_INVALID;
    TheronV1SceneObjectRender r={0};
    TheronV1SceneObjectDrawRoute route=theron_v1_scene_object_pipeline_begin(
        &s->object,b,map,caller,decimal,&r.object,&mpr5,next);
    if (route==THERON_OBJECT_DRAW_RETURN) {
        *state=r;
        return THERON_OBJECT_RENDER_RETURN;
    }
    if (route!=THERON_OBJECT_DRAW_CALL_C515 ||
        !theron_v1_scene_bitmap_begin(&s->bitmap,b,false,&r.bitmap))
        return THERON_OBJECT_RENDER_INVALID;
    *state=r;
    return THERON_OBJECT_RENDER_TILE;
}

TheronV1SceneObjectRenderAction theron_v1_scene_object_render_tile(
    const TheronV1SceneObjectRenderSource *s,Theron_V1_VdcDevice *vdc,
    const TheronV1BitmapBlockBus *b,TheronV1SceneBitmapMapMpr map,bool decimal,
    TheronV1SceneObjectRender *state)
{
    TheronV1SceneBitmapAction action;
    if (!s || s->tag!=RENDER_TAG || !state || !state->object.awaiting_draw ||
        !theron_v1_scene_bitmap_tile(&s->bitmap,vdc,b,map,decimal,&state->bitmap,&action))
        return THERON_OBJECT_RENDER_INVALID;
    return action==THERON_SCENE_BITMAP_ROW_CALL_C45DD ?
        THERON_OBJECT_RENDER_ROW_CALL : THERON_OBJECT_RENDER_TILE;
}

TheronV1SceneObjectRenderAction theron_v1_scene_object_render_row_resume(
    const TheronV1SceneObjectRenderSource *s,const TheronV1BitmapBlockBus *b,
    bool decimal,TheronV1SceneObjectRender *state,uint16_t *next)
{
    TheronV1SceneBitmapAction action;
    uint8_t mpr5;
    if (!s || s->tag!=RENDER_TAG || !b || !b->map_mpr5 || !state || !next ||
        !state->object.awaiting_draw ||
        !theron_v1_scene_bitmap_row_resume(&s->bitmap,b,decimal,&state->bitmap,&action))
        return THERON_OBJECT_RENDER_INVALID;
    if (action!=THERON_SCENE_BITMAP_DONE) return THERON_OBJECT_RENDER_TILE;
    if (!b->map_mpr5) return THERON_OBJECT_RENDER_INVALID;
    mpr5=state->object.saved_mpr5;
    b->map_mpr5(b->context,mpr5);
    if (theron_v1_scene_object_draw_after_draw(b,&state->object,&mpr5,next)!=
        THERON_OBJECT_DRAW_RETURN) return THERON_OBJECT_RENDER_INVALID;
    return THERON_OBJECT_RENDER_RETURN;
}

TheronV1SceneObjectRenderAction theron_v1_scene_object_render_row_callback(
    const TheronV1SceneObjectRenderSource *s,Theron_V1_VdcDevice *vdc,
    const TheronV1BitmapBlockBus *b,TheronV1SceneBitmapMapMpr map,uint8_t mpr6,
    uint8_t caller_a,uint8_t caller_y,bool decimal,TheronV1SceneObjectRender *state,
    TheronV1SceneRowCallbackResult *result,uint16_t *next)
{
    if (!s || s->tag!=RENDER_TAG || !b || !b->map_mpr5 || !state ||
        !state->object.pending || !state->object.awaiting_draw || !state->bitmap.active ||
        !state->bitmap.row_pending || !next || !result) return THERON_OBJECT_RENDER_INVALID;
    if (!theron_v1_scene_row_callback(&s->row,vdc,b,map,mpr6,caller_a,caller_y,
                                       decimal,result)) return THERON_OBJECT_RENDER_INVALID;
    return theron_v1_scene_object_render_row_resume(s,b,decimal,state,next);
}

TheronV1SceneObjectRenderAction theron_v1_scene_object_render_step(
    const TheronV1SceneObjectRenderSource *s,Theron_V1_VdcDevice *vdc,
    const TheronV1BitmapBlockBus *b,TheronV1SceneBitmapMapMpr map,uint8_t mpr6,
    bool decimal,TheronV1SceneObjectRender *state,uint16_t *next)
{
    if (!s || s->tag!=RENDER_TAG || !b || !b->read || !b->write ||
        !b->map_mpr5 || !vdc || !map || mpr6!=0x69u || decimal || !state ||
        !next || !state->object.pending || !state->object.awaiting_draw ||
        !state->bitmap.active || state->bitmap.row_pending)
        return THERON_OBJECT_RENDER_INVALID;
    static const uint8_t loop[]={0x20,0x18,0xc6,0xc6,0xc4,0xd0,0xf9,0x20};
    for (unsigned i=0;i<sizeof loop;++i)
        if (b->read(b->context,(uint16_t)(0xc522u+i))!=loop[i])
            return THERON_OBJECT_RENDER_INVALID;
    uint16_t p=(uint16_t)(b->read(b->context,0x20a0u) |
        ((unsigned)b->read(b->context,0x20a1u)<<8));
    uint8_t cursor=b->read(b->context,0x2020u);
    bool empty=b->read(b->context,(uint16_t)(p+cursor))==0;
    TheronV1SceneObjectRenderAction a=theron_v1_scene_object_render_tile(
        s,vdc,b,map,false,state);
    if (a==THERON_OBJECT_RENDER_ROW_CALL) {
        /* $C721 leaves A=$21. The last VDC lookup loads Y=$81;
         * the empty $C612 path leaves Y=$20. */
        uint8_t caller_a=b->read(b->context,0x2021u);
        uint8_t caller_y=b->read(b->context,empty?0x2020u:0x2081u);
        TheronV1SceneRowCallbackResult result;
        a=theron_v1_scene_object_render_row_callback(s,vdc,b,map,mpr6,
            caller_a,caller_y,false,state,&result,next);
    }
    if (a==THERON_OBJECT_RENDER_TILE) *next=0xc522u;
    return a;
}
