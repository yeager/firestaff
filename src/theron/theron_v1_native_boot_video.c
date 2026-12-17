#include "theron_v1_native_boot_video.h"

static bool register_write(TheronV1SceneColdMappedBus *bus, uint8_t reg,
    uint16_t value)
{
    return theron_v1_scene_cold_bus_write(bus,0,reg) &&
        theron_v1_scene_cold_bus_write(bus,2,(uint8_t)value) &&
        theron_v1_scene_cold_bus_write(bus,3,(uint8_t)(value>>8));
}

bool theron_v1_native_boot_video_init(TheronV1SceneColdMappedBus *bus)
{
    if (!bus || !bus->bound || bus->mpr[0]!=0xff || bus->mpr[1]!=0xf8)
        return false;
    /* System Card source execution: $E2D0/$E2DD and $E2EE/$E2F5
     * program horizontal timing for the $CB94 32x30 mode; $E348/$E358,
     * $E362/$E365 and $E374/$E377 program vertical timing. The values
     * were checked against US and JP live VDC traces at $4002.
     * $E3A4/$E3D3 select control register 5; $E3CF enables bit 3 and
     * $E3E2/$E3F0 enable bit 7. $E37E sets the VCE clock control. */
    static const struct { uint8_t reg; uint16_t value; } timing[]={
        {0x0a,0x0202},{0x0b,0x041f},{0x0c,0x0f02},
        {0x0d,0x00ef},{0x0e,0x00f6},{0x05,0x0088}
    };
    for (unsigned i=0;i<sizeof(timing)/sizeof(timing[0]);++i)
        if (!register_write(bus,timing[i].reg,timing[i].value)) return false;
    if (!theron_v1_scene_cold_bus_write(bus,0x0400,0x04)) return false;
    /* $CB3A..$CB3E initializes the timer/PSG service state. $C019
     * tests $E7 before using the audio service. With bit 7 set it skips
     * $C221. Its incoming $F8 argument is overwritten before use.
     * The game sets $FF at $4016. $F8/$F9 are subsequently written by the
     * game, so the region-dependent scratch bytes are left untouched. */
    if (!theron_v1_scene_cold_bus_write(bus,0x20e7,0x80) ||
        !theron_v1_scene_cold_bus_write(bus,0x20e6,0)) return false;
    /* $CB40..$CB4A initializes six IRQ dispatch pointers to $E8E2.
     * $CB85/$CB87 clear the shadows before the display setup. $E3CF
     * and $E3E2/$E3F0 set the enabled control bits. $CCBD..$CCF8
     * selects VWR. $E879 saves the last VDC status (VBlank bit $20). */
    if (!theron_v1_scene_cold_bus_write(bus,0x20f3,0x88) ||
        !theron_v1_scene_cold_bus_write(bus,0x20f4,0) ||
        !theron_v1_scene_cold_bus_write(bus,0x20f5,0) ||
        !theron_v1_scene_cold_bus_write(bus,0x20f6,0x20) ||
        !theron_v1_scene_cold_bus_write(bus,0x20f7,2)) return false;
    for (unsigned i=0;i<6;++i) {
        uint16_t p=(uint16_t)(0x2200+2*i);
        if (!theron_v1_scene_cold_bus_write(bus,p,0xe2) ||
            !theron_v1_scene_cold_bus_write(bus,(uint16_t)(p+1),0xe8)) return false;
    }
    return theron_v1_scene_cold_bus_write(bus,0,2);
}
