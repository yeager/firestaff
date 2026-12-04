#ifndef DM1_V1_FLOOR_PIT_FMTOWNS_H
#define DM1_V1_FLOOR_PIT_FMTOWNS_H

#ifdef __cplusplus
extern "C" {
#endif

enum {
    DM1_V1_FMTOWNS_FLOOR_PIT_VIEW_WIDTH = 224,
    DM1_V1_FMTOWNS_FLOOR_PIT_VIEW_HEIGHT = 136,
    DM1_V1_FMTOWNS_FLOOR_PIT_TRANSPARENT_COLOR = 10,
    DM1_V1_FMTOWNS_FLOOR_PIT_OPEN_MASK = 0x08,
    DM1_V1_FMTOWNS_FLOOR_PIT_INVISIBLE_MASK = 0x04
};

typedef struct DM1_V1_FmtownsFloorPitPlan {
    int rel_forward;
    int rel_side;
    int visible_graphic;
    int invisible_graphic;
    int zone_index;
    int flip_horizontally;
    int center_x;
    int right_x;
    int y;
} DM1_V1_FmtownsFloorPitPlan;

typedef struct DM1_V1_FmtownsFloorPitBlit {
    int source_x;
    int source_y;
    int destination_x;
    int destination_y;
    int width;
    int height;
} DM1_V1_FmtownsFloorPitBlit;

int dm1_v1_fmtowns_floor_pit_plan(int rel_forward, int rel_side,
                                  DM1_V1_FmtownsFloorPitPlan *out_plan);
int dm1_v1_fmtowns_floor_pit_plan_count(void);
int dm1_v1_fmtowns_floor_pit_plan_at(int index,
                                     DM1_V1_FmtownsFloorPitPlan *out_plan);
int dm1_v1_fmtowns_floor_pit_square_is_open(int square);
int dm1_v1_fmtowns_floor_pit_square_is_invisible(int square);
int dm1_v1_fmtowns_floor_pit_resolve_blit(
    const DM1_V1_FmtownsFloorPitPlan *plan,
    int bitmap_width, int bitmap_height,
    DM1_V1_FmtownsFloorPitBlit *out_blit);

#ifdef __cplusplus
}
#endif

#endif
