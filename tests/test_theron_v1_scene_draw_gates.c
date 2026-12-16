#include "theron_v1_scene_draw_gates.h"
#include "theron_v1_startup_runtime_entry.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Execute the original predicate instructions independently of the
 * structured implementation. Only the opcodes used in $A01B..$A096
 * are admitted. */
static uint8_t execute(const uint8_t *code,unsigned pc,const uint8_t *ram)
{
    uint8_t a=0;
    for (unsigned steps=0;steps<64u;++steps) {
        assert(pc>=0xa01bu && pc<=0xa096u);
        unsigned pos=pc-0xa01bu;
        uint8_t op=code[pos];
        if (op==0x60u) return a;
        if (op==0xadu) {
            unsigned addr=code[pos+1]|(unsigned)code[pos+2]<<8u;
            assert(addr>=0x2702u && addr<=0x271au);
            a=ram[addr-0x2702u]; pc+=3;
        } else if (op==0xa9u) {
            a=code[pos+1]; pc+=2;
        } else {
            assert(op==0xf0u || op==0xd0u);
            int8_t delta=(int8_t)code[pos+1];
            pc+=2;
            if ((op==0xf0u && !a) || (op==0xd0u && a)) pc=(unsigned)((int)pc+delta);
        }
    }
    assert(!"predicate did not return");
    return 0;
}

static int run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) return 1;
    long size=ftell(f);
    if (size<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *media=malloc((size_t)size);
    Theron_V1_World *world=calloc(1,sizeof *world);
    if (!media || !world || fread(media,1,(size_t)size,f)!=(size_t)size) return 1;
    fclose(f);
    TheronV1SceneDrawGateSource source,saved;
    assert(theron_v1_scene_draw_gates_read(media,(size_t)size,md5,&source));
    saved=source; media[0]^=1;
    assert(!theron_v1_scene_draw_gates_read(media,(size_t)size,md5,&source));
    assert(!memcmp(&source,&saved,sizeof source)); media[0]^=1;
    uint8_t code[0x7c];
    size_t base=(scene_media_jp(md5) ? 0x81800u : 0x82000u)+8u*8192u;
    assert(scene_media_copy_user(media,(size_t)size,md5,base+0x1bu,code,sizeof code));
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,
        media,(size_t)size,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    uint8_t clear[26]; memset(clear,0x55,sizeof clear);
    assert(!theron_v1_scene_draw_gate_clear(&source,clear,23));
    assert(theron_v1_scene_draw_gate_clear(&source,clear,sizeof clear));
    for (unsigned i=0;i<24;++i) assert(clear[i]==((i&3u)?0:0xff));
    assert(clear[24]==0x55 && clear[25]==0x55);
    int dungeon=world->current_dungeon,level=world->current_level;
    const Theron_V1_Level *map=&world->levels[dungeon-1][level];
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    uint8_t ram[0x19]={0};
    for (unsigned mask=0;mask<(1u<<11);++mask) {
        for (unsigned i=0;i<11;++i) ram[i+2]=(mask&(1u<<i)) ? (uint8_t)(i+1) : 0;
        world->party.leader_x=map->width/2;
        world->party.leader_y=map->height/2;
        world->party.leader_dir=(int)(mask&3u);
        unsigned cursor=0;
        while (true) {
            unsigned expected=cursor;
            uint8_t val=0;
            while (expected<THERON_SCENE_DRAW_GATE_COUNT) {
                unsigned pc=source.commands[expected][0] |
                    (unsigned)source.commands[expected][1]<<8u;
                val=execute(code,pc,ram);
                if (val) break;
                ++expected;
            }
            TheronV1SceneDrawGate out,before;
            memset(&out,0x55,sizeof out); before=out;
            TheronV1SceneDrawGateResult result=theron_v1_scene_draw_gate_next(
                &source,cursor,ram,sizeof ram,world,&out);
            if (expected==THERON_SCENE_DRAW_GATE_COUNT) {
                assert(result==THERON_SCENE_DRAW_GATE_END);
                assert(!memcmp(&out,&before,sizeof out)); break;
            }
            assert(result==THERON_SCENE_DRAW_GATE_READY && out.index==expected &&
                out.predicate_value==val);
            const uint8_t *c=source.commands[expected];
            assert(out.draw_entry==(c[4]|(unsigned)c[5]<<8u));
            int d=world->party.leader_dir, right=(d+1)&3;
            uint8_t tx=(uint8_t)(world->party.leader_x+dx[d]*c[2]+dx[right]*c[3]);
            uint8_t ty=(uint8_t)(world->party.leader_y+dy[d]*c[2]+dy[right]*c[3]);
            uint8_t tile=0;
            if (tx<map->width && ty<map->height)
                assert(theron_v1_world_track02_runtime_tile(world,dungeon,level,tx,ty,&tile));
            assert(out.target.x==tx && out.target.y==ty &&
                out.target.final_direction==right && out.tile==tile);
            cursor=expected+1u;
        }
    }
    TheronV1SceneDrawGate out,before;
    memset(&out,0x55,sizeof out); before=out;
    assert(theron_v1_scene_draw_gate_next(&source,15,ram,sizeof ram,world,&out)
           ==THERON_SCENE_DRAW_GATE_INVALID);
    assert(theron_v1_scene_draw_gate_next(&source,0,ram,1,world,&out)
           ==THERON_SCENE_DRAW_GATE_INVALID);
    world->track02_spawn_source.source_md5[0]^=1;
    assert(theron_v1_scene_draw_gate_next(&source,0,ram,sizeof ram,world,&out)
           ==THERON_SCENE_DRAW_GATE_INVALID);
    assert(!memcmp(&out,&before,sizeof out));
    free(world); free(media);
    return 0;
}

int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned tested=0;
    for (unsigned i=0;i<4;++i) if (paths[i]) {
        if (run(paths[i],ids[i])) return 1;
        ++tested;
    }
    if (!tested) { puts("SKIP: private Track 02 media not staged"); return 77; }
    puts("PASS: live scene draw gates against source predicate execution");
    return 0;
}
