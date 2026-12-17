#include "theron_v1_scene_post_ground.h"
#include "theron_v1_scene_media_internal.h"

#include "theron_v1_scene_intervening_draw.h"
#include "theron_v1_scene_live_stages.h"
#include <stdlib.h>
#include <string.h>

#define POST_TAG UINT32_C(0x50475231)
#define POST_US_TAG UINT32_C(0x50475232)

static const uint8_t code_0[] = {0xa5,0xda,0xc9,0x01,0xd0,0x14,0x73,0x2b,0x29,0x2e,0x29,0x03,0x00,0x82,0x20,0xdd,0x45,0x02,0xaf,0x20,0xdd,0x45,0xc6,0x67,0x80};
static const uint8_t code_1[] = {0x20,0x3a,0x45,0x01,0x86,0xbb,0xec,0xf3,0x2d,0xf0,0x0c,0xe0,0xff,0xf0,0x09,0xbd,0x77,0x29,0x1d,0x7b,0x29,0xd0,0x01,0x60,0xae};
static const uint8_t code_2[] = {0x20,0x3a,0x45,0x01,0x86,0xbb,0xec,0x39,0x2e,0xf0,0x0c,0xe0,0xff,0xf0,0x09,0xbd,0x77,0x29,0x1d,0x7b,0x29,0xd0,0x01,0x60,0xad,0x39,0x2e,0xc9,0xff};
static const uint8_t code_3[] = {0xad,0x39,0x2e,0xc9,0xff,0xd0,0x05,0x20,0xdd,0x45,0x27,0x09};
static const uint8_t code_4[] = {0xa6,0xbb,0x8e,0x39,0x2e,0xa6,0xbb,0x20,0x10,0xc7,0xae,0x39,0x2e,0xbd,0x57,0x29};

static bool check(const uint8_t *track, size_t size, const char *md5,
    unsigned bank, unsigned address, const uint8_t *expected, size_t length)
{
    uint8_t bytes[64];
    size_t user=0x81800u+(bank-0x68u)*0x2000u+(address&0x1fffu);
    return length<=sizeof bytes && scene_media_copy_user(track,size,md5,user,
        bytes,length) && !memcmp(bytes,expected,length);
}

/* Additional JP draw windows, checked after full image authentication. */
static bool jp_draw_sources(const uint8_t *track,size_t size,const char *md5)
{
    static const struct { unsigned pc,n; uint32_t hash; } spans[]={
        {0xc710,49,UINT32_C(0x6693b255)},
        {0xc81e,64,UINT32_C(0x78ca967c)},
        {0xc85d,61,UINT32_C(0x533a485b)}
    };
    for (size_t i=0;i<sizeof spans/sizeof spans[0];++i) {
        uint8_t bytes[64];
        size_t user=0x81800u+3u*8192u+(spans[i].pc&8191u);
        if (!scene_media_copy_user(track,size,md5,user,bytes,spans[i].n))
            return false;
        uint32_t h=UINT32_C(2166136261);
        for (unsigned j=0;j<spans[i].n;++j)
            h=(h^bytes[j])*UINT32_C(16777619);
        if (h!=spans[i].hash) return false;
    }
    return true;
}

bool theron_v1_scene_post_ground_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1ScenePostGroundSource *out)
{
    if (!out || !scene_media_jp(md5) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    if (!check(track,size,md5,0x6au,0xcdf4u,code_0,sizeof code_0)) return false;
    if (!check(track,size,md5,0x6du,0xcf02u,code_1,sizeof code_1)) return false;
    if (!check(track,size,md5,0x6bu,0xc7c6u,code_2,sizeof code_2)) return false;
    if (!check(track,size,md5,0x6bu,0xc7deu,code_3,sizeof code_3)) return false;
    if (!check(track,size,md5,0x6bu,0xc807u,code_4,sizeof code_4)) return false;
    if (!jp_draw_sources(track,size,md5)) return false;
    out->tag=POST_TAG;
    return true;
}

bool theron_v1_scene_post_ground_initial_jp(
    const TheronV1ScenePostGroundSource *source, TheronV1ScenePostGroundState *state)
{
    if (!source || source->tag!=POST_TAG || !state || state->count_da!=1u ||
        state->selected_2df3!=0u || state->previous_2e39!=0xffu ||
        !state->stage0_bounds) return false;
    /* $CDF9 TII precedes the two far calls. $CF02 returns on X==$2DF3;
     * $C7C6 sees X=0, previous=$FF and nonzero bounds. */
    memcpy(state->new_292e,state->old_292b,3);
    return true;
}

bool theron_v1_scene_post_ground_read_us(const uint8_t *track, size_t size,
    const char *md5, TheronV1ScenePostGroundSource *out)
{
    /* US authenticated bank windows, FNV-1a. The two far-call targets and
     * shadow addresses differ from JP. These checks cover source only. */
    static const struct { unsigned bank, address, length; uint32_t hash; } spans[]={
        {0x6a,0xce07,23,UINT32_C(0xa07159f6)},
        {0x6d,0xcf02,24,UINT32_C(0x7da7fd1e)},
        {0x6b,0xc7d4,28,UINT32_C(0xef3edff5)},
        {0x6b,0xc7ec,11,UINT32_C(0xffd3d40c)},
        {0x6b,0xc815,15,UINT32_C(0x4a4a8f95)},
        {0x6b,0xc71e,49,UINT32_C(0x4200c025)},
        {0x6b,0xc82c,64,UINT32_C(0x318174bc)},
        {0x6b,0xc86b,61,UINT32_C(0x8ba5af32)}
    };
    if (!out || !md5 || (strcmp(md5,THERON_TRACK02_MD5_US_BIN) &&
        strcmp(md5,THERON_TRACK02_MD5_US_ISO)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    for (size_t i=0;i<sizeof spans/sizeof spans[0];++i) {
        uint8_t bytes[64];
        size_t user=0x82000u+(spans[i].bank-0x68u)*8192u+
            (spans[i].address&8191u);
        if (!scene_media_copy_user(track,size,md5,user,bytes,spans[i].length))
            return false;
        uint32_t h=UINT32_C(2166136261);
        for (unsigned j=0;j<spans[i].length;++j)
            h=(h^bytes[j])*UINT32_C(16777619);
        if (h!=spans[i].hash) return false;
    }
    out->tag=POST_US_TAG;
    return true;
}

bool theron_v1_scene_post_ground_initial_us(
    const TheronV1ScenePostGroundSource *source, TheronV1ScenePostGroundStateUS *state)
{
    if (!source || source->tag!=POST_US_TAG || !state || state->count_da!=1u ||
        state->selected_2df4!=0u || state->previous_2e3a!=0xffu ||
        !state->stage0_bounds) return false;
    /* $CE0D copies the same three bytes as JP. US $CF02 returns on
     * X==$2DF4, then $C7D4 sees X=0 and previous=$FF. */
    memcpy(state->new_292e,state->old_292b,3);
    return true;
}

bool theron_v1_scene_post_ground_draw_jp(const TheronV1ScenePostGroundSource *source,
    TheronV1ScenePostGroundState *state, TheronV1ScenePostGroundCountersJP *counters,
    Theron_V1_VdcDevice *device, const TheronV1SceneAssets *assets,
    const TheronV1CompactFont *font, const TheronV1SceneStageTextSource *text,
    const TheronV1SceneStageTextRamJP *ram, const TheronV1SceneStageSlot slots[4],
    uint8_t active_count, uint8_t flags[6], uint8_t direction,
    const uint8_t rows[16])
{
    if (!source || source->tag!=POST_TAG || !state || !counters || !device ||
        !assets || !assets->ready || !font || !font->ready || !text || !text->ready ||
        !ram || !slots || !flags || !rows || active_count!=1u ||
        state->count_da!=1u || state->selected_2df3!=0u ||
        state->previous_2e39!=0xffu || !state->stage0_bounds ||
        state->stage0_bounds!=(uint16_t)(slots[0].bound_2977 |
            (uint16_t)slots[0].bound_297b<<8) || direction>=4u || rows[0] ||
        !memchr(assets->track02_md5,0,sizeof assets->track02_md5) ||
        (strcmp(assets->track02_md5,THERON_TRACK02_MD5_JP_BIN) &&
         strcmp(assets->track02_md5,THERON_TRACK02_MD5_JP_ISO))) return false;
    /* The existing draw owner validates the complete sequence before VWR
     * writes. $C807 commits X to $2E39 before $C710 increments its counters. */
    if (!theron_v1_scene_initial_draw_with_ram_jp(device,assets,font,text,ram,
            slots,active_count,&state->previous_2e39,0,flags,direction,rows))
        return false;
    ++counters->count_2923;
    ++counters->count_2925;
    return true;
}

bool theron_v1_scene_post_ground_draw_us(const TheronV1ScenePostGroundSource *source,
    TheronV1ScenePostGroundStateUS *state, TheronV1ScenePostGroundCountersUS *counters,
    Theron_V1_VdcDevice *device, const TheronV1SceneAssets *assets,
    const TheronV1CompactFont *font, const TheronV1SceneStageTextSource *text,
    const TheronV1SceneStageTextRamUS *ram, const TheronV1SceneStageSlot slots[4],
    uint8_t active_count, uint8_t flags[6], uint8_t direction,
    const uint8_t rows[16])
{
    if (!source || source->tag!=POST_US_TAG || !state || !counters || !device ||
        !assets || !assets->ready || !font || !font->ready || !text || !text->ready ||
        !ram || !slots || !flags || !rows || active_count!=1u ||
        state->count_da!=1u || state->selected_2df4!=0u ||
        state->previous_2e3a!=0xffu || !state->stage0_bounds ||
        state->stage0_bounds!=(uint16_t)(slots[0].bound_2977 |
            (uint16_t)slots[0].bound_297b<<8) || direction>=4u || rows[0] ||
        !memchr(assets->track02_md5,0,sizeof assets->track02_md5) ||
        (strcmp(assets->track02_md5,THERON_TRACK02_MD5_US_BIN) &&
         strcmp(assets->track02_md5,THERON_TRACK02_MD5_US_ISO))) return false;
    /* The existing draw owner validates the complete sequence before VWR
     * writes. $C815 commits X to $2E3A before $C71E increments its counters. */
    if (!theron_v1_scene_initial_draw_with_ram_us(device,assets,font,text,ram,
            slots,active_count,&state->previous_2e3a,0,flags,direction,rows))
        return false;
    ++counters->count_2923;
    ++counters->count_2925;
    return true;
}

static bool redraw_bands(Theron_V1_VdcDevice *device,const TheronV1SceneAssets *assets,
    const TheronV1CompactFont *font,const TheronV1SceneStageTextSource *text,
    const uint8_t *name,const TheronV1SceneStageSlot slots[4],
    uint8_t flags[6],uint8_t direction,const uint8_t rows[16])
{
    uint8_t visibility[4];
    const uint8_t (*surfaces)[8]=(const uint8_t (*)[8])assets->surfaces.entries;
    size_t count=sizeof assets->surfaces.entries/sizeof surfaces[0];
    return theron_v1_scene_stage_visibility(slots,1,visibility) &&
        theron_v1_scene_stage_bands_to_vdc(device,0,surfaces,count,&assets->stage_bands) &&
        theron_v1_scene_stage_text_draw(device,text,&assets->surfaces,font,0,name,8u) &&
        theron_v1_scene_neighbors_to_vdc(device,0,visibility,flags,surfaces,count,
                                          &assets->neighbors) &&
        theron_v1_scene_intervening_draw_to_vdc(device,assets,font,0,direction,rows);
}

static bool redraw_checked(Theron_V1_VdcDevice *device,const TheronV1SceneAssets *assets,
    const TheronV1CompactFont *font,const TheronV1SceneStageTextSource *text,
    const uint8_t *name,const TheronV1SceneStageSlot slots[4],
    uint8_t flags[6],uint8_t direction,const uint8_t rows[16])
{
    Theron_V1_VdcDevice *trial=malloc(sizeof *trial);
    if (!trial) return false;
    *trial=*device;
    trial->vwr_observer=NULL;
    trial->vwr_observer_context=NULL;
    uint8_t trial_flags[6];
    memcpy(trial_flags,flags,sizeof trial_flags);
    bool valid=redraw_bands(trial,assets,font,text,name,slots,trial_flags,direction,rows);
    free(trial);
    return valid && redraw_bands(device,assets,font,text,name,slots,flags,direction,rows);
}

static bool redraw_inputs(const Theron_V1_VdcDevice *device,const TheronV1SceneAssets *assets,
    const TheronV1CompactFont *font,const TheronV1SceneStageTextSource *text,
    const void *ram,const TheronV1SceneStageSlot *slots,uint8_t count,
    const uint8_t *flags,uint8_t direction,const uint8_t *rows,bool jp)
{
    if (!device || !assets || !assets->ready || !font || !font->ready ||
        !text || !text->ready || !ram || !slots || count!=1u || !flags ||
        !rows || rows[0] || direction>=4u ||
        !memchr(assets->track02_md5,0,sizeof assets->track02_md5)) return false;
    const char *md5=assets->track02_md5;
    return jp ? (!strcmp(md5,THERON_TRACK02_MD5_JP_BIN) ||
                 !strcmp(md5,THERON_TRACK02_MD5_JP_ISO)) :
                (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) ||
                 !strcmp(md5,THERON_TRACK02_MD5_US_ISO));
}

bool theron_v1_scene_post_ground_redraw_jp(const TheronV1ScenePostGroundSource *source,
    TheronV1ScenePostGroundState *state,TheronV1ScenePostGroundCountersJP *counters,
    Theron_V1_VdcDevice *device,const TheronV1SceneAssets *assets,
    const TheronV1CompactFont *font,const TheronV1SceneStageTextSource *text,
    const TheronV1SceneStageTextRamJP *ram,const TheronV1SceneStageSlot slots[4],
    uint8_t count,uint8_t flags[6],uint8_t direction,const uint8_t rows[16])
{
    TheronV1SceneStageTextMeasure measure;
    if (!source || source->tag!=POST_TAG || !state || !counters ||
        !redraw_inputs(device,assets,font,text,ram,slots,count,flags,direction,rows,true) ||
        state->count_da!=1u || state->selected_2df3!=0u || state->previous_2e39!=0u ||
        !state->stage0_bounds || state->stage0_bounds!=(uint16_t)(slots[0].bound_2977 |
            (uint16_t)slots[0].bound_297b<<8) ||
        !theron_v1_scene_stage_text_measure_jp(text,ram,0,&measure) ||
        !redraw_checked(device,assets,font,text,ram->bytes,slots,flags,direction,rows))
        return false;
    ++counters->count_2923;
    ++counters->count_2925;
    return true;
}

bool theron_v1_scene_post_ground_redraw_us(const TheronV1ScenePostGroundSource *source,
    TheronV1ScenePostGroundStateUS *state,TheronV1ScenePostGroundCountersUS *counters,
    Theron_V1_VdcDevice *device,const TheronV1SceneAssets *assets,
    const TheronV1CompactFont *font,const TheronV1SceneStageTextSource *text,
    const TheronV1SceneStageTextRamUS *ram,const TheronV1SceneStageSlot slots[4],
    uint8_t count,uint8_t flags[6],uint8_t direction,const uint8_t rows[16])
{
    TheronV1SceneStageTextMeasureUS measure;
    if (!source || source->tag!=POST_US_TAG || !state || !counters ||
        !redraw_inputs(device,assets,font,text,ram,slots,count,flags,direction,rows,false) ||
        state->count_da!=1u || state->selected_2df4!=0u || state->previous_2e3a!=0u ||
        !state->stage0_bounds || state->stage0_bounds!=(uint16_t)(slots[0].bound_2977 |
            (uint16_t)slots[0].bound_297b<<8) ||
        !theron_v1_scene_stage_text_measure_us(text,ram,0,&measure) ||
        !redraw_checked(device,assets,font,text,ram->bytes,slots,flags,direction,rows))
        return false;
    ++counters->count_2923;
    ++counters->count_2925;
    return true;
}
