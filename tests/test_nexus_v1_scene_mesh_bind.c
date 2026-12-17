#ifdef NDEBUG
#undef NDEBUG
#endif
#include "nexus_v1_scene_mesh_bind.h"
#include <assert.h>
#include <string.h>

static void put16(uint8_t *p, unsigned v)
{
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

static void put32(uint8_t *p, uint32_t v)
{
    put16(p, v >> 16);
    put16(p + 2, v);
}

int main(void)
{
    uint8_t ram[128] = {0}, payload[256] = {0};
    Nexus_V1_SceneMeshMatch match = {99, 99};
    unsigned i;
    put16(ram + 4, 2);
    put16(ram + 6, 2);
    put32(ram + 8, 32);
    put32(ram + 16, 64);
    for (i = 0; i < 24; ++i) {
        ram[32 + i] = (uint8_t)(i + 1);
        ram[64 + i] = (uint8_t)(i + 30);
    }
    put32(payload, 2);
    put32(payload + 4, 16);
    put32(payload + 8, 56);
    for (i = 0; i < 2; ++i) {
        uint8_t *h = payload + 16 + i * 40;
        put16(h + 4, 2);
        put16(h + 6, 2);
        put32(h + 8, 96);
        put32(h + 16, 120);
    }
    memcpy(payload + 96, ram + 32, 24);
    memcpy(payload + 120, ram + 64, 24);
    memset(payload + 128, 0xff, 4);
    memset(payload + 140, 0xff, 4);
    assert(nexus_v1_scene_mesh_match(ram, sizeof(ram), 0, 0, payload, sizeof(payload), &match));
    assert(match.match_count == 2 && match.unique_entry == UINT32_MAX);
    payload[56 + 4] = 0;
    payload[56 + 5] = 1;
    assert(nexus_v1_scene_mesh_match(ram, sizeof(ram), 0, 0, payload, sizeof(payload), &match));
    assert(match.match_count == 1 && match.unique_entry == 0);
    ram[64] ^= 1;
    assert(nexus_v1_scene_mesh_match(ram, sizeof(ram), 0, 0, payload, sizeof(payload), &match));
    assert(match.match_count == 0 && match.unique_entry == UINT32_MAX);
    match.match_count = 99;
    put32(payload + 56 + 8, UINT32_MAX);
    assert(!nexus_v1_scene_mesh_match(ram, sizeof(ram), 0, 0, payload, sizeof(payload), &match));
    assert(match.match_count == 99);
    assert(!nexus_v1_scene_mesh_match(ram, 23, 0, 0, payload, sizeof(payload), &match));
    assert(!nexus_v1_scene_mesh_match(ram, sizeof(ram), 0, 4, payload, sizeof(payload), &match));
    assert(match.match_count == 99);
    return 0;
}
