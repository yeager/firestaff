#include "theron_v1_scene_ground_lookup.h"
#include "theron_v1_track02_dungeon_map.h"
#include "theron_v1_track02_thing_data.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool lookup(const TheronV1SceneGroundLookupSource *source,
    const Theron_V1_World *world, unsigned m, unsigned x, unsigned y,
    const uint16_t *refs, size_t count, TheronV1SceneGroundLookup *out)
{
    const Theron_V1_Level *level=&world->levels[0][m];
    uint8_t column[THERON_MAX_MAP_SIZE];
    uint16_t prefix=0;
    size_t height=0;
    if (x<(unsigned)level->width && y<(unsigned)level->height) {
        height=(size_t)level->height;
        for (size_t row=0;row<height;++row) column[row]=level->source_tiles[row][x];
        unsigned index=level->source_cumulative_column_items/2u+x;
        prefix=world->source_initial_ground_columns[0][index];
    }
    return theron_v1_scene_ground_lookup_jp(source,world,1,(int)m,
        (uint8_t)x,(uint8_t)y,column,height,prefix,refs,count,out);
}

int main(int argc, char **argv)
{
    if (argc!=3) return 2;
    bool iso=!strcmp(argv[1],"iso");
    const char *md5=iso ? THERON_TRACK02_MD5_JP_ISO :
        !strcmp(argv[1],"bin") ? THERON_TRACK02_MD5_JP_BIN : NULL;
    FILE *f;
    if (!md5 || !(f=fopen(argv[2],"rb"))) return 2;
    if (fseek(f,0,SEEK_END)) { fclose(f); return 2; }
    long length=ftell(f);
    if (length<=0 || fseek(f,0,SEEK_SET)) { fclose(f); return 2; }
    size_t size=(size_t)length;
    uint8_t *media=malloc(size);
    if (!media || fread(media,1,size,f)!=size) { free(media); fclose(f); return 2; }
    fclose(f);
    TheronV1SceneGroundLookupSource source;
    assert(theron_v1_scene_ground_lookup_read_jp(media,size,md5,&source));
    /* Reconstruct the raw user coordinate space for the map parser. ISO
       data starts 224 sectors later; the unused prefix is not read. */
    size_t sectors=iso ? 0 : size/2352u;
    assert(iso ? size%2048u==0 : size%2352u==0);
    size_t ud_size=iso ? size+224u*2048u : sectors*2048u;
    uint8_t *ud=calloc(1,ud_size);
    Theron_V1_World *world=calloc(1,sizeof *world);
    Theron_DungeonData *dd=calloc(1,sizeof *dd);
    uint16_t refs[THERON_MAX_GROUND_REFS];
    assert(ud && world && dd);
    if (iso) memcpy(ud+224u*2048u,media,size);
    else for (size_t i=0;i<sectors;++i)
        memcpy(ud+i*2048u,media+i*2352u+16u,2048u);
    Theron_QuestBlockOffsets offsets;
    assert(theron_v1_track02_dungeon_map_quest_block_offsets_for_variant(
        THERON_TRACK02_VARIANT_JP_BIN,0,&offsets));
    assert(theron_v1_track02_dungeon_map_load_for_variant(ud,ud_size,
        THERON_TRACK02_VARIANT_JP_BIN,0,dd));
    world->source_thing_directory_verified[0]=1;
    world->source_column_thing_count_total[0]=dd->column_thing_count_total;
    size_t n=0;
    for (unsigned m=0;m<dd->map_count;++m) {
        Theron_V1_Level *level=&world->levels[0][m];
        world->level_loaded[0][m]=1;
        level->source_header_verified=1;
        level->width=dd->maps[m].header.x_dim;
        level->height=dd->maps[m].header.y_dim;
        level->source_cumulative_column_items=dd->cumulative_column_items[m];
        for (int x=0;x<level->width;++x)
            for (int y=0;y<level->height;++y) {
                uint8_t tile=dd->maps[m].tiles[x][y];
                level->source_tiles[y][x]=tile;
                if (tile&0x10u) {
                    size_t off=225u*2048u+offsets.ground_refs_offset+2u*n;
                    assert(n<THERON_MAX_GROUND_REFS && off+1<ud_size);
                    refs[n++]=(uint16_t)(ud[off]|(uint16_t)ud[off+1]<<8);
                }
            }
    }
    assert(theron_v1_world_bind_initial_ground_refs(world,1,dd,refs,n));
    TheronV1SceneGroundLookup out;
    for (unsigned m=0;m<dd->map_count;++m) {
        const Theron_V1_Level *level=&world->levels[0][m];
        for (int x=0;x<level->width;++x)
            for (int y=0;y<level->height;++y) {
                uint16_t ref, ordinal;
                assert(theron_v1_world_initial_ground_ref(world,1,(int)m,x,y,&ref,&ordinal));
                assert(lookup(&source,world,m,(unsigned)x,(unsigned)y,refs,n,&out));
                assert(out.handle==ref && out.ordinal==ordinal);
            }
    }
    assert(lookup(&source,world,0,1,0,refs,n,&out));
    /* The cold $5034 target at (1,0) resolves to $CC02. */
    assert(out.handle==0xcc02 && out.ordinal<n);
    size_t ordinal=out.ordinal;
    uint16_t original=refs[ordinal];
    refs[ordinal]=refs[(ordinal+1)%n];
    assert(lookup(&source,world,0,1,0,refs,n,&out));
    assert(out.handle==refs[ordinal] && out.ordinal==ordinal);
    refs[ordinal]=original;
    /* The current column may differ from the original map. */
    const uint8_t live_column[]={0x00,0x10,0x10};
    assert(theron_v1_scene_ground_lookup_jp(&source,world,1,0,1,2,
        live_column,sizeof live_column,0,refs,n,&out));
    assert(out.ordinal==1 && out.handle==refs[1]);
    assert(theron_v1_scene_ground_lookup_jp(&source,world,1,0,1,0,
        live_column,sizeof live_column,0,refs,n,&out));
    assert(out.ordinal==0xffff && out.handle==0xfffe);
    assert(!theron_v1_scene_ground_lookup_jp(&source,world,1,0,1,2,
        live_column,2,0,refs,n,&out));
    assert(!theron_v1_scene_ground_lookup_jp(&source,world,1,0,1,2,
        live_column,sizeof live_column,2000,refs,n,&out));
    assert(!lookup(&source,world,0,1,0,refs,ordinal,&out));
    assert(lookup(&source,world,0,255,255,NULL,0,&out));
    assert(out.handle==0xfffe && out.ordinal==0xffff);
    TheronV1SceneGroundLookup before=out;
    assert(!theron_v1_scene_ground_lookup_jp(&source,world,0,0,1,0,NULL,0,0,refs,n,&out));
    assert(out.handle==before.handle && out.ordinal==before.ordinal);
    media[0]^=1u;
    assert(!theron_v1_scene_ground_lookup_read_jp(media,size,md5,&source));
    free(dd); free(world); free(ud); free(media);
    return 0;
}
