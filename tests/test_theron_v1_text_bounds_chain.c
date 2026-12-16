#include "theron_v1_text_record.h"
#include "theron_v1_text_copy.h"
#include "theron_v1_scene_bounds.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* JP Track 02 projection, not a general CPU address translator. These bank
 * mappings are the observed mapping for the selected record and source. */
static size_t projected(unsigned bank, unsigned address)
{
    return 0x81800u + (bank - 0x68u) * 0x2000u + (address & 0x1fffu);
}

static int read_projection(FILE *file, size_t offset, uint8_t *out, size_t size)
{
    for (size_t i = 0; i < size; ++i) {
        size_t pos = offset + i;
        size_t raw = pos / 2048u * 2352u + 16u + pos % 2048u;
        if (fseek(file, (long)raw, SEEK_SET) || fread(out + i, 1, 1, file) != 1)
            return 0;
    }
    return 1;
}

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main(void)
{
    const char *path = getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    if (!path || !*path) { puts("SKIP: private JP Track 02 not staged"); return 77; }
    FILE *file = fopen(path, "rb");
    CHECK(file);
    uint8_t record[4], source[256], destination[THERON_V1_TEXT_COPY_DEST_BYTES];
    CHECK(read_projection(file, projected(0x74, 0x774f), record, sizeof record));
    const uint8_t expected_record[] = {0xfe, 0xff, 0x00, 0x00};
    CHECK(!memcmp(record, expected_record, sizeof record));
    TheronV1TextRecordSource selected;
    CHECK(theron_v1_text_record_source(record, &selected));
    CHECK(selected.source_address == 0x71d8 && !selected.bit0);
    CHECK(read_projection(file, projected(0x75, selected.source_address), source, sizeof source));
    CHECK(!fclose(file));
    /* $DABB starts with X=0, $B9=$0A and $BB=$02 in the observed
     * copy. $2876 is caller-owned; its initial count does not affect bytes. */
    memset(destination, 0x5a, sizeof destination);
    TheronV1TextCopyResult copied;
    CHECK(theron_v1_text_copy(source, sizeof source, destination, sizeof destination,
                            0, 0x0a, 0x02, 0, &copied));
    CHECK(copied.end_x == 0x38);
    CHECK(!memcmp(destination + 1, source, 32));
    /* The decoder consumes four bytes beginning at $27F3+X. These X values and results match the later observed
     * $D4BA/$D4E3 calls. This does not establish a map owner. */
    const unsigned indices[] = {0x0b, 0x0f, 0x13};
    const uint16_t expected[] = {0x00af, 0x05dc, 0x0032};
    for (unsigned i = 0; i < 3; ++i) {
        uint16_t value = 0xffff;
        CHECK(theron_v1_scene_bounds_decode(destination + 1u + indices[i], &value));
        CHECK(value == expected[i]);
    }
    puts("PASS: authentic JP record -> copy -> bounds projection");
    return 0;
}
