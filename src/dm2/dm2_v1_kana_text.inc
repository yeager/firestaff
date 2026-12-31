/* Japanese letters from GDAT category 0x1C. Included once by
 * dm2_v1_asset_loader.c; see dm2_v1_kana_text.h. */

#include "dm2_v1_kana_text.h"

#define DM2_KANA_CATEGORY 0x1c
#define DM2_KANA_FONT 1
#define DM2_KANA_SHEET_MAX 64

typedef struct {
    uint8_t *pixels;
    int pitch;
    int columns, rows;
    int width, height; /* of one letter */
    uint8_t lead, first; /* the code of the first letter */
} DM2_KanaSheet;

typedef struct DM2_KanaFont {
    DM2_KanaSheet sheets[DM2_KANA_SHEET_MAX];
    int count;
    struct DM2_KanaFont *older;
} DM2_KanaFont;

/* The fonts of all open loaders, newest first. */
static DM2_KanaFont *g_dm2_kana_font;

static void dm2_kana_font_free(DM2_V1_AssetLoader *loader)
{
    DM2_KanaFont *font = loader->kana_font;
    if (!font) return;
    for (DM2_KanaFont **link = &g_dm2_kana_font; *link; link = &(*link)->older)
        if (*link == font) {
            *link = font->older;
            break;
        }
    for (int i = 0; i < font->count; ++i)
        dm2_v1_asset_free_pixels(font->sheets[i].pixels);
    free(font);
    loader->kana_font = NULL;
}

/* skgdat.cpp:546 KANJI_FONT_LOAD */
static void dm2_kana_font_load(DM2_V1_AssetLoader *loader)
{
    DM2_KanaFont *font;
    unsigned lead = 0u, code = 0x20u, last = 0xefu;
    if (loader->gdat_version != DM2_FMTOWNS_GDAT_VERSION || loader->big_endian)
        return;
    font = calloc(1u, sizeof(*font));
    if (!font) return;
    while (font->count < DM2_KANA_SHEET_MAX) {
        DM2_KanaSheet *sheet = &font->sheets[font->count];
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        int width = 0, height = 0;
        uint16_t word = 0u;
        size_t raw_size = 0u;
        const uint8_t *raw = dm2_v1_asset_load_typed_sized(loader,
            DM2_KANA_CATEGORY, DM2_KANA_FONT, DM2_GDAT_ENTRY_TYPE_IMAGE,
            font->count, &raw_size);
        uint8_t *pixels = dm2_v1_asset_load_image_field(loader,
            DM2_KANA_CATEGORY, DM2_KANA_FONT, font->count, &width, &height,
            &format);
        if (!pixels) break;
        (void)dm2_v1_asset_load_word_value(loader, DM2_KANA_CATEGORY,
            DM2_KANA_FONT, font->count, &word);
        /* The offset in the picture's own header is the size of a letter. */
        if (!raw || raw_size < 4u || raw[1] < 4u || raw[3] < 4u) {
            dm2_v1_asset_free_pixels(pixels);
            break;
        }
        if (word != 0u) {
            lead = word >> 8;
            code = word & 0xffu;
        }
        sheet->pixels = pixels;
        sheet->pitch = width;
        sheet->width = raw[1] >> 2;
        sheet->height = raw[3] >> 2;
        sheet->columns = width / sheet->width;
        sheet->rows = height / sheet->height;
        sheet->lead = (uint8_t)lead;
        sheet->first = (uint8_t)code;
        ++font->count;
        code += (unsigned)(sheet->columns * sheet->rows);
        if (code > last) {
            if (lead == 0u) {
                lead = 0xefu;
                last = 0xffu;
            }
            ++lead;
            code = 0x20u;
        }
    }
    if (font->count == 0) {
        free(font);
        return;
    }
    loader->kana_font = font;
    font->older = g_dm2_kana_font;
    g_dm2_kana_font = font;
}

/* skcore.cpp:6462 QUERY_CHAR_METRICS */
static const DM2_KanaSheet *dm2_kana_sheet(uint8_t lead, uint8_t code,
                                           int *out_place)
{
    for (int i = g_dm2_kana_font ? g_dm2_kana_font->count - 1 : -1; i >= 0;
         --i) {
        const DM2_KanaSheet *sheet = &g_dm2_kana_font->sheets[i];
        const int place = (int)code - (int)sheet->first;
        if (sheet->lead != lead || place < 0) continue;
        if (place >= sheet->columns * sheet->rows) return NULL;
        *out_place = place;
        return sheet;
    }
    return NULL;
}

int dm2_v1_text_is_kana(const char *text)
{
    const uint8_t *p = (const uint8_t *)text;
    if (!p || !g_dm2_kana_font) return 0;
    /* skcore.cpp:6440 QUERY_MBCS_PRESENCE; code 2 selects a font and a
     * blank after it means the plain one. */
    for (; *p; ++p) {
        if (*p & 0x80u) return 1;
        if (*p == 0x02u) return p[1] != 0x20u && p[1] != 0u;
    }
    return 0;
}

int dm2_v1_text_letter_bytes(const char *text)
{
    const uint8_t *p = (const uint8_t *)text;
    if (!p || !p[0]) return 0;
    return g_dm2_kana_font && (p[0] >= 0xf0u || p[0] == 0x02u) && p[1] ? 2 : 1;
}

/* One letter of a Japanese text; NULL for a code without a picture. */
static const DM2_KanaSheet *dm2_kana_letter(const char *text, int *out_place)
{
    const uint8_t *p = (const uint8_t *)text;
    if (p[0] < 0x20u) return NULL;
    return p[0] >= 0xf0u ? dm2_kana_sheet(p[0], p[1], out_place)
                         : dm2_kana_sheet(0u, p[0], out_place);
}

/* skcore.cpp:6488 QUERY_STR_METRICS */
void dm2_v1_text_size(const char *text, int *out_width, int *out_height)
{
    int width = 0, height = 0;
    if (dm2_v1_text_is_kana(text)) {
        while (*text) {
            int place;
            const DM2_KanaSheet *sheet = dm2_kana_letter(text, &place);
            if (sheet) {
                width += sheet->width + 1;
                if (sheet->height > height) height = sheet->height;
            }
            text += dm2_v1_text_letter_bytes(text);
        }
        if (width > 0) --width;
    } else if (text && *text) {
        width = (int)strlen(text) * 6 - 1;
        height = 5;
    }
    if (out_width) *out_width = width;
    if (out_height) *out_height = height;
}

static int dm2_kana_fit(const char *text, int max_width, int kana)
{
    int bytes = 0, width = 0;
    while (text && text[bytes] && text[bytes] != '\n') {
        int place, step = 6;
        if (kana) {
            const DM2_KanaSheet *sheet = dm2_kana_letter(text + bytes, &place);
            step = sheet ? sheet->width + 1 : 0;
        }
        if (width + step - 1 > max_width) break;
        width += step;
        bytes += dm2_v1_text_letter_bytes(text + bytes);
    }
    return bytes;
}

int dm2_v1_text_fit_bytes(const char *text, int max_width)
{
    return dm2_kana_fit(text, max_width, dm2_v1_text_is_kana(text));
}

int dm2_v1_kana_row(const char *text, int max_width, char *row,
                    size_t capacity)
{
    const int bytes = dm2_kana_fit(text, max_width, 1);
    if (!row || capacity < (size_t)bytes + 3u) return 0;
    row[0] = 0x02;
    row[1] = 0x21;
    memcpy(row + 2, text, (size_t)bytes);
    row[bytes + 2] = '\0';
    return bytes;
}

/* sktext.cpp:458 DRAW_MBCS_STR */
int dm2_v1_kana_draw(const char *text, DM2_V1_KanaDot dot, void *context)
{
    int left = 0;
    if (!dot || !dm2_v1_text_is_kana(text)) return 0;
    while (*text) {
        int place = 0;
        const DM2_KanaSheet *sheet = dm2_kana_letter(text, &place);
        if (sheet) {
            const uint8_t *cell = sheet->pixels +
                (size_t)(place / sheet->columns * sheet->height) *
                    (size_t)sheet->pitch +
                (size_t)(place % sheet->columns * sheet->width);
            for (int y = 0; y < sheet->height; ++y)
                for (int x = 0; x < sheet->width; ++x)
                    if (cell[(size_t)y * (size_t)sheet->pitch + (size_t)x])
                        dot(context, left + x, y);
            left += sheet->width + 1;
        }
        text += dm2_v1_text_letter_bytes(text);
    }
    return 1;
}
