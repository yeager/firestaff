#include "nexus_v1_scene_texture_upload.h"
#include <stdio.h>
#include <string.h>

static uint16_t word(const uint8_t *p) { return (uint16_t)((p[0] << 8) | p[1]); }
static uint32_t lng(const uint8_t *p) { return ((uint32_t)word(p) << 16) | word(p+2); }
static int load(const char *path, uint8_t *p, size_t size)
{
    FILE *f = fopen(path, "rb"); int ok;
    if (!f) return 0;
    ok = fread(p, 1, size, f) == size && fgetc(f) == EOF;
    fclose(f); return ok;
}
int main(int argc, char **argv)
{
    static uint8_t ram[1048576], dgn[147456], captured[0x80000], vram[0x80000];
    uint8_t desc[10], previous[10];
    size_t i, section, table, palette_base, image_count=0, palette_count=0;
    if (argc != 4) return 77;
    if (!load(argv[1],ram,sizeof(ram)) || !load(argv[2],dgn,sizeof(dgn)) ||
        !load(argv[3],captured,sizeof(captured))) return 1;
    section = (size_t)word(dgn+0x14)*2048u;
    if (lng(ram+0x951b4) != 0x0604be44u ||
        lng(ram+0x95218) != 0x25c18720u ||
        word(ram+0x9521c) != 0x30e4u) return 1;
    table = lng(ram+0x951b4)-0x06000000u;
    palette_base = lng(ram+0x95218)-0x25c00000u;
    for (i=0;i<82;++i) {
        const uint8_t *expected = ram+table+(0x14cu+i)*10u;
        const uint8_t *source = dgn+section+i*20u;
        size_t offset=(size_t)word(expected)*8u;
        size_t bytes=(size_t)word(source+6)*word(source+8);
        size_t palette;
        bytes=word(source+2)==8 ? bytes/2u : bytes*2u;
        memset(desc,0xa5,sizeof(desc));
        if (!nexus_v1_scene_texture_upload(dgn,sizeof(dgn),1,(uint16_t)i,
                (uint32_t)offset,(uint32_t)palette_base,0x2a,vram,sizeof(vram),desc) ||
            memcmp(desc,expected,10) || memcmp(vram+offset,captured+offset,bytes))
            return 1;
        ++image_count;
        if (word(source+2)==8) {
            palette=palette_base+(size_t)word(desc+6)*32u;
            if (memcmp(vram+palette,captured+palette,32)) return 1;
            ++palette_count;
        }
    }
    /* Check the final VRAM image as well as each individual upload, so a
     * later overlapping allocation cannot silently invalidate an earlier one. */
    for (i=0;i<82;++i) {
        const uint8_t *expected = ram+table+(0x14cu+i)*10u;
        const uint8_t *source = dgn+section+i*20u;
        size_t offset=(size_t)word(expected)*8u;
        size_t bytes=(size_t)word(source+6)*word(source+8);
        bytes=word(source+2)==8 ? bytes/2u : bytes*2u;
        if (memcmp(vram+offset,captured+offset,bytes)) return 1;
        if (word(source+2)==8) {
            size_t palette=palette_base+(size_t)word(expected+6)*32u;
            if (memcmp(vram+palette,captured+palette,32)) return 1;
        }
    }
    memcpy(previous,desc,10);
    memset(vram,0xa5,sizeof(vram));
    if (nexus_v1_scene_texture_upload(dgn,sizeof(dgn),1,0,0x7ffe0,
            (uint32_t)palette_base,0x2a,vram,sizeof(vram),desc) ||
        memcmp(desc,previous,10)) return 1;
    for (i=0;i<sizeof(vram);++i) if (vram[i]!=0xa5) return 1;
    printf("PASS: %zu descriptors/images, %zu indexed CLUTs match captured VRAM\n",
           image_count,palette_count);
    return 0;
}
