#include "m11_neural_view.h"

#include "m11_modern_hud_scaler.h"
#include "m11_neural_net.h"

#include <SDL3/SDL.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = M11_NEURAL_VIEW_W, H = M11_NEURAL_VIEW_H, S = M11_NEURAL_SCALE,
       BYTES = M11_NEURAL_VIEW_BYTES, OUT_BYTES = BYTES * S * S,
       /* About 74 MB. Turning on the spot and walking back use them. */
       KEPT_VIEWS = 48,
       /* Source pixels around a change that the network sees and replaces. */
       SEEN = 24, REPLACED = 12 };

/* The smooth HUD scaler works on palette pages. Returns zero when a picture
 * has more than 256 colors, which a source page never has. */
static int smooth(M11_ModernHudScaler *scaler, const uint8_t *rgb, int width, int height,
                  uint8_t *rgba)
{
    uint8_t *page = malloc((size_t)width * (size_t)height), palette[256][3] = {{0}};
    int colors = 0, last = 0, ok = page != NULL;
    for (int i = 0; ok && i < width * height; ++i, rgb += 3) {
        if (!colors || memcmp(palette[last], rgb, 3u)) {
            for (last = 0; last < colors && memcmp(palette[last], rgb, 3u);) ++last;
            if (last == 256) ok = 0;
            else if (last == colors) memcpy(palette[colors++], rgb, 3u);
        }
        if (ok) page[i] = (uint8_t)last;
    }
    ok = ok && m11_modern_hud_scaler_draw(scaler, page, width, height,
        (const uint8_t (*)[3])palette, NULL, 0, S, rgba, (size_t)width * S * 4u);
    free(page);
    return ok;
}

static float luma(const float *c) { return 0.299f * c[0] + 0.587f * c[1] + 0.114f * c[2]; }

/* The network shifts hues and brightness of flat areas. Take most of the hue
 * from the smooth enlargement, and the slow part of the brightness error back
 * from the source. The drawing itself stays as the network made it. */
static int lock_colors(const uint8_t *rgb, const uint8_t *smoothed, int width, int height,
                       uint8_t *out)
{
    enum { RADIUS = 6 };
    const size_t pixels = (size_t)width * (size_t)height;
    float *big = malloc(pixels * S * S * 3u * sizeof(float));
    float *error = calloc(pixels * 3u, sizeof(float)), *soft = malloc(pixels * 3u * sizeof(float));
    float weight[2 * RADIUS + 1], total = 0.0f;
    const int ok = big && error && soft;
    for (int i = -RADIUS; i <= RADIUS; ++i)
        total += weight[i + RADIUS] = expf(-(float)(i * i) / (2.0f * 1.6f * 1.6f));
    for (int y = 0; ok && y < height * S; ++y) for (int x = 0; x < width * S; ++x) {
        const size_t at = (size_t)y * (size_t)width * S + (size_t)x;
        float mine[3], hue[3], *to = big + at * 3u;
        float *sum = error + ((size_t)(y / S) * (size_t)width + (size_t)(x / S)) * 3u;
        for (int c = 0; c < 3; ++c) {
            mine[c] = out[at * 3u + (size_t)c];
            hue[c] = smoothed[at * 4u + (size_t)c];
        }
        const float level = luma(mine), other = luma(hue);
        for (int c = 0; c < 3; ++c) {
            to[c] = level + 0.35f * (mine[c] - level) + 0.65f * (hue[c] - other);
            sum[c] -= to[c] / (S * S);
        }
    }
    if (ok) for (size_t i = 0; i < pixels * 3u; ++i) error[i] += rgb[i];
    for (int pass = 0; ok && pass < 2; ++pass) {
        const float *from = pass ? soft : error;
        float *to = pass ? error : soft;
        for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) for (int c = 0; c < 3; ++c) {
            float sum = 0.0f;
            for (int i = -RADIUS; i <= RADIUS; ++i) {
                int u = pass ? x : x + i, v = pass ? y + i : y;
                u = u < 0 ? 0 : u >= width ? width - 1 : u;
                v = v < 0 ? 0 : v >= height ? height - 1 : v;
                sum += weight[i + RADIUS] * from[((size_t)v * (size_t)width + (size_t)u) * 3u + (size_t)c];
            }
            to[((size_t)y * (size_t)width + (size_t)x) * 3u + (size_t)c] = sum / total;
        }
    }
    for (int y = 0; ok && y < height * S; ++y) {
        const float v = ((float)y + 0.5f) / S - 0.5f, vy = v - floorf(v);
        int y0 = (int)floorf(v), y1 = y0 + 1;
        if (y0 < 0) y0 = 0;
        if (y1 >= height) y1 = height - 1;
        for (int x = 0; x < width * S; ++x) {
            const float u = ((float)x + 0.5f) / S - 0.5f, ux = u - floorf(u);
            const size_t at = ((size_t)y * (size_t)width * S + (size_t)x) * 3u;
            int x0 = (int)floorf(u), x1 = x0 + 1;
            if (x0 < 0) x0 = 0;
            if (x1 >= width) x1 = width - 1;
            const float *a = error + ((size_t)y0 * (size_t)width + (size_t)x0) * 3u;
            const float *b = error + ((size_t)y0 * (size_t)width + (size_t)x1) * 3u;
            const float *p = error + ((size_t)y1 * (size_t)width + (size_t)x0) * 3u;
            const float *q = error + ((size_t)y1 * (size_t)width + (size_t)x1) * 3u;
            for (int c = 0; c < 3; ++c) {
                const float value = big[at + (size_t)c] +
                    (1.0f - vy) * ((1.0f - ux) * a[c] + ux * b[c]) + vy * ((1.0f - ux) * p[c] + ux * q[c]);
                out[at + (size_t)c] = (uint8_t)(value <= 0.0f ? 0.0f : value >= 254.5f ? 255.0f : value + 0.5f);
            }
        }
    }
    free(big);
    free(error);
    free(soft);
    return ok;
}

int m11_neural_view_enlarge(const M11_NeuralNet *net, const uint8_t *rgb, int width, int height,
                            int threads, int (*cancel)(void *), void *context, uint8_t *out)
{
    M11_ModernHudScaler scaler = {0};
    uint8_t *smoothed = malloc((size_t)width * (size_t)height * S * S * 4u);
    const int ok = smoothed &&
        m11_neural_net_run(net, rgb, width, height, threads, cancel, context, out) &&
        smooth(&scaler, rgb, width, height, smoothed) &&
        lock_colors(rgb, smoothed, width, height, out);
    m11_modern_hud_scaler_destroy(&scaler);
    free(smoothed);
    return ok;
}

typedef struct View {
    uint8_t source[BYTES];
    uint64_t used;
    uint8_t picture[OUT_BYTES];
} View;

enum { WORKER_NONE, WORKER_READY, WORKER_FAILED };

static struct {
    SDL_Thread *thread;
    SDL_Mutex *mutex;   /* Guards everything below it. */
    SDL_Condition *wake, *idle;
    int state, wanted, busy, finished;
    SDL_AtomicInt quit;
    uint64_t clock;
    View *views[KEPT_VIEWS], *latest;
    uint8_t request[BYTES];
    /* Main thread only. */
    M11_ModernHudScaler scaler;
    uint8_t *smoothed;
} s;

static int quitting(void *context)
{
    (void)context;
    return SDL_GetAtomicInt(&s.quit);
}

static int weights_path(char *path, size_t size)
{
    static const char name[] = "realesr-general-x4v3.weights";
    const char *override = SDL_getenv_unsafe("FIRESTAFF_UPSCALE_WEIGHTS"), *base = SDL_GetBasePath();
    SDL_PathInfo info;
    int n;
    if (override) {
        n = snprintf(path, size, "%s", override);
        return n > 0 && (size_t)n < size;
    }
    /* Beside bin/ on Linux, beside the program on Windows and macOS. */
    for (int i = 0; base && i < 2; ++i) {
        n = snprintf(path, size, "%s%sshare/firestaff/upscale/%s", base, i ? "" : "../", name);
        if (n > 0 && (size_t)n < size && SDL_GetPathInfo(path, &info)) return 1;
    }
#ifdef FIRESTAFF_SOURCE_DIR
    n = snprintf(path, size, "%s/assets-v2/upscale/%s", FIRESTAFF_SOURCE_DIR, name);
    if (n > 0 && (size_t)n < size && SDL_GetPathInfo(path, &info)) return 1;
#endif
    return 0;
}

/* Half of the machine at most, so that the game and other programs keep
 * their share. */
static int worker_threads(void)
{
    const int count = SDL_GetNumLogicalCPUCores() / 2;
    return count < 1 ? 1 : count > 8 ? 8 : count;
}

/* Bounding box of the changed pixels. Returns their number. */
static int changed_box(const uint8_t *a, const uint8_t *b, SDL_Rect *box)
{
    int count = 0, left = W, top = H, right = -1, bottom = -1;
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x, a += 3, b += 3) {
        if (!memcmp(a, b, 3u)) continue;
        ++count;
        if (x < left) left = x;
        if (x > right) right = x;
        if (y < top) top = y;
        bottom = y;
    }
    *box = (SDL_Rect){left, top, right - left + 1, bottom - top + 1};
    return count;
}

static void widen(SDL_Rect *box, int by)
{
    const int right = SDL_min(W, box->x + box->w + by), bottom = SDL_min(H, box->y + box->h + by);
    box->x = SDL_max(0, box->x - by);
    box->y = SDL_max(0, box->y - by);
    box->w = right - box->x;
    box->h = bottom - box->y;
}

/* A creature that moves changes a small part of the view. Enlarge only that
 * part, with enough around it that its edges cannot be told apart. */
static int enlarge_view(const M11_NeuralNet *net, View *view, const View *old, int threads)
{
    SDL_Rect box, seen;
    if (!old || !changed_box(view->source, old->source, &box)) goto whole;
    seen = box;
    widen(&seen, SEEN);
    widen(&box, REPLACED);
    if (seen.w * seen.h * 2 > W * H) goto whole;
    {
        uint8_t *part = malloc((size_t)seen.w * (size_t)seen.h * 3u);
        uint8_t *large = malloc((size_t)seen.w * (size_t)seen.h * 3u * S * S);
        int ok = part && large;
        for (int y = 0; ok && y < seen.h; ++y)
            memcpy(part + (size_t)y * (size_t)seen.w * 3u,
                   view->source + ((size_t)(seen.y + y) * W + (size_t)seen.x) * 3u, (size_t)seen.w * 3u);
        ok = ok && m11_neural_view_enlarge(net, part, seen.w, seen.h, threads, quitting, NULL, large);
        if (ok) {
            memcpy(view->picture, old->picture, OUT_BYTES);
            for (int y = 0; y < box.h * S; ++y)
                memcpy(view->picture + ((size_t)(box.y * S + y) * W * S + (size_t)box.x * S) * 3u,
                       large + ((size_t)((box.y - seen.y) * S + y) * (size_t)seen.w * S +
                                (size_t)(box.x - seen.x) * S) * 3u, (size_t)box.w * S * 3u);
        }
        free(part);
        free(large);
        return ok;
    }
whole:
    return m11_neural_view_enlarge(net, view->source, W, H, threads, quitting, NULL, view->picture);
}

static View *find_view(const uint8_t *source)
{
    for (int i = 0; i < KEPT_VIEWS; ++i)
        if (s.views[i] && !memcmp(s.views[i]->source, source, BYTES)) return s.views[i];
    return NULL;
}

/* The slot that was shown the longest ago. The latest view stays: the main
 * thread and the next partial view build on it. */
static int free_slot(void)
{
    int oldest = -1;
    for (int i = 0; i < KEPT_VIEWS; ++i) {
        if (!s.views[i]) return i;
        if (s.views[i] != s.latest && (oldest < 0 || s.views[i]->used < s.views[oldest]->used)) oldest = i;
    }
    return oldest;
}

static int SDLCALL worker(void *unused)
{
    char path[2048];
    const int threads = worker_threads();
    M11_NeuralNet *net;
    (void)unused;
    (void)SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_LOW);
    net = weights_path(path, sizeof(path)) ? m11_neural_net_open(path) : NULL;
    SDL_LockMutex(s.mutex);
    if (!net) fprintf(stderr, "REAL-ESRGAN: the weights could not be loaded\n");
    s.state = net ? WORKER_READY : WORKER_FAILED;
    while (net && !quitting(NULL)) {
        if (!s.wanted) {
            SDL_BroadcastCondition(s.idle);
            SDL_WaitCondition(s.wake, s.mutex);
            continue;
        }
        const int slot = free_slot();
        View *view = s.views[slot];
        /* Only this thread adds and removes views, so the latest one stays
         * valid while the lock is open. */
        const View *old = s.latest;
        s.views[slot] = NULL;
        s.wanted = 0;
        s.busy = 1;
        if (!view) view = malloc(sizeof(*view));
        if (view) memcpy(view->source, s.request, BYTES);
        SDL_UnlockMutex(s.mutex);
        const int ok = view && enlarge_view(net, view, old, threads);
        SDL_LockMutex(s.mutex);
        s.busy = 0;
        if (ok) {
            view->used = ++s.clock;
            s.views[slot] = s.latest = view;
            s.finished = 1;
        } else {
            free(view);
            if (!quitting(NULL)) s.state = WORKER_FAILED;
        }
        if (s.state == WORKER_FAILED) break;
    }
    s.wanted = 0;
    s.finished = 1;
    SDL_BroadcastCondition(s.idle);
    SDL_UnlockMutex(s.mutex);
    m11_neural_net_close(net);
    return 0;
}

static int start(void)
{
    if (s.state != WORKER_NONE || s.thread) return s.state != WORKER_FAILED;
    s.mutex = SDL_CreateMutex();
    s.wake = SDL_CreateCondition();
    s.idle = SDL_CreateCondition();
    s.smoothed = malloc((size_t)W * H * S * S * 4u);
    SDL_SetAtomicInt(&s.quit, 0);
    if (s.mutex && s.wake && s.idle && s.smoothed)
        s.thread = SDL_CreateThread(worker, "Dungeon view", NULL);
    if (!s.thread) {
        M11_NeuralView_Close();
        s.state = WORKER_FAILED;
    }
    return s.thread != NULL;
}

void M11_NeuralView_Close(void)
{
    if (s.thread) {
        SDL_SetAtomicInt(&s.quit, 1);
        SDL_LockMutex(s.mutex);
        SDL_BroadcastCondition(s.wake);
        SDL_UnlockMutex(s.mutex);
        SDL_WaitThread(s.thread, NULL);
    }
    for (int i = 0; i < KEPT_VIEWS; ++i) free(s.views[i]);
    SDL_DestroyCondition(s.wake);
    SDL_DestroyCondition(s.idle);
    SDL_DestroyMutex(s.mutex);
    m11_modern_hud_scaler_destroy(&s.scaler);
    free(s.smoothed);
    memset(&s, 0, sizeof(s));
}

int M11_NeuralView_Draw(const uint8_t *rgb, uint8_t *out)
{
    static uint8_t keep[W * H];
    int kept = 0;
    if (!rgb || !out || !start()) return 0;
    SDL_LockMutex(s.mutex);
    if (s.state == WORKER_FAILED) {
        SDL_UnlockMutex(s.mutex);
        return 0;
    }
    View *view = find_view(rgb);
    if (view) {
        view->used = ++s.clock;
        /* The worker may be reading the latest view, never another one. */
        if (!s.busy) s.latest = view;
        s.wanted = 0;
        memcpy(out, view->picture, OUT_BYTES);
        SDL_UnlockMutex(s.mutex);
        return 2;
    }
    memcpy(s.request, rgb, BYTES);
    s.wanted = 1;
    SDL_SignalCondition(s.wake);
    if (s.latest) {
        const uint8_t *old = s.latest->source;
        int changed = 0;
        for (int i = 0; i < W * H; ++i)
            changed += keep[i] = memcmp(rgb + i * 3, old + i * 3, 3u) != 0;
        /* Another square or direction shares few pixels, and only by chance. */
        kept = changed * 3 < W * H;
        if (kept) memcpy(out, s.latest->picture, OUT_BYTES);
    }
    SDL_UnlockMutex(s.mutex);
    if (!smooth(&s.scaler, rgb, W, H, s.smoothed)) return 0;
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        int fresh = !kept;
        for (int v = SDL_max(0, y - 1); !fresh && v <= SDL_min(H - 1, y + 1); ++v)
            for (int u = SDL_max(0, x - 1); u <= SDL_min(W - 1, x + 1); ++u) fresh |= keep[v * W + u];
        if (!fresh) continue;
        for (int v = 0; v < S; ++v) for (int u = 0; u < S; ++u) {
            const size_t at = (size_t)(y * S + v) * W * S + (size_t)(x * S + u);
            memcpy(out + at * 3u, s.smoothed + at * 4u, 3u);
        }
    }
    return 1;
}

int M11_NeuralView_TakeFinished(void)
{
    int finished;
    if (!s.thread) return 0;
    SDL_LockMutex(s.mutex);
    finished = s.finished;
    s.finished = 0;
    SDL_UnlockMutex(s.mutex);
    return finished;
}

int M11_NeuralView_Wait(unsigned milliseconds)
{
    const Uint64 end = SDL_GetTicks() + milliseconds;
    int done;
    if (!s.thread) return 0;
    SDL_LockMutex(s.mutex);
    while (!(done = s.state == WORKER_FAILED ||
             (s.state == WORKER_READY && !s.wanted && !s.busy)) && SDL_GetTicks() < end)
        (void)SDL_WaitConditionTimeout(s.idle, s.mutex, 20);
    done = done && s.state == WORKER_READY;
    SDL_UnlockMutex(s.mutex);
    return done;
}
