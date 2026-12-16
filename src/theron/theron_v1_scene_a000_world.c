#include "theron_v1_scene_a000_world.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"

#include <string.h>

#define WORLD_TAG UINT32_C(0x41305731)

bool theron_v1_scene_a000_world_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneA000WorldSource *out)
{
    TheronV1SceneA000WorldSource next = {0};
    if (!out || !md5 || strlen(md5) != 32u ||
        !theron_v1_scene_a097_calls_read(track,size,md5,&next.calls))
        return false;
    memcpy(next.track02_md5,md5,33u);
    next.tag = WORLD_TAG;
    *out = next;
    return true;
}

typedef struct {
    const Theron_V1_World *world;
    int dungeon, level;
} TileContext;

static bool read_tile(void *context, uint8_t x, uint8_t y, uint8_t *tile)
{
    const TileContext *c = context;
    return theron_v1_world_track02_runtime_tile(c->world,c->dungeon,c->level,
                                               x,y,tile) != 0;
}

static bool project_at(const TheronV1SceneA000WorldSource *source,
    unsigned index, const Theron_V1_World *world, const char *world_md5,
    TheronV1SceneA000Result *out)
{
    if (!source || source->tag != WORLD_TAG || index >= 8u ||
        !world || !world_md5 || !out ||
        strcmp(source->track02_md5,world_md5)) return false;

    /* The world retains the authenticated identity of the media that loaded
     * it, including the ISO/BIN distinction. Require that receipt as well
     * as the caller's identity before reading any live map tiles. */
    const Theron_Track02SpawnSource *media=&world->track02_spawn_source;
    bool jp=!strcmp(source->track02_md5,THERON_TRACK02_MD5_JP_BIN) ||
            !strcmp(source->track02_md5,THERON_TRACK02_MD5_JP_ISO);
    int variant=jp ? THERON_V1_TRACK02_VARIANT_JP_BIN :
                     THERON_V1_TRACK02_VARIANT_US_BIN;
    if (!media->authenticated || media->variant!=variant ||
        world->track02_spawn_source_variant!=variant ||
        !memchr(media->source_md5,0,sizeof media->source_md5) ||
        strcmp(media->source_md5,source->track02_md5)) return false;

    int dungeon=world->current_dungeon, level=world->current_level;
    int x=world->party.leader_x, y=world->party.leader_y;
    int facing=world->party.leader_dir;
    if (dungeon < 1 || dungeon > THERON_DUNGEON_COUNT ||
        level < 0 || level >= THERON_MAX_LEVELS_PER_DUNGEON ||
        !world->level_loaded[dungeon-1][level] ||
        world->source_square_state_count > THERON_MAX_SOURCE_SQUARE_STATES ||
        facing < 0 || facing >= 4) return false;
    const Theron_V1_Level *map=&world->levels[dungeon-1][level];
    if (!map->source_header_verified ||
        map->width <= 0 || map->height <= 0 ||
        map->width > THERON_MAX_MAP_SIZE || map->height > THERON_MAX_MAP_SIZE ||
        x < 0 || x >= map->width || y < 0 || y >= map->height)
        return false;
    TileContext context={world,dungeon,level};
    return theron_v1_scene_a000_project(&source->calls.calls,index,
        (uint8_t)x,(uint8_t)y,(uint8_t)facing,(uint8_t)map->width,
        (uint8_t)map->height,read_tile,&context,out);
}

bool theron_v1_scene_a000_world_project(
    const TheronV1SceneA000WorldSource *source,
    const TheronV1SceneA097Calls *calls, const Theron_V1_World *world,
    const char *world_md5, TheronV1SceneA000Result *out)
{
    if (!calls || !calls->active || calls->next >= 5u ||
        (calls->next == 0u &&
         calls->prelude.route != THERON_A097_CALL_FIRST_A000) ||
        (calls->next != 0u &&
         calls->prelude.route != THERON_A097_CALL_SECOND_A000))
        return false;
    return project_at(source,calls->next,world,world_md5,out);
}

bool theron_v1_scene_a000_world_tail_project(
    const TheronV1SceneA000WorldSource *source,
    const TheronV1SceneA097Tail *tail, const Theron_V1_World *world,
    const char *world_md5, TheronV1SceneA000Result *out)
{
    /* The tail becomes inactive when the eighth call is pending. */
    if (!tail || tail->next < 5u || tail->next > 7u ||
        tail->active != (tail->next < 7u)) return false;
    return project_at(source,tail->next,world,world_md5,out);
}
