#include "theron_v1_native_game_entry_io.h"

bool theron_v1_native_game_entry_io_init(TheronV1SceneColdMappedBus *bus,
    const TheronV1NativeGameEntryIo *io)
{
    if (!bus || !bus->bound || !bus->validity || !io) return false;
    /* The source reset TII clears these bytes. Restrict the projection to
     * the bytes read before write in the first IRQ trace. */
    for (unsigned a=0x220c;a<=0x2213;a++)
        if (!theron_v1_scene_cold_bus_write(bus,(uint16_t)a,0)) return false;
    if (!theron_v1_scene_cold_bus_write(bus,0x221f,0) ||
        !theron_v1_scene_cold_bus_write(bus,0x2227,0x1f) ||
        !theron_v1_scene_cold_bus_write(bus,0x2241,io->vblank_count_a) ||
        !theron_v1_scene_cold_bus_write(bus,0x2249,io->vblank_count_b)) return false;
    for (unsigned i=0;i<5;i++)
        if (!theron_v1_scene_cold_bus_write(bus,(uint16_t)(0x2228u+i),io->previous_pad[i]))
            return false;
    return true;
}
