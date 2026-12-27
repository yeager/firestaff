#ifndef FIRESTAFF_CSB_V22_WORLD_PICK_H
#define FIRESTAFF_CSB_V22_WORLD_PICK_H

/* Modern world picking is independent of the source HUD and source click
 * routing. Coordinates are party-relative, with +X right, +Y up, -Z forward. */
typedef struct CSB_V22_PickViewport {
    int x, y, width, height; /* Display pixels, top-left origin, half-open. */
} CSB_V22_PickViewport;

typedef struct CSB_V22_PickRay {
    double origin[3], direction[3]; /* Unit direction in party space. */
    double near_distance, far_distance; /* Distances to the clip planes. */
} CSB_V22_PickRay;

typedef struct CSB_V22_PickCell {
    int depth, lateral; /* Same convention as CSB_V22_SceneCell. */
    int map_x, map_y;
} CSB_V22_PickCell;

/* Unproject the center of a display pixel through the exact column-major
 * view-projection used to draw. Only finite, invertible perspective cameras
 * with finite clip planes are admitted. Failure leaves output untouched. */
int csb_v22_world_pick_ray(const CSB_V22_PickViewport *viewport,
                          int pixel_x, int pixel_y,
                          const float view_projection[16],
                          CSB_V22_PickRay *output);

/* Intersect a horizontal plane within the camera clip range. This is purely
 * geometric and does not establish visibility or gameplay click eligibility. */
int csb_v22_world_pick_plane(const CSB_V22_PickRay *ray, double height,
                            double point[3]);

/* Convert a party-relative point to the source square containing it.
 * Square centers are integers, with half-open edges [center-.5,center+.5).
 * Reject positions outside the 32x32 source map. No map data is read. */
int csb_v22_world_pick_cell(double world_x, double world_z,
                          int party_x, int party_y, int direction,
                          CSB_V22_PickCell *output);

#endif
