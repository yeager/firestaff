#include "nexus_v1_magic_surface.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    uint8_t menu[89060], pixels[NEXUS_V1_MAGIC_SURFACE_BYTES], before[sizeof(pixels)];
    FILE *f;
    unsigned selection;
    if (argc != 3 || !(f = fopen(argv[1], "rb"))) return 2;
    if (fread(menu, 1, sizeof(menu), f) != sizeof(menu) || fgetc(f) != EOF) {
        fclose(f);
        return 2;
    }
    fclose(f);
    selection = (unsigned)strtoul(argv[2], NULL, 10);
    memset(pixels, 0x5a, sizeof(pixels));
    memcpy(before, pixels, sizeof(pixels));
    /* Invalid inputs and altered retail data must leave the output intact. */
    if (nexus_v1_magic_surface_decode(NULL, sizeof(menu), 0, pixels, sizeof(pixels)) ||
        nexus_v1_magic_surface_decode(menu, sizeof(menu) - 1, 0, pixels, sizeof(pixels)) ||
        nexus_v1_magic_surface_decode(menu, sizeof(menu), 0, pixels, sizeof(pixels) - 1) ||
        nexus_v1_magic_surface_decode(menu, sizeof(menu), 0, NULL, sizeof(pixels)))
        return 3;
    menu[0] ^= 1U;
    if (nexus_v1_magic_surface_decode(menu, sizeof(menu), 0, pixels, sizeof(pixels)) ||
        memcmp(before, pixels, sizeof(pixels))) return 3;
    menu[0] ^= 1U;
    if (nexus_v1_magic_surface_decode(menu, sizeof(menu), selection, pixels, sizeof(pixels))) {
        return fwrite(pixels, 1, sizeof(pixels), stdout) == sizeof(pixels) ? 0 : 2;
    }
    if (memcmp(before, pixels, sizeof(pixels))) return 3;
    return 1;
}
