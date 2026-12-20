#include "csb_v1_atari_st_swoosh.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "CSB ST21 swoosh check failed at line %d: %s\n", \
                __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static uint32_t hash_bytes(const uint8_t *bytes, size_t count)
{
    uint32_t hash = 2166136261u;
    size_t i;
    for (i = 0; i < count; ++i) hash = (hash ^ bytes[i]) * 16777619u;
    return hash;
}

int main(void)
{
    const char *path = getenv("FIRESTAFF_CSB_ST21_SWOOSH");
    uint8_t source[CSB_ST_SWOOSH_BYTES], pixels[CSB_ST_SWOOSH_PIXELS];
    size_t cursor = 0;
    int index;
    uint16_t value;
    CHECK(!csb_st_swoosh_decode(NULL, 0, pixels, sizeof(pixels)));
    memset(source, 0, sizeof(source));
    CHECK(!csb_st_swoosh_decode(source, sizeof(source), pixels, sizeof(pixels)));
    if (!path) {
        puts("CSB ST21 swoosh original-media check skipped");
        return 77;
    }
    {
        FILE *file = fopen(path, "rb");
        CHECK(file);
        CHECK(fread(source, 1, sizeof(source), file) == sizeof(source));
        CHECK(fgetc(file) == EOF);
        fclose(file);
    }
    CHECK(!csb_st_swoosh_decode(source, sizeof(source), pixels, sizeof(pixels) - 1));
    CHECK(csb_st_swoosh_decode(source, sizeof(source), pixels, sizeof(pixels)));
    CHECK(hash_bytes(pixels, sizeof(pixels)) == 0xb197c4d4u);
    CHECK(csb_st_swoosh_event(source, sizeof(source), &cursor, &index, &value));
    CHECK(index == 1 && value == 0x777);
    CHECK(csb_st_swoosh_event(source, sizeof(source), &cursor, &index, &value));
    CHECK(index == -1 && value == 2);
    {
        uint16_t palette[16] = {0};
        size_t events = 2;
        unsigned waits = 2;
        palette[1] = 0x777;
        while (csb_st_swoosh_event(source, sizeof(source), &cursor, &index, &value)) {
            if (index >= 0) palette[index] = value;
            else waits += value;
            ++events;
        }
        CHECK(events == 26);
        CHECK(waits == 30);
        CHECK(palette[0] == 0 && palette[1] == 0x777);
        CHECK(palette[8] == 0 && palette[10] == 0x555);
        CHECK(palette[13] == 0x222 && palette[14] == 0x770 && palette[15] == 0x770);
    }
    puts("CSB ST21 swoosh original-media check passed");
    return 0;
}
