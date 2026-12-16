#include "theron_v1_scene_draw_jp_owned.h"

#include <string.h>

#define OWNED_TAG UINT32_C(0x4a4f5731)

bool theron_v1_scene_jp_glyph_cache_get(const TheronV1SceneJpGlyphCache *cache,
    uint8_t first,uint8_t second,uint8_t rows[32])
{
    if (!cache || cache->tag!=THERON_V1_JP_SCENE_GLYPH_CACHE_TAG ||
        cache->count>THERON_V1_JP_SCENE_GLYPH_CAPACITY || !rows) return false;
    uint16_t key=(uint16_t)((uint16_t)first<<8u)|(first&0x80u?second:0u);
    for (unsigned i=0;i<cache->count;++i) if (cache->keys[i]==key) {
        memcpy(rows,cache->rows[i],32u);
        return true;
    }
    return false;
}

static bool retain(TheronV1SceneJpGlyphCache *cache,
    const TheronV1SceneJpBiosGlyphSource *bios,uint8_t first,uint8_t second)
{
    uint8_t rows[32];
    uint16_t key=(uint16_t)((uint16_t)first<<8u)|(first&0x80u?second:0u);
    for (unsigned i=0;i<cache->count;++i) if (cache->keys[i]==key) return true;
    if (cache->count>=THERON_V1_JP_SCENE_GLYPH_CAPACITY ||
        !theron_v1_scene_jp_bios_glyph(bios,first,second,1u,rows)) return false;
    unsigned i=cache->count++;
    cache->keys[i]=key;
    memcpy(cache->rows[i],rows,sizeof rows);
    return true;
}

bool theron_v1_scene_draw_jp_owned_read(const uint8_t *track,size_t size,
    const char *md5,const uint8_t *card,size_t card_size,TheronV1SceneDrawJpOwned *out)
{
    TheronV1SceneDrawJpOwned result={0};
    if (!out || !theron_v1_scene_draw_jp_read(track,size,md5,card,card_size,
            &result.draw) ||
        !theron_v1_scene_draw_record_read(track,size,md5,&result.records) ||
        !result.records.jp) return false;
    /* Retain only glyphs referenced by the authenticated ordinary records.
     * An unreferenced live byte is rejected by the cached renderer. */
    for (unsigned selector=0;selector<THERON_SCENE_DRAW_DISPATCH_ENTRIES;++selector) {
        const uint8_t *record;
        size_t length;
        if (selector==0x40u) continue;
        if (!theron_v1_scene_draw_dispatch_record(&result.records.dispatch,
                (uint8_t)selector,&record,&length)) return false;
        for (size_t i=0;i<length;) {
            uint8_t first=record[i++], second=0;
            if (first<0x20u) return false;
            if (first&0x80u) {
                if (i>=length) return false;
                second=record[i++];
            }
            if (!retain(&result.glyphs,&result.draw.bios,first,second)) return false;
        }
    }
    memcpy(result.glyphs.track02_md5,md5,33u);
    result.glyphs.tag=THERON_V1_JP_SCENE_GLYPH_CACHE_TAG;
    memset(&result.draw.bios,0,sizeof result.draw.bios);
    result.tag=OWNED_TAG;
    *out=result;
    return true;
}

TheronV1SceneDrawRecordRoute theron_v1_scene_draw_jp_owned_record(
    const TheronV1SceneDrawJpOwned *source,uint8_t selector,
    const uint8_t *page4,size_t page4_size,uint8_t base,bool decimal,
    const uint8_t *surface,size_t surface_size,const TheronV1SceneDrawJpLive *live,
    Theron_V1_VdcDevice *device)
{
    uint8_t scratch[256];
    TheronV1SceneDrawRecordResult prepared;
    if (!source || source->tag!=OWNED_TAG) return THERON_DRAW_RECORD_INVALID;
    TheronV1SceneDrawRecordRoute route=theron_v1_scene_draw_record_prepare(
        &source->records,selector,page4,page4_size,base,decimal,scratch,
        sizeof scratch,&prepared);
    if (route!=THERON_DRAW_RECORD_RENDER) return route;
    return theron_v1_scene_draw_jp_cached_to_vdc(&source->draw,&source->glyphs,
        &prepared,scratch,sizeof scratch,surface,surface_size,live,device)
        ? THERON_DRAW_RECORD_RENDER : THERON_DRAW_RECORD_INVALID;
}
