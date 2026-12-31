/* Checks the fast convolutions against a plain reading of the same weights,
 * then the background view on a drawn picture. No game data is needed. */
#include "m11_modern_hud_scaler.h"
#include "m11_neural_net.h"
#include "m11_neural_view.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #c); return 1; } } while (0)

enum { SIDE = 9, WIDE = 28, F = 64, LAYERS = 34 };

static float half(const uint8_t *p)
{
    const unsigned h = p[0] | (unsigned)p[1] << 8;
    const int e = (int)(h >> 10 & 31u);
    const float v = e ? ldexpf(1024.0f + (float)(h & 1023u), e - 25) : ldexpf((float)(h & 1023u), -24);
    return h & 0x8000u ? -v : v;
}

/* The network as its definition reads: zero border, 3x3 sums, PReLU. The
 * picture gets 8 mirrored pixels on each side and fills whole 4x4 tiles. */
static int plain(const uint8_t *file, const uint8_t *rgb, uint8_t *out)
{
    float *page = calloc(WIDE * WIDE * F, sizeof(float)), *next = calloc(WIDE * WIDE * F, sizeof(float));
    const uint8_t *at = file + 16;
    if (!page || !next) return 0;
    for (int y = 0; y < WIDE; ++y) for (int x = 0; x < WIDE; ++x) for (int c = 0; c < 3; ++c) {
        const int p = abs(x - 8) % (2 * SIDE - 2), q = abs(y - 8) % (2 * SIDE - 2);
        const int u = p < SIDE ? p : 2 * SIDE - 2 - p, v = q < SIDE ? q : 2 * SIDE - 2 - q;
        page[(y * WIDE + x) * F + c] = (float)rgb[(v * SIDE + u) * 3 + c] / 255.0f;
    }
    for (int l = 0; l < LAYERS; ++l) {
        const int in = l ? F : 3, outs = l == LAYERS - 1 ? 48 : F;
        const uint8_t *bias = at + (size_t)outs * (size_t)in * 18u, *slope = bias + outs * 2;
        for (int o = 0; o < outs; ++o) {
            float k[F * 9];
            for (int i = 0; i < in * 9; ++i) k[i] = half(at + ((size_t)o * (size_t)in * 9u + (size_t)i) * 2u);
            for (int y = 0; y < WIDE; ++y) for (int x = 0; x < WIDE; ++x) {
                float sum = half(bias + o * 2);
                for (int v = 0; v < 3; ++v) for (int u = 0; u < 3; ++u) {
                    const int q = y + v - 1, p = x + u - 1;
                    if (p < 0 || q < 0 || p >= WIDE || q >= WIDE) continue;
                    for (int c = 0; c < in; ++c) sum += k[c * 9 + v * 3 + u] * page[(q * WIDE + p) * F + c];
                }
                if (l < LAYERS - 1 && sum < 0) sum *= half(slope + o * 2);
                next[(y * WIDE + x) * F + o] = sum;
            }
        }
        at = slope + (l < LAYERS - 1 ? F * 2 : 0);
        float *swap = page;
        page = next;
        next = swap;
    }
    for (int y = 0; y < SIDE * 4; ++y) for (int x = 0; x < SIDE * 4; ++x) for (int c = 0; c < 3; ++c) {
        const float v = (float)rgb[(y / 4 * SIDE + x / 4) * 3 + c] +
            255.0f * page[((y / 4 + 8) * WIDE + x / 4 + 8) * F + c * 16 + y % 4 * 4 + x % 4];
        out[(y * SIDE * 4 + x) * 3 + c] = (uint8_t)SDL_clamp(v + 0.5f, 0.0f, 255.0f);
    }
    free(page);
    free(next);
    return 1;
}

static int stop(void *count) { return ++*(int *)count > 3; }

static int net_checks(const char *path)
{
    static uint8_t rgb[SIDE * SIDE * 3], want[SIDE * SIDE * 48], got[SIDE * SIDE * 48], again[sizeof(got)];
    size_t size = 0;
    uint8_t *file = SDL_LoadFile(path, &size);
    int asked = 0, worst = 0;
    CHECK(file && size == 2426608u);
    CHECK(!m11_neural_net_open(NULL) && !m11_neural_net_open("no-such-file"));
    /* A damaged download must not be used: too short, or not a number. */
    CHECK(SDL_SaveFile("neural_net_test.tmp", file, size - 2u));
    CHECK(!m11_neural_net_open("neural_net_test.tmp"));
    const uint8_t kept = file[17];
    file[17] = 0x7e;
    CHECK(SDL_SaveFile("neural_net_test.tmp", file, size));
    CHECK(!m11_neural_net_open("neural_net_test.tmp"));
    (void)SDL_RemovePath("neural_net_test.tmp");
    file[17] = kept;
    M11_NeuralNet *net = m11_neural_net_open(path);
#if !defined(__GNUC__) && !defined(__clang__)
    if (!net) return 77;
#endif
    CHECK(net);
    for (int i = 0; i < SIDE * SIDE; ++i) {
        const int on = (i % SIDE > 3) ^ (i / SIDE > 5);
        rgb[i * 3] = on ? 170 : 30;
        rgb[i * 3 + 1] = on ? 136 : 60;
        rgb[i * 3 + 2] = (uint8_t)(i * 7 % 3 * 85);
    }
    CHECK(m11_neural_net_run(net, rgb, SIDE, SIDE, 1, NULL, NULL, got));
    CHECK(m11_neural_net_run(net, rgb, SIDE, SIDE, 3, NULL, NULL, again));
    CHECK(!memcmp(got, again, sizeof(got)));
    CHECK(plain(file, rgb, want));
    for (size_t i = 0; i < sizeof(got); ++i) worst = SDL_max(worst, abs(got[i] - want[i]));
    printf("largest difference from the plain network: %d\n", worst);
    CHECK(worst <= 1);
    CHECK(!m11_neural_net_run(net, rgb, SIDE, SIDE, 2, stop, &asked, again) && asked > 3);
    CHECK(!m11_neural_net_run(net, rgb, 0, SIDE, 1, NULL, NULL, again));
    m11_neural_net_close(net);
    SDL_free(file);
    return 0;
}

enum { W = M11_NEURAL_VIEW_W, H = M11_NEURAL_VIEW_H, OW = M11_NEURAL_VIEW_OUT_W };

/* Bricks in three grays, and a red block that can move. */
static void scene(uint8_t *rgb, int block, int bricks)
{
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x, rgb += 3) {
        const int joint = y % 20 == 0 || (x + y / 20 * 16) % bricks == 0;
        rgb[0] = rgb[1] = rgb[2] = joint ? 68 : (x * 5 + y * 3) % 17 ? 170 : 136;
        if (y >= 60 && y < 80 && x >= block && x < block + 20) rgb[0] = 204, rgb[1] = rgb[2] = 0;
    }
}

/* Largest difference between two pictures outside a frame of source pixels. */
static int outside(const uint8_t *a, const uint8_t *b, int left, int right)
{
    int worst = 0;
    for (int y = 0; y < H * 4; ++y) for (int x = 0; x < OW; ++x) {
        if (y / 4 >= 44 && y / 4 < 96 && x / 4 >= left && x / 4 < right) continue;
        for (int c = 0; c < 3; ++c)
            worst = SDL_max(worst, abs(a[(y * OW + x) * 3 + c] - b[(y * OW + x) * 3 + c]));
    }
    return worst;
}

static int view_checks(const char *path)
{
    static uint8_t one[M11_NEURAL_VIEW_BYTES], two[sizeof(one)], other[sizeof(one)];
    static uint8_t first[sizeof(one) * 16], done[sizeof(first)], moved[sizeof(first)], out[sizeof(first)];
    double error = 0.0;
    scene(one, 60, 32);
    scene(two, 66, 32);
    scene(other, 150, 27);
    CHECK(!SDL_setenv_unsafe("FIRESTAFF_UPSCALE_WEIGHTS", "no-such-file", 1));
    (void)M11_NeuralView_Draw(one, out);
    CHECK(!M11_NeuralView_Wait(10000));
    CHECK(!M11_NeuralView_Draw(one, out));
    M11_NeuralView_Close();
    CHECK(!SDL_setenv_unsafe("FIRESTAFF_UPSCALE_WEIGHTS", path, 1));
    CHECK(M11_NeuralView_Draw(one, first) == 1);
    CHECK(M11_NeuralView_Wait(60000));
    CHECK(M11_NeuralView_TakeFinished() && !M11_NeuralView_TakeFinished());
    CHECK(M11_NeuralView_Draw(one, done) == 2);
    CHECK(memcmp(first, done, sizeof(done)));
    /* The colors stay those of the source. */
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) for (int c = 0; c < 3; ++c) {
        int sum = 0;
        for (int i = 0; i < 16; ++i) sum += done[((y * 4 + i / 4) * OW + x * 4 + i % 4) * 3 + c];
        error += (double)sum / 16.0 - one[(y * W + x) * 3 + c];
    }
    printf("mean color drift %.3f\n", error / (double)sizeof(one));
    CHECK(fabs(error) < 1.0 * (double)sizeof(one));
    /* While the block moves, the wall around it keeps its finished picture. */
    CHECK(M11_NeuralView_Draw(two, moved) == 1);
    CHECK(!outside(moved, done, 58, 88) && memcmp(moved, done, sizeof(done)));
    CHECK(M11_NeuralView_Wait(60000));
    CHECK(M11_NeuralView_Draw(two, moved) == 2);
    CHECK(!outside(moved, done, 44, 102));
    /* Another view starts over. The first two are still at hand. */
    CHECK(M11_NeuralView_Draw(other, out) == 1 && M11_NeuralView_Wait(60000));
    CHECK(M11_NeuralView_Draw(one, out) == 2 && !memcmp(out, done, sizeof(done)));
    CHECK(M11_NeuralView_Draw(two, out) == 2 && !memcmp(out, moved, sizeof(done)));
    /* The part that was enlarged alone equals the same place in a whole view. */
    M11_NeuralView_Close();
    CHECK(M11_NeuralView_Draw(two, out) == 1 && M11_NeuralView_Wait(60000));
    CHECK(M11_NeuralView_Draw(two, out) == 2);
    {
        size_t wrong = 0;
        for (size_t i = 0; i < sizeof(out); ++i) wrong += abs(out[i] - moved[i]) > 8;
        printf("partial view: %u of %u values differ by more than 8\n", (unsigned)wrong, (unsigned)sizeof(out));
        CHECK(wrong * 1000u < sizeof(out));
    }
    /* Closing in the middle of the work is safe. */
    scene(one, 10, 40);
    CHECK(M11_NeuralView_Draw(one, out) == 1);
    M11_NeuralView_Close();
    M11_NeuralView_Close();
    CHECK(!M11_NeuralView_TakeFinished());
    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    int result = net_checks(argv[1]);
    if (!result) result = view_checks(argv[1]);
    if (!result) puts("Real-ESRGAN dungeon view passed");
    return result;
}
