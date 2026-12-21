#include "theron_v1_scene_physical_pad.h"
#include <limits.h>
#include <math.h>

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
static uint64_t master_mouse_clock(void *context)
{
    /* HuC6280 high-speed cycles use three master ticks. */
    return *(const uint64_t *)context/3u;
}
bool theron_v1_scene_physical_pad_enable_master_mouse(TheronV1ScenePhysicalPad *p,
    const uint64_t *master)
{
    if (!p || !master) return false;
    if (p->mouse_clock)
        return p->mouse_clock==master_mouse_clock && p->mouse_clock_context==master;
    if (!theron_v1_scene_physical_pad_enable_mouse(p,master_mouse_clock,(void *)master))
        return false;
    p->mouse.sel=(p->select&1u)!=0;
    p->mouse.clr=(p->select&2u)!=0;
    p->mouse.last_write=master_mouse_clock((void *)master);
    p->held=0;
    return true;
}
bool theron_v1_scene_physical_pad_rebind_master_mouse(TheronV1ScenePhysicalPad *p,
    const uint64_t *old_master,const uint64_t *new_master)
{
    if (!p || !old_master || !new_master) return false;
    if (p->mouse_clock!=master_mouse_clock) return true;
    if (p->mouse_clock_context!=old_master || *old_master!=*new_master ||
        p->mouse.last_write>*new_master/3u || p->mouse.last_read>*new_master/3u ||
        p->mouse.last_latch>*new_master/3u)
        return false;
    p->mouse_clock_context=(void *)new_master;
    return true;
}
void theron_v1_scene_physical_pad_disable_mouse(TheronV1ScenePhysicalPad *p)
{
    if (!p || !p->mouse_clock) return;
    theron_v1_pce_mouse_port_init(&p->mouse);
    p->mouse_clock=NULL; p->mouse_clock_context=NULL; p->held=0;
    p->mouse_pending=0; p->mouse_key_pending=0; p->mouse_host_buttons=0;
    p->mouse_fraction_x=0; p->mouse_fraction_y=0;
}
bool theron_v1_scene_physical_pad_mouse_update(TheronV1ScenePhysicalPad *p,
    int16_t dx,int16_t dy,uint8_t buttons)
{
    if (!p || !p->mouse_clock) return false;
    theron_v1_pce_mouse_port_update(&p->mouse,dx,dy,buttons);
    return true;
}
/* Truncate toward zero, preserving signed sub-count motion. A value
 * outside the device range saturates and drops excess motion, as before.
 * Non-finite host input is ignored without converting it to an integer. */
static int16_t relative_count(float value,double *fraction)
{
    if (!isfinite(value)) return 0;
    double total=(double)value+*fraction;
    if (total>=INT16_MAX) { *fraction=0; return INT16_MAX; }
    if (total<=INT16_MIN) { *fraction=0; return INT16_MIN; }
    int16_t count=(int16_t)total;
    *fraction=total-count;
    return count;
}
bool theron_v1_scene_physical_pad_mouse_relative(TheronV1ScenePhysicalPad *p,
    float dx,float dy,uint8_t buttons)
{
    if (!p || !p->mouse_clock) return false;
    int16_t x=relative_count(dx,&p->mouse_fraction_x);
    int16_t y=relative_count(dy,&p->mouse_fraction_y);
    return theron_v1_scene_physical_pad_mouse_update(p,x,y,buttons);
}
bool theron_v1_scene_physical_pad_mouse_button(TheronV1ScenePhysicalPad *p,
    uint8_t bit,bool down,bool focused)
{
    if (!p || !p->mouse_clock || (bit!=1u && bit!=2u)) return false;
    if (!focused) {
        /* Drop host motion that has not yet been latched. An already
         * latched packet remains on the wire until the guest shifts it. */
        p->mouse.pending_x=0; p->mouse.pending_y=0;
        p->mouse_fraction_x=0; p->mouse_fraction_y=0;
        p->mouse_pending=0;
        p->mouse_host_buttons=0;
        p->mouse.buttons=0;
    } else if (down) {
        p->mouse.buttons|=bit;
        p->mouse_host_buttons|=bit;
        p->mouse_pending|=bit;
    } else {
        p->mouse.buttons&=(uint8_t)~bit;
        p->mouse_host_buttons&=(uint8_t)~bit;
    }
    return true;
}
uint8_t theron_v1_scene_physical_pad_mouse_host_buttons(
    const TheronV1ScenePhysicalPad *p,uint8_t held)
{
    return (uint8_t)((held&15u)|(p ? p->mouse_host_buttons : 0u));
}
bool theron_v1_scene_physical_pad_mouse_key_make(TheronV1ScenePhysicalPad *p,uint8_t bit)
{
    if (!p || !p->mouse_clock || (bit!=1u && bit!=2u && bit!=4u && bit!=8u)) return false;
    p->mouse_key_pending|=bit;
    return true;
}
bool theron_v1_scene_physical_pad_read(void *context,uint32_t address,uint8_t *value)
{
    TheronV1ScenePhysicalPad *p=context;
    if (!p || !value || address>0x1fffffu) return false;
    if (address==0x1ff000u) {
        /* Only the first port is connected. SEL advances the multitap
         * index, and SEL+CLR resets it to the first port. */
        if (p->read_index) {
            /* Unpressed pads 2..5 and an exhausted tap. */
            *value=p->read_index<5u ? 0x3f : 0x30; return true;
        }
        if (p->mouse_clock) {
            uint8_t buttons=p->mouse.buttons;
            if (!p->mouse.sel) {
                uint8_t keys=p->sample_held ?
                    (uint8_t)(p->sample_held(p->sample_context,0)&15u) : 0;
                p->mouse.buttons|=(uint8_t)(p->mouse_pending|p->mouse_key_pending|keys);
            }
            uint8_t nibble=theron_v1_pce_mouse_port_read(&p->mouse,
                p->mouse_clock(p->mouse_clock_context));
            p->mouse.buttons=buttons;
            if (nibble>15u) return false;
            if (!p->mouse.sel) {
                p->mouse_pending=0;
                p->mouse_key_pending=0;
            }
            *value=(uint8_t)(0x30u|nibble);
            return true;
        }
        uint8_t held=p->sample_held ? p->sample_held(p->sample_context,p->held) : p->held;
        uint8_t nibble=(p->select&1u) ? held>>4 : held&15u;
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
        if ((value&1u) && !(p->select&2u) && (value&2u)) p->read_index=0;
        else if ((value&1u) && !(p->select&1u) && p->read_index<255u)
            ++p->read_index;
        p->select=value&3u; return true;
    }
    return p->write_fallback && p->write_fallback(p->fallback_context,address,value);
}
