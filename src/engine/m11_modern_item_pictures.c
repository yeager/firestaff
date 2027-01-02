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
#include <string.h>

/* Dungeon Master II objects are numbered from here: category, type, frame. */
enum { DM2 = 1 << 20, DM2_TYPES = 128, DM2_FRAMES = 16 };

/* What looks as in Dungeon Master: category from 0, type, frame and icon. */
static const uint8_t same_as_dm1[][4] = {
    {0,0,0,16}, {0,0,1,17}, {0,1,0,18}, {0,1,1,19}, {0,2,0,4}, {0,2,1,4}, {0,2,2,5}, {0,2,3,5},
    {0,2,4,5}, {0,2,5,6}, {0,2,6,6}, {0,2,7,6}, {0,2,8,7}, {0,3,0,14}, {0,9,0,33}, {0,10,0,34},
    {0,11,0,35}, {0,12,0,36}, {0,13,0,37}, {0,14,0,38}, {0,18,0,43}, {0,22,0,46}, {0,23,0,47},
    {0,25,0,49}, {0,26,0,50}, {0,28,0,52}, {0,29,0,53}, {0,30,0,54}, {0,32,0,56}, {0,34,0,58},
    {0,40,0,63}, {0,44,0,143}, {1,1,0,81}, {1,3,0,112}, {1,4,0,114}, {1,7,0,68}, {1,8,0,84},
    {1,16,0,72}, {1,18,0,113}, {1,20,0,73}, {1,26,0,97}, {1,30,0,108}, {1,31,0,107}, {1,33,0,94}, {1,34,0,76},
    {1,35,0,92}, {1,36,0,99}, {1,38,0,100}, {1,39,0,77}, {1,40,0,93}, {1,41,0,117},
    {1,42,0,111}, {2,0,0,31}, {2,0,1,30}, {3,3,0,151}, {3,15,0,163}, {3,19,0,167}, {3,20,0,195},
    {4,0,0,144}, {4,0,1,145}, {5,0,0,147}, {5,1,0,8}, {5,1,1,9}, {5,2,0,11}, {5,3,0,12},
    {5,3,1,13}, {5,5,0,0}, {5,5,1,1}, {5,5,2,2}, {5,5,3,3}, {5,6,0,125}, {5,8,0,127},
    {5,9,0,176}, {5,11,0,178}, {5,13,0,185}, {5,14,0,181}, {5,15,0,182}, {5,16,0,183},
    {5,23,0,190}, {5,25,0,128}, {5,26,0,129}, {5,29,0,168}, {5,31,0,170}, {5,32,0,171},
    {5,35,0,174}, {5,36,0,175}, {5,43,0,133}, {5,45,0,136}, {5,52,0,147}, {5,56,0,126},
    {5,57,0,173},
};

static uint8_t *load(const char *directory, const char *name, int *widthOut, int *heightOut)
{
    char path[2048];
    int width = 0, height = 0, channels = 0;
    const int n = snprintf(path, sizeof(path), "%s/%s.png", directory, name);
    if (n < 0 || (size_t)n >= sizeof(path)) return NULL;
    uint8_t *rgba = stbi_load(path, &width, &height, &channels, 4);
    if (rgba && !widthOut && (width != M11_MODERN_ICON_SIDE || height != M11_MODERN_ICON_SIDE)) {
        stbi_image_free(rgba);
        rgba = NULL;
    }
    if (widthOut) {
        *widthOut = width;
        *heightOut = height;
    }
    return rgba;
}

/* Installed files come first, beside bin/ on Linux and beside the program on
 * Windows and macOS, then the source tree in developer builds. */
static uint8_t *find(const char *name, int *width, int *height)
{
    char directory[1024];
    const char *chosen = getenv("FIRESTAFF_ITEM_PICTURES");
    if (chosen) return chosen[0] ? load(chosen, name, width, height) : NULL;
    const char *base = SDL_GetBasePath();
    for (int i = 0; base && i < 2; ++i) {
        const int n = snprintf(directory, sizeof(directory), "%s%sshare/firestaff/items/pictures",
                               base, i ? "" : "../");
        uint8_t *rgba = n > 0 && (size_t)n < sizeof(directory) ? load(directory, name, width, height) : NULL;
        if (rgba) return rgba;
    }
#ifdef FIRESTAFF_SOURCE_DIR
    return load(FIRESTAFF_SOURCE_DIR "/assets-v2/items/pictures", name, width, height);
#else
    return NULL;
#endif
}

/* A champion's empty places, by the number of the original icon from 201 on. */
static const char *const places[] = {
    "page-empty-hand", "page-glove-1", "page-glove-2", 0, 0, 0, 0, "page-neck", "page-pouch-1", "page-quiver", "page-pouch-2",
    "page-ready-hand", "page-ready-hand-hurt", "page-action-hand", "page-action-hand-hurt",
    "page-head", "page-head-hurt", "page-torso", "page-torso-hurt", "page-legs", "page-legs-hurt",
    "page-feet", "page-feet-hurt",
};
enum { PLACES = 201, PLACES_END = PLACES + (int)(sizeof(places) / sizeof(places[0])) };

int m11_modern_dm2_item_number(int category, int type, int field)
{
    /* The same outlines on the champion's page of Dungeon Master II. */
    static const uint8_t outlines[][2] = {
        {40, 216}, {41, 217}, {44, 208}, {48, 218}, {49, 219}, {52, 214}, {53, 215}, {56, 212},
        {57, 213}, {60, 220}, {61, 221}, {64, 222}, {65, 223}, {68, 209}, {69, 210}, {70, 211},
    };
    /* Empty hands on the wooden buttons. */
    if (category == 1 && type == 2 && (field == 7 || field == 8)) return field == 7 ? 202 : 203;
    if (category == 7 && type == 0)
        for (size_t i = 0; i < sizeof(outlines) / sizeof(outlines[0]); ++i)
            if (outlines[i][0] == field) return outlines[i][1];
    if (category < 16 || category > 21 || type < 0 || type >= DM2_TYPES ||
        field < 24 || field >= 24 + DM2_FRAMES) return -1;
    return DM2 + ((category - 16) * DM2_TYPES + type) * DM2_FRAMES + field - 24;
}

/* Like most frames in the files, a frame without a picture of its own shows
 * the one before it. */
static const uint8_t *dm2_picture(int number)
{
    static uint8_t *pictures[6 * DM2_TYPES * DM2_FRAMES];
    static uint8_t tried[6 * DM2_TYPES * DM2_FRAMES];
    const int type = number / DM2_FRAMES % DM2_TYPES, category = number / DM2_FRAMES / DM2_TYPES;
    for (int frame = number % DM2_FRAMES; frame >= 0; --frame, --number) {
        for (size_t i = 0; i < sizeof(same_as_dm1) / sizeof(same_as_dm1[0]); ++i)
            if (same_as_dm1[i][0] == category && same_as_dm1[i][1] == type &&
                same_as_dm1[i][2] == frame) return m11_modern_item_picture(same_as_dm1[i][3]);
        if (!tried[number]) {
            char name[32];
            tried[number] = 1;
            (void)snprintf(name, sizeof(name), "dm2-%d-%d-%d", category, type, frame);
            pictures[number] = find(name, NULL, NULL);
        }
        if (pictures[number]) return pictures[number];
    }
    return NULL;
}

/* What only Theron's Quest has, under the number of its icon. */
static const uint8_t *theron_picture(int icon)
{
    static uint8_t *pictures[M11_MODERN_ITEM_PICTURES];
    static uint8_t tried[M11_MODERN_ITEM_PICTURES];
    if (!tried[icon]) {
        char name[16];
        tried[icon] = 1;
        (void)snprintf(name, sizeof(name), "theron-%03d", icon);
        pictures[icon] = find(name, NULL, NULL);
    }
    return pictures[icon];
}

const uint8_t *m11_modern_item_picture(int icon)
{
    static uint8_t *pictures[M11_MODERN_ITEM_PICTURES];
    static uint8_t tried[M11_MODERN_ITEM_PICTURES];
    if (!m11_modern_hud_smooth_enabled()) return NULL;
    if (icon >= DM2 && icon < DM2 + 6 * DM2_TYPES * DM2_FRAMES) return dm2_picture(icon - DM2);
    if (icon >= PLACES && icon < PLACES_END) {
        int width, height;
        const char *name = places[icon - PLACES];
        const uint8_t *rgba = name ? m11_modern_page_picture(name, &width, &height) : NULL;
        return rgba && width == M11_MODERN_ICON_SIDE && height == M11_MODERN_ICON_SIDE ? rgba : NULL;
    }
    if (icon >= M11_MODERN_THERON_ITEM && icon < M11_MODERN_THERON_ITEM + M11_MODERN_ITEM_PICTURES)
        return theron_picture(icon - M11_MODERN_THERON_ITEM);
    if (icon < 0 || icon >= M11_MODERN_ITEM_PICTURES) return NULL;
    if (!tried[icon]) {
        char name[16];
        tried[icon] = 1;
        (void)snprintf(name, sizeof(name), "%03d", icon);
        pictures[icon] = find(name, NULL, NULL);
    }
    return pictures[icon];
}

const uint8_t *m11_modern_page_picture(const char *name, int *width, int *height)
{
    static struct { const char *name; uint8_t *rgba; int width, height; } pictures[128];
    static int count;
    int i = 0;
    while (i < count && strcmp(pictures[i].name, name)) ++i;
    if (i == count) {
        if (count == (int)(sizeof(pictures) / sizeof(pictures[0]))) return NULL;
        pictures[count].name = name;
        pictures[count].rgba = find(name, &pictures[count].width, &pictures[count].height);
        ++count;
    }
    *width = pictures[i].width;
    *height = pictures[i].height;
    return pictures[i].rgba;
}
