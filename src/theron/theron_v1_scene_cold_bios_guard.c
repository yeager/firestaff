#include "theron_v1_scene_cold_bios_guard.h"

#include <string.h>

bool theron_v1_scene_cold_bios_guard_step(const uint8_t *code, size_t size,
    uint8_t x, uint8_t ram_byte, uint8_t rom_byte,
    TheronV1SceneColdBiosGuardStep *out)
{
    static const uint8_t signature[16]={
        0x44,0x15,0xa2,0x03,0xbd,0x00,0x80,0xdd,
        0xa9,0xf8,0xd0,0x04,0xca,0x10,0xf5,0x60
    };
    static const uint8_t reference[4]={0x48,0x55,0x42,0x4d};
    TheronV1SceneColdBiosGuardStep r={0};
    if (!out || !code || size!=sizeof signature || x>=4u ||
        rom_byte!=reference[x] || memcmp(code,signature,sizeof signature)) return false;
    r.accumulator=ram_byte;
    r.carry=ram_byte>=rom_byte;
    if (ram_byte!=rom_byte) {
        r.x=x;
        r.nz_value=(uint8_t)(ram_byte-rom_byte);
        r.next_pc=0xfc42u;
    } else {
        r.x=(uint8_t)(x-1u);
        r.nz_value=r.x;
        r.next_pc=x ? 0xfc36u : 0xfc41u;
    }
    *out=r;
    return true;
}
