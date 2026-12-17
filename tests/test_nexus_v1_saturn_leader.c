#include "nexus_v1_saturn_leader.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned longword(const uint8_t *p)
{
    return ((unsigned)p[0] << 24) | ((unsigned)p[1] << 16) |
           ((unsigned)p[2] << 8) | p[3];
}

int main(void)
{
    const char *directory = getenv("FIRESTAFF_NEXUS_LEADER_RAM_DIR");
    uint8_t *ram, context[16], roster[4U * NEXUS_SATURN_CHAMPION_STRIDE];
    uint8_t redraw[4], saved_context[16], saved_roster[sizeof(roster)], saved_redraw[4];
    char path[4096];
    int leader;
    if (!directory || !*directory) return 77;
    ram = malloc(0x100000U);
    if (!ram) return 1;
    for (leader = 0; leader < 4; ++leader) {
        FILE *file;
        int n = snprintf(path, sizeof(path), "%s/leader%d-wram-hi.bin", directory, leader);
        if (n < 0 || (size_t)n >= sizeof(path) || !(file = fopen(path, "rb"))) return 2;
        if (fread(ram, 1, 0x100000U, file) != 0x100000U || fgetc(file) != EOF) {
            fclose(file);
            return 3;
        }
        fclose(file);
        memcpy(context, ram + 0x80090U, sizeof(context));
        memcpy(roster, ram + 0x7fba0U, sizeof(roster));
        memcpy(redraw, ram + 0x798e0U, sizeof(redraw));
        if (longword(context + 12) != (unsigned)leader) return 4;
        memcpy(saved_context, context, sizeof(context));
        memcpy(saved_roster, roster, sizeof(roster));
        memcpy(saved_redraw, redraw, sizeof(redraw));
        if (nexus_v1_saturn_leader_cycle(context, 15, roster, sizeof(roster), redraw, 4, 1) != -1 ||
            memcmp(context, saved_context, sizeof(context)) ||
            memcmp(roster, saved_roster, sizeof(roster)) ||
            memcmp(redraw, saved_redraw, sizeof(redraw))) return 5;
        if (nexus_v1_saturn_leader_cycle(context, sizeof(context), roster, sizeof(roster),
                                         redraw, sizeof(redraw), 1) != 1 ||
            longword(context + 12) != (unsigned)((leader + 3) % 4) ||
            longword(roster + (size_t)leader * NEXUS_SATURN_CHAMPION_STRIDE + 0x54U) !=
                (longword(saved_roster + (size_t)leader * NEXUS_SATURN_CHAMPION_STRIDE + 0x54U) | 0x04008000U) ||
            longword(redraw) != (longword(saved_redraw) | 0x50U)) return 6;
        if (leader == 3 &&
            longword(roster + 2U * NEXUS_SATURN_CHAMPION_STRIDE + 0x54U) != 0x04008080U)
            return 7;
        if (nexus_v1_saturn_leader_cycle(context, sizeof(context), roster, sizeof(roster),
                                         redraw, sizeof(redraw), 0) != 1 ||
            longword(context + 12) != (unsigned)leader) return 8;
    }
    free(ram);
    puts("PASS: authentic Nexus leader selection");
    return 0;
}
