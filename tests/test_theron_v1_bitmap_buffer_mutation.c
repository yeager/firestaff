#include "theron_v1_bitmap_buffer_mutation.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t bytes[65536];
    uint16_t writes[32];
    unsigned count;
} Fixture;

static uint8_t read_byte(void *context, uint16_t address)
{
    return ((Fixture *)context)->bytes[address];
}

static void write_byte(void *context, uint16_t address, uint8_t value)
{
    Fixture *f = context;
    assert(f->count < 32);
    f->writes[f->count++] = address;
    f->bytes[address] = value;
}

static int stream(void)
{
    Fixture f = {{0},{0},0};
    TheronV1BitmapBlockBus bus = {&f,read_byte,write_byte,NULL};
    char line[160], hex[65];
    unsigned first, height, planes, keep, set;
    while (fgets(line,sizeof line,stdin)) {
        if (sscanf(line,"%x %x %x %x %x %64s",&first,&height,&planes,&keep,&set,hex) != 6 ||
            first > 255 || height > 255 || planes > 255 || keep > 255 ||
            set > 255 || strlen(hex) != 64) return 1;
        f.bytes[0x20ba] = (uint8_t)first;
        f.bytes[0x20b8] = (uint8_t)height;
        f.bytes[0x20b7] = (uint8_t)planes;
        f.bytes[0x20a8] = (uint8_t)keep;
        f.bytes[0x20a9] = (uint8_t)set;
        for (unsigned i = 0; i < 32; ++i) {
            unsigned value;
            if (sscanf(hex + i * 2,"%2x",&value) != 1) return 1;
            f.bytes[0x2062 + i] = (uint8_t)value;
        }
        f.count = 0;
        if (!theron_v1_bitmap_buffer_mutate(&bus)) puts("reject");
        else {
            for (unsigned i = 0; i < 32; ++i) printf("%02x",f.bytes[0x2062 + i]);
            putchar('\n');
        }
    }
    return ferror(stdin) || ferror(stdout);
}

int main(int argc, char **argv)
{
    static const unsigned offsets[] = {0,1,16,17};
    static const uint8_t masks[][2] = {{0xff,0},{0x55,0xaa},{0x33,0x80}};
    Fixture f = {{0},{0},0};
    TheronV1BitmapBlockBus bus = {&f,read_byte,write_byte,NULL};
    if (argc == 2 && !strcmp(argv[1],"--stream")) return stream();
    if (argc != 1) return 1;
    for (unsigned first = 0; first < 10; ++first)
        for (unsigned height = 0; height < 256; ++height)
            for (unsigned control = 0; control < 16; ++control)
                for (unsigned m = 0; m < 3; ++m) {
                    uint8_t expected[32];
                    unsigned sum = (uint8_t)(first + height);
                    unsigned end = sum < 9 ? sum : 8;
                    bool valid = first < 8 && end > first;
                    f.bytes[0x20ba] = (uint8_t)first;
                    f.bytes[0x20b8] = (uint8_t)height;
                    f.bytes[0x20b7] = (uint8_t)control;
                    f.bytes[0x20a8] = masks[m][0];
                    f.bytes[0x20a9] = masks[m][1];
                    for (unsigned i = 0; i < 32; ++i)
                        f.bytes[0x2062 + i] = expected[i] = (uint8_t)(i * 73u + 19u);
                    f.count = 0;
                    if (valid) {
                        unsigned n = 0;
                        for (unsigned row = first; row < end; ++row)
                            for (unsigned plane = 0; plane < 4; ++plane) {
                                unsigned i = offsets[plane] + 2u * row;
                                expected[i] = (uint8_t)((expected[i] & masks[m][0]) |
                                    ((control & (1u << plane)) ? masks[m][1] : 0));
                                assert(i < 32);
                                ++n;
                            }
                        unsigned count = n;
                        f.count = 0;
                        assert(theron_v1_bitmap_buffer_mutate(&bus));
                        assert(f.count == count);
                        n = 0;
                        for (unsigned row = first; row < end; ++row)
                            for (unsigned plane = 0; plane < 4; ++plane)
                                assert(f.writes[n++] == 0x2062u + offsets[plane] + 2u * row);
                    } else {
                        assert(!theron_v1_bitmap_buffer_mutate(&bus));
                        assert(!f.count);
                    }
                    assert(!memcmp(f.bytes + 0x2062,expected,32));
                }
    assert(!theron_v1_bitmap_buffer_mutate(NULL));
    return 0;
}
