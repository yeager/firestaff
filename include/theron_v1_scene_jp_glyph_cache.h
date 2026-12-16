#ifndef THERON_V1_SCENE_JP_GLYPH_CACHE_H
#define THERON_V1_SCENE_JP_GLYPH_CACHE_H

#include <stdbool.h>
#include <stdint.h>

enum { THERON_V1_JP_SCENE_GLYPH_CAPACITY = 256 };
#define THERON_V1_JP_SCENE_GLYPH_CACHE_TAG UINT32_C(0x4a474331)

/* Value-owned raw BIOS glyphs used by the authenticated ordinary records.
 * Keys are the original one-byte character << 8 or the two-byte pair. */
typedef struct {
    uint16_t keys[THERON_V1_JP_SCENE_GLYPH_CAPACITY];
    uint8_t rows[THERON_V1_JP_SCENE_GLYPH_CAPACITY][32];
    uint16_t count;
    char track02_md5[33];
    uint32_t tag;
} TheronV1SceneJpGlyphCache;

bool theron_v1_scene_jp_glyph_cache_get(const TheronV1SceneJpGlyphCache *,
    uint8_t first,uint8_t second,uint8_t rows[32]);
#endif
