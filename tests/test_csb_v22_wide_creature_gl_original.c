/* Standalone panoramic GPU submission using original F31 geometry and art.
 * Live group owners are controlled here; this is not a natural-play capture. */
#include "csb_v22_gl_viewport.h"
#include "csb_v22_gl_frame_bridge.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v22_wide_scene.h"
#include "csb_v22_wide_potion.h"
#include "csb_v22_wide_visibility.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Projection-only bridge dependency for this standalone probe. */
void csb_v1_boot_viewport_origin_pc34(const CSB_V1_BootProfile *profile,
                                      int *x, int *y)
{
    (void)profile;
    if (x) *x = 0;
    if (y) *y = 0;
}

enum { W = 768, H = 216 };
static CSB_V22_WideScene scene;
static CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
static uint8_t first[W*H*4], second[W*H*4];
static uint8_t layout[65536];
static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    long length;
    uint8_t *bytes;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) || (length = ftell(f)) <= 0 ||
        length > 32*1024*1024 || fseek(f, 0, SEEK_SET) ||
        !(bytes = malloc((size_t)length))) { fclose(f); return NULL; }
    if (fread(bytes, 1, (size_t)length, f) != (size_t)length) {
        free(bytes); fclose(f); return NULL;
    }
    fclose(f); *size = (size_t)length; return bytes;
}
/* Locate the original square's first-Thing word without changing column
 * counts. Temporarily replacing that word isolates the object in a frame. */
static int first_thing_offset(const CSB_V1_DungeonData *d, int level, int x, int y)
{
    int column = x, index, offset;
    int square = csb_v1_dungeon_get_raw_square(d, level, x, y);
    if (square < 0 || !(square & 0x10)) return -1;
    for (int i = 0; i < level; ++i) column += d->level_widths[i];
    offset = 44 + d->level_count * 16 + column * 2;
    if (offset < 0 || offset + 2 > d->raw_size) return -1;
    index = d->raw_data[offset] | (d->raw_data[offset+1] << 8);
    for (int i = 0; i < y; ++i) {
        square = csb_v1_dungeon_get_raw_square(d, level, x, i);
        if (square < 0) return -1;
        if (square & 0x10) ++index;
    }
    offset = d->square_first_thing_base + index * 2;
    if (index >= d->square_first_thing_count || offset < 0 ||
        offset + 2 > d->raw_size ||
        (d->raw_data[offset] | (d->raw_data[offset+1] << 8)) !=
        csb_v1_dungeon_get_first_thing(d, level, x, y)) return -1;
    return offset;
}

static int check_floor_object(CSB_V1_DungeonData *dungeon,
    CSB_V1_BootProfile *profile, CSB_V1_RuntimeProfile *runtime,
    CSB_V22_GLViewport *viewport, const uint8_t palette[256][3],
    const float projection[16], int potion)
{
    int quads = 0;
    /* Place an original object record in an extra lateral corridor square.
     * Only the temporary first-Thing and next-Thing words are changed. */
    for (int level = 0; level < dungeon->level_count; ++level)
        for (int y = 0; y < dungeon->level_heights[level]; ++y)
            for (int x = 0; x < dungeon->level_widths[level]; ++x)
                for (int dir = 0; dir < 4; ++dir) {
                    int offset, changed = 0;
                    uint8_t saved[2];
                    runtime->current_level = level;
                    runtime->party_x = x; runtime->party_y = y;
                    runtime->party_dir = dir; runtime->active_group_state_count = 0;
                    if (!csb_v22_wide_scene_prepare(runtime, W, H, rects, &scene) ||
                        scene.things.count != 1) continue;
                    const CSB_V22_SceneThing *target = &scene.things.items[0];
                    if (target->type != 4 ||
                        (!potion && target->view_square != CSB_V22_NO_SOURCE_VIEW_SQUARE)) continue;
                    offset = first_thing_offset(dungeon, level, target->map_x, target->map_y);
                    if (offset < 0) continue;
                    memcpy(saved, dungeon->raw_data + offset, 2);
                    dungeon->raw_data[offset] = 0xfe;
                    dungeon->raw_data[offset+1] = 0xff;
                    int empty = csb_v22_gl_viewport_draw_wide_contents(
                        viewport, profile, runtime, palette, projection,
                        second, sizeof(second), W*4, &quads);
                    if (!empty) {
                        memcpy(dungeon->raw_data + offset, saved, 2);
                        continue;
                    }
                    for (int type = 5; type <= 10; ++type) {
                        if ((type == 8) != potion) continue;
                        for (int index = 0; index < dungeon->thing_type_counts[type] &&
                             index < 8; ++index) {
                            uint16_t handle = (uint16_t)((type << 10) | index | (potion ? 0xc000 : 0));
                            int bytes = 0;
                            const uint8_t *record = csb_v1_dungeon_get_thing_record(
                                dungeon, handle, NULL, NULL, &bytes);
                            if (!record || bytes < 4 || record < dungeon->raw_data ||
                                record + bytes > dungeon->raw_data + dungeon->raw_size) continue;
                            uint8_t *mutable_record = dungeon->raw_data +
                                (record - dungeon->raw_data);
                            uint8_t next[2], old_subtype = mutable_record[3];
                            if (potion) mutable_record[3] = 6;
                            memcpy(next, mutable_record, 2);
                            mutable_record[0] = 0xfe; mutable_record[1] = 0xff;
                            dungeon->raw_data[offset] = (uint8_t)handle;
                            dungeon->raw_data[offset+1] = (uint8_t)(handle >> 8);
                            int rendered = csb_v22_gl_viewport_draw_wide_contents(
                                viewport, profile, runtime, palette, projection,
                                first, sizeof(first), W*4, &quads);
                            memcpy(mutable_record, next, 2);
                            if (potion) mutable_record[3] = old_subtype;
                            dungeon->raw_data[offset] = 0xfe;
                            dungeon->raw_data[offset+1] = 0xff;
                            changed = 0;
                            if (!rendered) continue;
                            for (size_t i = 0; i < sizeof(first); i += 4)
                                changed += memcmp(first+i, second+i, 3) != 0;
                            if (changed >= 5) {
                                memcpy(dungeon->raw_data + offset, saved, 2);
                                printf("F31 wide floor object: changed=%d type=%d\n", changed, type);
                                return 1;
                            }
                        }
                    }
                    memcpy(dungeon->raw_data + offset, saved, 2);
                }
    return 0;
}

int main(int argc, char **argv)
{
    CSB_V1_DungeonData dungeon = {0};
    CSB_V1_BootProfile profile = {0};
    CSB_V1_RuntimeProfile *runtime = NULL;
    CSB_V22_GLViewport viewport = {0};
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    uint8_t palette[256][3] = {{0}};
    uint8_t *graphics = NULL, *exe = NULL, *backup = NULL;
    size_t graphics_size = 0, exe_size = 0, changed = 0;
    float projection[16];
    CSB_V1_FmtownsItemDecodeReceipt layout_receipt;
    int result = 1, quads = 0, found = 0;
    if (argc != 5) return 1;
    graphics = read_file(argv[2], &graphics_size);
    exe = read_file(argv[3], &exe_size);
    if (!graphics || !exe) { result = 77; goto done; }
    {
        FILE *f = fopen(argv[1], "rb");
        if (!f) { result = 77; goto done; }
        fclose(f);
    }
    if (csb_v1_dungeon_load_from_file(&dungeon, argv[1]) ||
        csb_v1_dungeon_initialize_new_game_sft_pc34(&dungeon) ||
        csb_v1_dungeon_initialize_new_game_things_pc34(&dungeon) ||
        !csb_v22_fmtowns_base_palette_rgb6(exe, exe_size, 0, palette)) goto done;
    runtime = &profile.runtime;
    csb_v1_runtime_init(runtime, NULL);
    runtime->variant_id = strcmp(argv[4], "J") == 0
        ? CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
    profile.variant_id = runtime->variant_id;
    runtime->dungeon_handle = &dungeon;
    runtime->current_level = 1;
    runtime->dungeon_view_palette_index = 0;
    profile.fmtowns_graphics_bytes = graphics;
    profile.fmtowns_graphics_size = graphics_size;
    profile.fmtowns_executable_bytes = exe;
    profile.fmtowns_executable_size = exe_size;
    if (!csb_v1_fmtowns_graphics_copy_raw_item(graphics, graphics_size,
            696, layout, sizeof(layout), &layout_receipt) || !layout_receipt.valid)
        goto done;
    profile.fmtowns_layout696_bytes = layout;
    profile.fmtowns_layout696_size = layout_receipt.stream_byte_count;
    for (int i = 0; i < CSB_V22_F31_SURFACE_COUNT; ++i) {
        rects[i].width = rects[i].height = 16;
        rects[i].u0 = rects[i].v0 = 0.1f;
        rects[i].u1 = rects[i].v1 = 0.9f;
    }
    if (!SDL_Init(SDL_INIT_VIDEO)) { result = 77; goto done; }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    window = SDL_CreateWindow("CSB wide creatures", W, H,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window))) {
        result = 77; goto done;
    }
    if (!csb_v22_gl_viewport_open(&viewport, W, H, &profile, palette) ||
        !csb_v22_gl_frame_bridge_projection(W, H, projection)) goto done;
    /* The original map does not provide an unobstructed off-source
     * group pose. Carve a temporary corridor around the original L1
     * group at (15,5), preserving the Thing-index flags. */
    backup=malloc((size_t)dungeon.raw_size);
    if (!backup || dungeon.level_count<=1 ||
        dungeon.level_widths[1]<=15 || dungeon.level_heights[1]<=8) goto done;
    memcpy(backup,dungeon.raw_data,(size_t)dungeon.raw_size);
    const int level=1, gx=15, gy=5;
    int handle=csb_v1_dungeon_get_first_thing(&dungeon,level,gx,gy);
    int group_offset=first_thing_offset(&dungeon,level,gx,gy), bytes=0;
    const uint8_t *record=csb_v1_dungeon_get_thing_record(
        &dungeon,(uint16_t)handle,NULL,NULL,&bytes);
    if (handle<0 || handle>=0xfffe || ((handle>>10)&15)!=4 ||
        group_offset<0 || !record || bytes<4) goto done;
    size_t record_offset=(size_t)(record-dungeon.raw_data);
    if (record<dungeon.raw_data || record_offset+4>(size_t)dungeon.raw_size) goto done;
    for (int x=0;x<dungeon.level_widths[level];++x)
        for (int y=0;y<dungeon.level_heights[level];++y) {
            int offset=first_thing_offset(&dungeon,level,x,y);
            int sq=dungeon.level_offsets[level]+x*dungeon.level_heights[level]+y;
            dungeon.raw_data[sq]=(dungeon.raw_data[sq]&0x10)|0x20;
            if (offset>=0 && offset!=group_offset) {
                dungeon.raw_data[offset]=0xfe; dungeon.raw_data[offset+1]=0xff;
            }
        }
    dungeon.raw_data[record_offset]=0xfe; dungeon.raw_data[record_offset+1]=0xff;
    runtime->current_level=level; runtime->party_x=12; runtime->party_y=8;
    runtime->party_dir=0; runtime->active_group_state_count=0;
    CSB_V22_WideVisibility visibility;
    if (!csb_v22_wide_scene_prepare(runtime,W,H,rects,&scene) ||
        scene.things.count!=1 ||
        !csb_v22_wide_visibility_build(&scene.cells,&visibility)) goto done;
    const CSB_V22_SceneThing *g=&scene.things.items[0];
    if (g->type!=4 || g->view_square!=CSB_V22_NO_SOURCE_VIEW_SQUARE ||
        visibility.blocker[scene.things.cell_indices[0]]>=0) goto done;
    CSB_V1_RuntimeActiveGroupState *owner=&runtime->active_group_state[0];
    memset(owner,0,sizeof(*owner)); owner->valid=1; owner->group_thing=g->handle;
    owner->map_index=level; owner->map_x=gx; owner->map_y=gy;
    owner->cells=g->group_cells; owner->directions=0xaa;
    runtime->active_group_state_count=1;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,first,sizeof(first),W*4,&quads)) goto done;
    dungeon.raw_data[group_offset]=0xfe; dungeon.raw_data[group_offset+1]=0xff;
    runtime->active_group_state_count=0; owner->valid=0;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,second,sizeof(second),W*4,&quads)) goto done;
    dungeon.raw_data[group_offset]=(uint8_t)handle;
    dungeon.raw_data[group_offset+1]=(uint8_t)(handle>>8);
    /* Check contrast in the projected right-side group region. */
    for (int y=75;y<115;++y) for (int x=610;x<756;++x) {
        size_t i=((size_t)y*W+x)*4;
        int delta=0;
        for (int c=0;c<3;++c) {
            int v=abs((int)first[i+c]-(int)second[i+c]);
            if (v>delta) delta=v;
        }
        changed+=delta>=40;
    }
    if (changed<500) goto done;
    /* Unresolved owners must reject without touching the output. */
    memset(first,0x53,sizeof(first));
    if (csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,
            palette,projection,first,sizeof(first),W*4,&quads)) goto done;
    for (size_t i=0;i<sizeof(first);++i) if (first[i]!=0x53) goto done;
    /* Exercise every F31 creature dispatch through the actual wide GL
     * viewport. Keep the original group record and map placement, changing
     * only its type and count in this private in-memory fixture. DUNGEON.C
     * G0243 and DEFS.H GROUP define types 0 through 26 and the count bits.
     * This checks visible 3D dispatch, not each creature's natural pose. */
    runtime->active_group_state_count=1; owner->valid=1;
    owner->cells=0xffu;
    uint8_t old_type=dungeon.raw_data[record_offset+4];
    uint8_t old_count=dungeon.raw_data[record_offset+14];
    dungeon.raw_data[record_offset+14]&=(uint8_t)~0x60u;
    for (int type=0;type<=26;++type) {
        size_t visible=0;
        dungeon.raw_data[record_offset+4]=(uint8_t)type;
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,
                palette,projection,first,sizeof(first),W*4,&quads)) {
            fprintf(stderr,"F31 creature type %d failed to dispatch\n",type);
            goto done;
        }
        for (size_t i=0;i<sizeof(first);i+=4) {
            int delta=0;
            for (int c=0;c<3;++c) {
                int d=abs((int)first[i+c]-(int)second[i+c]);
                if (d>delta) delta=d;
            }
            visible+=delta>=40;
        }
        if (visible<5) {
            fprintf(stderr,"F31 creature type %d has no visible pixels\n",type);
            goto done;
        }
    }
    /* The burning creatures light the dungeon around them: Black Flame red,
     * Rive blue. A Screamer changes only its own place. */
    {
        static const int types[4]={6,11,8,19};
        size_t lit[4]={0};
        long tint[4]={0};
        for (int k=0;k<4;++k) {
            dungeon.raw_data[record_offset+4]=(uint8_t)types[k];
            if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,
                    palette,projection,first,sizeof(first),W*4,&quads)) goto done;
            for (size_t i=0;i<sizeof(first);i+=4) {
                int red=(int)first[i]-second[i],green=(int)first[i+1]-second[i+1],
                    blue=(int)first[i+2]-second[i+2];
                if (red+green+blue<4) continue;
                ++lit[k]; tint[k]+=red-blue;
            }
            printf("F31%s wide GPU: creature type %d lights %zu pixels, red over blue %ld\n",
                   argv[4],types[k],lit[k],tint[k]);
        }
        /* Without their light these were 794, 864 and 2,325 pixels. */
        if (lit[1]<2000 || lit[2]<1300 || lit[3]<2650 || tint[1]<=0 || tint[2]>=0) goto done;
    }
    dungeon.raw_data[record_offset+4]=old_type;
    dungeon.raw_data[record_offset+14]=old_count;
    runtime->active_group_state_count=0; owner->valid=0;
    printf("F31%s wide GPU: all 27 creature types visibly dispatched\n",argv[4]);
    printf("F31%s wide GPU: off-source creature changed=%zu quads=%d unresolved=rejected\n",
           argv[4],changed,quads);
    memcpy(dungeon.raw_data,backup,(size_t)dungeon.raw_size);
    if (!check_floor_object(&dungeon,&profile,runtime,&viewport,palette,projection,0) ||
        !check_floor_object(&dungeon,&profile,runtime,&viewport,palette,projection,1)) goto done;
    result = 0;
done:
    csb_v22_gl_viewport_close(&viewport);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    if (runtime) {
        runtime->dungeon_handle = NULL;
        csb_v1_runtime_cleanup(runtime);
    }
    csb_v1_dungeon_free(&dungeon);
    free(graphics); free(exe); free(backup);
    return result;
}
