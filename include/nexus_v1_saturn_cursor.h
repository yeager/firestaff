#ifndef NEXUS_V1_SATURN_CURSOR_H
#define NEXUS_V1_SATURN_CURSOR_H

#include <stddef.h>
#include <stdint.h>

#define NEXUS_V1_SATURN_CURSOR_CENTER_X 160
#define NEXUS_V1_SATURN_CURSOR_CENTER_Y 112
#define NEXUS_V1_SATURN_CURSOR_NORMAL_SCALAR INT32_C(0x00020000)

typedef struct {
    int32_t direction[16][2];
    int bound;
} Nexus_V1_SaturnCursorTable;

typedef struct {
    int32_t x, y;
} Nexus_V1_SaturnCursor;

typedef struct {
    int32_t min_x, min_y, max_x, max_y;
} Nexus_V1_SaturnCursorBounds;

/* The captured gameplay cursor bounds are 0,0 through 313,219 inclusive.
 * Clip these bounds to the active native or indexed framebuffer height. */
int nexus_v1_saturn_cursor_screen_bounds(int frame_height,
                                         Nexus_V1_SaturnCursorBounds *bounds);
/* Map a desktop pixel to the captured cursor bounds. Reject points outside
 * the framebuffer and leave outputs unchanged on failure. */
int nexus_v1_saturn_cursor_host_position(int frame_height, int x, int y,
                                         int *out_x, int *out_y);

/* Bind the direction vectors from an authenticated retail DM.BIN. */
int nexus_v1_saturn_cursor_bind(Nexus_V1_SaturnCursorTable *table,
                                const uint8_t *dm_bin, size_t size);

/* Apply one iteration of the retail pad-controlled cursor path. Coordinates,
 * vectors and scalar use signed 16.16 words. The caller owns input gating.
 * The retail clamp flag reports horizontal clipping only. Return 0 for
 * invalid arguments or bounds, leaving the cursor unchanged. */
int nexus_v1_saturn_cursor_step(const Nexus_V1_SaturnCursorTable *table,
                                unsigned direction, int32_t scalar,
                                const Nexus_V1_SaturnCursorBounds *bounds,
                                Nexus_V1_SaturnCursor *cursor, int *x_clamped);

/* Apply signed relative deltas from an already validated retail mouse packet.
 * The caller owns device selection and packet validation. The clamp behavior
 * matches the pad path. Return 0 without changing the cursor on invalid input. */
int nexus_v1_saturn_cursor_mouse_step(const Nexus_V1_SaturnCursorTable *table,
                                      int8_t delta_x, int8_t delta_y,
                                      const Nexus_V1_SaturnCursorBounds *bounds,
                                      Nexus_V1_SaturnCursor *cursor, int *x_clamped);

#endif
