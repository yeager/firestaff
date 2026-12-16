#include "theron_v1_scene_assets.h"
#include "theron_v1_compact_font.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long n = ftell(f);
    assert(n > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *data = malloc((size_t)n);
    assert(data && fread(data, 1, (size_t)n, f) == (size_t)n);
    fclose(f);
    *size = (size_t)n;
    return data;
}

int main(int argc, char **argv)
{
    size_t bin_size, iso_size;
    assert(argc == 3);
    uint8_t *bin = read_file(argv[1], &bin_size);
    uint8_t *iso = read_file(argv[2], &iso_size);
    TheronV1SceneAssets ba, ia;
    TheronV1CompactFont bf, inf;
    memset(&ba, 0, sizeof ba); memset(&ia, 0, sizeof ia);
    memset(&bf, 0, sizeof bf); memset(&inf, 0, sizeof inf);
    assert(theron_v1_scene_assets_read(bin, bin_size, THERON_TRACK02_MD5_US_BIN, &ba));
    assert(theron_v1_scene_assets_read(iso, iso_size, THERON_TRACK02_MD5_US_ISO, &ia));
    assert(ba.ready && ia.ready);
    assert(!ba.object_selector_ready && !ia.object_selector_ready);
    assert(!strcmp(ba.track02_md5, THERON_TRACK02_MD5_US_BIN));
    assert(!strcmp(ia.track02_md5, THERON_TRACK02_MD5_US_ISO));
    memcpy(ia.track02_md5, ba.track02_md5, sizeof ia.track02_md5);
    assert(!memcmp(&ba.initial, &ia.initial, sizeof ba.initial));
    assert(!memcmp(&ba.stage_bands, &ia.stage_bands, sizeof ba.stage_bands));
    assert(!memcmp(&ba.draw_dispatch, &ia.draw_dispatch, sizeof ba.draw_dispatch));
    assert(!memcmp(&ba.neighbors, &ia.neighbors, sizeof ba.neighbors));
    assert(!memcmp(&ba.surfaces, &ia.surfaces, sizeof ba.surfaces));
    assert(!memcmp(&ba, &ia, sizeof ba));
    assert(theron_v1_compact_font_read(bin, bin_size, THERON_TRACK02_MD5_US_BIN, &bf));
    assert(theron_v1_compact_font_read(iso, iso_size, THERON_TRACK02_MD5_US_ISO, &inf));
    assert(bf.ready && inf.ready && !memcmp(bf.rows, inf.rows, sizeof bf.rows));
    TheronV1SceneAssets old_assets = ia;
    TheronV1CompactFont old_font = inf;
    /* An unrelated byte still invalidates the complete image identity. */
    iso[iso_size - 1] ^= 1;
    assert(!theron_v1_scene_assets_read(iso, iso_size, THERON_TRACK02_MD5_US_ISO, &ia));
    assert(!theron_v1_compact_font_read(iso, iso_size, THERON_TRACK02_MD5_US_ISO, &inf));
    assert(!memcmp(&ia, &old_assets, sizeof ia));
    assert(!memcmp(&inf, &old_font, sizeof inf));
    assert(!theron_v1_scene_assets_read(bin, bin_size, THERON_TRACK02_MD5_US_ISO, &ia));
    assert(!theron_v1_scene_assets_read(iso, iso_size - 1, THERON_TRACK02_MD5_US_ISO, &ia));
    free(bin); free(iso);
    puts("PASS: authenticated US BIN and ISO retained scene assets and font parity");
    return 0;
}
