#include "csb_v1_inscription_presentation.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static void check(int ok, const char *label)
{
    if (!ok) { fprintf(stderr, "FAIL %s\n", label); ++failures; }
}
static void put16(unsigned char *p, unsigned v)
{
    p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8);
}
static void record(unsigned char *p, int index, int type, int parent, int x, int y)
{
    p += 8 + (index - 1) * 8;
    put16(p, type); put16(p+2, parent); put16(p+4, x); put16(p+6, y);
}
static void verify(const unsigned char *layout, size_t size, int top)
{
    int x, y;
    check(csb_v1_media720_f0635_entrance_origin(layout, size, 0, 430, 105, 161, &x, &y)
          && x == 0 && y == top, "C430 left door");
    check(csb_v1_media720_f0635_entrance_origin(layout, size, 0, 431, 128, 161, &x, &y)
          && x == 104 && y == top, "C431 right-aligned door");
    check(csb_v1_media720_f0635_entrance_origin(layout, size, 0, 432, 224, 136, &x, &y)
          && x == 0 && y == top + 3, "C432 viewport");
    check(!csb_v1_media720_f0635_entrance_origin(layout, size, 0, 432, 224, 200, &x, &y),
          "reject viewport outside canvas");
}
static void original(const char *path, int top)
{
    FILE *f;
    unsigned char *bytes, layout[10000];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    long size;
    if (!path) return;
    f = fopen(path, "rb");
    if (!f) { check(0, "open original"); return; }
    if (fseek(f, 0, SEEK_END) || (size = ftell(f)) <= 0 ||
        fseek(f, 0, SEEK_SET) || !(bytes = malloc((size_t)size))) {
        fclose(f); check(0, "read original"); return;
    }
    check(fread(bytes, 1, (size_t)size, f) == (size_t)size, "read original bytes");
    fclose(f);
    if (csb_v1_fmtowns_graphics_copy_raw_item(bytes, (size_t)size, 696,
                                              layout, sizeof(layout), &receipt))
        verify(layout, receipt.pixel_count, top);
    else check(0, "read original C696");
    free(bytes);
}
int main(void)
{
    unsigned char layout[8 + 432 * 8] = {0};
    put16(layout, 0xfc0d); put16(layout+2, 1);
    put16(layout+4, 1); put16(layout+6, 432);
    record(layout, 427, 1, 2, 0, 28);
    record(layout, 428, 9, 0, 232, 161);
    record(layout, 429, 1, 428, 0, 0);
    record(layout, 430, 11, 429, 0, 0);
    record(layout, 431, 12, 429, 0, 0);
    record(layout, 432, 1, 429, 0, 3);
    verify(layout, sizeof(layout), 28);
    record(layout, 427, 1, 2, 0, 30);
    verify(layout, sizeof(layout), 30);
    original(getenv("FIRESTAFF_CSB_FMTOWNS_GRAPHICS_EN"), 30);
    original(getenv("FIRESTAFF_CSB_FMTOWNS_GRAPHICS_JA"), 28);
    if (failures) return 1;
    puts("F31 entrance layout: PASS");
    return 0;
}
