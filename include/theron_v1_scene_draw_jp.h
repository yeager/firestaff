#ifndef THERON_V1_SCENE_DRAW_JP_H
#define THERON_V1_SCENE_DRAW_JP_H

#include "theron_v1_scene_draw_record.h"
#include "theron_v1_scene_jp_bios_glyph.h"
#include "theron_v1_jp_bios_glyph_vdc.h"
#include "theron_v1_compact_font.h"
#include "theron_v1_scene_jp_glyph_cache.h"

typedef struct {
    TheronV1SceneJpBiosGlyphSource bios;
    TheronV1JpBiosGlyphVdcSource compositor;
    TheronV1CompactFont compact;
    uint8_t surface_0c[8];
    char track02_md5[33];
    uint32_t tag;
} TheronV1SceneDrawJpSource;

/* Retains a borrowed immutable System Card view and authenticated game
 * data. Keep the firmware buffer alive and unchanged while the view is used. */
bool theron_v1_scene_draw_jp_read(const uint8_t *,size_t,const char *,
    const uint8_t *system_card,size_t,TheronV1SceneDrawJpSource *);

typedef struct {
    /* Live at $71:A47D, with $2875, $A3 and $5E6F respectively. */
    uint8_t x,y,mask_2875,flags_a3,fixed_5e6f;
} TheronV1SceneDrawJpLive;

/* Render a prepared ordinary $5E93 record on surface $0C, color $80.
 * Supports compact single bytes and BIOS Shift-JIS pairs. Control codes,
 * alternate glyph paths, wrapping, and live CPU/timing effects remain
 * caller-owned. Invalid or unsupported input leaves the device unchanged. */
bool theron_v1_scene_draw_jp_to_vdc(const TheronV1SceneDrawJpSource *,
    const TheronV1SceneDrawRecordResult *,const uint8_t *scratch,size_t scratch_size,
    const uint8_t *live_surface_0c,size_t surface_size,
    const TheronV1SceneDrawJpLive *,Theron_V1_VdcDevice *);

/* The cached variant uses value-owned glyph rows and never accesses the
 * borrowed firmware view in source. Cache and source must share a Track 02. */
bool theron_v1_scene_draw_jp_cached_to_vdc(const TheronV1SceneDrawJpSource *,
    const TheronV1SceneJpGlyphCache *,const TheronV1SceneDrawRecordResult *,
    const uint8_t *scratch,size_t scratch_size,const uint8_t *live_surface_0c,
    size_t surface_size,const TheronV1SceneDrawJpLive *,Theron_V1_VdcDevice *);

#endif
