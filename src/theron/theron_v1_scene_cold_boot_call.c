#include "theron_v1_scene_cold_boot_call.h"

#include <string.h>

static bool cold_call_code_valid(const uint8_t *code, size_t size)
{
    static const uint8_t signatures[2][THERON_SCENE_COLD_BOOT_CALL_CODE_BYTES] = {
        {0x9c,0xbd,0x4e,0xa9,0x5e,0x85,0xfa,0xa9,0x50,0x85,0xfb,0xa9,
         0xff,0x85,0xf8,0x20,0x57,0xe0,0xc9,0xff,0xf0,0x07,0xa5,0xf8,
         0x8d,0xbd,0x4e,0x18,0x60},
        {0x9c,0x78,0x51,0xa9,0x19,0x85,0xfa,0xa9,0x53,0x85,0xfb,0xa9,
         0xff,0x85,0xf8,0x20,0x57,0xe0,0xc9,0xff,0xf0,0x07,0xa5,0xf8,
         0x8d,0x78,0x51,0x18,0x60}
    };
    return code && size==THERON_SCENE_COLD_BOOT_CALL_CODE_BYTES &&
        (!memcmp(code,signatures[0],size) || !memcmp(code,signatures[1],size));
}

bool theron_v1_scene_cold_call_entry(const uint8_t *code, size_t size,
    TheronV1SceneColdCallEntry *out)
{
    TheronV1SceneColdCallEntry r = {0};
    if (!out || !cold_call_code_valid(code,size)) return false;
    r.stores[0]=(TheronV1SceneColdCallStore){0x42d1u,
        (uint16_t)(code[1] | ((uint16_t)code[2]<<8)),0};
    r.stores[1]=(TheronV1SceneColdCallStore){0x42d6u,0x20fau,code[4]};
    r.stores[2]=(TheronV1SceneColdCallStore){0x42dau,0x20fbu,code[8]};
    r.stores[3]=(TheronV1SceneColdCallStore){0x42deu,0x20f8u,code[12]};
    r.call_pc=0x42e0u;
    r.target=(uint16_t)(code[16] | ((uint16_t)code[17]<<8));
    r.resume_pc=0x42e3u;
    r.accumulator=code[12];
    *out=r;
    return true;
}

bool theron_v1_scene_cold_call_return(const uint8_t *code, size_t size,
    uint8_t bios_a, uint8_t bios_f8, TheronV1SceneColdCallReturn *out)
{
    TheronV1SceneColdCallReturn r = {0};
    if (!out || !cold_call_code_valid(code,size)) return false;
    if (bios_a==0xffu) {
        r.next_pc=0x42eeu;
        r.accumulator=bios_a;
        r.nz_value=0;
        r.carry=true;
    } else {
        r.store=true;
        r.write=(TheronV1SceneColdCallStore){0x42e9u,
            (uint16_t)(code[25] | ((uint16_t)code[26]<<8)),bios_f8};
        r.next_pc=0x42edu;
        r.accumulator=bios_f8;
        r.nz_value=bios_f8;
    }
    *out=r;
    return true;
}

bool theron_v1_scene_cold_boot_route(const uint8_t *branch, size_t branch_size,
    const uint8_t *common, size_t common_size, bool carry, bool zero,
    TheronV1SceneColdBootRoute *out)
{
    static const uint8_t expected_branch[]={0xb0,0x1c,0xf0,0x1a};
    static const uint8_t expected_common[]={0x20,0x79,0x41,0x60};
    TheronV1SceneColdBootRoute r={0};
    if (!out || !branch || !common || branch_size!=sizeof expected_branch ||
        common_size!=sizeof expected_common || memcmp(branch,expected_branch,sizeof expected_branch) ||
        memcmp(common,expected_common,sizeof expected_common)) return false;
    r.branch=carry ? THERON_COLD_BOOT_BRANCH_CARRY :
        zero ? THERON_COLD_BOOT_BRANCH_ZERO : THERON_COLD_BOOT_FALLTHROUGH;
    r.call=carry || zero;
    r.next_pc=r.call ? 0x413fu : 0x4125u;
    if (r.call) {
        r.call_target=(uint16_t)(common[1] | ((uint16_t)common[2]<<8));
        r.call_resume_pc=0x4142u;
    }
    *out=r;
    return true;
}
