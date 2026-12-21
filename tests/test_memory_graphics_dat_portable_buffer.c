/* Compare the portable immutable GRAPHICS.DAT reader with file-backed IO.
 * All bytes written here are synthetic test data. */
#include "memory_graphics_dat_header_pc34_compat.h"
#include "memory_graphics_dat_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int compare_header(const struct MemoryGraphicsDatHeader_Compat *a,
                          const struct MemoryGraphicsDatHeader_Compat *b)
{
    size_t n = a->graphicCount;
    return a->format == b->format && n == b->graphicCount &&
        a->fileSize == b->fileSize &&
        !memcmp(a->compressedByteCounts, b->compressedByteCounts, n * sizeof(unsigned short)) &&
        !memcmp(a->decompressedByteCounts, b->decompressedByteCounts, n * sizeof(unsigned short)) &&
        !memcmp(a->widthHeight, b->widthHeight, n * sizeof(*a->widthHeight));
}

static int check_source(const unsigned char *data, size_t size)
{
    const char *path = "test_graphics_dat_portable_buffer.synthetic";
    struct MemoryGraphicsDatState_Compat file = {0}, memory = {0};
    struct MemoryGraphicsDatHeader_Compat fh = {0}, mh = {0};
    unsigned char a[1100], b[1100];
    static const struct { long offset; int count; } ranges[] = {
        {0, 20}, {1000, 100}, {1023, 2}, {1024, 31}, {1100, 500}
    };
    FILE *out = fopen(path, "wbx");
    size_t i;
    int ok = 0;
    if (!out) return 0;
    if (fwrite(data, 1, size, out) != size) { fclose(out); remove(path); return 0; }
    if (fclose(out)) { remove(path); return 0; }
    if (!F0479_MEMORY_LoadGraphicsDatHeader_Compat(path, &file, &fh) ||
        !F0479_MEMORY_LoadGraphicsDatHeader_FromBuffer_Compat(data, (long)size, &memory, &mh) ||
        !compare_header(&fh, &mh)) goto done;
    if (!F0477_MEMORY_OpenGraphicsDat_CPSDF_Compat(path, &file) ||
        !F0477_MEMORY_OpenGraphicsDat_FromBuffer_Compat(data, (long)size, &memory) ||
        memory.file || memory.memoryData != data ||
        F0535_MEMORY_GetGraphicsDatFileSize_HostCompat(NULL, &memory) != (long)size ||
        !F0477_MEMORY_OpenGraphicsDat_FromBuffer_Compat(data, (long)size, &memory) ||
        memory.referenceCount != 2 ||
        !F0478_MEMORY_CloseGraphicsDat_CPSDF_Compat(&memory) ||
        memory.referenceCount != 1) goto done;
    for (i = 0; i < sizeof(ranges) / sizeof(ranges[0]); ++i) {
        long offset = ranges[i].offset;
        int count = ranges[i].count;
        if ((size_t)offset + (size_t)count > size) continue;
        if (!F0474_MEMORY_LoadGraphic_CPSDF_Compat(offset, count, &file, a) ||
            !F0474_MEMORY_LoadGraphic_CPSDF_Compat(offset, count, &memory, b) ||
            memcmp(a, b, (size_t)count) || memcmp(b, data + offset, (size_t)count))
            goto done;
    }
    if (F0474_MEMORY_LoadGraphic_CPSDF_Compat(-1, 1, &memory, b) ||
        F0474_MEMORY_LoadGraphic_CPSDF_Compat(0, -1, &memory, b) ||
        F0474_MEMORY_LoadGraphic_CPSDF_Compat((long)size, 1, &memory, b) ||
        F0474_MEMORY_LoadGraphic_CPSDF_Compat(0, 1, &memory, NULL) ||
        !F0474_MEMORY_LoadGraphic_CPSDF_Compat((long)size, 0, &memory, NULL))
        goto done;
    ok = 1;
done:
    F0479_MEMORY_FreeGraphicsDatHeader_Compat(&fh);
    F0479_MEMORY_FreeGraphicsDatHeader_Compat(&mh);
    while (file.referenceCount > 0) F0478_MEMORY_CloseGraphicsDat_CPSDF_Compat(&file);
    while (memory.referenceCount > 0) F0478_MEMORY_CloseGraphicsDat_CPSDF_Compat(&memory);
    remove(path);
    return ok;
}

int main(void)
{
    unsigned char data[1620] = {
        1, 128, 2, 0, 0xdc, 5, 100, 0, 0xdc, 5, 100, 0,
        40, 0, 6, 0, 60, 0, 11, 0
    };
    unsigned char big[sizeof(data)];
    unsigned char legacy[] = {
        0, 2, 0, 8, 0, 8, 0, 0, 0, 0,
        0, 40, 0, 6, 1, 2, 3, 4,
        0, 60, 0, 11, 5, 6, 7, 8
    };
    struct MemoryGraphicsDatState_Compat state = {0};
    struct MemoryGraphicsDatHeader_Compat header = {0};
    size_t i;
    for (i = 20; i < sizeof(data); ++i) data[i] = (unsigned char)(i * 17u + i / 7u);
    memcpy(big, data, sizeof(data));
    /* Big-endian format-1 tables, same payload. */
    for (i = 0; i < 20; i += 2) {
        big[i] = data[i + 1]; big[i + 1] = data[i];
    }
    if (!check_source(data, sizeof(data)) || !check_source(big, sizeof(big)) ||
        !check_source(legacy, sizeof(legacy)) ||
        F0479_MEMORY_LoadGraphicsDatHeader_FromBuffer_Compat(data, 5, &state, &header) ||
        state.referenceCount != 0 || state.memoryData) {
        fprintf(stderr, "portable GRAPHICS.DAT reader failed\n");
        return 1;
    }
    return 0;
}
