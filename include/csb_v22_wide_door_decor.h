#ifndef FIRESTAFF_CSB_V22_WIDE_DOOR_DECOR_H
#define FIRESTAFF_CSB_V22_WIDE_DOOR_DECOR_H

#include "csb_v22_wide_cells.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include <stddef.h>
#include <stdint.h>

typedef struct CSB_V22_DoorDecorRect {
    int present, graphic_index;
    /* Native D1 coordinates relative to the 96x88 door bitmap, top-left
     * origin. Ornament follows the moving panel; button stays on the frame.
     * The rectangle may extend beyond the panel and requires clipping. */
    int x, y, width, height;
} CSB_V22_DoorDecorRect;

typedef struct CSB_V22_WideDoorDecor {
    int cell_index, map_x, map_y, state;
    CSB_V22_DoorDecorRect ornament, button;
} CSB_V22_WideDoorDecor;

/* C3790 and its C696 parents locate the native D1C panel on the
 * 224x136 viewport. Failure leaves the coordinates untouched. */
int csb_v22_wide_door_d1_panel_origin(const uint8_t *layout, size_t size,
                                      int *x, int *y);

/* F31 only. graphics is the original GRAPHICS.DAT, layout is its expanded
 * C696 record. Reads the live door Thing and map-local ornament table.
 * State 0 suppresses the panel ornament; the frame button is independent.
 * A destroyed/Thieves' Eye mask is not a decorative ornament. No raster or
 * gameplay state is modified. Failure leaves output untouched. */
int csb_v22_wide_door_decor_build(
    const CSB_V1_DungeonData *dungeon, const CSB_V22_WideCells *cells,
    int cell_index, int level, const uint8_t *graphics, size_t graphics_size,
    const uint8_t *layout, size_t layout_size, CSB_V22_WideDoorDecor *output);

#endif
