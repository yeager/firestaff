#include "nexus_v1_title_nbg0_source.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "check failed at line %d\n", __LINE__); return 1; \
} } while (0)

int main(int argc, char **argv)
{
    static uint8_t vram[0x80000];
    uint8_t *source;
    FILE *file;
    const char *path = getenv("FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN");
    size_t size = 112216U;
    (void)argv;
    memset(vram, 0x5a, sizeof(vram));
    CHECK(!nexus_v1_title_nbg0_copy_source(NULL, size, vram, sizeof(vram)));
    CHECK(vram[0xd404] == 0x5a);
    if (argc < 2) return 0;
    if (!path || !*path) return 77;
    file = fopen(path, "rb");
    CHECK(file);
    source = malloc(size + 1U);
    CHECK(source);
    CHECK(fread(source, 1, size + 1U, file) == size);
    fclose(file);
    CHECK(!nexus_v1_title_nbg0_copy_source(source, size, vram, sizeof(vram) - 1U));
    CHECK(vram[0xd404] == 0x5a);
    CHECK(nexus_v1_title_nbg0_copy_source(source, size, vram, sizeof(vram)));
    CHECK(memcmp(vram + 0xd404U, source + 0xb8a2U, 921U) == 0);
    CHECK(vram[0xd403] == 0x5a && vram[0xd404U + 921U] == 0x5a);
    source[0] ^= 1U;
    CHECK(!nexus_v1_title_nbg0_copy_source(source, size, vram, sizeof(vram)));
    free(source);
    return 0;
}
