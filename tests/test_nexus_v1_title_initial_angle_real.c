#include "nexus_v1_title_initial_angle.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    uint8_t *dm, *ram;
    uint16_t angle = 0, captured;
    uint32_t mode = UINT32_MAX, state;
    FILE *f;
    const char *dm_path = argc == 3 ? argv[1] : getenv("FIRESTAFF_NEXUS_JAPANESE_DM_BIN");
    const char *ram_path = argc == 3 ? argv[2] : getenv("FIRESTAFF_NEXUS_TITLE_FIRST_FRAME_WORK_RAM");
    if (argc != 1 && argc != 3) return 2;
    if (!dm_path || !ram_path) return 77;
    if (!(f = fopen(dm_path, "rb"))) return 2;
    dm = malloc(555144);
    if (!dm || fread(dm, 1, 555144, f) != 555144 || fgetc(f) != EOF) return 3;
    fclose(f);
    if (!(f = fopen(ram_path, "rb"))) return 4;
    ram = malloc(0x100000);
    if (!ram || fread(ram, 1, 0x100000, f) != 0x100000 || fgetc(f) != EOF) return 5;
    fclose(f);
    uint64_t hash = UINT64_C(1469598103934665603);
    for (size_t i = 0; i < 0x100000; ++i) {
        hash ^= ram[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x9d1e026e2c9b83b2)) return 6;
    state = ((uint32_t)ram[0x4be2c] << 24) | ((uint32_t)ram[0x4be2d] << 16) |
        ((uint32_t)ram[0x4be2e] << 8) | ram[0x4be2f];
    if (!nexus_v1_title_initial_mode(dm, 555144, state, &mode) || mode != 0 ||
        !nexus_v1_title_initial_mode(dm, 555144, 2, &mode) || mode != 3 ||
        nexus_v1_title_initial_mode(dm, 555143, state, &mode) || mode != 3) return 10;
    captured = (uint16_t)(((unsigned)ram[0x64546] << 8) | ram[0x64547]);
    if (!nexus_v1_title_initial_angle(dm, 555144, 0, &angle) ||
        angle != 0x8000 || angle != captured) return 7;
    angle = 0x1234;
    if (nexus_v1_title_initial_angle(dm, 555144, 1, &angle) ||
        nexus_v1_title_initial_angle(dm, 555144, 2, &angle) ||
        nexus_v1_title_initial_angle(dm, 555144, 3, &angle) ||
        nexus_v1_title_initial_angle(dm, 555143, 0, &angle) ||
        nexus_v1_title_initial_angle(NULL, 555144, 0, &angle) ||
        nexus_v1_title_initial_angle(dm, 555144, 0, NULL) ||
        angle != 0x1234) return 8;
    dm[0x114c] ^= 1;
    if (nexus_v1_title_initial_angle(dm, 555144, 0, &angle) || angle != 0x1234 ||
        nexus_v1_title_initial_mode(dm, 555144, state, &mode) || mode != 3) return 9;
    free(ram);
    free(dm);
    puts("PASS: authenticated mode-zero title angle matches captured WRAM");
    return 0;
}
