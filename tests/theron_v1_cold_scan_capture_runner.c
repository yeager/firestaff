#include "theron_v1_scene_cold_scan_jp.h"
#include "theron_v1_scene_cold_detach_jp.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_track02.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[2][8192]; } Bank;
static bool bank_view(void *context,uint8_t bank,TheronV1SceneGroundBank *out)
{
    if (bank<0x74u || bank>0x75u) return false;
    Bank *b=context;
    *out=(TheronV1SceneGroundBank){bank,b->bytes[bank-0x74u],sizeof b->bytes[0]};
    return true;
}

static uint8_t *read_file(const char *path,size_t *size)
{
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) { if (f) fclose(f); return NULL; }
    long n=ftell(f);
    if (n<=0 || n>128L*1024L*1024L || fseek(f,0,SEEK_SET)) {
        fclose(f); return NULL;
    }
    uint8_t *bytes=malloc((size_t)n);
    if (!bytes || fread(bytes,1,(size_t)n,f)!=(size_t)n) {
        free(bytes); fclose(f); return NULL;
    }
    fclose(f); *size=(size_t)n; return bytes;
}

#define REQUIRE(x) do { if (!(x)) { fprintf(stderr,"FAIL at line %d: %s\n",__LINE__,#x); goto done; } } while (0)

int main(int argc,char **argv)
{
    if (argc!=4) return 2;
    const char *md5=!strcmp(argv[1],"bin") ? THERON_TRACK02_MD5_JP_BIN :
        !strcmp(argv[1],"iso") ? THERON_TRACK02_MD5_JP_ISO : NULL;
    if (!md5) return 2;
    int result=1;
    size_t size=0,ram_size=0;
    uint8_t *track=read_file(argv[2],&size), *ram=read_file(argv[3],&ram_size);
    Theron_V1_World *world=calloc(1,sizeof *world);
    Bank bank;
    TheronV1SceneColdScanSource source;
    uint8_t mpr=0;
    TheronV1SceneColdScan scan;
    REQUIRE(track && ram && world && ram_size==8192u);
    REQUIRE(theron_v1_scene_cold_scan_read_jp(track,size,md5,&source));
    REQUIRE(scene_media_copy_user(track,size,md5,0x81800u+12u*8192u,
        bank.bytes[0],sizeof bank.bytes[0]));
    REQUIRE(scene_media_copy_user(track,size,md5,0x81800u+13u*8192u,
        bank.bytes[1],sizeof bank.bytes[1]));
    theron_v1_world_init(world);
    REQUIRE(theron_v1_startup_runtime_load_initial_level_verified_only(world,track,
        size,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    REQUIRE(theron_v1_scene_cold_scan_begin_jp(&source,ram[0xefb],ram[0xda],
        ram[0x40],ram[0x41],ram[0x3f],ram+0xc0b,0xf0,&scan));
    static const uint16_t handles[]={0xd808,0xd807,0xd806};
    for (unsigned i=0;i<3;i++) {
        REQUIRE(scan.route==THERON_COLD_SCAN_HANDLER && scan.handle==handles[i] &&
            scan.cursor==i+3u && scan.x==1u && scan.y==0u);
        /* The observed non-head path mutates the live bank records.
         * The capture supplies $32 and slot RAM at the handler return. */
        uint16_t ground;
        REQUIRE(theron_v1_world_initial_ground_ref(world,world->current_dungeon,
            world->current_level,scan.x,scan.y,&ground,NULL) && ground==0xcc02u);
        REQUIRE(theron_v1_scene_cold_scan_detach_resume_jp(&source,&scan,ground,
            ram[0x32],ram+0xc0b,0xf0,bank_view,&bank,&mpr,&scan));
    }
    REQUIRE(scan.route==THERON_COLD_SCAN_GROUND && scan.cursor==30u);
    int dungeon=world->current_dungeon,level=world->current_level;
    REQUIRE(dungeon==1 && level==0 && scan.x<THERON_MAX_MAP_SIZE);
    const Theron_V1_Level *map=&world->levels[0][level];
    unsigned column=map->source_cumulative_column_items/2u+scan.x;
    REQUIRE(column<world->source_column_thing_count_total[0] &&
        column<256u && scan.y<(unsigned)map->height);
    TheronV1ScenePostGroundState post={.count_da=ram[0xda],
        .selected_2df3=ram[0xdf3],.previous_2e39=ram[0xe39],
        .stage0_bounds=(uint16_t)(ram[0x977]|(uint16_t)ram[0x97b]<<8)};
    memcpy(post.old_292b,ram+0x92b,3);
    memcpy(post.new_292e,ram+0x92e,3);
    REQUIRE(theron_v1_scene_cold_scan_ground_jp(&source,&scan,world,dungeon,level,
        &map->source_tiles[0][scan.x],0,0,NULL,0,bank_view,&bank,&mpr,&post,&scan)==false);
    uint8_t live_column[THERON_MAX_MAP_SIZE];
    for (int y=0;y<map->height;y++) live_column[y]=map->source_tiles[y][scan.x];
    REQUIRE(theron_v1_scene_cold_scan_ground_jp(&source,&scan,world,dungeon,level,
        live_column,(size_t)map->height,world->source_initial_ground_columns[0][column],
        world->source_initial_ground_refs[0],world->source_initial_ground_ref_count[0],
        bank_view,&bank,&mpr,&post,&scan));
    REQUIRE(scan.route==THERON_COLD_SCAN_DRAW_C807 && scan.handle==0xcc02u &&
        mpr==0x74u && !memcmp(post.old_292b,post.new_292e,3));
    result=0;
done:
    free(world); free(ram); free(track);
    if (!result) printf("PASS: %s captured cold scan and authentic map ground\n",argv[1]);
    return result;
}
