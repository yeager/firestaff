#include "theron_v1_scene_direction_coordinates.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_coordinate_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneCoordinateSource *out)
{
    static const uint8_t setup_jp[]={
        0x0a,0xaa,0xbd,0xce,0x77,0x85,0xc5,0xbd,0xcf,0x77,0x85,0xc6};
    static const uint8_t setup_us[]={
        0x0a,0xaa,0xbd,0xdc,0x77,0x85,0xc5,0xbd,0xdd,0x77,0x85,0xc6};
    static const uint8_t loop[]={
        0xc8,0xb1,0xc5,0x85,0xc9,0xc8,0xb1,0xc5,0x85,0xca,
        0xc8,0xb1,0xc5,0xf0,0x3f,0xc9,0xff,0xf0,0xed,0xe0,0x00,0xd0,0x31};
    bool jp=scene_media_jp(md5);
    uint8_t actual[sizeof loop];
    size_t base=jp?0x81800u:0x82000u;
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,base+3u*8192u+
            ((jp?0xd515u:0xd523u)&8191u),actual,sizeof setup_jp) ||
        memcmp(actual,jp?setup_jp:setup_us,sizeof setup_jp) ||
        !scene_media_copy_user(track,size,md5,base+3u*8192u+
            ((jp?0xd539u:0xd547u)&8191u),actual,sizeof loop) ||
        memcmp(actual,loop,sizeof loop)) return false;
    *out=(TheronV1SceneCoordinateSource){true,jp};
    return true;
}

TheronV1SceneCoordinateRoute theron_v1_scene_direction_coordinates(
    const TheronV1SceneCoordinateSource *source,const uint8_t *window,
    size_t size,TheronV1SceneCoordinateResult *out)
{
    uint8_t y=2;
    if (!source || !source->ready || !window || size!=256u || !out)
        return THERON_COORDINATES_INVALID;
    for (unsigned n=1;n<=256u;++n) {
        uint8_t c9=window[++y];
        uint8_t ca=window[++y];
        uint8_t control=window[++y];
        if (control==0xffu) continue;
        *out=(TheronV1SceneCoordinateResult){c9,ca,control,y,(uint16_t)n};
        return control?THERON_COORDINATES_CONTINUE:THERON_COORDINATES_RETURN;
    }
    return THERON_COORDINATES_INVALID;
}

TheronV1SceneCoordinateRoute theron_v1_scene_direction_coordinates_bank(
    const TheronV1SceneCoordinateSource *source, const uint8_t *mpr3,
    size_t size, uint8_t entry, uint16_t *pointer,
    TheronV1SceneCoordinateResult *out)
{
    if (!source || !source->ready || !mpr3 || size!=8192u || !entry ||
        entry>12u || !pointer || !out) return THERON_COORDINATES_INVALID;
    size_t offset=(source->jp?0x17ceu:0x17dcu)+2u*entry;
    uint16_t address=(uint16_t)(mpr3[offset] | (uint16_t)mpr3[offset+1u]<<8);
    if (address<0x6000u || address>0x7f00u) return THERON_COORDINATES_INVALID;
    TheronV1SceneCoordinateResult result;
    TheronV1SceneCoordinateRoute route=theron_v1_scene_direction_coordinates(
        source,mpr3+(address&8191u),256u,&result);
    if (route==THERON_COORDINATES_INVALID) return route;
    *pointer=address;
    *out=result;
    return route;
}
