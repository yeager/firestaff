#ifndef THERON_V1_PCE_MOUSE_PORT_H
#define THERON_V1_PCE_MOUSE_PORT_H
#include <stdbool.h>
#include <stdint.h>

/* Optional PCE mouse peripheral reference model. This does not establish
 * that Theron's live game code selects or consumes a mouse. */
typedef struct {
    int32_t pending_x,pending_y;
    uint64_t last_write,last_read,last_latch;
    uint16_t shift;
    uint8_t buttons;
    bool sel,clr;
} TheronV1PceMousePort;

void theron_v1_pce_mouse_port_init(TheronV1PceMousePort *port);
/* Relative host motion is accumulated with saturation. Button bits are
 * the peripheral's raw four-bit mask. */
void theron_v1_pce_mouse_port_update(TheronV1PceMousePort *port,
    int16_t dx,int16_t dy,uint8_t buttons);
/* Monotonic high-speed HuC6280 cycle units. Writes select the port;
 * PCE Fast latches and shifts motion on SEL-high reads. */
bool theron_v1_pce_mouse_port_write(TheronV1PceMousePort *port,
    uint64_t timestamp,bool sel,bool clr);
/* Returns FF on time reversal without modifying the port. */
uint8_t theron_v1_pce_mouse_port_read(TheronV1PceMousePort *port,
    uint64_t timestamp);
#endif
