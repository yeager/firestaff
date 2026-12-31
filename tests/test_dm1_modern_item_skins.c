/* The fine surface maps of floor items fit the meshes they were made for. */
#include "dm1_modern_creature_skin.h"
#include "dm1_modern_item_mesh.h"

#include <stdio.h>
#include <stdlib.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "line %d, graphic %u: %s\n", __LINE__, graphic, #x); return 1; } } while (0)

int main(void)
{
    unsigned graphic, found = 0;
    for (graphic = 498; graphic <= 583; ++graphic) {
        const DM1ModernItemImport *model = NULL;
        for (unsigned type = 5; type <= 10 && !model; ++type)
            model = dm1_modern_floor_graphic_import(type, 99, graphic, NULL);
        uint8_t *maps = dm1_modern_item_skin_load(graphic);
        if (!model) { CHECK(!maps); continue; }
        CHECK(dm1_modern_scan_graphic(model) == graphic);
        const unsigned corners = model->rest->indexCount;
        uint16_t *uv = dm1_modern_item_skin_corners(graphic, corners);
        CHECK(!uv == !maps);
        CHECK(!dm1_modern_item_skin_corners(graphic, corners + 3));
        if (!maps) continue;
        /* The maps correct the vertex colours, so the average change is small,
         * and most triangles cover part of the page. */
        double sum = 0, slope = 0;
        unsigned flat = 0;
        for (size_t i = 0; i < DM1_MODERN_ITEM_SKIN_BYTES; i += 4) {
            sum += 4.0 / 65025.0 * maps[i + 1] * maps[i + 1];
            slope += maps[DM1_MODERN_ITEM_SKIN_BYTES + i];
        }
        sum /= DM1_MODERN_ITEM_SKIN_BYTES / 4;
        slope /= DM1_MODERN_ITEM_SKIN_BYTES / 4;
        for (unsigned i = 0; i < corners; i += 3) {
            const uint16_t *p = uv + 2u * i;
            const double area = ((double)p[2] - p[0]) * ((double)p[5] - p[1]) -
                                ((double)p[3] - p[1]) * ((double)p[4] - p[0]);
            flat += area == 0;
        }
        printf("G%u ratio %.2f slope %.0f flat %u of %u\n", graphic, sum, slope, flat, corners / 3);
        CHECK(sum > 0.6 && sum < 1.6 && slope > 107 && slope < 147);
        CHECK(flat < corners / 6);
        free(uv);
        free(maps);
        ++found;
    }
    graphic = 0;
    CHECK(!dm1_modern_scan_graphic(NULL) && !dm1_modern_item_skin_load(1000));
    CHECK(found >= 50);
    printf("PASS %u floor items have maps\n", found);
    return 0;
}
