/* DM1 Modern's scanned floor items in the CSB scene, without original media. */
#include "csb_v22_gl_scan.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "line %d, graphic %d: %s\n", __LINE__, graphic, #x); return 1; } } while (0)

static float area(const float *a, const float *b, const float *c, float normal[3])
{
    float u[3], v[3];
    for (int k = 0; k < 3; ++k) { u[k] = b[k] - a[k]; v[k] = c[k] - a[k]; }
    normal[0] = u[1] * v[2] - u[2] * v[1];
    normal[1] = u[2] * v[0] - u[0] * v[2];
    normal[2] = u[0] * v[1] - u[1] * v[0];
    return sqrtf(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
}

/* Share of triangles whose winding agrees with their corner normals. */
static float agreeing(const float *v, int count)
{
    int good = 0, all = 0;
    for (int i = 0; i + 2 < count; i += 3) {
        const float *a = v + i * 8, *b = a + 8, *c = b + 8;
        float n[3], dot = 0.0f;
        if (!(area(a, b, c, n) > 1e-9f)) continue;
        for (int k = 0; k < 3; ++k) dot += n[k] * (a[5 + k] + b[5 + k] + c[5 + k]);
        ++all;
        good += dot > 0.0f;
    }
    return all ? (float)good / (float)all : 0.0f;
}

int main(void)
{
    int graphic = -1, models = 0;
    CSB_V22_Scan none = {0};
    CHECK(!csb_v22_scan_load(&none, 9, 0, 498) && !csb_v22_scan_load(&none, 9, 0, 498));
    CHECK(!none.vertices);
    for (graphic = 498; graphic <= 583; ++graphic) {
        CSB_V22_Scan scan = {0};
        int found = 0;
        for (int type = 5; type <= 10 && !found; ++type) {
            csb_v22_scan_free(&scan);
            /* A subtype without its own DM1 row uses the graphic alone. */
            found = csb_v22_scan_load(&scan, type, 99, graphic);
        }
        if (!found) continue;
        ++models;
        CHECK(scan.vertex_count >= 3 && scan.vertex_count % 3 == 0 &&
              scan.vertex_count <= CSB_V22_SCAN_MAX_VERTICES);
        float low = 9.0f, wide = 0.0f;
        for (int i = 0; i < scan.vertex_count; ++i) {
            const float *v = scan.vertices + i * 8;
            CHECK(fabsf(v[5] * v[5] + v[6] * v[6] + v[7] * v[7] - 1.0f) < 0.01f);
            CHECK(v[3] > 0.0f && v[3] < 1.0f && v[4] > 0.0f && v[4] < 1.0f);
            low = fminf(low, v[1]);
            wide = fmaxf(wide, fabsf(v[0]));
            /* The three corners read three different painted texels. */
            const size_t at = ((size_t)(v[4] * 512.0f) * 512u + (size_t)(v[3] * 512.0f)) * 4u;
            CHECK(scan.color[at + 3] >= 128 && scan.detail[at + 2] == 255);
            CHECK(scan.detail[at + 3] >= 127);
        }
        CHECK(low > -0.02f && low < 0.02f && scan.height > 0.0f && scan.height < 0.5f);
        CHECK(wide > 0.03f && wide < 0.6f);
        CHECK(agreeing(scan.vertices, scan.vertex_count) > 0.75f);
        const float x = scan.vertices[0];
        csb_v22_scan_mirror(scan.vertices, scan.vertex_count);
        CHECK(scan.vertices[0] == -x);
        CHECK(agreeing(scan.vertices, scan.vertex_count) > 0.75f);
        csb_v22_scan_free(&scan);
        CHECK(!scan.vertices && !scan.color);
    }
    /* Plain steel, mithril and black steel share the greaves graphic. */
    CSB_V22_Scan tones[CSB_V22_SCAN_TONES] = {{0}};
    static const int greaves[3] = {40, 45, 50};
    graphic = 521;
    for (int i = 0; i < 3; ++i)
        CHECK(csb_v22_scan_tone(tones, 6, greaves[i], graphic) == &tones[i]);
    CHECK(csb_v22_scan_tone(tones, 6, 45, graphic) == &tones[1]);
    CHECK(memcmp(tones[0].color, tones[1].color, CSB_V22_SCAN_TEXTURE_BYTES));
    CHECK(memcmp(tones[0].color, tones[2].color, CSB_V22_SCAN_TEXTURE_BYTES));
    for (int i = 0; i < 3; ++i) csb_v22_scan_free(&tones[i]);
    graphic = -1;
    printf("%d shared models\n", models);
    CHECK(models == 65);
    return 0;
}
