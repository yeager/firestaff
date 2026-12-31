#ifndef THERON_V1_SCENE_JP_BIOS_GLYPH_H
#define THERON_V1_SCENE_JP_BIOS_GLYPH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { THERON_V1_JP_BIOS_GLYPH_BYTES = 32, THERON_V1_JP_SYSTEM_CARD_SIZE = 262656 };

typedef struct {
    const uint8_t *system_card;
    size_t size;
    uint32_t tag;
} TheronV1SceneJpBiosGlyphSource;

/* Authenticate the JP game entry and the complete headered System Card 3
 * image. The caller retains the immutable firmware buffer for the lifetime
 * of this view. No firmware or game bytes are copied into the program. */
bool theron_v1_scene_jp_bios_glyph_read(const uint8_t *track, size_t size,
    const char *md5, const uint8_t *system_card, size_t card_size,
    TheronV1SceneJpBiosGlyphSource *out);

/* Model $71:A144–A19A and BIOS $E060/$F124/$F1E3 for a single character.
 * first is the byte read by the JP string loop, second the following byte
 * when first has bit 7 set. The caller must handle NUL/newline and the
 * single-byte $A3 bit-0-clear compact path separately. High-byte pairs
 * always take the BIOS path. Returns raw 16 big-endian
 * rows, before $A1A5 normalization. Invalid input leaves output unchanged. */
bool theron_v1_scene_jp_bios_glyph(const TheronV1SceneJpBiosGlyphSource *source,
    uint8_t first, uint8_t second, uint8_t a3, uint8_t rows[32]);

/* Rasterize a source string using authenticated BIOS glyphs. */
bool theron_v1_scene_jp_bios_name_raster(
    const TheronV1SceneJpBiosGlyphSource *source, const uint8_t *name,
    size_t name_size, uint8_t *pixels, int width, int height,
    int x, int y, int clip_width, uint8_t foreground);

/* Draw one source line at a bounded cell size, or validate and count cells
 * when pixels is NULL. No destination pixels change on invalid input. */
bool theron_v1_scene_jp_bios_line_raster(
    const TheronV1SceneJpBiosGlyphSource *source, const uint8_t *text,
    size_t length, int *cells, uint8_t *pixels, int width, int height,
    int x, int y, int cell_size, uint8_t color);

#endif
