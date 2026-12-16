#include "theron_v1_bitmap_lookup_flow.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t bytes[65536];
    uint16_t address[16], word[16];
    unsigned count;
    int invalid;
} Fixture;

static Fixture f;
static Theron_V1_VdcDevice device;

static uint8_t read_byte(void *context, uint16_t address)
{
    return ((Fixture *)context)->bytes[address];
}

static void write_byte(void *context, uint16_t address, uint8_t value)
{
    ((Fixture *)context)->bytes[address] = value;
}

static void commit(void *context, uint16_t address, uint16_t word)
{
    Fixture *state = context;
    if (state->count >= 16) { state->invalid = 1; return; }
    state->address[state->count] = address;
    state->word[state->count++] = word;
}

static int decode(const char *hex, uint8_t out[32])
{
    if (strlen(hex) != 64) return 0;
    for (unsigned i = 0; i < 32; ++i) {
        unsigned v;
        if (sscanf(hex + 2*i, "%2x", &v) != 1) return 0;
        out[i] = (uint8_t)v;
    }
    return 1;
}

static int replay(unsigned base, unsigned dest, unsigned cursor, unsigned step,
                  unsigned rows, unsigned control, unsigned offset,
                  const uint8_t indices[32], const uint8_t values[32],
                  const uint16_t addresses[16], const uint16_t words[16],
                  unsigned cr, unsigned end_base, unsigned end_dest,
                  unsigned end_cursor, unsigned scratch)
{
    memset(&f, 0, sizeof f);
    theron_v1_vdc_device_init(&device);
    device.ports.registers[5] = (uint16_t)cr;
    theron_v1_vdc_device_set_vwr_observer(&device, commit, &f);
    f.bytes[0x20a0] = (uint8_t)base; f.bytes[0x20a1] = (uint8_t)(base >> 8u);
    f.bytes[0x2021] = (uint8_t)dest; f.bytes[0x2022] = (uint8_t)(dest >> 8u);
    f.bytes[0x2020] = (uint8_t)cursor; f.bytes[0x2096] = (uint8_t)step;
    f.bytes[0x2092] = (uint8_t)rows; f.bytes[0x209b] = (uint8_t)control;
    f.bytes[0x2094] = (uint8_t)offset; f.bytes[0x2095] = (uint8_t)(offset >> 8u);
    unsigned char seen[256] = {0};
    for (unsigned i = 0; i < 32; ++i) {
        f.bytes[0x2062u+i] = indices[i];
        if (seen[indices[i]] && f.bytes[0xa000u+indices[i]] != values[i]) return 0;
        seen[indices[i]] = 1;
        f.bytes[0xa000u+indices[i]] = values[i];
    }
    TheronV1BitmapBlockBus bus = {&f, read_byte, write_byte, NULL};
    if (!theron_v1_bitmap_lookup_flow(&device, &bus, false) || f.invalid ||
        f.count != 16 || device.ports.selected != 2) return 0;
    for (unsigned i = 0; i < 16; ++i)
        if (f.address[i] != addresses[i] || f.word[i] != words[i]) return 0;
    return (unsigned)(f.bytes[0x20a0] | (f.bytes[0x20a1] << 8u)) == end_base &&
           (unsigned)(f.bytes[0x2021] | (f.bytes[0x2022] << 8u)) == end_dest &&
           f.bytes[0x2020] == end_cursor &&
           (unsigned)(f.bytes[0x2099] | (f.bytes[0x209a] << 8u)) == scratch;
}

int main(int argc, char **argv)
{
    char line[1024], indices_hex[65], values_hex[65];
    uint8_t indices[32], values[32];
    uint16_t addresses[16], words[16];
    unsigned base=0,dest=0,cursor=0,step=0,rows=0,control=0,offset=0,cr=0;
    unsigned count=0, completed=0, phase=0, half0=0, half1=0, loop=0, partial=0;
    if (argc != 2) { fprintf(stderr, "Usage: %s lookup-flow.tsv\n", argv[0]); return 2; }
    FILE *ftrace = fopen(argv[1], "r");
    if (!ftrace) { perror(argv[1]); return 2; }
    if (!fgets(line, sizeof line, ftrace) ||
        strcmp(line, "source=mednafen-pce-fast-theron-lookup-flow-v1\n")) goto fail;
    while (fgets(line, sizeof line, ftrace)) {
        if (!strncmp(line, "begin ", 6)) {
            unsigned frame, p;
            if (phase || sscanf(line, "begin frame=%u p=%x base=%x dest=%x cursor=%x "
                    "step=%x rows=%x control=%x offset=%x indices=%64[0-9a-f] values=%64[0-9a-f]",
                    &frame,&p,&base,&dest,&cursor,&step,&rows,&control,&offset,
                    indices_hex,values_hex) != 11 ||
                frame > 10000000 || (p & 8u) || base > 65535 || dest > 65535 ||
                cursor > 255 || step > 255 || rows > 7 || control > 255 ||
                (control & 1u) || offset > 65535 || !decode(indices_hex,indices) ||
                !decode(values_hex,values)) goto fail;
            phase=1; count=half0=half1=loop=partial=0;
        } else if (!strncmp(line, "pc=", 3)) {
            unsigned pc;
            if (!phase || sscanf(line,"pc=%x",&pc) != 1) goto fail;
            if (pc == 0xc956 && rows == 0 && phase == 1 && count == 0 && !loop) ++loop;
            else if (pc == 0xc957 && rows == 0 && phase == 1 && count < 8 &&
                     loop && half1 == 0) ++half0;
            else if (pc == 0xc96d && rows == 0 && phase == 1 && count >= 8 &&
                     count < 16) ++half1;
            else if (pc == 0xc71a && phase == 1 && count == 2u*(8u-rows)) {
                if (!rows && (loop != 1 || half0 != 8 || half1 != 8)) goto fail;
                phase=2;
            } else if (pc == 0xca98 && phase == 2 && rows && !partial) ++partial;
            else if (pc == 0xc721 && phase == 2 && partial == (rows ? 1u : 0u)) phase=3;
            else goto fail;
        } else if (!strncmp(line, "commit ", 7)) {
            unsigned pc,address,word,c;
            if (!phase || count >= 16 ||
                sscanf(line,"commit pc=%x address=%x cr=%x word=%x",&pc,&address,&c,&word) != 4 ||
                address >= 0x8000 || word > 65535 || c > 65535) goto fail;
            if (!count) cr=c;
            if (cr != c || (phase == 1 && count >= 2u*(8u-rows)) ||
                (phase == 2 && !partial) || (phase == 3)) goto fail;
            unsigned expected_pc;
            if (phase == 1) {
                unsigned half = count / (8u-rows), i = count % (8u-rows);
                if (!rows) expected_pc = half ? 0xc97a : 0xc964;
                else expected_pc = (half ? 0xca1eu : 0xc985u) +
                    (rows - 1u)*17u + 13u + i*17u;
            } else {
                unsigned i = count - 2u*(8u-rows);
                expected_pc = i < rows ? 0xcb29 : 0xcb4d;
            }
            if (pc != expected_pc) goto fail;
            addresses[count]=(uint16_t)address; words[count++]=(uint16_t)word;
        } else if (!strncmp(line, "end ", 4)) {
            unsigned eb,ed,ec,es;
            if (phase != 3 || count != 16 ||
                sscanf(line,"end base=%x dest=%x cursor=%x scratch=%x",&eb,&ed,&ec,&es) != 4 ||
                eb > 65535 || ed > 65535 || ec > 255 || es > 65535 ||
                !replay(base,dest,cursor,step,rows,control,offset,indices,values,
                        addresses,words,cr,eb,ed,ec,es)) goto fail;
            phase=0; ++completed;
        } else goto fail;
    }
    if (ferror(ftrace) || phase || !completed) goto fail;
    fclose(ftrace);
    printf("PASS: %u complete lookup flows\n", completed);
    return 0;
fail:
    fprintf(stderr,"Invalid or mismatched lookup flow %u phase %u commit %u\n",
            completed,phase,count);
    fclose(ftrace);
    return 1;
}
