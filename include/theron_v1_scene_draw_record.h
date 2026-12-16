#ifndef THERON_V1_SCENE_DRAW_RECORD_H
#define THERON_V1_SCENE_DRAW_RECORD_H

#include "theron_v1_scene_draw_dispatch.h"

typedef struct {
    TheronV1SceneDrawDispatchSource dispatch;
    uint32_t tag;
    bool jp;
} TheronV1SceneDrawRecordSource;

/* Authenticate the regional $5C76..$5CB2 continuation, copy routine,
 * $5DE1/$5DE3 setup and $5E93/$5E60 renderer entry. */
bool theron_v1_scene_draw_record_read(const uint8_t *,size_t,const char *,
    TheronV1SceneDrawRecordSource *);

typedef enum {
    THERON_DRAW_RECORD_INVALID=-1,
    THERON_DRAW_RECORD_SPECIAL_40,
    THERON_DRAW_RECORD_RENDER
} TheronV1SceneDrawRecordRoute;

typedef struct {
    uint16_t source_8a, text_operand_5cb7;
    uint8_t mpr2, surface_07, color_09;
    uint16_t renderer;
    size_t written;
} TheronV1SceneDrawRecordResult;

/* Enter after $5BE4 returns to $5C76/$5C78, following the clear.
 * selector is the live A result. page4 is the live $8000..$9FFF
 * window used for the indexed pointer and source record. The selected
 * pointer and bytes must match the authenticated initial data. Ordinary
 * records are copied to the caller's $27F3 buffer including the NUL.
 * The result projects $8A/$8B, the $5CB7 operand, MPR2 and $07/$09
 * before the renderer call. The caller owns those writes and the call.
 * $40 requests the separate $52FC/$5D97 path and writes nothing.
 * Invalid input leaves scratch and out unchanged. */
TheronV1SceneDrawRecordRoute theron_v1_scene_draw_record_prepare(
    const TheronV1SceneDrawRecordSource *,uint8_t selector,
    const uint8_t *page4,size_t page4_size,uint8_t base_0000,bool decimal_mode,
    uint8_t *scratch,size_t capacity,TheronV1SceneDrawRecordResult *out);

#endif
