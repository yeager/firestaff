#include "theron_v1_scene_record_chain.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    assert(argc == 3);
    FILE *f = fopen(argv[1], "rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw = malloc((size_t)length);
    assert(raw && fread(raw,1,(size_t)length,f) == (size_t)length);
    fclose(f);
    uint8_t a[64], b[64];
    TheronV1SceneRecordReceipt r, unchanged;
    memset(a,0xa5,sizeof a); memcpy(b,a,sizeof b);
    memset(&r,0xa5,sizeof r); memcpy(&unchanged,&r,sizeof r);
    if (!strcmp(argv[2],"f23601102138f87c33025877767ebf76")) {
        assert(!theron_v1_scene_record_bounds_from_handle_jp(raw,(size_t)length,
            argv[2],0x0400,0,a,sizeof a,&r));
        assert(!memcmp(a,b,sizeof a) && !memcmp(&r,&unchanged,sizeof r));
        free(raw);
        puts("PASS: US source outside JP chain mapping");
        return 0;
    }
    assert(theron_v1_scene_record_bounds_from_handle_jp(raw,(size_t)length,
        argv[2],0x0400,0,a,sizeof a,&r));
    assert(r.selected_handle == 0x0800 && r.descriptor_bank == 0x74 &&
        r.descriptor_address == 0x774f && r.packed == 0 && r.followed == 1);
    assert(a[0] == 0xaf && a[4] == 0 && a[16] == 0xdc && a[20] == 5 &&
        a[32] == 0x32 && a[36] == 0);
    assert(theron_v1_scene_record_bounds_from_handle_jp(raw,(size_t)length,
        argv[2],0x0800,0,b,sizeof b,&r));
    assert(r.followed == 0 && !memcmp(a,b,sizeof a));
    memset(a,0xa5,sizeof a); memset(b,0xa5,sizeof b);
    memcpy(&r,&unchanged,sizeof r);
    assert(!theron_v1_scene_record_bounds_from_handle_jp(raw,(size_t)length,
        argv[2],0xfffe,0,a,sizeof a,&r));
    assert(!theron_v1_scene_record_bounds_from_handle_jp(raw,(size_t)length,
        argv[2],0x1000,0,a,sizeof a,&r));
    assert(!theron_v1_scene_record_bounds_from_handle_jp(raw,(size_t)length,
        argv[2],0x0400,0,a,44,&r));
    assert(!memcmp(a,b,sizeof a) && !memcmp(&r,&unchanged,sizeof r));
    free(raw);
    puts("PASS: authenticated JP scene handle chain to bounds");
    return 0;
}
