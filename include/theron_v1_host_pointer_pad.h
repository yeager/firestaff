#ifndef THERON_V1_HOST_POINTER_PAD_H
#define THERON_V1_HOST_POINTER_PAD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Host-only adapter for the source's standard-pad cursor. No game RAM is
 * written. Coordinates are in the raster actually passed to the presenter. */
typedef struct {
    int x,y,width,height;
    bool left,right,owned;
} TheronV1HostPointerPad;

typedef struct {
    unsigned x,y;
    bool valid;
} TheronV1HostPointerCursor;

/* Decode live HuC BaseRAM only after the caller has verified the game sprite
 * owner is active. JP $2E3A/$2E7A/$2EBA hold screen X/Y/X-high.
 * The sprite callback adds the hardware's $20/$40 SAT offsets.
 * US sprite arrays are one byte higher. $290D/$2922 gate the bounded mode.
 * RAM is the 8192-byte physical BaseRAM, not a logical CPU address space. */
/* Mode zero still owns the world cursor while the source hides it or
 * clamps it outside the steerable region. Never reinterpret that state
 * as a direct button press.
 */
bool theron_v1_host_pointer_world_mode(const uint8_t *ram,size_t size,
    bool sprite_owner_active);
TheronV1HostPointerCursor theron_v1_host_pointer_cursor(
    const uint8_t *ram,size_t size,bool jp,bool sprite_owner_active);

/* The native presenter scales the complete VDC raster to the host content
 * rectangle. Convert a mapped content point to the 320x200 input space.
 * This is independent of the legacy viewport presentation mode. */
bool theron_v1_host_pointer_presented_point(int x,int y,int width,int height,
    int *out_x,int *out_y);

/* Normalize an exact active-raster pixel for the standard-pad adapter.
 * Reject pixels outside the active raster. */
bool theron_v1_host_pointer_normalize_raster(int x,int y,int width,int height,
    int *out_x,int *out_y);

/* Convert normalized display coordinates into the active raster. Border
 * points are rejected. Coordinates remain in the 320x200 host space. */
bool theron_v1_host_pointer_unproject(int x,int y,int width,int height,
    int active_x,int active_y,int active_width,int active_height,
    int *out_x,int *out_y);

/* Preserve a delivered world button until its physical release. The source
 * uses button edges in $474E..$477A and cannot steer with I held.
 * Only an actual button-nibble read can acknowledge a new make.
 */
/* A second button may join a held world gesture only at its original
 * target. A move while dragging must not create a press at the old target. */
uint8_t theron_v1_host_pointer_world_make(uint8_t delivered,
    uint8_t previous, uint8_t current, bool same_target);
uint8_t theron_v1_host_pointer_world_buttons(uint8_t delivered,
    uint8_t physical_buttons,uint8_t sampled,bool button_read);

/* Call on a real pointer motion or button transition, not every host poll.
 * Coordinates are in the same raster as the presented image. */
void theron_v1_host_pointer_pad_event(TheronV1HostPointerPad *,int x,int y,
    int width,int height,bool left,bool right);
void theron_v1_host_pointer_pad_release(TheronV1HostPointerPad *);

/* Sample once per live source pad poll. Keyboard/gamepad held bits take
 * priority and revoke pointer ownership. Unsupported modes or geometry
 * release pointer ownership. I/II are held only after reaching the target.
 * Source movement speed and repeat remain owned by the game. */
uint8_t theron_v1_host_pointer_pad_sample(TheronV1HostPointerPad *,
    TheronV1HostPointerCursor,int raster_width,int raster_height,uint8_t held);
#endif
