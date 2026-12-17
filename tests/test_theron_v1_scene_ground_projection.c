#include "theron_v1_scene_ground_projection.h"
#include "theron_v1_startup_runtime_entry.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[8192]; bool fail; } Bank;
static bool view(void *ctx,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Bank *b=ctx;
    if (b->fail || bank!=0x74) return false;
    *out=(TheronV1SceneGroundBank){bank,b->bytes,sizeof b->bytes};
    return true;
}

/* Model the actual register exchanges, shifts and subtraction in $5A74.
 * The projection under test uses ordinary unsigned division instead. */
static uint8_t divide_0b(uint16_t input,uint8_t divisor)
{
    unsigned a=divisor,x=input&255u,high=input>>8u,mask=255u,y=0,shift=0;
    assert(divisor && high<128u);
    while (a<=high) { ++shift; a=(a<<1u)&255u; mask=(mask<<1u)&255u; }
    unsigned scaled=a;
    y=shift+8u; a=high;
    do {
        unsigned t=a; a=x; x=t;
        unsigned carry=a>>7u; a=(a<<1u)&255u;
        t=a; a=x; x=t;
        unsigned overflow=a>>7u; a=((a<<1u)|carry)&255u;
        if (overflow || a>=scaled) { a=(a-scaled)&255u; x=(x+1u)&255u; }
    } while (--y);
    a &= mask;
    while (shift--) a>>=1u;
    return (uint8_t)a;
}

static uint16_t multiply_low(uint16_t a,uint16_t b)
{
    uint16_t r=0;
    while (b) { if (b&1u) r=(uint16_t)(r+a); a=(uint16_t)(a<<1u); b>>=1u; }
    return r;
}

/* Execute the source operand construction, beginning immediately after
 * the far return. The opcode stream is read from the authenticated image.
 * Stop before the divide call. */
static void source_words(const uint8_t *code,uint8_t x,uint8_t y,
    const TheronV1SceneGroundLive *live,uint16_t *b6,uint16_t *b8)
{
    uint8_t z[256]={0},a=0,rx=0x1e;
    unsigned carry=0,pc=0;
    z[0x42]=x; z[0x43]=y; z[0x29]=live->index_29;
    z[0x2d]=live->width_2d; z[0x2e]=live->height_2e;
    while (pc<0x56u) {
        uint8_t op=code[pc++],v;
        unsigned n;
        switch (op) {
        case 0x86: z[code[pc++]]=rx; break;
        case 0x64: z[code[pc++]]=0; break;
        case 0xa5: a=z[code[pc++]]; break;
        case 0xa9: a=code[pc++]; break;
        case 0x85: z[code[pc++]]=a; break;
        case 0x0a: carry=a>>7; a=(uint8_t)(a<<1); break;
        case 0x26:
            n=code[pc++]; v=z[n];
            z[n]=(uint8_t)((v<<1)|carry); carry=v>>7; break;
        case 0x18: carry=0; break;
        case 0x65:
            v=z[code[pc++]]; n=(unsigned)a+v+carry;
            a=(uint8_t)n; carry=n>>8; break;
        case 0x69:
            v=code[pc++]; n=(unsigned)a+v+carry;
            a=(uint8_t)n; carry=n>>8; break;
        case 0x90:
            v=code[pc++]; if (!carry) pc=(unsigned)((int)pc+(int8_t)v); break;
        case 0xe6: n=code[pc++]; ++z[n]; break;
        default: fprintf(stderr,"unexpected opcode %02x at +%x\n",op,pc-1); assert(!"unexpected source opcode");
        }
    }
    assert(pc==0x56u);
    *b6=(uint16_t)(z[0xb6]|((unsigned)z[0xb7]<<8));
    *b8=(uint16_t)(z[0xb8]|((unsigned)z[0xb9]<<8));
}

static int run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f);
    if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *media=malloc((size_t)n);
    Theron_V1_World *world=calloc(1,sizeof *world);
    if (!media || !world || fread(media,1,(size_t)n,f)!=(size_t)n) return 1;
    fclose(f);
    TheronV1SceneGroundProjectionSource source,saved;
    assert(theron_v1_scene_ground_projection_read(media,(size_t)n,md5,&source));
    saved=source; media[0]^=1;
    assert(!theron_v1_scene_ground_projection_read(media,(size_t)n,md5,&source));
    assert(!memcmp(&source,&saved,sizeof source)); media[0]^=1;
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,
        media,(size_t)n,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    Theron_V1_Level *map=&world->levels[world->current_dungeon-1][world->current_level];
    Bank bank={0};
    size_t off=(source.jp ? 0x81800u : 0x82000u)+12u*8192u;
    assert(scene_media_copy_user(media,(size_t)n,md5,off,bank.bytes,sizeof bank.bytes));
    TheronV1SceneTileSetupSource setup_source;
    TheronV1SceneGroundScanSource scan_source;
    assert(theron_v1_scene_tile_setup_read(media,(size_t)n,md5,&setup_source));
    assert(theron_v1_scene_ground_scan_read(media,(size_t)n,md5,&scan_source));
    uint8_t ram[0x19]={0};
    world->party.leader_x=map->width/2;
    world->party.leader_y=map->height/2;
    world->party.leader_dir=0;
    TheronV1SceneDrawGate gate;
    assert(theron_v1_scene_draw_gate_next(&setup_source.gates,10,ram,sizeof ram,world,&gate)
        ==THERON_SCENE_DRAW_GATE_READY);
    assert(gate.target.x<map->width && gate.target.y<map->height);
    uint8_t *cell=&map->source_tiles[gate.target.y][gate.target.x], old=*cell;
    *cell=0x28u; /* Controlled source-format fixture for $5678. */
    TheronV1SceneTileSetup actual_setup;
    assert(theron_v1_scene_tile_setup_next(&setup_source,10,ram,sizeof ram,world,&actual_setup)
        ==THERON_SCENE_DRAW_GATE_READY && actual_setup.route==THERON_TILE_SETUP_EXTERNAL_5678);
    *cell=old;
    TheronV1SceneGroundLive live={0,(uint8_t)map->width,(uint8_t)map->height,0};
    TheronV1SceneGroundProjection actual;
    assert(theron_v1_scene_ground_project(&source,&actual_setup,world,&live,0x68,view,&bank,true,&actual));
    TheronV1SceneGroundScan scan={0};
    assert(theron_v1_scene_ground_scan_begin(&scan,&scan_source,&actual.scan_setup,
        world,0x0400,0x68,actual.mpr3));
    TheronV1SceneGroundScanStep step;
    assert(theron_v1_scene_ground_scan_step(&scan,&scan_source,view,&bank,&step)
        !=THERON_GROUND_SCAN_INVALID);
    TheronV1SceneTileSetup setup={0};
    setup.route=THERON_TILE_SETUP_EXTERNAL_5678;
    setup.next_pc=source.jp?0x5678u:0x567au;
    uint8_t opcodes[0x56];
    size_t codebase=source.jp?0x81800u:0x82000u;
    assert(scene_media_copy_user(media,(size_t)n,md5,
        codebase+(source.jp?0x176au:0x176cu),opcodes,sizeof opcodes));
    static const uint8_t indices[]={0,1,2,3,255};
    for (unsigned i=0;i<sizeof indices;++i) {
        live.index_29=indices[i];
        live.threshold_bb=(uint8_t)(i*11u);
        /* Facing deliberately differs from the source table index. */
        world->party.leader_dir=(int)((i+1u)&3u);
        for (unsigned x=0;x<256;++x) for (unsigned y=0;y<256;++y) {
            setup.gate.target.x=(uint8_t)x; setup.gate.target.y=(uint8_t)y;
            TheronV1SceneGroundProjection out;
            assert(theron_v1_scene_ground_project(&source,&setup,world,&live,0x68,view,&bank,true,&out));
            uint16_t b8=(uint16_t)((x<<5)+y+0x7d0u);
            uint16_t b6=(uint16_t)((64u*live.index_29)+live.width_2d+live.height_2e+0xbb8u);
            if ((x%17u)==0 && (y%17u)==0) {
                uint16_t source_b6,source_b8;
                source_words(opcodes,(uint8_t)x,(uint8_t)y,&live,&source_b6,&source_b8);
                assert(source_b6==b6 && source_b8==b8);
            }
            uint16_t first=multiply_low(b8,0x7ab9u)>>1u;
            uint16_t sum=(uint16_t)(first+multiply_low(b6,11));
            uint16_t dividend=(uint16_t)((uint16_t)(sum+8u)>>2u);
            uint8_t remainder=divide_0b(dividend,30);
            uint8_t sample=bank.bytes[(source.jp?0x931u:0x905u)+live.index_29];
            assert(remainder==dividend%30u);
            assert(out.b8_word==b8 && out.b6_word==b6 && out.dividend==dividend &&
                out.remainder_0b==remainder && out.sample==sample &&
                out.value_4d==(remainder<live.threshold_bb ? remainder+1u : 0u) &&
                out.mpr3==0x74 && out.scan_setup.route==THERON_TILE_SETUP_GROUND_SCAN &&
                out.scan_setup.next_pc==(source.jp?0x568du:0x568fu) &&
                out.scan_setup.ba==1 && (out.scan_setup.writes&THERON_TILE_SETUP_WRITE_BA));
        }
    }
    TheronV1SceneGroundProjection out,before;
    memset(&out,0x55,sizeof out); before=out;
    ++live.width_2d;
    assert(!theron_v1_scene_ground_project(&source,&setup,world,&live,0x68,view,&bank,true,&out));
    assert(!memcmp(&out,&before,sizeof out)); --live.width_2d;
    assert(!theron_v1_scene_ground_project(&source,&setup,world,NULL,0x68,view,&bank,true,&out));
    assert(!memcmp(&out,&before,sizeof out));
    bank.fail=true;
    assert(!theron_v1_scene_ground_project(&source,&setup,world,&live,0x68,view,&bank,true,&out));
    assert(!memcmp(&out,&before,sizeof out)); bank.fail=false;
    assert(!theron_v1_scene_ground_project(&source,&setup,world,&live,0x68,view,&bank,false,&out));
    world->track02_spawn_source.source_md5[0]^=1;
    assert(!theron_v1_scene_ground_project(&source,&setup,world,&live,0x68,view,&bank,true,&out));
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
    puts("PASS: source ground projection and divide");
    return 0;
}
