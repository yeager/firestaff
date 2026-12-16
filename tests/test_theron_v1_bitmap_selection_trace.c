#include "theron_v1_bitmap_selection.h"

#include <stdio.h>
#include <string.h>

/* Compare complete opt-in cold JP probe sequences with the native helper. */
int main(int argc, char **argv)
{
    char line[512];
    unsigned sequence = 0, index = 0, length = 0, direct = 0, readback = 0;
    unsigned expected_pc[12];
    TheronV1BitmapSelection selection = {0};
    TheronV1BitmapReadbackMask mask = {0};
    if (argc != 2) { fprintf(stderr, "Usage: %s upload.tsv\n", argv[0]); return 2; }
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    if (!fgets(line, sizeof line, f) ||
        strcmp(line, "source=mednafen-pce-fast-theron-upload-selection-v1 frame=4231-4233\n"))
        goto fail;
    while (fgets(line, sizeof line, f)) {
        unsigned seq, frame, pc, bank, a, p, b1, ad, b8, a7, a8, a9, ba, bb, dst;
        if (sscanf(line, "seq=%u frame=%u pc=%x bank=%x a=%x p=%x b1=%x ad=%x "
                   "b8=%x a7=%x a8=%x a9=%x ba=%x bb=%x dst=%x",
                   &seq,&frame,&pc,&bank,&a,&p,&b1,&ad,&b8,&a7,&a8,&a9,&ba,&bb,&dst) != 15 ||
            seq != sequence++ || frame < 4231 || frame > 4233 || bank != 0x70 ||
            b1 > 255 || ad > 255 || b8 > 255 || a7 > 255 || ba > 255 ||
            a8 > 255 || a9 > 255 || bb > 255 || dst > 65535) goto fail;
        if (pc == 0xb9a1) {
            if (index != length ||
                !theron_v1_bitmap_select(b1,ba,ad,b8,a7,&selection)) goto fail;
            index = length = 0;
            expected_pc[length++] = 0xb9a1;
            if (!(b1 | ba)) {
                expected_pc[length++] = 0xb9a7;
                if (ad >= 8) {
                    expected_pc[length++] = 0xb9ad;
                    if (b8 >= 8) {
                        expected_pc[length++] = 0xb9b3;
                        expected_pc[length++] = 0xb9b7;
                    }
                }
            }
            if (selection.action == THERON_BITMAP_READBACK) {
                if (!theron_v1_bitmap_readback_mask(b1,ad,(p & 8u) != 0,&mask))
                    goto fail;
                expected_pc[length++] = 0xb9b9;
                expected_pc[length++] = 0xb9cd;
                expected_pc[length++] = 0xb9d8;
                expected_pc[length++] = 0xb9ee;
            }
            expected_pc[length++] = 0xb9f0;
            expected_pc[length++] = 0xb9fc;
        }
        if (index >= length || pc != expected_pc[index++]) goto fail;
        if ((pc == 0xb9b7 || pc == 0xb9b9 || pc == 0xb9f0 || pc == 0xb9fc) &&
            a7 != selection.a7) goto fail;
        if ((pc == 0xb9d8 || pc == 0xb9ee) && (a9 != mask.a9 || a8 != mask.a8))
            goto fail;
        if (index == length) {
            if (selection.action == THERON_BITMAP_READBACK) ++readback;
            else ++direct;
        }
    }
    if (ferror(f) || index != length || !(direct + readback)) goto fail;
    fclose(f);
    printf("PASS: %u direct, %u readback source sequences\n", direct, readback);
    return 0;
fail:
    fprintf(stderr, "Invalid or incomplete selection trace near sequence %u\n", sequence);
    fclose(f);
    return 1;
}
