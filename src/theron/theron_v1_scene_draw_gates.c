#include "theron_v1_scene_draw_gates.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_scene_world_source_internal.h"

#include <string.h>

#define GATES_TAG UINT32_C(0x47415431)

bool theron_v1_scene_draw_gates_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDrawGateSource *out)
{
    /* $A01B..$A096: all predicates used by the command list. */
    static const uint8_t predicates[]={
    0xad,0x04,0x27,0xf0,0x32,0xad,0x07,0x27,0xf0,0x2d,0xad,0x0a,
    0x27,0xad,0x0d,0x27,0x60,0xad,0x07,0x27,0xd0,0x0a,0xad,0x08,
    0x27,0xf0,0x1c,0xad,0x05,0x27,0xf0,0x17,0xad,0x0a,0x27,0xd0,
    0x0a,0xad,0x0b,0x27,0xf0,0x0d,0xad,0x08,0x27,0xf0,0x08,0xad,
    0x0d,0x27,0xd0,0x03,0xad,0x0b,0x27,0x60,0xad,0x06,0x27,0xf0,
    0xfa,0xad,0x09,0x27,0xad,0x0c,0x27,0xf0,0xf2,0xad,0x0e,0x27,
    0x60,0xad,0x09,0x27,0xd0,0x0a,0xad,0x08,0x27,0xf0,0x1c,0xad,
    0x05,0x27,0xf0,0x17,0xad,0x0c,0x27,0xd0,0x0a,0xad,0x0b,0x27,
    0xf0,0x0d,0xad,0x08,0x27,0xf0,0x08,0xad,0x0e,0x27,0xd0,0x03,
    0xad,0x0b,0x27,0x60,0xad,0x08,0x27,0xf0,0x03,0xad,0x0b,0x27,
    0x60,0xa9,0x01,0x60,
    };
    TheronV1SceneDrawGateSource r={0};
    uint8_t bytes[sizeof predicates];
    if (!out || !md5 || strlen(md5)!=32u ||
        !theron_v1_scene_camera_read(track,size,md5,&r.camera) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    /* $AFE8 (JP) / $B06B (US), through the inline advance. */
    static const uint8_t dispatch_jp[]={
        0x20,0x81,0x59,0x8e,0xf2,0xaf,0x8c,0xf3,0xaf,0x20,0x00,0x00,
        0xf0,0x32,0xa0,0x03,0xb1,0x01,0x85,0x2f,0xc8,0xb1,0x01,0x85,
        0x30,0xc8,0xb1,0x01,0x8d,0x26,0xb0,0xc8,0xb1,0x01,0x8d,0x27,
        0xb0,0x9c,0x1d,0x27,0xa9,0xdf,0x8d,0x1e,0x27,0xa6,0x40,0xa4,
        0x41,0xa5,0x3f,0x20,0x6a,0x50,0x86,0x42,0x84,0x43,0x20,0x27,
        0x55,0x20,0x00,0x00,0xa9,0x07,0x4c,0xa3,0x59,
    };
    static const uint8_t dispatch_us[]={
        0x20,0x83,0x59,0x8e,0x75,0xb0,0x8c,0x76,0xb0,0x20,0x00,0x00,
        0xf0,0x32,0xa0,0x03,0xb1,0x01,0x85,0x2f,0xc8,0xb1,0x01,0x85,
        0x30,0xc8,0xb1,0x01,0x8d,0xa9,0xb0,0xc8,0xb1,0x01,0x8d,0xaa,
        0xb0,0x9c,0x1d,0x27,0xa9,0xdf,0x8d,0x1e,0x27,0xa6,0x40,0xa4,
        0x41,0xa5,0x3f,0x20,0x6f,0x50,0x86,0x42,0x84,0x43,0x20,0x29,
        0x55,0x20,0x00,0x00,0xa9,0x07,0x4c,0xa5,0x59,
    };
    static const uint8_t clear_prefix[]={
        0x62,0x8d,0x80,0x28,0x8d,0x81,0x28,0x8d,0x82,0x28,
        0x3a,0x8d,0x7f,0x28,0x73,0x7f,0x28,0x83,0x28,0x14,0x00};
    size_t base=(scene_media_jp(md5) ? 0x81800u : 0x82000u)+8u*8192u;
    if (!scene_media_copy_user(track,size,md5,base+0x1bu,bytes,sizeof bytes) ||
        memcmp(bytes,predicates,sizeof bytes)) return false;
    if (!scene_media_copy_user(track,size,md5,base+0x1a9u,bytes,sizeof clear_prefix) ||
        memcmp(bytes,clear_prefix,sizeof clear_prefix)) return false;
    bool jp=scene_media_jp(md5);
    if (!scene_media_copy_user(track,size,md5,base+(jp ? 0xfe8u : 0x106bu),
            bytes,sizeof dispatch_jp) ||
        memcmp(bytes,jp ? dispatch_jp : dispatch_us,sizeof dispatch_jp)) return false;
    for (unsigned i=0;i<THERON_SCENE_DRAW_GATE_COUNT;++i) {
        uint8_t op[9];
        if (!scene_media_copy_user(track,size,md5,base+(jp ? 0x1dfu : 0x1edu)+9u*i,op,sizeof op) ||
            op[0]!=0x20u || op[1]!=(jp ? 0xe8u : 0x6bu) ||
            op[2]!=(jp ? 0xafu : 0xb0u)) return false;
        memcpy(r.commands[i],op+3,6);
        unsigned p=r.commands[i][0]|(unsigned)r.commands[i][1]<<8u;
        if (p!=0xa01bu && p!=0xa053u && p!=0xa02cu && p!=0xa064u &&
            p!=0xa08bu && p!=0xa03bu && p!=0xa073u && p!=0xa090u &&
            p!=0xa04au && p!=0xa082u && p!=0xa094u) return false;
    }
    memcpy(r.track02_md5,md5,33);
    r.tag=GATES_TAG; *out=r;
    return true;
}

bool theron_v1_scene_draw_gate_clear(const TheronV1SceneDrawGateSource *source,
    uint8_t *buffer,size_t size)
{
    if (!source || source->tag!=GATES_TAG || !buffer || size<24u) return false;
    /* $A1A9..$A1BD initializes four bytes, then overlapping TII
     * propagates the first four through the remaining twenty. */
    for (unsigned i=0;i<24u;++i) buffer[i]=(i&3u) ? 0u : 0xffu;
    return true;
}

/* Return the accumulator of each source predicate. R offsets are relative
 * to $2702, and shared branch targets return the current accumulator. */
static bool predicate(unsigned pc,const uint8_t *r,uint8_t *value)
{
    uint8_t a=0;
    switch (pc) {
    case 0xa01b:
        if (r[2] && r[5]) a=r[0x0b];
        break;
    case 0xa053:
        if (r[4] && r[0x0a]) a=r[0x0c];
        break;
    case 0xa02c:
        if (!r[5] && (!r[6] || !r[3])) break;
        /* fall through to $A03B */
        /* fall through */
    case 0xa03b:
        if (!r[8] && (!r[9] || !r[6])) break;
        /* fall through to $A04A */
        /* fall through */
    case 0xa04a:
        a=r[0x0b] ? r[0x0b] : r[9];
        break;
    case 0xa064:
        if (!r[7] && (!r[6] || !r[3])) break;
        /* fall through */
    case 0xa073:
        if (!r[0x0a] && (!r[9] || !r[6])) break;
        /* fall through */
    case 0xa082:
        a=r[0x0c] ? r[0x0c] : r[9];
        break;
    case 0xa08b:
        if (r[6]) a=r[9];
        break;
    case 0xa090: a=r[9]; break;
    case 0xa094: a=1; break;
    default: return false;
    }
    *value=a;
    return true;
}

TheronV1SceneDrawGateResult theron_v1_scene_draw_gate_next(
    const TheronV1SceneDrawGateSource *source,unsigned cursor,
    const uint8_t *ram,size_t size,const Theron_V1_World *world,
    TheronV1SceneDrawGate *out)
{
    if (!source || source->tag!=GATES_TAG || cursor>THERON_SCENE_DRAW_GATE_COUNT ||
        !ram || size<THERON_SCENE_DRAW_GATE_RAM_SIZE || !out ||
        !theron_scene_world_source_matches(world,source->track02_md5) ||
        world->current_dungeon<1 || world->current_dungeon>THERON_DUNGEON_COUNT ||
        world->current_level<0 || world->current_level>=THERON_MAX_LEVELS_PER_DUNGEON)
        return THERON_SCENE_DRAW_GATE_INVALID;
    int dungeon=world->current_dungeon,level=world->current_level;
    const Theron_V1_Level *map=&world->levels[dungeon-1][level];
    int x=world->party.leader_x,y=world->party.leader_y,d=world->party.leader_dir;
    if (!world->level_loaded[dungeon-1][level] || !map->source_header_verified ||
        map->width<=0 || map->height<=0 || map->width>THERON_MAX_MAP_SIZE ||
        map->height>THERON_MAX_MAP_SIZE || x<0 || x>=map->width ||
        y<0 || y>=map->height || d<0 || d>=4 ||
        world->source_square_state_count>THERON_MAX_SOURCE_SQUARE_STATES)
        return THERON_SCENE_DRAW_GATE_INVALID;
    for (unsigned i=cursor;i<THERON_SCENE_DRAW_GATE_COUNT;++i) {
        const uint8_t *c=source->commands[i];
        TheronV1SceneDrawGate r={0};
        r.predicate=(uint16_t)(c[0]|(unsigned)c[1]<<8u);
        if (!predicate(r.predicate,ram,&r.predicate_value))
            return THERON_SCENE_DRAW_GATE_INVALID;
        if (!r.predicate_value) continue;
        r.index=i; r.forward=c[2]; r.right=c[3];
        r.draw_entry=(uint16_t)(c[4]|(unsigned)c[5]<<8u);
        uint8_t command[5]={0,0,0,c[2],c[3]};
        if (!theron_v1_scene_camera_target(&source->camera,(uint8_t)x,(uint8_t)y,
                                            (uint8_t)d,command,5,&r.target))
            return THERON_SCENE_DRAW_GATE_INVALID;
        uint8_t tx=r.target.x,ty=r.target.y;
        if (!(tx&0x80u) && !(ty&0x80u) && tx<map->width && ty<map->height &&
            !theron_v1_world_track02_runtime_tile(world,dungeon,level,tx,ty,&r.tile))
            return THERON_SCENE_DRAW_GATE_INVALID;
        *out=r;
        return THERON_SCENE_DRAW_GATE_READY;
    }
    return THERON_SCENE_DRAW_GATE_END;
}
