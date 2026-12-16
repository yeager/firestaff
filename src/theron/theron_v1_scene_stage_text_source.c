#include "theron_v1_scene_stage_text_source.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_rect_draw.h"
#include "theron_v1_scene_stage_text.h"

#include <string.h>

static bool read_at(const uint8_t *track, size_t size, const char *md5,
    size_t base, unsigned bank, unsigned address, uint8_t *out, size_t n)
{
    return scene_media_copy_user(track, size, md5,
        base + (bank - 0x68u) * 8192u + (address & 8191u), out, n);
}

bool theron_v1_scene_stage_text_source_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneStageTextSource *out)
{
    static const uint8_t selector_code[] = {
        0x0a,0xa8,0xb9,0xf1,0xdd,0x85,0x8a,0xb9,0xf2,0xdd,0x85,0x8b,
        0xb9,0xf9,0xdd,0x85,0x8c,0xb9,0xfa,0xdd,0x85,0x8d
    };
    static const uint8_t jp_call[] = {0x20,0xdd,0x45,0xb3,0xdd,0x60};
    static const uint8_t us_call[] = {0x20,0xe3,0x45,0xb3,0xdd,0x60};
    static const uint8_t jp_cursor[] = {0xa5,0x9d,0x29,0xf8,0x64,0x97,0x0a,0x26,0x97};
    static const uint8_t us_cursor[] = {0xa5,0x9d,0x29,0xf8,0x64,0x97,0x0a,0x26,0x97};
    uint8_t call[sizeof jp_call], code[sizeof selector_code], cursor[sizeof jp_cursor];
    uint8_t pointers[16], inline_x[4], inline_header[2], advance[6];
    TheronV1SceneStageTextSource result = {0};
    size_t base;
    bool jp;
    if (!track || !md5 || !out || !size || size > 128u*1024u*1024u ||
        !theron_v1_track02_raw_bytes_match_md5(track, size, md5))
        return false;
    if (scene_media_jp(md5)) { jp = true; base = 0x81800u; }
    else if (!strcmp(md5, THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5))
        { jp = false; base = 0x82000u; }
    else return false;
    if (!read_at(track,size,md5,base,0x68,jp?0x5d97:0x5d99,call,sizeof call) ||
        memcmp(call,jp?jp_call:us_call,sizeof call) ||
        !read_at(track,size,md5,base,0x6e,0xddb3,code,sizeof code) ||
        memcmp(code,selector_code,sizeof code) ||
        !read_at(track,size,md5,base,0x6e,0xddf1,pointers,sizeof pointers) ||
        !read_at(track,size,md5,base,0x6b,jp?0xc7c2:0xc7d0,inline_x,sizeof inline_x) ||
        !read_at(track,size,md5,base,0x6b,jp?0xc76e:0xc77c,inline_header,sizeof inline_header) ||
        inline_header[0] != 0 || inline_header[1] != 2 ||
        !read_at(track,size,md5,base,0x71,jp?0xa474:0xa2f7,advance,sizeof advance) ||
        memcmp(advance,(const uint8_t[]){0xa9,0x06,0x85,0xa0,0x64,0xa3},sizeof advance) ||
        !read_at(track,size,md5,base,0x71,jp?0xa42f:0xa2b2,cursor,sizeof cursor) ||
        memcmp(cursor,jp?jp_cursor:us_cursor,sizeof cursor))
        return false;
    /* $45DD maps the $B3,$DD call to bank $6E. $DDB3 doubles
     * the stage index and reads the two interleaved word tables. */
    for (unsigned i=0; i<4; ++i) {
        result.text_pointer[i]=(uint16_t)(pointers[2*i] | ((uint16_t)pointers[2*i+1]<<8));
        result.auxiliary_pointer[i]=(uint16_t)(pointers[8+2*i] | ((uint16_t)pointers[9+2*i]<<8));
        result.x[i]=inline_x[i];
    }
    result.ready=true;
    *out=result;
    return true;
}

bool theron_v1_scene_stage_text_cursor(const TheronV1SceneStageTextSource *source,
    const TheronV1SceneSurfaces *surfaces, uint8_t stage,
    TheronV1SceneStageTextCursor *out)
{
    TheronV1RectSurface surface;
    TheronV1SceneStageTextCursor result;
    if (!source || !source->ready || !surfaces || !out || stage >= 4u ||
        !theron_v1_rect_surface_decode(surfaces->entries[8],&surface))
        return false;
    /* $A47D stores X/Y as $9D/$9E. For this inline command they
     * are the patched first byte and the parser offset 2.
     * $A421 adds (X & $F8)*2 and Y/8 rows to the surface base. */
    unsigned x=source->x[stage], y=2u;
    size_t word=(size_t)surface.base_word + ((x & 0xf8u)*2u) +
                (y/8u)*(size_t)surface.row_stride_words;
    if (word >= THERON_V1_VDC_VRAM_WORDS) return false;
    result.text_pointer=source->text_pointer[stage];
    result.auxiliary_pointer=source->auxiliary_pointer[stage];
    result.tile_word=(uint16_t)word;
    result.row_stride=surface.row_stride_words;
    result.x_offset=(uint8_t)(x & 7u);
    result.y_offset=(uint8_t)(y & 7u);
    result.color=8u;
    result.advance=6u;
    *out=result;
    return true;
}

bool theron_v1_scene_stage_text_draw(Theron_V1_VdcDevice *device,
    const TheronV1SceneStageTextSource *source,
    const TheronV1SceneSurfaces *surfaces, const TheronV1CompactFont *font,
    uint8_t stage, const uint8_t *text, size_t capacity)
{
    TheronV1SceneStageTextCursor cursor;
    if (!theron_v1_scene_stage_text_cursor(source, surfaces, stage, &cursor))
        return false;
    return theron_v1_scene_stage_text_to_vdc(device, font, text, capacity,
        cursor.tile_word, cursor.row_stride, cursor.x_offset, cursor.y_offset,
        cursor.color);
}
