#include "nexus_v1_magic_composer.h"
#include "nexus_v1_magic_row.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Test-only adapter for source-bound cost updates. */
static int apply_probe(int argc, char **argv)
{
    Nexus_V1_MagicComposer composer;
    unsigned char bytes[5], saved[5], *dm;
    uint8_t *saved_ptr = NULL;
    FILE *file;
    long size;
    int32_t mana, cost = -1;
    uint32_t attributes;
    int result;
    if ((argc != 10 && argc != 11) || strlen(argv[3]) != 10) return 2;
    if (argc == 11) {
        if (strcmp(argv[1], "--select") != 0 || strlen(argv[10]) != 10) return 2;
        for (size_t i = 0; i < sizeof(saved); ++i) {
            unsigned value;
            if (sscanf(argv[10] + i * 2, "%2x", &value) != 1) return 2;
            saved[i] = (unsigned char)value;
        }
        saved_ptr = saved;
    }
    for (size_t i = 0; i < sizeof(bytes); ++i) {
        unsigned value;
        if (sscanf(argv[3] + i * 2, "%2x", &value) != 1) return 2;
        bytes[i] = (unsigned char)value;
    }
    file = fopen(argv[2], "rb");
    if (!file) return 2;
    if (fseek(file, 0, SEEK_END) || (size = ftell(file)) < 0 ||
        fseek(file, 0, SEEK_SET)) { fclose(file); return 2; }
    dm = malloc((size_t)size);
    if (!dm) { fclose(file); return 2; }
    if (fread(dm, 1, (size_t)size, file) != (size_t)size) {
        free(dm); fclose(file); return 2;
    }
    fclose(file);
    composer.cursor = bytes[0];
    memcpy(composer.actions, bytes + 1, 4);
    mana = (int32_t)strtol(argv[8], NULL, 10);
    attributes = (uint32_t)strtoul(argv[9], NULL, 10);
    if (strcmp(argv[1], "--select") == 0 &&
        (argv[4][0] == 'p' || argv[4][0] == 'd')) {
        Nexus_V1_MagicRingInput input = {0};
        unsigned selection = 255;
        if (argv[4][0] == 'p') {
            input.kind = NEXUS_MAGIC_RING_POINTER;
            if (sscanf(argv[4], "p:%d:%d", &input.x, &input.y) != 2) {
                free(dm); return 2;
            }
        } else {
            input.kind = NEXUS_MAGIC_RING_DIRECTION;
            if (sscanf(argv[4], "d:%u", &input.directions) != 1) {
                free(dm); return 2;
            }
        }
        result = nexus_v1_magic_composer_input(&composer, &input, &selection,
            saved_ptr, dm, (size_t)size, (uint16_t)strtoul(argv[5], NULL, 10),
            (uint16_t)strtoul(argv[6], NULL, 10), atoi(argv[7]), &mana,
            &attributes, &cost);
    } else if (strcmp(argv[1], "--select") == 0) {
        result = nexus_v1_magic_composer_select(&composer,
            (unsigned)strtoul(argv[4], NULL, 10), saved_ptr, dm, (size_t)size,
            (uint16_t)strtoul(argv[5], NULL, 10),
            (uint16_t)strtoul(argv[6], NULL, 10), atoi(argv[7]), &mana,
            &attributes, &cost);
    } else if (strcmp(argv[1], "--undo") == 0) {
        result = nexus_v1_magic_composer_undo(&composer, dm, (size_t)size,
            (uint16_t)strtoul(argv[5], NULL, 10),
            (uint16_t)strtoul(argv[6], NULL, 10), atoi(argv[7]), &mana,
            &attributes, &cost);
    } else {
        result = nexus_v1_magic_composer_apply(&composer,
            (unsigned)strtoul(argv[4], NULL, 10), dm, (size_t)size,
            (uint16_t)strtoul(argv[5], NULL, 10),
            (uint16_t)strtoul(argv[6], NULL, 10), atoi(argv[7]), &mana,
            &attributes, &cost);
    }
    free(dm);
    printf("%d %02x", result, composer.cursor);
    for (size_t i = 0; i < 4; ++i) printf("%02x", composer.actions[i]);
    printf(" %ld %lu %ld", (long)mana, (unsigned long)attributes, (long)cost);
    if (saved_ptr) {
        putchar(' ');
        for (size_t i = 0; i < sizeof(saved); ++i) printf("%02x", saved[i]);
    }
    putchar('\n');
    return 0;
}

int main(int argc, char **argv)
{
    Nexus_V1_MagicComposer composer;
    unsigned char bytes[5];
    char *end;
    unsigned long action, applied;
    int result;
    if ((argc == 6 && strcmp(argv[1], "--row") == 0) ||
        (argc == 4 && strcmp(argv[1], "--row-submit") == 0)) {
        uint8_t row[0x131], *dm = NULL;
        unsigned selection = 255;
        int32_t cost = -1;
        Nexus_V1_SaturnEventQueue queue = {0};
        if (fread(row, 1, sizeof(row), stdin) != sizeof(row)) return 2;
        if (strcmp(argv[1], "--row-submit") == 0) {
            result = nexus_v1_magic_composer_row_submit(row, sizeof(row), &queue,
                (uint16_t)strtoul(argv[2], NULL, 0), (uint16_t)strtoul(argv[3], NULL, 0));
        } else {
            FILE *source = fopen(argv[2], "rb");
            long size;
            if (!source || fseek(source, 0, SEEK_END) || (size = ftell(source)) < 0 ||
                fseek(source, 0, SEEK_SET)) {
                if (source) fclose(source);
                return 2;
            }
            dm = malloc((size_t)size);
            if (!dm || fread(dm, 1, (size_t)size, source) != (size_t)size) {
                free(dm); fclose(source); return 2;
            }
            fclose(source);
            uint16_t mode = (uint16_t)strtoul(argv[4], NULL, 0);
            int bypass = atoi(argv[5]);
            if (argv[3][0] == 's') {
                selection = (unsigned)strtoul(argv[3] + 2, NULL, 10);
                result = nexus_v1_magic_composer_row_select(row, sizeof(row), selection,
                    dm, (size_t)size, mode, bypass, &cost);
            } else {
                Nexus_V1_MagicRingInput input = {0};
                if (argv[3][0] == 'p') {
                    input.kind = NEXUS_MAGIC_RING_POINTER;
                    if (sscanf(argv[3], "p:%d:%d", &input.x, &input.y) != 2) {
                        free(dm); return 2;
                    }
                } else {
                    input.kind = NEXUS_MAGIC_RING_DIRECTION;
                    if (sscanf(argv[3], "d:%u", &input.directions) != 1) {
                        free(dm); return 2;
                    }
                }
                result = nexus_v1_magic_composer_row_input(row, sizeof(row), &input,
                    &selection, dm, (size_t)size, mode, bypass, &cost);
            }
            free(dm);
        }
        printf("%d %u %ld %u %ld ", result, selection, (long)cost,
            queue.count, queue.count ? (long)queue.records[0].id : 0L);
        for (size_t i = 0; i < sizeof(row); ++i) printf("%02x", row[i]);
        putchar('\n');
        return 0;
    }
    if (argc == 3 && strcmp(argv[1], "--direction") == 0) {
        unsigned selection = 255;
        result = nexus_v1_magic_direction_selection(
            (unsigned)strtoul(argv[2], NULL, 10), &selection);
        printf("%d %u\n", result, selection);
        return 0;
    }
    if (argc > 1 && (strcmp(argv[1], "--apply") == 0 || strcmp(argv[1], "--undo") == 0 || strcmp(argv[1], "--select") == 0)) return apply_probe(argc, argv);
    if (argc != 4 || strlen(argv[1]) != 10) return 2;
    for (size_t i = 0; i < sizeof(bytes); ++i) {
        unsigned value;
        if (sscanf(argv[1] + i * 2, "%2x", &value) != 1) return 2;
        bytes[i] = (unsigned char)value;
    }
    action = strtoul(argv[2], &end, 10);
    if (*end || action > 255) return 2;
    applied = strtoul(argv[3], &end, 10);
    if (*end || applied > 1) return 2;
    composer.cursor = bytes[0];
    memcpy(composer.actions, bytes + 1, 4);
    result = nexus_v1_magic_composer_append(&composer, (unsigned)action, (int)applied);
    printf("%d %02x", result, composer.cursor);
    for (size_t i = 0; i < 4; ++i) printf("%02x", composer.actions[i]);
    putchar('\n');
    return 0;
}
