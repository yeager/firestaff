/*
 * menu_text_m12.c — launcher text in the embedded Alegreya faces.
 * See menu_text_m12.h for the contract.
 */
#include "menu_text_m12.h"

#include <stddef.h>

#if defined(FIRESTAFF_HAVE_SDL3_TTF) && FIRESTAFF_HAVE_SDL3_TTF

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <stdlib.h>
#include <string.h>

/* The launcher repaints every frame, so keep each finished string as an alpha
 * mask. One view shows well under a hundred strings. */
enum {
    MENU_TEXT_CACHE_SIZE = 256,
    MENU_TEXT_MAX_BYTES = 255,
    MENU_TEXT_MAX_CAP = 200
};

typedef struct {
    char text[MENU_TEXT_MAX_BYTES + 1];
    int face;
    int capHeight;
    unsigned int lastUse;
    int used;
    int width;       /* advance width */
    int maskW;
    int maskH;
    int capTop;      /* row of the mask where capitals start */
    unsigned char* mask;
} MenuTextEntry;

/* Fonts for writing systems that the embedded faces do not cover. The first
 * one on the machine that has every character of a string draws it. */
static const char* const g_systemFonts[] = {
    "/usr/share/fonts/opentype/noto/NotoSansCJK-Medium.ttc",
    "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
    "/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc",
    "/usr/share/fonts/google-noto-cjk/NotoSansCJK-Regular.ttc",
    "/usr/share/fonts/google-noto-sans-cjk-fonts/NotoSansCJK-Regular.ttc",
    "/usr/share/fonts/truetype/droid/DroidSansFallbackFull.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/System/Library/Fonts/Hiragino Sans GB.ttc",
    "/System/Library/Fonts/AppleSDGothicNeo.ttc",
    "/System/Library/Fonts/STHeiti Medium.ttc",
    "/Library/Fonts/Arial Unicode.ttf",
    "C:/Windows/Fonts/YuGothM.ttc",
    "C:/Windows/Fonts/msgothic.ttc",
    "C:/Windows/Fonts/msyh.ttc",
    "C:/Windows/Fonts/malgun.ttf",
    "C:/Windows/Fonts/arial.ttf"
};
#define SYSTEM_FONT_COUNT ((int)(sizeof(g_systemFonts) / sizeof(g_systemFonts[0])))
#define FONT_COUNT ((int)M12_TEXT_FACE_COUNT + SYSTEM_FONT_COUNT)

/* Capital height in thousandths of the font size, used for every face. The
 * Alegreya faces have 0.641-0.644; CJK faces fill more of their size. */
enum { ALEGREYA_CAP_PERMILLE = 642, SYSTEM_CAP_PERMILLE = 735 };

static TTF_Font* g_fonts[(int)M12_TEXT_FACE_COUNT + SYSTEM_FONT_COUNT];
static unsigned char g_fontTried[(int)M12_TEXT_FACE_COUNT + SYSTEM_FONT_COUNT];
static MenuTextEntry g_cache[MENU_TEXT_CACHE_SIZE];
static unsigned int g_useCounter;
static int g_ttfState; /* 0 = not tried, 1 = ready, -1 = unavailable */

static int ttf_ready(void) {
    if (g_ttfState == 0) g_ttfState = TTF_Init() ? 1 : -1;
    return g_ttfState == 1;
}

static TTF_Font* font_at(int index) {
    const unsigned char* data = NULL;
    unsigned int size = 0U;
    if (g_fontTried[index]) return g_fonts[index];
    g_fontTried[index] = 1;
    switch (index) {
        case M12_TEXT_FACE_TEXT:
            data = g_m12FontText;
            size = g_m12FontTextSize;
            break;
        case M12_TEXT_FACE_STRONG:
            data = g_m12FontStrong;
            size = g_m12FontStrongSize;
            break;
        case M12_TEXT_FACE_TITLE:
            data = g_m12FontTitle;
            size = g_m12FontTitleSize;
            break;
        default:
            break;
    }
    if (data) {
        g_fonts[index] = TTF_OpenFontIO(SDL_IOFromConstMem(data, size), true,
                                        20.0f);
    } else {
        const char* path = g_systemFonts[index - (int)M12_TEXT_FACE_COUNT];
        if (SDL_GetPathInfo(path, NULL)) g_fonts[index] = TTF_OpenFont(path, 20.0f);
    }
    return g_fonts[index];
}

static int font_covers(TTF_Font* font, const char* text) {
    const char* p = text;
    Uint32 cp;
    while ((cp = SDL_StepUTF8(&p, NULL)) != 0U) {
        if (!TTF_FontHasGlyph(font, cp)) return 0;
    }
    return 1;
}

static int pick_font(M12_TextFace face, const char* text) {
    TTF_Font* font = font_at((int)face);
    if (font && font_covers(font, text)) return (int)face;
    for (int i = (int)M12_TEXT_FACE_COUNT; i < FONT_COUNT; ++i) {
        font = font_at(i);
        if (font && font_covers(font, text)) return i;
    }
    return -1;
}

static MenuTextEntry* find_entry(M12_TextFace face, int capHeight,
                                 const char* text) {
    MenuTextEntry* slot = &g_cache[0];
    SDL_Color white = {255, 255, 255, 255};
    SDL_Surface* rendered;
    SDL_Surface* surface;
    TTF_Font* font;
    size_t length;
    int fontIndex;
    int permille;

    if (!text || !text[0] || capHeight <= 0 || capHeight > MENU_TEXT_MAX_CAP ||
        face < 0 || face >= M12_TEXT_FACE_COUNT) {
        return NULL;
    }
    length = strlen(text);
    if (length > MENU_TEXT_MAX_BYTES || !ttf_ready()) return NULL;

    ++g_useCounter;
    for (int i = 0; i < MENU_TEXT_CACHE_SIZE; ++i) {
        MenuTextEntry* entry = &g_cache[i];
        if (entry->used && entry->face == (int)face &&
            entry->capHeight == capHeight && strcmp(entry->text, text) == 0) {
            entry->lastUse = g_useCounter;
            return entry->mask ? entry : NULL;
        }
        if (slot->used && (!entry->used || entry->lastUse < slot->lastUse)) {
            slot = entry;
        }
    }

    free(slot->mask);
    memset(slot, 0, sizeof(*slot));
    slot->used = 1; /* a string that no font covers is remembered too */
    slot->face = (int)face;
    slot->capHeight = capHeight;
    slot->lastUse = g_useCounter;
    memcpy(slot->text, text, length + 1U);

    fontIndex = pick_font(face, text);
    if (fontIndex < 0) return NULL;
    font = g_fonts[fontIndex];
    permille = fontIndex < (int)M12_TEXT_FACE_COUNT ? ALEGREYA_CAP_PERMILLE
                                                    : SYSTEM_CAP_PERMILLE;
    if (!TTF_SetFontSize(font, (float)capHeight * 1000.0f / (float)permille)) {
        return NULL;
    }
    rendered = TTF_RenderText_Blended(font, text, 0U, white);
    if (!rendered) return NULL;
    surface = SDL_ConvertSurface(rendered, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(rendered);
    if (!surface) return NULL;
    slot->mask = (unsigned char*)malloc((size_t)surface->w * (size_t)surface->h);
    if (slot->mask) {
        for (int y = 0; y < surface->h; ++y) {
            const unsigned char* row =
                (const unsigned char*)surface->pixels + (size_t)y * (size_t)surface->pitch;
            for (int x = 0; x < surface->w; ++x) {
                slot->mask[(size_t)y * (size_t)surface->w + (size_t)x] = row[x * 4 + 3];
            }
        }
        slot->maskW = surface->w;
        slot->maskH = surface->h;
        slot->width = surface->w;
        slot->capTop = TTF_GetFontAscent(font) - capHeight;
    }
    SDL_DestroySurface(surface);
    return slot->mask ? slot : NULL;
}

int M12_MenuText_Measure(M12_TextFace face, int capHeight, const char* utf8,
                         int* outWidth) {
    const MenuTextEntry* entry = find_entry(face, capHeight, utf8);
    if (!entry) return 0;
    if (outWidth) *outWidth = entry->width;
    return 1;
}

int M12_MenuText_Draw(unsigned char* rgba, int canvasWidth, int canvasHeight,
                      int x, int y, M12_TextFace face, int capHeight,
                      const char* utf8, const unsigned char rgbTop[3],
                      const unsigned char rgbBottom[3], int alpha) {
    const MenuTextEntry* entry;
    if (!rgba || !rgbTop || !rgbBottom) return 0;
    entry = find_entry(face, capHeight, utf8);
    if (!entry) return 0;
    if (alpha < 0) alpha = 0;
    if (alpha > 255) alpha = 255;
    for (int my = 0; my < entry->maskH; ++my) {
        const int dstY = y - entry->capTop + my;
        const unsigned char* mask = entry->mask + (size_t)my * (size_t)entry->maskW;
        int t = my - entry->capTop;
        int color[3];
        if (dstY < 0 || dstY >= canvasHeight) continue;
        if (t < 0) t = 0;
        if (t > capHeight) t = capHeight;
        for (int k = 0; k < 3; ++k) {
            color[k] = rgbTop[k] + ((int)rgbBottom[k] - (int)rgbTop[k]) * t / capHeight;
        }
        for (int mx = 0; mx < entry->maskW; ++mx) {
            const int dstX = x + mx;
            unsigned char* dst;
            int a;
            if (!mask[mx] || dstX < 0 || dstX >= canvasWidth) continue;
            a = mask[mx] * alpha / 255;
            dst = rgba + ((size_t)dstY * (size_t)canvasWidth + (size_t)dstX) * 4U;
            for (int k = 0; k < 3; ++k) {
                dst[k] = (unsigned char)((color[k] * a + dst[k] * (255 - a)) / 255);
            }
            dst[3] = 0xFF;
        }
    }
    return 1;
}

#else /* no SDL_ttf in this build */

int M12_MenuText_Measure(M12_TextFace face, int capHeight, const char* utf8,
                         int* outWidth) {
    (void)face; (void)capHeight; (void)utf8; (void)outWidth;
    return 0;
}

int M12_MenuText_Draw(unsigned char* rgba, int canvasWidth, int canvasHeight,
                      int x, int y, M12_TextFace face, int capHeight,
                      const char* utf8, const unsigned char rgbTop[3],
                      const unsigned char rgbBottom[3], int alpha) {
    (void)rgba; (void)canvasWidth; (void)canvasHeight; (void)x; (void)y;
    (void)face; (void)capHeight; (void)utf8; (void)rgbTop; (void)rgbBottom;
    (void)alpha;
    return 0;
}

#endif
