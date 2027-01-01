#include "m11_modern_item_pictures.h"
#include "m11_modern_hud_scaler.h"
#include "m11_modern_icon.h"

#include <SDL3/SDL.h>
#define STBI_ONLY_PNG
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "../../third_party/stb/stb_image.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
#include <stdio.h>
#include <stdlib.h>

static uint8_t *load(const char *directory, int icon)
{
    char path[2048];
    int width = 0, height = 0, channels = 0;
    const int n = snprintf(path, sizeof(path), "%s/%03d.png", directory, icon);
    if (n < 0 || (size_t)n >= sizeof(path)) return NULL;
    uint8_t *rgba = stbi_load(path, &width, &height, &channels, 4);
    if (rgba && (width != M11_MODERN_ICON_SIDE || height != M11_MODERN_ICON_SIDE)) {
        stbi_image_free(rgba);
        rgba = NULL;
    }
    return rgba;
}

/* Installed files come first, beside bin/ on Linux and beside the program on
 * Windows and macOS, then the source tree in developer builds. */
static uint8_t *find(int icon)
{
    char directory[1024];
    const char *chosen = getenv("FIRESTAFF_ITEM_PICTURES");
    if (chosen) return chosen[0] ? load(chosen, icon) : NULL;
    const char *base = SDL_GetBasePath();
    for (int i = 0; base && i < 2; ++i) {
        const int n = snprintf(directory, sizeof(directory), "%s%sshare/firestaff/items/pictures",
                               base, i ? "" : "../");
        uint8_t *rgba = n > 0 && (size_t)n < sizeof(directory) ? load(directory, icon) : NULL;
        if (rgba) return rgba;
    }
#ifdef FIRESTAFF_SOURCE_DIR
    return load(FIRESTAFF_SOURCE_DIR "/assets-v2/items/pictures", icon);
#else
    return NULL;
#endif
}

const uint8_t *m11_modern_item_picture(int icon)
{
    static uint8_t *pictures[M11_MODERN_ITEM_PICTURES];
    static uint8_t tried[M11_MODERN_ITEM_PICTURES];
    if (icon < 0 || icon >= M11_MODERN_ITEM_PICTURES || !m11_modern_hud_smooth_enabled()) return NULL;
    if (!tried[icon]) {
        tried[icon] = 1;
        pictures[icon] = find(icon);
    }
    return pictures[icon];
}
