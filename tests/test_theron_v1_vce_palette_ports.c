#include "theron_v1_stage2_palette_vce.h"
#include "theron_v1_vdc_vce_frame.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check_ports(void) {
    TheronV1VcePalettePorts ports, before;
    uint8_t bytes[1024], value;
    theron_v1_vce_palette_init(&ports);
    assert(theron_v1_vce_palette_write(&ports, 2, 0xff));
    assert(theron_v1_vce_palette_write(&ports, 3, 0xff));
    assert(ports.address == 511);
    assert(theron_v1_vce_palette_write(&ports, 4, 0xa5));
    assert(ports.colors[511] == 0xa5 && ports.address == 511);
    assert(theron_v1_vce_palette_write(&ports, 5, 0xff));
    assert(ports.colors[511] == 0x1a5 && ports.address == 0);
    assert(theron_v1_vce_palette_write(&ports, 5, 0));
    assert(ports.address == 1);
    assert(theron_v1_vce_palette_write(&ports, 2, 0xff));
    assert(theron_v1_vce_palette_write(&ports, 3, 1));
    assert(theron_v1_vce_palette_read(&ports, 4, &value) && value == 0xa5);
    assert(ports.address == 511);
    assert(theron_v1_vce_palette_read(&ports, 5, &value) && value == 0xff);
    assert(ports.address == 0);
    assert(theron_v1_vce_palette_read(&ports, 5, &value) && value == 0xfe);
    assert(ports.address == 1);
    assert(theron_v1_vce_palette_snapshot(&ports, bytes, sizeof(bytes)));
    assert(bytes[1022] == 0xa5 && bytes[1023] == 1);
    before = ports;
    assert(!theron_v1_vce_palette_write(&ports, 1, 0));
    assert(!theron_v1_vce_palette_read(&ports, 2, &value));
    assert(!theron_v1_vce_palette_snapshot(&ports, bytes, 1023));
    assert(memcmp(&before, &ports, sizeof(ports)) == 0);
    for (unsigned i = 0; i < 512; ++i) {
        assert(theron_v1_vce_palette_write(&ports, 4, (uint8_t)i));
        assert(theron_v1_vce_palette_write(&ports, 5, (uint8_t)(i >> 8)));
    }
    assert(ports.address == 1);
    for (unsigned i = 0; i < 512; ++i) {
        unsigned index = (i + 1u) & 511u;
        assert(ports.colors[index] == i);
    }
}

static void check_compaction(void) {
    TheronV1VcePalettePorts ports;
    TheronV1HostPalette palette, before;
    uint16_t source[258];
    uint8_t indexed[258], old[258];
    theron_v1_vce_palette_init(&ports);
    for (unsigned i = 0; i < 512; ++i) ports.colors[i] = (uint16_t)i;
    for (unsigned i = 0; i < 258; ++i) source[i] = (uint16_t)(511u - i);
    memset(indexed, 0x5a, sizeof(indexed));
    memset(&palette, 0xa5, sizeof(palette));
    memcpy(old, indexed, sizeof(old)); before = palette;
    assert(!theron_v1_vce_compact_frame(&ports, source, 257, indexed, &palette));
    assert(!memcmp(old, indexed, sizeof(old)) && !memcmp(&before, &palette, sizeof(before)));
    source[0] = 512;
    assert(!theron_v1_vce_compact_frame(&ports, source, 1, indexed, &palette));
    assert(!memcmp(old, indexed, sizeof(old)) && !memcmp(&before, &palette, sizeof(before)));
    source[0] = 511;
    source[256] = 511;
    source[257] = 510;
    assert(theron_v1_vce_compact_frame(&ports, source, 258, indexed, &palette));
    assert(palette.count == 256 && indexed[256] == 0 && indexed[257] == 1);
    for (unsigned i = 0; i < 256; ++i) {
        assert(indexed[i] == i && palette.source_indices[i] == 511u - i);
        assert(palette.rgba[i] == tqr_bgr333_to_rgba(511u - i));
    }
}

static void check_media(const char *path, const char *md5) {
    FILE *file = fopen(path, "rb");
    long length;
    uint8_t *raw;
    Theron_Track02Stage2VcePalette receipt, rejected;
    TheronV1VcePalettePorts ports, before;
    TQR_PaletteState expected;
    assert(file && fseek(file, 0, SEEK_END) == 0);
    length = ftell(file);
    assert(length > 0 && fseek(file, 0, SEEK_SET) == 0);
    raw = malloc((size_t)length);
    assert(raw && fread(raw, 1, (size_t)length, file) == (size_t)length);
    assert(fclose(file) == 0);
    assert(theron_v1_track02_read_stage2_vce_palette(raw, (size_t)length,
        md5, &receipt) == THERON_TRACK02_SIGNAL_OK);
    tqr_palette_init_defaults(&expected);
    assert(theron_v1_track02_load_stage2_vce_palette(raw, (size_t)length,
        md5, &expected, NULL) == THERON_TRACK02_SIGNAL_OK);
    theron_v1_vce_palette_init(&ports);
    assert(theron_v1_vce_palette_write(&ports, 2, 0x55));
    assert(theron_v1_vce_palette_write(&ports, 4, 0x42));
    assert(theron_v1_stage2_palette_to_vce(&ports, &receipt));
    assert(ports.address == 0x100 && ports.colors[0x55] == 0x42);
    for (unsigned i = 0xe0; i < 0x100; ++i)
        assert(ports.colors[i] == expected.entries[i].bgr333);
    before = ports;
    rejected = receipt;
    rejected.payload_verified = 0;
    assert(!theron_v1_stage2_palette_to_vce(&ports, &rejected));
    assert(memcmp(&before, &ports, sizeof(ports)) == 0);
    free(raw);
}

int main(int argc, char **argv) {
    if (argc == 3) check_media(argv[1], argv[2]);
    else if (argc == 1) { check_ports(); check_compaction(); }
    else return 2;
    return 0;
}
