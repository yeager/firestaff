/* The jointed creature format: a small body written here must load, move with
 * its joints and loop its walk. A damaged file must be refused. */
#include "dm1_modern_creature_sculpt.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #x); return 1; } } while (0)

enum { TYPE = 97, VERTICES = 3, JOINTS = 2, WALK = 4, STRIKE = 3,
       HEAD = 36, VERTEX = 40, FACES = HEAD + VERTICES * VERTEX, FRAMES = FACES + 6,
       SIZE = FRAMES + (WALK + STRIKE) * JOINTS * 48 };
static unsigned char body[SIZE + 25];
static const char *directory;

static void put_word(unsigned char *p, unsigned value)
{
    for (int i = 0; i < 4; ++i) p[i] = (unsigned char)(value >> (8 * i));
}

static void put_number(unsigned char *p, float value)
{
    unsigned bits;
    memcpy(&bits, &value, sizeof(bits));
    put_word(p, bits);
}

/* Joint 0 rests. Joint 1 slides by its frame number, or 10 + strike frame. */
static void make_body(void)
{
    static const unsigned head[6] = { 1, VERTICES, 3, JOINTS, WALK, STRIKE };
    static const unsigned char weight[VERTICES][2] = { { 255, 0 }, { 0, 255 }, { 127, 128 } };
    memset(body, 0, sizeof(body));
    memcpy(body, "DMSC", 4);
    for (int i = 0; i < 6; ++i) put_word(body + 4 + 4 * i, head[i]);
    put_number(body + 28, 0.7f);
    put_number(body + 32, 64.0f);
    for (int i = 0; i < VERTICES; ++i) {
        unsigned char *p = body + HEAD + i * VERTEX;
        put_number(p, (float)i);
        put_number(p + 20, 1.0f);
        p[33] = 1;
        p[36] = weight[i][0];
        p[37] = weight[i][1];
        body[FACES + 2 * i] = (unsigned char)i;
    }
    for (int f = 0; f < WALK + STRIKE; ++f)
        for (int j = 0; j < JOINTS; ++j) {
            unsigned char *p = body + FRAMES + (f * JOINTS + j) * 48;
            for (int d = 0; d < 3; ++d) put_number(p + 20 * d, 1.0f);
            if (j) put_number(p + 12, f < WALK ? (float)f : (float)(10 + f - WALK));
        }
}

static int load(size_t size, DM1ModernCreatureSculpt *sculpt)
{
    char path[2100];
    FILE *file;
    snprintf(path, sizeof(path), "%s/%02d_body.mesh", directory, TYPE);
    file = fopen(path, "wb");
    if (!file || fwrite(body, 1, size, file) != size || fclose(file)) {
        fprintf(stderr, "cannot write %s\n", path);
        exit(1);
    }
    return dm1_modern_creature_sculpt_load(TYPE, sculpt);
}

static int refused(size_t size)
{
    DM1ModernCreatureSculpt s;
    int loaded = load(size, &s);
    int empty = !s.vertices && !s.indices && !s.frames && !s.vertexCount;
    dm1_modern_creature_sculpt_free(&s);
    make_body();
    return !loaded && empty;
}

/* Version 2 tells which indices belong to thin surfaces. */
static void make_thin(unsigned solid, float opacity)
{
    make_body();
    memmove(body + HEAD + 8, body + HEAD, SIZE - HEAD);
    put_word(body + 4, 2);
    put_word(body + HEAD, solid);
    put_number(body + HEAD + 4, opacity);
}

/* Version 3 adds the hem and the waves of a liquid. */
static void make_liquid(float hem, float swell, float waves, unsigned beats)
{
    make_thin(0, 0.6f);
    memmove(body + HEAD + 24, body + HEAD + 8, SIZE - HEAD);
    put_word(body + 4, 3);
    put_number(body + HEAD + 8, hem);
    put_number(body + HEAD + 12, swell);
    put_number(body + HEAD + 16, waves);
    put_word(body + HEAD + 20, beats);
}

static int near(float a, float b) { return fabsf(a - b) < 1e-4f; }

int main(int argc, char **argv)
{
    DM1ModernCreatureSculpt s;
    float out[VERTICES][6];
    char path[2100];
    FILE *file;
    CHECK(argc == 2);
    directory = argv[1];
    /* The loader looks for the maps to find the directory. */
    snprintf(path, sizeof(path), "%s/%02d_surface.jpg", directory, TYPE);
    file = fopen(path, "wb");
    CHECK(file && !fclose(file));

    make_body();
    CHECK(load(SIZE, &s));
    CHECK(s.vertexCount == VERTICES && s.indexCount == 3 && s.jointCount == JOINTS);
    CHECK(s.solid == 3 && near(s.opacity, 1) && near(dm1_modern_creature_sculpt_fade(&s, 0), 1));
    CHECK(near(s.span, 0.7f) && near(s.frame, 64.0f));
    CHECK(dm1_modern_creature_sculpt_pose(&s, 0, 0, out));
    CHECK(near(out[0][0], 0) && near(out[1][0], 1) && near(out[2][0], 2));
    CHECK(near(out[1][5], 1));
    /* A quarter turn is the second frame, and an eighth lies between two. */
    CHECK(dm1_modern_creature_sculpt_pose(&s, 1.57079633f, 0, out));
    CHECK(near(out[0][0], 0) && near(out[1][0], 2) && near(out[2][0], 2 + 128 / 255.0f));
    CHECK(dm1_modern_creature_sculpt_pose(&s, 0.78539816f, 0, out) && near(out[1][0], 1.5f));
    /* The last frame leads back to the first, also for a negative phase. */
    CHECK(dm1_modern_creature_sculpt_pose(&s, -0.78539816f, 0, out) && near(out[1][0], 2.5f));
    /* The blow ends on the last strike frame, whatever the walk does. */
    CHECK(dm1_modern_creature_sculpt_pose(&s, 2, 1, out) && near(out[1][0], 13));
    CHECK(dm1_modern_creature_sculpt_pose(&s, 2, 9, out) && near(out[1][0], 13));
    CHECK(dm1_modern_creature_sculpt_pose(&s, 0, 0.5f, out) && near(out[1][0], 12));
    CHECK(!dm1_modern_creature_sculpt_pose(&s, NAN, 0, out));
    CHECK(!dm1_modern_creature_sculpt_pose(&s, 0, INFINITY, out));
    dm1_modern_creature_sculpt_free(&s);
    CHECK(!s.vertices && !dm1_modern_creature_sculpt_pose(&s, 0, 0, out));

    CHECK(refused(0) && refused(HEAD - 1) && refused(SIZE - 1) && refused(SIZE + 1));
    body[0] = 'X'; CHECK(refused(SIZE));
    put_word(body + 4, DM1_MODERN_SCULPT_VERSION + 1); CHECK(refused(SIZE));
    put_word(body + 8, 0xffffffffu); CHECK(refused(SIZE));
    put_word(body + 12, 0xffffffffu); CHECK(refused(SIZE));
    put_word(body + 16, DM1_MODERN_SCULPT_MAX_JOINTS + 1); CHECK(refused(SIZE));
    put_word(body + 20, 0); CHECK(refused(SIZE));
    put_word(body + 24, 1); CHECK(refused(SIZE));
    put_number(body + 28, 0); CHECK(refused(SIZE));
    put_number(body + 32, -1); CHECK(refused(SIZE));
    put_number(body + HEAD, NAN); CHECK(refused(SIZE));
    body[HEAD + 32] = JOINTS; CHECK(refused(SIZE));
    body[HEAD + 36] = 254; CHECK(refused(SIZE));
    body[FACES] = VERTICES; CHECK(refused(SIZE));
    put_number(body + FRAMES, INFINITY); CHECK(refused(SIZE));
    CHECK(load(SIZE, &s));
    dm1_modern_creature_sculpt_free(&s);

    make_thin(0, 0.25f);
    CHECK(load(SIZE + 8, &s) && s.solid == 0 && near(s.opacity, 0.25f));
    CHECK(s.vertexCount == VERTICES && near(s.vertices[2].position[0], 2));
    CHECK(near(dm1_modern_creature_sculpt_fade(&s, 0), 0) &&
          near(dm1_modern_creature_sculpt_fade(&s, 1), 1));
    dm1_modern_creature_sculpt_free(&s);
    make_thin(3, 1); CHECK(load(SIZE + 8, &s) && s.solid == 3);
    dm1_modern_creature_sculpt_free(&s);
    make_thin(0, 0.25f); CHECK(refused(SIZE));
    make_thin(0, 0.25f); CHECK(refused(HEAD + 4));
    make_thin(2, 0.25f); CHECK(refused(SIZE + 8));
    make_thin(6, 0.25f); CHECK(refused(SIZE + 8));
    make_thin(0, 1.5f); CHECK(refused(SIZE + 8));
    make_thin(0, NAN); CHECK(refused(SIZE + 8));

    /* Without a hem a body that is thin all over does not dissolve. */
    make_liquid(0, 0.1f, 2, 1);
    CHECK(load(SIZE + 24, &s) && s.solid == 0 && near(s.opacity, 0.6f));
    CHECK(near(dm1_modern_creature_sculpt_fade(&s, 0), 1));
    /* The surface rises and falls along its normal, and the loop closes. */
    CHECK(dm1_modern_creature_sculpt_pose(&s, 0, 0, out));
    const float rest = out[0][2], x = out[0][0];
    CHECK(near(x, 0) && fabsf(rest) <= 0.1f);
    CHECK(near(out[0][3] * out[0][3] + out[0][4] * out[0][4] + out[0][5] * out[0][5], 1));
    CHECK(dm1_modern_creature_sculpt_pose(&s, 1.57079633f, 0, out));
    CHECK(fabsf(out[0][2] - rest) > 0.01f && fabsf(out[0][2]) <= 0.1f && near(out[0][0], x));
    CHECK(dm1_modern_creature_sculpt_pose(&s, 6.28318531f, 0, out) && near(out[0][2], rest));
    dm1_modern_creature_sculpt_free(&s);
    make_liquid(1, 0, 0, 0);
    CHECK(load(SIZE + 24, &s) && near(dm1_modern_creature_sculpt_fade(&s, 0), 0) &&
          near(dm1_modern_creature_sculpt_fade(&s, 1), 1));
    dm1_modern_creature_sculpt_free(&s);
    make_liquid(0, 0.1f, 2, 1); CHECK(refused(HEAD + 20));
    make_liquid(3, 0.1f, 2, 1); CHECK(refused(SIZE + 24));
    make_liquid(0, 0.3f, 2, 1); CHECK(refused(SIZE + 24));
    make_liquid(0, 0.1f, NAN, 1); CHECK(refused(SIZE + 24));
    make_liquid(0, 0.1f, 2, 65); CHECK(refused(SIZE + 24));
    puts("dm1_modern_creature_sculpt: PASS");
    return 0;
}
