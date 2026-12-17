#include "theron_v1_scene_physical_pad.h"

void theron_v1_scene_physical_pad_bind(TheronV1ScenePhysicalPad *p,uint8_t held,
    TheronColdBusReadOther read,TheronColdBusWriteOther write,void *context)
{
    if (p) *p=(TheronV1ScenePhysicalPad){.held=held,.read_fallback=read,
        .write_fallback=write,.fallback_context=context};
}
bool theron_v1_scene_physical_pad_enable_mouse(TheronV1ScenePhysicalPad *p,
    TheronV1PadClock clock,void *context)
{
    if (!p || !clock || p->mouse_clock) return false;
    theron_v1_pce_mouse_port_init(&p->mouse);
    p->mouse_clock=clock;
    p->mouse_clock_context=context;
    return true;
}
bool theron_v1_scene_physical_pad_mouse_update(TheronV1ScenePhysicalPad *p,
    int16_t dx,int16_t dy,uint8_t buttons)
{
    if (!p || !p->mouse_clock) return false;
    theron_v1_pce_mouse_port_update(&p->mouse,dx,dy,buttons);
    return true;
}
bool theron_v1_scene_physical_pad_read(void *context,uint32_t address,uint8_t *value)
{
    TheronV1ScenePhysicalPad *p=context;
    if (!p || !value || address>0x1fffffu) return false;
    if (address==0x1ff000u) {
        if (p->mouse_clock) {
            *value=(uint8_t)(0x30u|theron_v1_pce_mouse_port_read(&p->mouse));
            return true;
        }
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
    if (address==0x1ff000u) {
        if (p->mouse_clock && !theron_v1_pce_mouse_port_write(&p->mouse,
            p->mouse_clock(p->mouse_clock_context),(value&1u)!=0,(value&2u)!=0))
            return false;
        p->select=value&3u; return true;
    }
    return p->write_fallback && p->write_fallback(p->fallback_context,address,value);
}
