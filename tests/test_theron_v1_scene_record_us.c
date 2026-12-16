#include "theron_v1_scene_record_us.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path,"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long n = ftell(f);
    assert(n > 0 && !fseek(f,0,SEEK_SET));
    uint8_t *data = malloc((size_t)n);
    assert(data && fread(data,1,(size_t)n,f) == (size_t)n);
    fclose(f); *size = (size_t)n;
    return data;
}

int main(int argc, char **argv)
{
    assert(argc == 3 || argc == 4);
    size_t size, jp_size;
    uint8_t *us = read_file(argv[1],&size), *jp = read_file(argv[2],&jp_size);
    TheronV1SceneRecordSnapshotUS snapshot, old;
    memset(&snapshot,0xa5,sizeof snapshot); memcpy(&old,&snapshot,sizeof old);
    assert(!theron_v1_scene_record_snapshot_read_us(jp,jp_size,
        THERON_TRACK02_MD5_US_BIN,&snapshot));
    assert(!memcmp(&snapshot,&old,sizeof old));
    assert(!theron_v1_scene_record_snapshot_read_us(us,size,
        THERON_TRACK02_MD5_JP_BIN,&snapshot));
    assert(!memcmp(&snapshot,&old,sizeof old));
    assert(theron_v1_track02_raw_bytes_match_md5(us,size,THERON_TRACK02_MD5_US_BIN));
    assert(theron_v1_scene_record_snapshot_read_us(us,size,
        THERON_TRACK02_MD5_US_BIN,&snapshot));
    uint8_t *iso = NULL;
    size_t iso_size = 0;
    if (argc == 4) {
        TheronV1SceneRecordSnapshotUS projected;
        iso = read_file(argv[3], &iso_size);
        assert(!theron_v1_scene_record_snapshot_read_us(
            iso,iso_size,THERON_TRACK02_MD5_US_BIN,&projected));
        assert(theron_v1_scene_record_snapshot_read_us(
            iso,iso_size,THERON_TRACK02_MD5_US_ISO,&projected));
        assert(!memcmp(&snapshot,&projected,sizeof snapshot));
    }
    /* Independent values decoded from the US five-bit records. */
    static const uint16_t expected[8][3] = {
        {0x00af,0x05dc,0x0032},{0x00fa,0x05dc,0x00c8},
        {0x012c,0x0bb8,0x0064},{0x015e,0x09c4,0x0096},
        {0x0190,0x07d0,0x0032},{0x01c2,0x0abe,0x0000},
        {0x00c8,0x03e8,0x00b4},{0x0226,0x08ca,0x0078}
    };
    unsigned successes = 0;
    for (unsigned i = 0; i < 17u; ++i) {
        uint8_t table[64], reference[64], untouched[64];
        TheronV1SceneRecordReceipt result, direct, previous;
        memset(table,0xa5,sizeof table); memcpy(reference,table,sizeof table);
        memcpy(untouched,table,sizeof table);
        memset(&result,0xa5,sizeof result); memcpy(&previous,&result,sizeof result);
        bool ok = theron_v1_scene_record_snapshot_bounds_us(&snapshot,
            (uint16_t)(0x0800u+i),3,table,sizeof table,&result);
        assert(ok == (i < 8u));
        if (!ok) {
            assert(!memcmp(table,untouched,sizeof table));
            assert(!memcmp(&result,&previous,sizeof result));
            continue;
        }
        ++successes;
        assert(result.selected_handle == 0x0800u+i &&
            result.descriptor_address == 0x7723u + 4u*i &&
            result.descriptor_bank == 0x74 && result.followed == 0);
        for (unsigned j = 0; j < 3u; ++j) {
            unsigned off = 3u + 16u*j;
            assert(table[off] == (uint8_t)expected[i][j]);
            assert(table[off+4] == (uint8_t)(expected[i][j] >> 8u));
            assert(table[off+8] == table[off] && table[off+12] == table[off+4]);
        }
        assert(theron_v1_scene_record_bounds_from_handle_us(us,size,
            THERON_TRACK02_MD5_US_BIN,(uint16_t)(0x0800u+i),3,
            reference,sizeof reference,&direct));
        assert(!memcmp(table,reference,sizeof table));
        assert(direct.packed == result.packed &&
               direct.descriptor_address == result.descriptor_address);
        if (iso) {
            uint8_t projected_table[64];
            TheronV1SceneRecordReceipt projected_receipt;
            memset(projected_table,0xa5,sizeof projected_table);
            assert(theron_v1_scene_record_bounds_from_handle_us(
                iso,iso_size,THERON_TRACK02_MD5_US_ISO,(uint16_t)(0x0800u+i),
                3,projected_table,sizeof projected_table,&projected_receipt));
            assert(!memcmp(table,projected_table,sizeof table));
            assert(projected_receipt.packed == result.packed &&
                projected_receipt.descriptor_address == result.descriptor_address);
        }
    }
    assert(successes == 8u);
    uint8_t table[64], old_table[64];
    TheronV1SceneRecordReceipt receipt, old_receipt;
    memset(table,0xa5,sizeof table); memcpy(old_table,table,sizeof table);
    memset(&receipt,0xa5,sizeof receipt); memcpy(&old_receipt,&receipt,sizeof receipt);
    assert(!theron_v1_scene_record_snapshot_bounds_us(&snapshot,0x0400,3,
        table,46,&receipt));
    assert(!memcmp(table,old_table,sizeof table) &&
           !memcmp(&receipt,&old_receipt,sizeof receipt));
    assert(theron_v1_scene_record_snapshot_bounds_us(&snapshot,0x0400,3,
        table,sizeof table,&receipt));
    assert(receipt.selected_handle == 0x0800 && receipt.followed == 1 &&
           receipt.descriptor_address == 0x7723 && receipt.packed == 0);
    printf("PASS: %u US source bounds, 9 unavailable records, chain and identity checks\n",successes);
    free(iso); free(jp); free(us);
    return 0;
}
