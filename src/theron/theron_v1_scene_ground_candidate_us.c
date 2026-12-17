#include "theron_v1_scene_ground_candidate_us.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_scene_world_source_internal.h"

#define CANDIDATE_TAG UINT32_C(0x47435531)

bool theron_v1_scene_ground_candidate_read_us(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneGroundCandidateUS *out)
{
    /* US bank $68, not the unrelated static stage-two $5039 occurrence.
     * FNV-1a spans correspond to the bound-check, column walk, wrapper,
     * and adjacent mapper entry. They qualify source bytes only. */
    static const struct { unsigned pc,n; uint32_t hash; } spans[]={
        {0x4fc0,7,UINT32_C(0x21c4c4cf)},
        {0x4fc7,64,UINT32_C(0x2cbca47a)},
        {0x5007,50,UINT32_C(0xf7362e58)},
        {0x5039,45,UINT32_C(0xfb3a5566)},
        {0x50cc,44,UINT32_C(0x39eb8401)}
    };
    if (!track || !md5 || !out ||
        (strcmp(md5,THERON_TRACK02_MD5_US_BIN) &&
         strcmp(md5,THERON_TRACK02_MD5_US_ISO)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    for (size_t i=0;i<sizeof spans/sizeof spans[0];++i) {
        uint8_t bytes[64];
        if (!scene_media_copy_user(track,size,md5,0x82000u+(spans[i].pc&8191u),
                bytes,spans[i].n)) return false;
        uint32_t h=UINT32_C(2166136261);
        for (unsigned j=0;j<spans[i].n;++j)
            h=(h^bytes[j])*UINT32_C(16777619);
        if (h!=spans[i].hash) return false;
    }
    TheronV1SceneGroundCandidateUS r={.tag=CANDIDATE_TAG};
    memcpy(r.track02_md5,md5,33);
    *out=r;
    return true;
}

bool theron_v1_scene_ground_candidate_us(const TheronV1SceneGroundCandidateUS *source,
    const Theron_V1_World *world,int dungeon,int level,uint8_t x,uint8_t y,
    const uint8_t *live_column,size_t column_size,uint16_t column_prefix,
    const uint16_t *live_refs,size_t count,TheronV1SceneGroundLookup *out)
{
    if (!source || source->tag!=CANDIDATE_TAG ||
        !memchr(source->track02_md5,0,sizeof source->track02_md5) ||
        (strcmp(source->track02_md5,THERON_TRACK02_MD5_US_BIN) &&
         strcmp(source->track02_md5,THERON_TRACK02_MD5_US_ISO)) ||
        !theron_scene_world_source_matches(world,source->track02_md5) ||
        !out || dungeon<1 || dungeon>THERON_DUNGEON_COUNT ||
        level<0 || level>=THERON_MAX_LEVELS_PER_DUNGEON ||
        (!live_refs && count)) return false;
    unsigned slot=(unsigned)dungeon-1u;
    const Theron_V1_Level *map=&world->levels[slot][level];
    if (!world->source_initial_ground_verified[slot] ||
        !world->level_loaded[slot][level] || !map->source_header_verified ||
        map->width<=0 || map->height<=0 ||
        map->width>THERON_MAX_MAP_SIZE || map->height>THERON_MAX_MAP_SIZE)
        return false;
    TheronV1SceneGroundLookup r={0xfffeu,0xffffu};
    if (x<(unsigned)map->width && y<(unsigned)map->height) {
        if (!live_column || column_size<=(size_t)y) return false;
        if (live_column[y]&0x10u) {
            unsigned ordinal=column_prefix;
            for (unsigned row=0;row<y;++row)
                if (live_column[row]&0x10u) ++ordinal;
            if (ordinal>2000u || !live_refs || ordinal>=count) return false;
            r.ordinal=(uint16_t)ordinal;
            r.handle=live_refs[ordinal];
        }
    }
    *out=r;
    return true;
}
