#include "theron_v1_scene_ground_owner.h"
#include "theron_v1_startup_runtime_entry.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t bank[32][8192], code[65536], maps[32], mprs[32];
    unsigned count, writes;
} Memory;
static uint8_t read_byte(void *p,uint16_t a) { return ((Memory *)p)->code[a]; }
static void write_byte(void *p,uint16_t a,uint8_t v)
{ Memory *m=p; m->code[a]=v; ++m->writes; }
static void map(void *p,unsigned n,uint8_t b)
{
    Memory *m=p; assert(m->count<32);
    m->maps[m->count]=(uint8_t)n; m->mprs[m->count++]=b;
}
static bool view(void *p,uint8_t b,TheronV1SceneGroundBank *out)
{
    Memory *m=p;
    if (b<0x68 || b>0x87) return false;
    *out=(TheronV1SceneGroundBank){b,m->bank[b-0x68],8192};
    return true;
}
static int run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)n);
    Theron_V1_World *world=calloc(1,sizeof *world);
    Memory *mem=calloc(1,sizeof *mem);
    assert(media && world && mem && fread(media,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1SceneGroundOwnerSource source;
    assert(theron_v1_scene_ground_owner_read(media,(size_t)n,md5,&source));
    bool jp=source.ret.dispatch.jp;
    for (unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(media,(size_t)n,md5,
            (jp?0x81800u:0x82000u)+8192u*i,mem->bank[i],8192));
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,media,
        (size_t)n,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    TheronV1BitmapBlockBus bus={mem,read_byte,write_byte,NULL};
    uint16_t call=jp?0xb025u:0xb0a8u, entry=jp?0xb09eu:0xb121u;
    mem->code[call]=0x20; mem->code[call+1]=(uint8_t)entry;
    mem->code[call+2]=(uint8_t)(entry>>8);
    TheronV1SceneGateOwner gate={.raw_return=0xa234,.pending=true};
    gate.gate.draw_entry=entry;
    TheronV1SceneTileSetup setup={.route=THERON_TILE_SETUP_GROUND_SCAN,
        .next_pc=jp?0x568d:0x568f,.value_47=0x20};
    setup.gate=gate.gate;
    uint8_t ram[8192]={0},saved[]={1,2,3,4,5,6};
    ram[0]=0x68; ram[1]=0x34; ram[2]=0xa2;
    ram[0x29]=0; ram[0x47]=0x20; ram[0x48]=3;
    ram[0x711]=0x12; ram[0x717]=0x34;
    /* A controlled type-3 record followed by the source sentinel. */
    unsigned tab=jp?0x9e3u:0x9b7u, type=3;
    uint8_t *table=mem->bank[12];
    unsigned ptr=table[tab+0x10+type]|(unsigned)table[tab+0x20+type]<<8;
    unsigned bank=0x68u+table[tab+0x30+type];
    assert(bank>=0x68 && bank<=0x87 && ptr>=0x6000 && ptr<=0x7ffa);
    uint8_t *record=&mem->bank[bank-0x68][ptr-0x6000];
    record[0]=0xfe; record[1]=0xff; record[5]=0x70;
    ram[0x36]=0; ram[0x37]=0x0c;
    TheronV1SceneGroundOwner state={0};
    assert(theron_v1_scene_ground_owner_begin(&source,&state,&setup,world,&gate,
        saved,ram,sizeof ram,0x74,false));
    TheronV1SceneGroundOwnerCall out;
    assert(theron_v1_scene_ground_owner_step(&source,&state,world,&gate,ram,
        sizeof ram,&bus,map,view,mem,0x70,0,0,false,&out)==THERON_GROUND_OWNER_FOLLOW);
    assert(ram[0x36]==0xfe && ram[0x37]==0xff && ram[0x4d]==7);
    assert(mem->count==4 && mem->maps[0]==3 && mem->mprs[0]==0x74 &&
        mem->mprs[1]==bank && mem->mprs[2]==0x74 && mem->mprs[3]==bank);
    assert(theron_v1_scene_ground_owner_step(&source,&state,world,&gate,ram,
        sizeof ram,&bus,map,view,mem,0x70,0,0,false,&out)==THERON_GROUND_OWNER_C1DF);
    assert(out.pc==0xc1df && out.inline_address==(jp?0xac78:0xac86) &&
        out.a==1 && out.x==0 && out.y==6 && mem->writes==4);
    assert(ram[0x4b]==0xfe && ram[0x4c]==0xff && !memcmp(ram+0xb6,saved,6));
    assert(ram[0x71d]==0x12 && ram[0x71e]==0x34);
    assert(mem->count==7 && mem->maps[4]==3 && mem->mprs[4]==0x74 &&
        mem->maps[5]==3 && mem->mprs[5]==0x74 && mem->maps[6]==4 &&
        mem->mprs[6]==0x69);
    TheronV1SceneGroundDispatch expected;
    assert(theron_v1_scene_ground_dispatch(&source.ret.dispatch,&setup,world,
        0x68,0,7,0x40,3,view,mem,&expected));
    assert(!memcmp(mem->code+out.inline_address,expected.descriptor,4));
    /* $C1DF is external and may change $47/$48 or the lookup table. */
    ram[0x47]=0x40; ram[0x48]=3; table[jp?0xa2b:0x9ff]=0;
    assert(theron_v1_scene_ground_owner_resume(&source,&state,world,ram,sizeof ram,
        view,mem,&out));
    assert(out.pc==(jp?0xb02d:0xb0b0) && !out.dispatch.descriptor_written);
    assert(out.dispatch.count==expected.count &&
        !memcmp(out.dispatch.handler,expected.handler,expected.count*sizeof(uint16_t)));
    assert(!theron_v1_scene_ground_owner_resume(&source,&state,world,ram,sizeof ram,
        view,mem,&out));
    /* A zero $47 takes the direct C1DF route, which remains external. */
    memset(&state,0,sizeof state); ram[0x36]=0xfe; ram[0x37]=0xff; ram[0x47]=0;
    assert(theron_v1_scene_ground_owner_begin(&source,&state,&setup,world,&gate,
        saved,ram,sizeof ram,0x74,false));
    assert(theron_v1_scene_ground_owner_step(&source,&state,world,&gate,ram,
        sizeof ram,&bus,map,view,mem,0x70,0x81,0x42,false,&out)==
        THERON_GROUND_OWNER_DIRECT_C1DF);
    assert(out.pc==0xc1df && out.return_pc==(jp?0xb0b3:0xb136) &&
        out.a==0 && out.x==0x81 && out.y==0x42);
    free(mem); free(world); free(media); return 0;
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
    if (!tested) return 77;
    puts("PASS: source ground scan and draw owner"); return 0;
}
