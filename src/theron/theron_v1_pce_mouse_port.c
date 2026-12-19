#include "theron_v1_pce_mouse_port.h"
#include <limits.h>

static int32_t add_motion(int32_t value,int16_t delta)
{
    int64_t sum=(int64_t)value+delta;
    return sum>INT32_MAX?INT32_MAX:sum<INT32_MIN?INT32_MIN:(int32_t)sum;
}

void theron_v1_pce_mouse_port_init(TheronV1PceMousePort *port)
{
    if (port) *port=(TheronV1PceMousePort){0};
}

void theron_v1_pce_mouse_port_update(TheronV1PceMousePort *port,
    int16_t dx,int16_t dy,uint8_t buttons)
{
    if (!port) return;
    port->pending_x=add_motion(port->pending_x,dx);
    port->pending_y=add_motion(port->pending_y,dy);
    port->buttons=buttons&15u;
}

/* The device sends the negative of the accumulated host delta. */
static int motion_part(int32_t value)
{
    return value>127?-127:value< -127?127:-(int)value;
}

static uint16_t packet_axis(int value)
{
    uint8_t b=(uint8_t)value;
    return (uint16_t)((b>>4u)|((b&15u)<<4u));
}

bool theron_v1_pce_mouse_port_write(TheronV1PceMousePort *port,
    uint64_t timestamp,bool sel,bool clr)
{
    if (!port || timestamp<port->last_write || timestamp<port->last_read) return false;
    port->sel=sel;
    port->clr=clr;
    port->last_write=timestamp;
    return true;
}

/* PCE Fast INPUT_Read / CheckLM: SEL-high reads latch at intervals
 * strictly greater than 10000 HuC cycles and shift one nibble per read.
 * CLR affects the multitap index, not the mouse packet. */
uint8_t theron_v1_pce_mouse_port_read(TheronV1PceMousePort *port,
    uint64_t timestamp)
{
    if (!port || timestamp<port->last_write || timestamp<port->last_read ||
        timestamp<port->last_latch) return 0xffu;
    port->last_read=timestamp;
    if (!port->sel) return (uint8_t)(15u^port->buttons);
    if (timestamp-port->last_latch>10000u) {
        int x=motion_part(port->pending_x),y=motion_part(port->pending_y);
        port->last_latch=timestamp;
        port->shift=packet_axis(x)|(uint16_t)(packet_axis(y)<<8u);
        port->pending_x+=x;
        port->pending_y+=y;
    }
    uint8_t nibble=(uint8_t)(port->shift&15u);
    port->shift>>=4u;
    return nibble;
}
