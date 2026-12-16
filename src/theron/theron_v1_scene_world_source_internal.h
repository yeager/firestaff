#ifndef THERON_V1_SCENE_WORLD_SOURCE_INTERNAL_H
#define THERON_V1_SCENE_WORLD_SOURCE_INTERNAL_H

#include "theron_v1_world.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <string.h>

/* Compare the source reader's authenticated identity with the world's
 * retained source receipt. ISO and BIN remain distinct identities. */
static inline bool theron_scene_world_source_matches(
    const Theron_V1_World *world, const char *md5)
{
    if (!world || !md5) return false;
    bool jp=!strcmp(md5,THERON_TRACK02_MD5_JP_BIN) ||
            !strcmp(md5,THERON_TRACK02_MD5_JP_ISO);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) ||
            !strcmp(md5,THERON_TRACK02_MD5_US_ISO);
    if (!jp && !us) return false;
    int variant=jp ? THERON_V1_TRACK02_VARIANT_JP_BIN :
                     THERON_V1_TRACK02_VARIANT_US_BIN;
    const Theron_Track02SpawnSource *media=&world->track02_spawn_source;
    return media->authenticated && media->variant==variant &&
        world->track02_spawn_source_variant==variant &&
        memchr(media->source_md5,0,sizeof media->source_md5) &&
        !strcmp(media->source_md5,md5);
}
#endif
