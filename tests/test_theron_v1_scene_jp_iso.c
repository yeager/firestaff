#include "theron_v1_scene_assets.h"
#include "theron_v1_compact_font.h"
#include "theron_v1_scene_record_snapshot.h"
#include "theron_v1_track02.h"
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
    fclose(f);
    *size = (size_t)n;
    return data;
}

int main(int argc, char **argv)
{
    assert(argc == 3);
    size_t bin_size, iso_size;
    uint8_t *bin = read_file(argv[1], &bin_size);
    uint8_t *iso = read_file(argv[2], &iso_size);
    TheronV1SceneAssets ba, ia;
    TheronV1CompactFont bf, inf;
    TheronV1SceneRecordSnapshot bs, is;
    memset(&ba,0,sizeof ba); memset(&ia,0,sizeof ia);
    memset(&bf,0,sizeof bf); memset(&inf,0,sizeof inf);
    memset(&bs,0,sizeof bs); memset(&is,0,sizeof is);
    assert(theron_v1_scene_assets_read(bin,bin_size,THERON_TRACK02_MD5_JP_BIN,&ba));
    assert(theron_v1_scene_assets_read(iso,iso_size,THERON_TRACK02_MD5_JP_ISO,&ia));
    assert(ba.ready && ia.ready);
    assert(ba.object_selector_ready && ia.object_selector_ready);
    assert(!strcmp(ba.track02_md5,THERON_TRACK02_MD5_JP_BIN));
    assert(!strcmp(ia.track02_md5,THERON_TRACK02_MD5_JP_ISO));
    memcpy(ia.track02_md5,ba.track02_md5,sizeof ia.track02_md5);
    assert(!memcmp(&ba,&ia,sizeof ba));
    assert(theron_v1_compact_font_read(bin,bin_size,THERON_TRACK02_MD5_JP_BIN,&bf));
    assert(theron_v1_compact_font_read(iso,iso_size,THERON_TRACK02_MD5_JP_ISO,&inf));
    assert(bf.ready && inf.ready && !memcmp(bf.rows,inf.rows,sizeof bf.rows));
    assert(theron_v1_scene_record_snapshot_read_jp(bin,bin_size,
        THERON_TRACK02_MD5_JP_BIN,&bs));
    assert(theron_v1_scene_record_snapshot_read_jp(iso,iso_size,
        THERON_TRACK02_MD5_JP_ISO,&is));
    assert(!memcmp(bs.entries,is.entries,sizeof bs.entries));
    assert(!memcmp(bs.bounds,is.bounds,sizeof bs.bounds));
    assert(!memcmp(bs.valid_bounds,is.valid_bounds,sizeof bs.valid_bounds));
    assert(bs.tag == is.tag);
    /* A changed byte outside every retained window must still be rejected. */
    iso[iso_size-1] ^= 1;
    TheronV1SceneAssets old_assets = ia;
    TheronV1CompactFont old_font = inf;
    TheronV1SceneRecordSnapshot old_snapshot = is;
    assert(!theron_v1_scene_assets_read(iso,iso_size,THERON_TRACK02_MD5_JP_ISO,&ia));
    assert(!theron_v1_compact_font_read(iso,iso_size,THERON_TRACK02_MD5_JP_ISO,&inf));
    assert(!theron_v1_scene_record_snapshot_read_jp(iso,iso_size,
        THERON_TRACK02_MD5_JP_ISO,&is));
    assert(!memcmp(&ia,&old_assets,sizeof ia));
    assert(!memcmp(&inf,&old_font,sizeof inf));
    assert(!memcmp(&is,&old_snapshot,sizeof is));
    assert(!theron_v1_scene_assets_read(bin,bin_size,THERON_TRACK02_MD5_JP_ISO,&ia));
    free(bin); free(iso);
    uint8_t b[64] = {0}, i[64] = {0};
    TheronV1SceneRecordReceipt br, ir;
    assert(theron_v1_scene_record_snapshot_bounds(&bs,0x0400,3,b,sizeof b,&br));
    assert(theron_v1_scene_record_snapshot_bounds(&is,0x0400,3,i,sizeof i,&ir));
    assert(!memcmp(b,i,sizeof b) && br.packed == ir.packed &&
        br.descriptor_address == ir.descriptor_address);
    puts("PASS: authenticated JP CUE ISO and raw BIN retained scene/font/snapshot parity");
    return 0;
}
