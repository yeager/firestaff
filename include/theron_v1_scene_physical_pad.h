#ifndef THERON_V1_SCENE_PHYSICAL_PAD_H
#define THERON_V1_SCENE_PHYSICAL_PAD_H
#include "theron_v1_scene_cold_mapped_bus.h"
#include "theron_v1_pce_mouse_port.h"

/* One standard two-button pad. Bits 0–7 are I, II, Select, Run,
 * Up, Right, Down, Left. The host may update held between CPU steps.
 * Unhandled physical accesses are passed to the optional fallback. */
typedef uint64_t (*TheronV1PadClock)(void *);
typedef struct {
    uint8_t held, select, read_index, mouse_pending, mouse_key_pending;
    TheronColdBusReadOther read_fallback;
    TheronColdBusWriteOther write_fallback;
    void *fallback_context;
    TheronV1PceMousePort mouse;
    double mouse_fraction_x, mouse_fraction_y;
    TheronV1PadClock mouse_clock;
    void *mouse_clock_context;
    /* Optional host adapter, sampled on actual standard-pad reads.
     * The physical held value remains the keyboard/gamepad input. */
    uint8_t (*sample_held)(void *,uint8_t);
    void *sample_context;
    uint8_t mouse_host_buttons;
} TheronV1ScenePhysicalPad;
void theron_v1_scene_physical_pad_bind(TheronV1ScenePhysicalPad *,uint8_t held,
    TheronColdBusReadOther,TheronColdBusWriteOther,void *context);
/* Opt in to a PCE mouse on port 1. The clock supplies monotonic PCE
 * clock units. Its context must survive any machine handoff. Standard pad
 * input remains the default. Mouse selection is a host configuration. */
bool theron_v1_scene_physical_pad_enable_mouse(TheronV1ScenePhysicalPad *,
    TheronV1PadClock,void *);
/* Select the PCE mouse using the shared 21.477 MHz master epoch. The
 * referenced counter must remain live until the peripheral is detached.
 * A custom-clock mouse cannot be replaced implicitly. */
bool theron_v1_scene_physical_pad_enable_master_mouse(TheronV1ScenePhysicalPad *,
    const uint64_t *master_ticks);
/* Rebind only the standard master-clock mouse during an ownership transfer.
 * Custom clocks and standard pads are preserved. Both epochs must agree. */
bool theron_v1_scene_physical_pad_rebind_master_mouse(TheronV1ScenePhysicalPad *,
    const uint64_t *old_master,const uint64_t *new_master);
void theron_v1_scene_physical_pad_disable_mouse(TheronV1ScenePhysicalPad *);
bool theron_v1_scene_physical_pad_mouse_update(TheronV1ScenePhysicalPad *,
    int16_t dx,int16_t dy,uint8_t buttons);
/* SDL relative motion can be fractional. Retain the signed remainder until
 * it contributes a whole device count. Clear it on focus loss or detach. */
bool theron_v1_scene_physical_pad_mouse_relative(TheronV1ScenePhysicalPad *,
    float dx,float dy,uint8_t buttons);
/* Preserve host button makes until the guest reads the mouse button nibble.
 * A release updates the live level without cancelling an unobserved make.
 * Focus loss clears both the live level and pending makes. */
bool theron_v1_scene_physical_pad_mouse_button(TheronV1ScenePhysicalPad *,
    uint8_t bit,bool down,bool focused);
/* Combine keyboard/gamepad levels with accepted mouse edges. Do not
 * reintroduce a held SDL button after focus or an overlay was lost. */
uint8_t theron_v1_scene_physical_pad_mouse_host_buttons(
    const TheronV1ScenePhysicalPad *,uint8_t held);
/* Keyboard button makes have keyboard focus ownership, independent of
 * mouse focus. They are consumed by the next mouse button nibble read. */
bool theron_v1_scene_physical_pad_mouse_key_make(TheronV1ScenePhysicalPad *,uint8_t bit);
bool theron_v1_scene_physical_pad_read(void *,uint32_t physical,uint8_t *);
bool theron_v1_scene_physical_pad_write(void *,uint32_t physical,uint8_t);
#endif
