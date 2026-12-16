#include "theron_v1_scene_object_slot.h"
#include "theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Replay the observed cold calls using the authenticated descriptor bytes.
 * The trace records selected slots, not the complete initial RAM window. */
static void check_trace(const char *path, const uint8_t *track, size_t size,
    const char *md5, const TheronV1SceneObjectSlotSource *source)
{
    FILE *f = fopen(path, "r");
    assert(f);
    char line[1024];
    uint8_t ram[THERON_SCENE_OBJECT_SLOT_RAM_SIZE];
    memset(ram, 0xff, sizeof ram);
    unsigned count = 0;
    while (fgets(line, sizeof line, f)) {
        if (strncmp(line, "event ", 6)) continue;
        unsigned frame, seq, pc, stage, direction, handle, slot, index, cursor;
        assert(sscanf(line, "event frame=%u seq=%u pc=%x stage=%x direction=%x handle=%x slot=%x index=%x cursor=%x",
            &frame, &seq, &pc, &stage, &direction, &handle, &slot, &index, &cursor) == 9);
        assert(count < 3 && seq == count && pc == 0xd819 &&
               handle == 0xd806u + count && slot == handle);
        uint8_t record[4];
        size_t user = 0x81800u + 13u * 0x2000u + ((0x69b4u + 4u * count) & 0x1fffu);
        assert(scene_media_copy_user(track, size, md5, user, record, sizeof record));
        TheronV1SceneObjectSlotReceipt receipt;
        assert(theron_v1_scene_object_slot_store_jp(source, (uint16_t)handle,
            record[2], (uint8_t)direction, (uint8_t)cursor, ram, sizeof ram, &receipt));
        assert(receipt.stage == stage && receipt.index == index &&
               receipt.next_cursor == cursor && ram[index] == (uint8_t)handle &&
               ram[0x78u + index] == (uint8_t)(handle >> 8u));
        (void)frame;
        ++count;
    }
    assert(!ferror(f) && count == 3);
    fclose(f);
}

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4) return 2;
    const char *md5 = !strcmp(argv[1],"bin") ? THERON_TRACK02_MD5_JP_BIN :
                      !strcmp(argv[1],"iso") ? THERON_TRACK02_MD5_JP_ISO : NULL;
    FILE *f;
    if (!md5 || !(f = fopen(argv[2],"rb"))) return 2;
    if (fseek(f,0,SEEK_END)) { fclose(f); return 2; }
    long length = ftell(f);
    if (length <= 0 || fseek(f,0,SEEK_SET)) { fclose(f); return 2; }
    uint8_t *track = malloc((size_t)length);
    if (!track || fread(track,1,(size_t)length,f) != (size_t)length) {
        free(track); fclose(f); return 2;
    }
    fclose(f);
    TheronV1SceneObjectSlotSource source;
    assert(theron_v1_scene_object_slot_read_jp(track,(size_t)length,md5,&source));
    static const uint16_t handles[] = {0xd806,0xd807,0xd808};
    static const uint8_t selectors[] = {0x35,0x2a,0x1f};
    static const uint8_t stages[] = {5,4,3};
    static const uint8_t fields[] = {0x84,0x96,0x90};
    uint8_t ram[THERON_SCENE_OBJECT_SLOT_RAM_SIZE], expected[sizeof ram];
    memset(ram,0xff,sizeof ram);
    for (unsigned i = 0; i < 3; ++i) {
        /* Source records in bank $75, observed by the cold JP trace. */
        uint8_t record[4];
        size_t user = 0x81800u + 13u * 0x2000u + ((0x69b4u+4u*i)&0x1fffu);
        assert(scene_media_copy_user(track,(size_t)length,md5,user,record,4));
        assert(record[2] == fields[i]);
        memcpy(expected,ram,sizeof ram);
        expected[4u*stages[i]] = (uint8_t)handles[i];
        expected[0x78u+4u*stages[i]] = (uint8_t)(handles[i] >> 8u);
        TheronV1SceneObjectSlotReceipt receipt;
        assert(theron_v1_scene_object_slot_store_jp(&source,handles[i],record[2],
                    0,13,ram,sizeof ram,&receipt));
        assert(receipt.handle == handles[i] && receipt.selector.selector == selectors[i]);
        assert(receipt.stage == stages[i] && receipt.index == 4u*stages[i]);
        assert(receipt.next_cursor == 13 && !memcmp(ram,expected,sizeof ram));
    }
    TheronV1SceneObjectSlotReceipt receipt, before;
    memset(&receipt,0x55,sizeof receipt); before = receipt;
    memcpy(expected,ram,sizeof ram);
    assert(!theron_v1_scene_object_slot_store_jp(&source,0xd806,0x84,4,13,
                ram,sizeof ram,&receipt));
    assert(!theron_v1_scene_object_slot_store_jp(&source,0xd806,0x84,0,13,
                ram,sizeof ram-1,&receipt));
    assert(!theron_v1_scene_object_slot_store_jp(&source,0xcc02,0x84,0,13,
                ram,sizeof ram,&receipt));
    assert(!memcmp(ram,expected,sizeof ram) && !memcmp(&receipt,&before,sizeof receipt));
    /* Occupied candidate 5: $CD36 retries cursor $0D and advances it. */
    assert(theron_v1_scene_object_slot_store_jp(&source,0xd806,0x84,0,13,
                ram,sizeof ram,&receipt));
    assert(receipt.stage == 13 && receipt.next_cursor == 14 && receipt.index == 52);
    if (argc == 4) check_trace(argv[3], track, (size_t)length, md5, &source);
    track[0] ^= 1u;
    assert(!theron_v1_scene_object_slot_read_jp(track,(size_t)length,md5,&source));
    free(track);
    return 0;
}
