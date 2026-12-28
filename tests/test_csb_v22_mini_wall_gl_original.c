/* F31 MINI map 2. At (6,16) facing west, F0115 shows Black Flame
 * 0x107f while the side wall at (4,17) owns potion 0xa004. */
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v1_fmtowns_cd.h"
#include "csb_v1_fmtowns_f0093_viewport_palette.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_source_projection.h"
#include "csb_v22_gl_viewport.h"
#include "firestaff_zip_extract.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 640, H = 400, TAIL = 10092 };
static uint8_t frames[2][W * H * 4];

/* CJDATA/MINI.DAT ends at 1579. PORTRAIT is the last directory at 1580.
 * Read just this prefix and validate the individual members in memory. */
static const size_t prefix = 1581u * CSB_FMTOWNS_CD_RAW_SECTOR_SIZE;

static int member(const uint8_t *image, const CSB_V1_FmtownsCdLayout *cd,
                  const char *dir, const char *name, uint8_t *out, size_t size,
                  uint32_t expected)
{
    const CSB_V1_FmtownsCdFile *entry = csb_v1_fmtowns_cd_find(cd, dir, name);
    uint32_t hash = 2166136261u;
    if (!entry || entry->size != size ||
        csb_v1_fmtowns_cd_extract(image, prefix, entry, out, size)) return 0;
    for (size_t i = 0; i < size; ++i) hash = (hash ^ out[i]) * 16777619u;
    return hash == expected;
}

static int draw(const uint8_t *image, const CSB_V1_FmtownsCdLayout *cd, int ja)
{
    static uint8_t mini[43208], graphics[402676], exe[284416], layout[10000];
    const char *dir = ja ? "CJDATA" : "CDATA";
    size_t size = ja ? 43208 : 42776;
    CSB_V1_DungeonData dungeon = {0};
    CSB_V1_BootProfile *p = calloc(1, sizeof(*p));
    CSB_V22_GLViewport viewport = {0};
    CSB_V1_FmtownsItemDecodeReceipt receipt = {0};
    uint8_t palette[256][3];
    float projection[16];
    int ok = 0, quads = 0, red = 0;
    if (!p) return 0;
    CSB_V1_RuntimeProfile *r = &p->runtime;
    p->fmtowns_graphics_size = ja ? 402676 : 402274;
    p->fmtowns_executable_size = ja ? 284416 : 283936;
    if (!member(image, cd, dir, "MINI.DAT", mini, size,
                ja ? 0x284799d1u : 0x494999c9u) ||
        !member(image, cd, dir, "GRAPHICS.DAT", graphics, p->fmtowns_graphics_size,
                ja ? 0x41dbd726u : 0x7d5a5e41u) ||
        !member(image, cd, NULL, ja ? "CHTWJ.EXP" : "CHTWE.EXP", exe,
                p->fmtowns_executable_size, ja ? 0xf937db45u : 0x3da136f6u) ||
        !csb_v1_fmtowns_graphics_copy_raw_item(graphics, p->fmtowns_graphics_size,
            696, layout, sizeof(layout), &receipt) || !receipt.valid ||
        !csb_v22_fmtowns_base_palette_rgb6(exe, p->fmtowns_executable_size, 0, palette))
        goto done;
    p->fmtowns_graphics_bytes = graphics;
    p->fmtowns_executable_bytes = exe;
    p->fmtowns_layout696_bytes = layout;
    p->fmtowns_layout696_size = receipt.stream_byte_count;
    /* F0093 sets on MINI map 2. Exclude the two-byte tail checksum. */
    csb_v1_fmtowns_f0093_viewport_palette(palette, 0, 10, 11);
    if (csb_v1_dungeon_load_source_bytes(&dungeon, mini + TAIL, size - TAIL - 2) ||
        csb_v1_dungeon_f0162_get_square_first_object_pc34(&dungeon, 2, 5, 16) != 0x107f ||
        csb_v1_dungeon_f0162_get_square_first_object_pc34(&dungeon, 2, 4, 17) != 0xa004)
        goto done;
    csb_v1_runtime_init(r, NULL);
    r->variant_id = p->variant_id = ja ? CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
    r->dungeon_handle = &dungeon;
    r->current_level = 2;
    r->party_x = r->party_state.PartyMapX = 6;
    r->party_y = r->party_state.PartyMapY = 16;
    r->party_dir = r->party_state.PartyDirection = 3;
    if (csb_v1_runtime_f0195_group_add_all_active_groups(r) <= 0 ||
        !csb_v22_source_projection(W, H, projection) ||
        !csb_v22_gl_viewport_open(&viewport, W, H, p, palette) ||
        !csb_v22_gl_viewport_draw(&viewport, p, r, palette, projection, frames[ja],
                                  sizeof(frames[ja]), W*4, &quads) || quads <= 0)
        goto done;
    /* Require visible hot coals in front of the party. */
    for (int y = H/2; y < H; ++y) for (int x = W/3; x < 2*W/3; ++x) {
        const uint8_t *rgb = frames[ja] + 4*(y*W+x);
        red += rgb[0] > 100 && rgb[0] > 2*rgb[1] && rgb[0] > 2*rgb[2];
    }
    printf("F31%c MINI map 2 (6,16,W) quads=%d red=%d\n", ja ? 'J' : 'E', quads, red);
    ok = red > 100;
done:
    if (!ok) fprintf(stderr, "F31%c MINI map 2 failed\n", ja ? 'J' : 'E');
    csb_v22_gl_viewport_close(&viewport);
    csb_v1_dungeon_free(&dungeon);
    free(p);
    return ok;
}

int main(int argc, char **argv)
{
    const char *name = "Dungeon Master Chaos Strikes Back (1990)(Victor)(Jp-En).img";
    CSB_V1_FmtownsCdLayout cd;
    SDL_GLContext context = NULL;
    SDL_Window *window = NULL;
    uint8_t *image = NULL;
    size_t size = 0;
    int result = 77;
    if (argc != 2) return 1;
    FILE *file = fopen(argv[1], "rb");
    if (!file) return 77;
    fclose(file);
    if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    window = SDL_CreateWindow("CSB MINI wall", W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window))) goto done;
    result = firestaff_zip_extract_range_by_name(argv[1], name, 0, prefix, &image, &size) ||
             size != prefix || csb_v1_fmtowns_cd_parse(image, size, &cd) ||
             !draw(image, &cd, 0) || !draw(image, &cd, 1) ||
             memcmp(frames[0], frames[1], sizeof(frames[0])) != 0;
    if (result) fprintf(stderr, "F31 MINI wall and Black Flame check failed\n");
done:
    free(image);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
