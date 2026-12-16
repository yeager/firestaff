#include "theron_v1_bitmap_lookup_flow.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned seq, frame, bank, pc, a, x, y, p, mpr5;
    unsigned z21, z22, z92, z9b, z99, z9a;
    char indices[65], window[513];
} Row;

static unsigned nibble(char c)
{
    assert((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'));
    return c <= '9' ? (unsigned)(c - '0') : (unsigned)(c - 'a' + 10);
}

static void decode(const char *text, uint8_t *bytes, size_t count)
{
    assert(strlen(text) == count * 2);
    for (size_t i = 0; i < count; ++i)
        bytes[i] = (uint8_t)(nibble(text[2*i]) * 16 + nibble(text[2*i+1]));
}

static Row read_row(FILE *file, unsigned seq)
{
    char line[1024];
    Row r = {0};
    int end = 0;
    assert(fgets(line, sizeof line, file));
    int n = sscanf(line, "seq=%u frame=%u bank=%x pc=%x a=%x x=%x y=%x p=%x "
        "mpr5=%x zp21=%x zp22=%x zp92=%x zp9b=%x zp99=%x zp9a=%x "
        "indices=%64[0-9a-f] window=%512[0-9a-f]%n",
        &r.seq, &r.frame, &r.bank, &r.pc, &r.a, &r.x, &r.y, &r.p,
        &r.mpr5, &r.z21, &r.z22, &r.z92, &r.z9b, &r.z99, &r.z9a,
        r.indices, r.window, &end);
    assert(n == 17 && end && line[end] == '\n' && line[end+1] == 0);
    assert(r.seq == seq && r.bank == 0x69 && r.a <= 255 && r.x <= 255 &&
        r.y <= 255 && r.p <= 255 && r.z21 <= 255 && r.z22 <= 255 &&
        r.z92 <= 255 && r.z9b <= 255 && r.z99 <= 255 && r.z9a <= 255);
    assert(strlen(r.indices) == 64 && strlen(r.window) == 512);
    return r;
}

typedef struct {
    uint16_t address[16], word[16];
    unsigned count;
} Writes;

static void observe(void *context, uint16_t address, uint16_t word)
{
    Writes *w = context;
    assert(w->count < 16);
    w->address[w->count] = address;
    w->word[w->count++] = word;
}

typedef struct {
    uint8_t zp[256], window[256];
} BusState;

static uint8_t bus_read(void *context, uint16_t address)
{
    BusState *s = context;
    if (address >= 0x2000u && address < 0x2100u) return s->zp[address-0x2000u];
    assert(address >= 0xa000u && address < 0xa100u);
    return s->window[address-0xa000u];
}

static void bus_write(void *context, uint16_t address, uint8_t value)
{
    BusState *s = context;
    assert(address >= 0x2000u && address < 0x2100u);
    s->zp[address-0x2000u] = value;
}

static void same_inputs(const Row *a, const Row *b)
{
    assert(a->frame == b->frame && a->mpr5 == b->mpr5);
    assert(a->z21 == b->z21 && a->z22 == b->z22 && a->z92 == b->z92 &&
        a->z9b == b->z9b);
    assert(!strcmp(a->indices, b->indices) && !strcmp(a->window, b->window));
}

int main(int argc, char **argv)
{
    if (argc != 2 || !getenv("FIRESTAFF_THERON_TRACK02_JP_RAW")) return 77;
    const char *path = getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    FILE *media_file = fopen(path, "rb");
    assert(media_file && !fseek(media_file, 0, SEEK_END));
    long length = ftell(media_file);
    assert(length > 0 && !fseek(media_file, 0, SEEK_SET));
    uint8_t *media = malloc((size_t)length);
    assert(media && fread(media, 1, (size_t)length, media_file) == (size_t)length);
    fclose(media_file);
    assert(theron_v1_track02_raw_bytes_match_md5(media, (size_t)length,
        THERON_TRACK02_MD5_JP_BIN));
    FILE *file = fopen(argv[1], "r");
    assert(file);
    Row first = read_row(file, 0), second = read_row(file, 1);
    /* The trace starts with an incomplete entry and is hash-gated by the
     * wrapper. It is not evidence for the unmasked branch. */
    assert(first.frame == 4231 && first.pc == 0xc6ec && second.pc == 0xc71a);
    Theron_V1_VdcDevice *device = malloc(sizeof *device);
    assert(device);
    unsigned seq = 2, transactions = 0;
    while (seq < 8192) {
        Row entry = read_row(file, seq++);
        assert(entry.pc == 0xc6ec && !(entry.z9b & 1) && !(entry.p & 8));
        assert(entry.mpr5 == 0x69 || entry.mpr5 == 0x71);
        BusState state = {0};
        uint8_t *zp = state.zp, *window = state.window, rom[256];
        decode(entry.indices, zp + 0x62, 32);
        decode(entry.window, window, 256);
        size_t offset = 0x81800u + (entry.mpr5 - 0x68u) * 8192u;
        assert(scene_media_copy_user(media, (size_t)length, THERON_TRACK02_MD5_JP_BIN,
            offset, rom, sizeof rom) && !memcmp(window, rom, sizeof rom));
        zp[0x21] = (uint8_t)entry.z21; zp[0x22] = (uint8_t)entry.z22;
        zp[0x92] = (uint8_t)entry.z92; zp[0x9b] = (uint8_t)entry.z9b;
        zp[0x99] = (uint8_t)entry.z99; zp[0x9a] = (uint8_t)entry.z9a;
        theron_v1_vdc_device_init(device);
        Writes writes = {0};
        theron_v1_vdc_device_set_vwr_observer(device, observe, &writes);
        TheronV1BitmapBlockBus bus = {&state, bus_read, bus_write, NULL};
        assert(theron_v1_bitmap_lookup_flow(device, &bus, (entry.p & 8u) != 0));
        assert(writes.count == 16);
        Row loop = read_row(file, seq++);
        same_inputs(&entry, &loop);
        assert(loop.pc == 0xc956 && loop.z99 == zp[0x99] && loop.z9a == zp[0x9a]);
        for (unsigned i = 0; i < 16; ++i) {
            Row lo = read_row(file, seq++), hi = read_row(file, seq++);
            same_inputs(&entry, &lo); same_inputs(&entry, &hi);
            unsigned x = i & 7u, base = i < 8 ? 0x62u : 0x72u;
            assert(lo.pc == (i < 8 ? 0xc95c : 0xc972));
            assert(hi.pc == (i < 8 ? 0xc964 : 0xc97a));
            assert(lo.x == x && hi.x == x);
            assert(lo.y == zp[base+x] && hi.y == zp[base+8u+x]);
            assert(writes.word[i] == (lo.a | hi.a << 8u));
            assert(writes.address[i] == (uint16_t)(((entry.z22 << 8) |
                (uint8_t)(entry.z21 + entry.z92)) + i));
        }
        Row end = read_row(file, seq++);
        same_inputs(&entry, &end);
        assert(end.pc == 0xc71a && end.x == 8u && end.y == zp[0x81] &&
            end.a == window[zp[0x81]] && end.z99 == zp[0x99] && end.z9a == zp[0x9a]);
        ++transactions;
    }
    assert(seq == 8192 && transactions == 234 && fgetc(file) == EOF && !ferror(file));
    fclose(file); free(device); free(media);
    puts("PASS: 234 cold JP source executions, 3744 VWR words");
    return 0;
}
