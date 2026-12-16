#include "theron_v1_bitmap_masked_flow.h"

#include <stdio.h>
#include <string.h>

static uint8_t memory[65536];
static Theron_V1_VdcDevice device;
static uint16_t got_address[16], got_word[16];
static unsigned got_count;
static int overflow;

static uint8_t read_byte(void *context, uint16_t address)
{
    (void)context;
    return memory[address];
}

static void write_byte(void *context, uint16_t address, uint8_t value)
{
    (void)context;
    memory[address] = value;
}

static void commit(void *context, uint16_t address, uint16_t word)
{
    (void)context;
    if (got_count >= 16) { overflow = 1; return; }
    got_address[got_count] = address;
    got_word[got_count++] = word;
}

static int decode(const char *hex, uint8_t *out, unsigned n)
{
    if (strlen(hex) != 2u*n) return 0;
    for (unsigned i=0; i<n; ++i) {
        unsigned v;
        if (sscanf(hex+2u*i,"%2x",&v) != 1) return 0;
        out[i]=(uint8_t)v;
    }
    return 1;
}

static int replay(FILE *vram, unsigned base, unsigned dest, unsigned cursor,
    unsigned step, unsigned rows, unsigned control, unsigned mode, unsigned offset,
    unsigned cr, const uint8_t indices[32], const uint8_t values[32],
    const uint8_t masks[8], const uint8_t mapped[8], const uint16_t addresses[16],
    const uint16_t words[16], unsigned eb, unsigned ed, unsigned ec, unsigned es,
    const uint8_t end_masks[8])
{
    memset(memory,0,sizeof memory);
    theron_v1_vdc_device_init(&device);
    if (fread(device.vram,1,sizeof device.vram,vram) != sizeof device.vram) return 0;
    /* Probe writes host uint16 VRAM words on little-endian x86-64 TRV2. */
    device.ports.registers[5]=(uint16_t)cr;
    theron_v1_vdc_device_set_vwr_observer(&device,commit,NULL);
    memory[0x20a0]=(uint8_t)base; memory[0x20a1]=(uint8_t)(base>>8u);
    memory[0x2021]=(uint8_t)dest; memory[0x2022]=(uint8_t)(dest>>8u);
    memory[0x2020]=(uint8_t)cursor; memory[0x2096]=(uint8_t)step;
    memory[0x2092]=(uint8_t)rows; memory[0x209b]=(uint8_t)control;
    memory[0x2027]=(uint8_t)mode;
    memory[0x2094]=(uint8_t)offset; memory[0x2095]=(uint8_t)(offset>>8u);
    unsigned char seen[256]={0};
    for (unsigned i=0; i<32; ++i) {
        memory[0x2062u+i]=indices[i];
        if (seen[indices[i]] && memory[0xa000u+indices[i]] != values[i]) return 0;
        seen[indices[i]]=1; memory[0xa000u+indices[i]]=values[i];
    }
    for (unsigned i=0; i<8; ++i) {
        memory[0x2082u+i]=masks[i];
        if (mode & 1u) {
            if (seen[masks[i]] && memory[0xa000u+masks[i]] != mapped[i]) return 0;
            seen[masks[i]]=1; memory[0xa000u+masks[i]]=mapped[i];
        } else if (masks[i] != mapped[i]) return 0;
    }
    TheronV1BitmapBlockBus bus={NULL,read_byte,write_byte,NULL};
    got_count=0; overflow=0;
    if (!theron_v1_bitmap_masked_flow(&device,&bus,false) || overflow ||
        got_count != 16 || device.ports.selected != 2) return 0;
    for (unsigned i=0; i<16; ++i)
        if (got_address[i] != addresses[i] || got_word[i] != words[i]) return 0;
    return (unsigned)(memory[0x20a0] | (memory[0x20a1]<<8u)) == eb &&
        (unsigned)(memory[0x2021] | (memory[0x2022]<<8u)) == ed &&
        memory[0x2020] == ec &&
        (unsigned)(memory[0x2099] | (memory[0x209a]<<8u)) == es &&
        memcmp(memory+0x2082,end_masks,8) == 0;
}

int main(int argc, char **argv)
{
    char line[1024], ih[65], vh[65], mh[17], ah[17], eh[17];
    uint8_t indices[32], values[32], masks[8], mapped[8], end_masks[8];
    uint16_t addresses[16], words[16];
    unsigned base=0,dest=0,cursor=0,step=0,rows=0,control=0,mode=0,offset=0,cr=0;
    unsigned count=0, completed=0, phase=0, loop=0, half=0, partial=0;
    if (argc != 3) { fprintf(stderr,"Usage: %s masked-flow.tsv masked-flow.tsv.vram\n",argv[0]); return 2; }
    FILE *trace=fopen(argv[1],"r"), *vram=fopen(argv[2],"rb");
    if (!trace || !vram) { perror("open trace"); if(trace) fclose(trace); if(vram) fclose(vram); return 2; }
    if (!fgets(line,sizeof line,trace) ||
        strcmp(line,"source=mednafen-pce-fast-theron-masked-flow-v1\n")) goto fail;
    while (fgets(line,sizeof line,trace)) {
        if (!strncmp(line,"begin ",6)) {
            unsigned frame,p;
            if (phase || sscanf(line,"begin frame=%u p=%x base=%x dest=%x cursor=%x step=%x "
                    "rows=%x control=%x mode=%x offset=%x cr=%x indices=%64[0-9a-f] "
                    "values=%64[0-9a-f] masks=%16[0-9a-f] mapped=%16[0-9a-f]",
                    &frame,&p,&base,&dest,&cursor,&step,&rows,&control,&mode,&offset,
                    &cr,ih,vh,mh,ah) != 15 || frame > 10000000 || (p & 8u) ||
                base > 65535 || dest > 65535 || cursor > 255 || step > 255 ||
                rows > 7 || control > 255 || !(control & 1u) || mode > 255 ||
                offset > 65535 || cr > 65535 || !decode(ih,indices,32) ||
                !decode(vh,values,32) || !decode(mh,masks,8) || !decode(ah,mapped,8)) goto fail;
            phase=1; count=loop=half=partial=0;
        } else if (!strncmp(line,"pc=",3)) {
            unsigned pc;
            if (!phase || sscanf(line,"pc=%x",&pc) != 1) goto fail;
            if (pc == 0xc5a5 && phase == 1 && count == 0 && !loop) ++loop;
            else if (pc == 0xc799 && !rows && phase == 1 && loop == 1 && !count && !half) ++half;
            else if (pc == 0xc758 && !rows && phase == 1 && half == 1 && !count) ++half;
            else if (pc == 0xc779 && !rows && phase == 1 && half >= 2 && count == 8u+(half-2u)) ++half;
            else if (pc == 0xc71a && phase == 1 && loop == 1 &&
                     count == 2u*(8u-rows) && (rows ? half == 0 : half == 10)) phase=2;
            else if (pc == 0xca98 && phase == 2 && rows && !partial) ++partial;
            else if (pc == 0xc721 && phase == 2 && partial == (rows ? 1u : 0u)) phase=3;
            else goto fail;
        } else if (!strncmp(line,"commit ",7)) {
            unsigned pc,address,word,expected;
            if (!phase || count >= 16 ||
                sscanf(line,"commit pc=%x address=%x word=%x",&pc,&address,&word) != 3 ||
                address >= 0x8000 || word > 65535 || phase == 3) goto fail;
            unsigned n=8u-rows;
            if (phase == 1) {
                if (count >= 2u*n) goto fail;
                unsigned h=count/n, i=count%n;
                if (!rows) expected=h ? 0xc790 : 0xc770;
                else expected=(h ? 0xc886u : 0xc79fu)+(rows-1u)*27u+0x17u+i*27u;
            } else {
                if (!partial || count < 2u*n) goto fail;
                unsigned i=count-2u*n;
                expected=i < rows ? 0xcadd : 0xcb13;
            }
            if (pc != expected) goto fail;
            addresses[count]=(uint16_t)address; words[count++]=(uint16_t)word;
        } else if (!strncmp(line,"end ",4)) {
            unsigned eb,ed,ec,es;
            if (phase != 3 || count != 16 ||
                sscanf(line,"end base=%x dest=%x cursor=%x scratch=%x masks=%16[0-9a-f]",
                    &eb,&ed,&ec,&es,eh) != 5 || eb > 65535 || ed > 65535 ||
                ec > 255 || es > 65535 || !decode(eh,end_masks,8) ||
                !replay(vram,base,dest,cursor,step,rows,control,mode,offset,cr,
                        indices,values,masks,mapped,addresses,words,eb,ed,ec,es,end_masks)) goto fail;
            phase=0; ++completed;
        } else goto fail;
    }
    if (ferror(trace) || phase || !completed || fgetc(vram) != EOF || ferror(vram)) goto fail;
    fclose(trace); fclose(vram);
    printf("PASS: %u complete masked flows\n",completed);
    return 0;
fail:
    fprintf(stderr,"Invalid or mismatched masked flow %u phase %u commit %u\n",completed,phase,count);
    fclose(trace); fclose(vram);
    return 1;
}
