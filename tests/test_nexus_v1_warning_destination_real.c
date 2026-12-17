#include "nexus_v1_warning_destination.h"
#include <stdio.h>
#include <string.h>

static int read_at(const char *path, long offset, uint8_t *out, size_t n)
{
    FILE *f = fopen(path, "rb");
    int ok;
    if (!f) return 0;
    ok = fseek(f, offset, SEEK_SET) == 0 && fread(out, 1, n, f) == n;
    fclose(f);
    return ok;
}

static int match(const char *path, long offset, const uint8_t *expected, size_t n)
{
    uint8_t actual[64];
    return n <= sizeof(actual) && read_at(path, offset, actual, n) &&
           memcmp(actual, expected, n) == 0;
}

int main(int argc, char **argv)
{
    static const uint8_t initializer[] = {
        0xe0,0x00,0xd4,0x48,0xd3,0x49,0x92,0x86,0x24,0x32,0x14,0x21,
        0x93,0x84,0x92,0x84,0x14,0x32,0x14,0x23,0x63,0x43,0x81,0x48,
        0x81,0x49,0xd2,0x44,0x00,0x0b,0x22,0x42
    };
    static const uint8_t mapping[] = {
        0x4f,0x12,0xd3,0x27,0x66,0x32,0x85,0x68,0x62,0x62,0x30,0x4c,
        0x30,0x2c,0x61,0x03,0x52,0x61,0x85,0x69,0x35,0x0c,0x60,0x13,
        0x05,0x27,0x05,0x1a,0x30,0x5c,0x00,0x0b,0x4f,0x16
    };
    static const uint8_t initialized[20] = {
        0x25,0xe0,0,0, 0,0,2,0, 0,0,1,0x40, 0,0,0,0xe0, 0,0,0,0
    };
    uint8_t desc[20];
    if (argc != 3) return 77;
    /* DM.BIN address = file offset + 06010000.
     * Captured high WRAM begins at 06000000. */
    if (!match(argv[1], 0x1273e, initializer, sizeof(initializer)) ||
        !match(argv[1], 0x12898, mapping, sizeof(mapping)) ||
        !match(argv[1], 0x12864, (const uint8_t[]){6,7,0x96,0x5c,0x25,0xe0,0,0}, 8) ||
        !match(argv[1], 0x12854, (const uint8_t[]){2,0,1,0x40,0,0xe0}, 6) ||
        !match(argv[2], 0x795b0, (const uint8_t[]){6,7,0x96,0x5c}, 4) ||
        !read_at(argv[2], 0x7965c, desc, sizeof(desc)) ||
        memcmp(desc, initialized, sizeof(desc))) return 1;
    if (nexus_v1_warning_destination(desc, 40, 56) != 0x25e07028u ||
        nexus_v1_warning_destination(desc, 60, 70) != 0x25e08c3cu ||
        nexus_v1_warning_destination(desc, 24, 42) != 0x25e05418u) return 1;
    /* Exercise signed origins and overflow using a local arithmetic fixture. */
    desc[0]=desc[1]=desc[2]=0xff; desc[3]=0xf0;
    desc[16]=0xff; desc[17]=0xf8;
    desc[18]=0xff; desc[19]=0xff;
    if (nexus_v1_warning_destination(desc, 32, 2) != 0x208u) return 1;
    puts("PASS: authentic SH2 mapping opcodes and captured descriptor");
    return 0;
}
