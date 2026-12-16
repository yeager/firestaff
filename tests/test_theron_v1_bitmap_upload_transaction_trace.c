#include "theron_v1_bitmap_upload_transaction.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    unsigned frame, pc, b1, ba, ad, b8, a7, a8, a9, b7, dst;
    uint8_t buffer[32];
} Snapshot;
typedef struct { unsigned frame, src, dst, select, mawr, next, cr, value; } Upload;
typedef struct {
    uint8_t bytes[65536];
    unsigned commits, writes;
    uint16_t write_address[128];
    uint8_t write_value[128];
    uint16_t address[16], word[16];
    int invalid;
} Fixture;

static Fixture bus_state;
static Theron_V1_VdcDevice device;

static uint8_t read_byte(void *context, uint16_t address)
{
    return ((Fixture *)context)->bytes[address];
}

static void write_byte(void *context, uint16_t address, uint8_t value)
{
    Fixture *f = context;
    if (f->writes >= 128) { f->invalid = 1; return; }
    f->write_address[f->writes] = address;
    f->write_value[f->writes++] = value;
    f->bytes[address] = value;
}

static void commit(void *context, uint16_t address, uint16_t word)
{
    Fixture *f = context;
    if (f->commits >= 16) { f->invalid = 1; return; }
    f->address[f->commits] = address;
    f->word[f->commits++] = word;
}

static int snapshot(const char *line, Snapshot *s)
{
    char hex[65] = {0};
    if (sscanf(line, "snapshot frame=%u pc=%x b1=%x ba=%x ad=%x b8=%x "
                     "a7=%x a8=%x a9=%x b7=%x dst=%x buffer=%64[0-9a-f]",
        &s->frame,&s->pc,&s->b1,&s->ba,&s->ad,&s->b8,&s->a7,&s->a8,
        &s->a9,&s->b7,&s->dst,hex) != 12 || strlen(hex) != 64 ||
        s->b1 > 255 || s->ba > 255 || s->ad > 255 || s->b8 > 255 ||
        s->a7 > 255 || s->a8 > 255 || s->a9 > 255 || s->b7 > 255 ||
        s->dst > 65535 || s->frame < 4231 || s->frame > 4233) return 0;
    for (unsigned i = 0; i < 32; ++i) {
        unsigned value;
        if (sscanf(hex + 2*i, "%2x", &value) != 1) return 0;
        s->buffer[i] = (uint8_t)value;
    }
    return 1;
}

static int replay(const Snapshot *start, const Snapshot *merged,
                  const Snapshot *final, const Upload rows[32])
{
    static const unsigned increments[] = {1, 32, 64, 128};
    unsigned inc = increments[(rows[0].cr >> 11u) & 3u];
    if (start->dst >= 0x8000 || final->dst != start->dst) return 0;
    memset(&bus_state, 0, sizeof bus_state);
    theron_v1_vdc_device_init(&device);
    device.ports.registers[5] = (uint16_t)rows[0].cr;
    theron_v1_vdc_device_set_vwr_observer(&device, commit, &bus_state);
    uint8_t *m = bus_state.bytes;
    m[0x20b1] = (uint8_t)start->b1;
    m[0x20ba] = (uint8_t)start->ba;
    m[0x20ad] = (uint8_t)start->ad;
    m[0x20b8] = (uint8_t)start->b8;
    m[0x20a7] = (uint8_t)start->a7;
    m[0x20a8] = (uint8_t)start->a8;
    m[0x20a9] = (uint8_t)start->a9;
    m[0x20b7] = (uint8_t)start->b7;
    m[0x20b4] = (uint8_t)start->dst;
    m[0x20b5] = (uint8_t)(start->dst >> 8u);
    memcpy(m + 0x2062, start->buffer, 32);
    if (merged) {
        if (merged->dst != start->dst) return 0;
        for (unsigned i = 0; i < 32; ++i) {
            unsigned address = ((start->dst + (i / 2u) * inc) & 0x7fffu) * 2u + (i & 1u);
            device.vram[address] = merged->buffer[i];
        }
    }
    TheronV1BitmapBlockBus bus = {&bus_state, read_byte, write_byte, NULL};
    if (!theron_v1_bitmap_upload_transaction(&device, &bus, false) ||
        memcmp(m + 0x2062, final->buffer, 32) ||
        m[0x20a7] != final->a7 || m[0x20a8] != final->a8 ||
        m[0x20a9] != final->a9 || device.ports.selected != 2 ||
        bus_state.invalid || bus_state.commits != 16) return 0;
    /* Distinguish a real readback from a no-op on an all-zero tile.
     * The source optionally stores $A7, then reads 32 ports into the bus,
     * writes the masks, and finally mutates the selected plane bytes. */
    unsigned w = 0;
    int latch = !(start->b1 | start->ba) && start->ad >= 8 && start->b8 >= 8;
    if (latch) {
        if (w >= bus_state.writes || bus_state.write_address[w] != 0x20a7 ||
            bus_state.write_value[w] != (uint8_t)(start->a7 | 1u)) return 0;
        ++w;
    }
    if (merged) {
        for (unsigned i = 0; i < 32; ++i, ++w)
            if (w >= bus_state.writes || bus_state.write_address[w] != 0x2062u + i ||
                bus_state.write_value[w] != merged->buffer[i]) return 0;
        uint8_t left = (uint8_t)(0xffu >> start->b1);
        uint16_t mask_addresses[4] = {0x20a9, 0x20a8, 0x20a9, 0x20a8};
        uint8_t mask_values[4] = {left, (uint8_t)~left, (uint8_t)merged->a9,
                                  (uint8_t)merged->a8};
        unsigned n = (uint8_t)(start->b1 + start->ad - 1u) < 8u ? 4u : 2u;
        for (unsigned i = 0; i < n; ++i, ++w)
            if (w >= bus_state.writes || bus_state.write_address[w] != mask_addresses[i] ||
                bus_state.write_value[w] != mask_values[i]) return 0;
    } else if (bus_state.writes != w) return 0;
    for (unsigned i = 0; i < 32; ++i) {
        unsigned address = (uint16_t)(start->dst + (i / 2u) * inc);
        unsigned next = (uint16_t)(address + ((i & 1u) ? inc : 0));
        if (rows[i].src != 0x2062u + i || rows[i].dst != 2u + (i & 1u) ||
            rows[i].select != 2 || rows[i].mawr != address || rows[i].next != next ||
            rows[i].cr != rows[0].cr || rows[i].value != final->buffer[i]) return 0;
        if (i & 1u) {
            unsigned word = final->buffer[i-1] | ((unsigned)final->buffer[i] << 8u);
            if (bus_state.address[i/2] != address || bus_state.word[i/2] != word)
                return 0;
        }
    }
    return device.ports.registers[0] == rows[31].next;
}

int main(int argc, char **argv)
{
    char line[1024];
    Snapshot start, merged, final;
    Upload rows[32];
    unsigned phase = 0, count = 0, transactions = 0, readbacks = 0;
    if (argc != 2) { fprintf(stderr, "Usage: %s transaction.tsv\n", argv[0]); return 2; }
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    if (!fgets(line, sizeof line, f) ||
        strcmp(line, "source=mednafen-pce-fast-theron-transaction-v1 frame=4231-4233\n"))
        goto fail;
    while (fgets(line, sizeof line, f)) {
        if (!strncmp(line, "snapshot ", 9)) {
            Snapshot s;
            if (!snapshot(line, &s)) goto fail;
            if (s.pc == 0xb9a1 && phase == 0) { start = s; phase = 1; }
            else if (s.pc == 0xb9ee && phase == 1) { merged = s; phase = 2; }
            else if (s.pc == 0xb9f0 && (phase == 1 || phase == 2)) {
                final = s; phase += 2; count = 0;
            } else goto fail;
        } else if (!strncmp(line, "upload ", 7)) {
            Upload r;
            if ((phase != 3 && phase != 4) ||
                sscanf(line, "upload frame=%u src=%x dst=%x select=%x mawr=%x next=%x cr=%x value=%x",
                    &r.frame,&r.src,&r.dst,&r.select,&r.mawr,&r.next,&r.cr,&r.value) != 8 ||
                r.frame < 4231 || r.frame > 4233 || r.cr > 65535) goto fail;
            rows[count++] = r;
            if (count == 32) {
                if (!replay(&start, phase == 4 ? &merged : NULL, &final, rows)) goto fail;
                ++transactions;
                if (phase == 4) ++readbacks;
                phase = 0;
            }
        } else goto fail;
    }
    if (ferror(f) || phase || !transactions) goto fail;
    fclose(f);
    printf("PASS: %u transactions, %u readbacks\n", transactions, readbacks);
    return 0;
fail:
    fprintf(stderr, "Invalid or incomplete transaction trace near transaction %u phase %u byte %u\n",
            transactions, phase, count);
    fclose(f);
    return 1;
}
