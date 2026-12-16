#ifndef THERON_V1_SCENE_DRAW_JP_OWNED_H
#define THERON_V1_SCENE_DRAW_JP_OWNED_H

#include "theron_v1_scene_draw_jp.h"

/* Fully value-owned, copyable profile data. The borrowed BIOS pointer in
 * draw is cleared before publication. No caller buffer is retained. */
typedef struct {
    TheronV1SceneDrawJpSource draw;
    TheronV1SceneDrawRecordSource records;
    TheronV1SceneJpGlyphCache glyphs;
    uint32_t tag;
} TheronV1SceneDrawJpOwned;

bool theron_v1_scene_draw_jp_owned_read(const uint8_t *,size_t,const char *,
    const uint8_t *system_card,size_t,TheronV1SceneDrawJpOwned *);

/* At the live $5C76 dispatch boundary, use the caller's selector, mapped
 * page $8000 and cursor. $40 is reported separately without drawing. */
TheronV1SceneDrawRecordRoute theron_v1_scene_draw_jp_owned_record(
    const TheronV1SceneDrawJpOwned *,uint8_t selector,
    const uint8_t *page4,size_t page4_size,uint8_t base_0000,bool decimal_mode,
    const uint8_t *live_surface_0c,size_t surface_size,
    const TheronV1SceneDrawJpLive *,Theron_V1_VdcDevice *);
#endif
