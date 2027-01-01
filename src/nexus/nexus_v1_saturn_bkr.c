#include "nexus_v1_saturn_bkr.h"
#include "nexus_v1_font012.h"
#include "nexus_v1_bpk_capture_compositor.h"
#include "nexus_v1_bpk_archive.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SATURN_BKR_MAGIC "BackUpRam Format"
#define SATURN_BKR_MAGIC_BYTES 16U
#define SATURN_BKR_SAVE_TAG UINT32_C(0x80000000)

typedef struct {
    uint32_t block;
    uint32_t payload_offset;
    uint32_t payload_bytes;
    uint32_t allocated_blocks;
    uint8_t language;
    uint32_t timestamp;
    char name[12];
    char comment[11];
} SaturnBkrEntryWork;

static int render_slot_border_rect(unsigned origin_x, unsigned origin_y,
    unsigned height, uint8_t color_index, uint8_t *nbg0, size_t nbg0_size);

static uint16_t read_be16(const uint8_t *bytes)
{
    return (uint16_t)(((uint16_t)bytes[0] << 8) | bytes[1]);
}

static uint32_t read_be32(const uint8_t *bytes)
{
    return ((uint32_t)bytes[0] << 24) |
        ((uint32_t)bytes[1] << 16) |
        ((uint32_t)bytes[2] << 8) | bytes[3];
}

static int32_t read_be_s16(const uint8_t *bytes)
{
    uint32_t value = read_be16(bytes);
    return (value & 0x8000U) != 0U ? (int32_t)value - 0x10000 : (int32_t)value;
}

/* FUN_06021cfc enumerates one internal slot and four cartridge slots. */
static int nexus_slot_name(const char name[12])
{
    return name && memcmp(name, "DMNEXUS__0", 10U) == 0 &&
        name[10] >= '1' && name[10] <= '4' && name[11] == '\0'
        ? name[10] - '0' : 0;
}

static int load_grid_valid(const Nexus_V1_SaturnBkrLoadGrid *g)
{
    return g && g->columns && g->rows &&
        g->columns <= NEXUS_V1_SATURN_BKR_MAX_ENTRIES / g->rows &&
        g->selected_index < g->columns * g->rows &&
        g->step_x == 108U && (g->step_y == 13U || g->step_y == 14U) &&
        g->origin_x <= 320U - 108U && g->origin_y <= 224U - g->step_y &&
        g->columns - 1U <= (320U - 108U - g->origin_x) / g->step_x &&
        g->rows - 1U <= (224U - g->step_y - g->origin_y) / g->step_y;
}

static int load_cursor_valid(const Nexus_V1_SaturnBkrLoadCursor *c)
{
    return c && c->columns && c->rows &&
        c->columns <= NEXUS_V1_SATURN_BKR_MAX_ENTRIES / c->rows &&
        c->visible_columns && c->visible_columns <= c->columns &&
        c->visible_rows && c->visible_rows <= c->rows &&
        c->column < c->columns && c->row < c->rows &&
        c->first_column <= c->columns - c->visible_columns &&
        c->first_row <= c->rows - c->visible_rows;
}

int nexus_v1_saturn_bkr_decode_load_cursor(const uint8_t *control, size_t size,
    Nexus_V1_SaturnBkrLoadCursor *cursor)
{
    Nexus_V1_SaturnBkrLoadCursor c;
    if (!control || size < 0x40U || !cursor) return 0;
    c.column = read_be32(control); c.row = read_be32(control + 4U);
    c.first_column = read_be32(control + 0x0cU); c.first_row = read_be32(control + 0x10U);
    c.visible_columns = read_be32(control + 0x14U); c.visible_rows = read_be32(control + 0x18U);
    c.columns = read_be32(control + 0x1cU); c.rows = read_be32(control + 0x20U);
    c.flags = read_be32(control + 0x3cU);
    if (!load_cursor_valid(&c)) return 0;
    *cursor = c;
    return 1;
}

int nexus_v1_saturn_bkr_move_load_cursor(Nexus_V1_SaturnBkrLoadCursor *cursor,
    unsigned direction)
{
    Nexus_V1_SaturnBkrLoadCursor c;
    if (!load_cursor_valid(cursor) || direction > NEXUS_BKR_CURSOR_LEFT) return 0;
    c = *cursor;
    switch (direction) {
    case NEXUS_BKR_CURSOR_UP:
        if (c.row) --c.row;
        else if (c.flags & 4U) c.row = c.rows - 1U;
        break;
    case NEXUS_BKR_CURSOR_RIGHT:
        if (c.column + 1U < c.columns) ++c.column;
        else if (c.flags & 2U) c.column = 0;
        break;
    case NEXUS_BKR_CURSOR_DOWN:
        if (c.row + 1U < c.rows) ++c.row;
        else if (c.flags & 4U) c.row = 0;
        break;
    case NEXUS_BKR_CURSOR_LEFT:
        if (c.column) --c.column;
        else if (c.flags & 2U) c.column = c.columns - 1U;
        break;
    }
    /* Retail adjusts each viewport origin by one step per input. */
    if (c.row < c.first_row) --c.first_row;
    if (c.first_row + c.visible_rows <= c.row) ++c.first_row;
    if (c.column < c.first_column) --c.first_column;
    if (c.first_column + c.visible_columns <= c.column) ++c.first_column;
    if (!load_cursor_valid(&c)) return 0;
    *cursor = c;
    return 1;
}

static int load_navigation_valid(const Nexus_V1_BkrLoadNavigation *n)
{
    return n && n->phase <= NEXUS_BKR_LOAD_EXIT &&
        n->device <= NEXUS_BKR_DEVICE_NEUTRAL && n->cartridge_row < 4U &&
        !(n->internal_mask & ~1U) && !(n->cartridge_mask & ~15U) &&
        (n->phase != NEXUS_BKR_LOAD_SLOT || n->device <= NEXUS_BKR_DEVICE_CARTRIDGE);
}

int nexus_v1_bkr_load_navigation_init(Nexus_V1_BkrLoadNavigation *navigation,
    unsigned device, unsigned cartridge_row, unsigned internal_mask, unsigned cartridge_mask)
{
    Nexus_V1_BkrLoadNavigation n = {NEXUS_BKR_LOAD_DEVICE, device, cartridge_row,
        internal_mask, cartridge_mask};
    if (!navigation || !load_navigation_valid(&n)) return 0;
    *navigation = n;
    return 1;
}

int nexus_v1_bkr_load_navigation_step(Nexus_V1_BkrLoadNavigation *navigation, unsigned input)
{
    Nexus_V1_BkrLoadNavigation n;
    if (!load_navigation_valid(navigation) || input > NEXUS_BKR_LOAD_BACK)
        return NEXUS_BKR_LOAD_INVALID;
    n = *navigation;
    if (n.phase == NEXUS_BKR_LOAD_EXIT) return NEXUS_BKR_LOAD_UNCHANGED;
    if (n.phase == NEXUS_BKR_LOAD_DEVICE) {
        if (input <= NEXUS_BKR_CURSOR_LEFT) {
            static const unsigned devices[] = {NEXUS_BKR_DEVICE_NEUTRAL,
                NEXUS_BKR_DEVICE_CARTRIDGE, NEXUS_BKR_DEVICE_CANCEL, NEXUS_BKR_DEVICE_INTERNAL};
            if (n.device == devices[input]) return NEXUS_BKR_LOAD_UNCHANGED;
            n.device = devices[input];
        } else if (input == NEXUS_BKR_LOAD_BACK) {
            if (n.device == NEXUS_BKR_DEVICE_NEUTRAL) return NEXUS_BKR_LOAD_UNCHANGED;
            n.phase = NEXUS_BKR_LOAD_EXIT;
            *navigation = n;
            return NEXUS_BKR_LOAD_EXIT_REQUEST;
        } else {
            if (n.device == NEXUS_BKR_DEVICE_NEUTRAL) return NEXUS_BKR_LOAD_UNCHANGED;
            if (n.device == NEXUS_BKR_DEVICE_CANCEL) {
                n.phase = NEXUS_BKR_LOAD_EXIT;
                *navigation = n;
                return NEXUS_BKR_LOAD_EXIT_REQUEST;
            }
            n.phase = NEXUS_BKR_LOAD_SLOT;
        }
    } else {
        if (input == NEXUS_BKR_LOAD_BACK) {
            n.phase = NEXUS_BKR_LOAD_DEVICE;
        } else if (input == NEXUS_BKR_LOAD_ACCEPT) {
            unsigned mask = n.device == NEXUS_BKR_DEVICE_INTERNAL ? n.internal_mask : n.cartridge_mask;
            unsigned row = n.device == NEXUS_BKR_DEVICE_INTERNAL ? 0U : n.cartridge_row;
            return (mask & (1U << row)) ? NEXUS_BKR_LOAD_REQUEST : NEXUS_BKR_LOAD_UNCHANGED;
        } else if (n.device == NEXUS_BKR_DEVICE_CARTRIDGE &&
                   (input == NEXUS_BKR_CURSOR_UP || input == NEXUS_BKR_CURSOR_DOWN)) {
            Nexus_V1_SaturnBkrLoadCursor cursor = {0, n.cartridge_row, 0, 0, 1, 4, 1, 4, 5};
            if (!nexus_v1_saturn_bkr_move_load_cursor(&cursor, input))
                return NEXUS_BKR_LOAD_INVALID;
            n.cartridge_row = cursor.row;
        } else {
            return NEXUS_BKR_LOAD_UNCHANGED;
        }
        if (n.phase == navigation->phase && n.cartridge_row == navigation->cartridge_row)
            return NEXUS_BKR_LOAD_UNCHANGED;
    }
    *navigation = n;
    return NEXUS_BKR_LOAD_REDRAW;
}

int nexus_v1_saturn_bkr_load_grid_from_cursor(const uint8_t *control, size_t size,
    const Nexus_V1_SaturnBkrLoadCursor *cursor, Nexus_V1_SaturnBkrLoadGrid *grid)
{
    Nexus_V1_SaturnBkrLoadGrid g;
    Nexus_V1_SaturnBkrLoadCursor source;
    int32_t x, y, sx, sy;
    if (!grid || !load_cursor_valid(cursor) ||
        !nexus_v1_saturn_bkr_decode_load_cursor(control, size, &source) ||
        cursor->columns != source.columns || cursor->rows != source.rows ||
        cursor->visible_columns != source.visible_columns || cursor->visible_rows != source.visible_rows ||
        cursor->flags != source.flags || cursor->column < cursor->first_column ||
        cursor->row < cursor->first_row ||
        cursor->column - cursor->first_column >= cursor->visible_columns ||
        cursor->row - cursor->first_row >= cursor->visible_rows) return 0;
    g.columns = cursor->visible_columns; g.rows = cursor->visible_rows;
    sx = read_be_s16(control + 0x24U); sy = read_be_s16(control + 0x26U);
    x = read_be_s16(control + 0x28U); y = read_be_s16(control + 0x2aU);
    if (sx <= 0 || sy <= 0 || x < 0 || y < 0) return 0;
    g.selected_index = (cursor->row - cursor->first_row) * g.columns +
        (cursor->column - cursor->first_column);
    g.origin_x = (unsigned)x; g.origin_y = (unsigned)y;
    g.step_x = (unsigned)sx; g.step_y = (unsigned)sy;
    if (!load_grid_valid(&g)) return 0;
    *grid = g;
    return 1;
}

int nexus_v1_saturn_bkr_decode_load_grid(const uint8_t *control, size_t size,
    Nexus_V1_SaturnBkrLoadGrid *grid)
{
    Nexus_V1_SaturnBkrLoadCursor cursor;
    return nexus_v1_saturn_bkr_decode_load_cursor(control, size, &cursor) &&
        nexus_v1_saturn_bkr_load_grid_from_cursor(control, size, &cursor, grid);
}

static int block_range_valid(uint32_t block, uint32_t block_count)
{
    return block >= 2U && block < block_count;
}

static int parse_entry(const uint8_t *image, uint32_t block_bytes,
                       uint32_t block_count, uint32_t first_block,
                       uint8_t *claimed, uint32_t payload_capacity,
                       SaturnBkrEntryWork *work, uint8_t *payload)
{
    uint16_t *references = NULL;
    uint8_t *visited_list_blocks = NULL;
    uint8_t *reference_seen = NULL;
    uint32_t reference_count = 0U;
    uint32_t list_block = first_block;
    uint32_t visited_count = 1U;
    uint32_t cursor;
    uint32_t terminator_at = 0U;
    uint32_t term_block_index = 0U;
    uint32_t stream_index;
    uint32_t output_bytes = 0U;
    uint32_t payload_size;
    uint32_t first_base;
    uint32_t i;
    int ok = 0;

    references = (uint16_t *)malloc((size_t)block_count * sizeof(*references));
    visited_list_blocks = (uint8_t *)calloc(block_count, 1U);
    reference_seen = (uint8_t *)calloc(block_count, 1U);
    if (!references || !visited_list_blocks || !reference_seen) goto done;
    first_base = first_block * block_bytes;
    if (read_be32(image + first_base) != SATURN_BKR_SAVE_TAG) goto done;
    payload_size = read_be32(image + first_base + 30U);
    if (!payload_size || payload_size > payload_capacity) goto done;

    visited_list_blocks[first_block] = 1U;
    cursor = first_base + 34U;
    while (reference_count < block_count) {
        uint32_t block_end = (list_block + 1U) * block_bytes;
        uint32_t value;
        if (cursor + 2U > block_end) {
            uint32_t next_reference = visited_count - 1U;
            uint32_t next_block;
            if (next_reference >= reference_count) goto done;
            next_block = references[next_reference];
            if (!block_range_valid(next_block, block_count) ||
                visited_list_blocks[next_block] ||
                read_be32(image + next_block * block_bytes) != 0U) {
                goto done;
            }
            visited_list_blocks[next_block] = 1U;
            ++visited_count;
            list_block = next_block;
            cursor = next_block * block_bytes + 4U;
            continue;
        }
        value = read_be16(image + cursor);
        cursor += 2U;
        if (value == 0U) {
            terminator_at = cursor;
            break;
        }
        if (!block_range_valid(value, block_count) || value == first_block ||
            claimed[value] || visited_list_blocks[value] ||
            reference_seen[value]) goto done;
        reference_seen[value] = 1U;
        references[reference_count++] = (uint16_t)value;
    }
    if (!terminator_at) goto done;

    /* The payload begins immediately after the block-list terminator, then
     * continues in referenced blocks after the directory's final block. */
    term_block_index = visited_count - 1U;
    if (term_block_index >= reference_count && term_block_index != 0U) goto done;
    {
        uint32_t term_block = term_block_index == 0U
            ? first_block : references[term_block_index - 1U];
        uint32_t term_end = (term_block + 1U) * block_bytes;
        uint32_t amount = term_end - terminator_at;
        if (amount > payload_size) amount = payload_size;
        if (amount) {
            memcpy(payload, image + terminator_at, amount);
            output_bytes = amount;
        }
        stream_index = term_block_index;
        while (output_bytes < payload_size && stream_index < reference_count) {
            uint32_t source_block = references[stream_index++];
            uint32_t source_offset = source_block * block_bytes + 4U;
            uint32_t amount = block_bytes - 4U;
            if (amount > payload_size - output_bytes)
                amount = payload_size - output_bytes;
            memcpy(payload + output_bytes, image + source_offset, amount);
            output_bytes += amount;
        }
    }
    if (output_bytes != payload_size) goto done;

    claimed[first_block] = 1U;
    for (i = 0U; i < reference_count; ++i) claimed[references[i]] = 1U;
    memset(work, 0, sizeof(*work));
    work->block = first_block;
    work->payload_bytes = payload_size;
    work->allocated_blocks = reference_count + 1U;
    work->language = image[first_base + 15U];
    work->timestamp = read_be32(image + first_base + 26U);
    memcpy(work->name, image + first_base + 4U, 11U);
    memcpy(work->comment, image + first_base + 16U, 10U);
    ok = 1;

done:
    free(references);
    free(visited_list_blocks);
    free(reference_seen);
    return ok;
}

int nexus_v1_saturn_bkr_format_slot_label(
    const Nexus_V1_SaturnBkrEntry *entry, char *out, size_t capacity)
{
    size_t length = 0, suffix_length;
    const char *suffix;
    if (!entry || !out) return 0;
    while (length < 10U && entry->comment[length]) {
        unsigned char ch = (unsigned char)entry->comment[length];
        if (ch < 0x20U || ch > 0x7eU) return 0;
        ++length;
    }
    if (!length) return 0;
    if (entry->comment[length - 1U] == 'N') suffix = " NORMAL";
    else if (entry->comment[length - 1U] == 'E') suffix = " EASY";
    else return 0;
    suffix_length = strlen(suffix);
    if (capacity < length + suffix_length) return 0;
    memcpy(out, entry->comment, length - 1U);
    memcpy(out + length - 1U, suffix, suffix_length + 1U);
    return 1;
}

size_t nexus_v1_saturn_bkr_encode_slot_label(
    const Nexus_V1_SaturnBkrEntry *entry, uint8_t *out, size_t capacity)
{
    char label[32];
    uint8_t encoded[64];
    size_t i, n = 0;
    if (!out || !nexus_v1_saturn_bkr_format_slot_label(entry, label, sizeof(label)))
        return 0;
    for (i = 0; label[i]; ++i) {
        unsigned char ch = (unsigned char)label[i];
        if (ch >= 'A' && ch <= 'Z') {
            encoded[n++] = 0xe0U;
            encoded[n++] = (uint8_t)(ch - 'A');
        } else if (ch >= '0' && ch <= '9') {
            encoded[n++] = (uint8_t)(0x06U + ch - '0');
        } else if (ch == ' ') {
            encoded[n++] = 0xe0U;
            encoded[n++] = 0x34U;
        } else if (ch == ':') {
            encoded[n++] = 0xe0U;
            encoded[n++] = 0xf3U;
        } else return 0;
    }
    encoded[n++] = 0;
    if (capacity < n) return 0;
    memcpy(out, encoded, n);
    return n;
}

int nexus_v1_saturn_bkr_render_slot_label_at_nbg0(
    const Nexus_V1_SaturnBkrEntry *entry, unsigned origin_x, unsigned origin_y,
    const uint8_t *rlowfix, size_t rlowfix_size,
    uint8_t *nbg0, size_t nbg0_size)
{
    char label[32];
    uint8_t glyphs[32][72];
    uint64_t hash = UINT64_C(14695981039346656037);
    size_t i, x, y, count;
    if (!rlowfix || rlowfix_size != 72332U || !nbg0 ||
        nbg0_size < 320U * 224U ||
        !nexus_v1_saturn_bkr_format_slot_label(entry, label, sizeof(label)))
        return 0;
    for (i = 0; i < rlowfix_size; ++i) {
        hash ^= rlowfix[i];
        hash *= UINT64_C(1099511628211);
    }
    /* Japanese RLOWFIX.BIN SHA-256
     * f2686bf3d6b971c5eaa613b2619b7e1bb7958a8045876296a83509f137be18b0 */
    if (hash != UINT64_C(0x502ca7bf4563457b)) return 0;
    count = strlen(label);
    if (count > 32U || origin_x > 320U || origin_y > 224U ||
        count * 6U > 320U - origin_x || 12U > 224U - origin_y) return 0;
    for (i = 0; i < count; ++i) {
        unsigned char ch = (unsigned char)label[i];
        if (!((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') ||
              ch == ' ' || ch == ':') ||
            !nexus_v1_font012_decode_glyph(rlowfix + 0xc0U, 0x1b6cU, 0U,
                (uint16_t)(ch - 32U), glyphs[i], sizeof(glyphs[i])))
            return 0;
    }
    for (i = 0; i < count; ++i) {
        for (y = 0; y < 12U; ++y) {
            for (x = 0; x < 6U; ++x) {
                /* The retail NBG0 writer emits the packed 2bpp value. */
                uint8_t value = (uint8_t)(3U - glyphs[i][y * 6U + x]);
                if (value) nbg0[(origin_y + y) * 320U + origin_x + i * 6U + x] = value;
            }
        }
    }
    return 1;
}

int nexus_v1_saturn_bkr_render_slot_label_nbg0(
    const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *rlowfix, size_t rlowfix_size,
    uint8_t *nbg0, size_t nbg0_size)
{
    return nexus_v1_saturn_bkr_render_slot_label_at_nbg0(entry, 26U, 56U,
        rlowfix, rlowfix_size, nbg0, nbg0_size);
}

typedef struct {
    uint16_t bank, index;
} BkrFontGlyph;

static int render_bound_glyphs_nbg0(const BkrFontGlyph *glyphs, size_t count,
    unsigned x, unsigned y, const uint8_t *font, size_t font_size,
    uint8_t *nbg0, size_t nbg0_size)
{
    static const size_t offsets[3] = {0xc0U, 0x1c2cU, 0x3f78U};
    static const size_t sizes[3] = {0x1b6cU, 0x234cU, 0x63fcU};
    uint8_t pixels[16][144];
    uint64_t hash = UINT64_C(14695981039346656037);
    unsigned width[16], total = 0;
    if (!glyphs || !count || count > 16U || !font || font_size != 72332U ||
        !nbg0 || nbg0_size < 320U * 224U || x > 320U || y > 224U - 12U)
        return 0;
    for (size_t i = 0; i < font_size; ++i) {
        hash ^= font[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x502ca7bf4563457b)) return 0;
    for (size_t i = 0; i < count; ++i) {
        unsigned bank = glyphs[i].bank;
        if (bank > 2U) return 0;
        width[i] = bank ? 12U : 6U;
        total += width[i];
        if (total > 320U - x ||
            !nexus_v1_font012_decode_glyph(font + offsets[bank], sizes[bank],
                bank, glyphs[i].index, pixels[i], sizeof(pixels[i]))) return 0;
    }
    for (size_t i = 0; i < count; ++i) {
        for (unsigned row = 0; row < 12U; ++row)
            for (unsigned col = 0; col < width[i]; ++col) {
                uint8_t value = (uint8_t)(3U - pixels[i][row * width[i] + col]);
                if (value) nbg0[(y + row) * 320U + x + col] = value;
            }
        x += width[i];
    }
    return 1;
}

int nexus_v1_saturn_bkr_render_empty_slot_nbg0(unsigned x, unsigned y,
    const uint8_t *font, size_t font_size, uint8_t *nbg0, size_t nbg0_size)
{
    /* Retail empty-cell text 空き uses FONT012 banks 2 and 1. */
    static const BkrFontGlyph glyphs[] = {{2U, 26U}, {1U, 14U}};
    return render_bound_glyphs_nbg0(glyphs, 2U, x, y, font, font_size, nbg0, nbg0_size);
}

int nexus_v1_saturn_bkr_render_cartridge_heading_nbg0(
    const uint8_t *font, size_t font_size, uint8_t *nbg0, size_t nbg0_size)
{
    /* Captured active cartridge heading, including the half-width text. */
    static const BkrFontGlyph glyphs[] = {
        {0U,193U}, {0U,13U}, {0U,222U}, {0U,256U}, {0U,217U}, {0U,206U},
        {0U,50U}, {0U,33U}, {0U,45U}, {2U,240U}, {2U,505U}
    };
    return render_bound_glyphs_nbg0(glyphs, sizeof(glyphs) / sizeof(glyphs[0]),
        111U, 30U, font, font_size, nbg0, nbg0_size);
}

static int render_internal_heading_nbg0(
    const uint8_t *font, size_t font_size, uint8_t *nbg0, size_t nbg0_size)
{
    static const BkrFontGlyph glyphs[] = {
        {2U,59U}, {2U,20U}, {0U,50U}, {0U,33U}, {0U,45U},
        {1U,83U}, {2U,240U}, {2U,505U}
    };
    return render_bound_glyphs_nbg0(glyphs, sizeof(glyphs) / sizeof(glyphs[0]),
        111U, 30U, font, font_size, nbg0, nbg0_size);
}

static int render_cancel_heading_nbg0(
    const uint8_t *font, size_t font_size, uint8_t *nbg0, size_t nbg0_size)
{
    static const BkrFontGlyph glyphs[] = {
        {1U,97U}, {1U,151U}, {1U,164U}, {1U,111U}, {1U,159U}
    };
    return render_bound_glyphs_nbg0(glyphs, sizeof(glyphs) / sizeof(glyphs[0]),
        111U, 30U, font, font_size, nbg0, nbg0_size);
}

static int compose_device_load_nbg0(
    const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4], unsigned selected, int internal_active,
    int highlight_slot,
    const uint8_t *menu, size_t menu_size, const uint8_t *font, size_t font_size,
    uint8_t *nbg0, size_t nbg0_size)
{
    const size_t size = 320U * 224U;
    uint8_t *plane;
    uint8_t panel[9728];
    Nexus_V1_BpkSurfaceEntry surface;
    size_t written = 0;
    int ok;
    if (!cartridge || selected >= 4U || (internal_active && selected != 0U) ||
        !nbg0 || nbg0_size < size ||
        (internal && nexus_slot_name(internal->name) != 1)) return 0;
    for (unsigned i = 0; i < 4U; ++i)
        if (cartridge[i] && nexus_slot_name(cartridge[i]->name) != (int)i + 1)
            return 0;
    plane = calloc(size, 1U);
    if (!plane) return 0;
    ok = nexus_v1_bpk_load_panel_base(menu, menu_size, plane, size) &&
        nexus_v1_bpk_archive_decode_surface(menu, menu_size, 57U, panel, sizeof(panel),
            &surface, &written) == NEXUS_V1_BPK_DECODE_OK &&
        surface.width == 128U && surface.height == 76U && written == sizeof(panel);
    if (ok) {
        /* The first-slot base excludes its selection outline. Restore the
         * unselected background from entry 57. The row separator is clipped
         * one pixel inside each edge in the retail writer. */
        for (unsigned y = 56U; y < 70U; ++y)
            for (unsigned x = 26U; x < 134U; ++x) {
                unsigned sy = y == 68U && (x == 26U || x == 133U) ? 67U : y;
                plane[y * 320U + x] = panel[(sy - 28U) * 128U + x - 16U];
            }
    }
    if (ok) {
        ok = nexus_v1_bpk_archive_decode_surface(menu, menu_size, 58U, panel, sizeof(panel),
            &surface, &written) == NEXUS_V1_BPK_DECODE_OK &&
            surface.width == 128U && surface.height == 76U && written == sizeof(panel);
    }
    if (ok) {
        /* The cartridge separators end inside the cell edges. The adjacent
         * source row supplies the background at those clipped endpoints. */
        for (unsigned i = 0; i < 4U; ++i) {
            unsigned y = 58U + i * 13U;
            plane[y * 320U + 186U] = panel[(y - 29U) * 128U + 10U];
            plane[y * 320U + 293U] = panel[(y - 29U) * 128U + 117U];
        }
    }
    if (ok) ok = internal_active == 3 ? 1 :
        internal_active == 2 ? render_cancel_heading_nbg0(font, font_size, plane, size) :
        internal_active
        ? render_internal_heading_nbg0(font, font_size, plane, size)
        : nexus_v1_saturn_bkr_render_cartridge_heading_nbg0(font, font_size, plane, size);
    if (ok) ok = internal
        ? nexus_v1_saturn_bkr_render_slot_label_at_nbg0(internal, 26U, 56U,
              font, font_size, plane, size)
        : nexus_v1_saturn_bkr_render_empty_slot_nbg0(26U, 56U, font, font_size, plane, size);
    for (unsigned i = 0; ok && i < 4U; ++i) {
        unsigned y = 47U + i * 13U;
        ok = cartridge[i]
            ? nexus_v1_saturn_bkr_render_slot_label_at_nbg0(cartridge[i], 186U, y,
                  font, font_size, plane, size)
            : nexus_v1_saturn_bkr_render_empty_slot_nbg0(186U, y, font, font_size, plane, size);
    }
    if (ok && highlight_slot) ok = internal_active
        ? render_slot_border_rect(26U, 56U, 14U, 0x83U, plane, size)
        : render_slot_border_rect(186U, 47U + selected * 13U, 13U, 0x83U, plane, size);
    if (ok) memcpy(nbg0, plane, size);
    free(plane);
    return ok;
}

int nexus_v1_saturn_bkr_compose_cartridge_load_nbg0(
    const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4], unsigned selected,
    const uint8_t *menu, size_t menu_size, const uint8_t *font, size_t font_size,
    uint8_t *nbg0, size_t nbg0_size)
{
    return compose_device_load_nbg0(internal, cartridge, selected, 0, 1,
        menu, menu_size, font, font_size, nbg0, nbg0_size);
}

int nexus_v1_saturn_bkr_compose_internal_load_nbg0(
    const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4],
    const uint8_t *menu, size_t menu_size, const uint8_t *font, size_t font_size,
    uint8_t *nbg0, size_t nbg0_size)
{
    return compose_device_load_nbg0(internal, cartridge, 0U, 1, 1,
        menu, menu_size, font, font_size, nbg0, nbg0_size);
}

int nexus_v1_saturn_bkr_compose_device_selection_nbg0(
    const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4], unsigned device,
    const uint8_t *menu, size_t menu_size, const uint8_t *font, size_t font_size,
    uint8_t *nbg0, size_t nbg0_size)
{
    if (device > 3U) return 0;
    return compose_device_load_nbg0(internal, cartridge, 0U,
        device == 3U ? 3 : device == 2U ? 2 : device == 0U, 0,
        menu, menu_size, font, font_size, nbg0, nbg0_size);
}

int nexus_v1_saturn_bkr_render_load_heading_nbg0(
    const uint8_t *rlowfix, size_t rlowfix_size,
    uint8_t *nbg0, size_t nbg0_size)
{
    static const uint16_t indices[6] = {161U, 0U, 125U, 83U, 26U, 76U};
    uint8_t glyphs[6][144];
    uint64_t hash = UINT64_C(14695981039346656037);
    size_t i, x, y;
    if (!rlowfix || rlowfix_size != 72332U || !nbg0 ||
        nbg0_size < 320U * 224U) return 0;
    for (i = 0; i < rlowfix_size; ++i) {
        hash ^= rlowfix[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x502ca7bf4563457b)) return 0;
    for (i = 0; i < 6U; ++i)
        if (!nexus_v1_font012_decode_glyph(rlowfix + 0x1c2cU, 0x234cU,
                1U, indices[i], glyphs[i], sizeof(glyphs[i]))) return 0;
    for (i = 0; i < 6U; ++i)
        for (y = 0; y < 12U; ++y)
            for (x = 0; x < 12U; ++x) {
                uint8_t value = (uint8_t)(3U - glyphs[i][y * 12U + x]);
                if (value) nbg0[(30U + y) * 320U + 111U + i * 12U + x] = value;
            }
    return 1;
}

static int render_slot_border_rect(unsigned origin_x, unsigned origin_y,
    unsigned height, uint8_t color_index, uint8_t *nbg0, size_t nbg0_size)
{
    size_t x, y;
    if (!nbg0 || nbg0_size < 320U * 224U || (height != 13U && height != 14U) ||
        origin_x > 320U - 108U || origin_y > 224U - height) return 0;
    for (x = origin_x; x < origin_x + 108U; ++x) {
        nbg0[origin_y * 320U + x] = color_index;
        nbg0[(origin_y + height - 1U) * 320U + x] = color_index;
    }
    for (y = origin_y; y < origin_y + height; ++y) {
        nbg0[y * 320U + origin_x] = color_index;
        nbg0[y * 320U + origin_x + 107U] = color_index;
    }
    return 1;
}

int nexus_v1_saturn_bkr_render_slot_border_at_nbg0(
    unsigned origin_x, unsigned origin_y, uint8_t color_index,
    uint8_t *nbg0, size_t nbg0_size)
{
    return render_slot_border_rect(origin_x, origin_y, 14U, color_index, nbg0, nbg0_size);
}

int nexus_v1_saturn_bkr_render_first_slot_border_nbg0(
    uint8_t color_index, uint8_t *nbg0, size_t nbg0_size)
{
    return nexus_v1_saturn_bkr_render_slot_border_at_nbg0(
        26U, 56U, color_index, nbg0, nbg0_size);
}

int nexus_v1_saturn_bkr_load_palette_clock_after_write(
    Nexus_V1_LoadPaletteClock *clock, unsigned int index)
{
    if (!clock || index >= 32U) return 0;
    clock->displayed_index = (uint8_t)index;
    clock->calls_until_write = 3U;
    return 1;
}

int nexus_v1_saturn_bkr_load_palette_clock_step(Nexus_V1_LoadPaletteClock *clock)
{
    if (!clock || clock->displayed_index >= 32U || clock->calls_until_write > 3U)
        return -1;
    /* FUN_06038e30 sets the countdown to 4, then decrements it on
     * the same active call. PALT v0 advances modulo 32 at each write. */
    if (clock->calls_until_write) {
        --clock->calls_until_write;
        return 0;
    }
    clock->displayed_index = (uint8_t)((clock->displayed_index + 1U) & 31U);
    clock->calls_until_write = 3U;
    return 1;
}

int nexus_v1_saturn_bkr_load_nbg0_palette(
    const uint8_t *menu_bpk, size_t menu_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned int animation_index,
    uint16_t *out, size_t out_count)
{
    uint16_t words[NEXUS_V1_BPK_PALT_ENTRY_COUNT];
    uint64_t hash;
    size_t i;
    if (!menu_bpk || menu_size != 89060U || !rhifix || rhifix_size != 5448U ||
        animation_index >= 32U || !out || out_count < NEXUS_V1_BPK_PALT_ENTRY_COUNT)
        return 0;
    hash = UINT64_C(14695981039346656037);
    for (i = 0; i < menu_size; ++i) {
        hash ^= menu_bpk[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x1168fc3639471580)) return 0;
    hash = UINT64_C(14695981039346656037);
    for (i = 0; i < rhifix_size; ++i) {
        hash ^= rhifix[i];
        hash *= UINT64_C(1099511628211);
    }
    /* Japanese RHIFIX.BIN PALT v0 starts at 0x1140. Retail
     * FUN_06038e30 writes its indexed word to CRAM 0x106 every four ticks. */
    if (hash != UINT64_C(0xa5df99c72356897a) ||
        nexus_v1_bpk_archive_copy_palette_words_be16(
            menu_bpk, menu_size, words, NULL) != 0) return 0;
    words[0x83U] = read_be16(rhifix + 0x1140U + animation_index * 2U);
    memcpy(out, words, sizeof(words));
    return 1;
}

int nexus_v1_saturn_bkr_compose_load_grid_nbg0(
    const Nexus_V1_SaturnBkrLoadGrid *grid, const Nexus_V1_SaturnBkrEntry *entries,
    size_t entry_count, const uint8_t *menu, size_t menu_size,
    const uint8_t *rlowfix, size_t rlowfix_size, uint8_t *nbg0, size_t nbg0_size)
{
    const size_t plane_size = 320U * 224U;
    uint8_t *scratch;
    int ok;
    unsigned selected_x, selected_y;
    if (!load_grid_valid(grid) || !entries || entry_count != grid->columns * grid->rows ||
        !nbg0 || nbg0_size < plane_size) return 0;
    scratch = calloc(plane_size, 1U);
    if (!scratch) return 0;
    ok = nexus_v1_bpk_load_panel_base(menu, menu_size, scratch, plane_size) &&
        nexus_v1_saturn_bkr_render_load_heading_nbg0(rlowfix, rlowfix_size,
                                                     scratch, plane_size);
    for (size_t i = 0; ok && i < entry_count; ++i) {
        unsigned x = grid->origin_x + (unsigned)(i % grid->columns) * grid->step_x;
        unsigned y = grid->origin_y + (unsigned)(i / grid->columns) * grid->step_y;
        ok = nexus_v1_saturn_bkr_render_slot_label_at_nbg0(&entries[i], x, y,
                                                           rlowfix, rlowfix_size, scratch, plane_size);
    }
    selected_x = grid->origin_x + (grid->selected_index % grid->columns) * grid->step_x;
    selected_y = grid->origin_y + (grid->selected_index / grid->columns) * grid->step_y;
    if (ok) ok = render_slot_border_rect(
        selected_x, selected_y, grid->step_y, 0x83U, scratch, plane_size);
    if (ok) memcpy(nbg0, scratch, plane_size);
    free(scratch);
    return ok;
}

int nexus_v1_saturn_bkr_compose_first_load_slot_nbg0(
    const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *menu_bpk, size_t menu_size,
    const uint8_t *rlowfix, size_t rlowfix_size,
    uint8_t *nbg0, size_t nbg0_size)
{
    const size_t plane_size = 320U * 224U;
    uint8_t *scratch;
    int ok;
    if (!entry || !nbg0 || nbg0_size < plane_size) return 0;
    scratch = (uint8_t *)calloc(plane_size, 1U);
    if (!scratch) return 0;
    ok = nexus_v1_bpk_load_panel_base(menu_bpk, menu_size, scratch, plane_size) &&
        nexus_v1_saturn_bkr_render_load_heading_nbg0(
            rlowfix, rlowfix_size, scratch, plane_size) &&
        nexus_v1_saturn_bkr_render_slot_label_nbg0(
            entry, rlowfix, rlowfix_size, scratch, plane_size) &&
        /* FUN_0603242c and FUN_06032162 pass 0xffffff83 to the
         * border writer. FUN_06038e30 animates CRAM word 0x83. */
        nexus_v1_saturn_bkr_render_first_slot_border_nbg0(
            0x83U, scratch, plane_size);
    if (ok) memcpy(nbg0, scratch, plane_size);
    free(scratch);
    return ok;
}

int nexus_v1_saturn_bkr_parse(
    const uint8_t *image, size_t image_size,
    Nexus_V1_SaturnBkrEntry *entries, size_t entry_capacity,
    uint8_t *payload_storage, size_t payload_capacity,
    Nexus_V1_SaturnBkrReceipt *out_receipt)
{
    Nexus_V1_SaturnBkrReceipt receipt;
    SaturnBkrEntryWork work[NEXUS_V1_SATURN_BKR_MAX_ENTRIES];
    uint8_t *claimed = NULL;
    uint32_t repeats = 0U;
    uint32_t block_bytes;
    uint32_t block_count;
    uint32_t payload_used = 0U;
    uint32_t entry_count = 0U;
    uint32_t first_block;
    int ok = 0;

    memset(&receipt, 0, sizeof(receipt));
    if (out_receipt) *out_receipt = receipt;
    if (!image || !out_receipt || image_size < 128U ||
        image_size > NEXUS_V1_SATURN_BKR_MAX_IMAGE_BYTES) return 0;
    while ((size_t)(repeats + 1U) * SATURN_BKR_MAGIC_BYTES <= image_size &&
           memcmp(image + (size_t)repeats * SATURN_BKR_MAGIC_BYTES,
                  SATURN_BKR_MAGIC, SATURN_BKR_MAGIC_BYTES) == 0) {
        ++repeats;
    }
    block_bytes = repeats * SATURN_BKR_MAGIC_BYTES;
    if ((block_bytes != 64U && block_bytes != 512U) ||
        image_size % block_bytes != 0U) return 0;
    block_count = (uint32_t)(image_size / block_bytes);
    if (block_count < 2U || (entries && entry_capacity == 0U) ||
        (payload_storage && payload_capacity < image_size)) return 0;
    claimed = (uint8_t *)calloc(block_count, 1U);
    if (!claimed) return 0;
    memset(work, 0, sizeof(work));

    for (first_block = 2U; first_block < block_count; ++first_block) {
        uint32_t payload_offset;
        uint8_t *destination;
        if (claimed[first_block]) continue;
        if (read_be32(image + first_block * block_bytes) != SATURN_BKR_SAVE_TAG)
            continue;
        if (entry_count >= NEXUS_V1_SATURN_BKR_MAX_ENTRIES ||
            (entries && entry_count >= entry_capacity) ||
            payload_used > image_size) goto done;
        payload_offset = payload_used;
        destination = payload_storage ? payload_storage + payload_used : NULL;
        if (!destination) goto done;
        if (!parse_entry(image, block_bytes, block_count, first_block,
                         claimed, (uint32_t)(image_size - payload_used),
                         &work[entry_count], destination)) goto done;
        work[entry_count].payload_offset = payload_offset;
        payload_used += work[entry_count].payload_bytes;
        ++entry_count;
    }

    if (entries) {
        uint32_t i;
        memset(entries, 0, entry_capacity * sizeof(*entries));
        for (i = 0U; i < entry_count; ++i) {
            Nexus_V1_SaturnBkrEntry *entry = &entries[i];
            memcpy(entry->name, work[i].name, sizeof(entry->name));
            memcpy(entry->comment, work[i].comment, sizeof(entry->comment));
            entry->language = work[i].language;
            entry->timestamp_minutes = work[i].timestamp;
            entry->payload_bytes = work[i].payload_bytes;
            entry->payload_offset = work[i].payload_offset;
            entry->first_block = work[i].block;
            entry->allocated_block_count = work[i].allocated_blocks;
        }
    }
    receipt.valid = 1;
    receipt.image_bytes = (uint32_t)image_size;
    receipt.block_bytes = block_bytes;
    receipt.block_count = block_count;
    receipt.entry_count = entry_count;
    receipt.payload_bytes = payload_used;
    ok = 1;

done:
    if (!ok) {
        if (payload_storage)
            memset(payload_storage, 0, image_size);
        if (entries && entry_capacity)
            memset(entries, 0, entry_capacity * sizeof(*entries));
    }
    free(claimed);
    *out_receipt = receipt;
    return ok;
}

int nexus_v1_saturn_bkr_nexus_payload_probe(
    const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size,
    Nexus_V1_SaturnBkrNexusPayloadReceipt *out_receipt)
{
    Nexus_V1_SaturnBkrNexusPayloadReceipt receipt;
    uint32_t champion_count;
    int32_t party_leader_index;
    uint32_t records_offset, records_stride = 0x0e0U;
    uint32_t declared_span, records_bytes, timeline_offset, world_bytes;
    uint32_t cursor, relative, timeline_count;
    unsigned section;

    memset(&receipt, 0, sizeof(receipt));
    if (out_receipt) *out_receipt = receipt;
    if (!entry || !payload || !out_receipt ||
        !nexus_slot_name(entry->name) ||
        entry->payload_bytes != NEXUS_V1_SATURN_BKR_NEXUS_PAYLOAD_BYTES ||
        payload_size != entry->payload_bytes ||
        /* FUN_0602250e returns failure when this header byte is nonzero. */
        payload[4] != 0U || read_be32(payload + 0x54U) != 0x10U) return 0;

    champion_count = payload[0x62U];
    party_leader_index = (int8_t)payload[0x61U];
    declared_span = read_be16(payload + 0x0aU);
    if (champion_count == 0U || champion_count > 4U ||
        party_leader_index < 0 || (uint32_t)party_leader_index >= champion_count ||
        declared_span > payload_size || declared_span < 0x120U) return 0;
    /* FUN_0602268a sums bytes from +4 through the declared span. */
    {
        uint32_t checksum = 0U;
        for (uint32_t i = 4U; i < declared_span; ++i) checksum += payload[i];
        if ((uint16_t)checksum != read_be16(payload + 2U)) return 0;
    }
    /* FUN_0602233a records the world at +0x50. FUN_0602e7b4
     * stores record and timeline offsets relative to that base. */
    if (read_be16(payload + 0x28U) != 0x50U) return 0;
    world_bytes = read_be16(payload + 0x2aU);
    if (world_bytes < 0xd0U || world_bytes > declared_span - 0x50U) return 0;
    relative = read_be32(payload + 0x58U);
    if (relative < 0xccU || relative > world_bytes) return 0;
    records_offset = 0x50U + relative;
    records_bytes = champion_count * records_stride;
    if (records_bytes > 0x50U + world_bytes - records_offset) return 0;
    relative = read_be32(payload + 0x5cU);
    if (relative > world_bytes) return 0;
    timeline_offset = 0x50U + relative;
    if (timeline_offset != records_offset + records_bytes ||
        timeline_offset > 0x50U + world_bytes ||
        4U > 0x50U + world_bytes - timeline_offset) return 0;
    timeline_count = read_be16(payload + timeline_offset);
    if (timeline_count > 64U ||
        timeline_count * 8U != 0x50U + world_bytes - timeline_offset - 4U) return 0;
    receipt.world_section.offset = 0x50U;
    receipt.world_section.bytes = world_bytes;
    cursor = 0x50U + world_bytes;
    /* The global section is followed by the eight level directory pairs.
     * The retail writer appends each present section in directory order. */
    for (section = 0U; section < 9U; ++section) {
        size_t at = 0x2cU + section * 4U;
        uint32_t offset = read_be16(payload + at);
        uint32_t bytes = read_be16(payload + at + 2U);
        Nexus_V1_SaturnBkrSection *out = section == 0U
            ? &receipt.global_section : &receipt.level_sections[section - 1U];
        if (!bytes) {
            if (offset) return 0;
            continue;
        }
        if (offset != cursor || bytes > declared_span - cursor ||
            (section == 0U && bytes != 12U)) return 0;
        out->offset = offset;
        out->bytes = bytes;
        cursor += bytes;
    }
    if (!receipt.global_section.bytes || cursor != declared_span) return 0;

    receipt.valid = 1;
    receipt.payload_bytes = (uint32_t)payload_size;
    receipt.champion_count = champion_count;
    receipt.party_leader_index = (uint32_t)party_leader_index;
    /* SH-2 disassembly maps the words at payload +0x10/+0x14 to the
     * eight-byte Continue loader tuple. Keep extraction separate from engine
     * state application while the downstream save consumers are unresolved. */
    receipt.loader_tuple.valid = 1;
    receipt.loader_tuple.level = read_be16(payload + 0x10U);
    receipt.loader_tuple.heading = read_be16(payload + 0x12U);
    receipt.loader_tuple.x = read_be16(payload + 0x14U);
    receipt.loader_tuple.y = read_be16(payload + 0x16U);
    {
        uint32_t champion;
        for (champion = 0U; champion < champion_count; ++champion) {
            uint32_t record_offset = records_offset + champion * records_stride;
            receipt.champion_face_index[champion] = payload[record_offset + 0x06U];
            receipt.champion_byte_09_runtime_35[champion] =
                payload[record_offset + 0x09U];
            receipt.champion_health_current[champion] =
                read_be_s16(payload + record_offset + 0x38U);
            receipt.champion_max_health[champion] =
                read_be_s16(payload + record_offset + 0x3AU);
            receipt.champion_stamina_current[champion] =
                read_be_s16(payload + record_offset + 0x3CU);
            receipt.champion_stamina_max[champion] =
                read_be_s16(payload + record_offset + 0x3EU);
            receipt.champion_mana_current[champion] =
                read_be_s16(payload + record_offset + 0x40U);
            receipt.champion_max_mana[champion] =
                read_be_s16(payload + record_offset + 0x42U);
        }
    }
    receipt.champion_records_offset = records_offset;
    receipt.champion_record_stride = records_stride;
    receipt.champion_records_bytes = records_bytes;
    receipt.declared_payload_span = declared_span;
    *out_receipt = receipt;
    return 1;
}

/* Backup memory answers on odd addresses only. Some emulators keep the image
 * that way, with 0xFF between the bytes. Close such an image up in place. */
static size_t close_up_image(uint8_t *image, size_t size)
{
    size_t i;
    if (size < 2U * SATURN_BKR_MAGIC_BYTES || size % 2U) return size;
    for (i = 0U; i < SATURN_BKR_MAGIC_BYTES; ++i)
        if (image[2U * i] != 0xffU || image[2U * i + 1U] != (uint8_t)SATURN_BKR_MAGIC[i]) return size;
    for (i = 0U; i < size / 2U; ++i) image[i] = image[2U * i + 1U];
    return size / 2U;
}

int nexus_v1_saturn_bkr_read_nexus_directory(
    const char *path, Nexus_V1_SaturnBkrEntry entries[4], unsigned *mask)
{
    Nexus_V1_SaturnBkrEntry parsed[NEXUS_V1_SATURN_BKR_MAX_ENTRIES];
    Nexus_V1_SaturnBkrEntry slots[4] = {{0}};
    Nexus_V1_SaturnBkrNexusPayloadReceipt payload_receipt;
    Nexus_V1_SaturnBkrReceipt card;
    FILE *file = NULL;
    uint8_t *image = NULL, *storage = NULL;
    long length;
    size_t size;
    unsigned found = 0U;
    int ok = 0;

    if (entries) memset(entries, 0, sizeof(slots));
    if (mask) *mask = 0U;
    if (!path || !*path || !entries || !mask || !(file = fopen(path, "rb")))
        goto done;
    if (fseek(file, 0L, SEEK_END) != 0 || (length = ftell(file)) <= 0 ||
        (unsigned long)length > 2UL * NEXUS_V1_SATURN_BKR_MAX_IMAGE_BYTES ||
        fseek(file, 0L, SEEK_SET) != 0) goto done;
    size = (size_t)length;
    image = malloc(size);
    storage = malloc(size);
    if (!image || !storage || fread(image, 1U, size, file) != size ||
        fgetc(file) != EOF || ferror(file)) goto done;
    size = close_up_image(image, size);
    if (!nexus_v1_saturn_bkr_parse(image, size, parsed,
            NEXUS_V1_SATURN_BKR_MAX_ENTRIES, storage, size, &card) || !card.valid)
        goto done;
    for (uint32_t i = 0U; i < card.entry_count; ++i) {
        const Nexus_V1_SaturnBkrEntry *entry = &parsed[i];
        int slot = nexus_slot_name(entry->name);
        unsigned bit;
        if (!slot) continue;
        bit = 1U << (unsigned)(slot - 1);
        if ((found & bit) || entry->payload_offset > card.payload_bytes ||
            entry->payload_bytes > card.payload_bytes - entry->payload_offset ||
            !nexus_v1_saturn_bkr_nexus_payload_probe(entry,
                storage + entry->payload_offset, entry->payload_bytes, &payload_receipt))
            goto done;
        slots[slot - 1] = *entry;
        found |= bit;
    }
    memcpy(entries, slots, sizeof(slots));
    *mask = found;
    ok = 1;
done:
    if (file) fclose(file);
    free(storage);
    free(image);
    return ok;
}

static int saturn_bkr_read_nexus_file_internal(
    const char *path,
    unsigned slot,
    uint8_t *payload_out, size_t payload_capacity,
    Nexus_V1_SaturnBkrNexusFileReceipt *out_receipt)
{
    Nexus_V1_SaturnBkrNexusFileReceipt receipt;
    Nexus_V1_SaturnBkrEntry entries[NEXUS_V1_SATURN_BKR_MAX_ENTRIES];
    FILE *file = NULL;
    uint8_t *image = NULL;
    uint8_t *payload_storage = NULL;
    long file_bytes;
    size_t image_size;
    uint32_t nexus_entry_index = 0U;
    uint32_t nexus_entry_count = 0U;
    int ok = 0;

    memset(&receipt, 0, sizeof(receipt));
    if (out_receipt) *out_receipt = receipt;
    if (!path || !path[0] || !out_receipt || slot < 1U || slot > 4U ||
        ((payload_out == NULL) != (payload_capacity == 0U)) ||
        !(file = fopen(path, "rb")))
        goto done;
    if (fseek(file, 0L, SEEK_END) != 0 ||
        (file_bytes = ftell(file)) <= 0 ||
        (unsigned long)file_bytes > 2UL * NEXUS_V1_SATURN_BKR_MAX_IMAGE_BYTES ||
        fseek(file, 0L, SEEK_SET) != 0) {
        goto done;
    }
    image_size = (size_t)file_bytes;
    image = (uint8_t *)malloc(image_size);
    payload_storage = (uint8_t *)malloc(image_size);
    if (!image || !payload_storage ||
        fread(image, 1U, image_size, file) != image_size ||
        fgetc(file) != EOF || ferror(file)) {
        goto done;
    }
    image_size = close_up_image(image, image_size);
    if (!nexus_v1_saturn_bkr_parse(
            image, image_size, entries, NEXUS_V1_SATURN_BKR_MAX_ENTRIES,
            payload_storage, image_size, &receipt.card) ||
        !receipt.card.valid) {
        goto done;
    }
    {
        uint32_t i;
        for (i = 0U; i < receipt.card.entry_count; ++i) {
            if (nexus_slot_name(entries[i].name) == (int)slot) {
                nexus_entry_index = i;
                ++nexus_entry_count;
            }
        }
    }
    if (nexus_entry_count != 1U) goto done;
    receipt.entry = entries[nexus_entry_index];
    if (receipt.entry.payload_offset > receipt.card.payload_bytes ||
        receipt.entry.payload_bytes >
            receipt.card.payload_bytes - receipt.entry.payload_offset ||
        !nexus_v1_saturn_bkr_nexus_payload_probe(
            &receipt.entry,
            payload_storage + receipt.entry.payload_offset,
            receipt.entry.payload_bytes, &receipt.nexus_payload) ||
        (payload_out && receipt.entry.payload_bytes > payload_capacity)) {
        goto done;
    }
    if (payload_out) {
        memcpy(payload_out,
               payload_storage + receipt.entry.payload_offset,
               receipt.entry.payload_bytes);
    }
    receipt.valid = 1;
    *out_receipt = receipt;
    ok = 1;

done:
    if (file) fclose(file);
    free(payload_storage);
    free(image);
    if (!ok && out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    return ok;
}

int nexus_v1_saturn_bkr_read_nexus_file(
    const char *path,
    uint8_t *payload_out, size_t payload_capacity,
    Nexus_V1_SaturnBkrNexusFileReceipt *out_receipt)
{
    if (!payload_out || !payload_capacity || !out_receipt) {
        if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
        return 0;
    }
    return saturn_bkr_read_nexus_file_internal(
        path, 1U, payload_out, payload_capacity, out_receipt);
}

int nexus_v1_saturn_bkr_read_nexus_slot(
    const char *path, unsigned slot, uint8_t *payload_out, size_t payload_capacity,
    Nexus_V1_SaturnBkrNexusFileReceipt *out_receipt)
{
    if (!payload_out || !payload_capacity || !out_receipt) {
        if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
        return 0;
    }
    return saturn_bkr_read_nexus_file_internal(
        path, slot, payload_out, payload_capacity, out_receipt);
}

int nexus_v1_saturn_bkr_probe_nexus_file(
    const char *path,
    Nexus_V1_SaturnBkrNexusFileReceipt *out_receipt)
{
    return saturn_bkr_read_nexus_file_internal(
        path, 1U, NULL, 0U, out_receipt);
}
