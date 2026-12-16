#include "theron_v1_bitmap_initial_banks.h"
#include "theron_v1_bitmap_mapped_bus.h"
#include "theron_v1_dungeon_handoff.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t *bytes; } PhysicalMemory;

static uint8_t read_physical(void *context, uint8_t bank, uint16_t offset)
{
    PhysicalMemory *memory = context;
    assert(offset < 8192u);
    return memory->bytes[(size_t)bank * 8192u + offset];
}

static void write_physical(void *context, uint8_t bank, uint16_t offset, uint8_t value)
{
    PhysicalMemory *memory = context;
    assert(offset < 8192u);
    memory->bytes[(size_t)bank * 8192u + offset] = value;
}

static uint8_t original_byte(const uint8_t *track, size_t user, bool iso)
{
    return track[iso ? user - 224u * 2048u :
        (user / 2048u) * 2352u + 16u + user % 2048u];
}

static void verify_file(const char *path, const char *md5, bool iso)
{
    FILE *file = fopen(path,"rb");
    long length;
    uint8_t *track;
    TheronV1BitmapInitialBanks *initial = malloc(sizeof *initial);
    TheronV1BitmapInitialBanks *saved = malloc(sizeof *saved);
    PhysicalMemory memory = {calloc(256u,8192u)};
    uint8_t mpr[8] = {0};
    TheronV1BitmapMappedBus mapped;
    TheronV1BitmapBlockBus bus;
    TheronV1BitmapBlocksResult result;
    assert(file && initial && saved && memory.bytes);
    assert(!fseek(file,0,SEEK_END) && (length = ftell(file)) > 0 &&
           !fseek(file,0,SEEK_SET));
    track = malloc((size_t)length);
    assert(track && fread(track,1,(size_t)length,file) == (size_t)length);
    fclose(file);
    assert(theron_v1_bitmap_initial_banks_read(track,(size_t)length,md5,initial));
    assert(!strcmp(initial->track02_md5,md5));
    for (unsigned bank = 0x72; bank <= 0x78; ++bank) {
        const uint8_t *source = theron_v1_bitmap_initial_bank(initial,(uint8_t)bank);
        assert(source);
        for (unsigned offset = 0; offset < 8192; ++offset) {
            size_t user = 0x81800u + (bank - 0x68u) * 8192u + offset;
            assert(source[offset] == original_byte(track,user,iso));
        }
    }
    assert(!theron_v1_bitmap_initial_bank(initial,0x71));
    assert(!theron_v1_bitmap_initial_bank(initial,0x79));
    assert(!theron_v1_bitmap_initial_bank(NULL,0x72));
    memcpy(saved,initial,sizeof *saved);
    track[0] ^= 1u;
    assert(!theron_v1_bitmap_initial_banks_read(track,(size_t)length,md5,initial));
    assert(!memcmp(initial,saved,sizeof *initial));
    track[0] ^= 1u;
    assert(!theron_v1_bitmap_initial_banks_read(track,(size_t)length,"unknown",initial));
    assert(!memcmp(initial,saved,sizeof *initial));

    /* Explicitly initialize live bank $72. The pointer table comes from
     * the original bank $69, outside the initial-bank loader's scope. */
    memcpy(memory.bytes + 0x72u * 8192u,theron_v1_bitmap_initial_bank(initial,0x72),8192);
    for (unsigned offset = 0; offset < 8192; ++offset)
        memory.bytes[0x69u * 8192u + offset] =
            original_byte(track,0x81800u + 8192u + offset,iso);
    mpr[1] = 0xf8;
    mpr[3] = 0x69;
    mpr[5] = 0x69;
    assert(theron_v1_bitmap_mapped_bus(&mapped,mpr,&memory,read_physical,write_physical,&bus));
    assert(theron_v1_bitmap_blocks(&bus,0x7dec,0x20,0,0x68,1,&result));
    assert(mpr[5] == 0x72 && result.next_y == 0x22 && result.blocks_written == 1);
    assert(!memcmp(memory.bytes + 0xf8u * 8192u + 0x62,
                   theron_v1_bitmap_initial_bank(initial,0x72) + 0x58,8));

    /* Two CPU windows alias one live bank. TII reads its own writes,
     * while the authenticated initial source remains unchanged. */
    mpr[1] = 0x72;
    const uint8_t *source = theron_v1_bitmap_initial_bank(initial,0x72);
    uint8_t first = source[0x60], second = source[0x61];
    assert(theron_v1_bitmap_blocks(&bus,0xa060,0,1,0x68,1,&result));
    for (unsigned i = 0; i < 8; ++i)
        assert(memory.bytes[0x72u * 8192u + 0x62u + i] == (i & 1u ? second : first));
    assert(!memcmp(initial,saved,sizeof *initial));
    assert(!theron_v1_bitmap_mapped_bus(&mapped,mpr,&memory,NULL,write_physical,&bus));
    free(memory.bytes);
    free(saved);
    free(initial);
    free(track);
}

int main(void)
{
    const char *bin = getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *iso = getenv("FIRESTAFF_THERON_TRACK02_JP_ISO");
    if (!bin && !iso) {
        puts("SKIP: private JP Track 02 BIN or ISO is required");
        return 77;
    }
    if (bin) verify_file(bin,THERON_TRACK02_MD5_JP_BIN,false);
    if (iso) verify_file(iso,THERON_TRACK02_MD5_JP_ISO,true);
    puts("PASS: authenticated JP initial banks and mapped transfers");
    return 0;
}
