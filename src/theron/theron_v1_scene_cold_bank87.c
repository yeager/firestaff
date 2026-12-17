#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

bool theron_v1_scene_cold_bank87_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBank87 *out)
{
    static const uint8_t jp_call[] = {0x20,0xdf,0xc1,0xec,0x7d,0x01,0x82};
    static const uint8_t us_call[] = {0x20,0xdf,0xc1,0xde,0x7c,0x01,0x82};
    uint8_t code[sizeof jp_call];
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    TheronV1SceneColdBank87 result = {0};
    if (!out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,(jp ? 0x81800u : 0x82000u)+0x167u,code,sizeof code) ||
        memcmp(code,jp ? jp_call : us_call,sizeof code) ||
        !scene_media_copy_user(track,size,md5,(jp ? 0x81800u : 0x82000u)+31u*8192u,
                               result.bytes,sizeof result.bytes)) return false;
    memcpy(result.track02_md5,md5,33u);
    result.ready=true;
    *out=result;
    return true;
}

bool theron_v1_scene_cold_banks84_86_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBanks84To86 *out)
{
    static const uint8_t jp_call[] = {0x20,0xdf,0xc1,0xec,0x7d,0x01,0x82};
    static const uint8_t us_call[] = {0x20,0xdf,0xc1,0xde,0x7c,0x01,0x82};
    uint8_t code[sizeof jp_call];
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    TheronV1SceneColdBanks84To86 result = {0};
    size_t base=jp ? 0x81800u : 0x82000u;
    if (!out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,base+0x167u,code,sizeof code) ||
        memcmp(code,jp ? jp_call : us_call,sizeof code) ||
        !scene_media_copy_user(track,size,md5,base+28u*8192u,
                               (uint8_t *)&result.bytes,sizeof result.bytes))
        return false;
    memcpy(result.track02_md5,md5,33u);
    result.ready=true;
    *out=result;
    return true;
}

bool theron_v1_scene_cold_banks80_83_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBanks80To83 *out)
{
    static const uint8_t jp_call[] = {0x20,0xdf,0xc1,0xec,0x7d,0x01,0x82};
    static const uint8_t us_call[] = {0x20,0xdf,0xc1,0xde,0x7c,0x01,0x82};
    uint8_t code[sizeof jp_call];
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    TheronV1SceneColdBanks80To83 result = {0};
    size_t base=jp ? 0x81800u : 0x82000u;
    if (!out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,base+0x167u,code,sizeof code) ||
        memcmp(code,jp ? jp_call : us_call,sizeof code) ||
        !scene_media_copy_user(track,size,md5,base+24u*8192u,
                               (uint8_t *)&result.bytes,sizeof result.bytes))
        return false;
    memcpy(result.track02_md5,md5,33u);
    result.ready=true;
    *out=result;
    return true;
}

bool theron_v1_scene_cold_banks7c_7f_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBanks7CTo7F *out)
{
    static const uint8_t jp_call[] = {0x20,0xdf,0xc1,0xec,0x7d,0x01,0x82};
    static const uint8_t us_call[] = {0x20,0xdf,0xc1,0xde,0x7c,0x01,0x82};
    uint8_t code[sizeof jp_call];
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    TheronV1SceneColdBanks7CTo7F result = {0};
    size_t base=jp ? 0x81800u : 0x82000u;
    if (!out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,base+0x167u,code,sizeof code) ||
        memcmp(code,jp ? jp_call : us_call,sizeof code) ||
        !scene_media_copy_user(track,size,md5,base+20u*8192u,
                               (uint8_t *)&result.bytes,sizeof result.bytes))
        return false;
    memcpy(result.track02_md5,md5,33u);
    result.ready=true;
    *out=result;
    return true;
}

bool theron_v1_scene_cold_banks78_7b_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBanks78To7B *out)
{
    static const uint8_t jp_call[] = {0x20,0xdf,0xc1,0xec,0x7d,0x01,0x82};
    static const uint8_t us_call[] = {0x20,0xdf,0xc1,0xde,0x7c,0x01,0x82};
    uint8_t code[sizeof jp_call];
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    TheronV1SceneColdBanks78To7B result = {0};
    size_t base=jp ? 0x81800u : 0x82000u;
    if (!out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,base+0x167u,code,sizeof code) ||
        memcmp(code,jp ? jp_call : us_call,sizeof code) ||
        !scene_media_copy_user(track,size,md5,base+16u*8192u,
                               (uint8_t *)&result.bytes,sizeof result.bytes))
        return false;
    memcpy(result.track02_md5,md5,33u);
    result.ready=true;
    *out=result;
    return true;
}

bool theron_v1_scene_cold_banks74_77_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBanks74To77 *out)
{
    static const uint8_t jp_call[] = {0x20,0xdf,0xc1,0xec,0x7d,0x01,0x82};
    static const uint8_t us_call[] = {0x20,0xdf,0xc1,0xde,0x7c,0x01,0x82};
    uint8_t code[sizeof jp_call];
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    TheronV1SceneColdBanks74To77 result = {0};
    size_t base=jp ? 0x81800u : 0x82000u;
    if (!out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,base+0x167u,code,sizeof code) ||
        memcmp(code,jp ? jp_call : us_call,sizeof code) ||
        !scene_media_copy_user(track,size,md5,base+12u*8192u,
                               (uint8_t *)&result.bytes,sizeof result.bytes))
        return false;
    memcpy(result.track02_md5,md5,33u);
    result.ready=true;
    *out=result;
    return true;
}

bool theron_v1_scene_cold_banks70_73_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBanks70To73 *out)
{
    static const uint8_t jp_call[] = {0x20,0xdf,0xc1,0xec,0x7d,0x01,0x82};
    static const uint8_t us_call[] = {0x20,0xdf,0xc1,0xde,0x7c,0x01,0x82};
    uint8_t code[sizeof jp_call];
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    TheronV1SceneColdBanks70To73 result = {0};
    size_t base=jp ? 0x81800u : 0x82000u;
    if (!out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,base+0x167u,code,sizeof code) ||
        memcmp(code,jp ? jp_call : us_call,sizeof code) ||
        !scene_media_copy_user(track,size,md5,base+8u*8192u,
                               (uint8_t *)&result.bytes,sizeof result.bytes))
        return false;
    memcpy(result.track02_md5,md5,33u);
    result.ready=true;
    *out=result;
    return true;
}

bool theron_v1_scene_cold_banks6c_6f_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBanks6CTo6F *out)
{
    static const uint8_t jp_call[] = {0x20,0xdf,0xc1,0xec,0x7d,0x01,0x82};
    static const uint8_t us_call[] = {0x20,0xdf,0xc1,0xde,0x7c,0x01,0x82};
    uint8_t code[sizeof jp_call];
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    TheronV1SceneColdBanks6CTo6F result = {0};
    size_t base=jp ? 0x81800u : 0x82000u;
    if (!out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,base+0x167u,code,sizeof code) ||
        memcmp(code,jp ? jp_call : us_call,sizeof code) ||
        !scene_media_copy_user(track,size,md5,base+4u*8192u,
                               (uint8_t *)&result.bytes,sizeof result.bytes))
        return false;
    memcpy(result.track02_md5,md5,33u);
    result.ready=true;
    *out=result;
    return true;
}

bool theron_v1_scene_cold_banks68_6b_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBanks68To6B *out)
{
    static const uint8_t jp_call[] = {0x20,0xdf,0xc1,0xec,0x7d,0x01,0x82};
    static const uint8_t us_call[] = {0x20,0xdf,0xc1,0xde,0x7c,0x01,0x82};
    uint8_t code[sizeof jp_call];
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    TheronV1SceneColdBanks68To6B result = {0};
    size_t base=jp ? 0x81800u : 0x82000u;
    if (!out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,base+0x167u,code,sizeof code) ||
        memcmp(code,jp ? jp_call : us_call,sizeof code) ||
        !scene_media_copy_user(track,size,md5,base,
                               (uint8_t *)&result.bytes,sizeof result.bytes))
        return false;
    memcpy(result.track02_md5,md5,33u);
    result.ready=true;
    *out=result;
    return true;
}

bool theron_v1_scene_cold_bootstrap_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBootstrap *out)
{
    TheronV1SceneColdBootstrap result = {0};
    if (!out || !md5 ||
        (!scene_media_jp(md5) && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,0x1d1800u+(scene_media_jp(md5) ? 224u : 225u)*2048u,result.bytes,sizeof result.bytes))
        return false;
    memcpy(result.track02_md5,md5,33u);
    result.ready=true;
    *out=result;
    return true;
}
