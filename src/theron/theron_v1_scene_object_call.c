#include "theron_v1_scene_object_call.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_scene_world_source_internal.h"

#include <string.h>

#define OBJECT_CALL_TAG UINT32_C(0x4f434c31)

static const uint8_t code_jp_0[] = {
    0xad,0x10,0x27,0x8d,0x1d,0x27,0xad,0x16,0x27,0x8d,0x1e,0x27,
    0xa5,0x47,0xc9,0x00,0xd0,0x21,0x20,0xdf,0xc1,0x53,0x67,0x12,
    0x00,0x84,0x6e,0x12,
};

static const uint8_t code_jp_1[] = {
    0xad,0x13,0x27,0x8d,0x1d,0x27,0xad,0x19,0x27,0x8d,0x1e,0x27,
    0xa5,0x47,0xc9,0x00,0xd0,0x21,0x20,0xdf,0xc1,0x84,0x6e,0x12,
    0x00,0x53,0x67,0x12,
};

static const uint8_t code_jp_2[] = {
    0xa5,0x47,0xc9,0x00,0xd0,0x17,0x20,0xdf,0xc1,0x7e,0x75,0x12,
    0x81,
};

static const uint8_t code_us_0[] = {
    0xad,0x10,0x27,0x8d,0x1d,0x27,0xad,0x16,0x27,0x8d,0x1e,0x27,
    0xa5,0x47,0xc9,0x00,0xd0,0x21,0x20,0xdf,0xc1,0x50,0x64,0x12,
    0x00,0x7b,0x6b,0x12,
};

static const uint8_t code_us_1[] = {
    0xad,0x13,0x27,0x8d,0x1d,0x27,0xad,0x19,0x27,0x8d,0x1e,0x27,
    0xa5,0x47,0xc9,0x00,0xd0,0x21,0x20,0xdf,0xc1,0x7b,0x6b,0x12,
    0x00,0x50,0x64,0x12,
};

static const uint8_t code_us_2[] = {
    0xa5,0x47,0xc9,0x00,0xd0,0x17,0x20,0xdf,0xc1,0x75,0x72,0x12,
    0x81,
};

typedef struct {
    uint16_t entry, call, skip;
    uint8_t coord_low, coord_high, length, inline_size;
    const uint8_t *code;
} Site;

static const Site jp_sites[] = {
    {0xb29f,0xb2b1,0xb2d2,0x10,0x16,sizeof code_jp_0,7,code_jp_0},
    {0xb368,0xb37a,0xb39b,0x13,0x19,sizeof code_jp_1,7,code_jp_1},
    {0xb431,0xb437,0xb44e,0,0,sizeof code_jp_2,4,code_jp_2}
};
static const Site us_sites[] = {
    {0xb322,0xb334,0xb355,0x10,0x16,sizeof code_us_0,7,code_us_0},
    {0xb3eb,0xb3fd,0xb41e,0x13,0x19,sizeof code_us_1,7,code_us_1},
    {0xb4b4,0xb4ba,0xb4d1,0,0,sizeof code_us_2,4,code_us_2}
};

bool theron_v1_scene_object_call_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneObjectCallSource *out)
{
    if (!out || !md5 || strlen(md5)!=32u ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) ||
            !strcmp(md5,THERON_TRACK02_MD5_US_ISO);
    if (!jp && !us) return false;
    size_t base=(jp ? 0x81800u : 0x82000u)+8u*8192u;
    const Site *sites=jp ? jp_sites : us_sites;
    for (unsigned i=0;i<3;++i) {
        const Site *s=&sites[i];
        uint8_t actual[28], gate[9];
        unsigned gate_pc=(jp ? 0xa20cu : 0xa21au)+9u*i;
        if (!scene_media_copy_user(track,size,md5,base+(s->entry&8191u),
                                   actual,s->length) ||
            memcmp(actual,s->code,s->length) ||
            !scene_media_copy_user(track,size,md5,base+(gate_pc&8191u),
                                   gate,sizeof gate) ||
            gate[0]!=0x20 || gate[1]!=(jp ? 0xe8u : 0x6bu) ||
            gate[2]!=(jp ? 0xafu : 0xb0u) ||
            (unsigned)(gate[7] | (unsigned)gate[8]<<8u)!=s->entry) return false;
    }
    TheronV1SceneObjectCallSource r={.jp=jp,.tag=OBJECT_CALL_TAG};
    memcpy(r.track02_md5,md5,33); *out=r;
    return true;
}

bool theron_v1_scene_object_call_begin(
    const TheronV1SceneObjectCallSource *source,
    const TheronV1SceneTileSetup *setup, const Theron_V1_World *world,
    uint8_t mpr5, uint8_t *ram, size_t size, TheronV1SceneObjectCall *out)
{
    if (!source || source->tag!=OBJECT_CALL_TAG || !setup || !ram ||
        size<8192u || !out || mpr5!=0x70u || setup->gate.index<5u || setup->gate.index>7u ||
        !theron_scene_world_source_matches(world,source->track02_md5)) return false;
    const Site *site=&(source->jp ? jp_sites : us_sites)[setup->gate.index-5u];
    if (setup->gate.draw_entry!=site->entry) return false;
    TheronV1SceneObjectCall r={0};
    if (ram[0x47]) r.next_pc=site->skip;
    else {
        r.next_pc=0xc1df; r.call_pc=site->call;
        r.inline_pc=(uint16_t)(site->call+3u);
        r.inline_size=site->inline_size;
        memcpy(r.inline_bytes,site->code+(site->call-site->entry)+3u,r.inline_size);
    }
    if (site->coord_low) {
        ram[0x71d]=ram[0x700u+site->coord_low];
        ram[0x71e]=ram[0x700u+site->coord_high];
    }
    *out=r;
    return true;
}
