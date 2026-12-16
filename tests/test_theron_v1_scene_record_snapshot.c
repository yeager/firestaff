#include "theron_v1_scene_record_snapshot.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void compare_receipts(const TheronV1SceneRecordReceipt *a,
    const TheronV1SceneRecordReceipt *b)
{
    assert(a->selected_handle == b->selected_handle &&
        a->descriptor_address == b->descriptor_address &&
        a->descriptor_bank == b->descriptor_bank &&
        a->packed == b->packed && a->followed == b->followed);
}

int main(int argc, char **argv)
{
    assert(argc == 3);
    FILE *f = fopen(argv[1],"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw = malloc((size_t)length);
    assert(raw && fread(raw,1,(size_t)length,f) == (size_t)length);
    fclose(f);
    TheronV1SceneRecordSnapshot snapshot, before;
    memset(&snapshot,0xa5,sizeof snapshot);
    memcpy(&before,&snapshot,sizeof before);
    if (!strcmp(argv[2],"f23601102138f87c33025877767ebf76")) {
        assert(!theron_v1_scene_record_snapshot_read_jp(raw,(size_t)length,
            argv[2],&snapshot));
        assert(!memcmp(&before,&snapshot,sizeof snapshot));
        free(raw);
        puts("PASS: US source outside JP snapshot mapping");
        return 0;
    }
    assert(theron_v1_scene_record_snapshot_read_jp(raw,(size_t)length,
        argv[2],&snapshot));
    before = snapshot;
    assert(!theron_v1_scene_record_snapshot_read_jp(raw,32,argv[2],&snapshot));
    assert(!memcmp(&before,&snapshot,sizeof snapshot));
    uint16_t handles[18];
    handles[0] = 0x0400;
    for (unsigned i = 0; i < 17; ++i) handles[i+1] = (uint16_t)(0x0800u+i);
    unsigned matched = 0;
    for (unsigned i = 0; i < 18; ++i) {
        uint8_t a[64], b[64];
        TheronV1SceneRecordReceipt ra, rb;
        memset(a,0xa5,sizeof a); memcpy(b,a,sizeof b);
        bool projected = theron_v1_scene_record_snapshot_bounds(&snapshot,
            handles[i],3,a,sizeof a,&ra);
        bool original = theron_v1_scene_record_bounds_from_handle_jp(raw,
            (size_t)length,argv[2],handles[i],3,b,sizeof b,&rb);
        assert(projected == original);
        if (projected) {
            assert(!memcmp(a,b,sizeof a));
            compare_receipts(&ra,&rb);
            ++matched;
        }
    }
    assert(matched > 1);
    free(raw);
    uint8_t table[64], expected[64];
    TheronV1SceneRecordReceipt r, old;
    memset(table,0xa5,sizeof table); memcpy(expected,table,sizeof table);
    memset(&r,0xa5,sizeof r); memcpy(&old,&r,sizeof old);
    assert(theron_v1_scene_record_snapshot_bounds(&snapshot,0x0400,0,
        table,sizeof table,&r));
    assert(r.selected_handle == 0x0800 && r.descriptor_address == 0x774f &&
        r.packed == 0 && r.followed == 1 && table[0] == 0xaf);
    memcpy(table,expected,sizeof table); memcpy(&r,&old,sizeof r);
    assert(!theron_v1_scene_record_snapshot_bounds(&snapshot,0xfffe,0,
        table,sizeof table,&r));
    assert(!theron_v1_scene_record_snapshot_bounds(&snapshot,0x0811,0,
        table,sizeof table,&r));
    assert(!theron_v1_scene_record_snapshot_bounds(&snapshot,0x0400,0,
        table,44,&r));
    snapshot.tag = 0;
    assert(!theron_v1_scene_record_snapshot_bounds(&snapshot,0x0400,0,
        table,sizeof table,&r));
    assert(!memcmp(table,expected,sizeof table) && !memcmp(&r,&old,sizeof r));
    printf("PASS: retained JP scene snapshot, %u source comparisons, %zu bytes\n",
        matched,sizeof snapshot);
    return 0;
}
