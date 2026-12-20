#ifndef THERON_V1_SELECTED_BITMAP_PREFIX_H
#define THERON_V1_SELECTED_BITMAP_PREFIX_H
#include "theron_v1_scene_cold_host.h"

typedef struct {
    uint8_t surface[10], helper[34], body[28], rectangle_surface[28];
    uint32_t tag;
    bool jp;
} TheronV1SelectedBitmapSource;

/* Authenticate the selected scene's $B920/$B9A3 inline rectangle entry
 * and the $5981/$5983 argument trampoline. */
bool theron_v1_selected_bitmap_read(const uint8_t *,size_t,const char *,
    TheronV1SelectedBitmapSource *);
/* One instruction, including the complete TII. Starts at $B920/$B9A3
 * with the selected nested far frame, ends before $B92A/$B9AD.
 * The caller owns clock advancement and IRQ arbitration after each step. */
bool theron_v1_selected_bitmap_step(const TheronV1SelectedBitmapSource *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
/* Ground calls retain four additional stack bytes before the far frame. */
uint16_t theron_v1_selected_bitmap_ground_return(TheronV1SceneColdMappedBus *,bool jp);
unsigned theron_v1_selected_bitmap_stack_offset(TheronV1SceneColdMappedBus *,bool jp);
uint16_t theron_v1_selected_bitmap_caller(TheronV1SceneColdMappedBus *,bool jp);
/* Internal shared guard for the selected nested far frame. */
bool theron_v1_selected_bitmap_frame(TheronV1SceneColdMappedBus *,bool jp);
/* The second ground caller retains an additional inline return frame. */
bool theron_v1_selected_bitmap_second_frame(TheronV1SceneColdMappedBus *,bool);
bool theron_v1_selected_bitmap_glyph_frame(TheronV1SceneColdMappedBus *,bool,uint8_t *);
 /* The glyph far target shares the bitmap body with a different outer frame. */
bool theron_v1_selected_bitmap_glyph_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,bool jp);
/* Execute the inline rectangle setup and its $B8C3/$B946 surface
 * helper one instruction at a time. Stops at $B946/$B9C9 (BSR)
 * or the zero-dimension exit. Caller owns clocks and IRQ arbitration. */
bool theron_v1_selected_bitmap_body_step(const TheronV1SelectedBitmapSource *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
