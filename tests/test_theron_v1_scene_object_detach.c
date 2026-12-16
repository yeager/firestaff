#include "theron_v1_scene_object_detach.h"
#include "theron_v1_track02.h"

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
    if (!md5 || !(f=fopen(argv[2],"rb"))) return 2;
    if (fseek(f,0,SEEK_END)) { fclose(f); return 2; }
    long length=ftell(f);
    if (length<=0 || fseek(f,0,SEEK_SET)) { fclose(f); return 2; }
    uint8_t *track=malloc((size_t)length);
    if (!track || fread(track,1,(size_t)length,f)!=(size_t)length) {
        free(track); fclose(f); return 2;
    }
    fclose(f);
    TheronV1SceneObjectDetachSource source;
    assert(theron_v1_scene_object_detach_read_jp(track,(size_t)length,md5,&source));
    /* Format-only list snapshot representing the cold trace's three removals. */
    TheronV1SceneObjectLink links[] = {
        {0xcc02,0xd806}, {0xd806,0xd807}, {0xd807,0xd808}, {0xd808,0xfffe}
    };
    TheronV1SceneObjectDetachReceipt receipt;
    assert(theron_v1_scene_object_detach_jp(&source,0xcc02,0xd808,links,4,&receipt));
    assert(receipt.predecessor==2 && receipt.candidate==3 && receipt.successor==0xfffe);
    assert(links[2].next==0xfffe && links[3].next==0xfffe);
    assert(theron_v1_scene_object_detach_jp(&source,0xcc02,0xd807,links,4,&receipt));
    assert(receipt.predecessor==1 && receipt.candidate==2);
    assert(theron_v1_scene_object_detach_jp(&source,0xcc02,0xd806,links,4,&receipt));
    assert(receipt.predecessor==0 && receipt.candidate==1 && links[0].next==0xfffe);
    TheronV1SceneObjectLink other[]={{0x0401,0x9803},{0x1803,0x9806},{0x9806,0xffff}};
    assert(theron_v1_scene_object_detach_jp(&source,0x0401,0xd806,other,3,&receipt));
    assert(receipt.successor==0xffff && other[1].next==0xffff && other[2].next==0xfffe);
    TheronV1SceneObjectLink bad[]={{0xcc02,0xd806},{0xd806,0xcc02}};
    TheronV1SceneObjectLink before[2];
    memcpy(before,bad,sizeof bad);
    assert(!theron_v1_scene_object_detach_jp(&source,0xcc02,0xd807,bad,2,&receipt));
    assert(!theron_v1_scene_object_detach_jp(&source,0xcc02,0xcc02,bad,2,&receipt));
    assert(!memcmp(before,bad,sizeof bad));
    TheronV1SceneObjectLink duplicate[]={{0xcc02,0xd806},{0xd806,0xfffe},{0x1806,0xfffe}};
    assert(!theron_v1_scene_object_detach_jp(&source,0xcc02,0xd806,duplicate,3,&receipt));
    track[0]^=1u;
    assert(!theron_v1_scene_object_detach_read_jp(track,(size_t)length,md5,&source));
    free(track);
    return 0;
}
