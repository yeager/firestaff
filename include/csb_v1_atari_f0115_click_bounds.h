#ifndef CSB_V1_ATARI_F0115_CLICK_BOUNDS_H
#define CSB_V1_ATARI_F0115_CLICK_BOUNDS_H

typedef struct CSB_V1_AtariF0115ClickBounds {
    int valid;
    int left;
    int right;
    int top;
    int bottom;
} CSB_V1_AtariF0115ClickBounds;

/* ReDMCSB DUNVIEW.C F0115 accumulates each rendered floor object's clipped
 * box into G0291[viewCell]; CLIKVIEW.C F0377 hit-tests that union. */
void csb_v1_atari_f0115_click_bounds_clear(
    CSB_V1_AtariF0115ClickBounds bounds[4]);
int csb_v1_atari_f0115_click_bounds_add(
    CSB_V1_AtariF0115ClickBounds bounds[4], int view_cell,
    int left, int top, int width, int height);
/* The same for an object: F0115 enlarges the first box of a cell when it is
 * lower than 15 pixels, so that small things are easier to click. */
int csb_v1_atari_f0115_click_bounds_add_object(
    CSB_V1_AtariF0115ClickBounds bounds[4], int view_cell,
    int left, int top, int width, int height);
int csb_v1_atari_f0115_click_bounds_contains(
    const CSB_V1_AtariF0115ClickBounds bounds[4], int view_cell,
    int x, int y);

/* ReDMCSB CLIKVIEW.C F0375 uses viewport-local X and screen Y.
 * Atari ST restricts the throw lanes when F0172 reports a front door. */
int csb_v1_atari_f0375_throw_contains(int local_x, int local_y,
                                      int front_door);

/* F0172 maps closed fake walls to C00_ELEMENT_WALL. F0377's
 * held-object wall branch does not invoke F0375. A negative F0152
 * result denotes the solid map boundary. */
int csb_v1_atari_f0377_front_is_wall(int raw_square);

/* Only a completed F0128 frame owns Atari G0291 hit geometry.
 * Provisional previews and invalidated pages do not. */
static inline int csb_v1_atari_frame_click_owned(
    const void *state, const void *owner, int frame_valid)
{
    return state && state == owner && frame_valid == 1;
}

#endif
