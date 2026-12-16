#include "theron_v1_scene_a097_late.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_scene_world_source_internal.h"

#include <string.h>

#define LATE_TAG UINT32_C(0x4130394c)

bool theron_v1_scene_a097_late_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneA097LateSource *out)
{
    /* $A137 through the last conditional store, immediately before $A1A9. */
    static const uint8_t code[]={
    0x20,0x00,0xa0,0x00,0xff,0x8e,0x0d,0x27,0x8a,0xd0,0x0b,0xa9,
    0x20,0x8d,0x0f,0x27,0x8d,0x10,0x27,0x8d,0x11,0x27,0x20,0x00,
    0xa0,0x01,0xff,0x8e,0x0a,0x27,0x8a,0xd0,0x08,0xa9,0x38,0x8d,
    0x10,0x27,0x8d,0x11,0x27,0x20,0x00,0xa0,0x02,0xff,0x8e,0x07,
    0x27,0x8a,0xd0,0x05,0xa9,0x48,0x8d,0x11,0x27,0x20,0x00,0xa0,
    0x00,0x01,0x8e,0x0e,0x27,0x8a,0xd0,0x0b,0xa9,0xbf,0x8d,0x18,
    0x27,0x8d,0x19,0x27,0x8d,0x1a,0x27,0x20,0x00,0xa0,0x01,0x01,
    0x8e,0x0c,0x27,0x8a,0xd0,0x08,0xa9,0xa7,0x8d,0x19,0x27,0x8d,
    0x1a,0x27,0x20,0x00,0xa0,0x02,0x01,0x8e,0x09,0x27,0x8a,0xd0,
    0x05,0xa9,0x97,0x8d,0x1a,0x27};
    static const unsigned offsets[]={0x16,0x29,0x39,0x4f,0x62};
    TheronV1SceneA097LateSource r={0};
    TheronV1SceneA097CallsSource calls;
    uint8_t actual[sizeof code];
    if (!out || !md5 || strlen(md5)!=32u ||
        !theron_v1_scene_a097_calls_read(track,size,md5,&calls))
        return false;
    size_t base=(scene_media_jp(md5) ? 0x81800u : 0x82000u)+8u*8192u;
    if (!scene_media_copy_user(track,size,md5,base+0x137u,actual,sizeof actual) ||
        memcmp(actual,code,sizeof code)) return false;
    for (unsigned i=0;i<5u;++i) {
        if (offsets[i]+5u>sizeof code) return false;
        memcpy(r.args[i],actual+offsets[i],5);
        if (r.args[i][0]!=0x20u || r.args[i][1]!=0 || r.args[i][2]!=0xa0u)
            return false;
    }
    r.camera=calls.calls.camera;
    memcpy(r.track02_md5,md5,33);
    r.tag=LATE_TAG;
    *out=r;
    return true;
}

static bool valid_ram(const TheronV1SceneA097Ram *ram)
{
    return ram && ram->ram_2702 && ram->ram_size>=0xbdu;
}

bool theron_v1_scene_a097_late_begin(TheronV1SceneA097Late *state,
    const TheronV1SceneA097LateSource *source, const TheronV1SceneA097Tail *tail,
    TheronV1SceneA097Ram *ram, uint8_t x)
{
    if (!state || state->next || state->active || !source || source->tag!=LATE_TAG ||
        !tail || tail->next!=7u || tail->active || !valid_ram(ram)) return false;
    /* $A13C STX $270D; $A13F..$A14C */
    ram->ram_2702[0x0b]=x;
    if (!x) ram->ram_2702[0x0d]=ram->ram_2702[0x0e]=ram->ram_2702[0x0f]=0x20;
    state->next=8u;
    state->active=true;
    return true;
}

static bool pending(const TheronV1SceneA097Late *state,
    const TheronV1SceneA097LateSource *source)
{
    return state && state->active && state->next>=8u && state->next<13u &&
        source && source->tag==LATE_TAG;
}

bool theron_v1_scene_a097_late_project(const TheronV1SceneA097Late *state,
    const TheronV1SceneA097LateSource *source, const Theron_V1_World *world,
    const char *world_md5, TheronV1SceneA000Result *out)
{
    if (!pending(state,source) || !world || !world_md5 || !out ||
        strcmp(source->track02_md5,world_md5) ||
        !theron_scene_world_source_matches(world,source->track02_md5)) return false;
    int dungeon=world->current_dungeon, level=world->current_level;
    int x=world->party.leader_x, y=world->party.leader_y;
    int facing=world->party.leader_dir;
    if (dungeon<1 || dungeon>THERON_DUNGEON_COUNT ||
        level<0 || level>=THERON_MAX_LEVELS_PER_DUNGEON ||
        !world->level_loaded[dungeon-1][level] ||
        world->source_square_state_count>THERON_MAX_SOURCE_SQUARE_STATES ||
        facing<0 || facing>=4) return false;
    const Theron_V1_Level *map=&world->levels[dungeon-1][level];
    if (!map->source_header_verified || map->width<=0 || map->height<=0 ||
        map->width>THERON_MAX_MAP_SIZE || map->height>THERON_MAX_MAP_SIZE ||
        x<0 || x>=map->width || y<0 || y>=map->height) return false;
    TheronV1SceneA000Result r={0};
    if (!theron_v1_scene_camera_target(&source->camera,x,y,facing,
                                      source->args[state->next-8u],5,&r.target))
        return false;
    uint8_t tx=r.target.x,ty=r.target.y;
    if (!(tx&0x80u) && !(ty&0x80u) && tx<map->width && ty<map->height &&
        !theron_v1_world_track02_runtime_tile(world,dungeon,level,tx,ty,&r.tile))
        return false;
    r.returned_x=r.tile&0xe0u;
    *out=r;
    return true;
}

bool theron_v1_scene_a097_late_resume(TheronV1SceneA097Late *state,
    const TheronV1SceneA097LateSource *source, TheronV1SceneA097Ram *ram, uint8_t x)
{
    static const uint8_t stores[5]={8,5,0x0c,0x0a,7};
    if (!pending(state,source) || !valid_ram(ram)) return false;
    uint8_t *r=ram->ram_2702;
    unsigned i=state->next-8u;
    r[stores[i]]=x;
    if (!x) {
        switch (i) {
        case 0: r[0x0e]=r[0x0f]=0x38; break;
        case 1: r[0x0f]=0x48; break;
        case 2: r[0x16]=r[0x17]=r[0x18]=0xbf; break;
        case 3: r[0x17]=r[0x18]=0xa7; break;
        case 4: r[0x18]=0x97; break;
        }
    }
    ++state->next;
    if (state->next==13u) state->active=false;
    return true;
}
