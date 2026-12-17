#include "nexus_v1_scene_vram_pool.h"
#include <stdio.h>
#include <string.h>
static int load(const char *path, uint8_t *p, size_t n)
{
    FILE *f=fopen(path,"rb"); int ok;
    if (!f) return 0;
    ok=fread(p,1,n,f)==n && fgetc(f)==EOF;
    fclose(f); return ok;
}
int main(int argc, char **argv)
{
    static uint8_t v[0x80000], original[0x80000], ram[1048576];
    uint32_t head, off1, off2, full;
    if (argc!=4) return 2;
    if (!load(argv[1],ram,sizeof(ram)) || !load(argv[3],v,sizeof(v))) return 1;
    head=((uint32_t)ram[0x95248]<<24)|((uint32_t)ram[0x95249]<<16)|
         ((uint32_t)ram[0x9524a]<<8)|ram[0x9524b];
    if (head!=0x25c19f20u || v[0x19f24]!=0x0b || v[0x19f25]!=0x85) return 1;
    memcpy(original,v,sizeof(v));
    if (!nexus_v1_scene_vram_allocate(v,sizeof(v),&head,64,&off1) ||
        off1!=0x19f20u+(2949u-64u)*32u ||
        !nexus_v1_scene_vram_allocate(v,sizeof(v),&head,36,&off2) ||
        off2!=off1-36u*32u ||
        !nexus_v1_scene_vram_release(v,sizeof(v),&head,off1,64) ||
        !nexus_v1_scene_vram_release(v,sizeof(v),&head,off2,36) ||
        head!=0x25c19f20u || memcmp(v+0x19f20,original+0x19f20,6)) return 1;
    if (!nexus_v1_scene_vram_allocate(v,sizeof(v),&head,2949,&full) ||
        full!=0x19f20u || head ||
        !nexus_v1_scene_vram_release(v,sizeof(v),&head,full,2949) ||
        head!=0x25c19f20u || memcmp(v+0x19f20,original+0x19f20,6)) return 1;
    memcpy(original,v,sizeof(v));
    if (nexus_v1_scene_vram_allocate(v,sizeof(v),&head,2950,&full) ||
        nexus_v1_scene_vram_release(v,sizeof(v),&head,0x19f20,1) ||
        memcmp(original,v,sizeof(v))) return 1;
    /* A cyclic free list must fail without modifying VRAM or outputs. */
    v[0x19f20]=0x25; v[0x19f21]=0xc1; v[0x19f22]=0x9f; v[0x19f23]=0x20;
    memcpy(original,v,sizeof(v));
    full=0xdeadbeefu;
    if (nexus_v1_scene_vram_allocate(v,sizeof(v),&head,1,&full) ||
        full!=0xdeadbeefu ||
        nexus_v1_scene_vram_release(v,sizeof(v),&head,0,1) ||
        memcmp(original,v,sizeof(v))) return 1;
    puts("PASS: captured VDP1 free-list allocation, coalescing and bounds");
    return 0;
}
