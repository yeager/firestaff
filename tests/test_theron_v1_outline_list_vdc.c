#include "theron_v1_outline_list_vdc.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Theron_V1_VdcDevice actual, expected, before;
static const TheronV1RectSurface surface = {0x4800, 0xc0};

static void check_list(const uint8_t *data, size_t length, size_t records)
{
    size_t consumed = 999;
    theron_v1_vdc_device_init(&actual);
    theron_v1_vdc_device_init(&expected);
    for (size_t i = 0; i < records; ++i)
        assert(theron_v1_outline_to_vdc(&expected, &surface, 8, data + 4*i));
    assert(theron_v1_outline_list_to_vdc(&actual, &surface, 8, data, length, &consumed));
    assert(consumed == records * 4 + 1);
    assert(!memcmp(&actual, &expected, sizeof actual));
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "--stdin")) {
        uint8_t data[256];
        size_t length = fread(data, 1, sizeof data, stdin), n = 0;
        while (4*n < length && data[4*n] != 255u) ++n;
        assert(4*n < length && n <= 63u);
        check_list(data, length, n);
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "--reject-stdin")) {
        uint8_t data[256];
        size_t length = fread(data, 1, sizeof data, stdin), consumed = 123;
        theron_v1_vdc_device_init(&actual);
        before = actual;
        assert(!theron_v1_outline_list_to_vdc(&actual, &surface, 8, data, length, &consumed));
        assert(consumed == 123 && !memcmp(&actual, &before, sizeof actual));
        return 0;
    }
    /* Synthetic inputs exercise parser boundaries and rejection only. */
    uint8_t many[253];
    for (unsigned i = 0; i < 63; ++i) {
        many[4*i] = 3; many[4*i+1] = 3;
        many[4*i+2] = 2; many[4*i+3] = 3;
    }
    many[252] = 255;
    check_list(many, sizeof many, 63);
    check_list(many + 252, 1, 0);
    theron_v1_vdc_device_init(&actual);
    before = actual;
    size_t consumed = 123;
    assert(!theron_v1_outline_list_to_vdc(&actual, &surface, 8, many, 252, &consumed));
    assert(consumed == 123 && !memcmp(&actual, &before, sizeof actual));
    many[252] = 3;
    assert(!theron_v1_outline_list_to_vdc(&actual, &surface, 8, many, sizeof many, &consumed));
    assert(consumed == 123 && !memcmp(&actual, &before, sizeof actual));
    const uint8_t invalid[] = {1, 2, 1, 2, 5, 4, 1, 2, 255};
    assert(!theron_v1_outline_list_to_vdc(&actual, &surface, 8, invalid, sizeof invalid, &consumed));
    assert(consumed == 123 && !memcmp(&actual, &before, sizeof actual));
    puts("PASS: bounded outline list parser and VDC bridge");
    return 0;
}
