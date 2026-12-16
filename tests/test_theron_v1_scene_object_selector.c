#include "theron_v1_scene_object_selector.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    FILE *f;
    long length;
    uint8_t *bytes;
    const char *md5;
    TheronV1SceneObjectSelectorSource source, unchanged;
    TheronV1SceneObjectSelector result, before;
    static const uint8_t expected_descriptors[3][5] = {
        {0x35,0x06,0x00,0x20,0x04}, {0x2a,0x12,0x00,0x10,0x04},
        {0x1f,0x11,0x00,0x08,0x04}
    };
    static const uint8_t expected_slots[] = {5,4,3};
    static const struct {
        uint16_t handle, address;
        uint8_t field, index, selector;
    } cases[] = {
        {0xd806,0x7c4c,0x84,0x49,0x35},
        {0xd807,0x7c97,0x96,0x5b,0x2a},
        {0xd808,0x7c79,0x90,0x55,0x1f},
    };
    if (argc != 3) return 2;
    md5 = !strcmp(argv[1],"iso") ? THERON_TRACK02_MD5_JP_ISO :
          !strcmp(argv[1],"bin") ? THERON_TRACK02_MD5_JP_BIN : NULL;
    if (!md5 || !(f = fopen(argv[2],"rb"))) return 2;
    if (fseek(f,0,SEEK_END) || (length = ftell(f)) <= 0 ||
        fseek(f,0,SEEK_SET)) { fclose(f); return 2; }
    bytes = malloc((size_t)length);
    if (!bytes || fread(bytes,1,(size_t)length,f) != (size_t)length) {
        free(bytes); fclose(f); return 2;
    }
    fclose(f);
    assert(theron_v1_scene_object_selector_read(bytes,(size_t)length,md5,&source));
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        assert(theron_v1_scene_object_selector_resolve(&source,cases[i].handle,
                                                       cases[i].field,&result));
        assert(result.descriptor_address == cases[i].address);
        assert(result.table_index == cases[i].index);
        assert(result.selector == cases[i].selector);
        assert(!memcmp(result.descriptor,expected_descriptors[i],5));
        uint8_t slot = 0xff;
        assert(theron_v1_scene_object_selector_slot(&source,&result,true,&slot));
        assert(slot == expected_slots[i]);
        slot = 0xff;
        assert(!theron_v1_scene_object_selector_slot(&source,&result,false,&slot));
        assert(slot == 0xff);
        TheronV1SceneObjectSelector corrupt = result;
        corrupt.descriptor[3] ^= 1u;
        assert(!theron_v1_scene_object_selector_slot(&source,&corrupt,true,&slot));
        assert(slot == 0xff);
        /* The record field's high bit is excluded by $5262. */
        assert(theron_v1_scene_object_selector_resolve(&source,cases[i].handle,
                                        cases[i].field ^ 0x80,&result));
        assert(result.selector == cases[i].selector);
    }
    memset(&result,0x5a,sizeof result);
    before = result;
    assert(!theron_v1_scene_object_selector_resolve(&source,0xd400,0x84,&result));
    assert(!memcmp(&result,&before,sizeof result));
    unsigned rejected = 0, accepted = 0;
    for (unsigned i = 0; i < 128; ++i) {
        bool ok = theron_v1_scene_object_selector_resolve(&source,0xd806,
                                                          (uint8_t)i,&result);
        switch (source.selectors[i]) {
        case 0x00: case 0x04: case 0x08: case 0x0a: case 0x0c:
        case 0x0e: case 0x40: case 0xfa: case 0xff:
            assert(!ok);
            break;
        default: assert(ok == (source.available[i] != 0)); break;
        }
        if (ok) ++accepted; else ++rejected;
    }
    assert(accepted && rejected);
    unchanged = source;
    bytes[(size_t)length / 2] ^= 1u;
    assert(!theron_v1_scene_object_selector_read(bytes,(size_t)length,md5,&source));
    assert(!memcmp(&source,&unchanged,sizeof source));
    free(bytes);
    return 0;
}
