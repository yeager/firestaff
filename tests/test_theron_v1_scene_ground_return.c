#include "theron_v1_scene_ground_return.h"
#include "theron_v1_startup_runtime_entry.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[65536]; } Bus;
static uint8_t read_byte(void *ctx,uint16_t address) { return ((Bus *)ctx)->bytes[address]; }

static int run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)n);
    Theron_V1_World *world=calloc(1,sizeof *world);
    Bus *memory=calloc(1,sizeof *memory);
    assert(media && world && memory && fread(media,1,(size_t)n,f)==(size_t)n);
    fclose(f);
    TheronV1SceneGroundReturnSource source,copy;
    assert(theron_v1_scene_ground_return_read(media,(size_t)n,md5,&source));
    copy=source; media[0]^=1;
    assert(!theron_v1_scene_ground_return_read(media,(size_t)n,md5,&source));
    assert(!memcmp(&source,&copy,sizeof source)); media[0]^=1;
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,media,
        (size_t)n,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    uint16_t call=source.dispatch.jp?0xb025u:0xb0a8u;
    uint16_t entry=source.dispatch.jp?0xb09eu:0xb121u;
    memory->bytes[call]=0x20; memory->bytes[call+1]=(uint8_t)entry;
    memory->bytes[call+2]=(uint8_t)(entry>>8);
    TheronV1BitmapBlockBus bus={memory,read_byte,NULL,NULL};
    TheronV1SceneGateOwner gate={.raw_return=0xa234,.pending=true};
    gate.gate.draw_entry=entry;
    TheronV1SceneGroundScan scan={.handle=0x1000,.active=false};
    uint8_t ram[8192],expected[8192],before[8192],saved[6]={1,2,3,4,5,6};
    memset(ram,0x55,sizeof ram);
    ram[1]=0x34; ram[2]=0xa2; ram[0x36]=0; ram[0x37]=0x10;
    ram[0x711]=0x12; ram[0x717]=0x34;
    for (unsigned family=0;family<256;++family) {
        ram[0x47]=(uint8_t)family;
        memcpy(expected,ram,sizeof ram);
        expected[0x4b]=0; expected[0x4c]=0x10;
        memcpy(expected+0xb6,saved,6);
        expected[0x71d]=0x12; expected[0x71e]=0x34;
        TheronV1SceneGroundReturnCall result;
        assert(theron_v1_scene_ground_return(&source,world,&gate,&scan,saved,ram,
            sizeof ram,&bus,0x70,0x81,0x42,false,&result));
        assert(!memcmp(ram,expected,sizeof ram));
        assert(result.next_pc==(family?(source.dispatch.jp?0xac24u:0xac32u):0xc1dfu));
        assert(result.return_pc==(family?(source.dispatch.jp?0xb0d6u:0xb159u):
                                         (source.dispatch.jp?0xb0b3u:0xb136u)));
        assert(result.a==family && result.x==(family?0:0x81) && result.y==0x42);
    }
    memcpy(before,ram,sizeof ram);
    TheronV1SceneGroundReturnCall result={0},old=result;
    scan.active=true;
    assert(!theron_v1_scene_ground_return(&source,world,&gate,&scan,saved,ram,
        sizeof ram,&bus,0x70,0,0,false,&result)); scan.active=false;
    scan.handle=0x0001;
    assert(!theron_v1_scene_ground_return(&source,world,&gate,&scan,saved,ram,
        sizeof ram,&bus,0x70,0,0,false,&result)); scan.handle=0x1000;
    memory->bytes[call+1]^=1;
    assert(!theron_v1_scene_ground_return(&source,world,&gate,&scan,saved,ram,
        sizeof ram,&bus,0x70,0,0,false,&result));
    assert(!memcmp(ram,before,sizeof ram) && !memcmp(&result,&old,sizeof result));
    free(memory); free(world); free(media); return 0;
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
    puts("PASS: source ground return and draw entry"); return 0;
}
