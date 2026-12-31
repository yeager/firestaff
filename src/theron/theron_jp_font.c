#include "theron_jp_font.h"

int theron_jp_font_glyph(uint8_t first, uint8_t second, uint8_t rows[32])
{
    unsigned lead, row, cell;
    const uint16_t* glyph;
    if (!rows || !first || first == '\n') return 0;
    if (!(first & 0x80u)) {
        /* The game's own code at $71:A14B turns single letters into pairs. */
        second = first == ' ' ? 0x40 : first == '.' ? 0x44 :
                 first == '(' ? 0x69 : first == ')' ? 0x6a :
                 (uint8_t)(first + (first >= 'a' ? 0x20u : 0x1fu));
        first = first == ' ' || first == '.' || first == '(' || first == ')' ? 0x81 : 0x82;
    }
    if (first < 0x81u || first > 0x9fu || second < 0x40u || second == 0x7fu ||
        second > 0xfcu) return 0;
    lead = (first - 0x81u) * 2u + 1u;
    cell = second - (second > 0x7fu ? 0x40u : 0x3fu);
    row = lead + (cell > 94u);
    if (cell > 94u) cell -= 94u;
    if (row >= 16u && row <= 47u) row -= 8u;
    else if (row > 7u) return 0;
    glyph = theron_jp_font_data[(row - 1u) * 94u + cell - 1u];
    for (int i = 0; i < 16; ++i) {
        rows[2 * i] = (uint8_t)(glyph[i] >> 8);
        rows[2 * i + 1] = (uint8_t)glyph[i];
    }
    return 1;
}

/* The next character of a text; 0 when it is not one. */
static int next_glyph(const uint8_t* text, size_t length, size_t* at, uint8_t rows[32])
{
    uint8_t first = text[(*at)++], second = 0;
    if (first & 0x80u) {
        if (*at >= length) return 0;
        second = text[(*at)++];
    }
    return theron_jp_font_glyph(first, second, rows);
}

static void draw(const uint8_t rows[32], uint8_t* pixels, int width, int height,
                 int x, int y, int size, int clipRight, uint8_t color)
{
    for (int dy = 0; dy < size; ++dy) {
        int sy = dy * 16 / size;
        if (y + dy < 0 || y + dy >= height) continue;
        for (int dx = 0; dx < size; ++dx) {
            int sx = dx * 16 / size, px = x + dx;
            if (px >= 0 && px < width && px < clipRight &&
                (rows[sy * 2 + sx / 8] & (0x80u >> (sx & 7))))
                pixels[(size_t)(y + dy) * (size_t)width + (size_t)px] = color;
        }
    }
}

int theron_jp_font_draw_name(const uint8_t* name, size_t nameSize, uint8_t* pixels,
                             int width, int height, int x, int y, int clipWidth,
                             uint8_t color)
{
    size_t length = 0, at;
    uint8_t rows[32];
    int left = x;
    if (!name || !pixels || width <= 0 || height <= 0 || clipWidth <= 0) return 0;
    while (length < nameSize && name[length]) ++length;
    if (length == nameSize) return 0;
    for (at = 0; at < length;)
        if (!next_glyph(name, length, &at, rows)) return 0;
    for (at = 0; at < length && left < x + clipWidth; left += 16) {
        (void)next_glyph(name, length, &at, rows);
        draw(rows, pixels, width, height, left, y, 16, x + clipWidth, color);
    }
    return 1;
}

int theron_jp_font_draw_line(const uint8_t* text, size_t length, int* cells,
                             uint8_t* pixels, int width, int height, int x, int y,
                             int cellSize, uint8_t color)
{
    size_t at;
    uint8_t rows[32];
    int count = 0;
    if (!text || !cells || cellSize < 1 || cellSize > 16 ||
        (pixels && (width <= 0 || height <= 0))) return 0;
    for (at = 0; at < length; ++count)
        if (!next_glyph(text, length, &at, rows)) return 0;
    *cells = count;
    if (!pixels) return 1;
    count = 0;
    for (at = 0; at < length && x + count * cellSize < width; ++count) {
        (void)next_glyph(text, length, &at, rows);
        draw(rows, pixels, width, height, x + count * cellSize, y, cellSize, width, color);
    }
    return 1;
}
