/* Make a private F31E/J save for a controlled Tsugaru comparison.
 * The original MINI is read only. The output is a new file.
 * ReDMCSB CEDTINCD.C F7051:266-294 reads the first three save parts.
 * CEDTINC6.C F7055:42-76, F7057:78-96, F7058:98-124 and
 * F7061:201-228/F7062:230-277 decode and reseal their checksums. */
#include "redmcsb_f7055_saveutil_pc34_compat.h"
#include "redmcsb_f7061_save_header_pc34_compat.h"
#include "redmcsb_f7062_save_header_pc34_compat.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum {
    MAX_MINI_BYTES = 43208, HEADER_BYTES = 512, GLOBAL_BYTES = 128,
    GROUP_BYTES = 16, GROUP_COUNT = 60, PARTY_BYTES = 1404,
    GLOBAL_OFFSET = HEADER_BYTES, GROUP_OFFSET = GLOBAL_OFFSET + GLOBAL_BYTES,
    PARTY_OFFSET = GROUP_OFFSET + GROUP_BYTES * GROUP_COUNT
};

static unsigned read_word(const uint8_t *p)
{
    return p[0] | (unsigned)p[1] << 8;
}

static void write_word(uint8_t *p, unsigned value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

static uint32_t fingerprint(const uint8_t *p, size_t size)
{
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < size; ++i) hash = (hash ^ p[i]) * 16777619u;
    return hash;
}

static int edit_part(uint8_t *part, size_t size, uint8_t *header, int index,
                     int operation, int japanese, int scene)
{
    uint16_t key = (uint16_t)read_word(header + 0x138 + 2*index);
    uint16_t sum = (uint16_t)read_word(header + 0x158 + 2*index);
    if (!redmcsb_f7057_read_save_part_with_checksum_pc34(part, size, key, sum))
        return 0;
    if (operation == 0) {
        if (read_word(part+12) != 22 || read_word(part+14) != 18 ||
            read_word(part+16) != 2 || read_word(part+18) != 4 ||
            read_word(part+30) != 8 || read_word(part+46) != GROUP_COUNT)
            return 0;
        /* Face C24 on map 9, C01 on map 5, or the front down stair
         * on map 0 in the original MINI. */
        write_word(part+12, scene == 2 ? 12 : scene == 1 ? 10 : japanese ? 3 : 6);
        write_word(part+14, scene == 2 ? 1 : scene == 1 ? 15 : japanese ? 18 : 19);
        write_word(part+16, scene ? 2 : japanese ? 1 : 0);
        write_word(part+18, scene == 2 ? 0 : scene == 1 ? 5 : 9);
        write_word(part+30, 0);
    } else if (operation == 1) {
        /* The original active groups belong to map 4. */
        for (int i = 0; i < GROUP_COUNT; ++i)
            write_word(part + i*GROUP_BYTES, 0xffffu);
    } else {
        /* F0337 selects the brightest palette at magical light 99. */
        write_word(part + 4*319, 99);
    }
    if (!redmcsb_f7058_write_save_part_with_checksum_pc34(part, size, key, &sum))
        return 0;
    (void)redmcsb_f7055_saveutil_get_checksum_and_obfuscate_pc34(part, size, key);
    write_word(header + 0x158 + 2*index, sum);
    return 1;
}

static int verify_fixture(const uint8_t *mini, int japanese, int scene)
{
    uint8_t header[HEADER_BYTES], part[PARTY_BYTES];
    const size_t offsets[3] = {GLOBAL_OFFSET, GROUP_OFFSET, PARTY_OFFSET};
    const size_t sizes[3] = {GLOBAL_BYTES, GROUP_BYTES*GROUP_COUNT, PARTY_BYTES};
    memcpy(header, mini, sizeof(header));
    if (!redmcsb_f7061_is_read_save_header_successful_pc34(header, sizeof(header), 29))
        return 0;
    for (int i = 0; i < 3; ++i) {
        memcpy(part, mini + offsets[i], sizes[i]);
        if (!redmcsb_f7057_read_save_part_with_checksum_pc34(
                part, sizes[i], (uint16_t)read_word(header + 0x138 + 2*i),
                (uint16_t)read_word(header + 0x158 + 2*i))) return 0;
        if (i == 0 && (read_word(part+12) != (scene == 2 ? 12u : scene == 1 ? 10u : japanese ? 3u : 6u) ||
                       read_word(part+14) != (scene == 2 ? 1u : scene == 1 ? 15u : japanese ? 18u : 19u) ||
                       read_word(part+16) != (scene ? 2u : japanese ? 1u : 0u) ||
                       read_word(part+18) != (scene == 2 ? 0u : scene == 1 ? 5u : 9u) ||
                       read_word(part+30) != 0)) return 0;
        if (i == 1) for (int j = 0; j < GROUP_COUNT; ++j)
            if (read_word(part + j*GROUP_BYTES) != 0xffffu) return 0;
        if (i == 2 && read_word(part + 4*319) != 99) return 0;
    }
    return 1;
}

int main(int argc, char **argv)
{
    uint8_t mini[MAX_MINI_BYTES], header[HEADER_BYTES], encoded[HEADER_BYTES];
    uint16_t random_words[REDMCSB_F7062_RANDOM_WORDS];
    int scene = argc > 1 && (!strcmp(argv[1], "--slime") ||
                              !strcmp(argv[1], "--check-slime")) ? 1 :
                argc > 1 && (!strcmp(argv[1], "--stair") ||
                              !strcmp(argv[1], "--check-stair")) ? 2 : 0;
    int check_only = argc > 1 && (!strcmp(argv[1], "--check") ||
                                  !strcmp(argv[1], "--check-slime") ||
                                  !strcmp(argv[1], "--check-stair"));
    if (argc != (scene && !check_only ? 4 : 3)) {
        fprintf(stderr, "Usage: %s [--slime|--stair] MINI.DAT new-save | "
                        "--check[-slime|-stair] MINI.DAT\n", argv[0]);
        return 1;
    }
    const char *input = check_only || scene ? argv[2] : argv[1];
    FILE *file = fopen(input, "rb");
    if (!file) return check_only ? 77 : 1;
    size_t size = fread(mini, 1, sizeof(mini), file);
    uint32_t hash = fingerprint(mini, size);
    int japanese = size == 43208 && hash == 0x284799d1u;
    int valid = fgetc(file) == EOF && (japanese || (size == 42776 && hash == 0x494999c9u));
    fclose(file);
    if (!valid) {
        fprintf(stderr, "Expected the original F31E or F31J MINI.DAT\n");
        return 1;
    }
    memcpy(header, mini, sizeof(header));
    if (!redmcsb_f7061_is_read_save_header_successful_pc34(header, sizeof(header), 29) ||
        !edit_part(mini+GLOBAL_OFFSET, GLOBAL_BYTES, header, 0, 0, japanese, scene) ||
        !edit_part(mini+GROUP_OFFSET, GROUP_BYTES*GROUP_COUNT, header, 1, 1, japanese, scene) ||
        !edit_part(mini+PARTY_OFFSET, PARTY_BYTES, header, 2, 2, japanese, scene)) return 1;
    /* Deterministic noise is sufficient for a test-only save header. */
    for (unsigned i = 0; i < REDMCSB_F7062_RANDOM_WORDS; ++i)
        random_words[i] = (uint16_t)(0x1357u + 7919u*i);
    if (!redmcsb_f7062_prepare_obfuscated_save_header_pc34(
            header, sizeof(header), 29, random_words,
            REDMCSB_F7062_RANDOM_WORDS, encoded, sizeof(encoded))) return 1;
    memcpy(mini, encoded, sizeof(encoded));
    if (!verify_fixture(mini, japanese, scene)) return 1;
    if (check_only) return 0;
    file = fopen(argv[scene ? 3 : 2], "wbx");
    if (!file) return 1;
    valid = fwrite(mini, 1, size, file) == size;
    if (fclose(file)) valid = 0;
    return valid ? 0 : 1;
}
