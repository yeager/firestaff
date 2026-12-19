#include "nexus_v1_title_camera_seed.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static size_t pointer_offset(const uint8_t *ram, size_t offset)
{
    uint32_t address = ((uint32_t)ram[offset] << 24) |
        ((uint32_t)ram[offset+1] << 16) | ((uint32_t)ram[offset+2] << 8) | ram[offset+3];
    return address >= 0x06000000u && address < 0x06100000u ? address - 0x06000000u : 0x100000u;
}

int main(int argc, char **argv)
{
    FILE *f;
    uint8_t *ram;
    const char *path = argc == 2 ? argv[1] : getenv("FIRESTAFF_NEXUS_TITLE_WORK_RAM");
    uint64_t hash = UINT64_C(1469598103934665603);
    Nexus_V1_SceneCamera previous, actual, decoded, saved;
    if (!path) return 77;
    if (!(f = fopen(path,"rb"))) return 2;
    ram = malloc(0x100000);
    if (!ram || fread(ram,1,0x100000,f) != 0x100000 || fgetc(f) != EOF) return 3;
    fclose(f);
    for (size_t i = 0; i < 0x100000; ++i) {
        hash ^= ram[i]; hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x351444e068527d47) ||
        !nexus_v1_scene_camera_decode(ram + 0x9707c, 36, &decoded)) return 4;
    previous = decoded;
    /* The first translation is preserved by this path. */
    memset(previous.origin_translation,0,sizeof(previous.origin_translation));
    memset(previous.angles,0,sizeof(previous.angles));
    previous.order = 5;
    if (!nexus_v1_title_camera_seed(ram,0x100000,1,&previous,&actual)) return 5;
    if (memcmp(actual.first_translation,decoded.first_translation,sizeof(actual.first_translation)) ||
        memcmp(actual.angles,decoded.angles,sizeof(actual.angles)) ||
        memcmp(actual.origin_translation,decoded.origin_translation,sizeof(actual.origin_translation)) ||
        memcmp(actual.first_translation,previous.first_translation,sizeof(actual.first_translation)) ||
        actual.order != decoded.order) return 6;
    saved = actual;
    {
        size_t pose = pointer_offset(ram, 0x6455c), source = pointer_offset(ram, 0x64568);
        if (pose > 0x100000u - 20u || source > 0x100000u - 18u) return 9;
        /* Distinguish the pre-copy pose words from their live source. */
        ram[pose+12] = 0xaa; ram[pose+13] = 0xaa;
        ram[pose+14] = 0xbb; ram[pose+15] = 0xbb;
        ram[pose+16] = 0x9a; ram[pose+17] = 0xbc;
        ram[source+6] = 0x12; ram[source+7] = 0x34;
        ram[source+16] = 0x56; ram[source+17] = 0x78;
        if (!nexus_v1_title_camera_seed(ram,0x100000,1,&previous,&actual) ||
            actual.angles[0] != 0x1234 || actual.angles[1] != 0x5678 ||
            actual.angles[2] != 0x9abc) return 10;
        saved = actual;
        ram[0x64560+3] ^= 4;
        if (nexus_v1_title_camera_seed(ram,0x100000,1,&previous,&actual) ||
            memcmp(&saved,&actual,sizeof(actual))) return 11;
        ram[0x64560+3] ^= 4;
        ram[0x64568] = 0xff;
        if (nexus_v1_title_camera_seed(ram,0x100000,1,&previous,&actual) ||
            memcmp(&saved,&actual,sizeof(actual))) return 12;
    }
    if (nexus_v1_title_camera_seed(ram,0x100000,0,&previous,&actual) ||
        nexus_v1_title_camera_seed(ram,0xfffff,1,&previous,&actual)) return 7;
    memset(ram + 0x6455c,0xff,4);
    if (nexus_v1_title_camera_seed(ram,0x100000,1,&previous,&actual) ||
        memcmp(&saved,&actual,sizeof(actual))) return 8;
    free(ram);
    puts("PASS: title camera pose pointer reconstruction and rejection");
    return 0;
}
