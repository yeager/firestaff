#include "nexus_v1_scene_texture_bank.h"
#include "nexus_v1_scene_vram_pool.h"
#include "nexus_v1_scene_vram_init.h"
#include <stdio.h>
#include <string.h>
static uint16_t word(const uint8_t *p) { return (uint16_t)((p[0]<<8)|p[1]); }
static uint32_t lng(const uint8_t *p) { return ((uint32_t)word(p)<<16)|word(p+2); }
static int load(const char *path, uint8_t *p, size_t n)
{
    FILE *f=fopen(path,"rb"); int ok;
    if (!f) return 0;
    ok=fread(p,1,n,f)==n && fgetc(f)==EOF;
    fclose(f); return ok;
}
int main(int argc, char **argv)
{
    static uint8_t ram[1048576], dgn[147456], captured[0x80000], v[0x80000], before[0x80000];
    uint8_t desc[830], old[830];
    uint32_t head, offset, palette;
    size_t i, section;
    if (argc!=4) return 77;
    if (!load(argv[1],ram,sizeof(ram)) || !load(argv[2],dgn,sizeof(dgn)) ||
        !load(argv[3],captured,sizeof(captured))) return 1;
    if (lng(ram+0x951b4)!=0x0604be44u || lng(ram+0x95218)!=0x25c18720u ||
        word(ram+0x9521c)!=0x30e4u) return 1;
    palette=lng(ram+0x95218)-0x25c00000u;
    section=(size_t)word(dgn+0x14)*2048u;
    memcpy(v,captured,sizeof(v));
    head=lng(ram+0x95248);
    /* Release exactly the captured 82 allocations to reconstruct the pre-bank
     * free span. Other allocations remain as captured. */
    for (i=0;i<82;++i) {
        const uint8_t *d=ram+0x4be44+(0x14cu+i)*10u;
        if (!nexus_v1_scene_vram_release(v,sizeof(v),&head,(uint32_t)word(d)*8u,word(d+8)))
            return 1;
    }
    memcpy(before,v,sizeof(v)); memset(desc,0xa5,sizeof(desc)); memcpy(old,desc,sizeof(desc));
    offset=head;
    /* The final requested ID is the source terminator. */
    if (nexus_v1_scene_texture_bank_load(dgn,sizeof(dgn),1,0,83,palette,0x2a,
            v,sizeof(v),&head,desc,sizeof(desc)) ||
        head!=offset || memcmp(v,before,sizeof(v)) || memcmp(desc,old,sizeof(desc))) return 1;
    if (!nexus_v1_scene_texture_bank_load(dgn,sizeof(dgn),1,0,82,palette,0x2a,
            v,sizeof(v),&head,desc,sizeof(desc))) return 1;
    for (i=0;i<82;++i) {
        const uint8_t *expected=ram+0x4be44+(0x14cu+i)*10u;
        const uint8_t *source=dgn+section+i*20u;
        size_t image=(size_t)word(expected)*8u, bytes=(size_t)word(source+6)*word(source+8);
        bytes=word(source+2)==8 ? bytes/2u : bytes*2u;
        if (memcmp(desc+i*10u,expected,10) || memcmp(v+image,captured+image,bytes)) return 1;
        if (word(source+2)==8) {
            size_t clut=palette+(size_t)word(expected+6)*32u;
            if (memcmp(v+clut,captured+clut,32)) return 1;
        }
    }
    if (head!=lng(ram+0x95248)) return 1;
    puts("PASS: 82 source-order bank descriptors, images and CLUTs match captured VRAM; rollback verified");
    return 0;
}
