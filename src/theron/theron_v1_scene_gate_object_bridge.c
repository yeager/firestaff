#include "theron_v1_scene_gate_object_bridge.h"
#include <string.h>

#define GATE_OWNER_TAG UINT32_C(0x474f5731)

TheronV1SceneObjectEntryAction theron_v1_scene_gate_object_bridge(
    const TheronV1SceneGateOwnerSource *s,const TheronV1SceneGateOwner *gate,
    const TheronV1SceneObjectEntrySource *entry,const Theron_V1_World *world,
    uint8_t *ram,size_t size,const TheronV1BitmapBlockBus *bus,
    TheronV1SceneMapMpr map,uint8_t mpr5,uint8_t mpr6,bool decimal,
    TheronV1SceneObjectEntry *out,uint16_t *next)
{
    if (!s || s->tag!=GATE_OWNER_TAG || !gate || !gate->pending || !entry ||
        !bus || !bus->read || !ram || size<8192u || !out || !next ||
        gate->index<5u || gate->index>7u || gate->gate.index!=gate->index ||
        !memchr(entry->call.track02_md5,0,sizeof entry->call.track02_md5) ||
        strcmp(s->gates.track02_md5,entry->call.track02_md5) ||
        (uint16_t)(ram[1]|(unsigned)ram[2]<<8)!=gate->raw_return)
        return THERON_OBJECT_ENTRY_INVALID;
    uint16_t pc=s->jp ? 0xb025u : 0xb0a8u;
    if (bus->read(bus->context,pc)!=0x20u ||
        bus->read(bus->context,(uint16_t)(pc+1u))!=(uint8_t)gate->gate.draw_entry ||
        bus->read(bus->context,(uint16_t)(pc+2u))!=(uint8_t)(gate->gate.draw_entry>>8))
        return THERON_OBJECT_ENTRY_INVALID;
    TheronV1SceneTileSetup setup={.gate=gate->gate};
    return theron_v1_scene_object_entry_begin(entry,&setup,world,ram,size,bus,map,
                                             mpr5,mpr6,decimal,out,next);
}
