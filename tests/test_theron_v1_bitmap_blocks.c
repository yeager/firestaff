#include "theron_v1_bitmap_blocks.h"
#include "theron_v1_bitmap_bank_source.h"
#include "theron_v1_bitmap_vdc.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t memory[256][8192];
    uint8_t mpr[8];
    unsigned reads, writes, switches;
} Bus;

static Bus bus;
static uint8_t read_byte(void *context, uint16_t address) {
    Bus *b = context;
    ++b->reads;
    return b->memory[b->mpr[address >> 13]][address & 8191u];
}
static void write_byte(void *context, uint16_t address, uint8_t value) {
    Bus *b = context;
    ++b->writes;
    b->memory[b->mpr[address >> 13]][address & 8191u] = value;
}
static void map_mpr5(void *context, uint8_t bank) {
    Bus *b = context;
    ++b->switches;
    b->mpr[5] = bank;
}

static void read_user(const uint8_t *media, size_t size, const char *md5,
    bool iso, size_t offset, uint8_t *out, size_t count)
{
    if (iso) {
        size_t adjusted = offset - 224u * 2048u;
        assert(adjusted <= size && count <= size - adjusted);
        memcpy(out, media + adjusted, count);
    } else {
        size_t raw = (offset / 2048u) * 2352u + 16u + offset % 2048u;
        size_t user_offset;
        assert(theron_v1_track02_copy_raw_user_data_range(media,size,md5,raw,
            count,out,count,&user_offset) == THERON_TRACK02_SIGNAL_OK);
    }
}

int main(int argc, char **argv) {
    assert(argc == 3);
    bool iso = !strcmp(argv[1],"iso");
    assert(iso || !strcmp(argv[1],"bin"));
    const char *md5 = iso ? THERON_TRACK02_MD5_JP_ISO : THERON_TRACK02_MD5_JP_BIN;
    FILE *f = fopen(argv[2],"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f,0,SEEK_SET));
    uint8_t *media = malloc((size_t)length), jp_record[40], jp_block[8];
    assert(media && fread(media,1,(size_t)length,f) == (size_t)length);
    fclose(f);
    TheronV1BitmapBankSource banks;
    assert(theron_v1_bitmap_bank_source_read(media,(size_t)length,md5,&banks));
    read_user(media,(size_t)length,md5,iso,0x81800u+0x2000u+0x1e0cu,
              jp_record,sizeof jp_record);
    read_user(media,(size_t)length,md5,iso,0x81800u+0xau*0x2000u+0x58u,
              jp_block,sizeof jp_block);
    free(media);
    TheronV1BitmapBlockBus interface = {&bus,read_byte,write_byte,map_mpr5};
    TheronV1BitmapBlocksResult result;
    uint16_t words[16];
    bus.mpr[1] = 0xf8;
    bus.mpr[3] = 0x69;
    bus.mpr[5] = 0x69;
    memcpy(bus.memory[0x69] + 0x1e0c,jp_record,sizeof(jp_record));
    memcpy(bus.memory[0x72] + 0x58,jp_block,sizeof(jp_block));
    /* Compose one packed transfer followed by four inline transfers. */
    assert(theron_v1_bitmap_blocks(&interface,0x7dec,0x20,0x1e,0x68,0x1f,&result));
    assert(result.next_y == 0x42 && result.shifted_flags == 0 &&
           result.blocks_written == 5 && bus.switches == 1 && bus.mpr[5] == 0x72);
    assert(bus.reads == 42 && bus.writes == 40);
    assert(!memcmp(bus.memory[0xf8] + 0x82,jp_block,8));
    assert(!memcmp(bus.memory[0xf8] + 0x62,jp_record + 2,32));
    assert(theron_v1_bitmap_upload_banked(&banks,0x69,bus.memory[0xf8] + 0x62,words));
    for (unsigned i = 0; i < 16; ++i) {
        unsigned offset = (i / 8) * 16 + i % 8;
        assert(words[i] == (uint16_t)(jp_record[2 + offset] |
                              ((uint16_t)jp_record[10 + offset] << 8)));
    }
    /* Execute the two source lookup loops against live mapped bytes. */
    memcpy(bus.memory[0x69],banks.tables[0],256);
    memcpy(bus.memory[0x71],banks.tables[1],256);
    static Theron_V1_VdcDevice device;
    for (unsigned bank=0; bank<2; ++bank) {
        bus.mpr[5] = bank ? 0x71 : 0x69;
        assert(theron_v1_bitmap_upload_banked(&banks,bus.mpr[5],
            bus.memory[0xf8]+0x62,words));
        theron_v1_vdc_device_init(&device);
        theron_v1_vdc_device_write(&device,0,0,NULL);
        theron_v1_vdc_device_write(&device,2,0,NULL);
        theron_v1_vdc_device_write(&device,3,0,NULL);
        theron_v1_vdc_device_write(&device,0,2,NULL);
        unsigned before_reads = bus.reads;
        assert(theron_v1_bitmap_lookup_half_to_vdc(&device,&interface,0));
        assert(theron_v1_bitmap_lookup_half_to_vdc(&device,&interface,1));
        assert(bus.reads == before_reads + 64u);
        for (unsigned i=0; i<16; ++i) {
            assert(device.vram[2*i] == (uint8_t)words[i]);
            assert(device.vram[2*i+1] == (uint8_t)(words[i] >> 8));
        }
        assert(!theron_v1_bitmap_lookup_half_to_vdc(&device,&interface,2));
    }
    /* A TII can read its own earlier writes. */
    bus.memory[0xf8][0x60] = jp_record[0];
    bus.memory[0xf8][0x61] = jp_record[1];
    assert(theron_v1_bitmap_blocks(&interface,0x2060,0,1,0x68,1,&result));
    for (unsigned i = 0; i < 8; ++i)
        assert(bus.memory[0xf8][0x62 + i] == (i & 1 ? jp_record[1] : jp_record[0]));
    unsigned reads = bus.reads, writes = bus.writes, switches = bus.switches;
    assert(theron_v1_bitmap_blocks(&interface,0,255,255,0,0,&result));
    assert(result.next_y == 255 && result.shifted_flags == 255 && !result.blocks_written);
    assert(!theron_v1_bitmap_blocks(NULL,0,0,0,0,0,&result));
    interface.map_mpr5 = NULL;
    assert(!theron_v1_bitmap_blocks(&interface,0,0,0,0,0,&result));
    assert(bus.reads == reads && bus.writes == writes && bus.switches == switches);
    return 0;
}
