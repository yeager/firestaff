#ifndef DM1_MODERN_CREATURE_SCULPT_H
#define DM1_MODERN_CREATURE_SCULPT_H

#include <stdint.h>

/* A detailed, jointed creature for the OpenGL renderer.
 *
 * NN_body.mesh lies beside the creature's maps. Everything is little endian:
 *   "DMSC", then u32 version, vertices, indices, joints, walk frames and
 *   strike frames, then f32 span and frame. Version 2 adds u32 solid and
 *   f32 opacity. Version 3 adds f32 hem, swell, waves and u32 beats.
 *   vertices: f32 position[3], normal[3], uv[2], u8 joint[4], weight[4]
 *   indices:  u16
 *   frames:   f32 [walk+strike][joints][12], rows of 3x4 matrices from the
 *             resting mesh to the pose. The walk loops. The strike runs
 *             from the ready stance to the blow.
 * The model stands on y=0 and faces +z. span is its size in sprite widths
 * per model unit, so a pose never rescales the body.
 * The indices from solid on belong to thin surfaces such as wings and the
 * Ghost's cloth. They let the background through where they face the camera. Such a body
 * dissolves below the height hem.
 * Water and slime have a swell: waves that run down the resting body, so many
 * to a unit of height, and pass a point beats times in a turn of the walk. */
#define DM1_MODERN_SCULPT_VERSION 3u
#define DM1_MODERN_SCULPT_MAX_INDICES 72000u
#define DM1_MODERN_SCULPT_MAX_JOINTS 64u

typedef struct DM1ModernSculptVertex {
    float position[3], normal[3], uv[2];
    uint8_t joint[4], weight[4];
} DM1ModernSculptVertex;

typedef struct DM1ModernCreatureSculpt {
    DM1ModernSculptVertex *vertices;
    uint16_t *indices;
    float *frames;
    unsigned vertexCount, indexCount, jointCount, walkFrames, strikeFrames;
    float span;
    float back, front; /* Reach along z over the walk and the blow. */
    unsigned solid; /* Indices before this one are opaque. */
    float opacity;  /* Of the thin surfaces, seen straight on. */
    float hem, swell, waves;
    unsigned beats;
    float frame; /* PC34 graphic width in pixels, 0 keeps the sprite size. */
} DM1ModernCreatureSculpt;

/* Returns 0 and leaves the sculpt empty when the file is missing or malformed. */
int dm1_modern_creature_sculpt_load(int type, DM1ModernCreatureSculpt *sculpt);
void dm1_modern_creature_sculpt_free(DM1ModernCreatureSculpt *sculpt);
/* A thin body dissolves toward its hem. y is the resting
 * height of a vertex. Returns 0 to 1. */
float dm1_modern_creature_sculpt_fade(const DM1ModernCreatureSculpt *sculpt, float y);
/* phase is in radians and loops the walk. attack runs from 0 to 1.
 * out receives a position and a normal for every vertex. */
int dm1_modern_creature_sculpt_pose(const DM1ModernCreatureSculpt *sculpt,
                                    float phase, float attack, float (*out)[6]);

#endif
