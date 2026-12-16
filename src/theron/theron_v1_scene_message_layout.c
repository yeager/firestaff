#include "theron_v1_scene_message_layout.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

bool theron_v1_scene_message_layout_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneMessageLayout *out)
{
    static const uint8_t split[]={
        0x82,0xbd,0xf3,0x27,0xf0,0x0c,0xc9,0x0a,0xd0,0x05,
        0xe6,0xbb,0x9e,0xf3,0x27,0xe8,0x80,0xef,0xac,0x76,0x28,0xb9
    };
    static const uint8_t row[] ={0xa5,0xba,0xaa,0x18,0x69,0xf3};
    static const uint8_t jp_draw[]={0x20,0x93,0x5e};
    static const uint8_t us_draw[]={0x20,0x60,0x5e};
    TheronV1SceneMessageLayout result={0};
    uint8_t code[sizeof split];
    size_t base;
    if (!track || !md5 || !out) return false;
    if (scene_media_jp(md5)) { result.jp=true; base=0x81800u; }
    else if (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5))
        base=0x82000u;
    else return false;
    if (!theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    size_t bank=base+2u*8192u;
    if (!scene_media_copy_user(track,size,md5,bank+0x300u,code,sizeof split) ||
        memcmp(code,split,sizeof split) ||
        !scene_media_copy_user(track,size,md5,bank+0x32au,code,sizeof row) ||
        memcmp(code,row,sizeof row) ||
        !scene_media_copy_user(track,size,md5,bank+(result.jp?0x352u:0x34cu),
                               code,sizeof jp_draw) ||
        memcmp(code,result.jp?jp_draw:us_draw,sizeof jp_draw))
        return false;
    result.x_count=result.jp?8u:15u;
    result.y_count=result.jp?4u:8u;
    result.row_step=result.jp?0x12u:0x07u;
    if (!scene_media_copy_user(track,size,md5,bank+(result.jp?0x376u:0x371u),
                               result.x,result.x_count) ||
        !scene_media_copy_user(track,size,md5,bank+(result.jp?0x372u:0x369u),
                               result.y,result.y_count))
        return false;
    result.ready=true; *out=result;
    return true;
}

bool theron_v1_scene_message_plan(const TheronV1SceneMessageLayout *layout,
    const TheronV1SceneRecordStreams *streams, unsigned index,
    TheronV1SceneMessagePlan *out)
{
    if (!layout || !layout->ready || !streams || !streams->ready || !out ||
        index>=17u || !streams->valid[index] || !streams->length[index] ||
        streams->length[index]>254u) return false;
    unsigned n=streams->length[index];
    const uint8_t *text=streams->bytes[index];
    if (text[n] || text[n+1u]) return false;
    TheronV1SceneMessagePlan result={0};
    unsigned newline=0;
    for (unsigned i=0;i<n;++i) {
        if (!text[i]) return false;
        result.scratch[i]=text[i];
        if (text[i]==0x0au) { result.scratch[i]=0; ++newline; }
    }
    unsigned count=newline+(text[n-1u]!=0x0au);
    if (!count || count>=layout->y_count || count>7u) return false;
    result.line_count=(uint8_t)count;
    result.bb_after=(uint8_t)(2u+newline);
    uint8_t y=layout->y[count];
    unsigned offset=0;
    for (unsigned line=0;line<count;++line) {
        unsigned end=offset;
        while (end<n && result.scratch[end]) ++end;
        unsigned glyphs=0;
        for (unsigned p=offset;p<end;) {
            uint8_t c=result.scratch[p++];
            if (layout->jp && (c&0x80u)) {
                if (p>=end) return false;
                ++p;
            }
            ++glyphs;
        }
        if (glyphs>=layout->x_count) return false;
        result.lines[line]=(TheronV1SceneMessageLine){
            (uint16_t)(0x27f3u+offset),layout->x[glyphs],y,(uint8_t)glyphs
        };
        y=(uint8_t)(y+layout->row_step);
        offset=end+1u;
    }
    *out=result;
    return true;
}
