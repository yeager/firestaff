#ifndef DM2_V1_MEGACD_MEDIA_TEST_UTILS_H
#define DM2_V1_MEGACD_MEDIA_TEST_UTILS_H

#include "firestaff_fmtowns_disc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Load a named Mega CD JP file from the user's retail Track 1 ISO. Keep the
 * old extracted-file path as a fallback for existing local test setups. */
static uint8_t *dm2_test_megacd_read_file(const char *home, const char *name,
                                          size_t *out_size) {
    char path[1024];
    FILE *file;
    uint8_t *image = NULL;
    uint8_t *data = NULL;
    size_t image_size = 0;
    long file_size;

    if (!home || !name || !out_size) return NULL;
    *out_size = 0;
    if (snprintf(path, sizeof(path),
            "%s/.firestaff/data/dm2/megacd/disc/"
            "Dungeon Master II - Skullkeep (Japan) (Track 1).bin", home) <
        (int)sizeof(path)) {
        file = fopen(path, "rb");
        if (file) {
            if (fseek(file, 0, SEEK_END) == 0 &&
                (file_size = ftell(file)) > 0 &&
                fseek(file, 0, SEEK_SET) == 0) {
                image = (uint8_t *)malloc((size_t)file_size);
                if (image && fread(image, 1, (size_t)file_size, file) ==
                                 (size_t)file_size) {
                    FmtownsDiscProbeResult disc;
                    FmtownsIsoEntry entry_copy;
                    const FmtownsIsoEntry *entry;
                    image_size = (size_t)file_size;
                    if (fmtowns_disc_probe(image, image_size,
                            FMTOWNS_SECTOR_2352, &disc) == 0 &&
                        (entry = fmtowns_disc_find(&disc, name)) != NULL) {
                        entry_copy = *entry;
                        (void)fmtowns_disc_extract_alloc(image, image_size,
                            FMTOWNS_SECTOR_2352, &entry_copy,
                            &data, out_size);
                    }
                }
            }
            free(image);
            fclose(file);
        }
    }
    if (data) return data;

    if (snprintf(path, sizeof(path),
            "%s/.firestaff/data/dm2-extras/mega-cd-jp-extracted/%s",
            home, name) >= (int)sizeof(path)) return NULL;
    file = fopen(path, "rb");
    if (!file) return NULL;
    if (fseek(file, 0, SEEK_END) != 0 || (file_size = ftell(file)) <= 0 ||
        fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    data = (uint8_t *)malloc((size_t)file_size);
    if (!data || fread(data, 1, (size_t)file_size, file) !=
                     (size_t)file_size) {
        free(data);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *out_size = (size_t)file_size;
    return data;
}

#endif
