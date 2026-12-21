#include "dm1_v1_amiga_entrance_f0441.h"
#include "dm1_v1_amiga_graphics_dat.h"
#include "firestaff_amiga_adf.h"
#include "firestaff_zip_extract.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t *graphics;
    size_t graphics_bytes;
    uint8_t *swsh;
    size_t swsh_bytes;
} SelectedMedia;

static int selected_adf_member(const char *name, const uint8_t *bytes,
                               size_t byte_count, void *user_data) {
    SelectedMedia *media = (SelectedMedia *)user_data;
    uint8_t **destination = NULL;
    size_t *destination_bytes = NULL;
    if (!name || !bytes || !media) return -1;
    if (strcmp(name, "graphics.dat") == 0 || strcmp(name, "Graphics.DAT") == 0) {
        destination = &media->graphics;
        destination_bytes = &media->graphics_bytes;
    } else if (strcmp(name, "swoosh") == 0) {
        destination = &media->swsh;
        destination_bytes = &media->swsh_bytes;
    }
    if (!destination) return 0;
    *destination = (uint8_t *)malloc(byte_count);
    if (!*destination) return -1;
    memcpy(*destination, bytes, byte_count);
    *destination_bytes = byte_count;
    return 0;
}

static unsigned read_be16(const uint8_t *p)
{
    return ((unsigned)p[0] << 8) | p[1];
}

/* Verify the A36 MEDIA720 bitmap dimensions and original C696 anchors. */
static int check_a36_ceiling_media(void)
{
    static const unsigned dimensions[6][2] = {
        {70, 5}, {90, 5}, {52, 9}, {140, 9}, {16, 4}, {170, 4}
    };
    static const unsigned types[3] = {11, 15, 12};
    static const unsigned tops[3] = {19, 8, 0};
    const char *archive = getenv("FIRESTAFF_DM1_AMIGA_V36_ARCHIVE");
    char default_archive[1024];
    uint8_t *adf = NULL, layout[16384];
    size_t adf_bytes = 0u, layout_size = 0u;
    SelectedMedia media = {0};
    DM1_V1_AmigaGraphicsReceipt receipt;
    FILE *file;
    int result = -1;
    if (!archive || !archive[0]) {
        const char *home = getenv("HOME");
        if (!home || !home[0]) return 0;
        if (snprintf(default_archive, sizeof(default_archive),
                     "%s/.firestaff/data/dm1/Dungeon-Master_Amiga_36.zip",
                     home) >= (int)sizeof(default_archive)) return -1;
        archive = default_archive;
    }
    file = fopen(archive, "rb");
    if (!file) {
        puts("SKIP: authentic DM1 Amiga 3.6 archive is not staged");
        return 0;
    }
    fclose(file);
    if (firestaff_zip_extract_by_suffix(archive, "Dungeon Master Amiga 3.6.adf",
                                       &adf, &adf_bytes) != 0 ||
        firestaff_amiga_adf_visit_ofs_files(adf, adf_bytes,
                                            selected_adf_member, &media) < 0 ||
        !media.graphics ||
        dm1_v1_amiga_graphics_receipt(media.graphics, media.graphics_bytes,
                                      &receipt) != 0 ||
        receipt.version != DM1_AMIGA_VER_3_6 ||
        !dm1_v1_amiga36_graphic_read_raw(media.graphics, media.graphics_bytes,
                                        696, layout, sizeof(layout), &layout_size))
        goto done;
    {
        unsigned count = read_be16(media.graphics + 2);
        unsigned ranges, found = 0;
        size_t pos;
        if (count < 697 || 4u + (size_t)count * 8u > media.graphics_bytes ||
            layout_size < 4u) goto done;
        for (unsigned i = 0; i < 6; ++i) {
            const uint8_t *dim = media.graphics + 4u + 4u * count + 4u * (64u + i);
            if (read_be16(dim) != dimensions[i][0] ||
                read_be16(dim + 2) != dimensions[i][1]) goto done;
        }
        ranges = read_be16(layout + 2);
        pos = 4u + (size_t)ranges * 4u;
        if (pos > layout_size) goto done;
        for (unsigned r = 0; r < ranges; ++r) {
            unsigned first = read_be16(layout + 4u + 4u * r);
            unsigned last = read_be16(layout + 6u + 4u * r);
            if (last < first) goto done;
            for (unsigned zone = first; zone <= last; ++zone) {
                if (pos > layout_size || layout_size - pos < 8u) goto done;
                if (zone >= 864u && zone <= 872u) {
                    unsigned index = zone - 864u;
                    const uint8_t *record = layout + pos;
                    if (read_be16(record) != types[index % 3u] ||
                        read_be16(record + 2) != 4u ||
                        read_be16(record + 4) != 0u ||
                        read_be16(record + 6) != tops[index / 3u]) goto done;
                    ++found;
                }
                pos += 8u;
            }
        }
        if (found != 9u) goto done;
    }
    puts("ok: A36 original C064-C069 dimensions and C864-C872 anchors");
    result = 1;
done:
    if (result < 0) fprintf(stderr, "FAIL: A36 original F0112 material mismatch\n");
    free(media.graphics);
    free(media.swsh);
    free(adf);
    return result;
}

int main(void) {
    const char *archive = getenv("FIRESTAFF_DM1_AMIGA_V20_ARCHIVE");
    uint8_t *inner_zip = NULL;
    uint8_t *adf = NULL;
    uint8_t *mutated = NULL;
    size_t inner_zip_bytes = 0u;
    size_t adf_bytes = 0u;
    SelectedMedia media;
    DM1_V1_AmigaEntranceF0441Receipt receipt;
    FILE *archive_file;
    int result = 1;

    if (!archive || !archive[0]) {
        archive = getenv("HOME");
        if (archive && archive[0]) {
            static char default_archive[1024];
            (void)snprintf(default_archive, sizeof(default_archive),
                           "%s/.firestaff/data/dm1/"
                           "Dungeon-Master_Amiga_EN_Version-20.zip",
                           archive);
            archive = default_archive;
        }
    }
    int a36_result = check_a36_ceiling_media();
    if (a36_result < 0) return 1;
    archive_file = archive && archive[0] ? fopen(archive, "rb") : NULL;
    if (!archive_file) {
        puts("SKIP: authentic DM1 Amiga v2.0 archive is not staged");
        return a36_result > 0 ? 0 : 77;
    }
    fclose(archive_file);
    memset(&media, 0, sizeof(media));
    memset(&receipt, 0, sizeof(receipt));
    if (firestaff_zip_extract_by_suffix(
            archive, "Dungeon Master v2.0 (1988)(FTL).zip",
            &inner_zip, &inner_zip_bytes) != 0 ||
        firestaff_zip_extract_memory_by_suffix(
            inner_zip, inner_zip_bytes,
            "Dungeon Master v2.0 (1988)(FTL).adf", &adf,
            &adf_bytes) != 0 ||
        firestaff_amiga_adf_visit_ofs_files(adf, adf_bytes,
                                            selected_adf_member,
                                            &media) < 0 ||
        !media.graphics || !media.swsh) {
        fprintf(stderr, "FAIL: could not read authentic selected A20 ADF\n");
        goto cleanup;
    }
    if (!dm1_v1_amiga_entrance_f0441_receipt(
            media.graphics, media.graphics_bytes, media.swsh,
            media.swsh_bytes, &receipt)) {
        fprintf(stderr, "FAIL: authentic A20 F0441 receipt rejected\n");
        goto cleanup;
    }
    if (strcmp(receipt.graphics_md5,
               "6a2f135b53c2220f0251fa103e2a6e7e") != 0 ||
        strcmp(receipt.executable_md5,
               "a0ffbcc7ae8cecac03128ddb32887ef4") != 0 ||
        receipt.screen_width != 320u || receipt.screen_height != 200u ||
        receipt.left_door_width != 128u ||
        receipt.left_door_height != 161u ||
        receipt.right_door_width != 128u ||
        receipt.right_door_height != 161u ||
        receipt.screen_nonzero_pixels == 0u ||
        receipt.left_door_nonzero_pixels == 0u ||
        receipt.right_door_nonzero_pixels == 0u ||
        receipt.door_frame_count != 8u || receipt.opening_steps != 31u ||
        receipt.switch_delay_ticks != 20u || !receipt.mouse_input_only ||
        receipt.entrance_palette_rgb4[5] != 0x0c0u ||
        receipt.entrance_palette_rgb4[15] != 0xfffu) {
        fprintf(stderr, "FAIL: A20 entrance receipt facts mismatch\n");
        goto cleanup;
    }
    mutated = (uint8_t *)malloc(media.graphics_bytes);
    if (!mutated) {
        fprintf(stderr, "FAIL: allocate mutation buffer\n");
        goto cleanup;
    }
    memcpy(mutated, media.graphics, media.graphics_bytes);
    mutated[media.graphics_bytes - 1u] ^= 1u;
    if (dm1_v1_amiga_entrance_f0441_receipt(
            mutated, media.graphics_bytes, media.swsh, media.swsh_bytes,
            &receipt)) {
        fprintf(stderr, "FAIL: accepted modified A20 GRAPHICS.DAT\n");
        goto cleanup;
    }
    puts("ok: A20 F0441 receipt authenticates selected C002/C003/C004 media and input/palette facts");
    result = 0;

cleanup:
    free(mutated);
    free(media.graphics);
    free(media.swsh);
    free(adf);
    free(inner_zip);
    return result;
}
