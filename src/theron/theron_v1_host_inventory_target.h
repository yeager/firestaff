#ifndef THERON_V1_HOST_INVENTORY_TARGET_H
#define THERON_V1_HOST_INVENTORY_TARGET_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "theron_v1_host_inventory_view.h"
#include "theron_v1_scene_cold_mapped_bus.h"

typedef struct {
    uint8_t command, sprite_x, sprite_y;
} TheronV1InventoryTarget;

/* Decode only the observed row entries of $D532..$D57B. The caller must
 * supply the live, mapped $C5/$C6 table, not a host-generated hitbox table.
 * Coordinates are sprite shadow bytes, not presented screen pixels.
 */
bool theron_v1_host_inventory_target(uint8_t mode, uint8_t aux,
    const uint8_t *table, size_t size, TheronV1InventoryTarget *out);
/* Host steering within the source selection marker's 16x16 SAT rectangle.
 * The caller supplies active-raster coordinates after presentation
 * unprojection. Overlapping markers are unsupported. No button is returned
 * here. Existing physical input must take precedence.
 */
typedef enum {
    THERON_INVENTORY_UNSUPPORTED,
    THERON_INVENTORY_WAIT,
    THERON_INVENTORY_LEFT,
    THERON_INVENTORY_RIGHT,
    THERON_INVENTORY_ARRIVED
} TheronV1InventorySteer;

TheronV1InventorySteer theron_v1_host_inventory_steer(
    uint8_t mode, uint8_t aux, const uint8_t *table, size_t size,
    int sprite_x, int sprite_y, int target_x, int target_y, bool physical_held);
typedef struct {
    uint8_t pad, consumed;
    bool block;
} TheronV1InventorySample;
/* The button latch is consumed only on an actual button-nibble read.
 * Physical input wins and invalid targets cannot generate a click.
 */
TheronV1InventorySample theron_v1_host_inventory_sample(
    TheronV1InventorySteer route, uint8_t physical, uint8_t buttons,
    uint8_t pending, bool button_read);
/* A pending click may only be delivered in its original inventory mode.
 * Zero means no click is latched. The other sentinel identifies a click
 * originating outside the inventory modes.
 */
#define THERON_INVENTORY_LATCH_OTHER 0xffu
bool theron_v1_host_inventory_latch_valid(uint8_t latched, bool inventory_mode,
    uint8_t current_mode);
/* Returns true for a recognized mode, including when valid is false.
 * Reads only mapped RAM; never performs device reads.
 */
bool theron_v1_host_inventory_read(TheronV1SceneColdMappedBus *bus,
    bool jp, TheronV1HostInventoryView *out);
#endif
