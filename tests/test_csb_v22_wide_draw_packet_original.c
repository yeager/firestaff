#include "csb_v22_wide_draw_packet.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int corridor(void *context, int level, int x, int y)
{
    (void)context; (void)level; (void)x; (void)y;
    return 0x20;
}

int main(void)
{
    const char *path = getenv("FIRESTAFF_CSB_GRAPHICS_DAT");
    static CSB_V22_WideCells cells;
    static CSB_V22_WideMesh mesh;
    static CSB_V22_WideDrawPacket packet;
    static uint8_t atlas[CSB_V22_F31_ATLAS_RGBA_BYTES], palette[256][3];
    CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
    FILE *f;
    uint8_t *graphics;
    long size;
    int floor_count = 0, ceiling_count = 0, ok;
    if (!path || !(f = fopen(path, "rb"))) return 77;
    if (fseek(f, 0, SEEK_END) || (size = ftell(f)) <= 0 ||
        size > 32 * 1024 * 1024 || fseek(f, 0, SEEK_SET)) {
        fclose(f); return 1;
    }
    graphics = malloc((size_t)size);
    if (!graphics) { fclose(f); return 1; }
    ok = fread(graphics, 1, (size_t)size, f) == (size_t)size;
    fclose(f);
    /* Only atlas coordinates are tested, so a diagnostic palette suffices. */
    for (int i = 0; i < 256; ++i)
        palette[i][0] = palette[i][1] = palette[i][2] = (uint8_t)(i & 63);
    if (!ok || !csb_v22_fmtowns_build_albedo_atlas(graphics, (size_t)size,
            palette, atlas, sizeof(atlas), rects)) { free(graphics); return 1; }
    free(graphics);
    if (!csb_v22_wide_cells_build(corridor, NULL, 0, 10, 10, 0, 32, 9, &cells) ||
        !csb_v22_wide_mesh_build(&cells, 0, 0, NULL, NULL, NULL, &mesh) ||
        !csb_v22_wide_draw_packet_build(&mesh, rects, &packet) ||
        packet.vertex_count != mesh.quad_count * 6) return 1;
    if (rects[CSB_V22_F31_FLOOR_SET0].u0 == rects[CSB_V22_F31_CEILING_SET0].u0 &&
        rects[CSB_V22_F31_FLOOR_SET0].v0 == rects[CSB_V22_F31_CEILING_SET0].v0)
        return 1;
    for (int q = 0; q < mesh.quad_count; ++q) {
        const CSB_V22_MeshQuad *quad = &mesh.quads[q];
        int family = quad->surface == CSB_V22_MESH_FLOOR ? CSB_V22_F31_FLOOR_SET0 :
                     quad->surface == CSB_V22_MESH_CEILING ? CSB_V22_F31_CEILING_SET0 : -1;
        if (family < 0) return 1;
        if (family == CSB_V22_F31_FLOOR_SET0) ++floor_count;
        else {
            ++ceiling_count;
            if (quad->normal[1] != -1) return 1;
        }
        const float *v = &packet.vertices[q * 6 * CSB_V22_DRAW_VERTEX_FLOATS];
        if (v[3] != rects[family].u0 || v[4] != rects[family].v0) return 1;
    }
    printf("Original F31 atlas: %d floor and %d ceiling quads use distinct regions\n",
           floor_count, ceiling_count);
    /* The ceiling of the party's row goes on behind it. */
    int row = 0;
    for (int i = 0; i < cells.count; ++i) row += cells.cells[i].depth == 0;
    return floor_count == 93 && ceiling_count == 93 + row ? 0 : 1;
}
