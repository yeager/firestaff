/* DM1 Modern's scanned floor items in the CSB scene, without original media. */
#include "csb_v22_gl_scan.h"
#include "dm1_modern_fittings.h"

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

/* DM1's other models have rows for their own subtypes only. */
static const int authored[][3] = {
    {9, 0, 498}, {10, 0, 533}, {10, 9, 517},
    {10, 24, 561}, {10, 32, 525}, {10, 50, 577},
    {10, 26, 502}, {10, 27, 559}, {10, 28, 560}
};
enum { AUTHORED = sizeof(authored) / sizeof(authored[0]) };

int main(void)
{
    int graphic = -1, models = 0;
    CSB_V22_Scan none = {0};
    /* G535 holds the coins, which keep their CSB models. */
    CHECK(!csb_v22_scan_load(&none, 10, 6, 535) && !csb_v22_scan_load(&none, 10, 6, 535));
    CHECK(!none.vertices);
    for (graphic = 498; graphic <= 583; ++graphic) {
        CSB_V22_Scan scan = {0};
        int found = 0;
        for (int type = 5; type <= 10 && !found; ++type) {
            csb_v22_scan_free(&scan);
            /* A subtype without its own DM1 row uses the graphic alone. */
            found = csb_v22_scan_load(&scan, type, 99, graphic);
        }
        for (int i = 0; i < AUTHORED && !found; ++i)
            if (authored[i][2] == graphic)
                found = csb_v22_scan_load(&scan, authored[i][0], authored[i][1], graphic);
        if (!found) continue;
        ++models;
        CHECK(scan.vertex_count >= 3 && scan.vertex_count % 3 == 0 &&
              scan.vertex_count <= CSB_V22_SCAN_MAX_VERTICES &&
              (scan.width == CSB_V22_SCAN_TEXTURE_SIZE ||
               scan.width == 2 * CSB_V22_SCAN_TEXTURE_SIZE));
        float low = 9.0f, wide = 0.0f;
        for (int i = 0; i < scan.vertex_count; ++i) {
            const float *v = scan.vertices + i * 8;
            CHECK(fabsf(v[5] * v[5] + v[6] * v[6] + v[7] * v[7] - 1.0f) < 0.01f);
            CHECK(v[3] > 0.0f && v[3] < 1.0f && v[4] > 0.0f && v[4] < 1.0f);
            low = fminf(low, v[1]);
            wide = fmaxf(wide, fabsf(v[0]));
            /* The three corners read three different painted texels. */
            const size_t at = ((size_t)(v[4] * 512.0f) * (size_t)scan.width +
                               (size_t)(v[3] * (float)scan.width)) * 4u;
            CHECK(scan.color[at + 3] >= 128 && scan.detail[at + 2] == 255);
            CHECK(scan.detail[at + 3] > 0);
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
    /* The cheese is a round wheel, 8 pixels high, with the wax on top. */
    CSB_V22_Scan cheese = {0};
    float deep = 0.0f;
    graphic = 525;
    CHECK(csb_v22_scan_load(&cheese, 10, 32, graphic));
    for (int i = 0; i < cheese.vertex_count; ++i)
        deep = fmaxf(deep, fabsf(cheese.vertices[i * 8 + 2]));
    CHECK(cheese.height > 0.07f && cheese.height < 0.12f && deep > 0.10f && deep < 0.14f);
    csb_v22_scan_free(&cheese);
    /* The chest has brass and wood, and the flask glass above its drink. */
    CSB_V22_Scan chest = {0}, flask = {0};
    graphic = 498;
    CHECK(csb_v22_scan_load(&chest, 9, 0, graphic) && chest.metallic_bands);
    CHECK(chest.height > 0.28f && chest.height < 0.32f);
    csb_v22_scan_free(&chest);
    graphic = 566;
    CHECK(csb_v22_scan_load(&flask, 8, 0, graphic));
    int shiny = 0, green = 0;
    for (int i = 0; i < CSB_V22_SCAN_TEXTURE_SIZE * CSB_V22_SCAN_TEXTURE_SIZE; ++i) {
        const uint8_t *c = flask.color + (size_t)i * 4u;
        shiny += c[3] && flask.detail[(size_t)i * 4u + 3u] < 40;
        green += c[3] && c[1] > 2 * c[0] && c[3] < 255;
    }
    CHECK(shiny > 1000 && green > 1000);
    CHECK(!flask.clear_from);
    csb_v22_scan_free(&flask);
    /* An empty flask keeps its solid stopper first and its clear glass last. */
    graphic = 579;
    CHECK(csb_v22_scan_load(&flask, 8, 20, graphic));
    CHECK(flask.clear_from > 0 && flask.clear_from < flask.vertex_count &&
          flask.clear_from % 3 == 0);
    float stopper = 9.0f, glass = 0.0f;
    for (int i = 0; i < flask.vertex_count; i += 3) {
        const float *v = flask.vertices + i * 8;
        const float middle = (v[1] + v[9] + v[17]) / 3.0f;
        if (i < flask.clear_from) stopper = fminf(stopper, middle);
        else glass = fmaxf(glass, middle);
    }
    CHECK(stopper >= glass);
    csb_v22_scan_free(&flask);
    /* The wall fittings are one graphic high, with their back on the wall. */
    for (unsigned kind = 1; kind <= DM1_FITTING_TORCH; ++kind) {
        CSB_V22_Scan fitting = {0};
        graphic = -(int)kind;
        CHECK(csb_v22_scan_load_fitting(&fitting, kind));
        CHECK(csb_v22_scan_load_fitting(&fitting, kind)); /* Once is enough. */
        CHECK(fitting.vertex_count > 0 && fitting.vertex_count % 3 == 0 &&
              fitting.vertex_count <= CSB_V22_SCAN_MAX_VERTICES);
        float low = 9.0f, high = -9.0f, back = 9.0f, front = -9.0f;
        for (int i = 0; i < fitting.vertex_count; ++i) {
            const float *v = fitting.vertices + i * 8;
            low = fminf(low, v[1]);
            high = fmaxf(high, v[1]);
            back = fminf(back, v[2]);
            front = fmaxf(front, v[2]);
            CHECK(v[3] >= 0.0f && v[3] <= 1.0f && v[4] >= 0.0f && v[4] <= 1.0f);
            CHECK(fabsf(v[0]) <= fitting.half_width);
        }
        CHECK(high - low > 0.9f && high - low < 1.75f && back > -0.125f && front > 0.1f);
        CHECK(agreeing(fitting.vertices, fitting.vertex_count) > 0.95f);
        csb_v22_scan_free(&fitting);
    }
    CHECK(!csb_v22_scan_load_fitting(&none, 0));
    CHECK(!csb_v22_scan_load_fitting(&none, DM1_FITTING_TORCH + 1));
    graphic = -1;
    printf("%d shared models\n", models);
    CHECK(models == 84);
    return 0;
}
