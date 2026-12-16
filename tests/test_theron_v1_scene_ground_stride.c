#include "theron_v1_scene_ground_stride.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int run(const char *path, const char *md5)
{
    FILE *f = fopen(path, "rb");
    if (!f || fseek(f, 0, SEEK_END)) return 1;
    long n = ftell(f);
    if (n <= 0 || fseek(f, 0, SEEK_SET)) return 1;
    uint8_t *media = malloc((size_t)n);
    if (!media || fread(media, 1, (size_t)n, f) != (size_t)n) return 1;
    fclose(f);
    TheronV1SceneGroundStrideSource source, before;
    assert(theron_v1_scene_ground_stride_read(media, (size_t)n, md5, &source));
    before = source;
    media[0] ^= 1;
    assert(!theron_v1_scene_ground_stride_read(media, (size_t)n, md5, &source));
    assert(!memcmp(&source, &before, sizeof source));
    media[0] ^= 1;
    uint8_t seed[256];
    size_t base = scene_media_jp(md5) ? 0x81800u : 0x82000u;
    assert(scene_media_copy_user(media, (size_t)n, md5, base + 8192u,
                                 seed, sizeof seed));
    for (unsigned a = 0; a < 256; ++a) for (unsigned b = 0; b < 256; ++b) {
        uint8_t zp[256], expected[256], accumulator = 0;
        memcpy(zp, seed, sizeof zp);
        zp[0x20] = (uint8_t)a; zp[0xa0] = (uint8_t)b; zp[0xa1] = (uint8_t)(a ^ b);
        zp[0x21] = (uint8_t)b; zp[0x22] = (uint8_t)a;
        zp[0x96] = (uint8_t)(a + b); zp[0x92] = 0;
        memcpy(expected, zp, sizeof zp);
        if (a >= 0xc8) {
            unsigned next = a + b;
            expected[0x20] = 0;
            expected[0xa0] = (uint8_t)next;
            expected[0xa1] = (uint8_t)(expected[0xa1] + (next >> 8));
        }
        unsigned address = a * 256u + b;
        int delta = (int)expected[0x96];
        if (delta >= 128) delta -= 256;
        uint16_t next = (uint16_t)((int)address + delta);
        expected[0x21] = (uint8_t)next; expected[0x22] = (uint8_t)(next >> 8);
        assert(theron_v1_scene_ground_stride_execute(&source, zp, sizeof zp, 0, &accumulator));
        assert(accumulator == expected[0x21] && !memcmp(zp, expected, sizeof zp));
    }
    uint8_t zp[256], saved[256], accumulator = 0x55;
    memcpy(zp, seed, sizeof zp); zp[0x92] = 0;
    memcpy(saved, zp, sizeof zp);
    assert(!theron_v1_scene_ground_stride_execute(&source, zp, 255, 0, &accumulator));
    assert(!theron_v1_scene_ground_stride_execute(&source, zp, 256, 8, &accumulator));
    assert(!memcmp(zp, saved, sizeof zp) && accumulator == 0x55);
    zp[0x92] = 1; saved[0x92] = 1;
    assert(!theron_v1_scene_ground_stride_execute(&source, zp, 256, 0, &accumulator));
    assert(!memcmp(zp, saved, sizeof zp) && accumulator == 0x55);
    free(media);
    return 0;
}


typedef struct {
    unsigned seq, frame, bank, pc, sp, a, x, y, p;
    unsigned z20, z21, z22, z92, z96, za0, za1;
} TraceRow;

static TraceRow trace_row(FILE *file, unsigned seq)
{
    char line[256];
    TraceRow r = {0};
    int end = 0;
    assert(fgets(line, sizeof line, file));
    int n = sscanf(line, "seq=%u frame=%u bank=%x pc=%x s=%x a=%x x=%x y=%x p=%x "
        "z20=%x z21=%x z22=%x z92=%x z96=%x za0=%x za1=%x%n",
        &r.seq, &r.frame, &r.bank, &r.pc, &r.sp, &r.a, &r.x, &r.y, &r.p,
        &r.z20, &r.z21, &r.z22, &r.z92, &r.z96, &r.za0, &r.za1, &end);
    assert(n == 16 && end && line[end] == '\n' && line[end+1] == 0);
    assert(r.seq == seq && r.bank == 0x69 && r.z20 < 256 && r.z21 < 256 &&
        r.z22 < 256 && r.z92 < 256 && r.z96 < 256 && r.za0 < 256 && r.za1 < 256);
    return r;
}

static int trace_test(const char *trace_path)
{
    const char *path = getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    if (!path) return 77;
    FILE *f = fopen(path, "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long n = ftell(f);
    assert(n > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *media = malloc((size_t)n);
    assert(media && fread(media, 1, (size_t)n, f) == (size_t)n);
    fclose(f);
    TheronV1SceneGroundStrideSource source;
    assert(theron_v1_scene_ground_stride_read(media, (size_t)n,
        THERON_TRACK02_MD5_JP_BIN, &source));
    free(media);
    f = fopen(trace_path, "r");
    assert(f);
    unsigned seq = 0;
    while (1) {
        int c = fgetc(f);
        if (c == EOF) break;
        assert(ungetc(c, f) != EOF);
        TraceRow entry = trace_row(f, seq++), end = trace_row(f, seq++);
        assert(entry.pc == 0xc71a && end.pc == 0xc747 && entry.z92 == 0 &&
            end.z92 == 0 && entry.frame == end.frame && entry.sp == end.sp &&
            entry.x == end.x && entry.y == end.y && !(entry.p & 8));
        uint8_t zp[256] = {0}, a = 0;
        zp[0x20] = (uint8_t)entry.z20; zp[0x21] = (uint8_t)entry.z21;
        zp[0x22] = (uint8_t)entry.z22; zp[0x92] = (uint8_t)entry.z92;
        zp[0x96] = (uint8_t)entry.z96; zp[0xa0] = (uint8_t)entry.za0;
        zp[0xa1] = (uint8_t)entry.za1;
        assert(theron_v1_scene_ground_stride_execute(&source, zp, sizeof zp,
                                                     (uint8_t)entry.p, &a));
        assert(a == end.a && zp[0x20] == end.z20 && zp[0x21] == end.z21 &&
            zp[0x22] == end.z22 && zp[0x96] == end.z96 &&
            zp[0xa0] == end.za0 && zp[0xa1] == end.za1);
    }
    assert(!ferror(f) && seq == 768);
    fclose(f);
    printf("PASS: %u cold JP $C71A continuations\n", seq / 2);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 2) return trace_test(argv[1]);
    if (argc != 1) return 1;
    const char *paths[] = {getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"), getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[] = {THERON_TRACK02_MD5_JP_BIN, THERON_TRACK02_MD5_JP_ISO,
                         THERON_TRACK02_MD5_US_BIN, THERON_TRACK02_MD5_US_ISO};
    unsigned tested = 0;
    for (unsigned i = 0; i < 4; ++i) if (paths[i]) {
        if (run(paths[i], ids[i])) return 1;
        ++tested;
    }
    if (!tested) { puts("SKIP: private Track 02 media not staged"); return 77; }
    puts("PASS: source $C71A zero-$92 continuation");
    return 0;
}
