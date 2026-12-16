#include "theron_v1_scene_cold_pose.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_cold_pose_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneColdPoseSource *out)
{
    static const uint8_t jp_code[]={
        0xa9,0,0x85,0x3e,0xa9,1,0x85,0x3f,0xa2,0,0x86,0x40,0xa0,0,0x84,0x41,
        0xee,0xfb,0x2e,0x62,0x20,0xdd,0x45
    };
    static const uint8_t us_code[]={
        0xa9,0,0x85,0x3e,0xa9,1,0x85,0x3f,0xa2,0,0x86,0x40,0xa0,0,0x84,0x41,
        0xee,0xfc,0x2e,0x62,0x20,0xe3,0x45
    };
    bool jp=scene_media_jp(md5);
    uint8_t bytes[sizeof jp_code];
    size_t offset=(jp?0x81800u:0x82000u)+((jp?0x41ecu:0x41efu)&8191u);
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,offset,bytes,sizeof bytes) ||
        memcmp(bytes,jp?jp_code:us_code,sizeof bytes)) return false;
    TheronV1SceneColdPoseSource result={true,jp,
        {bytes[9],bytes[13],bytes[5],THERON_COLD_POSE_INITIALIZER}};
    *out=result;
    return true;
}

bool theron_v1_scene_cold_pose_project(const TheronV1SceneColdPoseSource *source,
    TheronV1SceneColdPose *out)
{
    if (!source || !source->ready || !out ||
        source->initializer.phase!=THERON_COLD_POSE_INITIALIZER) return false;
    *out=source->initializer;
    return true;
}
