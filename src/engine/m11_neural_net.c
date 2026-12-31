#include "m11_neural_net.h"

#include <SDL3/SDL.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Each 3x3 convolution runs as Winograd F(4x4,3x3) (Lavin and Gray, "Fast
 * Algorithms for Convolutional Neural Networks", 2015): 36 products per 4x4
 * output tile and channel pair in place of 144. Pixels are stored with their
 * 64 features together, so every transform step is plain vector arithmetic. */

enum { F = 64, LAYERS = 34, IN = 3, OUT = 48, TILE = 4, SPAN = 6, FREQ = SPAN * SPAN,
       BATCH = 8, ROW4 = 4, PAD = 8, MAX_THREADS = 16, HEADER = 16 };

#if defined(__GNUC__) || defined(__clang__)
#define NEURAL_VECTORS 1
typedef float V __attribute__((vector_size(32), aligned(4), may_alias));
typedef int32_t VI __attribute__((vector_size(32), aligned(4), may_alias));
enum { VW = 8 };
#define KERNEL(name) name##_base
#define KERNEL_TARGET
#include "m11_neural_kernels.inc"
#undef KERNEL
#undef KERNEL_TARGET
#if defined(__x86_64__) || defined(__i386__)
#define NEURAL_AVX2 1
#define KERNEL(name) name##_avx2
#define KERNEL_TARGET __attribute__((target("avx2,fma")))
#include "m11_neural_kernels.inc"
#undef KERNEL
#undef KERNEL_TARGET
#endif
#endif

typedef struct Layer {
    float *weights; /* [FREQ][F / 16][F][16] */
    float bias[F], slope[F];
} Layer;

struct M11_NeuralNet {
    Layer layer[LAYERS];
    float *storage;
    int avx2;
};

static float half_to_float(unsigned h)
{
    const int exponent = (int)(h >> 10 & 31u);
    const float mantissa = (float)(h & 1023u);
    float value;
    if (exponent == 31) return NAN;
    value = exponent ? ldexpf(1024.0f + mantissa, exponent - 25) : ldexpf(mantissa, -24);
    return h & 0x8000u ? -value : value;
}

/* G k G^T for one 3x3 kernel. */
static void transform_kernel(const float k[9], float out[FREQ])
{
    static const float g[SPAN][3] = {
        {1.0f / 4, 0, 0}, {-1.0f / 6, -1.0f / 6, -1.0f / 6}, {-1.0f / 6, 1.0f / 6, -1.0f / 6},
        {1.0f / 24, 1.0f / 12, 1.0f / 6}, {1.0f / 24, -1.0f / 12, 1.0f / 6}, {0, 0, 1}};
    float half[SPAN][3];
    for (int i = 0; i < SPAN; ++i) for (int j = 0; j < 3; ++j)
        half[i][j] = g[i][0] * k[j] + g[i][1] * k[3 + j] + g[i][2] * k[6 + j];
    for (int i = 0; i < SPAN; ++i) for (int j = 0; j < SPAN; ++j)
        out[i * SPAN + j] = half[i][0] * g[j][0] + half[i][1] * g[j][1] + half[i][2] * g[j][2];
}

static int layer_in(int i) { return i ? F : IN; }
static int layer_out(int i) { return i == LAYERS - 1 ? OUT : F; }

static size_t file_size(void)
{
    size_t count = 0;
    for (int i = 0; i < LAYERS; ++i)
        count += (size_t)layer_out(i) * (size_t)layer_in(i) * 9u + (size_t)layer_out(i) +
            (i < LAYERS - 1 ? F : 0);
    return HEADER + count * 2u;
}

M11_NeuralNet *m11_neural_net_open(const char *path)
{
#ifndef NEURAL_VECTORS
    (void)path;
    return NULL;
#else
    static const uint8_t magic[HEADER] = {'F', 'S', 'N', 'E', 'T', 'X', '4', 1,
                                          F, 0, 0, 0, LAYERS, 0, 0, 0};
    const size_t size = file_size(), block = (size_t)FREQ * F * F;
    uint8_t *file = malloc(size + 1u);
    M11_NeuralNet *net = calloc(1, sizeof(*net));
    FILE *stream = path ? fopen(path, "rb") : NULL;
    int ok = stream && file && net && fread(file, 1, size + 1u, stream) == size &&
        !memcmp(file, magic, HEADER) && (net->storage = calloc(LAYERS * block, sizeof(float)));
    const uint8_t *at = file + HEADER;
    if (stream) fclose(stream);
    for (int i = 0; ok && i < LAYERS; ++i) {
        Layer *layer = &net->layer[i];
        const int inputs = layer_in(i), outputs = layer_out(i);
#define NEXT() (at += 2, half_to_float((unsigned)at[-2] | (unsigned)at[-1] << 8))
        layer->weights = net->storage + (size_t)i * block;
        for (int o = 0; o < outputs; ++o) for (int c = 0; c < inputs; ++c) {
            float kernel[9], wide[FREQ];
            for (int k = 0; k < 9; ++k) if (!isfinite(kernel[k] = NEXT())) ok = 0;
            transform_kernel(kernel, wide);
            for (int f = 0; f < FREQ; ++f)
                layer->weights[(((size_t)f * (F / 16) + (size_t)(o / 16)) * F + (size_t)c) * 16u +
                               (size_t)(o % 16)] = wide[f];
        }
        for (int o = 0; o < outputs; ++o) if (!isfinite(layer->bias[o] = NEXT())) ok = 0;
        for (int o = 0; o < F; ++o) {
            layer->slope[o] = 1.0f;
            if (i < LAYERS - 1 && !isfinite(layer->slope[o] = NEXT())) ok = 0;
        }
#undef NEXT
    }
    free(file);
    if (!ok) {
        m11_neural_net_close(net);
        return NULL;
    }
#ifdef NEURAL_AVX2
    /* FMA came with AVX2 on every processor that has it. */
    net->avx2 = SDL_HasAVX2() && __builtin_cpu_supports("fma");
#endif
    return net;
#endif
}

void m11_neural_net_close(M11_NeuralNet *net)
{
    if (!net) return;
    free(net->storage);
    free(net);
}

typedef struct Run {
    const M11_NeuralNet *net;
    float *page[2]; /* (rows + 2) x (columns + 2) pixels with an empty border */
    int columns, rows, tileRows, threads;
    int (*cancel)(void *);
    void *cancelContext;
    SDL_AtomicInt next, failed;
    SDL_Mutex *mutex;
    SDL_Condition *turn;
    int waiting, phase;
} Run;

/* The last thread to arrive prepares the next layer. */
static void finish_layer(Run *run)
{
    SDL_LockMutex(run->mutex);
    if (++run->waiting == run->threads) {
        run->waiting = 0;
        ++run->phase;
        SDL_SetAtomicInt(&run->next, 0);
        if (run->cancel && run->cancel(run->cancelContext)) SDL_SetAtomicInt(&run->failed, 1);
        SDL_BroadcastCondition(run->turn);
    } else {
        const int phase = run->phase;
        while (phase == run->phase) SDL_WaitCondition(run->turn, run->mutex);
    }
    SDL_UnlockMutex(run->mutex);
}

static int SDLCALL run_layers(void *argument)
{
    Run *run = argument;
#ifdef NEURAL_VECTORS
    const size_t stride = (size_t)(run->columns + 2) * F;
    float *scratch = malloc(sizeof(float) * 2u * FREQ * BATCH * F);
    if (!scratch) SDL_SetAtomicInt(&run->failed, 1);
    for (int i = 0; i < LAYERS; ++i) {
        const Layer *layer = &run->net->layer[i];
        /* A cancelled run still meets the other threads at every layer. */
        for (int row; !SDL_GetAtomicInt(&run->failed) &&
                 (row = SDL_AddAtomicInt(&run->next, 1)) < run->tileRows;) {
            for (int x = 0; x < run->columns / TILE; x += BATCH) {
                const int tiles = run->columns / TILE - x < BATCH ? run->columns / TILE - x : BATCH;
                const size_t at = (size_t)row * TILE * stride + (size_t)x * TILE * F;
                const float *from = run->page[i & 1] + at;
                float *to = run->page[!(i & 1)] + at + stride + F;
#ifdef NEURAL_AVX2
                if (run->net->avx2)
                    convolve_avx2(from, to, stride, tiles, layer->weights, layer->bias,
                                  layer->slope, scratch);
                else
#endif
                convolve_base(from, to, stride, tiles, layer->weights, layer->bias,
                              layer->slope, scratch);
            }
        }
        finish_layer(run);
    }
    free(scratch);
#else
    SDL_SetAtomicInt(&run->failed, 1);
#endif
    return 0;
}

static int SDLCALL run_helper(void *argument)
{
    (void)SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_LOW);
    return run_layers(argument);
}

/* The picture continues outside its border as in a mirror. Repeated edge
 * pixels would become lines there, which the network then sharpens. */
static int mirror(int value, int last)
{
    while (last > 0 && (value < 0 || value > last)) value = value < 0 ? -value : 2 * last - value;
    return last > 0 ? value : 0;
}

int m11_neural_net_run(const M11_NeuralNet *net, const uint8_t *rgb, int width, int height,
                       int threads, int (*cancel)(void *), void *cancelContext, uint8_t *out)
{
    SDL_Thread *helper[MAX_THREADS] = {0};
    Run run = {0};
    int ok = 0;
    if (!net || !rgb || !out || width < 1 || height < 1 || width > M11_NEURAL_MAX_SIDE ||
        height > M11_NEURAL_MAX_SIDE) return 0;
    run.net = net;
    run.cancel = cancel;
    run.cancelContext = cancelContext;
    /* A margin keeps the network's own border away from the picture. */
    run.columns = (width + 2 * PAD + TILE - 1) / TILE * TILE;
    run.rows = (height + 2 * PAD + TILE - 1) / TILE * TILE;
    run.tileRows = run.rows / TILE;
    run.threads = threads < 1 ? 1 : threads > MAX_THREADS ? MAX_THREADS : threads;
    const size_t stride = (size_t)(run.columns + 2) * F;
    const size_t count = stride * (size_t)(run.rows + 2);
    run.page[0] = calloc(count, sizeof(float));
    run.page[1] = calloc(count, sizeof(float));
    run.mutex = SDL_CreateMutex();
    run.turn = SDL_CreateCondition();
    if (run.page[0] && run.page[1] && run.mutex && run.turn) {
        for (int y = 0; y < run.rows; ++y) for (int x = 0; x < run.columns; ++x) {
            const uint8_t *from = rgb + ((size_t)mirror(y - PAD, height - 1) * (size_t)width +
                                         (size_t)mirror(x - PAD, width - 1)) * 3u;
            float *to = run.page[0] + (size_t)(y + 1) * stride + (size_t)(x + 1) * F;
            for (int c = 0; c < 3; ++c) to[c] = (float)from[c] / 255.0f;
        }
        /* The threads meet after each layer, so their number is fixed before
         * the first one starts to work. */
        SDL_LockMutex(run.mutex);
        int started = 1;
        for (int i = 1; i < run.threads; ++i)
            if ((helper[started] = SDL_CreateThread(run_helper, "Upscale", &run))) ++started;
        run.threads = started;
        SDL_UnlockMutex(run.mutex);
        (void)run_layers(&run);
        for (int i = 1; i < started; ++i) SDL_WaitThread(helper[i], NULL);
        ok = !SDL_GetAtomicInt(&run.failed);
    }
    if (ok) {
        const float *page = run.page[LAYERS & 1];
        for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
            const float *value = page + (size_t)(y + PAD + 1) * stride + (size_t)(x + PAD + 1) * F;
            const uint8_t *base = rgb + ((size_t)y * (size_t)width + (size_t)x) * 3u;
            for (int c = 0; c < 3; ++c) for (int v = 0; v < 4; ++v) for (int u = 0; u < 4; ++u) {
                float level = (float)base[c] + 255.0f * value[c * 16 + v * 4 + u];
                out[(((size_t)y * 4u + (size_t)v) * (size_t)width * 4u +
                     (size_t)x * 4u + (size_t)u) * 3u + (size_t)c] =
                    (uint8_t)(level <= 0.0f ? 0.0f : level >= 255.0f ? 255.0f : level + 0.5f);
            }
        }
    }
    SDL_DestroyCondition(run.turn);
    SDL_DestroyMutex(run.mutex);
    free(run.page[0]);
    free(run.page[1]);
    return ok;
}
