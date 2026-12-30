#include "csb_v22_scene_source.h"

#include "asset_find_by_hash.h"
#include "csb_v1_amiga_graphics_dat.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_scene_source_atari.h"

#include <stdlib.h>
#include <string.h>

enum {
    ITEMS = CSB_FMTOWNS_GRAPHICS_ITEM_COUNT,
    /* Later items hold fonts, tables and texts, not pictures. */
    PICTURES = 695,
    HEADER = 4 + ITEMS * 8,
    MAX_PIXELS = 320 * 200,
    LAYOUT_ITEM = 696
};

static void put16(uint8_t *p, unsigned value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

/* Bytes of one command and its count (IMAGE2.C F0689). */
static size_t put_command(uint8_t *out, unsigned mode, unsigned color, size_t count)
{
    if (!mode && count <= 8) {
        out[0] = (uint8_t)(((count - 1) << 4) | color);
        return 1;
    }
    if (count <= 256) {
        out[0] = (uint8_t)(0x80u | mode | color);
        out[1] = (uint8_t)(count - 1);
        return 2;
    }
    out[0] = (uint8_t)(0xc0u | mode | color);
    out[1] = (uint8_t)((count - 1) >> 8);
    out[2] = (uint8_t)(count - 1);
    return 3;
}

static size_t run_length(const uint8_t *pixels, size_t at, size_t count)
{
    size_t end = at + 1;
    while (end < count && pixels[end] == pixels[at]) ++end;
    return end - at;
}

/* Runs of one colour, and packed pairs between them. The output needs at
 * most count + 8 bytes. */
static size_t encode_picture(const uint8_t *pixels, uint16_t width, uint16_t height,
                             uint8_t *out)
{
    const size_t count = (size_t)width * height;
    size_t used = 4, at = 0;
    put16(out, width);
    put16(out + 2, height);
    while (at < count) {
        size_t length = run_length(pixels, at, count), end = at;
        if (length >= 6) {
            used += put_command(out + used, 0, pixels[at], length);
            at += length;
            continue;
        }
        while (end < count && (length = run_length(pixels, end, count)) < 6)
            end += length;
        length = end - at;
        used += put_command(out + used, 0x10u, length & 1u ? pixels[at] : 0u, length);
        at += length & 1u;
        for (; at < end; at += 2)
            out[used++] = (uint8_t)((pixels[at] << 4) | pixels[at + 1]);
    }
    return used;
}

int csb_v22_scene_container_build(CSB_V22_SceneItem item, void *context,
                                  uint8_t **output, size_t *size)
{
    uint8_t *pixels, *data;
    size_t capacity = 600000, used = HEADER;
    int found = 0;
    if (!item || !output || !size) return 0;
    pixels = malloc(MAX_PIXELS);
    data = calloc(1, capacity);
    if (!pixels || !data) goto fail;
    put16(data, CSB_FMTOWNS_GRAPHICS_CONTAINER_WORD);
    put16(data + 2, ITEMS);
    for (int i = 0; i < PICTURES; ++i) {
        uint16_t width = 0, height = 0;
        size_t length, count;
        if (!item(context, i, pixels, MAX_PIXELS, &width, &height)) continue;
        count = (size_t)width * height;
        if (!count || count > MAX_PIXELS || width > 640 || height > 400) goto fail;
        for (size_t p = 0; p < count; ++p) if (pixels[p] > 15) goto fail;
        if (used + count + 8 > capacity) {
            uint8_t *grown = realloc(data, capacity += count + 400000);
            if (!grown) goto fail;
            data = grown;
        }
        length = encode_picture(pixels, width, height, data + used);
        if (length > 0xffffu) goto fail;
        put16(data + 4 + i * 2, (unsigned)length);
        put16(data + 4 + ITEMS * 2 + i * 2, (unsigned)length);
        put16(data + 4 + ITEMS * 4 + i * 4, width);
        put16(data + 4 + ITEMS * 4 + i * 4 + 2, height);
        used += length;
        ++found;
    }
    if (!found) goto fail;
    free(pixels);
    *output = data;
    *size = used;
    return 1;
fail:
    free(pixels);
    free(data);
    return 0;
}

typedef struct Media {
    const uint8_t *bytes;
    size_t size;
} Media;

/* The Amiga A31, A33 and A35 files number their pictures as F31 does. */
static int amiga_item(void *context, int index, uint8_t *pixels, size_t capacity,
                      uint16_t *width, uint16_t *height)
{
    const Media *media = context;
    return csb_v1_amiga_graphics_decode_item(media->bytes, media->size, (uint16_t)index,
                                             pixels, capacity, width, height);
}

/* ReDMCSB DATA.C:832-845 G0021 MEDIA425, RGB4. Colors 9 and 10 belong to
 * the map's creatures (DUNVIEW.C F0093); these are the default sets. */
static const uint16_t amiga_palettes[6][16] = {
    {0x000,0x666,0x888,0x620,0x0cc,0x840,0x080,0x0c0,0xf00,0xfa0,0xc86,0xff0,0x444,0xaaa,0x00f,0xfff},
    {0x000,0x444,0x666,0x620,0x0cc,0x820,0x060,0x0a0,0xc00,0x000,0x000,0xfc0,0x222,0x888,0x00c,0xccc},
    {0x000,0x222,0x444,0x420,0x0cc,0x620,0x040,0x080,0xa00,0x000,0x000,0xfa0,0x000,0x666,0x00a,0xaaa},
    {0x000,0x000,0x222,0x200,0x0cc,0x420,0x020,0x060,0x800,0x000,0x000,0xc80,0x000,0x444,0x008,0x888},
    {0x000,0x000,0x000,0x000,0x0cc,0x200,0x000,0x040,0x600,0x000,0x000,0xa60,0x000,0x222,0x006,0x666},
    {0x000,0x000,0x000,0x000,0x0cc,0x000,0x000,0x020,0x400,0x000,0x000,0x640,0x000,0x000,0x004,0x444}
};

static int amiga_source(const Media *media, CSB_V22_SceneSource *source)
{
    CSB_V1_AmigaGraphicsItem item;
    if (!csb_v1_amiga_graphics_item(media->bytes, media->size, LAYOUT_ITEM, &item) ||
        item.compressedByteCount != item.decompressedByteCount ||
        item.compressedByteCount < 8 || (item.compressedByteCount & 1) ||
        item.dataOffset > media->size ||
        item.compressedByteCount > media->size - item.dataOffset ||
        !(source->layout = malloc(item.compressedByteCount))) return 0;
    /* C696 holds 16-bit words only. */
    for (unsigned i = 0; i < item.compressedByteCount; i += 2) {
        source->layout[i] = media->bytes[item.dataOffset + i + 1];
        source->layout[i + 1] = media->bytes[item.dataOffset + i];
    }
    source->layout_size = item.compressedByteCount;
    for (int row = 0; row < 6; ++row) for (int color = 0; color < 16; ++color)
        for (int c = 0; c < 3; ++c) {
            unsigned value = (amiga_palettes[row][color] >> (8 - 4 * c)) & 15u;
            source->palettes[row][color][c] = (uint8_t)((value * 17u) >> 2);
        }
    source->palette_count = 6;
    return csb_v22_scene_container_build(amiga_item, (void *)media,
                                         &source->graphics, &source->graphics_size);
}

void csb_v22_scene_source_free(CSB_V22_SceneSource *source)
{
    if (!source) return;
    free(source->graphics);
    free(source->layout);
    free(source);
}

int csb_v22_scene_source_prepare(CSB_V1_BootProfile *profile)
{
    CSB_V22_SceneSource *source;
    Media media;
    uint8_t *owned = NULL;
    int ok;
    if (!profile || !csb_v22_scene_variant_supported((int)profile->variant_id)) return 0;
    if (csb_v22_scene_variant_fmtowns((int)profile->variant_id))
        return profile->fmtowns_graphics_bytes != NULL;
    if (profile->scene_source) return profile->scene_source->graphics != NULL;
    media.bytes = profile->media_graphics_bytes;
    media.size = profile->media_graphics_size;
    if (!media.bytes || !media.size) {
        if (!asset_read_path_alloc(profile->graphics_path, &owned, &media.size) ||
            !owned || !media.size) {
            free(owned);
            return 0;
        }
        media.bytes = owned;
    }
    source = calloc(1, sizeof(*source));
    ok = source && (csb_v22_scene_variant_amiga((int)profile->variant_id)
        ? amiga_source(&media, source)
        : csb_v22_scene_source_atari(media.bytes, media.size, source));
    free(owned);
    if (!ok && source) {
        /* Keep an empty source so that unusable files are read only once. */
        free(source->graphics);
        free(source->layout);
        memset(source, 0, sizeof(*source));
    }
    profile->scene_source = source;
    return ok;
}

const uint8_t *csb_v22_scene_graphics(const CSB_V1_BootProfile *profile, size_t *size)
{
    const uint8_t *bytes = NULL;
    size_t count = 0;
    if (profile && profile->fmtowns_graphics_bytes) {
        bytes = profile->fmtowns_graphics_bytes;
        count = profile->fmtowns_graphics_size;
    } else if (profile && profile->scene_source) {
        bytes = profile->scene_source->graphics;
        count = profile->scene_source->graphics_size;
    } else if (profile) {
        bytes = profile->media_graphics_bytes;
        count = profile->media_graphics_size;
    }
    if (size) *size = count;
    return bytes;
}

const uint8_t *csb_v22_scene_layout(const CSB_V1_BootProfile *profile)
{
    if (!profile) return NULL;
    if (profile->fmtowns_layout696_bytes) return profile->fmtowns_layout696_bytes;
    return profile->scene_source ? profile->scene_source->layout : NULL;
}

size_t csb_v22_scene_layout_size(const CSB_V1_BootProfile *profile)
{
    if (!profile) return 0;
    if (profile->fmtowns_layout696_bytes) return profile->fmtowns_layout696_size;
    return profile->scene_source ? profile->scene_source->layout_size : 0;
}

int csb_v22_scene_base_palette_rgb6(const CSB_V1_BootProfile *profile, int light,
                                    uint8_t palette_rgb6[256][3])
{
    if (!profile || !palette_rgb6 || light < 0) return 0;
    if (profile->fmtowns_executable_bytes)
        return csb_v22_fmtowns_base_palette_rgb6(profile->fmtowns_executable_bytes,
            profile->fmtowns_executable_size, light, palette_rgb6);
    if (!profile->scene_source || light >= profile->scene_source->palette_count) return 0;
    memset(palette_rgb6, 0, 256 * 3);
    memcpy(palette_rgb6, profile->scene_source->palettes[light], 16 * 3);
    return 1;
}
