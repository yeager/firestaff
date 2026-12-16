#include "theron_v1_scene_object_continuation.h"
#include "theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc != 3) return 2;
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
    TheronV1SceneObjectContinuationSource source;
    assert(theron_v1_scene_object_continuation_read_jp(track,(size_t)length,md5,&source));
    static const uint16_t handles[] = {0xd806,0xd807,0xd808};
    static const uint8_t fields[] = {0x84,0x96,0x90};
    static const uint8_t selectors[] = {0x35,0x2a,0x1f};
    static const uint8_t deltas[] = {0x10,0x05,0x06};
    for (unsigned i = 0; i < 3; ++i) {
        uint8_t record[4], geom[3];
        size_t user = 0x81800u + 13u * 0x2000u + ((0x69b4u+4u*i)&0x1fffu);
        assert(scene_media_copy_user(track,(size_t)length,md5,user,record,4));
        assert(record[2] == fields[i]);
        user = 0x81800u + 11u * 0x2000u +
               ((0x99b1u+3u*(record[2]&0x7fu))&0x1fffu);
        assert(scene_media_copy_user(track,(size_t)length,md5,user,geom,3));
        assert(geom[0] == deltas[i]);
        /* Controlled pointer bytes exercise carry and 16-bit wrapping. */
        for (unsigned direction = 0; direction < 4; ++direction) {
            uint8_t low[4] = {0xf8,0xf8,0xf8,0xf8};
            uint8_t high[4] = {0xff,0xff,0xff,0xff};
            TheronV1SceneObjectContinuation result;
            assert(theron_v1_scene_object_continue_jp(&source,handles[i],record[2],
                    direction,0xff,low,high,&result));
            assert(result.selector == selectors[i] && result.displacement == deltas[i]);
            assert(result.pointer_before == 0xfff8);
            assert(result.pointer_after == (uint16_t)(0xfff8u+deltas[i]));
            assert(result.direction == direction);
            for (unsigned d = 0; d < 4; ++d) {
                uint16_t value = (uint16_t)(low[d] | (uint16_t)high[d]<<8);
                assert(value == (d == direction ? result.pointer_after : 0xfff8u));
            }
        }
    }
    /* The cold JP trace observes these successive direction-zero pointers. */
    {
        uint8_t trace_low[4] = {0}, trace_high[4] = {0};
        static const uint16_t before_ptr[] = {0x0000,0x0010,0x0015};
        static const uint16_t after_ptr[] = {0x0010,0x0015,0x001b};
        for (unsigned i = 0; i < 3; ++i) {
            TheronV1SceneObjectContinuation receipt;
            assert(theron_v1_scene_object_continue_jp(&source,handles[i],fields[i],
                0,0,trace_low,trace_high,&receipt));
            assert(receipt.pointer_before == before_ptr[i]);
            assert(receipt.pointer_after == after_ptr[i]);
            assert(receipt.selector == selectors[i]);
        }
    }
    uint8_t low[4] = {1,2,3,4}, high[4] = {5,6,7,8};
    TheronV1SceneObjectContinuation result, before;
    memset(&result,0x55,sizeof result); before = result;
    assert(!theron_v1_scene_object_continue_jp(&source,0xd806,0x84,0,1,low,high,&result));
    assert(!theron_v1_scene_object_continue_jp(&source,0xd806,0x84,4,0,low,high,&result));
    assert(!theron_v1_scene_object_continue_jp(&source,0xcc02,0x84,0,0,low,high,&result));
    assert(low[0] == 1 && high[0] == 5 && !memcmp(&result,&before,sizeof result));
    track[0] ^= 1u;
    assert(!theron_v1_scene_object_continuation_read_jp(track,(size_t)length,md5,&source));
    free(track);
    return 0;
}
