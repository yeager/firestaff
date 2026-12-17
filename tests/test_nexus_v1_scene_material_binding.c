#include "nexus_v1_scene_material_binding.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

int main(void)
{
    uint8_t source[36] = {0}, runtime[36] = {0};
    uint16_t offset = 0xffff;
    source[8]=runtime[8]=0x40; source[10]=0x40; source[11]=0x18;
    runtime[10]=0x41; runtime[11]=0x64;
    source[20]=runtime[20]=0x40; source[22]=0x88; source[23]=0x20;
    runtime[22]=0x88; runtime[23]=0x20;
    source[32]=runtime[32]=0x80; source[34]=runtime[34]=0x12;
    assert(nexus_v1_scene_material_binding(source,36,runtime,36,3,&offset) && offset==0x14c);
    assert(nexus_v1_scene_material_relocate(0x4000,0x4018,0x14c)==0x4164);
    assert(nexus_v1_scene_material_relocate(0x4000,0x8820,0x14c)==0x8820);
    assert(nexus_v1_scene_material_relocate(0x8000,0x1234,0x14c)==0x1234);
    assert(nexus_v1_scene_material_relocate(0x4000,0x7000,0x9fff)==0x0fff);
    runtime[23]++; offset=0xffff;
    assert(!nexus_v1_scene_material_binding(source,36,runtime,36,3,&offset) && offset==0xffff);
    runtime[23]--; runtime[9]++;
    assert(!nexus_v1_scene_material_binding(source,36,runtime,36,3,&offset));
    runtime[9]--;
    assert(!nexus_v1_scene_material_binding(source,35,runtime,36,3,&offset));
    assert(!nexus_v1_scene_material_binding(source+12,24,runtime+12,24,2,&offset));
    return 0;
}
