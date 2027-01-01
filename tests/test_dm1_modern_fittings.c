/* The modelled wall fittings of DM1 Modern, their fine maps and the wall
 * ornaments that they stand for. */
#include "dm1_modern_creature_skin.h"
#include "dm1_modern_fittings.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "line %d, kind %u: %s\n", __LINE__, kind, #x); return 1; } } while (0)

int main(void)
{
    /* DUNVIEW.C F0107: the ornament numbers of PC 3.4. */
    static const int ornaments[] = {-1, 10, 25, 35, 36, 37, 38, 44, 45, 46};
    unsigned kind = 0, known = 0;
    for (int ornament = -1; ornament < 256; ++ornament) {
        known += dm1_modern_fitting_kind(ornament) != DM1_FITTING_NONE;
        /* Alcoves, the amalgam and fittings with a model keep their own code. */
        if (dm1_modern_fitting_turns(ornament))
            CHECK(ornament > 3 && ornament < 56 &&
                  dm1_modern_fitting_kind(ornament) == DM1_FITTING_NONE);
    }
    CHECK(dm1_modern_fitting_turns(24) && dm1_modern_fitting_turns(43));
    CHECK(known == DM1_FITTING_TORCH);
    CHECK(!dm1_modern_fitting_mesh(0) && !dm1_modern_fitting_mesh(DM1_FITTING_TORCH + 1));
    for (kind = 1; kind <= DM1_FITTING_TORCH; ++kind) {
        const Dm1ModernFittingMesh *mesh = dm1_modern_fitting_mesh(kind);
        CHECK(dm1_modern_fitting_kind(ornaments[kind]) == kind);
        CHECK(mesh && mesh->vertexCount && mesh->vertexCount <= 65535);
        CHECK(mesh->indexCount && mesh->indexCount % 3 == 0);
        CHECK(mesh->upsideDown == (kind == DM1_FITTING_LEVER_DOWN));
        CHECK(mesh->gain > 0 && mesh->depth > 0 && mesh->depth < 0.5f);
        for (unsigned i = 0; i < mesh->indexCount; ++i)
            CHECK(mesh->indices[i] < mesh->vertexCount);
        /* As high as the graphic or up to two thirds more, and never behind the wall
         * except for the part that is set into it. */
        int lowest = 32767, highest = -32768, out = -32768, in = 32767;
        for (unsigned i = 0; i < mesh->vertexCount; ++i) {
            const Dm1ModernFittingVertex *v = mesh->vertices + i;
            const double length = sqrt((double)v->normal[0] * v->normal[0] +
                (double)v->normal[1] * v->normal[1] + (double)v->normal[2] * v->normal[2]);
            CHECK(length > 100 && length < 135);
            if (v->position[1] < lowest) lowest = v->position[1];
            if (v->position[1] > highest) highest = v->position[1];
            if (v->position[2] > out) out = v->position[2];
            if (v->position[2] < in) in = v->position[2];
        }
        printf("kind %u: %d to %d high, %d to %d out\n", kind, lowest, highest, in, out);
        CHECK(highest - lowest > DM1_MODERN_FITTING_UNIT * 9 / 10 &&
              highest - lowest < DM1_MODERN_FITTING_UNIT * 7 / 4);
        CHECK(out > 0 && out < DM1_MODERN_FITTING_UNIT && in > -DM1_MODERN_FITTING_UNIT / 8);

        uint8_t *maps = dm1_modern_item_skin_load(mesh->skin);
        uint16_t *uv = dm1_modern_item_skin_corners(mesh->skin, mesh->indexCount);
        CHECK(maps && uv);
        CHECK(!dm1_modern_item_skin_corners(mesh->skin, mesh->indexCount + 3));
        double sum = 0;
        for (size_t i = 0; i < DM1_MODERN_ITEM_SKIN_BYTES; i += 4)
            sum += 4.0 / 65025.0 * maps[i + 1] * maps[i + 1];
        sum /= DM1_MODERN_ITEM_SKIN_BYTES / 4;
        unsigned flat = 0;
        for (unsigned i = 0; i < mesh->indexCount; i += 3) {
            const uint16_t *p = uv + 2u * i;
            flat += ((double)p[2] - p[0]) * ((double)p[5] - p[1]) ==
                    ((double)p[3] - p[1]) * ((double)p[4] - p[0]);
        }
        printf("  ratio %.2f, flat %u of %u\n", sum, flat, mesh->indexCount / 3);
        CHECK(sum > 0.6 && sum < 1.6 && flat < mesh->indexCount / 18);
        free(uv);
        free(maps);
    }
    printf("PASS %u wall fittings\n", kind - 1);
    return 0;
}
