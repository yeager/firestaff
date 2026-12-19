#include "nexus_v1_vdp2_scene_compositor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_exact(const char *path, uint8_t *out, size_t size)
{
    FILE *f = fopen(path, "rb");
    int ok;
    if (!f) return 0;
    ok = fread(out, 1, size, f) == size && fgetc(f) == EOF;
    fclose(f);
    return ok;
}

int main(int argc, char **argv)
{
    static uint8_t ram[0x100000], expected[0x200], actual[0x200], saved[0x200];
    if (argc != 3 || !read_exact(argv[1], ram, sizeof(ram)) ||
        !read_exact(argv[2], expected, sizeof(expected))) return 1;
    /* Preserve only hardware status, counters, reserved and unused words. */
    memset(actual, 0x5a, sizeof(actual));
    memcpy(actual + 4, expected + 4, 10);
    memcpy(actual + 0xfe, expected + 0xfe, 2);
    memcpy(actual + 0x120, expected + 0x120, sizeof(actual) - 0x120);
    if (!nexus_v1_vdp2_scene_registers_from_shadow(ram, sizeof(ram), 1,
            actual, sizeof(actual)) || memcmp(actual, expected, sizeof(actual))) return 2;
    memcpy(saved, actual, sizeof(saved));
    if (nexus_v1_vdp2_scene_registers_from_shadow(ram, sizeof(ram), 0,
            actual, sizeof(actual)) ||
        nexus_v1_vdp2_scene_registers_from_shadow(ram, sizeof(ram) - 1, 1,
            actual, sizeof(actual))) return 3;
    ram[0x97418] ^= 1U;
    if (nexus_v1_vdp2_scene_registers_from_shadow(ram, sizeof(ram), 1,
            actual, sizeof(actual)) || memcmp(actual, saved, sizeof(actual))) return 4;
    puts("PASS: 138 VDP2 shadow words match the captured registers");
    return 0;
}
