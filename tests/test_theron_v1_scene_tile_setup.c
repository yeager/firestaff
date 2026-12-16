#include "theron_v1_scene_tile_setup.h"
#include "theron_v1_startup_runtime_entry.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Execute the source prefix independently, starting after $50F1/$50F6.
 * Stop before the external scan or lookup boundaries. */
static unsigned execute(const uint8_t *code,unsigned base,unsigned pc,
    uint8_t tile,uint8_t facing,uint8_t zp[256],uint8_t *flag)
{
    uint8_t a=tile,x=0,y=0;
    bool z=!a;
    zp[0x3f]=facing;
    for (unsigned step=0;step<256;++step) {
        unsigned shift=base-0x5527u;
        static const unsigned stops[]={0x55b1,0x568d,0x56ed,0x5705,0x5678,0x56d1};
        for (unsigned i=0;i<sizeof stops/sizeof stops[0];++i)
            if (pc==stops[i]+shift) return pc;
        if (!(pc>=base && pc<base+0x1de)) {
            fprintf(stderr,"outside prefix pc=%04x base=%04x tile=%02x facing=%u\n",
                    pc,base,tile,facing); abort();
        }
        unsigned p=pc-base;
        uint8_t op=code[p++],v;
        switch (op) {
        case 0xaa: x=a; z=!x; break;
        case 0xa8: y=a; z=!y; break;
        case 0x8a: a=x; z=!a; break;
        case 0x4a: a>>=1; z=!a; break;
        case 0x29: a&=code[p++]; z=!a; break;
        case 0x45: a^=zp[code[p++]]; z=!a; break;
        case 0xa5: a=zp[code[p++]]; z=!a; break;
        case 0xa9: a=code[p++]; z=!a; break;
        case 0xa2: x=code[p++]; z=!x; break;
        case 0xc9: z=a==code[p++]; break;
        case 0x85: zp[code[p++]]=a; break;
        case 0x86: zp[code[p++]]=x; break;
        case 0x84: zp[code[p++]]=y; break;
        case 0x64: zp[code[p++]]=0; break;
        case 0x9c: {
            unsigned addr=code[p]|(unsigned)code[p+1]<<8; p+=2;
            assert(addr==0x27ab); *flag=0; break;
        }
        case 0x83: {
            v=code[p++]; uint8_t b=zp[code[p++]]; z=!(v&b); break;
        }
        case 0xf0: case 0xd0: case 0x80: {
            int8_t delta=(int8_t)code[p++];
            if (op==0x80u || (op==0xf0u ? z : !z)) p=(unsigned)((int)p+delta);
            break;
        }
        case 0x4c: p=(unsigned)(code[p]|(unsigned)code[p+1]<<8)-base; break;
        default: fprintf(stderr,"unexpected opcode %02x at %04x\n",op,pc); abort();
        }
        pc=base+p;
    }
    assert(!"source prefix did not reach a boundary");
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
    TheronV1SceneTileSetupSource source,saved;
    assert(theron_v1_scene_tile_setup_read(media,(size_t)size,md5,&source));
    saved=source; media[0]^=1;
    assert(!theron_v1_scene_tile_setup_read(media,(size_t)size,md5,&source));
    assert(!memcmp(&source,&saved,sizeof source)); media[0]^=1;
    uint8_t code[0x1de];
    unsigned base=source.jp ? 0x5527u : 0x5529u;
    size_t off=(source.jp ? 0x81800u : 0x82000u)+(base&8191u);
    assert(scene_media_copy_user(media,(size_t)size,md5,off,code,sizeof code));
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,
        media,(size_t)size,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    int dungeon=world->current_dungeon,level=world->current_level;
    Theron_V1_Level *map=&world->levels[dungeon-1][level];
    world->party.leader_x=map->width/2; world->party.leader_y=map->height/2;
    uint8_t ram[0x19]={0};
    for (unsigned facing=0;facing<4;++facing) {
        world->party.leader_dir=facing;
        TheronV1SceneDrawGate gate;
        assert(theron_v1_scene_draw_gate_next(&source.gates,10,ram,sizeof ram,world,&gate)
            ==THERON_SCENE_DRAW_GATE_READY && gate.index==10);
        assert(gate.target.x<map->width && gate.target.y<map->height);
        uint8_t *cell=&map->source_tiles[gate.target.y][gate.target.x], old=*cell;
        for (unsigned tile=0;tile<256;++tile) {
            /* Format-only tile fixture on a temporarily changed source cell. */
            *cell=(uint8_t)tile;
            TheronV1SceneTileSetup out;
            assert(theron_v1_scene_tile_setup_next(&source,10,ram,sizeof ram,world,&out)
                ==THERON_SCENE_DRAW_GATE_READY);
            uint8_t zp[256],flag=0x55; memset(zp,0x55,sizeof zp);
            unsigned pc=execute(code,base,base+0x16u,(uint8_t)tile,facing,zp,&flag);
            assert(out.next_pc==pc && out.low==((uint8_t)tile&31u) &&
                out.family==((uint8_t)tile&0xe0u) && out.b9==zp[0xb9] &&
                out.value_47==zp[0x47]);
            assert(zp[0x48]==out.low);
            if (out.writes&THERON_TILE_SETUP_WRITE_B6_B8)
                assert(out.b6==zp[0xb6] && out.b7==zp[0xb7] && out.b8==zp[0xb8]);
            if (out.writes&THERON_TILE_SETUP_WRITE_BA) assert(out.ba==zp[0xba]);
            if (out.writes&THERON_TILE_SETUP_WRITE_BB) assert(out.bb==zp[0xbb]);
            assert((flag==0)==((out.writes&THERON_TILE_SETUP_CLEAR_27AB)!=0));
        }
        *cell=old;
    }
    TheronV1SceneTileSetup out,before;
    memset(&out,0x55,sizeof out); before=out;
    world->track02_spawn_source.source_md5[0]^=1;
    assert(theron_v1_scene_tile_setup_next(&source,0,ram,sizeof ram,world,&out)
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
    puts("PASS: live scene tile setup against source instructions");
    return 0;
}
