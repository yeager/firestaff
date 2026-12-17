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

bool theron_v1_scene_cold_4179_finish(const uint8_t *caller, size_t caller_size,
    const uint8_t *routine, size_t routine_size, uint8_t rts_opcode,
    uint8_t fc, uint8_t fd, bool decimal, TheronV1SceneCold4179Result *out)
{
    static const uint8_t callers[2][8]={
        {0x20,0x12,0x45,0x30,0x2d,0x9c,0xc5,0x4e},
        {0x20,0x12,0x45,0x30,0x2d,0x9c,0x80,0x51}
    };
    static const uint8_t body[]={0x20,0x4b,0xe0,0xa5,0xfc,0xc9,
        0x9b,0xa5,0xfd,0xe9,0x01,0x60};
    TheronV1SceneCold4179Result r={0};
    if (!out || !caller || !routine || decimal || caller_size!=8u ||
        routine_size!=sizeof body || rts_opcode!=0x60u ||
        (memcmp(caller,callers[0],8u) && memcmp(caller,callers[1],8u)) ||
        memcmp(routine,body,sizeof body)) return false;
    /* CMP $9B supplies carry to SBC #$01. */
    int difference=(int)fd-1-(fc<0x9bu ? 1 : 0);
    uint8_t value=(uint8_t)difference;
    r.accumulator=value;
    r.nz_value=value;
    r.carry=difference>=0;
    r.overflow=(((fd^1u)&(fd^value)&0x80u)!=0);
    r.store=(value&0x80u)==0;
    r.next_pc=r.store ? 0x4181u : 0x41abu;
    if (r.store) r.store_address=(uint16_t)(caller[6] | ((uint16_t)caller[7]<<8));
    *out=r;
    return true;
}

bool theron_v1_scene_cold_clear_transfer(const uint8_t *code, size_t size,
    TheronV1SceneColdClearTransfer *out)
{
    static const uint8_t signatures[2][7]={
        {0x73,0xc5,0x4e,0xc6,0x4e,0x98,0x01},
        {0x73,0x80,0x51,0x81,0x51,0x98,0x01}
    };
    TheronV1SceneColdClearTransfer r={0};
    if (!out || !code || size!=7u ||
        (memcmp(code,signatures[0],7u) && memcmp(code,signatures[1],7u))) return false;
    r.source=(uint16_t)(code[1] | ((uint16_t)code[2]<<8));
    r.destination=(uint16_t)(code[3] | ((uint16_t)code[4]<<8));
    r.length=(uint16_t)(code[5] | ((uint16_t)code[6]<<8));
    r.next_pc=0x4188u;
    *out=r;
    return true;
}

bool theron_v1_scene_cold_parameters(const uint8_t *code, size_t size,
    TheronV1SceneColdParameters *out)
{
    static const uint8_t signatures[2][35]={
        {0xa9,0xac,0x85,0xf8,0xa9,0x41,0x85,0xf9,0xa9,0xc5,0x85,0xfa,
         0xa9,0x4e,0x85,0xfb,0xa9,0x99,0x85,0xfc,0xa9,0x01,0x85,0xfd,
         0xa9,0x00,0x85,0xfe,0xa9,0x00,0x85,0xff,0x20,0x51,0xe0},
        {0xa9,0xac,0x85,0xf8,0xa9,0x41,0x85,0xf9,0xa9,0x80,0x85,0xfa,
         0xa9,0x51,0x85,0xfb,0xa9,0x99,0x85,0xfc,0xa9,0x01,0x85,0xfd,
         0xa9,0x00,0x85,0xfe,0xa9,0x00,0x85,0xff,0x20,0x51,0xe0}
    };
    TheronV1SceneColdParameters r={0};
    if (!out || !code || size!=35u ||
        (memcmp(code,signatures[0],35u) && memcmp(code,signatures[1],35u))) return false;
    for (size_t i=0;i<8u;++i) {
        size_t n=i*4u;
        r.stores[i].pc=(uint16_t)(0x418au+n);
        r.stores[i].address=(uint16_t)(0x2000u|code[n+3u]);
        r.stores[i].value=code[n+1u];
    }
    r.call_pc=0x41a8u;
    r.target=(uint16_t)(code[33]|((uint16_t)code[34]<<8));
    r.resume_pc=0x41abu; /* JSR returns to $41AB. */
    r.accumulator=code[29];
    *out=r;
    return true;
}
