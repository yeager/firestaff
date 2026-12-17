#include "asset_status_m12.h"
#include "theron_v1_scene_cold_bios_guard.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *path=getenv("FIRESTAFF_THERON_SYS_CARD3_ROM");
    if (!path) path=getenv("THERON_SYSTEM_CARD");
    if (!path) return 77;
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) { if (f) fclose(f); return 1; }
    long length=ftell(f);
    if (length!=262656 || fseek(f,0,SEEK_SET)) { fclose(f); return 1; }
    uint8_t *rom=malloc((size_t)length);
    if (!rom || fread(rom,1,(size_t)length,f)!=(size_t)length) {
        free(rom); fclose(f); return 1;
    }
    fclose(f);
    char md5[33];
    if (!m12_bytes_md5_hex(rom,(size_t)length,md5) ||
        strcmp(md5,"ff1a674273fe3540ccef576376407d1d")) { free(rom); return 1; }
    const uint8_t *bios=rom+512u, *code=bios+0x1c32u, *ref=bios+0x18a9u;
    if (memcmp(bios+0x51u,(uint8_t[]){0x4c,0x55,0xf9},3) ||
        memcmp(bios+0x1955u,(uint8_t[]){0x20,0x32,0xfc},3) ||
        memcmp(ref,(uint8_t[]){0x48,0x55,0x42,0x4d},4)) { free(rom); return 1; }
    TheronV1SceneColdBiosGuardStep step={0}, saved;
    for (unsigned x=0;x<4u;++x) for (unsigned v=0;v<256u;++v) {
        if (!theron_v1_scene_cold_bios_guard_step(code,16,(uint8_t)x,(uint8_t)v,ref[x],&step) ||
            step.accumulator!=v || step.carry!=(v>=ref[x]) ||
            step.x!=(v==ref[x] ? (uint8_t)(x-1u) : x) ||
            step.nz_value!=(v==ref[x] ? (uint8_t)(x-1u) : (uint8_t)(v-ref[x])) ||
            step.next_pc!=(v!=ref[x] ? 0xfc42 : x ? 0xfc36 : 0xfc41)) {
            free(rom); return 1;
        }
    }
    saved=step;
    for (unsigned i=0;i<16u;++i) {
        rom[512u+0x1c32u+i]^=1u;
        bool accepted=theron_v1_scene_cold_bios_guard_step(code,16,3,ref[3],ref[3],&step);
        rom[512u+0x1c32u+i]^=1u;
        if (accepted || memcmp(&step,&saved,sizeof step)) { free(rom); return 1; }
    }
    if (theron_v1_scene_cold_bios_guard_step(code,16,4,0,0,&step) ||
        theron_v1_scene_cold_bios_guard_step(code,16,0,0,0,&step) ||
        memcmp(&step,&saved,sizeof step)) { free(rom); return 1; }
    free(rom);
    puts("PASS: System Card 3 signature comparison steps");
    return 0;
}
