/* Compare decoded F31 object rasters in two locally supplied game files.
 * Build with the CSB IMG2 decoder, as shown in the CSB asset notes.
 * No game data is written or embedded in the executable. */
#include "csb_v1_fmtowns_graphics_dat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned width, height;
    unsigned char *pixels;
} Raster;

static unsigned word(const unsigned char *p)
{
    return (unsigned)p[0] | (unsigned)p[1] << 8;
}

static unsigned char *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    unsigned char *data = NULL;
    long length;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) || (length = ftell(f)) <= 0 ||
        length > 1024 * 1024 || fseek(f, 0, SEEK_SET)) goto done;
    data = malloc((size_t)length);
    if (!data || fread(data, 1, (size_t)length, f) != (size_t)length) {
        free(data);
        data = NULL;
        goto done;
    }
    *size = (size_t)length;
done:
    fclose(f);
    return data;
}

static void free_rasters(Raster *rasters, unsigned count)
{
    for (unsigned i = 0; i < count; ++i) free(rasters[i].pixels);
}

/* The legacy DM1 container has two size tables and no dimensions table.
 * CSB's 0x8001 container adds dimensions. Both carry IMG2 raster headers.
 * Non-raster records are skipped. Invalid container bounds reject the file. */
static int decode(const unsigned char *data, size_t size, int modern,
                  Raster *rasters, unsigned capacity, unsigned *out_count)
{
    size_t start = modern ? 4u : 2u, offset;
    unsigned count;
    if (!data || size < start || (modern && word(data) != 0x8001u)) return 0;
    count = word(data + (modern ? 2 : 0));
    if (!count || count > capacity) return 0;
    offset = start + (size_t)count * (modern ? 8u : 4u);
    if (offset > size) return 0;
    *out_count = count;
    for (unsigned i = 0; i < count; ++i) {
        unsigned length = word(data + start + 2u * i);
        const unsigned char *record;
        unsigned w, h;
        if (length > size - offset) return 0;
        record = data + offset;
        offset += length;
        if (length < 4) continue;
        w = word(record);
        h = word(record + 2);
        if (!w || !h || w > 640 || h > 400) continue;
        if (modern) {
            const unsigned char *dimensions = data + start + 4u * count + 4u * i;
            if (w != word(dimensions) || h != word(dimensions + 2)) continue;
        }
        unsigned char *pixels = malloc((size_t)w * h);
        if (!pixels) return 0;
        if (!csb_v1_fmtowns_img2_decode(record, length, (unsigned short)w,
                (unsigned short)h, pixels, (size_t)w * h, NULL)) {
            free(pixels);
            continue;
        }
        rasters[i].width = w;
        rasters[i].height = h;
        rasters[i].pixels = pixels;
    }
    return offset == size;
}

static int equal(const Raster *a, const Raster *b)
{
    return a->pixels && b->pixels && a->width == b->width &&
        a->height == b->height &&
        !memcmp(a->pixels, b->pixels, (size_t)a->width * a->height);
}

static int self_test(void)
{
    /* A two-pixel solid run in both container formats. */
    const unsigned char legacy[] = {1,0, 5,0, 5,0, 2,0,1,0,0x15};
    const unsigned char modern[] = {
        1,128, 1,0, 5,0, 5,0, 2,0,1,0, 2,0,1,0,0x15
    };
    Raster a[1] = {{0}}, b[1] = {{0}};
    unsigned na = 0, nb = 0;
    int ok = decode(legacy, sizeof(legacy), 0, a, 1, &na) &&
        decode(modern, sizeof(modern), 1, b, 1, &nb) &&
        na == 1 && nb == 1 && equal(a, b) &&
        a[0].pixels[0] == 5 && a[0].pixels[1] == 5 &&
        !decode(modern, sizeof(modern) - 1, 1, (Raster[1]){{0}}, 1, &nb);
    free_rasters(a, 1);
    free_rasters(b, 1);
    return ok;
}

int main(int argc, char **argv)
{
    Raster dm1[575] = {{0}}, csb[728] = {{0}};
    unsigned char *a = NULL, *b = NULL;
    size_t as = 0, bs = 0;
    unsigned na = 0, nb = 0, matched = 0;
    int result = 1;
    if (argc == 2 && !strcmp(argv[1], "--self-test")) {
        if (!self_test()) return 1;
        puts("F31 comparison self-test passed");
        return 0;
    }
    if (argc != 3) {
        fprintf(stderr, "usage: %s DM1-GRAPHICS.DAT CSB-GRAPHICS.DAT\n", argv[0]);
        return 2;
    }
    a = read_file(argv[1], &as);
    b = read_file(argv[2], &bs);
    if (!a || !b || as < 2 || word(a) != 575 ||
        !csb_v1_fmtowns_graphics_probe(b, bs) ||
        !decode(a, as, 0, dm1, 575, &na) ||
        !decode(b, bs, 1, csb, 728, &nb)) {
        fputs("Invalid or unreadable F31 containers\n", stderr);
        goto done;
    }
    /* ReDMCSB DEFS.H M612 and DUNVIEW.C F0115 select the native
     * object range. Multiple matching DM1 records are reported separately. */
    for (unsigned i = 498; i <= 583; ++i) {
        int found = 0;
        for (unsigned j = 0; j < na; ++j) {
            if (!equal(&csb[i], &dm1[j])) continue;
            printf("CSB G%u = DM1 G%u (%ux%u indexed)\n",
                   i, j, csb[i].width, csb[i].height);
            found = 1;
        }
        matched += (unsigned)found;
    }
    printf("Matched %u of 86 CSB object graphics by dimensions and indices\n", matched);
    result = 0;
done:
    free_rasters(dm1, 575);
    free_rasters(csb, 728);
    free(a);
    free(b);
    return result;
}
