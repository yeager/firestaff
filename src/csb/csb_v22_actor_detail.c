#include "csb_v22_actor_detail.h"

#include <math.h>
#include <string.h>

static float linear_channel(uint8_t value)
{
    float c = (float)value / 255.0f;
    return c <= 0.04045f ? c / 12.92f :
        powf((c + 0.055f) / 1.055f, 2.4f);
}

static float luma(const uint8_t *rgba, int width, int x, int y,
                  const float linear_lut[256])
{
    const uint8_t *pixel = rgba + ((size_t)y * width + x) * 4u;
    return 0.2126f * linear_lut[pixel[0]] +
           0.7152f * linear_lut[pixel[1]] +
           0.0722f * linear_lut[pixel[2]];
}

static float visible_luma_or_center(const uint8_t *rgba, int width,
                                    int x, int y, float center,
                                    const float linear_lut[256])
{
    const uint8_t *pixel = rgba + ((size_t)y * width + x) * 4u;
    /* A masked source pixel has no visible height cue. */
    return pixel[3] ? luma(rgba, width, x, y, linear_lut) : center;
}

int csb_v22_actor_detail_build(const uint8_t *albedo_rgba,
                               size_t albedo_size, int width, int height,
                               uint8_t *detail_rgba, size_t detail_size)
{
    size_t bytes;
    float linear_lut[256];
    int x, y;
    if (!albedo_rgba || !detail_rgba || width < 1 || height < 1 ||
        width > 160 || height > 112 || albedo_rgba == detail_rgba)
        return 0;
    bytes = (size_t)width * height * 4u;
    if (albedo_size < bytes || detail_size < bytes) return 0;
    /* F31 source channels are 8-bit; decode each value once per aspect. */
    for (x = 0; x < 256; ++x)
        linear_lut[x] = linear_channel((uint8_t)x);
    memset(detail_rgba, 0, bytes);
    /* ReDMCSB DUNVIEW.C F0115:5319-5394 chooses source creature aspects.
     * Those F31 images contain no normal/roughness channels. Like the
     * source-scene atlas, V2.2 estimates them from bounded image gradients. */
    for (y = 0; y < height; ++y) {
        for (x = 0; x < width; ++x) {
            int left = x > 0 ? x - 1 : x;
            int right = x + 1 < width ? x + 1 : x;
            int below = y > 0 ? y - 1 : y;
            int above = y + 1 < height ? y + 1 : y;
            size_t i = ((size_t)y * width + x) * 4u;
            float dx, dy, nx, ny, nz, inverse, variation, center;
            if (!albedo_rgba[i + 3u]) continue;
            center = luma(albedo_rgba, width, x, y, linear_lut);
            dx = visible_luma_or_center(albedo_rgba, width, right, y,
                                        center, linear_lut) -
                 visible_luma_or_center(albedo_rgba, width, left, y,
                                        center, linear_lut);
            dy = visible_luma_or_center(albedo_rgba, width, x, above,
                                        center, linear_lut) -
                 visible_luma_or_center(albedo_rgba, width, x, below,
                                        center, linear_lut);
            nx = -2.0f * dx;
            ny = -2.0f * dy;
            nz = 1.0f;
            inverse = 1.0f / sqrtf(nx * nx + ny * ny + nz * nz);
            variation = fminf(1.0f, sqrtf(dx * dx + dy * dy));
            detail_rgba[i] = (uint8_t)(127.5f * (nx * inverse + 1.0f) + 0.5f);
            detail_rgba[i + 1u] = (uint8_t)(127.5f * (ny * inverse + 1.0f) + 0.5f);
            detail_rgba[i + 2u] = (uint8_t)(127.5f * (nz * inverse + 1.0f) + 0.5f);
            detail_rgba[i + 3u] = (uint8_t)((0.9f - 0.4f * variation) * 255.0f + 0.5f);
        }
    }
    return 1;
}

int csb_v22_actor_detail_extend_border(uint8_t *albedo_rgba,
                                      size_t albedo_size, int width, int height,
                                      uint8_t *detail_rgba, size_t detail_size)
{
    static const int offsets[8][2] = {
        {-1, 0}, {1, 0}, {0, -1}, {0, 1},
        {-1, -1}, {1, -1}, {-1, 1}, {1, 1}
    };
    size_t bytes;
    if (!albedo_rgba || !detail_rgba || albedo_rgba == detail_rgba ||
        width < 1 || height < 1 || width > 160 || height > 112) return 0;
    bytes = (size_t)width * (size_t)height * 4u;
    if (albedo_size < bytes || detail_size < bytes) return 0;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            size_t dst = ((size_t)y * width + x) * 4u;
            if (albedo_rgba[dst + 3u]) continue;
            for (int n = 0; n < 8; ++n) {
                int nx = x + offsets[n][0], ny = y + offsets[n][1];
                size_t src;
                if (nx < 0 || nx >= width || ny < 0 || ny >= height) continue;
                src = ((size_t)ny * width + nx) * 4u;
                if (!albedo_rgba[src + 3u]) continue;
                memcpy(albedo_rgba + dst, albedo_rgba + src, 3u);
                memcpy(detail_rgba + dst, detail_rgba + src, 4u);
                break;
            }
        }
    }
    return 1;
}
