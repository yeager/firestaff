#include "m11_modern_icon.h"
#include "m11_modern_hud_scaler.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { N = M11_MODERN_ICON_SIDE, UNIT = N / 16, PIXELS = N * N };

static inline float larger(float a, float b) { return a > b ? a : b; }
static inline float smaller(float a, float b) { return a < b ? a : b; }

/* Three box blurs come close to a Gaussian. Lines repeat their last pixel. */
static void box_line(float *line, float *copy, int step, int radius)
{
    for (int pass = 0; pass < 3; ++pass) {
        float sum = 0;
        for (int i = 0; i < N; ++i) copy[i] = line[i * step];
        for (int i = -radius; i <= radius; ++i) sum += copy[i < 0 ? 0 : i];
        for (int i = 0; i < N; ++i) {
            const int out = i - radius, in = i + radius + 1;
            line[i * step] = sum / (float)(2 * radius + 1);
            sum += copy[in < N ? in : N - 1] - copy[out > 0 ? out : 0];
        }
    }
}

static void blur(float *plane, int radius)
{
    float copy[N];
    for (int i = 0; i < N; ++i) box_line(plane + i * N, copy, 1, radius);
    for (int i = 0; i < N; ++i) box_line(plane + i, copy, N, radius);
}

/* Distance to the outline in icon pixels, as a rounded edge from 0 to 1. */
static void round_edge(const float *mask, float *height)
{
    enum { REACH = UNIT * 8 / 5, BIG = REACH + 1 };
    static const int big = BIG;
    for (int x = 0; x < N; ++x) {
        int gap = big;
        for (int y = 0; y < N; ++y) {
            gap = mask[y * N + x] > 0.5f ? (gap < big ? gap + 1 : big) : 0;
            height[y * N + x] = (float)gap;
        }
        gap = big;
        for (int y = N - 1; y >= 0; --y) {
            gap = mask[y * N + x] > 0.5f ? (gap < big ? gap + 1 : big) : 0;
            if (height[y * N + x] > (float)gap) height[y * N + x] = (float)gap;
        }
    }
    for (int y = 0; y < N; ++y) {
        int squares[N + 2 * BIG];
        for (int x = 0; x < N + 2 * BIG; ++x) {
            const int at = x - BIG;
            const int gap = at < 0 || at >= N ? big : (int)height[y * N + at];
            squares[x] = gap * gap;
        }
        for (int x = 0; x < N; ++x) {
            const int *squared = squares + x + BIG;
            int least = *squared;
            if (!least) continue; /* Outside, where the height is 0. */
            for (int k = 1; k <= BIG && k * k < least; ++k) {
                const int a = k * k + squared[-k], b = k * k + squared[k];
                if (a < least) least = a;
                if (b < least) least = b;
            }
            const float inner = sqrtf((float)least) / (float)REACH;
            const float t = inner < 1.0f ? 1.0f - inner : 0.0f;
            height[y * N + x] = sqrtf(1.0f - t * t);
        }
    }
}

int m11_modern_icon_draw(const uint8_t icon[256], uint8_t background,
    const uint8_t palette[256][3], uint8_t rgba[PIXELS * 4])
{
    static const uint8_t outline[256][3] = { {0, 0, 0}, {255, 255, 255} };
    M11_ModernHudScaler colors = {0}, edge = {0};
    uint8_t filled[256], solid[256], known[256];
    static uint8_t display[4096]; /* Linear light to display values. */
    float linear[256];
    float *planes = malloc(7u * PIXELS * sizeof(float));
    int opaque = 0, ok = 0;
    if (!icon || !palette || !rgba || !planes) goto done;
    for (int i = 0; i < 256; ++i) {
        filled[i] = icon[i];
        solid[i] = known[i] = icon[i] != background;
        opaque += solid[i];
        linear[i] = powf((float)i / 255.0f, 2.2f);
    }
    if (!opaque) goto done;
    if (!display[4095])
        for (int i = 0; i < 4096; ++i)
            display[i] = (uint8_t)(powf((float)i / 4095.0f, 1.0f / 2.2f) * 255.0f + 0.5f);
    /* Spread the colors outward, so that the background never mixes in. */
    for (int pass = 2; pass < 5; ++pass)
        for (int i = 0; i < 256; ++i) {
            static const int8_t step[8][2] = { {-1,0}, {1,0}, {0,-1}, {0,1},
                                               {-1,-1}, {1,-1}, {-1,1}, {1,1} };
            for (int k = 0; !known[i] && k < 8; ++k) {
                const int x = i % 16 + step[k][0], y = i / 16 + step[k][1];
                if (x < 0 || y < 0 || x > 15 || y > 15 || !known[y * 16 + x] ||
                    known[y * 16 + x] == pass) continue;
                filled[i] = filled[y * 16 + x];
                known[i] = (uint8_t)pass;
            }
        }
    /* The mask goes through planes, since the colors use rgba. */
    if (!m11_modern_hud_scaler_draw(&edge, solid, 16, 16, outline, NULL, 0,
                                    UNIT, rgba, N * 4u)) goto done;
    float *mask = planes, *soft = planes + PIXELS, *height = planes + 2 * PIXELS;
    float *bright = planes + 3 * PIXELS, *color[3];
    for (int c = 0; c < 3; ++c) color[c] = planes + (4 + c) * PIXELS;
    for (int i = 0; i < PIXELS; ++i) mask[i] = (float)rgba[i * 4] / 255.0f;
    if (!m11_modern_hud_scaler_draw(&colors, filled, 16, 16, palette, NULL, 0,
                                    UNIT, rgba, N * 4u)) goto done;
    for (int i = 0; i < PIXELS; ++i) {
        float value[3], gray;
        for (int c = 0; c < 3; ++c) value[c] = linear[rgba[i * 4 + c]];
        gray = 0.30f * value[0] + 0.59f * value[1] + 0.11f * value[2];
        bright[i] = gray * mask[i];
        for (int c = 0; c < 3; ++c)
            color[c][i] = (gray + 0.92f * (value[c] - gray)) * mask[i];
        soft[i] = mask[i];
    }
    round_edge(mask, height);
    blur(height, UNIT / 6);
    for (int c = 0; c < 3; ++c) blur(color[c], UNIT / 3);
    blur(bright, UNIT / 3);
    blur(soft, UNIT / 3);
    for (int i = 0; i < PIXELS; ++i) {
        const float weight = 1.0f / larger(soft[i], 0.001f);
        for (int c = 0; c < 3; ++c) color[c][i] *= weight;
        /* Lighter parts of a drawing usually stand out from darker ones. */
        height[i] = (1.1f * height[i] + 0.5f * bright[i] * weight) * (float)UNIT;
    }
    for (int y = 0; y < N; ++y)
        for (int x = 0; x < N; ++x) {
            const int i = y * N + x;
            const int left = x ? i - 1 : i, right = x < N - 1 ? i + 1 : i;
            const int up = y ? i - N : i, down = y < N - 1 ? i + N : i;
            const float sx = (height[left] - height[right]) * 0.5f;
            const float sy = (height[up] - height[down]) * 0.5f;
            const float size = 1.0f / sqrtf(sx * sx + sy * sy + 1.0f);
            /* The lamp, and the half vector between it and the viewer. */
            const float lamp = larger(0.0f, (-0.50f * sx - 0.60f * sy + 0.62f) * size);
            const float half = larger(0.0f, (-0.277f * sx - 0.333f * sy + 0.901f) * size);
            const float most = larger(color[0][i], larger(color[1][i], color[2][i]));
            const float least = smaller(color[0][i], smaller(color[1][i], color[2][i]));
            /* Gray things are metal or glass and shine the most. */
            const float gray = most > 0.001f ? least / most : 1.0f;
            const float half3 = half * half * half, half6 = half3 * half3;
            const float half12 = half6 * half6;
            const float shine = half12 * half12 * (0.05f + 0.45f * gray * most);
            for (int c = 0; c < 3; ++c) {
                const float lit = color[c][i] * (0.35f + 0.95f * lamp) + shine;
                rgba[i * 4 + c] = display[(int)(smaller(lit, 1.0f) * 4095.0f + 0.5f)];
            }
            rgba[i * 4 + 3] = (uint8_t)(mask[i] * 255.0f + 0.5f);
        }
    ok = 1;
done:
    m11_modern_hud_scaler_destroy(&colors);
    m11_modern_hud_scaler_destroy(&edge);
    free(planes);
    return ok;
}
