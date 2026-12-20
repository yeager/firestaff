#include "render_sdl_m11.h"
#include "m11_rgba_overlay.h"
#include <string.h>

#define M11_NEXT_RGBA_OVERLAY_MAX_WIDTH 320
#define M11_NEXT_RGBA_OVERLAY_MAX_HEIGHT 224
static unsigned char g_next_rgba_overlay[M11_NEXT_RGBA_OVERLAY_MAX_WIDTH * M11_NEXT_RGBA_OVERLAY_MAX_HEIGHT * 4];
static int g_next_rgba_overlay_w = 0;
static int g_next_rgba_overlay_h = 0;
static int g_next_rgba_overlay_x = 0;
static int g_next_rgba_overlay_y = 0;

int M11_Render_SetNextIndexedRgbaOverlay(const unsigned char* rgba,
                                          int overlayWidth,
                                          int overlayHeight,
                                          int logicalX,
                                          int logicalY) {
    if (!rgba || overlayWidth <= 0 || overlayHeight <= 0 ||
        overlayWidth > M11_NEXT_RGBA_OVERLAY_MAX_WIDTH ||
        overlayHeight > M11_NEXT_RGBA_OVERLAY_MAX_HEIGHT) {
        g_next_rgba_overlay_w = 0;
        g_next_rgba_overlay_h = 0;
        return M11_RENDER_ERR_INVALID_ARG;
    }
    memcpy(g_next_rgba_overlay, rgba,
           (size_t)overlayWidth * (size_t)overlayHeight * 4u);
    g_next_rgba_overlay_w = overlayWidth;
    g_next_rgba_overlay_h = overlayHeight;
    g_next_rgba_overlay_x = logicalX;
    g_next_rgba_overlay_y = logicalY;
    return M11_RENDER_OK;
}

void m11_apply_next_rgba_overlay(unsigned char *buffer,
                                 int logicalWidth, int logicalHeight,
                                 int uploadW, int uploadH) {
    int x, y;
    int64_t left, top, right, bottom;
    int dstLeft, dstTop, dstRight, dstBottom;
    if (!buffer || g_next_rgba_overlay_w <= 0 || g_next_rgba_overlay_h <= 0 ||
        logicalWidth <= 0 || logicalHeight <= 0 || uploadW <= 0 || uploadH <= 0) return;
    left = g_next_rgba_overlay_x;
    top = g_next_rgba_overlay_y;
    right = left + g_next_rgba_overlay_w;
    bottom = top + g_next_rgba_overlay_h;
    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (right > logicalWidth) right = logicalWidth;
    if (bottom > logicalHeight) bottom = logicalHeight;
    if (left < right && top < bottom) {
        dstLeft = (int)((left * uploadW + logicalWidth - 1) / logicalWidth);
        dstRight = (int)((right * uploadW + logicalWidth - 1) / logicalWidth);
        dstTop = (int)((top * uploadH + logicalHeight - 1) / logicalHeight);
        dstBottom = (int)((bottom * uploadH + logicalHeight - 1) / logicalHeight);
        for (y = dstTop; y < dstBottom; ++y) {
            const int64_t sy = (int64_t)y * logicalHeight / uploadH - g_next_rgba_overlay_y;
            for (x = dstLeft; x < dstRight; ++x) {
                const int64_t sx = (int64_t)x * logicalWidth / uploadW - g_next_rgba_overlay_x;
                const unsigned char *src = &g_next_rgba_overlay[((size_t)sy * (size_t)g_next_rgba_overlay_w + (size_t)sx) * 4u];
                unsigned char *dst = &buffer[((size_t)y * (size_t)uploadW + (size_t)x) * 4u];
                unsigned int alpha = src[3];
                int channel;
                if (!alpha) continue;
                for (channel = 0; channel < 3; ++channel)
                    dst[channel] = (unsigned char)(((unsigned int)src[channel] * alpha +
                        (unsigned int)dst[channel] * (255u - alpha) + 127u) / 255u);
                dst[3] = 255;
            }
        }
    }
    g_next_rgba_overlay_w = 0;
    g_next_rgba_overlay_h = 0;
}

void M11_Render_ApplyPendingRgbaOverlay(unsigned char *rgba, int width, int height)
{
    m11_apply_next_rgba_overlay(rgba, width, height, width, height);
}

