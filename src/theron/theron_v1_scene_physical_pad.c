#include "theron_v1_scene_physical_pad.h"

void theron_v1_scene_physical_pad_bind(TheronV1ScenePhysicalPad *p,uint8_t held,
    TheronColdBusReadOther read,TheronColdBusWriteOther write,void *context)
{
    if (p) *p=(TheronV1ScenePhysicalPad){held,0,read,write,context};
}
bool theron_v1_scene_physical_pad_read(void *context,uint32_t address,uint8_t *value)
{
    TheronV1ScenePhysicalPad *p=context;
    if (!p || !value || address>0x1fffffu) return false;
    if (address==0x1ff000u) {
        uint8_t nibble=(p->select&1u) ? p->held>>4 : p->held&15u;
        *value=(uint8_t)(0x30u|((~nibble)&15u));
        return true;
    }
    return p->read_fallback && p->read_fallback(p->fallback_context,address,value);
}
bool theron_v1_scene_physical_pad_write(void *context,uint32_t address,uint8_t value)
{
    TheronV1ScenePhysicalPad *p=context;
    if (!p || address>0x1fffffu) return false;
    if (address==0x1ff000u) { p->select=value&3u; return true; }
    return p->write_fallback && p->write_fallback(p->fallback_context,address,value);
}
