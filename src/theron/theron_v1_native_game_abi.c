#include "theron_v1_native_game_abi.h"
#include "theron_v1_native_boot_video.h"
#include <string.h>

bool theron_v1_native_game_abi_init(TheronV1SceneColdMappedBus *bus,
    TheronV1ColdCpu *cpu,TheronV1ColdMemoryValidity *valid,
    const Theron_V1_BootProfile *profile)
{
    const TheronV1SceneColdBootstrap *receipt=theron_v1_boot_cold_bootstrap(profile);
    if (!bus || !bus->bound || bus->validity || !cpu || !valid || !receipt ||
        receipt->bytes[0]!=0x64 || receipt->bytes[1]!=0x00) return false;
    /* The paired JP/US $4002 entry captures agree on the CPU and MPRs.
     * The CD bootstrap is projected from the authenticated Track 02 receipt.
     * All other RAM starts unavailable, regardless of its backing bytes. */
    memset(valid,0,sizeof *valid);
    bus->validity=valid;
    static const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    memcpy(bus->mpr,mpr,sizeof mpr);
    for (unsigned i=0;i<sizeof receipt->bytes;i++)
        if (!theron_v1_scene_cold_bus_write(bus,(uint16_t)(0x4000u+i),receipt->bytes[i]))
            return false;
    /* $4000 STZ $00 has executed. Paired source traces show zero for
     * $2010..$207F and $20F8/$2242 before their first read through $4511.
     * $2001..$200F are established by the game's overlapping TII at $4002.
     * Preserve the unknown state of every other byte until a live write. */
    if (!theron_v1_scene_cold_bus_write(bus,0x2000,0)) return false;
    for (unsigned a=0x2010;a<=0x207f;a++)
        if (!theron_v1_scene_cold_bus_write(bus,(uint16_t)a,0)) return false;
    if (!theron_v1_scene_cold_bus_write(bus,0x20f8,0) ||
        !theron_v1_scene_cold_bus_write(bus,0x2242,0) ||
        !theron_v1_native_boot_video_init(bus)) return false;
    /* Paired full $4002 RAM snapshots also show $20B9..$20BB and
     * $20D6 zero. The $453A inline trampoline reads these bytes before
     * overwriting them. Subsequent writes remain live and tracked. */
    for (unsigned a=0x20b9;a<=0x20bb;a++)
        if (!theron_v1_scene_cold_bus_write(bus,(uint16_t)a,0)) return false;
    if (!theron_v1_scene_cold_bus_write(bus,0x20d6,0)) return false;
    /* Semantic CPU state observed at $4002 in both region traces. */
    *cpu=(TheronV1ColdCpu){.pc=0x4002,.a=0,.x=0xff,.y=0xff,.sp=0xff,.p=0x81};
    return true;
}
